#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/pad.h"
#include "game/gamework.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/memory.h"
#include "game/mgtimer.h"
#include "game/mic.h"
#include "game/hu3d.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"

/* m716DLL is a C++ minigame on the same small engine as m784DLL: a game shell object (derived
 * from a thread class, 0x380 bytes) runs the game on its own OS thread and an om object
 * (GameShell_ObjFunc) watches for exit. Only the shell glue (0x1E780-0x1F2B8) and a few tiny
 * helpers are bodies so far; every other function is a prototype. They are first guesses. Change
 * them freely when you write a body. */

#define GAME_FLAG_BATTLE_MG 0x10010

struct GameShell_s;

/* Shell vtable. The base vtable (data_1720) has null entries for the pure virtuals. */
typedef struct GameShellVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct GameShell_s *(*dtor)(struct GameShell_s *shell, s16 del);
    /* 0x0C */ void (*setup)(struct GameShell_s *shell, OMOBJMAN *objMan);
    /* 0x10 */ void (*update)(struct GameShell_s *shell);
    /* 0x14 */ void (*onExit)(struct GameShell_s *shell);
} GAMESHELLVTBL;

/* Base shell; the derived game object is 0x380 bytes and holds the thread at +0x30. */
typedef struct GameShell_s {
    /* 0x00 */ GAMESHELLVTBL *vtbl;
    /* 0x04 */ s32 winner[8]; /* player slots, -1 = empty; the group is packed in the high half while sorting */
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
} GAMESHELL;

/* Virtual call that loads the vtable through the object pointer register. */
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

extern GAMESHELLVTBL ShellBaseVtbl;

/* ===== Globals (.bss, address order; types are guesses from the size) ===== */
extern struct Root0_s *lbl_1_bss_0; /* 0x0 */
extern struct GameState_s *lbl_1_bss_4; /* 0x4 */
extern struct SelObj_s *lbl_1_bss_8; /* 0x8 */
extern s32 lbl_1_bss_C; /* 0xC */
extern struct ModelRef_s **lbl_1_bss_10; /* 0x10 */
extern s32 lbl_1_bss_14; /* 0x14 */
extern s32 lbl_1_bss_18[2]; /* 0x18 */
extern s32 lbl_1_bss_20; /* 0x20 */
extern s32 lbl_1_bss_24; /* 0x24 */
extern s32 lbl_1_bss_28; /* 0x28 */
extern struct CharList_s *lbl_1_bss_2C; /* 0x2C */
extern struct EngReg_s *lbl_1_bss_30; /* 0x30 */
extern void *lbl_1_data_16A8[];
extern s32 lbl_1_bss_34; /* 0x34 */
extern GAMESHELL *ShellInst; /* 0x38 */
extern s32 lbl_1_bss_40; /* 0x40 */
extern s32 lbl_1_bss_44; /* 0x44 */
extern s32 lbl_1_bss_48[2]; /* 0x48 */
extern s32 lbl_1_bss_50; /* 0x50 */
extern s32 lbl_1_bss_54; /* 0x54 */
extern s32 lbl_1_bss_58[2]; /* 0x58 */
extern struct Tree_s *lbl_1_bss_60; /* 0x60 sprite cache */
extern struct OpHeap_s *lbl_1_bss_68; /* 0x68 */
extern struct EvHub_s *lbl_1_bss_70; /* 0x70 */
extern s32 ShellTimeA; /* 0x78 */
extern s32 ShellTimeB; /* 0x7C */
extern s32 ShellTimeC; /* 0x80 */
extern u8 ShellExitNormal; /* 0x84 */
extern u8 ShellNoFade; /* 0x85 */
extern u8 lbl_1_bss_88; /* 0x88 */
extern u8 lbl_1_bss_89[0x7]; /* 0x89 */
extern u8 lbl_1_bss_90[0x9C8]; /* 0x90 */

/* ===== Job r1p1 types ===== */

extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);
extern char lbl_1_data_910[]; /* "ptr != NULL" */
extern char lbl_1_data_91C[]; /* "new.cpp" */
extern char lbl_1_data_924[]; /* "g_memmanager != NULL" */
extern s32 lbl_1_rodata_1C8; /* operator new heap size */
extern s32 lbl_1_rodata_4A0; /* heap selector (0 = system, else data) */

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

/* Pointer to member function: {this adjustment, vtable offset (-1 = plain), function or slot}. */
typedef struct Ptmf_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} PTMF;

/* Player reference: the player index sits at +0x10 (fn_1_230xx take a pointer to it). */
typedef struct PlayerRef_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ s32 player;
} PLAYERREF;

/* Controller base (virtual dtor in slot 2). */
struct CtrlObj_s;
typedef struct CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct CtrlObj_s *(*dtor)(struct CtrlObj_s *c, s16 del);
} CTRLVTBL;
typedef struct CtrlObj_s {
    /* 0x00 */ u8 pad0[8]; /* engine object node */
    /* 0x08 */ CTRLVTBL *vtbl;
} CTRLOBJ;

/* Holder of a controller pointer. */
typedef struct CtrlHolder_s {
    /* 0x0 */ CTRLOBJ *ctrl;
} CTRLHOLDER;

/* Holder of a model holder pointer (the pointer to the singleton model wrapper cell). */
typedef struct ModelHolderRef_s {
    /* 0x0 */ struct ModelRef_s **cell;
} MODELHOLDERREF;

/* Root of the polymorphic helper classes: vtable and an owner/id at +0x1C. */
typedef struct BaseObj_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[0x18];
    /* 0x1C */ PLAYERREF *owner;
} BASEOBJ;

/* Pad sample written by fn_1_170. */
typedef struct PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len;
    /* 0x0C */ u32 btn;
} PADIN;

extern void *lbl_1_data_7C[];
extern void *lbl_1_data_8C[];

/* Functor object (new'd): vtable with the destructor in slot 2 and the call in slot 3. */
struct Functor_s;
typedef struct FunctorVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *dtor;
    /* 0xC */ void (*call)(struct Functor_s *f, void *arg);
} FUNCTORVTBL;

typedef struct Functor_s {
    /* 0x0 */ FUNCTORVTBL *vtbl;
} FUNCTOR;

/* Listener set node (std::set<FUNCTOR *>, 0x10 bytes). */
typedef struct FnNode_s {
    /* 0x0 */ struct FnNode_s *left;
    /* 0x4 */ struct FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. */
typedef struct FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* set::iterator (returned through a hidden pointer). */
typedef struct FnIter_s {
    FNNODE *node;
} FNITER;

/* map<s32, set>::value_type. */
typedef struct EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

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

/* Delayed event queue: vector<QENT> plus the comparator byte (priority_queue, min-heap on time). */
typedef struct Pq_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ QENT *data;
    /* 0xC */ u8 cmp;
} PQ;

/* The event hub (0x28 bytes, singleton bss_70). */
typedef struct EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ PQ queue;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} EVHUB;

/* map::iterator. */
typedef struct EvIter_s {
    EVNODE *node;
} EVITER;

/* Generic map<s32, T *> node and map. */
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

/* map::insert result: iterator and inserted flag. */
typedef struct TreeIns_s {
    TREENODE *it;
    u8 ok;
} TREEINS;

extern u8 lbl_1_data_16C6;
extern u8 lbl_1_data_16C7;
extern char lbl_1_data_16E5[];
extern char lbl_1_data_16FF[];

/* Object holding a map of owned objects at +4 (class table 0x1660). */
typedef struct Registry_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE *map;
} REGISTRY;

extern void *lbl_1_data_AC[];
extern void *lbl_1_data_15E0[];
extern void *lbl_1_data_1660[];
extern void *lbl_1_data_6C[];

/* Small vector of ints / pointers (capacity, size, buffer). */
typedef struct IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} INTVEC;

/* Element of the vector at fn_1_153F8 (8 bytes). */
typedef struct VecEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 val;
} VECENT;

typedef struct VecEntVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ VECENT *data;
} VECENTVEC;

/* Doubly linked list node: unlinks itself on destruction. */
typedef struct LNode_s {
    /* 0x0 */ struct LNode_s *next;
    /* 0x4 */ struct LNode_s *prev;
} LNODE;

/* Singly linked view of a list node (the merge sort works on the next chain). */
typedef struct Lsn_s {
    struct Lsn_s *next;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);

/* Message with a type in the first word. */
typedef struct Msg_s {
    /* 0x0 */ s32 type;
} MSG;

/* Mersenne Twister state (genrand_int32). */
/* std::vector<s16> layout. */
typedef struct S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} S16VEC;

typedef struct Mt_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} MT;

extern u32 lbl_1_rodata_850[2];

/* Model wrapper (new'd, 4 bytes): model id, -1 = none. */
typedef struct ModelRef_s {
    /* 0x0 */ s16 id;
} MODELREF;

/* Camera position set: position, up and target vectors. */
typedef struct CamEnt_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ Vec c;
} CAMENT;

/* Camera look: position, up vector, target. */
typedef struct Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} LOOK;

/* std::vector<Vec> layout (capacity, size, buffer). */
typedef struct Vec3Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ Vec *data;
} VEC3VEC;

/* Vector of pointers (capacity, size, buffer). */
typedef struct PtrVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void **data;
} PTRVEC;

typedef struct StateOwner_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ s32 cur;
} STATEOWNER;

/* State machine object: owner at +0x1C, scratch values, active delegate at +0x30. */
typedef struct StateObj_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[0x18];
    /* 0x1C */ STATEOWNER *owner;
    /* 0x20 */ s32 idx;
    /* 0x24 */ s32 state;
    /* 0x28 */ s32 val28;
    /* 0x2C */ s32 cnt;
    /* 0x30 */ PTMF cb;
} STATEOBJ;

/* Number display (root1): value at +0x10 and the animation banks of its digits. */
typedef struct Root1_s {
    /* 0x00 */ LNODE node; /* ENGOBJ head */
    /* 0x08 */ void **vtbl;
    /* 0x0C */ s32 type;
    /* 0x10 */ s32 val;
    /* 0x14 */ s32 val14;
    /* 0x18 */ s32 val18;
    /* 0x1C */ u8 active;
    /* 0x1D */ u8 pad1D;
    /* 0x1E */ s16 bank[4];
    /* 0x26 */ s16 id26;
    /* 0x28 */ s16 id28;
    /* 0x2A */ s16 id2A;
    /* 0x2C */ s16 id2C;
    /* 0x2E */ s16 id2E;
    /* 0x30 */ s16 id30;
} ROOT1;

/* Per player score display: four digit anims, sign and mark anims, and the model at +0x1C. */
typedef struct PlayerMdl_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ s16 digit[4];
    /* 0x18 */ s16 sign;
    /* 0x1A */ s16 mark;
    /* 0x1C */ MODELREF *model;
} PLAYERMDL;

/* Score display root (bss_0). */
typedef struct Root0_s {
    /* 0x00 */ LNODE node; /* ENGOBJ head */
    /* 0x08 */ void **vtbl;
    /* 0x0C */ s32 type;
    /* 0x10 */ s32 f10;
    /* 0x14 */ s32 frames;
    /* 0x18 */ s32 f18;
    /* 0x1C */ ROOT1 *r1;
    /* 0x20 */ PLAYERMDL *pl[4];
    /* 0x30 */ struct ModelRef_s *mdl;
    /* 0x34 */ u8 done[4];
    /* 0x38 */ u8 flag38;
    /* 0x39 */ u8 pad39[3];
    /* 0x3C */ s32 snd;
    /* 0x40 */ REGISTRY regA;
    /* 0x48 */ REGISTRY regB;
    /* 0x50 */ PTMF cb; /* tick delegate */
} ROOT0;

/* Memory card callback context. */
typedef struct McCtx_s {
    /* 0x0 */ s16 a;
    /* 0x2 */ u8 pad2[2];
    /* 0x4 */ s16 b;
    /* 0x6 */ u8 pad6[2];
    /* 0x8 */ s16 *p;
} MCCTX;

/* View object: sprite anims at +0xC, models at +0x18. */
typedef struct View_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ struct ModelRef_s *bg;
    /* 0x08 */ struct ModelRef_s *bg2;
    /* 0x0C */ PTRVEC anims;
    /* 0x18 */ PTRVEC models;
    /* 0x24 */ s32 unk24;
} VIEW;

/* Results of map::insert / set::insert. */
typedef struct FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} MOTENT;

typedef struct MotVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ MOTENT *data;
} MOTVEC;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ MOTVEC motions;
} CHAR;

/* 0x14 byte hook object: vtable plus a copied 16 byte payload. */
typedef struct HookObj_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s32 w[4];
} HOOKOBJ;

/* Player character object: player index, then the CHAR wrapper. */
typedef struct CharObj_s {
    /* 0x00 */ s32 slot;
    /* 0x04 */ CHAR chr;
} CHAROBJ;

/* Human controller input block: vtable, stick x/y, buttons, length (fn_1_6C resets it and calls vslot 3). */
typedef struct CtrlIn_s {
    /* 0x00 */ void **vtbl;
    /* 0x04 */ f32 f4;
    /* 0x08 */ f32 f8;
    /* 0x0C */ f32 fC;
    /* 0x10 */ s32 n10;
} CTRLIN;

/* One entry per camera bit: the range a sound pans over. */
typedef struct SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} SNDVIEW;

/* Value range lo..hi, distance range near..far. */
typedef struct SndRange_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} SNDRANGE;

/* for_each functor: kill(id, motion) as copied by the MSL algorithm. */
typedef struct KillFn_s {
    /* 0x0 */ void (*fn)(s16, s32);
    /* 0x4 */ s16 id;
} KILLFN;

/* State object that owns a registry of delegate hooks at +0x3C. */
typedef struct HookState_s {
    /* 0x00 */ STATEOBJ s;
    /* 0x3C */ REGISTRY reg;
} HOOKSTATE;

/* Bound delegate: ptmf plus the object it is bound to. */
typedef struct Delegate_s {
    /* 0x0 */ PTMF pm;
    /* 0xC */ void *self;
} DELEGATE;

/* Player slot object (0x7C bytes, engine object type 5): char object at +0x10 (slot, CHAR), state values from +0x28. */
typedef struct ChrSlot_s {
    /* 0x00 */ void *node[2];
    /* 0x08 */ void **vtbl;
    /* 0x0C */ s32 type;
    /* 0x10 */ s32 player;
    /* 0x14 */ CHAR chr;
    /* 0x28 */ s32 slot;
    /* 0x2C */ s32 model;
    /* 0x30 */ s32 charNo;
    /* 0x34 */ s32 curMot;
    /* 0x38 */ Vec pos;
    /* 0x44 */ Vec vec44;
    /* 0x50 */ f32 val50;
    /* 0x54 */ s32 val54;
    /* 0x58 */ u8 flag58;
    /* 0x59 */ u8 pad59[3];
    /* 0x5C */ s32 val5C;
    /* 0x60 */ u8 flag60;
    /* 0x61 */ u8 flag61;
    /* 0x62 */ u8 pad62[2];
    /* 0x64 */ BASEOBJ *ctrl;
    /* 0x68 */ REGISTRY reg;
    /* 0x70 */ PTMF cb; /* state delegate */
} CHRSLOT;

/* Singleton (engine object type 8, bss_2C): vector of the player slot objects at +0x10 and per player copies. */
typedef struct CharList_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ INTVEC slots;
    /* 0x1C */ Vec pos[4];
    /* 0x4C */ f32 val[4];
    /* 0x5C */ u8 flag[4];
    /* 0x60 */ s32 num[4];
    /* 0x70 */ u8 flag2[4];
    /* 0x74 */ s32 pad[4];
} CHARLIST;

/* ===== Job r1p3 types ===== */
/* Base of every engine object registered by type: list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct EngObj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} ENGOBJ;

/* Vtable view of an engine object: dtor in slot 2, update in slot 3. */
typedef struct EngVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *dtor;
    /* 0xC */ void (*update)(void *obj);
} ENGVTBL;

/* ENGOBJ with a typed vtable pointer. */
typedef struct EngObjV_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ ENGVTBL *vtbl;
    /* 0xC */ s32 type;
} ENGOBJV;

/* Ramp value: mode 0 = (y, y, z), else (x, x, z). */
typedef struct BlendV_s {
    /* 0x00 */ s32 mode;
    /* 0x04 */ s32 zero;
    /* 0x08 */ f32 x;
    /* 0x0C */ f32 y;
    /* 0x10 */ f32 z;
} BLENDV;

/* Window open message (AD40). */
typedef struct WinMsg_s {
    /* 0x00 */ s32 mode;
    /* 0x04 */ s32 val10;
    /* 0x08 */ s16 pad;
    /* 0x0C */ s32 frames;
    /* 0x10 */ s32 mes0;
    /* 0x14 */ void *mes1;
} WINMSG;

/* Window object (0xA974): HuWin id, two ramp values and a copied vector. */
typedef struct WinObj_s {
    /* 0x00 */ s16 win;
    /* 0x04 */ s32 val4;
    /* 0x08 */ u8 flag8;
    /* 0x09 */ u8 pad9[3];
    /* 0x0C */ s32 mode;
    /* 0x10 */ s32 val10;
    /* 0x14 */ u8 flag14;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ BLENDV a;
    /* 0x2C */ BLENDV b;
    /* 0x40 */ f32 f40;
    /* 0x44 */ INTVEC vec;
    /* 0x50 */ PTMF cb; /* tick delegate */
} WINOBJ;

/* 3D model object: model id, motion cache, engine object (type 6) at +0x10, pose values from +0x20. */
typedef struct MdlObj_s {
    /* 0x00 */ MODELREF model;
    /* 0x04 */ MOTVEC motions;
    /* 0x10 */ ENGOBJ base;
    /* 0x20 */ Vec pos;
    /* 0x2C */ f32 yaw;
    /* 0x30 */ s32 curMot;
    /* 0x34 */ u8 flag34;
    /* 0x38 */ void **vtbl38;
} MDLOBJ;

/* Model with a local light: MODELREF and motion cache as MDLOBJ, light id at +0x24. */
typedef struct LightMdl_s {
    /* 0x00 */ MODELREF model;
    /* 0x04 */ MOTVEC motions;
    /* 0x10 */ Vec pos;
    /* 0x1C */ f32 yaw;
    /* 0x20 */ s32 curMot;
    /* 0x24 */ s16 light;
} LIGHTMDL;

/* Table of the thirteen light model positions. */
typedef struct V13_s {
    Vec v[13];
} V13;


/* Holder of a light model pointer. */
typedef struct LightHolder_s {
    /* 0x0 */ LIGHTMDL *mdl;
} LIGHTHOLDER;

/* Engine object type 6: thirteen model holders (each a model with a local light). */
typedef struct LightSet_s {
    /* 0x00 */ ENGOBJ base;
    /* 0x10 */ LIGHTHOLDER h[13];
} LIGHTSET;

/* ===== end Job r1p3 types ===== */

/* ===== Prototypes (address order) ===== */
void fn_1_0(BASEOBJ *thisP, PLAYERREF *owner);
BASEOBJ *fn_1_14(BASEOBJ *thisP, s16 del);
void fn_1_6C(CTRLIN *thisP);
BASEOBJ *fn_1_E4(BASEOBJ *thisP, PLAYERREF *owner);
BASEOBJ *fn_1_104(BASEOBJ *thisP, s16 del);
void fn_1_170(BASEOBJ *thisP, PADIN *out);
HOOKSTATE *fn_1_3F0(HOOKSTATE *thisP, PLAYERREF *owner, s32 slot);
BASEOBJ *fn_1_654(BASEOBJ *self, s16 del);
void fn_1_6CC(void *thisP, s32 a1);
void fn_1_71C(void);
void fn_1_720(void *thisP);
void fn_1_7CC(STATEOBJ *thisP);
void fn_1_894(STATEOBJ *thisP, MSG *msg);
void fn_1_91C(STATEOBJ *thisP, MSG *msg);
void fn_1_A78(void *thisP);
void fn_1_ABC(REGISTRY *reg, s32 *src, s32 key);
BASEOBJ *fn_1_B6C(BASEOBJ *thisP, s16 del);
BASEOBJ *fn_1_BC4(BASEOBJ *thisP, s16 del);
void fn_1_C30(void *thisP, s32 a1);
VIEW *fn_1_C7C(VIEW *w);
INTVEC *fn_1_D64(INTVEC *thisP, s16 del);
INTVEC *fn_1_DF8(INTVEC *thisP, s16 del);
INTVEC *fn_1_E84(INTVEC *thisP, s16 del);
INTVEC *fn_1_F18(INTVEC *thisP, s16 del);
void *fn_1_FA4(VIEW *thisP, s16 del);
void fn_1_1130(VIEW *thisP);
void fn_1_13A4(VIEW *thisP);
void fn_1_1408(VIEW *thisP);
void fn_1_140C(VIEW *thisP);
void fn_1_1410(VIEW *thisP);
void fn_1_1414(void *thisP, MSG *msg);
void fn_1_148C(void *thisP, void *msg);
void fn_1_1490(void *thisP, void *msg);
INTVEC *fn_1_1494(INTVEC *thisP, s16 del);
void fn_1_1518(INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
void *fn_1_18D0(void *thisP, s16 del);
void fn_1_192C(PTRVEC *v);
struct GameObj_s *fn_1_19C8(struct GameObj_s *game);
struct GameObj_s *fn_1_1BC4(struct GameObj_s *thisP, s16 del);
void fn_1_1CB4(void);
void fn_1_1DDC(struct GameObj_s *thisP);
void fn_1_1E18(struct GameObj_s *thisP);
u8 fn_1_2098(struct GameObj_s *thisP);
void fn_1_20E8(void);
void fn_1_20EC(struct GameObj_s *thisP);
void fn_1_2120(struct GameObj_s *thisP);
struct SubHolder_s *fn_1_2154(struct SubHolder_s *thisP, s16 del);
MODELHOLDERREF *fn_1_21E0(MODELHOLDERREF *thisP, s16 del);
void fn_1_2238(REGISTRY *b, struct PmBound_s *bound, s32 key);
BASEOBJ *fn_1_22E8(BASEOBJ *thisP, s16 del);
void fn_1_2354(void *thisP, s32 a1);
void fn_1_23A0(void);
f64 FrameScale(f64 sec);
s32 MulSixty(s32 sec);
void fn_1_243C(void);
void fn_1_2444(void);
CHARLIST *fn_1_244C(CHARLIST *thisP);
INTVEC *fn_1_24EC(INTVEC *thisP, s16 del);
INTVEC *fn_1_2580(INTVEC *thisP, s16 del);
CHARLIST *fn_1_260C(CHARLIST *thisP, s16 del);
void fn_1_26E8(CHARLIST *thisP);
INTVEC *fn_1_284C(INTVEC *thisP, s16 del);
INTVEC *fn_1_28E0(INTVEC *thisP, s16 del);
void fn_1_296C(void *obj);
void fn_1_2994(CHARLIST *thisP);
CHARLIST *fn_1_2AB4(CHARLIST *thisP, s16 del);
MDLOBJ *fn_1_2B10(MDLOBJ *thisP, s32 dataNum);
MDLOBJ *fn_1_2C90(MDLOBJ *thisP, s16 del);
void fn_1_2D10(MDLOBJ *thisP);
void fn_1_2D98(MDLOBJ *thisP, u32 mot, u8 flag, f32 blend);
void fn_1_2E2C(MDLOBJ *thisP, u8 unused);
void fn_1_2E88(MDLOBJ *thisP, u8 flag);
void fn_1_2F34(MDLOBJ *thisP, u8 flag);
LIGHTMDL *fn_1_2FE0(LIGHTMDL *thisP, s32 dataNum, Vec *pos);
LIGHTMDL *fn_1_3250(LIGHTMDL *thisP, s16 del);
void fn_1_32C4(LIGHTMDL *thisP, u32 mot, u8 flag, f32 blend);
void fn_1_3354(LIGHTMDL *thisP);
void fn_1_33E4(LIGHTMDL *thisP);
void *fn_1_3474(struct LightSet_s *thisP);
LIGHTSET *fn_1_3860(LIGHTSET *thisP, s16 del);
void fn_1_38DC(void);
void fn_1_38E0(LIGHTSET *thisP);
void fn_1_39AC(LIGHTSET *thisP);
LIGHTHOLDER *fn_1_3A78(LIGHTHOLDER *h, s16 del);
void fn_1_3B08(void *obj);
void fn_1_3B34(s32 *dst, s32 val);
void fn_1_3B3C(void);
void fn_1_3B44(void);
void ObjectSetup(void);
void fn_1_3BA4(void);
struct CamObj_s *fn_1_3C24(struct CamObj_s *thisP);
MODELREF *fn_1_3E04(MODELREF *thisP, s16 del);
void fn_1_3E64(void *thisP);
void fn_1_3EAC(void);
void fn_1_3EB0(struct CamObj_s *thisP);
void fn_1_3EE0(Vec *dst, struct CamObj_s *cam);
struct CamObj_s *fn_1_3EFC(struct CamObj_s *thisP, s16 del);
void *fn_1_3F9C(void *thisP, s16 del);
void *fn_1_3FF8(struct GameState_s *thisP);
INTVEC *fn_1_4674(INTVEC *thisP, s16 del);
INTVEC *fn_1_4708(INTVEC *thisP, s16 del);
struct GameState_s *fn_1_4794(struct GameState_s *thisP, s16 del);
void fn_1_48C4(void *thisP);
void fn_1_4914(void);
void fn_1_4918(struct GameState_s *thisP);
void fn_1_5064(void);
void fn_1_5068(void);
void fn_1_506C(struct GameState_s *thisP);
void fn_1_5264(struct GameState_s *thisP);
void fn_1_54B4(struct GameState_s *thisP);
void fn_1_5528(struct GameState_s *thisP, struct EvMsg_s *msg);
void fn_1_573C(struct GameState_s *thisP, struct EvMsg_s *msg);
void fn_1_57A8(struct GameState_s *thisP);
s32 *fn_1_5820(struct IntVec_s *thisP, u32 idx);
INTVEC *fn_1_5898(INTVEC *v, INTVEC *src);
BASEOBJ *fn_1_5914(BASEOBJ *thisP, s16 del);
void fn_1_5980(INTVEC *v, s32 *first, s32 *last, u8 *tag);
void *fn_1_5B1C(void **thisP, s16 del);
CTRLHOLDER *fn_1_5B74(register CTRLHOLDER *thisP, s16 del);
CTRLHOLDER *fn_1_5BF0(CTRLHOLDER *thisP, s16 del);
void *fn_1_5C6C(void *thisP, s16 del);
void fn_1_5CC8(REGISTRY *reg, s32 *src, s32 key);
void fn_1_5D78(void *thisP, s32 a1);
struct McObj_s *fn_1_5DC4(struct McObj_s *thisP);
INTVEC *fn_1_62B4(INTVEC *thisP, s16 del);
INTVEC *fn_1_6348(INTVEC *thisP, s16 del);
struct McObj_s *fn_1_63D4(struct McObj_s *thisP, s16 del);
void fn_1_64EC(MCCTX *ctx);
void fn_1_659C(MCCTX *ctx);
void fn_1_665C(void *thisP);
void fn_1_66A4(void);
void fn_1_66A8(void);
void fn_1_66AC(void);
void fn_1_66D4(struct McObj_s *thisP, struct EvMsg_s *msg);
void fn_1_67E0(struct McObj_s *thisP, s32 player);
void fn_1_68E4(struct McObj_s *thisP, s32 idx);
INTVEC *fn_1_6AB4(INTVEC *thisP, s16 del);
void fn_1_6B38(S16VEC *v, u16 *pos, u32 n, u16 *val);
BASEOBJ *fn_1_6EE8(BASEOBJ *thisP, s16 del);
void *fn_1_6F54(void *thisP, s16 del);
void fn_1_6FB0(REGISTRY *reg, DELEGATE *src, s32 key);
void fn_1_7060(void *thisP, s32 a1);
ANIMDATA *fn_1_70AC(s32 dataNum);
struct Root1_s *fn_1_70F8(struct Root1_s *thisP);
ENGOBJ *fn_1_7258(ENGOBJ *thisP, s16 del);
void fn_1_72BC(struct Root1_s *thisP, s32 *p14, s32 *pframes, s32 *p18);
void fn_1_73BC(ROOT1 *thisP);
void fn_1_73F4(ROOT1 *thisP);
void fn_1_749C(void);
u8 fn_1_74A0(struct Root1_s *thisP);
struct HolderObj_s *fn_1_75F4(struct HolderObj_s *thisP, s32 idx, s16 bank, s16 mdl, Vec *pos);
struct HolderObj_s *fn_1_7810(struct HolderObj_s *thisP, s16 del);
void fn_1_78B0(void);
void fn_1_78B4(struct HolderObj_s *thisP, s32 v, u8 flag);
void fn_1_7A38(struct HolderObj_s *thisP, s32 a0, s32 b0);
struct Root0_s *fn_1_7AF0(struct Root0_s *thisP);
struct Root0_s *fn_1_849C(struct Root0_s *thisP, s16 del);
void fn_1_85C0(struct Root0_s *thisP);
void fn_1_8754(void);
void fn_1_8758(struct Root0_s *thisP);
void fn_1_8820(ROOT0 *thisP, s32 idx);
void fn_1_8B1C(ROOT0 *thisP, s32 i);
void fn_1_8BE4(void);
void fn_1_8BE8(void);
void fn_1_8BEC(struct Root0_s *thisP);
void fn_1_8C88(struct Root0_s *thisP);
void fn_1_8CF4(ROOT0 *thisP, s32 a, s32 frames, s32 c);
void fn_1_8E94(ROOT0 *thisP, s32 i, s32 t);
void *fn_1_91AC(struct ModelHolder_s *thisP, s16 del);
CTRLHOLDER *fn_1_9228(CTRLHOLDER *thisP, s16 del);
void fn_1_92A4(void *obj);
CTRLHOLDER *fn_1_92D0(CTRLHOLDER *thisP, s16 del);
void fn_1_934C(s32 *dst, s32 val);
void *fn_1_9354(void *thisP, s16 del);
void fn_1_93B0(REGISTRY *reg, DELEGATE *src, s32 key);
void fn_1_9460(void *thisP, s32 a1);
BASEOBJ *fn_1_94AC(BASEOBJ *thisP, s16 del);
struct SelObj_s *fn_1_9518(struct SelObj_s *thisP);
struct SelObj_s *fn_1_96D8(struct SelObj_s *thisP, s16 del);
void fn_1_9760(struct SelObj_s *thisP);
void fn_1_9888(void);
void fn_1_988C(struct SelObj_s *thisP);
void fn_1_9940(struct SelObj_s *thisP);
void fn_1_99E0(struct SelObj_s *thisP, struct EvMsg_s *msg);
struct EffObj_s *fn_1_9A3C(struct EffObj_s *thisP, s32 num);
struct EffObj_s *fn_1_9B80(struct EffObj_s *thisP, s16 del);
void fn_1_9C08(struct EffObj_s *e);
void fn_1_9DEC(struct EffObj_s *e);
CTRLHOLDER *fn_1_A114(CTRLHOLDER *thisP);
CTRLHOLDER *fn_1_A33C(CTRLHOLDER *thisP, s16 del);
void fn_1_A3A0(CTRLHOLDER *thisP);
void *fn_1_A700(void *thisP, s16 del);
CTRLHOLDER *fn_1_A75C(CTRLHOLDER *thisP, s16 del);
void fn_1_A7D8(void *obj);
void fn_1_A804(s32 *dst, s32 val);
void fn_1_A80C(REGISTRY *reg, DELEGATE *src, s32 key);
BASEOBJ *fn_1_A8BC(BASEOBJ *thisP, s16 del);
void fn_1_A928(void *thisP, s32 a1);
WINOBJ *fn_1_A974(WINOBJ *thisP, INTVEC *src);
WINOBJ *fn_1_AB10(WINOBJ *thisP, s16 del);
void fn_1_ABC0(void *thisP);
void fn_1_AC08(void);
void fn_1_AC0C(void);
void fn_1_AC10(void);
void fn_1_AC14(void);
void fn_1_AC18(void);
void fn_1_AC1C(WINOBJ *thisP);
void fn_1_AD40(WINOBJ *thisP, WINMSG *m);
void fn_1_AF3C(WINOBJ *thisP);
void fn_1_AFDC(INTVEC *out, INTVEC *src);
void fn_1_B070(INTVEC *out, s32 *volatile first, s32 *volatile last, u8 *a);
void fn_1_B1AC(BLENDV *v, f32 b, s32 mode);
void fn_1_B1F0(BLENDV *v, s32 mode, f32 a, f32 b);
void *fn_1_B224(CHRSLOT *owner, s32 idx);
CHRSLOT *fn_1_B2F4(CHRSLOT *thisP, s32 slot);
CHRSLOT *fn_1_B7A4(CHRSLOT *thisP, s16 del);
void fn_1_B85C(CHRSLOT *thisP, u32 mot, u8 flag, f32 blend);
void fn_1_B8EC(CHRSLOT *thisP);
void fn_1_B96C(void);
void fn_1_B970(CHRSLOT *thisP);
void fn_1_BB04(CHRSLOT *thisP);
void fn_1_BC70(CHRSLOT *thisP);
void fn_1_BD40(CHRSLOT *thisP);
void fn_1_BE90(CHRSLOT *thisP);
void fn_1_BF2C(CHRSLOT *thisP);
void fn_1_C064(CHRSLOT *thisP);
void fn_1_C14C(CHRSLOT *thisP);
void fn_1_C1F8(CHRSLOT *thisP);
void fn_1_C23C(CHRSLOT *thisP);
void fn_1_C30C(CHRSLOT *thisP);
void fn_1_C3C0(CHRSLOT *thisP);
void fn_1_C474(struct ChrSlot_s *thisP);
void fn_1_C4F4(CHRSLOT *thisP);
void fn_1_C574(CHRSLOT *thisP);
void fn_1_C5CC(CHRSLOT *thisP);
void fn_1_C610(CHRSLOT *thisP);
MODELREF **fn_1_C694(MODELREF **thisP);
MODELREF **fn_1_C774(MODELREF **thisP, s16 del);
f32 fn_1_C810(MODELREF **h);
u8 fn_1_C85C(MODELREF **h, s32 idx, Vec *pos, Vec *rot);
f32 fn_1_C93C(Vec *v);
s32 fn_1_C994(f32 *cur, f32 *tgt, f32 *rate);
CTRLHOLDER *fn_1_CCE0(CTRLHOLDER *thisP, s16 del);
void *fn_1_CD5C(void *thisP, s16 del);
void fn_1_CDB8(REGISTRY *reg, s32 *src, s32 key);
void *fn_1_CE68(void *thisP, s16 del);
void fn_1_CED4(void *thisP, s32 a1);
void fn_1_CF20(void);
HU3D_CAMERA *fn_1_CFA0(u16 mask);
struct SndView_s *fn_1_D004(u16 mask);
f32 fn_1_D068(Vec *pos, Vec *out, HU3D_CAMERA *cam, SNDVIEW *view);
s32 fn_1_D1BC(f32 dist);
s16 fn_1_D2B0(f32 *x, s32 *range);
s32 fn_1_D3A0(s32 seId);
void fn_1_D3C8(s32 seId);
void fn_1_D3F0(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_D41C(void);
void fn_1_D420(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_D480(s32 layout);
s32 fn_1_D8A8(u16 mask, Vec *pos);
s16 fn_1_DA2C(u16 mask, Vec *pos);
void fn_1_DCC4(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_E0A4(u16 mask, s32 id, Vec *pos);
void fn_1_E364(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_E62C(u16 mask, s32 id, Vec *pos);
void fn_1_EA24(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_EE24(u16 mask, s32 id, Vec *pos);
void fn_1_F0F4(u16 mask, s32 id, Vec *pos);
s32 fn_1_F3B4(u16 mask, s32 id, Vec *pos);
void fn_1_F554(u16 mask, s32 charNo, Vec *pos);
void fn_1_F6EC(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_FB38(s32 id, s16 pitch);
void fn_1_FB70(void);
TREE *fn_1_FBF0(TREE *m, s16 del);
void fn_1_FC74(void);
ANIMDATA *fn_1_FD10(s32 id);
void fn_1_FDD0(void);
void fn_1_FE50(void);
void fn_1_FEEC(s32 *ids, s32 count);
ANIMDATA *fn_1_FFDC(s32 id);
void fn_1_100B8(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
TREE *fn_1_10200(TREE *m, s16 del);
TREEPAIR *fn_1_1027C(TREE *m, s32 *key);
TREENODE **fn_1_103A4(TREENODE **out, TREE *m, s32 *key);
void fn_1_104B0(TREE *m, TREENODE *n);
void *fn_1_10910(TREE *m);
void *fn_1_10918(void *a);
void fn_1_1091C(TREE *m, u8 *cmp, u8 *alloc);
TREENODE *fn_1_1095C(TREE *m, TREENODE *parent, u8 left, u8 upd, TREEPAIR *pair);
void fn_1_10AC4(TREENODE *x, TREENODE *root);
void fn_1_10F04(TREENODE *x, TREENODE **root);
void fn_1_10FCC(TREENODE *x, TREENODE **root);
void *fn_1_11094(void *thisP, s16 del);
void fn_1_110F0(void *a);
void fn_1_110F4(void *a);
void fn_1_110F8(void *unused, void *ptr, s32 n);
void fn_1_11120(void *alloc, void *p);
void *fn_1_11124(s32 size);
void fn_1_111A8(void);
s32 fn_1_11274(PTMF *m);
s32 fn_1_112A4(s32 *a, s32 *b);
void fn_1_112E0(void);
void fn_1_11314(void);
void fn_1_11348(void);
void fn_1_11370(void);
s32 *fn_1_11398(s32 base, s32 *src, s32 *dst);
void *__nw__FUl(u32 size);
void *__nwa__FUl(u32 size);
void __dl__FPv(void *ptr);
void fn_1_11520(void *ptr);
void *fn_1_11584(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_11618(void *mem, s32 size);
void fn_1_11668(OPHEAP *h, void *p);
void fn_1_1174C(OPHEAP *h, HEAPBLK *blk);
void fn_1_11790(OPHEAP *h, void *base, s32 size);
void *fn_1_11808(OPHEAP *h, u32 n);
HEAPBLK *fn_1_11870(OPHEAP *h, s32 size);
void fn_1_118C8(LOOK *look, f32 pitch, f32 yaw);
void fn_1_1198C(LOOK *look, f32 pitch);
void fn_1_11BE4(LOOK *look, f32 roll);
void fn_1_11C50(LOOK *look);
void fn_1_11CAC(LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_11D54(LOOK *look, Mtx m);
void fn_1_11DA8(LOOK *look, Vec *v);
void fn_1_11E10(LOOK *look, Vec *d);
void fn_1_11E64(struct Look_s *look);
void fn_1_11EF8(LOOK *look, Vec *pos);
void fn_1_11F64(LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_1201C(CAMENT *e, u16 bit);
void fn_1_1205C(CAMENT *e, u16 bit);
void fn_1_1209C(LOOK *look);

/* std::vector<T> header with an untyped buffer (capacity, size, buffer). */
typedef struct GenVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} GENVEC;

/* Camera solver object (0x78): result, view matrix, sphere centers and radii, then the fitted box. */
typedef struct Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ GENVEC a; /* Vec[] sphere centers */
    /* 0x40 */ GENVEC b; /* f32[] sphere radii */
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
} SOLVE;

/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} SPHERE;

/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} VPORT;

/* Camera motion object: a model record (s16 handle at +0) with an engine object base at +4 and a camera motion id. */
typedef struct CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ ENGOBJ base;
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} CAMMOTION;

void fn_1_13BA0(GENVEC *v, u32 n); /* 0x13BA0 */
void fn_1_13478(GENVEC *v, u32 n); /* 0x13478 */
void fn_1_135AC(GENVEC *v, Vec *pos, u32 n, Vec *val); /* 0x135AC */
s32 fn_1_12678(SOLVE *s, LOOK *look, GENVEC *arr); /* 0x12678 */
void fn_1_12840(SOLVE *s, void *b); /* 0x12840 */
void fn_1_129E0(SOLVE *s); /* 0x129E0 */
void fn_1_12CB8(SOLVE *s); /* 0x12CB8 */
void fn_1_12D8C(SOLVE *s, void *b); /* 0x12D8C */
void fn_1_1309C(SOLVE *s, LOOK *look); /* 0x1309C */
void fn_1_125E8(SOLVE *s, LOOK *look, void *b, GENVEC *arr); /* 0x125E8 */
GENVEC *fn_1_13E20(GENVEC *v, s16 del); /* 0x13E20 */
f32 fn_1_120D4(LOOK *look, void *b, GENVEC *list); /* 0x120D4 */
SOLVE *fn_1_121A0(SOLVE *s, s16 del); /* 0x121A0 */
INTVEC *fn_1_1226C(INTVEC *thisP, s16 del); /* 0x1226C */
INTVEC *fn_1_12300(INTVEC *thisP, s16 del); /* 0x12300 */
void fn_1_13380(GENVEC *v, u32 n, s32 *valp); /* 0x13380 */
f32 fn_1_1238C(LOOK *look, void *b, void *target); /* 0x1238C */
INTVEC *fn_1_124C8(INTVEC *thisP, s16 del); /* 0x124C8 */
INTVEC *fn_1_1255C(INTVEC *thisP, s16 del); /* 0x1255C */
void fn_1_13164(VPORT *v); /* 0x13164 */
void fn_1_131F8(VPORT *v, u16 bit); /* 0x131F8 */
void fn_1_13270(VPORT *v, u16 bit); /* 0x13270 */
void *fn_1_132C8(GENVEC *v, s16 del); /* 0x132C8 */
void *fn_1_13328(GENVEC *v, s16 del); /* 0x13328 */
void fn_1_209DC(MODELREF *thisP, f32 speed, u8 inFrames); /* 0x209DC */
void fn_1_13FEC(CAMMOTION *thisP, u16 bit); /* 0x13FEC */
CAMMOTION *fn_1_13EC4(CAMMOTION *thisP, s32 dataNum, u16 bit); /* 0x13EC4 */
CAMMOTION *fn_1_13F5C(CAMMOTION *thisP, s16 del); /* 0x13F5C */
s32 fn_1_14128(CAMMOTION *thisP); /* 0x14128 */
void fn_1_14078(CAMMOTION *thisP, u16 bit); /* 0x14078 */
void fn_1_140D4(CAMMOTION *thisP); /* 0x140D4 */
f32 fn_1_20940(MODELREF *thisP); /* 0x20940 */
f32 fn_1_20854(MODELREF *thisP); /* 0x20854 */
f32 fn_1_1415C(CAMMOTION *thisP); /* 0x1415C */
u8 fn_1_20B84(MODELREF *thisP); /* 0x20B84 */
void fn_1_141D4(CAMMOTION *thisP); /* 0x141D4 */
MODELREF *fn_1_14244(MODELREF *thisP, s16 del); /* 0x14244 */
void *fn_1_14328(MOTVEC *v, s16 del); /* 0x14328 */
void *fn_1_14388(MOTVEC *v, s16 del); /* 0x14388 */
CHAR *fn_1_143E0(CHAR *c); /* 0x143E0 */
void fn_1_1454C(CHAR *c, s16 del, s32 id); /* 0x1454C */
void fn_1_14590(CHAR *c, u32 key); /* 0x14590 */
void fn_1_146D8(CHAR *c, u32 key, u32 attr); /* 0x146D8 */
void fn_1_14898(CHAR *c, u32 key, u16 attr); /* 0x14898 */
void fn_1_148D4(CHAR *c, f32 time); /* 0x148D4 */
f32 fn_1_14910(CHAR *c); /* 0x14910 */
f32 fn_1_1497C(CHAR *c); /* 0x1497C */
u8 fn_1_149B0(CHAR *c); /* 0x149B0 */
s32 fn_1_149F4(CHAR *c); /* 0x149F4 */
void fn_1_14A30(CHAR *c, u32 key); /* 0x14A30 */
void fn_1_14A84(CHAR *c); /* 0x14A84 */
void fn_1_14ACC(CHAR *c); /* 0x14ACC */
void fn_1_154C4(LOOK *dst, LOOK *src); /* 0x154C4 */
void fn_1_17640(EVMAP *m, u8 *cmp, u8 *cmp2); /* 0x17640 */
void fn_1_19BBC(GENVEC *qv, QENT *first, QENT *last, u8 *a); /* 0x19BBC */
void fn_1_1A888(QENT *first, QENT *last, u8 *cmp); /* 0x1A888 */
PQ *fn_1_1A558(PQ *v, u8 *cmp, GENVEC *src); /* 0x1A558 */
EVHUB *fn_1_15524(EVHUB *p); /* 0x15524 */
void *fn_1_155DC(void *p, s16 del); /* 0x155DC */
void *fn_1_15644(PQ *v, s16 del); /* 0x15644 */
void fn_1_13DC4(VEC3VEC *v);
void fn_1_14234(void);
void fn_1_1423C(void);
CHAR *fn_1_1429C(CHAR *c, s32 id, s32 kind);
CHAR *fn_1_14438(CHAR *c, s16 del);
void fn_1_14620(CHAR *c, u32 *keys, s32 n);
void fn_1_147A8(void *model, s32 anim, f32 a, f32 b, s32 flags);
s32 fn_1_14B14(s32 *p, s32 v);
s16 fn_1_14B28(struct Char_s *c, u32 key);
void fn_1_14CBC(MOTENT *it, MOTENT *last, KILLFN *f);
void fn_1_14D34(struct MotVec_s *v, struct MotEnt_s *pos, u32 n, struct MotEnt_s *val);
MOTVEC *fn_1_1536C(MOTVEC *v, s16 del);
void fn_1_153F8(VECENTVEC *v);
void fn_1_15454(void);
void fn_1_15458(void);
struct LookEx_s *fn_1_1545C(struct LookEx_s *p);
void fn_1_154C0(void);
PQ *fn_1_156A4(PQ *v, s16 del);
EVMAP *fn_1_156FC(EVMAP *m, s16 del);
u8 *fn_1_15780(u8 *p, s16 del);
void fn_1_1584C(EVMAP *m, s32 key, FUNCTOR *f);
EVPAIR *fn_1_159F8(EVPAIR *p, s16 del);
EVPAIR *fn_1_15A8C(EVPAIR *p, s16 del);
void fn_1_15B20(EVMAP *m, void *f);
void *fn_1_15BB0(void *self);
void *fn_1_15C84(void *self, s16 del);
void fn_1_15D88(void);
void fn_1_15E58(EVHUB *hub, EVMSG *mp);
s32 fn_1_16020(struct Functor_s *volatile f, void *volatile arg);
void fn_1_16060(EVMSG *msg, f32 delay);
void fn_1_162DC(FUNCTOR *f);
FUNCTOR *fn_1_162F8(FUNCTOR *p, s16 del);
void fn_1_163E4(FUNCTOR *f, s32 key);
void fn_1_16438(s32 a, s32 b, s32 *c, f32 delay);
void fn_1_166FC(s32 a, s32 b, f32 delay);
EVMAP *fn_1_169B4(EVMAP *m, s16 del);
TREE *fn_1_16A30(TREE *m, s16 del);
u8 fn_1_16AAC(FNSET *s, FUNCTOR **key);
struct EvNode_s **fn_1_16B48(struct EvNode_s **out, struct EvMap_s *m, s32 *key);
void fn_1_16C54(void *itp);
void fn_1_16D0C(EVMAP *m, EVNODE *n);
void *fn_1_174D4(void *thisP);
void *fn_1_174DC(void *a);
void *fn_1_174E0(void *thisP);
void *fn_1_174E8(void *a);
EVINS *fn_1_174EC(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_17680(TREE *m, TREENODE *n);
FNINS *fn_1_17AE0(FNINS *out, FNSET *s, FUNCTOR **key);
FNSET *fn_1_17C1C(FNSET *dst, FNSET *src);
void fn_1_17D20(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_17D60(FNNODE **out, FNSET *s, FUNCTOR **key);
EVNODE *fn_1_17E48(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_17F88(FNSET *s, FNNODE *parent, u8 left, u8 upd, FUNCTOR **key);
FNNODE *fn_1_180D4(FNSET *dst, FNNODE *src);
void fn_1_187C4(u32 *p, u8 red);
void fn_1_187F0(FNNODE *n, u8 red);
u8 fn_1_1881C(FNNODE *n);
void fn_1_1884C(u32 *p, u32 v);
void fn_1_18860(FNSET *s, FNNODE **it);
void fn_1_1899C(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_1977C(EVPAIR *out, s32 key, FNSET *set);
TREE *fn_1_197D4(TREE *m, s16 del);
s32 *fn_1_19858(s32 *thisP, s16 del);
f32 fn_1_198B4(f32 frame);
void fn_1_198CC();
void fn_1_198D0();
void *fn_1_198D4(void *p);
void fn_1_198D8();
void fn_1_198DC();
void fn_1_198E0(void *unused, void *ptr, s32 n);
void fn_1_19908(void *a, void *b);
void fn_1_1990C(void *unused, void *ptr, s32 n);
void fn_1_19934(void *alloc, void *elem);
void fn_1_19960(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_199B4(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_19A00(FNSET *dst, FNSET *src);
void fn_1_19A3C(void *alloc, s32 *dst, s32 *src);
void *fn_1_19A70(void *alloc, u32 n);
PQ *fn_1_19AD4(PQ *v, s16 del);
void fn_1_19B60(PQ *v);
void fn_1_19D3C(PQ *v, QENT *pos, u32 n, QENT *val);
void fn_1_1A440(PQ *qv);
void fn_1_1A4C4(PQ *qv, QENT *ent);
void fn_1_1A63C(QENT *first, QENT *last, u8 *cmp);
void fn_1_1A764(QENT *first, QENT *last, u8 *cmp);
void fn_1_1AA10(QENT *first, s32 len, s32 hole, QENT *val, u8 *cmp);
s32 fn_1_1AAFC(s32 a, s32 b);
void fn_1_1AB04(char *msg);
REGISTRY *fn_1_1AB40(REGISTRY *self, s32 key);
REGISTRY *fn_1_1ABD4(REGISTRY *self, s16 del);
void fn_1_1AD14(REGISTRY *self, void *obj, s32 key);
void fn_1_1AD7C(REGISTRY *b, s32 *ev);
void *fn_1_1AE24(TREE **pp, s16 del);
TREE *fn_1_1AEC4(TREE *m, s16 del);
void fn_1_1AF48(void *unused, void *ptr, s32 n);
void fn_1_1AF70(void *alloc, void *p);
TREE *fn_1_1AF74(TREE *m, s16 del);
void fn_1_1AFF0(TREENODE **out, TREE *m, s32 *key);
void fn_1_1B088(TREENODE **out, TREE *m, s32 *key);
void fn_1_1B120(TREE *m, TREENODE *n);
void *fn_1_1B580(void *thisP);
void *fn_1_1B588(void *a);
void fn_1_1B58C(TREENODE **out, TREE *m, TREEPAIR *pair);
void fn_1_1B660(TREE *m, u8 *cmp, u8 *cmp2);
TREENODE *fn_1_1B6A0(TREE *m, TREENODE *parent, u8 left, u8 upd, TREEPAIR *pair);
void fn_1_1B808(void *a);
void fn_1_1B80C(void *a);
void *fn_1_1B810(struct EngObj_s *thisP, s32 type);
LNODE *fn_1_1B894(LNODE *v, s16 del);
ENGOBJ *fn_1_1B8EC(ENGOBJ *thisP, s16 del);
struct EngReg_s *fn_1_1B958(struct EngReg_s *thisP);
TREE *fn_1_1B9E4(TREE *m, s16 del);
void *fn_1_1BA68(struct EngReg_s *thisP, s16 del);
void fn_1_1BC94(struct EngReg_s *reg, struct EngObj_s *obj);
void fn_1_1BD7C(ENGOBJV *obj);
void fn_1_1BDB0(struct EngReg_s *reg, TREEPAIR *pair);
void fn_1_1BF1C(void);
void fn_1_1C0CC(s32 key, void (*fn)(void));
void fn_1_1C1D4(s32 key, void (*fn)(void));
LNODE *fn_1_1C2DC(s32 key);
s32 fn_1_1C368(s32 volatile key);
void fn_1_1C45C(s32 type, INTVEC *out);
TREE *fn_1_1C58C(TREE *m, s16 del);
TREE *fn_1_1C608(TREE *m, s16 del);
TREE *fn_1_1C68C(TREE *m, s16 del);
TREENODE **fn_1_1C708(TREENODE **out, TREE *m, s32 *key);
TREEPAIR *fn_1_1C814(TREE *m, s32 *key);
u8 fn_1_1C93C(TREE *m, s32 *key);
TREENODE **fn_1_1CA80(TREENODE **out, TREE *m, s32 *key);
void fn_1_1CB8C(TREE *m, TREENODE *n);
void *fn_1_1CFEC(void *thisP);
void *fn_1_1CFF4(void *a);
TREEINS *fn_1_1CFF8(TREEINS *out, TREE *m, TREEPAIR *pair);
void fn_1_1D14C(TREE *m, u8 *cmp, u8 *cmp2);
void fn_1_1D18C(TREE *m, TREENODE *n);
void *fn_1_1D5EC(void *thisP);
void *fn_1_1D5F4(void *a);
TREEINS *fn_1_1D5F8(TREEINS *out, TREE *m, TREEPAIR *pair);
void fn_1_1D74C(TREE *m, u8 *cmp, u8 *cmp2);
TREENODE *fn_1_1D78C(TREE *m, TREENODE *parent, u8 left, u8 upd, TREEPAIR *pair);
TREENODE *fn_1_1D8F4(TREE *m, TREENODE *parent, u8 left, u8 upd, TREEPAIR *pair);
void fn_1_1DA5C(TREE *m, TREENODE **it);
s32 *fn_1_1DB98(s32 *thisP, s16 del);
void fn_1_1DBF4(LNODE *list, void (*fn)(void *obj));
LNODE *fn_1_1DCE4(LNODE *v, s16 del);
void fn_1_1DD3C();
void fn_1_1DD40();
void fn_1_1DD44();
void fn_1_1DD48();
void fn_1_1DD4C(void *unused, void *ptr, s32 n);
void fn_1_1DD74();
void fn_1_1DD78(void *unused, void *ptr, s32 n);
void fn_1_1DDA0();
void fn_1_1DDA4(void **node);
void *fn_1_1DDB0(LNODE *n, s16 del);
void fn_1_1DE14(LNODE *n);
void fn_1_1DE38(LNODE *n, LNODE *pos);
void fn_1_1DE68(LNODE *n, LNODE *pos);
void fn_1_1DE98(LNODE *thisP, LNODE *other);
void fn_1_1DF20(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1DFD8(LSNCMP cmp, LSN *head);
LSN *fn_1_1E680(LSN *a);
LSN *fn_1_1E6D4(LSNCMP cmp, LSN *a, LSN *b);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *shell, s32 objMax, s32 prio);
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
void fn_1_1F118(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
GAMESHELL *GameShell_Release(GAMESHELL *thisP, s16 del);
void GameShell_InitTimes(void);
void fn_1_1F2B8(void);
void fn_1_1F2BC(MODELREF *thisP);
MODELREF *fn_1_1F338(MODELREF *thisP, void *data);
MODELREF *fn_1_1F3D4(MODELREF *thisP, s32 dataNum);
void fn_1_1F418(MODELREF *thisP, s32 dataNum);
MODELREF *fn_1_1F4B8(MODELREF *thisP, void *hook);
s32 fn_1_1F554(s32 n);
CHAR *fn_1_1F5C0(CHAR *thisP, s32 charNo, s32 kind);
MODELREF *fn_1_1F6D4(MODELREF *thisP, MODELREF *volatile src);
MODELREF *fn_1_1F784(MODELREF *thisP, MODELREF *volatile src);
void fn_1_1F838(MODELREF *thisP, s16 id);
void fn_1_1F880(MODELREF *thisP, u32 attr);
void fn_1_1F8B8(MODELREF *thisP, u32 attr);
u32 fn_1_1F8F0(MODELREF *thisP);
void fn_1_1F924(MODELREF *thisP, f32 *src);
void fn_1_1F9A0(MODELREF *thisP, Vec *v);
Vec *fn_1_1F9E8(MODELREF *thisP, Vec *v);
void fn_1_1FA30(MODELREF *thisP, Vec *v);
Vec *fn_1_1FA78(MODELREF *thisP, Vec *v);
void fn_1_1FAC0(MODELREF *thisP, f32 y);
f32 fn_1_1FB10(MODELREF *thisP);
void fn_1_1FB4C(MODELREF *thisP, Vec *v);
void fn_1_1FB94(MODELREF *thisP, f32 s);
void fn_1_1FBDC(MODELREF *thisP, f32 lvl);
void fn_1_1FC14(MODELREF *thisP, s16 layer);
void fn_1_1FC4C(MODELREF *thisP, u16 bit);
u8 fn_1_1FC84(MODELREF *thisP, u16 bit);
void fn_1_1FCD0(MODELREF *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_1FD38(MODELREF *thisP, u8 dynamicF);
void fn_1_1FD7C(MODELREF *thisP, Vec *v);
void fn_1_1FDC0(MODELREF *thisP, void *p);
Mtx *fn_1_1FDE0(MODELREF *thisP);
void fn_1_1FE00(MODELREF *thisP, Mtx src);
void fn_1_1FE68(MODELREF *thisP, char *objName, Mtx mtx);
HSF_OBJECT *fn_1_1FEAC(MODELREF *thisP, const char *name);
void fn_1_1FEF8(MODELREF *thisP, INTVEC *out);
void fn_1_1FFA4(MODELREF *thisP, INTVEC *out, char *name);
INTVEC *fn_1_2003C(INTVEC *thisP, s16 del);
INTVEC *fn_1_200D0(INTVEC *thisP, s16 del);
void fn_1_2015C(MODELREF *thisP, INTVEC *out, GENVEC *names);
void fn_1_202D8(s16 *modelId);
void fn_1_20308(MODELREF *thisP, char *objName);
void fn_1_2036C(MODELREF *thisP, char *objName);
void fn_1_203D0(s16 *modelId);
void fn_1_20400(s16 *modelId);
void fn_1_20430(MODELREF *thisP, char *objName);
void fn_1_20468(s16 *modelId);
void fn_1_20498(MODELREF *thisP, char *objName);
void fn_1_204FC(MODELREF *thisP, char *objName);
void fn_1_2055C(MODELREF *thisP, char *objName);
void fn_1_205BC(MODELREF *thisP, char *objName);
void fn_1_20650(MODELREF *thisP, char *objName);
Vec *fn_1_206E4(MODELREF *thisP, char *objName, Vec *out);
void fn_1_20734(MODELREF *thisP, f32 t);
void fn_1_2076C(MODELREF *thisP, f32 t);
void fn_1_207A4(MODELREF *thisP, f32 t);
void fn_1_207DC(MODELREF *thisP, f32 start, f32 end);
f32 fn_1_208D8(MODELREF *thisP);
f32 fn_1_2090C(MODELREF *thisP);
f32 fn_1_20974(MODELREF *thisP);
f32 fn_1_209A8(MODELREF *thisP);
void fn_1_20AE4(MODELREF *thisP, f32 speed, u8 inFrames);
s32 fn_1_20BEC(MODELREF *thisP);
u8 fn_1_20D14(MODELREF *thisP);
void fn_1_20D58(s16 *modelId);
void fn_1_20D88(s16 *modelId);
void fn_1_20DB8(MODELREF *thisP, char *objName, u32 attr);
void fn_1_20DF8(MODELREF *thisP, char *objName, s16 hookMdl);
void fn_1_20E38(s16 *modelId);
void fn_1_20E68(MODELREF *thisP, char *objName, s16 dst);
void fn_1_20EBC(void);
void fn_1_20ED0(void);
void **fn_1_20EE4(GENVEC *v, void **it);
MDLOBJ *fn_1_20F74(MDLOBJ *thisP, s32 dataNum);
MOTVEC *fn_1_20FE0(MOTVEC *v, s16 del);
MOTVEC *fn_1_21040(MOTVEC *v, s16 del);
MDLOBJ *fn_1_21098(MDLOBJ *thisP, MDLOBJ *src);
MDLOBJ *fn_1_21104(MDLOBJ *m, s16 del);
void fn_1_21190(MDLOBJ *thisP, s32 dataNum);
void fn_1_2122C(MDLOBJ *thisP, u32 *keys, s32 n);
void fn_1_212F0(MDLOBJ *thisP, u32 key, u32 attr);
void fn_1_213E4(MDLOBJ *thisP, s32 key, f32 a, f32 b, s32 flags);
void fn_1_214F8(MDLOBJ *thisP, u32 key);
void fn_1_21570(MDLOBJ *thisP, u32 key, u32 attr);
void fn_1_21640(MDLOBJ *thisP, u32 key, u16 attr);
s32 fn_1_2167C(MODELREF *volatile thisP);
s32 fn_1_216C0(s32 *p, s32 v);
s16 fn_1_216D4(MDLOBJ *thisP, u32 key);
void fn_1_21850(MOTVEC *v, MOTENT *pos, u32 n, MOTENT *val);
MOTVEC *fn_1_21E88(MOTVEC *v, s16 del);
void fn_1_21F14(MOTVEC *v);
void fn_1_21F70(MT *r, u32 seed);
void fn_1_21FE4(MT *r, u32 *key, u32 len);
u32 fn_1_221A8(MT *r);
u32 fn_1_22334(struct Mt_s *r);
f32 fn_1_224CC(MT *r);
f32 fn_1_22690(MT *r);
f32 fn_1_22854(MT *r);
f64 fn_1_22A28(MT *r);
f32 fn_1_22DA0(MT *r);
CHAROBJ *fn_1_22F70(CHAROBJ *thisP, s32 slot, s32 kind);
CHAROBJ *fn_1_22FD8(CHAROBJ *thisP, s16 del);
void fn_1_23030(s32 *dst, s32 val);
s32 fn_1_23038(s32 *p);
s16 fn_1_230A0(s32 *player);
s16 fn_1_230BC(s32 *player);
s32 fn_1_230D8(s32 *player);
s16 fn_1_23104(s32 *player);
void fn_1_23120(s32 *self, s32 type, s32 time);
s32 fn_1_231F0(void);
u16 fn_1_233A8(void *p);
u16 fn_1_23458(void *p);
u16 fn_1_23508(void *p);
f32 fn_1_235B8(void *p);
f32 fn_1_23680(void *p);
f32 fn_1_23748(void *p);
f32 fn_1_23810(void *p);
f32 fn_1_238D8(void *p);
f32 fn_1_239A0(void *p);
u8 fn_1_23A68(void *p);
u8 fn_1_23B14(void *p);
u8 fn_1_23BC0(void *p);
u16 fn_1_23C6C(void *p);
u16 fn_1_23D18(void *p);
f32 fn_1_23DC4(CHAROBJ *o);
void fn_1_23E14(u8 on);
void fn_1_23E24(S16VEC *v, u32 n, u16 *valp);
void fn_1_23F20(u32 seed);
u32 fn_1_23F50(void);
s32 fn_1_23F78(s32 n);
f32 fn_1_23FD4(void);
f32 fn_1_23FFC(f32 scale);
f32 fn_1_24034(f32 a, f32 b);
void fn_1_24084(void);

#pragma dont_inline on
/* ===== Small functions (families of identical bodies), address order ===== */

/* empty virtual / callback */
void fn_1_71C(void)
{
}

/* empty virtual / callback */
void fn_1_1408(VIEW *thisP)
{
}

/* empty virtual / callback */
void fn_1_140C(VIEW *thisP)
{
}

/* empty virtual / callback */
void fn_1_1410(VIEW *thisP)
{
}

/* empty virtual / callback */
void fn_1_148C(void *thisP, void *msg)
{
}

/* empty virtual / callback */
void fn_1_1490(void *thisP, void *msg)
{
}

/* empty virtual / callback */
void fn_1_20E8(void)
{
}

/* empty virtual / callback */
void fn_1_38DC(void)
{
}

void fn_1_3B34(s32 *dst, s32 val)
{
    *dst = val;
}

/* empty virtual / callback */
void fn_1_3EAC(void)
{
}

/* empty virtual / callback */
void fn_1_4914(void)
{
}

/* empty virtual / callback */
void fn_1_5064(void)
{
}

/* empty virtual / callback */
void fn_1_5068(void)
{
}

/* empty virtual / callback */
void fn_1_66A4(void)
{
}

/* empty virtual / callback */
void fn_1_66A8(void)
{
}

/* empty virtual / callback */
void fn_1_749C(void)
{
}

/* empty virtual / callback */
void fn_1_78B0(void)
{
}

/* empty virtual / callback */
void fn_1_8754(void)
{
}

/* empty virtual / callback */
void fn_1_8BE4(void)
{
}

/* empty virtual / callback */
void fn_1_8BE8(void)
{
}

void fn_1_934C(s32 *dst, s32 val)
{
    *dst = val;
}

/* empty virtual / callback */
void fn_1_9888(void)
{
}

void fn_1_A804(s32 *dst, s32 val)
{
    *dst = val;
}

/* empty virtual / callback */
void fn_1_AC08(void)
{
}

/* empty virtual / callback */
void fn_1_AC0C(void)
{
}

/* empty virtual / callback */
void fn_1_AC10(void)
{
}

/* empty virtual / callback */
void fn_1_AC14(void)
{
}

/* empty virtual / callback */
void fn_1_AC18(void)
{
}

/* empty virtual / callback */
void fn_1_B96C(void)
{
}

/* empty virtual / callback */
void fn_1_D41C(void)
{
}

/* returns the member at +4 */
void *fn_1_10910(TREE *thisP)
{
    return (u8 *)thisP + 4;
}

/* empty virtual / callback */
void *fn_1_10918(void *a)
{
    return a;
}

/* empty virtual / callback */
void fn_1_110F0(void *a)
{
}

/* empty virtual / callback */
void fn_1_110F4(void *a)
{
}

/* operator delete wrapper (first argument unused) */
void fn_1_110F8(void *unused, void *ptr, s32 n)
{
    __dl__FPv(ptr);
}

/* empty virtual / callback */
void fn_1_11120(void *alloc, void *p)
{
}

/* empty virtual / callback */
void fn_1_15454(void)
{
}

/* empty virtual / callback */
void fn_1_15458(void)
{
}

/* empty virtual / callback */
void fn_1_154C0(void)
{
}

/* returns the member at +4 */
void *fn_1_174D4(void *thisP)
{
    return (u8 *)thisP + 4;
}

/* empty virtual / callback */
void *fn_1_174DC(void *a)
{
    return a;
}

/* returns the member at +4 */
void *fn_1_174E0(void *thisP)
{
    return (u8 *)thisP + 4;
}

/* empty virtual / callback */
void *fn_1_174E8(void *a)
{
    return a;
}

/* empty virtual / callback */
void fn_1_198CC()
{
}

/* empty virtual / callback */
void fn_1_198D0()
{
}

/* empty virtual / callback */
void *fn_1_198D4(void *p)
{
    return p;
}

/* empty virtual / callback */
void fn_1_198D8()
{
}

/* empty virtual / callback */
void fn_1_198DC()
{
}

/* operator delete wrapper (first argument unused) */
void fn_1_198E0(void *unused, void *ptr, s32 n)
{
    __dl__FPv(ptr);
}

/* empty virtual / callback */
void fn_1_19908(void *a, void *b)
{
}

/* operator delete wrapper (first argument unused) */
void fn_1_1990C(void *unused, void *ptr, s32 n)
{
    __dl__FPv(ptr);
}

/* operator delete wrapper (first argument unused) */
void fn_1_1AF48(void *unused, void *ptr, s32 n)
{
    __dl__FPv(ptr);
}

/* empty virtual / callback */
void fn_1_1AF70(void *alloc, void *p)
{
}

/* returns the member at +4 */
void *fn_1_1B580(void *thisP)
{
    return (u8 *)thisP + 4;
}

/* empty virtual / callback */
void *fn_1_1B588(void *a)
{
    return a;
}

/* empty virtual / callback */
void fn_1_1B808(void *a)
{
}

/* empty virtual / callback */
void fn_1_1B80C(void *a)
{
}

/* returns the member at +4 */
void *fn_1_1CFEC(void *thisP)
{
    return (u8 *)thisP + 4;
}

/* empty virtual / callback */
void *fn_1_1CFF4(void *a)
{
    return a;
}

/* returns the member at +4 */
void *fn_1_1D5EC(void *thisP)
{
    return (u8 *)thisP + 4;
}

/* empty virtual / callback */
void *fn_1_1D5F4(void *a)
{
    return a;
}

/* empty virtual / callback */
void fn_1_1DD3C()
{
}

/* empty virtual / callback */
void fn_1_1DD40()
{
}

/* empty virtual / callback */
void fn_1_1DD44()
{
}

/* empty virtual / callback */
void fn_1_1DD48()
{
}

/* operator delete wrapper (first argument unused) */
void fn_1_1DD4C(void *unused, void *ptr, s32 n)
{
    __dl__FPv(ptr);
}

/* empty virtual / callback */
void fn_1_1DD74()
{
}

/* operator delete wrapper (first argument unused) */
void fn_1_1DD78(void *unused, void *ptr, s32 n)
{
    __dl__FPv(ptr);
}

/* empty virtual / callback */
void fn_1_1DDA0()
{
}

/* empty virtual / callback */
void fn_1_1F118(void)
{
}

/* empty virtual / callback */
void fn_1_1F2B8(void)
{
}

void fn_1_23030(s32 *dst, s32 val)
{
    *dst = val;
}

/* ===== Small functions, hand written ===== */

extern void HuMCSelWinKill(void);
extern void HuMCListenerKill(void);

/* secondary base thunk: this -= 0x30, tail call fn_1_1E18 */
asm void fn_1_243C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_1E18
}

/* secondary base thunk: this -= 0x30, tail call fn_1_1BC4 */
asm void fn_1_2444(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_1BC4
}

void fn_1_296C(void *obj)
{
    fn_1_2994(obj);
}

void fn_1_3B08(void *obj)
{
    fn_1_3B34(obj, 0);
}

/* secondary base thunk: this -= 0x10, tail call fn_1_2D10 */
asm void fn_1_3B3C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_2D10
}

/* secondary base thunk: this -= 0x10, tail call fn_1_2C90 */
asm void fn_1_3B44(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_2C90
}

void fn_1_66AC(void)
{
    HuMCSessionClose();
    HuMCSelWinKill();
    HuMCListenerKill();
}

void fn_1_92A4(void *obj)
{
    fn_1_934C(obj, 0);
}

void fn_1_A7D8(void *obj)
{
    fn_1_A804(obj, 0);
}

s32 fn_1_D3A0(s32 seId)
{
    return HuAudFXPlay(seId);
}

void fn_1_D3C8(s32 seId)
{
    HuAudFXStop(seId);
}

/* secondary base thunk: this -= 0x4, tail call fn_1_141D4 */
asm void fn_1_14234(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_141D4
}

/* secondary base thunk: this -= 0x4, tail call fn_1_13F5C */
asm void fn_1_1423C(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_13F5C
}

/* compares the first word with v */
s32 fn_1_14B14(s32 *p, s32 v)
{
    return *p == v;
}

/* returns the second argument */
s32 fn_1_1AAFC(s32 a, s32 b)
{
    return b;
}

/* circular list node init */
void fn_1_1DDA4(void **node)
{
    node[0] = node;
    node[1] = node;
}

/* model wrapper: first member is the model id */
void fn_1_202D8(s16 *model)
{
    Hu3DModelShadowSet(*model);
}

/* model wrapper: first member is the model id */
void fn_1_203D0(s16 *model)
{
    Hu3DModelShadowReset(*model);
}

/* model wrapper: first member is the model id */
void fn_1_20400(s16 *model)
{
    Hu3DModelShadowMapSet(*model);
}

/* model wrapper: first member is the model id */
void fn_1_20468(s16 *model)
{
    Hu3DModelShadowMapReset(*model);
}

/* model wrapper: first member is the model id */
void fn_1_20D58(s16 *model)
{
    Hu3DMotionCalc(*model);
}

/* model wrapper: first member is the model id */
void fn_1_20D88(s16 *model)
{
    Hu3DMotionOverlayReset(*model);
}

/* model wrapper: first member is the model id */
void fn_1_20E38(s16 *model)
{
    Hu3DModelHookReset(*model);
}

void fn_1_20EBC(void)
{
    lbl_1_bss_88 = 1;
}

void fn_1_20ED0(void)
{
    lbl_1_bss_89[0] = 1;
}

/* compares the first word with v */
s32 fn_1_216C0(s32 *p, s32 v)
{
    return *p == v;
}

/* player config lookup; *player is the player index */
s16 fn_1_230A0(s32 *player)
{
    return GwPlayerConf[*player].charNo;
}

/* player config lookup; *player is the player index */
s16 fn_1_230BC(s32 *player)
{
    return GwPlayerConf[*player].grp;
}

s32 fn_1_230D8(s32 *player)
{
    return GwPlayerConf[*player].iscom != 0;
}

/* player config lookup; *player is the player index */
s16 fn_1_23104(s32 *player)
{
    return GwPlayerConf[*player].dif;
}
#pragma dont_inline reset

/* ===== Bodies ===== */

extern void ThreadBaseNop(void);
extern s32 ThreadYield(void *thread, s32 arg);
extern s32 ThreadResume(struct CThread_s *thread, s32 arg);

/* Overlay entry: builds the game object and starts the shell. */
void ObjectSetup(void)
{
    GAMESHELL *game = __nw__FUl(0x380);
    GAMESHELL *shell;

    if (game != 0) {
        game = (GAMESHELL *)fn_1_19C8((struct GameObj_s *)game);
    }
    shell = game;
    GameShell_StartActor(shell);
}

#pragma dont_inline on
f64 FrameScale(f64 sec)
{
    return 60.0 * sec;
}

s32 MulSixty(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset

GAMESHELL *ShellGet(void)
{
    return ShellInst;
}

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

GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &ShellBaseVtbl;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *s = ShellInst;
            GAMESHELL *s2 = s;
            GAMESHELL *s3 = s2;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = s3->winner[i];

                if (player >= 0 && !_CheckFlag(0x10010)) {
                    GwPlayer[player].mgCoinBonus = 10;
                }
            }
        }
        if (thisP != 0) {
            ShellInst = NULL;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void GameShell_Start(GAMESHELL *volatile shell, s32 objMax, s32 prio)
{
    OMOBJMAN *objMan = omInitObjMan((s16)objMax, prio);

    omGameSysInit(objMan);
    shell->vtbl->setup(shell, objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma dont_inline reset

void GameShell_StartActor(GAMESHELL *shell)
{
    OMOBJMAN *objMan = MgActorObjectSetup();

    shell->vtbl->setup(shell, objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}

void GameShell_SetNoFade(void)
{
    ShellNoFade = 1;
}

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

void GameShell_IsFinal(GAMESHELL *shell)
{
    s32 done;

    VCALL(shell, update);
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
}

void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *tmp = ShellGet();
    GAMESHELL *shell = tmp;
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        GameShell_IsFinal(shell);
        return;
    }
    shell->vtbl->onExit(shell);
    del = shell;
    if (del != 0) {
        del = del->vtbl->dtor(del, 1);
    }
    CharModelKill(-1);
    if (ShellExitNormal == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}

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

s32 GameShell_IsWinner(s32 player)
{
    GAMESHELL *tmp = ShellGet();
    GAMESHELL *shell = tmp;
    s32 *winner = shell->winner;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (player == winner[i]) {
            return 1;
        }
    }
    return 0;
}

void GameShell_MesStart(void)
{
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;

    shell->mesId = GMesCreate(2, 0);
}

void GameShell_MesFinish(void)
{
    GAMESHELL *s = ShellInst;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;

    shell->mesId = GMesCreate(2, 1);
}

s32 GameShell_MesDone(void)
{
    GAMESHELL *tmp = ShellGet();
    GAMESHELL *shell = tmp;
    s32 done = 0;

    if (!GMesStatGet(-1)) {
        s32 idle = shell->mode == 0;

        if (idle) {
            done = 1;
        }
    }
    return done;
}

void GameShell_ShowResult(void)
{
    GAMESHELL *tmp = ShellGet();
    GAMESHELL *shell = tmp;
    s32 *winner = shell->winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    shell->mode = ShellTimeB;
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
        for (j = i; j >= 1 && winner[j - 1] > winner[j]; j--) {
            s32 t = winner[j - 1];

            winner[j - 1] = winner[j];
            winner[j] = t;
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

void GameShell_ShowRecord(s32 record)
{
    if (!_CheckFlag(0x10010)) {
        GAMESHELL *s = ShellInst;
        GAMESHELL *s2 = s;
        GAMESHELL *shell = s2;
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

GAMESHELL *GameShell_Release(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        ShellInst = NULL;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

void GameShell_InitTimes(void)
{
    ShellTimeA = MulSixty(2);
    ShellTimeB = (s32)FrameScale(3.5);
    ShellTimeC = (s32)FrameScale(3.5);
}

/* ===== Job r1p1: allocator, base classes ===== */

/* Base class ctor. */
void fn_1_0(BASEOBJ *thisP, PLAYERREF *owner)
{
    thisP->vtbl = lbl_1_data_8C;
    thisP->owner = owner;
}

/* Base class dtor. */
BASEOBJ *fn_1_14(BASEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_8C;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Derived class dtor (vtable 0x7C), then the base part. */
BASEOBJ *fn_1_104(BASEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_7C;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_8C;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* ptmf test: nonzero when the pointer to member is set. */
#pragma optimization_level 4
s32 fn_1_11274(PTMF *m)
{
    s32 a = m->adj;
    s32 v = m->vidx;
    void *f = m->fn;
    s32 r = 1;

    if (a == 0 && v == 0 && f == 0) {
        r = 0;
    }
    return r;
}
#pragma optimization_level reset

/* Member call thunk. */
asm void fn_1_11348(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_end
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_end:
    mtctr r12
    bctr
}

#pragma dont_inline on
/* Creates the operator new heap on first use. */
void fn_1_111A8(void)
{
    if (lbl_1_bss_68 == 0) {
        s32 size = lbl_1_rodata_1C8;
        void *mem;

        switch (lbl_1_rodata_4A0) {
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

            lbl_1_bss_68 = fn_1_11618(m2, size);
        }
    }
}

/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_11584(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_11618(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_11790(h, (u8 *)h + 0xC, size);
    return h;
}

/* Unlinks a block from the free list. */
void fn_1_1174C(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

/* Frees a block and merges it with free neighbours. */
void fn_1_11668(OPHEAP *h, void *p)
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
        fn_1_1174C(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_1174C(h, blk);
    }
}

void fn_1_11790(OPHEAP *h, void *base0, s32 size)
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

void *fn_1_11808(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_11584(h, fn_1_11870(h, n), n);
}

/* First fit search of the free list. */
HEAPBLK *fn_1_11870(OPHEAP *h, s32 size)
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

void *__nw__FUl(u32 size)
{
    void *p;

    if (lbl_1_bss_68 == 0) {
        fn_1_111A8();
    }
    p = fn_1_11808(lbl_1_bss_68, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_910, lbl_1_data_91C, 0x20);
    return p;
}

/* operator new[] (same code as operator new). */
void *__nwa__FUl(u32 size)
{
    void *p;

    if (lbl_1_bss_68 == 0) {
        fn_1_111A8();
    }
    p = fn_1_11808(lbl_1_bss_68, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_910, lbl_1_data_91C, 0x20);
    return p;
}

void __dl__FPv(void *ptr)
{
    lbl_1_bss_68 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_924, lbl_1_data_91C, 0x26);
    fn_1_11668(lbl_1_bss_68, ptr);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Pad index of a player: -1 for COM players. */
s32 fn_1_23038(s32 *p)
{
    s32 pad;

    if ((u8)fn_1_230D8(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[*p].padNo;
    }
    return pad;
}
#pragma dont_inline reset

/* Samples the owner's stick and buttons. */
void fn_1_170(BASEOBJ *thisP, PADIN *out)
{
    s32 pad = fn_1_23038(&thisP->owner->player);
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadStkYf[pad];
    f64 len = sqrt(x * x + y * y);

    out->x = x;
    out->y = y;
    out->len = len;
    out->btn = HuPadBtnDown[pad];
}

/* ===== Job r1p1: event map, listener sets, registry ===== */

#pragma dont_inline off
static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

static FNITER *FnIterInit(FNITER *self, FNNODE *n)
{
    self->node = n;
    return self;
}

static u8 FnLessR(u8 *self, FUNCTOR **a, FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
#pragma dont_inline on

#define IT ((FNNODE **)itp)
/* Tree iterator ++ (works for both node types). */
void fn_1_16C54(void *itp)
{
    if ((*IT)->right != 0) {
        FNNODE *x = (*IT)->right;
        FNNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *IT = y;
    } else {
        FNNODE *h;
        FNNODE *g;
        u32 *pq;

        goto test;
    body: {
            u32 *pp = &(*IT)->parent;
            FNNODE *a = (FNNODE *)(*pp & ~1);
            FNNODE *b = a;

            *IT = b;
        }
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

#pragma dont_inline off
/* Set find: *out = the node holding key, or end() (= &s->root). */
FNNODE **fn_1_17D60(FNNODE **out, FNSET *s, FUNCTOR **key)
{
    FNNODE **cr = FnRoot(s);
    FNNODE *cur = *cr;
    FNNODE *best = (FNNODE *)FnRoot(s);

    while (cur != 0) {
        if (FnLessR((u8 *)&s->begin, &cur->key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (FNNODE *)&s->root || FnLessR((u8 *)&s->begin, key, &best->key) != 0) {
        FNITER *p = FnIterInit((FNITER *)out, (FNNODE *)&s->root);
        FNNODE ***po = &out;

        return *po;
    } else {
        FNITER *p = FnIterInit((FNITER *)out, best);
    }
}
#pragma dont_inline on

/* Set erase(iterator). */
void fn_1_18860(FNSET *s, FNNODE **it)
{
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
            u32 *pp;
            FNNODE *g;
            FNNODE *volatile a;
            FNNODE *volatile b;
            FNNODE *volatile vg;
            FNNODE *volatile e;
            FNNODE *volatile f;

            goto test;
        body:
            pp = &(*it)->parent;
            a = (FNNODE *)(*pp & ~1);
            b = a;
            *it = b;
        test:
            pq = &(*it)->parent;
            vg = (FNNODE *)(*pq & ~1);
            g = vg;
            if (*it != g->left) {
                goto body;
            }
            pp = &(*it)->parent;
            e = (FNNODE *)(*pp & ~1);
            f = e;
            *it = f;
        }
        {
            FNNODE **src = it;

            *pbeg = *src;
        }
    }
    {
        FNNODE **volatile rp = &s->root;

        fn_1_1899C((FNNODE *)node, (FNNODE *)*rp);
    }
    __dl__FPv(node);
    {
        u32 *sp = &s->size;

        (*sp)--;
    }
}

/* Set erase(key): true when a listener was removed. */
u8 fn_1_16AAC(FNSET *s, FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_17D60(&tmp, s, key);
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

        fn_1_18860(s, px);
    }
    return 1;
}

/* Functor dtor: removes itself from every listener set of the event map. */
FUNCTOR *fn_1_162F8(FUNCTOR *p, s16 del)
{
#define self p
    if (self != 0) {
        EVHUB *tmp;
        EVHUB *hub;

        self->vtbl = (FUNCTORVTBL *)lbl_1_data_15E0;
        tmp = lbl_1_bss_70;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            FUNCTOR *fp;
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

                fn_1_16AAC(s, &fp);
                fn_1_16C54((void *)&it);
            }
        }
        if (self != 0) {
            self->vtbl = (FUNCTORVTBL *)lbl_1_data_AC;
        }
        if (del > 0) {
            __dl__FPv(self);
        }
    }
    return p;
#undef self
}

/* Child deleters of the map erase. */
#define TREE_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1B120(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1B120(m, (c)->right); \
    } \
    fn_1_1AF70(fn_1_1B588(m), &(c)->pair); \
    fn_1_1AF48(fn_1_1B580(m), (c), 1);

#define TREE_ERASE2(b) \
    if ((b)->left != 0) { \
        TREENODE *c = (b)->left; \
        TREE_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        TREENODE *c = (b)->right; \
        TREE_ERASE3(c) \
    } \
    fn_1_1B588(m); \
    fn_1_1B580(m); \
    __dl__FPv(b);

#define TREE_ERASE1(a) \
    if ((a)->left != 0) { \
        TREENODE *b = (a)->left; \
        TREE_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        TREENODE *b = (a)->right; \
        TREE_ERASE2(b) \
    } \
    fn_1_1B80C(m); \
    fn_1_1B808(&m->root); \
    __dl__FPv(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1B120(TREE *m, TREENODE *volatile n)
{
    if (n->left != 0) {
        TREENODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          TREENODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1B120(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B120(m, (c)->right);      }      fn_1_1AF70(fn_1_1B588(m), &(c)->pair);      fn_1_1AF48(fn_1_1B580((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1B120(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B120(m, (c)->right);      }      fn_1_1AF70(fn_1_1B588(m), &(c)->pair);      fn_1_1AF48(fn_1_1B580((void *)((TREE *)m)), (c), 1);      }      fn_1_1B588(m);      fn_1_1B580((void *)((TREE *)m));      __dl__FPv(b);      }      if ((a)->right != 0) {          TREENODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1B120(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B120(m, (c)->right);      }      fn_1_1AF70(fn_1_1B588(m), &(c)->pair);      fn_1_1AF48(fn_1_1B580((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1B120(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B120(m, (c)->right);      }      fn_1_1AF70(fn_1_1B588(m), &(c)->pair);      fn_1_1AF48(fn_1_1B580((void *)((TREE *)m)), (c), 1);      }      fn_1_1B588(m);      fn_1_1B580((void *)((TREE *)m));      __dl__FPv(b);      }      fn_1_1B80C(m);      fn_1_1B808(&m->root);      __dl__FPv(a);
    }
    if (n->right != 0) {
        TREENODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          TREENODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1B120(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B120(m, (c)->right);      }      fn_1_1AF70(fn_1_1B588(m), &(c)->pair);      fn_1_1AF48(fn_1_1B580((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1B120(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B120(m, (c)->right);      }      fn_1_1AF70(fn_1_1B588(m), &(c)->pair);      fn_1_1AF48(fn_1_1B580((void *)((TREE *)m)), (c), 1);      }      fn_1_1B588(m);      fn_1_1B580((void *)((TREE *)m));      __dl__FPv(b);      }      if ((a)->right != 0) {          TREENODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1B120(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B120(m, (c)->right);      }      fn_1_1AF70(fn_1_1B588(m), &(c)->pair);      fn_1_1AF48(fn_1_1B580((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1B120(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1B120(m, (c)->right);      }      fn_1_1AF70(fn_1_1B588(m), &(c)->pair);      fn_1_1AF48(fn_1_1B580((void *)((TREE *)m)), (c), 1);      }      fn_1_1B588(m);      fn_1_1B580((void *)((TREE *)m));      __dl__FPv(b);      }      fn_1_1B80C(m);      fn_1_1B808(&m->root);      __dl__FPv(a);
    }
    (void)n;
    __dl__FPv(n);
}

/* Registry dtor: deletes every registered object, then the map. */
REGISTRY *fn_1_1ABD4(REGISTRY *self, s16 del)
{
    if (self != 0) {
        TREE *m;

        self->vtbl = lbl_1_data_1660;
        {
            TREE *t = self->map;
            TREE *tt = t;
            TREENODE *volatile it;
            TREENODE *volatile end;
            TREENODE *volatile btmp;
            TREENODE *volatile etmp;
            TREENODE **pbeg;
            TREENODE **pend;
            void *obj;

            pbeg = &tt->begin;
            btmp = *pbeg;
            it = btmp;
            pend = (TREENODE **)&tt->root;
            etmp = (TREENODE *)pend;
            end = etmp;
            while (it != end) {
                TREEPAIR *pr = &it->pair;

                obj = pr->val;
                if (obj != 0) {
                    obj = ((void *(*)(void *, s32))(*(void ***)obj)[2])(obj, 1);
                }
                fn_1_16C54((void *)&it);
            }
        }
        if ((void *)&self->map != 0) {
            m = self->map;
            if (m != 0) {
                if (m != 0) {
                    if (m != 0) {
                        TREENODE **pr = &m->root;
                        TREENODE **pr2;

                        if (*pr != 0) {
                            pr2 = &m->root;
                            fn_1_1B120(m, *pr2);
                        }
                    }
                }
                __dl__FPv(m);
            }
        }
        fn_1_162F8((FUNCTOR *)self, 0);
        if (del > 0) {
            __dl__FPv(self);
        }
    }
    return self;
}

/* Class with a registry at +0x3C (class table 0x6C). */
BASEOBJ *fn_1_654(BASEOBJ *self, s16 del)
{
    if (self != 0) {
        self->vtbl = lbl_1_data_6C;
        fn_1_1ABD4((REGISTRY *)((u8 *)self + 0x3C), -1);
        if (self != 0) {
            self->vtbl = lbl_1_data_8C;
        }
        if (del > 0) {
            __dl__FPv(self);
        }
    }
    return self;
}
#pragma dont_inline reset

/* ===== Job r1p1: vectors, destructors, delegates ===== */

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern char lbl_1_data_2D4[]; /* "vector::at index out of range" */
extern PTMF lbl_1_data_60;
extern PTMF lbl_1_data_30;
extern void *lbl_1_data_9C[];
extern void fn_800F6464(void);

#pragma dont_inline on
/* vector::at */
s32 *fn_1_5820(INTVEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], lbl_1_data_2D4);
        fn_800F6464();
    }
    {
        s32 **dp = &thisP->data;

        return *dp + idx;
    }
}
#pragma dont_inline reset

extern char lbl_1_data_156C[]; /* "vector::insert length error" */
extern char lbl_1_data_1589[]; /* "Memory allocation failure" */

#pragma dont_inline off
static u32 MotMax3(void)
{
    return 0x1FFFFFFF;
}

static u32 MotMax1(MOTVEC *v)
{
    u32 r = MotMax3();

    return r;
}

static u32 MotCap(MOTVEC *v)
{
    return v->unk0;
}

static MOTENT *MotEnd(MOTVEC *v)
{
    MOTENT **p = &v->data;

    return *p + v->count;
}

static MOTENT *MotCopy1(MOTENT *t, MOTENT *val)
{
    t->key = val->key;
    t->mot = val->mot;
    return t;
}

static MOTENT *MotPlace(MOTENT *p)
{
    return p;
}

static void MotConstruct(MOTENT *p, MOTENT *val)
{
    MOTENT *t = MotPlace(p);

    if (t != 0) {
        t = MotCopy1(t, val);
    }
}

static void MotCopyBack(MOTENT *first, MOTENT *last, MOTENT *dest)
{
    MOTENT *l = last;
    MOTENT *d = dest;
    MOTENT *a;
    MOTENT *b;

    while (l > first) {
        a = --l;
        b = --d;
        b->key = a->key;
        b->mot = a->mot;
    }
}

/* vector<MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_14D34(struct MotVec_s *v, struct MotEnt_s *pos, u32 n, struct MotEnt_s *val)
{
    MOTENT *end;
    MOTENT *old;
    MOTENT *x;
    MOTENT *p;
    MOTENT *q;
    MOTVEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    MOTENT **ppos = &pos;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = MotMax1(v);
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_156C);
        fn_800F6464();
    }
    if (v->count + n <= MotCap(v)) {
        end = MotEnd(v);
        after = end - pos;
        x = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                MotConstruct(p, val);
                p++;
                n--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                MotConstruct(p, q);
                p++;
                v->count++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                MotConstruct(p, q);
                p++;
                v->count++;
            }
            if (end - (after - n) <= x && x < end) {
                x += n;
            }
            MotCopyBack(pos, pos + (after - n), end);
        }
        for (p = pos, k = n; k != 0; k--) {
            p->key = x->key;
            p->mot = x->mot;
            p++;
        }
    } else {
        MOTVEC *vp = v;

        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        newCount = v->count + n;
        cap = (MotCap(v) != 0) ? MotCap(v) : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        {
            MOTENT *nbuf = __nw__FUl(cap * sizeof(MOTENT));

            if (nbuf == 0) {
                fprintf(&__files[2], lbl_1_data_1589);
                fn_800F6464();
            }
            tmp.data = nbuf;
        }
        tmp.unk0 = cap;
        p = tmp.data;
        old = v->data;
        end = MotEnd(v);
        for (q = old; q < pos; q++) {
            MotConstruct(p, q);
            p++;
            q = q;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            MotConstruct(p, val);
            p++;
            tmp.count++;
        }
        for (q = pos; q < end; q++) {
            MotConstruct(p, q);
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            s32 t0 = tmp.unk0;
            MOTENT *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_153F8((VECENTVEC *)&tmp);
        if (tmp.data != 0) {
            __dl__FPv(tmp.data);
        }
    }
}
#pragma dont_inline on
#pragma dont_inline off
static VECENT *VecEntDtor(VECENT *x)
{
    return x;
}

/* vector clear: destroys the elements back to front. */
void fn_1_153F8(VECENTVEC *v)
{
    VECENT *it;
    VECENT *begin;
    VECENT **pd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        VECENT *dd;

        --it;
        dd = VecEntDtor(it);
    }
    v->count = 0;
}
#pragma dont_inline on


INTVEC *fn_1_D64(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    __dl__FPv(d);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_E84(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    __dl__FPv(d);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_DF8(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                __dl__FPv(d);
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_F18(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                __dl__FPv(d);
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_1494(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            __dl__FPv(d);
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

void *fn_1_18D0(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18[0] = 0;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* List node dtor: unlinks the node. */
void *fn_1_1DDB0(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            __dl__FPv(n);
        }
    }
    return n;
}

BASEOBJ *fn_1_B6C(BASEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_AC;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

BASEOBJ *fn_1_BC4(BASEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_9C;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_AC;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Runs the delegate stored at +0x30 if one is set. */
void fn_1_6CC(register void *thisP, s32 a1)
{
    if (fn_1_11274((PTMF *)((u8 *)thisP + 0x30))) {
        asm {
            mr r3, thisP
            lwz r4, a1
            addi r12, thisP, 0x30
            bl fn_1_11348
            nop
        }
    }
}

/* Calls the delegate at +4 on the object at +0x10. */
void fn_1_C30(void *this0, s32 a1)
{
    register void *thisP = this0;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, thisP, 0x4
        bl fn_1_11348
        nop
    }
}

/* Installs the default delegate (table 0x60) at +0x30. */
void fn_1_A78(void *thisP)
{
    PTMF tmp = lbl_1_data_60;

    *(PTMF *)((u8 *)thisP + 0x30) = tmp;
}

/* Message handler: dispatches on the message type. */
void fn_1_1414(void *thisP, MSG *msg)
{
    switch (msg->type) {
        case 0:
            fn_1_148C(thisP, msg);
            break;
        case 2:
            fn_1_1490(thisP, msg);
            break;
    }
}

/* Random number below n (0 when n is 0). */
s32 fn_1_23F78(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_22334((MT *)lbl_1_bss_90) % n;
    }
    return r;
}
#pragma dont_inline reset

#pragma dont_inline off
static u32 MtGenrand(MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_850[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_850[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_850[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* 31 bit random number. */
u32 fn_1_22334(MT *r)
{
    return MtGenrand(r) >> 1;
}

/* genrand_res53: 53 bit resolution double in [0, 1). */
f64 fn_1_22A28(MT *r)
{
    u32 a = MtGenrand(r) >> 5;
    u32 b = MtGenrand(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}
#pragma dont_inline reset

/* ===== Job r1p1: character motion helpers ===== */

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct Bind_s {
    /* 0x0 */ u8 (*fn)(MOTENT *, u32);
    /* 0x4 */ u32 arg;
} BIND;

extern char lbl_1_data_1544[]; /* "****** Requested %s is not registered." */
extern char *lbl_1_data_1234[];

#pragma dont_inline on
/* Motion id for a motion key; creates and caches it when missing. */
s16 fn_1_14B28(CHAR *c, u32 key)
{
    BIND b2;
    BIND b1;
    MOTENT ent;
    u8 (*volatile fnslot)(MOTENT *, u32);
    u32 volatile kslot;
    MOTENT *volatile first0;
    MOTENT *volatile last0;
    MOTENT *volatile pos0;
    s16 volatile motslot;
    MOTENT *first;
    MOTENT *last;
    MOTENT *it;
    MOTENT *found;
    MOTENT *found2;
    MOTENT **pd;
    u32 k1;
    u32 k2;
    s16 mot;

    pd = (MOTENT **)&c->motions.data;
    first0 = *pd;
    first = first0;
    pd = (MOTENT **)&c->motions.data;
    last0 = *pd + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(MOTENT *, u32))fn_1_14B14;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    for (it = first; it != last && b2.fn(it, b2.arg) == 0; it++) {
    }
    found = it;
    found2 = found;
    if (found2 == last) {
        printf(lbl_1_data_1544, lbl_1_data_1234[(u16)key]);
        k2 = key;
        mot = CharMotionCreate((s16)c->id, k2);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd = (MOTENT **)&c->motions.data;
        pos0 = *pd + c->motions.count;
        fn_1_14D34(&c->motions, pos0, 1, &ent);
        CharMotionDataClose((s16)c->id);
        pd = (MOTENT **)&c->motions.data;
        return (*pd + (c->motions.count - 1))->mot;
    }
    return found2->mot;
}

/* Starts a char motion (with blend) unless it is already the current one. */
void fn_1_147A8(void *model, s32 anim, f32 a, f32 b, s32 flags)
{
#define c ((CHAR *)model)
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
    mot = fn_1_14B28(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}
#pragma dont_inline reset


/* View record (byte flag at +0x14). */
typedef struct ViewRec_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ u8 flag;
} VIEWREC;

/* Game state object (bss_4): selected slot index at +0x10, view record at +0x18. */
typedef struct GameState_s {
    /* 0x00 */ ENGOBJ base;
    /* 0x10 */ s32 slot;
    /* 0x14 */ u8 flag14;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ VIEWREC *view;
    /* 0x1C */ s32 cnt; /* frame counter */
    /* 0x20 */ u8 flag20; /* game timer / goal reached */
    /* 0x21 */ u8 pad21[3];
    /* 0x24 */ s32 state;
    /* 0x28 */ s32 val28[4];
    /* 0x38 */ s32 val38;
    /* 0x3C */ s32 val3C;
    /* 0x40 */ u8 flag40;
    /* 0x41 */ u8 pad41[3];
    /* 0x44 */ s32 val44[4];
    /* 0x54 */ void *obj54; /* model object (secondary vtable at +0x38) */
    /* 0x58 */ void **obj58; /* object with a deleting dtor in vtable slot 2 */
    /* 0x5C */ CTRLHOLDER *ctrls; /* array of 0x50 holders */
    /* 0x60 */ u8 flags[4]; /* per player success flags */
    /* 0x64 */ PTMF cb; /* state delegate */
    /* 0x70 */ REGISTRY regA;
    /* 0x78 */ REGISTRY regB;
} GAMESTATE;

extern f32 lbl_1_rodata_3CC;
extern f32 lbl_1_rodata_3C4;

#pragma dont_inline on
/* Switches the slot's character to motion 0xAA007B when it holds 0xB00000. */
void fn_1_C474(CHRSLOT *thisP)
{
    if (thisP->curMot == 0xB00000 && thisP->curMot != 0xAA007B) {
        fn_1_147A8(&thisP->chr, 0xAA007B, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0);
        thisP->curMot = 0xAA007B;
    }
}

/* Applies the slot change for the selected slot and marks the view. */
void fn_1_57A8(GAMESTATE *thisP)
{
    CHARLIST *tmp = lbl_1_bss_2C;
    CHARLIST *tmp2 = tmp;
    CHARLIST *list = tmp2;
    s32 idx = thisP->slot;
    s32 *pp = fn_1_5820(&list->slots, idx);
    CHRSLOT *a = *(CHRSLOT **)pp;
    CHRSLOT *b = a;
    CHRSLOT *slot = b;
    VIEWREC *v;

    fn_1_C474(slot);
    v = thisP->view;
    v->flag = 1;
}

/* State tick: when the counter at +0x2C expires, runs fn_1_57A8 and installs the next delegate. */
void fn_1_720(void *thisP)
{
    PTMF tmp;

    *(s32 *)((u8 *)thisP + 0x2C) -= 1;
    if (*(s32 *)((u8 *)thisP + 0x2C) <= 0) {
        GAMESTATE *t = lbl_1_bss_4;
        GAMESTATE *t2 = t;
        GAMESTATE *gs = t2;

        fn_1_57A8(gs);
        HuMCResponseGet();
        tmp = lbl_1_data_30;
        *(PTMF *)((u8 *)thisP + 0x30) = tmp;
    }
}
#pragma dont_inline reset

/* ===== Job r1p1: event hub (post / fire), delayed event queue ===== */

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s) \
    (t).msg = (s)->msg; \
    (t).time = (s)->time;

#pragma dont_inline off
/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(QENT *a, QENT *b)
{
    u8 r = a->time > b->time;

    return r;
}

/* push_heap. */
void fn_1_1A63C(QENT *first, QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    QENT *pp;
    QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            QENT tmp;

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
#pragma dont_inline on

/* priority_queue::push: appends and sifts up. */
void fn_1_1A4C4(PQ *qv, QENT *ent)
{
    QENT **pd = &qv->data;
    QENT *end = *pd + qv->count;
    u8 c;
    u8 *pc;
    QENT **pd2;
    QENT *last;
    QENT **pd3;
    QENT *first;

    fn_1_19D3C(qv, end, 1, ent);
    c = qv->cmp;
    pc = &c;
    pd2 = &qv->data;
    last = *pd2 + qv->count;
    pd3 = &qv->data;
    first = *pd3;
    fn_1_1A63C(first, last, pc);
}

#pragma dont_inline off
/* Signed std::less<s32>. */
static u8 EvLess(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static EVITER *EvIterInit(EVITER *self, EVNODE *n)
{
    self->node = n;
    return self;
}

static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
EVNODE **fn_1_16B48(EVNODE **out, EVMAP *m, s32 *key)
{
    EVNODE **cr = EvRoot(m);
    EVNODE *cur = *cr;
    EVNODE *best = (EVNODE *)EvRoot(m);

    while (cur != 0) {
        u8 *volatile cmp1 = (u8 *)&m->cmp;

        if (EvLess(cmp1, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (EVNODE *)&m->root || EvLess((u8 *volatile)&m->cmp, key, &best->pair.key) != 0) {
        EVITER *p = EvIterInit((EVITER *)out, (EVNODE *)&m->root);
        EVNODE ***po = &out;

        return *po;
    } else {
        EVITER *p = EvIterInit((EVITER *)out, best);
    }
}
#pragma dont_inline on

/* Calls the functor's vfunc 3. */
s32 fn_1_16020(FUNCTOR *volatile f, void *volatile arg)
{
    f->vtbl->call(f, arg);
    return 0;
}

/* for_each functor: calls fn(element, arg). */
typedef struct Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} CALLER;

extern EVMSG lbl_1_rodata_688;
extern EVMSG lbl_1_rodata_694;
extern f32 lbl_1_rodata_678;
extern char lbl_1_data_15A8[]; /* "CEventBroadcaster::WARNING listener not found in ch.%d" */

/* Posts an event: delayed when delay > 0, else fired at once to every listener of its key. */
void fn_1_16438(s32 a, s32 b, s32 *c, f32 delay)
{
    EVMSG msg = lbl_1_rodata_688;
    EVHUB *volatile hubt;
    EVHUB *hub;

    msg.key = a;
    msg.b = b;
    msg.c = c;
    hubt = lbl_1_bss_70;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_678) {
            f32 t = hub->time + delay;
            QENT ent;
            QENT *volatile qp;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_1A4C4(&hub->queue, qp);
        } else {
            EVMSG *mp = &msg;

            {
                EVNODE *it;
                EVNODE *tmp;
                EVNODE *end;
                EVNODE *e0;

                fn_1_16B48(&tmp, &hub->map, &mp->key);
                it = tmp;
                e0 = (EVNODE *)&hub->map.root;
                end = e0;
                if (it != end && (it->pair.set.size != 0)) {
                    FNSET *set = &it->pair.set;
                    CALLER f;
                    CALLER g;
                    CALLER ret;
                    FNNODE *i;
                    FNNODE *i0;
                    FNNODE *last;

                    f.fn = (void *)fn_1_16020;
                    f.arg = mp;
                    g = f;
                    i0 = set->begin;
                    i = i0;
                    last = (FNNODE *)&set->root;
                    while (i != last) {
                        FNNODE **kp = &i;

                        g.fn(i->key, g.arg);
                        fn_1_16C54(kp);
                    }
                    ret = g;
                } else {
                    printf(lbl_1_data_15A8, mp->key);
                }
            }
        }
    }
}

/* Posts an event without payload (same as fn_1_16438 with a zero message). */
void fn_1_166FC(s32 a, s32 b, f32 delay)
{
    EVMSG msg = lbl_1_rodata_694;
    EVHUB *volatile hubt;
    EVHUB *hub;

    msg.key = a;
    msg.b = b;
    hubt = lbl_1_bss_70;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_678) {
            f32 t = hub->time + delay;
            QENT ent;
            QENT *volatile qp;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_1A4C4(&hub->queue, qp);
        } else {
            EVMSG *mp = &msg;

            {
                EVNODE *it;
                EVNODE *tmp;
                EVNODE *end;
                EVNODE *e0;

                fn_1_16B48(&tmp, &hub->map, &mp->key);
                it = tmp;
                e0 = (EVNODE *)&hub->map.root;
                end = e0;
                if (it != end && (it->pair.set.size != 0)) {
                    FNSET *set = &it->pair.set;
                    CALLER f;
                    CALLER g;
                    CALLER ret;
                    FNNODE *i;
                    FNNODE *i0;
                    FNNODE *last;

                    f.fn = (void *)fn_1_16020;
                    f.arg = mp;
                    g = f;
                    i0 = set->begin;
                    i = i0;
                    last = (FNNODE *)&set->root;
                    while (i != last) {
                        FNNODE **kp = &i;

                        g.fn(i->key, g.arg);
                        fn_1_16C54(kp);
                    }
                    ret = g;
                } else {
                    printf(lbl_1_data_15A8, mp->key);
                }
            }
        }
    }
}
#pragma dont_inline reset

/* ===== Job r1p1: state handlers, view destructor ===== */

extern PTMF lbl_1_data_3C;
extern PTMF lbl_1_data_48;
extern PTMF lbl_1_data_54;
extern void *lbl_1_data_C0[];
extern f32 lbl_1_rodata_18;
extern f32 lbl_1_rodata_58;
extern s32 lbl_1_rodata_38[];
extern s32 lbl_1_rodata_48[];

#pragma dont_inline on
/* Model wrapper reset: kills the model and stores a new id. */
void fn_1_1F838(MODELREF *thisP, s16 id)
{
    if (thisP->id >= 0) {
        Hu3DModelKill(thisP->id);
    }
    thisP->id = id;
}

/* vector<MODELREF *> dtor: kills and deletes every element. */
void fn_1_192C(PTRVEC *v)
{
    MODELREF **it;
    MODELREF **dd;
    MODELREF **pd;
    MODELREF **end;
    MODELREF **first;
    MODELREF **last2;
    MODELREF **last;

    pd = (MODELREF **)&v->data;
    first = (MODELREF **)*pd;
    dd = first;
    it = dd;
    pd = (MODELREF **)&v->data;
    last = (MODELREF **)((u8 *)*pd + v->count * 4);
    last2 = last;
    end = last2;
    while (it != end) {
        MODELREF *m = *it;

        it++;
        if (m != 0) {
            if (m != 0) {
                fn_1_1F838(m, -1);
            }
            __dl__FPv(m);
        }
    }
    v->count = 0;
}

/* Timer state: when the value at owner +0x10 reaches the threshold, posts event 1/2 and switches state. */
void fn_1_7CC(STATEOBJ *thisP)
{
    ROOT0 *t0 = lbl_1_bss_0;
    ROOT0 *t1 = t0;
    ROOT0 *r0 = t1;
    ROOT1 *r1 = r0->r1;
    ROOT1 *r2 = r1;
    s32 v = r2->val;
    s32 v2 = v;
    s32 v3 = v2;
    s32 cur = v3;

    if (cur >= thisP->val28) {
        s32 one = 1;
        PTMF tmp;

        fn_1_16438(1, 2, &one, lbl_1_rodata_18);
        HuMCResponseGet();
        tmp = lbl_1_data_3C;
        thisP->cb = tmp;
    }
}

/* Message handler: when the message names our owner's current value, arms the next state. */
void fn_1_894(STATEOBJ *thisP, MSG *msg)
{
    s32 who = **(s32 **)((u8 *)msg + 8);
    STATEOWNER *o = thisP->owner;
    s32 cur = o->cur;
    s32 cur2 = cur;

    if (who == cur2) {
        PTMF tmp = lbl_1_data_48;

        thisP->cb = tmp;
        thisP->cnt = 0x78;
    }
}

/* Message handler: picks a random offset around the player's value and arms the next state. */
void fn_1_91C(STATEOBJ *thisP, MSG *msg)
{
    MSG *m = msg;
    s32 who = **(s32 **)((u8 *)m + 8);
    STATEOWNER *o = thisP->owner;
    s32 cur = o->cur;
    s32 cur2 = cur;

    if (who == cur2) {
        GAMESTATE *t = lbl_1_bss_4;
        GAMESTATE *t2 = t;
        GAMESTATE *gs = t2;
        s32 lim;
        PTMF tmp;

        thisP->state = *(s32 *)((u8 *)gs + 0x28 + who * 4);
        lim = lbl_1_rodata_38[thisP->idx];
        if (thisP->state <= 0x1A4) {
            if ((f32)lim >= lbl_1_rodata_58) {
                lim = 0xCC;
            }
        }
        do {
            thisP->val28 = fn_1_23F78(lim);
        } while (thisP->val28 <= lbl_1_rodata_48[thisP->idx]);
        thisP->val28 = thisP->val28 * -1;
        thisP->val28 += thisP->state;
        tmp = lbl_1_data_54;
        thisP->cb = tmp;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* View dtor: kills the sprite anims and models, frees the vectors, then the base part. */
void *fn_1_FA4(VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        void (*volatile fslot)(ANIMDATA *);
        void (**pf)(ANIMDATA *);
        void (*volatile f)(ANIMDATA *);
        void (*volatile fret)(ANIMDATA *);
        ANIMDATA **volatile t1;
        ANIMDATA **volatile t2;
        ANIMDATA **it;
        ANIMDATA **end;
        ANIMDATA **pd;
        ANIMDATA **pe;

        thisP->vtbl = lbl_1_data_C0;
        fslot = HuSprAnimKill;
        pf = (void (**)(ANIMDATA *))&fslot;
        f = *pf;
        pd = (ANIMDATA **)&thisP->anims.data;
        end = (ANIMDATA **)((u8 *)*pd + thisP->anims.count * 4);
        pd = (ANIMDATA **)&thisP->anims.data;
        t1 = (ANIMDATA **)*pe;
        t2 = t1;
        it = t2;
        for (; it != end; it++) {
            ANIMDATA *a = *it;

            f(a);
        }
        fret = f;
        fn_1_192C(&thisP->models);
        if (&thisP->models != 0) {
            if (&thisP->models != 0) {
                if (&thisP->models != 0) {
                    void ***pd2 = &thisP->models.data;

                    if (*pd2 != 0) {
                        void ***pd3 = &thisP->models.data;
                        void *buf = *pd3;

                        __dl__FPv(buf);
                    }
                }
            }
        }
        if (&thisP->anims != 0) {
            if (&thisP->anims != 0) {
                if (&thisP->anims != 0) {
                    void ***pd2 = &thisP->anims.data;

                    if (*pd2 != 0) {
                        void ***pd3 = &thisP->anims.data;
                        void *buf = *pd3;

                        __dl__FPv(buf);
                    }
                }
            }
        }
        fn_1_162F8((FUNCTOR *)thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_18[0] = 0;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p2 ===== */

/* Subtree free of a std::map<s32, T *>. The tree classes of fn_1_17680, fn_1_1CB8C and fn_1_1D18C
 * differ only in their (empty) allocator helpers: NOP_A(m), NOP_B(m, &pair), NOP_C(m) returning
 * &m->root, DEL_N(ptr, node), NOP_D(m), NOP_E(&m->root). */
#pragma dont_inline on
#define T2_ERASE3(c) \
    if ((c)->left != 0) { \
        T2_FREE(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        T2_FREE(m, (c)->right); \
    } \
    NOP_B(NOP_A(m), &(c)->pair); \
    DEL_N(NOP_C(m), (c), 1);

#define T2_ERASE2(b) \
    if ((b)->left != 0) { \
        TREENODE *c = (b)->left; \
        T2_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        TREENODE *c = (b)->right; \
        T2_ERASE3(c) \
    } \
    NOP_A(m); \
    NOP_C(m); \
    __dl__FPv(b);

#define T2_ERASE1(a) \
    if ((a)->left != 0) { \
        TREENODE *b = (a)->left; \
        T2_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        TREENODE *b = (a)->right; \
        T2_ERASE2(b) \
    } \
    NOP_D(m); \
    NOP_E(&m->root); \
    __dl__FPv(a);

#define T2_FREE_BODY \
    if (n->left != 0) { \
        TREENODE *a = n->left; \
        T2_ERASE1(a) \
    } \
    if (n->right != 0) { \
        TREENODE *a = n->right; \
        T2_ERASE1(a) \
    } \
    __dl__FPv(n);

#define T2_FREE fn_1_17680
#define NOP_A fn_1_174DC
#define NOP_B fn_1_19908
#define NOP_C fn_1_174D4
#define DEL_N fn_1_198E0
#define NOP_D fn_1_198D0
#define NOP_E fn_1_198CC
void fn_1_17680(TREE *m, TREENODE *volatile n)
{
    if (n->left != 0) {
        TREENODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          TREENODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17680(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17680(m, (c)->right);      }      fn_1_19908(fn_1_174DC(m), &(c)->pair);      fn_1_198E0(fn_1_174D4((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17680(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17680(m, (c)->right);      }      fn_1_19908(fn_1_174DC(m), &(c)->pair);      fn_1_198E0(fn_1_174D4((void *)((TREE *)m)), (c), 1);      }      fn_1_174DC(m);      fn_1_174D4((void *)((TREE *)m));      __dl__FPv(b);      }      if ((a)->right != 0) {          TREENODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17680(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17680(m, (c)->right);      }      fn_1_19908(fn_1_174DC(m), &(c)->pair);      fn_1_198E0(fn_1_174D4((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17680(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17680(m, (c)->right);      }      fn_1_19908(fn_1_174DC(m), &(c)->pair);      fn_1_198E0(fn_1_174D4((void *)((TREE *)m)), (c), 1);      }      fn_1_174DC(m);      fn_1_174D4((void *)((TREE *)m));      __dl__FPv(b);      }      fn_1_198D0(m);      fn_1_198CC(&m->root);      __dl__FPv(a);
    }
    if (n->right != 0) {
        TREENODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          TREENODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17680(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17680(m, (c)->right);      }      fn_1_19908(fn_1_174DC(m), &(c)->pair);      fn_1_198E0(fn_1_174D4((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17680(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17680(m, (c)->right);      }      fn_1_19908(fn_1_174DC(m), &(c)->pair);      fn_1_198E0(fn_1_174D4((void *)((TREE *)m)), (c), 1);      }      fn_1_174DC(m);      fn_1_174D4((void *)((TREE *)m));      __dl__FPv(b);      }      if ((a)->right != 0) {          TREENODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17680(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17680(m, (c)->right);      }      fn_1_19908(fn_1_174DC(m), &(c)->pair);      fn_1_198E0(fn_1_174D4((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17680(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17680(m, (c)->right);      }      fn_1_19908(fn_1_174DC(m), &(c)->pair);      fn_1_198E0(fn_1_174D4((void *)((TREE *)m)), (c), 1);      }      fn_1_174DC(m);      fn_1_174D4((void *)((TREE *)m));      __dl__FPv(b);      }      fn_1_198D0(m);      fn_1_198CC(&m->root);      __dl__FPv(a);
    }
    (void)n;
    __dl__FPv(n);
}
#undef T2_FREE
#undef NOP_A
#undef NOP_B
#undef NOP_C
#undef DEL_N
#undef NOP_D
#undef NOP_E

#define T2_FREE fn_1_1CB8C
#define NOP_A fn_1_1CFF4
#define NOP_B fn_1_1DD74
#define NOP_C fn_1_1CFEC
#define DEL_N fn_1_1DD4C
#define NOP_D fn_1_1DD40
#define NOP_E fn_1_1DD3C
void fn_1_1CB8C(TREE *m, TREENODE *volatile n)
{
    if (n->left != 0) {
        TREENODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          TREENODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CB8C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CB8C(m, (c)->right);      }      fn_1_1DD74(fn_1_1CFF4(m), &(c)->pair);      fn_1_1DD4C(fn_1_1CFEC((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CB8C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CB8C(m, (c)->right);      }      fn_1_1DD74(fn_1_1CFF4(m), &(c)->pair);      fn_1_1DD4C(fn_1_1CFEC((void *)((TREE *)m)), (c), 1);      }      fn_1_1CFF4(m);      fn_1_1CFEC((void *)((TREE *)m));      __dl__FPv(b);      }      if ((a)->right != 0) {          TREENODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CB8C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CB8C(m, (c)->right);      }      fn_1_1DD74(fn_1_1CFF4(m), &(c)->pair);      fn_1_1DD4C(fn_1_1CFEC((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CB8C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CB8C(m, (c)->right);      }      fn_1_1DD74(fn_1_1CFF4(m), &(c)->pair);      fn_1_1DD4C(fn_1_1CFEC((void *)((TREE *)m)), (c), 1);      }      fn_1_1CFF4(m);      fn_1_1CFEC((void *)((TREE *)m));      __dl__FPv(b);      }      fn_1_1DD40(m);      fn_1_1DD3C(&m->root);      __dl__FPv(a);
    }
    if (n->right != 0) {
        TREENODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          TREENODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CB8C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CB8C(m, (c)->right);      }      fn_1_1DD74(fn_1_1CFF4(m), &(c)->pair);      fn_1_1DD4C(fn_1_1CFEC((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CB8C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CB8C(m, (c)->right);      }      fn_1_1DD74(fn_1_1CFF4(m), &(c)->pair);      fn_1_1DD4C(fn_1_1CFEC((void *)((TREE *)m)), (c), 1);      }      fn_1_1CFF4(m);      fn_1_1CFEC((void *)((TREE *)m));      __dl__FPv(b);      }      if ((a)->right != 0) {          TREENODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CB8C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CB8C(m, (c)->right);      }      fn_1_1DD74(fn_1_1CFF4(m), &(c)->pair);      fn_1_1DD4C(fn_1_1CFEC((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CB8C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CB8C(m, (c)->right);      }      fn_1_1DD74(fn_1_1CFF4(m), &(c)->pair);      fn_1_1DD4C(fn_1_1CFEC((void *)((TREE *)m)), (c), 1);      }      fn_1_1CFF4(m);      fn_1_1CFEC((void *)((TREE *)m));      __dl__FPv(b);      }      fn_1_1DD40(m);      fn_1_1DD3C(&m->root);      __dl__FPv(a);
    }
    (void)n;
    __dl__FPv(n);
}
#undef T2_FREE
#undef NOP_A
#undef NOP_B
#undef NOP_C
#undef DEL_N
#undef NOP_D
#undef NOP_E

#define T2_FREE fn_1_1D18C
#define NOP_A fn_1_1D5F4
#define NOP_B fn_1_1DDA0
#define NOP_C fn_1_1D5EC
#define DEL_N fn_1_1DD78
#define NOP_D fn_1_1DD48
#define NOP_E fn_1_1DD44
void fn_1_1D18C(TREE *m, TREENODE *volatile n)
{
    if (n->left != 0) {
        TREENODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          TREENODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D18C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D18C(m, (c)->right);      }      fn_1_1DDA0(fn_1_1D5F4(m), &(c)->pair);      fn_1_1DD78(fn_1_1D5EC((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D18C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D18C(m, (c)->right);      }      fn_1_1DDA0(fn_1_1D5F4(m), &(c)->pair);      fn_1_1DD78(fn_1_1D5EC((void *)((TREE *)m)), (c), 1);      }      fn_1_1D5F4(m);      fn_1_1D5EC((void *)((TREE *)m));      __dl__FPv(b);      }      if ((a)->right != 0) {          TREENODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D18C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D18C(m, (c)->right);      }      fn_1_1DDA0(fn_1_1D5F4(m), &(c)->pair);      fn_1_1DD78(fn_1_1D5EC((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D18C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D18C(m, (c)->right);      }      fn_1_1DDA0(fn_1_1D5F4(m), &(c)->pair);      fn_1_1DD78(fn_1_1D5EC((void *)((TREE *)m)), (c), 1);      }      fn_1_1D5F4(m);      fn_1_1D5EC((void *)((TREE *)m));      __dl__FPv(b);      }      fn_1_1DD48(m);      fn_1_1DD44(&m->root);      __dl__FPv(a);
    }
    if (n->right != 0) {
        TREENODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          TREENODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D18C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D18C(m, (c)->right);      }      fn_1_1DDA0(fn_1_1D5F4(m), &(c)->pair);      fn_1_1DD78(fn_1_1D5EC((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D18C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D18C(m, (c)->right);      }      fn_1_1DDA0(fn_1_1D5F4(m), &(c)->pair);      fn_1_1DD78(fn_1_1D5EC((void *)((TREE *)m)), (c), 1);      }      fn_1_1D5F4(m);      fn_1_1D5EC((void *)((TREE *)m));      __dl__FPv(b);      }      if ((a)->right != 0) {          TREENODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          TREENODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D18C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D18C(m, (c)->right);      }      fn_1_1DDA0(fn_1_1D5F4(m), &(c)->pair);      fn_1_1DD78(fn_1_1D5EC((void *)((TREE *)m)), (c), 1);      }      if ((b)->right != 0) {          TREENODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D18C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D18C(m, (c)->right);      }      fn_1_1DDA0(fn_1_1D5F4(m), &(c)->pair);      fn_1_1DD78(fn_1_1D5EC((void *)((TREE *)m)), (c), 1);      }      fn_1_1D5F4(m);      fn_1_1D5EC((void *)((TREE *)m));      __dl__FPv(b);      }      fn_1_1DD48(m);      fn_1_1DD44(&m->root);      __dl__FPv(a);
    }
    (void)n;
    __dl__FPv(n);
}
#undef T2_FREE
#undef NOP_A
#undef NOP_B
#undef NOP_C
#undef DEL_N
#undef NOP_D
#undef NOP_E
#pragma dont_inline reset

/* ===== Job r1p2: registry, list heads ===== */


/* Registry singleton (bss_14 in the sibling modules): type -> list head, type -> pre hook, type -> post hook. */
typedef struct EngReg_s {
    /* 0x00 */ TREE types;
    /* 0x10 */ TREE pre;
    /* 0x20 */ TREE post;
} ENGREG;

#pragma dont_inline on
/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
void *fn_1_1BA68(ENGREG *thisP, s16 del)
{

    if (thisP != 0) {
        TREENODE *it;
        TREENODE *volatile end;
        TREENODE *volatile b1;
        TREENODE *volatile e3;
        TREENODE *volatile e2;
        TREENODE *volatile e1;
        TREENODE **bp = &thisP->types.begin;
        TREENODE *b0 = *bp;

        b1 = b0;
        it = b1;
        e1 = (TREENODE *)&thisP->types.root;
        e2 = e1;
        e3 = e2;
        end = e3;

        while (it != end) {
            TREEPAIR *pp = &it->pair;
            LNODE *head = (LNODE *)pp->val;
            LNODE *h2;
            TREEPAIR *pp2;
            u8 empty;

            goto test;
        body: {
                LNODE *volatile t1 = head->prev;
                LNODE *volatile t2 = t1;
                ENGOBJ *o = (ENGOBJ *)t2;

                if (o != 0) {
                    o = ((ENGOBJ * (*)(ENGOBJ *, s32)) o->vtbl[2])(o, 1);
                }
            }
        test:
            empty = 0;
            if (head->next == head && head->next == head->prev) {
                empty = 1;
            }
            if (!empty) {
                goto body;
            }
            pp2 = &it->pair;
            h2 = (LNODE *)pp2->val;
            if (h2 != 0) {
                fn_1_1DDB0(h2, 0);
                __dl__FPv(h2);
            }
            fn_1_16C54(&it);
        }
        if (&thisP->post != 0) {
            if (&thisP->post != 0) {
                TREENODE **volatile p = &thisP->post.root;

                if (*p != 0) {
                    TREENODE **volatile q = &thisP->post.root;

                    fn_1_1D18C(&thisP->post, *q);
                }
            }
        }
        if (&thisP->pre != 0) {
            if (&thisP->pre != 0) {
                TREENODE **volatile p = &thisP->pre.root;

                if (*p != 0) {
                    TREENODE **volatile q = &thisP->pre.root;

                    fn_1_1D18C(&thisP->pre, *q);
                }
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                TREENODE **volatile p = &thisP->types.root;

                if (*p != 0) {
                    TREENODE **volatile q = &thisP->types.root;

                    fn_1_1CB8C(&thisP->types, *q);
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_30 = NULL;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p2: queue vector, event pair, hub holder ===== */

#pragma dont_inline off
static QENT *QEntDtor(QENT *x)
{
    return x;
}

/* vector<QENT>::clear: destroys the elements back to front and zeroes the count. */
void fn_1_19B60(PQ *v)
{
    QENT *it;
    QENT *begin;
    QENT *dd;
    QENT **pd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = QEntDtor(it);
    }
    v->count = 0;
}
#pragma dont_inline on

/* vector<QENT> dtor: clear, free the buffer, free the object. */
PQ *fn_1_19AD4(PQ *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_19B60(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            __dl__FPv(d);
        }
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

/* map<s32, set>::value_type dtor: frees the listener set. */
EVPAIR *fn_1_159F8(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_17680((TREE *)&p->set, (TREENODE *)*q1);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(p);
        }
    }
    return p;
}

/* allocator destroy of an EVPAIR element */
void fn_1_19934(void *alloc, void *elem)
{
    fn_1_159F8(elem, -1);
}

/* Map dtor (same shape as the hub map free). */
TREE *fn_1_197D4(TREE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            TREENODE **p = &m->root;
            TREENODE **p1 = p;

            if (*p1 != 0) {
                TREENODE **q = &m->root;
                TREENODE **q1 = q;

                fn_1_17680(m, *q1);
            }
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

/* Hub holder dtor: destroys the event hub (bss_70) and clears the singleton pointer (bss_14). */
void *fn_1_15C84(void *self, s16 del)
{
    if (self != 0) {
        EVHUB *tmp = lbl_1_bss_70;
        EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_70 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_19AD4((PQ *)&hub->queue, 0);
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

                        fn_1_16D0C((EVMAP *)hub, *q1);
                    }
                }
            }
            __dl__FPv(hub);
        }
        if (self != 0) {
            lbl_1_bss_14 = 0;
        }
        if (del > 0) {
            __dl__FPv(self);
        }
    }
    return self;
}

/* Model holder dtor: kills the model wrapper and clears the singleton pointer (bss_10). */
MODELREF **fn_1_C774(MODELREF **thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            MODELREF *m = *thisP;

            if (m != 0) {
                if (m != 0) {
                    fn_1_1F838(m, -1);
                }
                __dl__FPv(m);
            }
        }
        if (thisP != 0) {
            lbl_1_bss_10 = 0;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* operator delete[] (same as operator delete, different symbol). */
void fn_1_11520(void *ptr)
{
    lbl_1_bss_68 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_924, lbl_1_data_91C, 0x26);
    fn_1_11668(lbl_1_bss_68, ptr);
}
#pragma dont_inline reset

/* ===== Job r1p2: map<s32, T *> internals (find, insert, rotations, rebalance) ===== */

#pragma dont_inline off
static TREENODE **TRoot(TREE *m)
{
    return &m->root;
}

/* std::less<s32>. */
static u8 TLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

typedef struct TreeIter_s {
    TREENODE *node;
} TREEITER;

static TREEITER *TIterInit(TREEITER *self, TREENODE *n)
{
    self->node = n;
    return self;
}

static TREENODE *TParentOf(TREENODE *n)
{
    return (TREENODE *)(n->parent & ~1);
}

static u8 TIsRed(TREENODE *n)
{
    return (n->parent & 1) != 0;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
TREENODE **fn_1_1C708(TREENODE **out, TREE *m, s32 *key)
{
    TREENODE **cr = TRoot(m);
    TREENODE *cur = *cr;
    TREENODE *best = (TREENODE *)TRoot(m);

    while (cur != 0) {
        if (TLess(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (TREENODE *)&m->root || TLess(&m->cmp, key, &best->pair.key) != 0) {
        TREEITER *p = TIterInit((TREEITER *)out, (TREENODE *)&m->root);
        TREEITER *q = p;
        TREENODE ***po = &out;

        return *po;
    } else {
        TREEITER *p = TIterInit((TREEITER *)out, best);
        TREEITER *q = p;
    }
}

/* Insert a unique key: finds the slot, links a new node unless the key exists. */
TREEINS *fn_1_1CFF8(TREEINS *out, TREE *m, TREEPAIR *pair)
{
    TREENODE *pred = NULL;
    TREENODE *parent = (TREENODE *)TRoot(m);
    TREENODE **cr = TRoot(m);
    TREENODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (TLess(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || TLess(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        TREENODE *nn = fn_1_1D78C(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_16C6;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_16C7;
    return out;
}
#pragma dont_inline on

/* Allocates a node under `parent`, links it and rebalances. */
TREENODE *fn_1_1D78C(TREE *m, TREENODE *parent, u8 left, u8 upd, TREEPAIR *pair)
{
    TREENODE *n;
    TREENODE *n2;
    TREENODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_16FF);
        fn_800F6464();
    }
    n = __nw__FUl(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_16E5);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        TREEPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            TREEPAIR *d2 = dst;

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
        TREENODE **volatile rp = &m->root;

        fn_1_10AC4(n3, *rp);
    }
    if (upd != 0) {
        TREENODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* Red-black insert fixup. */
#pragma dont_inline off
void fn_1_10AC4(TREENODE *x, TREENODE *root)
{
    x->parent |= 1;
    while (x != root && TIsRed(TParentOf(x)) == 1) {
        if (TParentOf(x) == TParentOf(TParentOf(x))->left) {
            TREENODE *u = TParentOf(TParentOf(x))->right;

            if (u != 0 && TIsRed(u) == 1) {
                TREENODE *t = TParentOf(x);

                t->parent &= ~1;
                u->parent &= ~1;
                x = TParentOf(TParentOf(x));
                x->parent |= 1;
            } else {
                if (x == TParentOf(x)->right) {
                    x = TParentOf(x);
                    fn_1_10FCC(x, &root);
                }
                {
                    TREENODE *t = TParentOf(x);

                    t->parent &= ~1;
                }
                {
                    TREENODE *t = TParentOf(TParentOf(x));

                    t->parent |= 1;
                }
                fn_1_10F04(TParentOf(TParentOf(x)), &root);
            }
        } else {
            TREENODE *u = TParentOf(TParentOf(x))->left;

            if (u != 0 && TIsRed(u) == 1) {
                TREENODE *t = TParentOf(x);

                t->parent &= ~1;
                u->parent &= ~1;
                x = TParentOf(TParentOf(x));
                x->parent |= 1;
            } else {
                if (x == TParentOf(x)->left) {
                    x = TParentOf(x);
                    fn_1_10F04(x, &root);
                }
                {
                    TREENODE *t = TParentOf(x);

                    t->parent &= ~1;
                }
                {
                    TREENODE *t = TParentOf(TParentOf(x));

                    t->parent |= 1;
                }
                fn_1_10FCC(TParentOf(TParentOf(x)), &root);
            }
        }
    }
    {
        TREENODE *r = root;

        r->parent &= ~1;
    }
}

#define TPAR(n) ((TREENODE *)((n)->parent & ~1))

/* Right rotation: the left child moves up. */
void fn_1_10F04(TREENODE *x, TREENODE **root)
{
    TREENODE *y = x->left;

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
        TREENODE *p1 = TPAR(x);

        if (x == p1->left) {
            TREENODE *p2 = TPAR(x);

            p2->left = y;
        } else {
            TREENODE *p3 = TPAR(x);

            p3->right = y;
        }
    }
    y->right = x;
    x->parent = (u32)y | (x->parent & 1);
}

/* Left rotation: the right child moves up. */
void fn_1_10FCC(TREENODE *x, TREENODE **root)
{
    TREENODE *y = x->right;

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
        TREENODE *p1 = TPAR(x);

        if (x == p1->left) {
            TREENODE *p2 = TPAR(x);

            p2->left = y;
        } else {
            TREENODE *p3 = TPAR(x);

            p3->right = y;
        }
    }
    y->left = x;
    x->parent = (u32)y | (x->parent & 1);
}
#pragma dont_inline on

/* ===== Job r1p2: engine object list ===== */

typedef struct EngIns_s {
    TREENODE *it;
    u8 ok;
} ENGINS;

#pragma dont_inline on
/* Insert n before pos. */
void fn_1_1DE68(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Add an object to the list of its type; creates the list (and map entry) the first time. */
void fn_1_1BC94(ENGREG *reg, ENGOBJ *obj)
{
    TREEITER it;
    TREEITER end;
    s32 t0;
    TREEITER found;
    s32 key;
    TREENODE *e0;
    TREENODE *e1;

    t0 = obj->type;
    key = t0;
    fn_1_1C708((TREENODE **)&found, &reg->types, &key);
    it = found;
    e0 = (TREENODE *)&reg->types.root;
    e1 = e0;
    end.node = e1;
    if (it.node == end.node) {
        LNODE *head = __nw__FUl(8);
        LNODE *volatile hv;
        s32 volatile kv;
        TREEPAIR pair;
        TREEINS ins;
        TREEINS *ip;

        if (head != 0) {
            LNODE *h2 = head;

            fn_1_1DDA4((void **)h2);
            head = h2;
        }
        hv = head;
        kv = obj->type;
        pair.key = kv;
        pair.val = hv;
        fn_1_1CFF8(&ins, &reg->types, &pair);
        ip = &ins;
        it.node = ip->it;
    }
    {
        TREEPAIR *pp = &it.node->pair;
        LNODE *v = pp->val;

        fn_1_1DE68((LNODE *)obj, v);
    }
}

/* Base object ctor: list node, vtable (data_16A8), type; registers itself under its type. */
void *fn_1_1B810(ENGOBJ *thisP, s32 type)
{
    ENGOBJ *base = thisP;
    ENGREG *tmp;
    ENGREG *reg;

    fn_1_1DDA4((void **)base);
    thisP->vtbl = lbl_1_data_16A8;
    thisP->type = type;
    tmp = lbl_1_bss_30;
    reg = tmp;
    fn_1_1BC94(reg, thisP);
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p2: model wrapper methods, camera look ===== */

extern f32 lbl_1_rodata_538;
extern f32 lbl_1_rodata_53C;
extern f32 lbl_1_rodata_540;

typedef struct LookEx_s {
    /* 0x00 */ LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} LOOKEX;

#pragma dont_inline on
void fn_1_1F880(MODELREF *thisP, u32 attr)
{
    Hu3DModelAttrSet(thisP->id, attr);
}

/* Loads a 3D model from the data directory into the wrapper and sets the default attributes. */
void fn_1_1F418(MODELREF *thisP, s32 dataNum)
{
    fn_1_1F838(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    if (lbl_1_bss_88 != 0) {
        fn_1_1F880(thisP, 0x4000);
    }
    if (lbl_1_bss_89[0] != 0) {
        fn_1_1F880(thisP, 0x40000040);
        fn_1_1F880(thisP, 0x40000001);
    }
}

MODELREF *fn_1_1F3D4(MODELREF *thisP, s32 dataNum)
{
    thisP->id = -1;
    fn_1_1F418(thisP, dataNum);
    return thisP;
}

void fn_1_1FD38(MODELREF *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->id, (u8)!dynamicF);
}

void fn_1_1FC14(MODELREF *thisP, s16 layer)
{
    Hu3DModelLayerSet(thisP->id, layer);
}

void fn_1_1FC4C(MODELREF *thisP, u16 bit)
{
    Hu3DModelCameraSet(thisP->id, bit);
}

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_11E64(LOOK *look)
{
    look->up.x = lbl_1_rodata_538;
    look->up.y = lbl_1_rodata_53C;
    look->up.z = lbl_1_rodata_538;
    look->pos.x = lbl_1_rodata_538;
    look->pos.y = lbl_1_rodata_538;
    look->pos.z = lbl_1_rodata_540;
    look->target.x = lbl_1_rodata_538;
    look->target.y = lbl_1_rodata_538;
    look->target.z = lbl_1_rodata_538;
}

/* Look holder ctor: flags 0/0/1 and the default look. */
LOOKEX *fn_1_1545C(LOOKEX *p)
{
    p->f0 = 0;
    p->f1 = 0;
    p->f2 = 1;
    fn_1_11E64(&p->look);
    return p;
}
#pragma dont_inline reset

/* ===== Job r1p2: vector<s32>::insert ===== */

extern char lbl_1_data_D0[]; /* "vector::insert length error\n" */
extern char lbl_1_data_ED[]; /* "Memory allocation failure" */

#define VEC_MAX 0x3FFFFFFF

#pragma dont_inline off
static u32 VecAllocMax(void)
{
    return VEC_MAX;
}

static u32 VecMaxSize2(INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(INTVEC *vec)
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

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void fn_1_1518(INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
{
    u32 max;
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
    INTVEC *volatile vp;
    volatile u32 mx0;
    volatile u32 mx1;
    volatile u32 mx2;

    if (n == 0) {
        return;
    }
    vp = vec;
    mx0 = VEC_MAX;
    mx1 = mx0;
    mx2 = mx1;
    max = mx2;
    if (n > max || vec->count > max - n) {
        fprintf(&__files[2], lbl_1_data_D0);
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
    buf = __nw__FUl(cap * 4);
    if (buf == 0) {
        fprintf(&__files[2], lbl_1_data_ED);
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
        __dl__FPv(old);
    }
    vec->count = newCount;
    vec->unk0 = cap;
}
#pragma dont_inline reset

/* ===== Job r1p2: Game destructor ===== */

/* Sub object of the Game (0x5C bytes): hub holder at +0, object registry at +4, view at +0x34. */
typedef struct GameSub_s {
    /* 0x00 */ u8 hubHolder[4];
    /* 0x04 */ ENGREG reg;
    /* 0x34 */ VIEW view;
} GAMESUB;

/* Holder of the scene sub object pointer. */
typedef struct SubHolder_s {
    /* 0x0 */ GAMESUB *sub;
} SUBHOLDER;

/* The Game object (0x380 bytes): the shell base at +0, the script thread at +0x30. */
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

extern void *lbl_1_data_120[];
extern GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
extern struct CThread_s *fn_1_24C3C(struct CThread_s *thread, s16 del);

#pragma dont_inline on
/* Game destructor (vtable data_120 +8): frees the event broadcaster, the scene sub object and the script thread. */
GAMEOBJ *fn_1_1BC4(GAMEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_120;
        thisP->thrVtbl = (void **)((u8 *)lbl_1_data_120 + 0x18);
        fn_1_1ABD4(&thisP->events, -1);
        if (&thisP->sub != 0) {
            GAMESUB *sub = thisP->sub;

            if (sub != 0) {
                fn_1_FA4(&sub->view, -1);
                fn_1_1BA68(&sub->reg, -1);
                fn_1_15C84(sub, -1);
                __dl__FPv(sub);
            }
        }
        if (&thisP->modelHolder != 0) {
            fn_1_C774(thisP->modelHolder, 1);
        }
        fn_1_24C3C((struct CThread_s *)&thisP->thrVtbl, 0);
        GameShell_dtor((GAMESHELL *)thisP, 0);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p2: camera object constructor ===== */

extern f32 lbl_1_rodata_1E0;
extern f32 lbl_1_rodata_1E4;
extern f32 lbl_1_rodata_1E8;
extern f32 lbl_1_rodata_1EC;
extern Vec lbl_1_data_1D8;
extern void *lbl_1_data_1E4[];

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

#pragma dont_inline on
CAMOBJ *fn_1_3C24(CAMOBJ *thisP)
{
    CAMSTATE *c;
    HU3D_CAMERA *cam;
    s16 mid;
    Vec *a;
    Vec *b;
    Vec *d;
    Vec *a2;
    Vec *b2;
    Vec *d2;
    Vec tmp;

    lbl_1_bss_34 = (s32)thisP;
    fn_1_1B810(&thisP->base, 8);
    thisP->base.vtbl = lbl_1_data_1E4;
    fn_1_1F3D4(&thisP->model, 0x5F0000);
    fn_1_1545C(&thisP->look);
    Hu3DCameraCreate(1);
    mid = (s16)thisP->model.id;
    Hu3DModelCameraInfoSet(mid, 1);
    Hu3DCameraViewportSet(1, lbl_1_rodata_1E0, lbl_1_rodata_1E0, lbl_1_rodata_1E4, lbl_1_rodata_1E8, lbl_1_rodata_1E0,
                          lbl_1_rodata_1EC);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    fn_1_1F880(&thisP->model, 1);
    cam = &Hu3DCamera[0];
    c = &thisP->cam;
    c->pos.x = cam->pos.x;
    c->pos.y = cam->pos.y;
    c->pos.z = cam->pos.z;
    a = &c->pos;
    b = a;
    d = b;
    c->look.pos.x = d->x;
    c->look.pos.y = d->y;
    c->look.pos.z = d->z;
    c->look.up.x = cam->up.x;
    c->look.up.y = cam->up.y;
    c->look.up.z = cam->up.z;
    c->target.x = cam->target.x;
    c->target.y = cam->target.y;
    c->target.z = cam->target.z;
    a2 = &c->target;
    b2 = a2;
    d2 = b2;
    c->look.target.x = d2->x;
    c->look.target.y = d2->y;
    c->look.target.z = d2->z;
    c->flag = 0;
    fn_1_11E64(&thisP->look.look);
    tmp = lbl_1_data_1D8;
    thisP->vec = tmp;
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p3 ===== */

extern u8 lbl_1_data_15F0;
extern u8 lbl_1_data_15F1;
extern u8 lbl_1_data_15F2;
extern u8 lbl_1_data_15F3;
extern char lbl_1_data_1609[]; /* "Memory allocation failure" */
extern char lbl_1_data_1623[]; /* "tree::insert length error" */

#pragma dont_inline off
static FNNODE **IdFn(FNNODE **p)
{
    return p;
}
#pragma dont_inline on

/* Functor constructor: base vtable, then the derived one. */
void fn_1_162DC(FUNCTOR *f)
{
    f->vtbl = (FUNCTORVTBL *)lbl_1_data_AC;
    f->vtbl = (FUNCTORVTBL *)lbl_1_data_15E0;
}

/* map<s32, T *> header init (size, root, comparator, begin = end). */
void fn_1_1B660(TREE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        TREENODE *r = (TREENODE *)&m->root;
        TREENODE **bp = &m->begin;

        *bp = r;
    }
}

/* set<FUNCTOR *> header init. */
void fn_1_17D20(FNSET *s, u8 *a, u8 *b)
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

/* Print the message and abort. */
void fn_1_1AB04(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

/* Allocate n 16 byte elements (vector<QENT> allocator). */
void *fn_1_19A70(void *alloc, u32 n)
{
    void *p = __nw__FUl(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1609);
        fn_800F6464();
    }
    return p;
}

/* Set the parent pointer of a node keeping the color bit. */
void fn_1_1884C(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

void fn_1_19A3C(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

u8 fn_1_1881C(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

void fn_1_187C4(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_187F0(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

/* Red-black tree node accessors. */
#pragma dont_inline off
static u32 RbPar(FNNODE *n)
{
    u32 *volatile p = &n->parent;

    return *p & ~1u;
}

static void RbSetP(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

static u8 RbIsRed(FNNODE *n)
{
    FNNODE *volatile m = n;
    u8 r = (m->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

static void RbCol(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

#define RB_PAR(n) ((FNNODE *)RbPar(n))
#define RB_RED(n) RbIsRed(n)
#define RB_SETPAR(n, p) RbSetP(&(n)->parent, (u32)(p))
#define RB_SETRED(n) RbCol(n, 1)
#define RB_SETBLK(n) RbCol(n, 0)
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

/* Red-black tree erase fixup (std::set / map node removal): unlink z, rebalance up to root. */
void fn_1_1899C(FNNODE *z, FNNODE *root)
{
    FNNODE *y = z;
    FNNODE *x;
    FNNODE *xp;
    FNNODE *w;
    volatile u8 left;
    volatile u8 black;

    if (z->left != 0 && z->right != 0) {
        if (y->right != 0) {
            FNNODE *volatile t = y->right;
            FNNODE *volatile t2;

            while (t->left != 0) {
                t = t->left;
            }
            t2 = t;
            y = t2;
        } else {
            goto test;
        body:
            y = RB_PAR(y);
        test:
            if (y != RB_PAR(y)->left) {
                goto body;
            }
            y = RB_PAR(y);
        }
    }
    x = y->left != 0 ? y->left : y->right;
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
    black = RB_RED(y) == 0;
    if (y != z) {
        RbSetP(&y->parent, z->parent & ~1u);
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
#pragma dont_inline on
#pragma dont_inline reset


#pragma dont_inline on
#pragma dont_inline off
/* set<FUNCTOR *> copy constructor. */
FNSET *fn_1_17C1C(FNSET *dst, FNSET *src)
{
    dst->size = src->size;
    dst->root = src->root;
    dst->begin = src->begin;
    {
        FNNODE **pa = &src->root;

        if (*pa != 0) {
            FNNODE **pb = &src->root;
            FNNODE *sr = *pb;
            FNNODE **rp;
            FNNODE *copy;
            FNNODE **t1;
            FNNODE **t2;
            u32 *par;
            FNNODE **bp;
            FNNODE **t3;
            FNNODE *x;

            FNNODE **volatile rv = IdFn(&dst->root);
            rp = rv;
            copy = fn_1_180D4(dst, sr);
            *rp = copy;
            t1 = IdFn(&dst->root);
            t2 = IdFn(&dst->root);
            par = &(*t2)->parent;
            *par = (u32)t1 | (*par & 1);
            bp = IdFn(&dst->begin);
            t3 = IdFn(&dst->root);
            x = *t3;
            while (x->left != 0) {
                x = x->left;
            }
            *bp = x;
        } else {
            FNNODE **bp = &dst->begin;

            *bp = (FNNODE *)IdFn(&dst->root);
        }
    }
    return dst;
}
#pragma dont_inline on

EVPAIR *fn_1_1977C(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_17C1C(dst, set);
    return self;
}

FNSET *fn_1_19A00(FNSET *dst, FNSET *src)
{
    fn_1_17C1C(dst, src);
    return dst;
}

EVPAIR *fn_1_199B4(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_19A00(&dst->set, &src->set);
    return dst;
}

void fn_1_19960(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_199B4(p, srcv);
    }
}

EVNODE *fn_1_17E48(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair)
{
    EVNODE *nn;
    EVNODE *nn2;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1623);
        fn_800F6464();
    }
    nn = __nw__FUl(0x1C);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_1609);
        fn_800F6464();
    }
    nn2 = nn;
    fn_1_19960(m, &nn2->pair, pair);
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

        fn_1_10AC4((TREENODE *)nn2, (TREENODE *)*rp);
    }
    if (upd != 0) {
        EVNODE **bp = &m->begin;

        *bp = nn2;
    }
    return nn2;
}

FNNODE *fn_1_17F88(FNSET *s, FNNODE *parent, u8 left, u8 upd, FUNCTOR **key)
{
    FNNODE *nn;
    FNNODE *nn2;
    s32 maxn = -1;

    if ((u32)s->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1623);
        fn_800F6464();
    }
    nn = __nw__FUl(0x10);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_1609);
        fn_800F6464();
    }
    nn2 = nn;
    {
        FUNCTOR **volatile dstv = &nn2->key;
        FUNCTOR **dst = dstv;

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

        fn_1_10AC4((TREENODE *)nn2, (TREENODE *)*rp);
    }
    if (upd != 0) {
        FNNODE **bp = &s->begin;

        *bp = nn2;
    }
    return nn2;
}
#pragma dont_inline on
#define FN_COPY3(c, s, par, fld) \
    c = fn_1_19A70(fn_1_174D4(dst), 1); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_180D4(dst, (s)->left); \
        fn_1_1884C(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_180D4(dst, (s)->right); \
        fn_1_1884C(&c->right->parent, (u32)c); \
    } \
    fn_1_19A3C(fn_1_174DC(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_187F0(c, fn_1_1881C(s)); \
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
        FNNODE *tmp = __nw__FUl(0x10); \
        if (tmp == 0) { \
            fn_1_1AB04(lbl_1_data_1609); \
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
        FUNCTOR **kp = &p->key; \
        fn_1_174DC(dst); \
        kp = (FUNCTOR **)fn_1_1AAFC(4, (s32)kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_1881C(s); \
        fn_1_187C4(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

FNNODE *fn_1_180D4(FNSET *dst, FNNODE *src)
{
    FNNODE *top;
    FNNODE *a1, *a2, *a3, *a4, *a5, *a6;
    FNNODE *b1, *b2, *b3, *b4, *b5, *b6;
    FNNODE *n;

    {
        FNNODE **volatile pr0 = &dst->root;
        FNNODE **pr = pr0;

        n = __nw__FUl(0x10);
        if (n == 0) {
            fprintf(&__files[2], lbl_1_data_1609);
            fn_800F6464();
        }
        top = n;
        top->right = top->left = 0;
    }
    if (src->left != 0) {
        FNNODE *s1 = src->left;

        FN_COPY2(a1, s1, top, left, a2, a3)
    }
    if (src->right != 0) {
        FNNODE *s1 = src->right;

        FN_COPY2(b1, s1, top, right, b2, b3)
    }
    {
        FUNCTOR **kp = &top->key;

        if (kp != 0) {
            *kp = src->key;
        }
    }
    if (fn_1_1881C(src) != 0) {
        top->parent |= 1;
    } else {
        top->parent &= ~1;
    }
    return top;
}
#pragma dont_inline reset

#pragma dont_inline off
static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
#pragma dont_inline on

#pragma dont_inline off
/* map<s32, set>::insert(pair) */
EVINS *fn_1_174EC(EVINS *out, EVMAP *m, EVPAIR *pair)
{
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
        EVNODE *nn = fn_1_17E48(m, parent, left, upd, pair);

        EVNODE *volatile nv = nn;
        out->it = nv;
        out->ok = lbl_1_data_15F2;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_15F3;
    return out;
}

/* set<FUNCTOR *>::insert(key) */
FNINS *fn_1_17AE0(FNINS *out, FNSET *s, FUNCTOR **key)
{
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
        FNNODE *nn = fn_1_17F88(s, parent, left, upd, key);
        FNNODE *volatile nv = nn;
        out->it = nv;
        out->ok = lbl_1_data_15F0;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_15F1;
    return out;
}
#pragma dont_inline on

#pragma dont_inline on
/* Add functor f to the set for key, creating the set first when the key is new. */
void fn_1_1584C(EVMAP *m, s32 key, FUNCTOR *f)
{
    EVITER it;
    EVITER found;
    EVITER end;
    EVNODE *e0;
    EVNODE *e1;

    fn_1_16B48(&found.node, m, &key);
    it = found;
    e0 = (EVNODE *)&m->root;
    e1 = e0;
    end.node = e1;
    if (it.node == end.node) {
        u8 cb;
        u8 ca;
        FNSET s;
        EVPAIR p;
        EVPAIR q;
        EVINS res;
        EVPAIR *qp = &q;
        FNSET *qs;
        EVINS *rp0;
        EVINS *rp1;

        fn_1_17D20(&s, &ca, &cb);
        fn_1_1977C(&p, key, &s);
        qp->key = p.key;
        qs = &qp->set;
        fn_1_17C1C(qs, &p.set);
        fn_1_174EC(&res, m, qp);
        rp0 = &res;
        rp1 = rp0;
        it.node = rp1->it;
        {
            FNNODE **volatile v1 = &q.set.root;
            FNNODE **rp = v1;

            if (*rp != 0) {
                FNNODE **volatile v2 = &q.set.root;
                FNNODE **rq = v2;

                fn_1_17680((TREE *)&q.set, (TREENODE *)*rq);
            }
        }
        {
            FNNODE **volatile v1 = &p.set.root;
            FNNODE **rp = v1;

            if (*rp != 0) {
                FNNODE **volatile v2 = &p.set.root;
                FNNODE **rq = v2;

                fn_1_17680((TREE *)&p.set, (TREENODE *)*rq);
            }
        }
        {
            FNNODE **volatile v1 = &s.root;
            FNNODE **rp = v1;

            if (*rp != 0) {
                FNNODE **volatile v2 = &s.root;
                FNNODE **rq = v2;

                fn_1_17680((TREE *)&s, (TREENODE *)*rq);
            }
        }
    }
    {
        EVPAIR *volatile pv = &it.node->pair;
        EVPAIR *pr = pv;
        FNSET *vs = &pr->set;
        FNINS r;
        FNINS r1;
        FNINS r2;
        FNNODE *volatile t30;

        fn_1_17AE0(&r, vs, &f);
        r1.it = r.it;
        r1.ok = r.ok;
        t30 = r1.it;
        r2.it = t30;
        r2.ok = (u8)r1.ok;
    }
}
#pragma dont_inline on

/* Register functor f for event key on the hub. */
void fn_1_163E4(FUNCTOR *f, s32 key)
{
    EVHUB *hub;
    EVHUB *tmp = lbl_1_bss_70;
    hub = tmp;

    fn_1_1584C(&hub->map, key, f);
}

extern char lbl_1_data_1670[]; /* "tree::insert length error" */
extern char lbl_1_data_168B[]; /* "Memory allocation failure" */

#pragma dont_inline on
/* Allocates a node under `parent`, links it and rebalances (registry map copy of fn_1_1D78C). */
TREENODE *fn_1_1B6A0(TREE *m, TREENODE *parent, u8 left, u8 upd, TREEPAIR *pair)
{
    TREENODE *n;
    TREENODE *n2;
    TREENODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1670);
        fn_800F6464();
    }
    n = __nw__FUl(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_168B);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        TREEPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            TREEPAIR *d2 = dst;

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
        TREENODE **volatile rp = &m->root;

        fn_1_10AC4(n3, *rp);
    }
    if (upd != 0) {
        TREENODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}
#pragma dont_inline reset

#pragma dont_inline off
/* map::insert without the duplicate check: finds the slot and links a node; *out = the new node. */
void fn_1_1B58C(TREENODE **out, TREE *m, TREEPAIR *pair)
{
    TREENODE *parent = (TREENODE *)TRoot(m);
    TREENODE **cr = TRoot(m);
    TREENODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    TREENODE *nn;
    TREENODE **po;
    TREENODE **po2;

    while (cur != 0) {
        parent = cur;
        if (TLess(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    nn = fn_1_1B6A0(m, parent, left, upd, pair);
    *out = nn;
    po = out;
    po2 = po;
}
#pragma dont_inline on

/* Register obj under type key. */
void fn_1_1AD14(REGISTRY *self, void *obj, s32 key)
{
    TREEPAIR pair;
    TREENODE *res;
    TREE *m;
    TREE *t;

    pair.key = key;
    pair.val = obj;
    t = self->map;
    m = t;
    fn_1_1B58C(&res, m, &pair);
}

/* Event broadcaster / registry constructor: functor base, registry vtable, empty map; registers itself for key. */
REGISTRY *fn_1_1AB40(REGISTRY *self, s32 key)
{
    TREE *t;

    fn_1_162DC((FUNCTOR *)self);
    self->vtbl = lbl_1_data_1660;
    t = __nw__FUl(0x10);
    if (t != 0) {
        TREE *a = t;
        u8 cb;
        u8 ca;
        TREE *b;

        fn_1_1B660(a, &ca, &cb);
        b = a;
        t = b;
    }
    {
        TREE *c = t;

        self->map = c;
    }
    fn_1_163E4((FUNCTOR *)self, key);
    return self;
}

/* ===== Job r1p3: char objects, hooks ===== */

extern void *lbl_1_data_7F4[];

#pragma dont_inline on
/* Base ctor (vtable 8C) then the derived vtable (7C). */
BASEOBJ *fn_1_E4(BASEOBJ *thisP, PLAYERREF *owner)
{
    thisP->vtbl = lbl_1_data_8C;
    thisP->owner = owner;
    thisP->vtbl = lbl_1_data_7C;
    return thisP;
}

/* Create a hook object from the payload and register it under key. */
void fn_1_CDB8(REGISTRY *reg, s32 *src, s32 key)
{
    HOOKOBJ *o = __nw__FUl(0x14);

    if (o != 0) {
        HOOKOBJ *a = o;
        HOOKOBJ *b;

        a->vtbl = lbl_1_data_AC;
        a->vtbl = lbl_1_data_7F4;
        a->w[0] = src[0];
        a->w[1] = src[1];
        a->w[2] = src[2];
        a->w[3] = src[3];
        b = a;
        o = b;
    }
    fn_1_1AD14(reg, o, key);
}

/* Create the char motions for the given keys and cache them. */
void fn_1_14620(CHAR *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        MOTENT *pos;
        MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = (void **)&c->motions.data;
        pos = (MOTENT *)*pd + c->motions.count;
        fn_1_14D34(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}

/* Create the char model (model kind selects the layer flag) and apply the debug attrs. */
CHAR *fn_1_1F5C0(CHAR *thisP, s32 charNo, s32 kind)
{
    s32 flag = 0;
    s16 id;
    s32 sel;

    switch (kind) {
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
    sel = flag;
    id = CharModelCreate(charNo, sel);
    thisP->model = id;
    if (lbl_1_bss_88 != 0) {
        fn_1_1F880((MODELREF *)thisP, 0x4000);
    }
    if (lbl_1_bss_89[0] != 0) {
        fn_1_1F880((MODELREF *)thisP, 0x40000040);
        fn_1_1F880((MODELREF *)thisP, 0x40000001);
    }
    return thisP;
}

CHAR *fn_1_1429C(CHAR *c, s32 id, s32 kind)
{
    fn_1_1F5C0(c, id, kind);
    c->id = id;
    {
        MOTVEC *m1 = &c->motions;
        MOTVEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

/* Player char object constructor: remember the slot and build the CHAR for its character. */
CHAROBJ *fn_1_22F70(CHAROBJ *thisP, s32 slot, s32 kind)
{
    fn_1_23030(&thisP->slot, slot);
    fn_1_1429C(&thisP->chr, GwPlayerConf[slot].charNo, kind);
    return thisP;
}


void fn_1_13A4(VIEW *thisP)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        void *obj = __nw__FUl(0x7C);

        if (obj != 0) {
            obj = fn_1_B2F4(obj, i);
        }
    }
}

void fn_1_1F9A0(MODELREF *thisP, Vec *v)
{
    Hu3DModelPosSet(thisP->id, v->x, v->y, v->z);
}

void fn_1_1FAC0(MODELREF *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->id, 0.0f, y, 0.0f);
}
#pragma dont_inline reset

extern void *lbl_1_data_32C[];
extern PTMF lbl_1_data_0;
extern PTMF lbl_1_data_C;
extern PTMF lbl_1_data_18;
extern PTMF lbl_1_data_24;

#pragma dont_inline on
/* Create a hook object (vtable 9C) from the delegate and register it under key. */
void fn_1_ABC(REGISTRY *reg, s32 *src, s32 key)
{
    HOOKOBJ *o = __nw__FUl(0x14);

    if (o != 0) {
        HOOKOBJ *a = o;
        HOOKOBJ *b;

        a->vtbl = lbl_1_data_AC;
        a->vtbl = lbl_1_data_9C;
        a->w[0] = src[0];
        a->w[1] = src[1];
        a->w[2] = src[2];
        a->w[3] = src[3];
        b = a;
        o = b;
    }
    fn_1_1AD14(reg, o, key);
}

/* Same with vtable 32C. */
void fn_1_5CC8(REGISTRY *reg, s32 *src, s32 key)
{
    HOOKOBJ *o = __nw__FUl(0x14);

    if (o != 0) {
        HOOKOBJ *a = o;
        HOOKOBJ *b;

        a->vtbl = lbl_1_data_AC;
        a->vtbl = lbl_1_data_32C;
        a->w[0] = src[0];
        a->w[1] = src[1];
        a->w[2] = src[2];
        a->w[3] = src[3];
        b = a;
        o = b;
    }
    fn_1_1AD14(reg, o, key);
}

#define HOOK_REG(srcpm, key) \
    { \
        PTMF a = srcpm; \
        PTMF b = a; \
        PTMF c = b; \
        PTMF *pc = &c; \
        DELEGATE dg; \
        DELEGATE *p1; \
        DELEGATE *p2; \
        dg.pm = c; \
        dg.self = thisP; \
        p1 = &dg; \
        p2 = &dg; \
        fn_1_ABC(&thisP->reg, (s32 *)&dg, key); \
    }

/* State object constructor (class d6C): owner, slot, empty registry with three delegate hooks (events 0..2). */
HOOKSTATE *fn_1_3F0(HOOKSTATE *thisP, PLAYERREF *owner, s32 slot)
{
    PTMF tmp;

    thisP->s.vtbl = lbl_1_data_8C;
    thisP->s.owner = (STATEOWNER *)owner;
    thisP->s.vtbl = lbl_1_data_6C;
    thisP->s.idx = slot;
    thisP->s.state = 0;
    thisP->s.val28 = 0;
    thisP->s.cnt = 0;
    fn_1_1AB40(&thisP->reg, 1);
    HOOK_REG(lbl_1_data_0, 0)
    HOOK_REG(lbl_1_data_C, 1)
    {
        PTMF a = lbl_1_data_18;
        PTMF b = a;
        PTMF c = b;
        PTMF *pc = &c;
        DELEGATE dg;
        DELEGATE *p1;
        DELEGATE *p2;

        dg.pm = c;
        dg.self = thisP;
        p1 = &dg;
        p2 = &dg;
        fn_1_ABC(&thisP->reg, (s32 *)&dg, 2);
    }
    tmp = lbl_1_data_24;
    thisP->s.cb = tmp;
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p3: player list ===== */

extern void *lbl_1_data_160[];

#pragma dont_inline on
/* Collect every engine object of the given type into *out (walks the circular list of that type). */
void fn_1_1C45C(s32 type, INTVEC *out)
{
    s32 key;
    ENGREG *tmp;
    ENGREG *tmp2;
    ENGREG *reg;
    TREEITER found;
    TREEITER it;
    TREENODE *end;
    TREENODE *e1;
    LNODE *head;
    LNODE *hd;
    LNODE *volatile hv;
    LNODE *volatile c20;
    LNODE *volatile c1c;
    LNODE *volatile c10;
    LNODE *volatile c0c;
    LNODE *cur;
    TREEPAIR *pp;

    out->count = 0;
    key = type;
    tmp = lbl_1_bss_30;
    tmp2 = tmp;
    reg = tmp2;
    {
        TREE *ty = &reg->types;

        fn_1_1C708((TREENODE **)&found, ty, &key);
    }
    it = found;
    e1 = (TREENODE *)&reg->types.root;
    end = e1;
    if (it.node == end) {
        head = NULL;
    } else {
        pp = &it.node->pair;
        head = pp->val;
    }
    hd = head;
    if (hd != 0) {
        LNODE *h2 = hd;
        s32 **pd;

        c20 = h2->next;
        c1c = c20;
        cur = c1c;
        hv = h2;
        while (cur != hv) {
            pd = (s32 **)&out->data;
            fn_1_1518(out, *pd + out->count, 1, (s32 *)&cur);
            c10 = cur->next;
            c0c = c10;
            cur = c0c;
        }
    }
}

/* Gather the four player slot objects (type 5) and copy their state into per player arrays. */
void fn_1_26E8(CHARLIST *thisP)
{
    INTVEC tmp;
    INTVEC *tp = &tmp;
    INTVEC *tp2;
    s32 i;
    CHRSLOT *obj;

    tp2 = tp;
    tp2->unk0 = 0;
    tp2->count = 0;
    tp2->data = NULL;
    fn_1_1C45C(5, &tmp);
    for (i = 0; i < 4; i++) {
        s32 *pe = tmp.data + i;
        s32 *pe2 = pe;
        CHRSLOT *a;
        CHRSLOT *b;
        CHRSLOT *c;
        CHRSLOT *d;
        CHRSLOT *e;
        s32 **pdat;

        obj = (CHRSLOT *)*pe2;
        a = obj;
        thisP->pos[i].x = a->pos.x;
        *(f32 *)((u8 *)&thisP->pos[i] + 4) = a->pos.y;
        *(f32 *)((u8 *)&thisP->pos[i] + 8) = a->pos.z;
        b = obj;
        thisP->val[i] = b->val50;
        c = obj;
        thisP->flag[i] = c->flag58;
        d = obj;
        thisP->num[i] = d->val5C;
        e = obj;
        thisP->flag2[i] = e->flag61;
        thisP->pad[i] = fn_1_23038(&obj->player);
        pdat = (s32 **)&thisP->slots.data;
        fn_1_1518(&thisP->slots, *pdat + thisP->slots.count, 1, (s32 *)&obj);
    }
    if (tmp.data != 0) {
        s32 *d = tmp.data;

        __dl__FPv(d);
    }
}

/* Player list object (engine type 8): remembers itself in bss_2C and gathers the player slots. */
CHARLIST *fn_1_244C(CHARLIST *thisP)
{
    CHARLIST *base;
    INTVEC *sv;
    INTVEC *sv2;
    INTVEC *sv3;

    fn_1_1B810((ENGOBJ *)thisP, 8);
    sv = &thisP->slots;
    if (sv != 0) {
        sv = (INTVEC *)((u8 *)sv - 0x10);
    }
    lbl_1_bss_2C = (CHARLIST *)sv;
    ((ENGOBJ *)thisP)->vtbl = lbl_1_data_160;
    sv2 = &thisP->slots;
    sv3 = sv2;
    sv3->unk0 = 0;
    sv3->count = 0;
    sv3->data = NULL;
    fn_1_26E8(thisP);
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p3: windows, ramp values ===== */

extern f32 lbl_1_rodata_360;
extern f32 lbl_1_rodata_364;
extern f32 lbl_1_rodata_368;
extern f32 lbl_1_rodata_36C;
extern f32 lbl_1_rodata_370;
extern PTMF lbl_1_data_658;
extern char lbl_1_data_6B2[]; /* "vector::insert length error" style */
extern char lbl_1_data_6C7[]; /* "Memory allocation failure" */
extern f64 lbl_1_rodata_3E8;
extern f64 lbl_1_rodata_3F0;

#pragma dont_inline on
/* Start motion mot on the slot unless it is already playing; flag selects the shift flags. */
void fn_1_B85C(CHRSLOT *thisP, u32 mot, u8 flag, f32 blend)
{
    if (thisP->curMot != mot) {
        s32 flags;

        if (flag != 0) {
            flags = 0x40000001;
        } else {
            flags = 0;
        }
        fn_1_147A8(&thisP->chr, mot, blend, lbl_1_rodata_3C4, flags);
        thisP->curMot = mot;
    }
}

void fn_1_B1F0(BLENDV *v, s32 mode, f32 a, f32 b)
{
    v->mode = mode;
    v->zero = 0;
    if (mode == 0) {
        v->x = b;
        v->y = b;
        v->z = b;
    } else {
        v->x = a;
        v->y = a;
        v->z = b;
    }
}

void fn_1_B1AC(BLENDV *v, f32 b, s32 mode)
{
    fn_1_B1F0(v, mode, v->x, b);
}

/* vector<s32>(first, last): copies the range into a new buffer. */
void fn_1_B070(INTVEC *out, s32 *volatile first, s32 *volatile last, u8 *a)
{
    u8 c1;
    u8 c2 = c1;
    s32 n = last - first;
    s32 n2 = n;
    s32 n3 = n2;
    INTVEC *o1 = out;
    INTVEC *o2;
    s32 maxn = 0x3FFFFFFF;
    s32 maxn2 = maxn;

    o1->unk0 = n3;
    out->count = n3;
    o2 = out;
    if ((u32)out->count > (u32)maxn2) {
        fprintf(&__files[2], lbl_1_data_6B2);
        fn_800F6464();
    }
    if (out->count != 0) {
        s32 **pd = (s32 **)&out->data;
        INTVEC *volatile ov = out;
        INTVEC *ov2 = ov;
        s32 cnt = out->count;
        s32 *buf;
        s32 **pd2;
        s32 *base;
        s32 *dst;
        s32 *src;

        buf = __nw__FUl(cnt << 2);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_6C7);
            fn_800F6464();
        }
        *pd = buf;
        pd2 = (s32 **)&out->data;
        base = *pd2;
        dst = base;
        for (src = first; src < last; src++) {
            *dst = *src;
            dst++;
        }
    }
}

void fn_1_AFDC(INTVEC *out, INTVEC *src)
{
    INTVEC *sp = src;
    u8 c2;
    u8 c;
    u8 *pc;
    s32 **pa;
    s32 *last;
    s32 **pb;
    s32 *first;

    out->unk0 = 0;
    out->count = 0;
    out->data = NULL;
    c2 = c;
    pc = &c2;
    pa = (s32 **)&src->data;
    last = *pa + src->count;
    pb = (s32 **)&src->data;
    first = *pb;
    fn_1_B070(out, first, last, pc);
}

/* Window object constructor: ramp values, a copy of the source vector, and the (hidden) message window. */
WINOBJ *fn_1_A974(WINOBJ *thisP, INTVEC *src)
{
    INTVEC *v;
    INTVEC *v2;
    volatile f32 h;
    volatile f32 w;
    BLENDV tmp;
    PTMF tv;
    f32 x;

    thisP->val4 = 0;
    thisP->flag8 = 0;
    thisP->flag14 = 0;
    fn_1_B1AC(&thisP->a, lbl_1_rodata_360, 0);
    fn_1_B1AC(&thisP->b, lbl_1_rodata_360, 0);
    v = &thisP->vec;
    v2 = v;
    fn_1_AFDC(v2, src);
    HuWinInit(0);
    w = lbl_1_rodata_364;
    h = lbl_1_rodata_368;
    fn_1_B1AC(&tmp, lbl_1_rodata_36C, 0);
    thisP->b = tmp;
    thisP->f40 = lbl_1_rodata_370;
    x = thisP->b.x;
    thisP->win = HuWinExCreate(x, thisP->f40, (s16)(s32)w, (s16)(s32)h, 0x13);
    HuWinDispOff(thisP->win);
    tv = lbl_1_data_658;
    thisP->cb = tv;
    return thisP;
}

/* Yaw angle in degrees of a direction vector (atan2(x, z)). */
f32 fn_1_C93C(Vec *v)
{
    return lbl_1_rodata_3E8 * atan2(v->x, v->z) / lbl_1_rodata_3F0;
}
#pragma dont_inline reset

/* ===== Job r1p3: player slot constructor ===== */

extern void *lbl_1_data_7E4[];
extern PTMF lbl_1_data_6E8;
extern PTMF lbl_1_data_6F4;
extern PTMF lbl_1_data_700;
extern PTMF lbl_1_data_70C;
extern u32 lbl_1_rodata_394[8];
extern s32 lbl_1_rodata_3B4[4];
extern f32 lbl_1_rodata_3C8;

#define SLOT_HOOK(srcpm, key) \
    { \
        PTMF a = srcpm; \
        PTMF b = a; \
        PTMF c = b; \
        PTMF *pc = &c; \
        DELEGATE dg; \
        DELEGATE *p1; \
        DELEGATE *p2; \
        dg.pm = c; \
        dg.self = thisP; \
        p1 = &dg; \
        p2 = &dg; \
        fn_1_CDB8(&thisP->reg, (s32 *)&dg, key); \
    }

#pragma dont_inline on
/* Player slot object constructor: char model, controller (COM state machine or plain), hooks, start pose. */
CHRSLOT *fn_1_B2F4(CHRSLOT *thisP, s32 slot)
{
    BASEOBJ *ctrl;
    BASEOBJ *ctrl2;
    BASEOBJ *old;
    CHRSLOT *cp;
    CHAR *chp;
    s16 sh1;
    s16 sh2;
    PTMF tv;

    fn_1_1B810((ENGOBJ *)thisP, 5);
    fn_1_22F70((CHAROBJ *)&thisP->player, slot, 0);
    thisP->vtbl = lbl_1_data_7E4;
    thisP->slot = slot;
    thisP->curMot = -1;
    thisP->val5C = 0;
    thisP->flag60 = 0;
    thisP->flag61 = 0;
    thisP->ctrl = NULL;
    fn_1_1AB40(&thisP->reg, 0);
    SLOT_HOOK(lbl_1_data_6E8, 0)
    SLOT_HOOK(lbl_1_data_6F4, 3)
    SLOT_HOOK(lbl_1_data_700, 4)
    fn_1_14620(&thisP->chr, lbl_1_rodata_394, 8);
    if (GwPlayerConf[slot].iscom != 0) {
        thisP->flag61 = 1;
        ctrl = __nw__FUl(0x44);
        if (ctrl != 0) {
            ctrl = (BASEOBJ *)fn_1_3F0((HOOKSTATE *)ctrl, (PLAYERREF *)thisP, GwPlayerConf[slot].dif);
        }
        ctrl2 = ctrl;
    } else {
        ctrl = __nw__FUl(0x24);
        if (ctrl != 0) {
            fn_1_E4(ctrl, (PLAYERREF *)thisP);
        }
        ctrl2 = ctrl;
    }
    ctrl = ctrl2;
    if (thisP->ctrl != ctrl) {
        old = thisP->ctrl;
        if (old != 0) {
            ((void (*)(void *, s32))((void **)old->vtbl)[2])(old, 1);
        }
        thisP->ctrl = ctrl;
    }
    thisP->charNo = fn_1_230A0(&thisP->player);
    cp = thisP;
    if (cp != 0) {
        cp = (CHRSLOT *)&cp->chr;
    }
    chp = (CHAR *)cp;
    sh1 = chp->model;
    sh2 = sh1;
    thisP->model = sh2;
    thisP->pos.x = lbl_1_rodata_3C4;
    thisP->pos.y = lbl_1_rodata_3C4;
    thisP->pos.z = lbl_1_rodata_3C4;
    thisP->vec44.x = lbl_1_rodata_3C4;
    thisP->vec44.y = lbl_1_rodata_3C4;
    thisP->vec44.z = lbl_1_rodata_3C4;
    thisP->pos.x = lbl_1_rodata_3C4;
    thisP->pos.y = lbl_1_rodata_3C4;
    thisP->pos.z = lbl_1_rodata_3C8;
    thisP->val50 = lbl_1_rodata_3C4;
    thisP->val54 = lbl_1_rodata_3B4[slot] - 1;
    fn_1_1F9A0((MODELREF *)&thisP->chr, &thisP->pos);
    fn_1_1FAC0((MODELREF *)&thisP->chr, thisP->val50);
    Hu3DModelShadowSet(thisP->model);
    Hu3DModelLayerSet(thisP->model, 4);
    tv = lbl_1_data_70C;
    thisP->cb = tv;
    fn_1_B85C(thisP, 0xB00000, 1, lbl_1_rodata_3CC);
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p3: 3D model objects ===== */

extern f32 lbl_1_rodata_E4;
extern f32 lbl_1_rodata_E8;
extern f32 lbl_1_rodata_EC;
extern f32 lbl_1_rodata_F0;
extern f32 lbl_1_rodata_810;
extern u32 lbl_1_rodata_D0[3];
extern void *lbl_1_data_1B8[];

#pragma dont_inline off
static MOTENT *MotDtor(MOTENT *x)
{
    return x;
}

/* vector clear for the motion cache: destroys the elements back to front. */
void fn_1_21F14(MOTVEC *v)
{
    MOTENT *it;
    MOTENT *dd;
    MOTENT *begin;
    MOTENT **pd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = MotDtor(it);
    }
    v->count = 0;
}
#pragma dont_inline on
extern char lbl_1_data_1788[]; /* "vector::insert length error" */
extern char lbl_1_data_17A5[]; /* "Memory allocation failure" */

#define MOT_COPY(d, s) \
    (d)->key = (s)->key; \
    (d)->mot = (s)->mot;

#define MVEC_MAX 0x1FFFFFFF


#pragma dont_inline off
static u32 MVecAllocMax(void)
{
    return MVEC_MAX;
}

static u32 MVecMaxSize(MOTVEC *v)
{
    MOTVEC *t = v;

    return MVecAllocMax();
}

static u32 MVecCapacity(MOTVEC *v)
{
    MOTVEC *t = v;

    return t->unk0;
}

static MOTENT *MVecBegin(MOTVEC *v)
{
    MOTENT **p = &v->data;

    return *p;
}

static MOTENT *MVecEnd(MOTVEC *v)
{
    MOTENT **p = &v->data;

    return *p + v->count;
}

static MOTVEC *MVecSelf(MOTVEC *v)
{
    return v;
}

static void MVecSetCap(MOTVEC *v, u32 cap)
{
    v->unk0 = cap;
}

static MOTENT *MVecAlloc(MOTVEC *self, u32 n)
{
    MOTENT *p = __nw__FUl(n * sizeof(MOTENT));

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_17A5);
        fn_800F6464();
    }
    return p;
}

static void MVecFree(void *p)
{
    __dl__FPv(p);
}

/* Placement copy construction of one entry (message as a block). */
static MOTENT *MCopyCtor(MOTENT *t, MOTENT *s)
{
    t->key = s->key;
    t->mot = s->mot;
    return t;
}

static void MConstruct(MOTENT *p, MOTENT *val)
{
    MOTENT *q = p;

    if (q != 0) {
        q = MCopyCtor(q, val);
    }
}

static void MVecClear(MOTVEC *v)
{
    MOTENT *first = v->data;
    MOTENT *last = first + v->count;
    MOTENT *d;

    while (last > first) {
        d = --last;
    }
    v->count = 0;
}

/* vector<MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_21850(MOTVEC *v, MOTENT *pos, u32 n, MOTENT *val)
{
    MOTENT *end;
    MOTENT *p;
    MOTENT *q;
    MOTENT *x;
    MOTENT *a;
    MOTENT *b;
    MOTVEC tmp;
    MOTVEC *self;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = MVecMaxSize(v);
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1788);
        fn_800F6464();
    }
    if (v->count + n <= MVecCapacity(v)) {
        end = MVecEnd(v);
        after = end - pos;
        x = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                MConstruct(p, val);
                p++;
                n--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                MConstruct(p, q);
                p++;
                v->count++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                MConstruct(p, q);
                p++;
                v->count++;
            }
            if (end - (after - n) <= x && x < end) {
                x += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                a = --q;
                b = --p;
                MOT_COPY(b, a)
            }
        }
        for (p = pos, k = n; k != 0; k--) {
            MOT_COPY(p, x)
            p++;
        }
    } else {
        self = MVecSelf(v);
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        newCount = v->count + n;
        cap = (MVecCapacity(v) != 0) ? MVecCapacity(v) : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        tmp.data = MVecAlloc(&tmp, cap);
        MVecSetCap(&tmp, cap);
        p = tmp.data;
        q = MVecBegin(v);
        end = MVecEnd(v);
        for (; q < pos; q++) {
            MConstruct(p, q);
            p++;
            tmp.count++;
        }
        for (; n != 0; n--) {
            MConstruct(p, val);
            p++;
            tmp.count++;
        }
        for (; q < end; q++) {
            MConstruct(p, q);
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            s32 t0 = tmp.unk0;
            MOTENT *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        MVecClear(&tmp);
        if (tmp.data != 0) {
            MVecFree(tmp.data);
        }
    }
}
#pragma dont_inline on

#pragma dont_inline on
/* Model object base constructor: model from the data number, empty motion cache. */
MDLOBJ *fn_1_20F74(MDLOBJ *thisP, s32 dataNum)
{
    MOTVEC *m1;
    MOTVEC *m2;

    fn_1_1F3D4(&thisP->model, dataNum);
    m1 = &thisP->motions;
    m2 = m1;
    m2->unk0 = 0;
    m2->count = 0;
    m2->data = NULL;
    return thisP;
}

/* Create the motions for the data numbers and cache them. */
void fn_1_2122C(MDLOBJ *thisP, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        void *data;
        u32 key = *p;
        s16 mot;
        u32 k2;
        s16 m2;
        MOTENT *pos;
        MOTENT ent;
        MOTENT **pd;

        data = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mot = Hu3DJointMotion((s16)thisP->model.id, data);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &thisP->motions.data;
        pos = *pd + thisP->motions.count;
        fn_1_21850(&thisP->motions, pos, 1, &ent);
    }
}

/* Copy the position of the camera object. */
void fn_1_3EE0(Vec *dst, struct CamObj_s *cam)
{
    *dst = *(Vec *)((u8 *)cam + 0x14);
}

/* Motion id for a data number; creates (and caches) the motion when missing. */
s16 fn_1_216D4(MDLOBJ *thisP, u32 key)
{
    BIND b2;
    BIND b1;
    MOTENT ent;
    u8 (*volatile fnslot)(MOTENT *, u32);
    MOTENT *volatile first0;
    MOTENT *volatile last0;
    MOTENT *volatile pos0;
    s16 volatile motslot;
    MOTENT *first;
    MOTENT *last;
    MOTENT *it;
    MOTENT *found;
    MOTENT *found2;
    MOTENT **pd;
    void *data;
    s16 mid;
    s16 mot;
    u32 k1;

    pd = &thisP->motions.data;
    first0 = *pd;
    first = first0;
    pd = &thisP->motions.data;
    last0 = *pd + thisP->motions.count;
    last = last0;
    fnslot = (u8 (*)(MOTENT *, u32))fn_1_216C0;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    for (it = first; it != last && b2.fn(it, b2.arg) == 0; it++) {
    }
    found = it;
    found2 = found;
    if (found2 == last) {
        data = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)thisP->model.id;
        mot = Hu3DJointMotion(mid, data);
        motslot = (s16)mot;
        ent.key = key;
        ent.mot = (s16)motslot;
        pd = &thisP->motions.data;
        pos0 = *pd + thisP->motions.count;
        fn_1_21850(&thisP->motions, pos0, 1, &ent);
        pd = &thisP->motions.data;
        return (*pd + (thisP->motions.count - 1))->mot;
    }
    return found2->mot;
}

/* Starts a motion (with blend) unless it is already the current one. */
void fn_1_213E4(MDLOBJ *thisP, s32 key, f32 a, f32 b, s32 flags)
{
    s16 shift;
    s16 mot;
    s16 t;
    s16 sel;
    s16 cur;
    s16 target;
    s16 m1 = (s16)thisP->model.id;
    s16 m2;

    if (Hu3DMotionEndCheck(m1)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)thisP->model.id;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    m2 = (s16)thisP->model.id;
    shift = Hu3DMotionShiftIDGet(m2);
    if (shift > 0) {
        sel = shift;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_216D4(thisP, key);
    if (mot != target) {
        s16 id;

        fn_1_1F880(&thisP->model, 0x40000002);
        id = (s16)thisP->model.id;
        Hu3DMotionShiftSet(id, (s16)mot, b, a, flags);
        id = (s16)thisP->model.id;
        Hu3DMotionShiftSpeedSet(id, lbl_1_rodata_810);
    }
}

/* Switch to a motion unless it is already the current one; flag adds the shift flags. */
void fn_1_2D98(MDLOBJ *thisP, u32 mot, u8 flag, f32 blend)
{
    if (thisP->curMot != mot) {
        s32 flags;

        if (flag == 0) {
            flags = 0;
        } else {
            flags = 0x40000001;
        }
        fn_1_213E4(thisP, mot, lbl_1_rodata_E4, lbl_1_rodata_E4, flags);
        thisP->curMot = mot;
    }
}

/* Camera facing model object (engine type 6): loads the model, faces the camera. */
MDLOBJ *fn_1_2B10(MDLOBJ *thisP, s32 dataNum)
{
    CAMOBJ *c3;
    CAMOBJ *c2;
    CAMOBJ *c1;
    Vec cp2;
    Vec d;
    Vec cp;

    fn_1_20F74(thisP, dataNum);
    fn_1_1B810(&thisP->base, 6);
    thisP->vtbl38 = lbl_1_data_1B8;
    thisP->base.vtbl = lbl_1_data_1B8 + 2;
    thisP->yaw = lbl_1_rodata_E4;
    thisP->curMot = -1;
    thisP->flag34 = 0;
    fn_1_2122C(thisP, lbl_1_rodata_D0, 3);
    thisP->pos.x = lbl_1_rodata_E8;
    thisP->pos.y = lbl_1_rodata_EC;
    thisP->pos.z = lbl_1_rodata_E4;
    c1 = (CAMOBJ *)lbl_1_bss_34;
    c2 = c1;
    c3 = c2;
    fn_1_3EE0(&cp, c3);
    cp2.x = cp.x;
    cp2.y = cp.y;
    cp2.z = cp.z;
    PSVECSubtract(&cp2, &thisP->pos, &d);
    thisP->yaw = fn_1_C93C(&d);
    fn_1_202D8((s16 *)thisP);
    fn_1_2D98(thisP, 0x5F0003, 1, lbl_1_rodata_F0);
    fn_1_1F9A0(&thisP->model, &thisP->pos);
    fn_1_1FAC0(&thisP->model, thisP->yaw);
    fn_1_1FC14(&thisP->model, 4);
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p3: scene models and lighting ===== */

extern Vec lbl_1_rodata_68;
extern Vec lbl_1_rodata_74;
extern u8 lbl_1_rodata_80[4];
extern f32 lbl_1_rodata_84;
extern f32 lbl_1_rodata_88;
extern f32 lbl_1_rodata_8C;
extern f32 lbl_1_rodata_90;
extern f32 lbl_1_rodata_94;
extern f32 lbl_1_rodata_98;
extern f32 lbl_1_rodata_9C;

typedef struct Col4_s {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} COL4;

#pragma dont_inline on
/* View model setup: the two background models and the shadow light. */
void fn_1_1130(VIEW *thisP)
{
    MODELREF *m1;
    MODELREF *m2;
    s32 **pd1;
    s32 **pd2;
    s32 *p1;
    s32 *p2;
    Vec a;
    Vec b;
    Vec d;
    Vec s;
    Vec up;
    COL4 col;

    m1 = __nw__FUl(2);
    if (m1 != 0) {
        m1 = fn_1_1F3D4(m1, 0x5F0000);
    }
    thisP->bg = m1;
    m2 = __nw__FUl(2);
    if (m2 != 0) {
        m2 = fn_1_1F3D4(m2, 0x5F0008);
    }
    thisP->bg2 = m2;
    fn_1_1FD38(thisP->bg, 0);
    fn_1_1FC14(thisP->bg, 2);
    fn_1_20400((s16 *)thisP->bg);
    fn_1_1FC4C(thisP->bg, 1);
    fn_1_1FC14(thisP->bg2, 2);
    fn_1_20400((s16 *)thisP->bg2);
    pd1 = (s32 **)&thisP->models.data;
    p1 = *pd1 + thisP->models.count;
    fn_1_1518((INTVEC *)&thisP->models, p1, 1, (s32 *)&thisP->bg);
    pd2 = (s32 **)&thisP->models.data;
    p2 = *pd2 + thisP->models.count;
    fn_1_1518((INTVEC *)&thisP->models, p2, 1, (s32 *)&thisP->bg2);
    Hu3DBGColorSet(0, 0, 0);
    a = lbl_1_rodata_68;
    b = lbl_1_rodata_74;
    col = *(COL4 *)lbl_1_rodata_80;
    PSVECSubtract(&b, &a, &d);
    PSVECNormalize(&d, &d);
    Hu3DShadowMultiCreate(lbl_1_rodata_84, lbl_1_rodata_88, lbl_1_rodata_8C, 1);
    PSVECScale(&d, &s, lbl_1_rodata_90);
    PSVECAdd(&s, &b, &s);
    up.x = lbl_1_rodata_94;
    up.y = lbl_1_rodata_98;
    up.z = lbl_1_rodata_94;
    Hu3DShadowMultiPosSet((HuVecF *)&s, (HuVecF *)&up, (HuVecF *)&b, 1);
    Hu3DShadowMultiColSet(0, 0, 0x40, 1);
    Hu3DShadowMultiTPLvlSet(lbl_1_rodata_9C, 1);
    Hu3DShadowMultiSizeSet(0x80, 1);
}
#pragma dont_inline reset

/* ===== Job r1p4 ===== */
extern PTMF lbl_1_data_16B8;
extern void __construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void *lbl_1_data_1A8[];
/* Engine object type 2 (0x58 bytes): memory card contexts, a model and two hook registries. */
typedef struct McObj_s {
    /* 0x00 */ ENGOBJ base;
    /* 0x10 */ MODELREF model;
    /* 0x14 */ u8 flag14;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ Vec pos;
    /* 0x24 */ s32 cnt;
    /* 0x28 */ s32 frames;
    /* 0x2C */ u8 flag2C;
    /* 0x30 */ REGISTRY regA;
    /* 0x38 */ REGISTRY regB;
    /* 0x40 */ Vec v40;
    /* 0x4C */ S16VEC ctx;
} MCOBJ;

typedef struct Path20_s {
    char s[20];
} PATH20;

typedef struct Path21_s {
    char s[21];
} PATH21;

extern void *lbl_1_data_39C[];
extern PTMF lbl_1_data_360;
extern PTMF lbl_1_data_36C;
extern Vec lbl_1_data_378;
extern PATH20 lbl_1_rodata_254;
extern PATH21 lbl_1_rodata_268;
extern f32 lbl_1_rodata_280;
extern f32 lbl_1_rodata_284;
extern f32 lbl_1_rodata_288;
extern f32 lbl_1_rodata_28C;
extern f32 lbl_1_rodata_290;
extern f32 lbl_1_rodata_294;
extern V13 lbl_1_rodata_128;
extern f32 lbl_1_rodata_E4;
extern u32 lbl_1_rodata_DC[];
extern f32 lbl_1_rodata_F0;
extern f32 lbl_1_rodata_11C;
extern f32 lbl_1_rodata_120;
extern Vec lbl_1_rodata_F4;
extern Vec lbl_1_rodata_100;
extern u8 lbl_1_rodata_10C[4];
extern Vec lbl_1_rodata_110;
extern f32 lbl_1_rodata_AC;
extern f64 lbl_1_rodata_B0;
extern f64 lbl_1_rodata_B8;
extern f64 lbl_1_rodata_680;
extern f64 lbl_1_rodata_6A0;
extern void fn_1_11348(void);

#pragma dont_inline on
/* Seconds from a frame count. */
f32 fn_1_198B4(f32 frame)
{
    return lbl_1_rodata_6A0 * frame;
}

/* Fires an event now: calls every listener registered for its key. */
void fn_1_15E58(EVHUB *hub, EVMSG *mp)
{
    EVHUB *volatile hv = hub;
    EVNODE *volatile tmp;
    EVNODE *volatile it;
    EVNODE *volatile end;
    EVNODE *volatile e0;

    fn_1_16B48((EVNODE **)&tmp, &hv->map, &mp->key);
    it = tmp;
    e0 = (EVNODE *)&hv->map.root;
    end = e0;
    if (it != end && (it->pair.set.size != 0)) {
        FNSET *volatile set = &it->pair.set;
        CALLER f;
        CALLER g;
        CALLER ret;
        FNNODE *volatile i;
        FNNODE *volatile i0;
        FNNODE *volatile last;

        f.fn = (void *)fn_1_16020;
        f.arg = mp;
        g = f;
        i0 = set->begin;
        i = i0;
        last = (FNNODE *)&set->root;
        while (i != last) {
            FNNODE **kp = (FNNODE **)&i;

            g.fn(i->key, g.arg);
            fn_1_16C54(kp);
        }
        ret = g;
    } else {
        printf(lbl_1_data_15A8, mp->key);
    }
}


/* Per-frame tick of the event hub: advances the clock and fires the due delayed events. */
void fn_1_15D88(void)
{
    EVHUB *tmp = lbl_1_bss_70;
    EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        PQ *q;

        t = fn_1_198B4((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            QENT **dp = &q->data;
            QENT *e1 = *dp;
            QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_15E58(hub, (EVMSG *)e);
            fn_1_1A440(q);
        }
    }
}

/* The game script, run as the body of the game thread (secondary vtable slot 0x24 thunks here with the Game). */
void fn_1_1E18(GAMEOBJ *thisP)
{
    MODELREF **h;
    MODELREF **h2;
    s32 i;
    s32 k;
    s32 j;
    s32 n;
    GAMESTATE *s0;
    GAMESTATE *s1;
    GAMESTATE *gs;
    s32 jingle;

    h = __nw__FUl(4);
    if (h != 0) {
        h = fn_1_C694(h);
    }
    h2 = h;
    if (thisP->modelHolder != h2) {
        fn_1_C774(thisP->modelHolder, 1);
        thisP->modelHolder = h2;
    }
    WipeFadeIn();
    fn_1_166FC(0, 0, lbl_1_rodata_AC);
    HuAudFXPlay(0x57D);
    for (i = 0; i < 0xF0; i++) {
        ThreadYield(&thisP->thrVtbl, 0);
    }
    GameShell_MesStart();
    thisP->bgm = HuAudBGMPlay(0x40);
    fn_1_166FC(0, 1, lbl_1_rodata_AC);
    while ((u8)GameShell_MesDone() == 0) {
        ThreadYield(&thisP->thrVtbl, 0);
    }
    fn_1_166FC(0, 2, lbl_1_rodata_AC);
    if (thisP->modelHolder != 0) {
        fn_1_C774(thisP->modelHolder, 1);
        thisP->modelHolder = 0;
    }
    while (fn_1_2098(thisP) == 0) {
        ThreadYield(&thisP->thrVtbl, 0);
    }
    HuAudSStreamFadeOut(thisP->bgm, 0x3E8);
    fn_1_166FC(0, 3, lbl_1_rodata_AC);
    GameShell_MesFinish();
    for (k = 0; (f64)k < lbl_1_rodata_B0; k++) {
        ThreadYield(&thisP->thrVtbl, 0);
    }
    s0 = lbl_1_bss_4;
    s1 = s0;
    gs = s1;
    for (j = 0; j < 4; j++) {
        if (gs->flags[j] != 0) {
            thisP->anyFlag = 1;
        }
    }
    if (thisP->anyFlag != 0) {
        HuAudFXPlay(0x57D);
    }
    if (thisP->anyFlag != 0) {
        jingle = 0x68;
    } else {
        jingle = 0x6A;
    }
    HuAudJinglePlay(jingle);
    fn_1_166FC(0, 4, lbl_1_rodata_AC);
    GameShell_ShowResult();
    for (n = 0; n < 0xF0; n++) {
        ThreadYield(&thisP->thrVtbl, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield(&thisP->thrVtbl, -1);
    }
}

/* Engine object type 6 constructor: thirteen lit scene models laid out from a position table. */
void *fn_1_3474(LIGHTSET *thisP)
{
    V13 tbl;
    s32 i;
    LIGHTMDL *m;
    LIGHTMDL *n;
    LIGHTMDL *n2;
    LIGHTMDL *n3;
    Vec p0;
    Vec p1;
    Vec d;
    Vec lpos;
    Vec ldir;
    Vec amb;
    COL4 col;
    f32 r;
    s32 id;
    s16 ida;

    fn_1_1B810(&thisP->base, 6);
    thisP->base.vtbl = lbl_1_data_1A8;
    __construct_array(thisP->h, fn_1_3B08, fn_1_3A78, 4, 13);
    tbl = lbl_1_rodata_128;
    for (i = 0; i < 13; i++) {
        n = __nw__FUl(0x28);
        if (n != 0) {
            m = n;
            fn_1_20F74((MDLOBJ *)m, 0x5F000B);
            m->yaw = lbl_1_rodata_E4;
            m->curMot = -1;
            fn_1_2122C((MDLOBJ *)m, lbl_1_rodata_DC, 2);
            m->pos.x = tbl.v[i].x;
            m->pos.y = tbl.v[i].y;
            m->pos.z = tbl.v[i].z;
            p0.x = lbl_1_rodata_E4;
            p0.y = lbl_1_rodata_E4;
            p0.z = lbl_1_rodata_E4;
            p1.x = lbl_1_rodata_E4;
            p1.y = lbl_1_rodata_E4;
            p1.z = lbl_1_rodata_11C;
            PSVECSubtract(&p1, &m->pos, &d);
            m->yaw = fn_1_C93C(&d);
            fn_1_202D8((s16 *)m);
            if (m->curMot != 0x5F000D) {
                fn_1_213E4((MDLOBJ *)m, 0x5F000D, lbl_1_rodata_F0, lbl_1_rodata_F0, 0x40000001);
                m->curMot = 0x5F000D;
            }
            m->curMot = -1;
            r = fn_1_23FFC(lbl_1_rodata_120);
            if (m->curMot != 0x5F000C) {
                fn_1_213E4((MDLOBJ *)m, 0x5F000C, lbl_1_rodata_F0, r, 0x40000001);
                m->curMot = 0x5F000C;
            }
            fn_1_1F9A0(&m->model, &m->pos);
            fn_1_1FAC0(&m->model, m->yaw);
            fn_1_1FC14(&m->model, 4);
            lpos = lbl_1_rodata_F4;
            ldir = lbl_1_rodata_100;
            col = *(COL4 *)lbl_1_rodata_10C;
            ida = (s16)(s32)m->model.id;
            id = ida;
            m->light = Hu3DLLightCreateV(id, (HuVecF *)&lpos, (HuVecF *)&ldir, (GXColor *)&col);
            Hu3DLLightStaticSet(id, m->light, 1);
            Hu3DLLightInfinitytSet(id, m->light);
            amb = lbl_1_rodata_110;
            fn_1_1FD7C(&m->model, &amb);
            Hu3DModelLightBitReset(id, 0);
            n2 = m;
            n = n2;
        }
        n3 = n;
        if (thisP->h[i].mdl != n3) {
            LIGHTMDL *old = thisP->h[i].mdl;

            if (old != 0) {
                s16 oid = (s16)(s32)old->model.id;

                Hu3DLLightKill(oid, old->light);
                fn_1_21104((MDLOBJ *)old, 0);
                __dl__FPv(old);
            }
            thisP->h[i].mdl = n3;
        }
    }
    return thisP;
}

#define MC_HOOK(reg, srcpm, key)     {         PTMF a = srcpm;         PTMF b = a;         PTMF c = b;         PTMF *pc = &c;         DELEGATE dg;         DELEGATE *p0;         DELEGATE *p1;         DELEGATE *p2;         dg.pm = c;         dg.self = thisP;         p0 = &dg;         p1 = &dg;         p2 = &dg;         fn_1_6FB0(reg, p2, key);     }

/* Engine object type 2 constructor: opens the memory card contexts (two save paths) and the card window. */
MCOBJ *fn_1_5DC4(MCOBJ *thisP)
{
    PATH20 path1;
    PATH21 path2;
    s16 h1;
    s16 h2;
    s16 mc;
    S16VEC *vp;
    u16 *volatile p1v;
    u16 *volatile p2v;
    MODELREF *mp;
    MODELREF *mq;
    s16 volatile ida;
    s16 volatile idb;
    s16 id;
    Vec t;

    lbl_1_bss_C = (s32)thisP;
    fn_1_1B810(&thisP->base, 2);
    fn_1_1F3D4(&thisP->model, 0x5F0001);
    thisP->base.vtbl = lbl_1_data_39C;
    thisP->frames = 0;
    thisP->flag2C = 0;
    fn_1_1AB40(&thisP->regA, 0);
    fn_1_1AB40(&thisP->regB, 1);
    vp = &thisP->ctx;
    vp->unk0 = 0;
    vp->count = 0;
    vp->data = 0;
    MC_HOOK(&thisP->regA, lbl_1_data_360, 3)
    MC_HOOK(&thisP->regB, lbl_1_data_36C, 1)
    path1 = lbl_1_rodata_254;
    path2 = lbl_1_rodata_268;
    mc = HuMCInit(0);
    HuMCSelWinCreate(lbl_1_rodata_280, lbl_1_rodata_284);
    h1 = HuMCContextCreate(path1.s);
    p1v = thisP->ctx.data + thisP->ctx.count;
    fn_1_6B38(&thisP->ctx, (u16 *)p1v, 1, (u16 *)&h1);
    h2 = HuMCContextCreate(path2.s);
    p2v = thisP->ctx.data + thisP->ctx.count;
    fn_1_6B38(&thisP->ctx, (u16 *)p2v, 1, (u16 *)&h2);
    HuMCSessionSet(0);
    t = lbl_1_data_378;
    thisP->v40 = t;
    thisP->pos.x = lbl_1_rodata_288;
    thisP->pos.y = lbl_1_rodata_288;
    thisP->pos.z = lbl_1_rodata_28C;
    fn_1_1F9A0(&thisP->model, &thisP->pos);
    fn_1_1FC14(&thisP->model, 4);
    fn_1_202D8((s16 *)&thisP->model);
    mp = &thisP->model;
    mq = mp;
    ida = mq->id;
    idb = ida;
    id = idb;
    fn_1_1F880(&thisP->model, 0x40000002);
    Hu3DMotionTimeSet(id, lbl_1_rodata_290);
    thisP->cnt = 2;
    thisP->frames = (s32)(lbl_1_rodata_294 / (f32)thisP->cnt);
    return thisP;
}

/* Per-frame tick of the engine objects: calls the type delegate (data_16B8) for every registered type. */
void fn_1_1BF1C(void)
{
    ENGREG *volatile t1;
    ENGREG *volatile t2;
    ENGREG *reg;
    PTMF a;
    PTMF b;
    PTMF c;
    PTMF *pc;
    DELEGATE dg;
    DELEGATE *volatile p1;
    DELEGATE *volatile p2;
    DELEGATE *p3;
    DELEGATE bb;
    DELEGATE ret;
    ENGREG *o1;
    TREENODE **volatile pb;
    TREENODE **pe;
    TREENODE *volatile endv;
    TREENODE *end;
    TREENODE *itv;

    t1 = lbl_1_bss_30;
    t2 = t1;
    reg = t2;
    a = lbl_1_data_16B8;
    b = a;
    c = b;
    pc = &c;
    o1 = reg;
    dg.pm = c;
    p1 = &dg;
    dg.self = o1;
    p2 = &dg;
    p3 = &dg;
    bb = *p3;
    pe = &reg->types.root;
    endv = (TREENODE *)pe;
    end = endv;
    pb = &reg->types.begin;
    itv = *pb;
    while (itv != end) {
        register void *o = bb.self;
        register TREEPAIR *pp = &itv->pair;
        register PTMF *mp = &bb.pm;

        asm {
            mr r3, o
            mr r4, pp
            mr r12, mp
            bl fn_1_11348
            nop
        }
        fn_1_16C54(&itv);
    }
    ret = bb;
}
#pragma dont_inline reset
#pragma dont_inline off
/* make_heap. */
void fn_1_1A888(QENT *first, QENT *last, u8 *cmp)
{
    s32 parent;
    s32 n = last - first;
    QENT *pp;
    QENT *cr;
    QENT *cl;
    s32 ci;
    s32 child;
    QENT *cp;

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
                QENT tmp;
                u8 c;
                u8 *pc;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                c = *cmp;
                pc = &c;
                fn_1_1AA10(first, n, child, &tmp, pc);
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

/* pop_heap: moves the top to the end and sifts the old last element down. */
void fn_1_1A764(QENT *first, QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    QENT t2;
    QENT t1;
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
            fn_1_1AA10(first, n, 0, &t2, pc);
        }
    }
}

/* adjust_heap: sifts val down from hole. */
void fn_1_1AA10(QENT *first, s32 len, s32 hole, QENT *val, u8 *cmp)
{
    QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    QENT *cp;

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
extern char lbl_1_data_163E[]; /* "vector::insert length error" */
extern char lbl_1_data_1609[]; /* "Memory allocation failure" */

#define QVEC_MAX 0x0FFFFFFF


#pragma dont_inline off
static u32 QVecAllocMax(void)
{
    return QVEC_MAX;
}

static u32 QVecMaxSize(PQ *v)
{
    PQ *t = v;

    return QVecAllocMax();
}

static u32 QVecCapacity(PQ *v)
{
    PQ *t = v;

    return t->cap;
}

static QENT *QVecBegin(PQ *v)
{
    QENT **p = &v->data;

    return *p;
}

static QENT *QVecEnd(PQ *v)
{
    QENT **p = &v->data;

    return *p + v->count;
}

static PQ *QVecSelf(PQ *v)
{
    return v;
}

static void QVecSetCap(PQ *v, u32 cap)
{
    v->cap = cap;
}

static QENT *QVecAlloc(PQ *self, u32 n)
{
    QENT *p = __nw__FUl(n * sizeof(QENT));

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1609);
        fn_800F6464();
    }
    return p;
}

static void QVecFree(void *p)
{
    __dl__FPv(p);
}

/* Placement copy construction of one entry (message as a block). */
static QENT *QCopyCtor(QENT *t, QENT *s)
{
    t->msg = s->msg;
    t->time = s->time;
    return t;
}

static void QConstruct(QENT *p, QENT *val)
{
    QENT *q = p;

    if (q != 0) {
        q = QCopyCtor(q, val);
    }
}

static void QVecClear(PQ *v)
{
    QENT *first = v->data;
    QENT *last = first + v->count;
    QENT *d;

    while (last > first) {
        d = --last;
    }
    v->count = 0;
}

/* vector<QENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_19D3C(PQ *v, QENT *pos, u32 n, QENT *val)
{
    QENT *end;
    QENT *p;
    QENT *q;
    QENT *x;
    QENT *a;
    QENT *b;
    PQ tmp;
    PQ *self;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = QVecMaxSize(v);
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_163E);
        fn_800F6464();
    }
    if (v->count + n <= QVecCapacity(v)) {
        end = QVecEnd(v);
        after = end - pos;
        x = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                QConstruct(p, val);
                p++;
                n--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                QConstruct(p, q);
                p++;
                v->count++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                QConstruct(p, q);
                p++;
                v->count++;
            }
            if (end - (after - n) <= x && x < end) {
                x += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                a = --q;
                b = --p;
                QENT_COPY(b, a)
            }
        }
        for (p = pos, k = n; k != 0; k--) {
            QENT_COPY(p, x)
            p++;
        }
    } else {
        self = QVecSelf(v);
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        newCount = v->count + n;
        cap = (QVecCapacity(v) != 0) ? QVecCapacity(v) : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        tmp.data = QVecAlloc(&tmp, cap);
        QVecSetCap(&tmp, cap);
        p = tmp.data;
        q = QVecBegin(v);
        end = QVecEnd(v);
        for (; q < pos; q++) {
            QConstruct(p, q);
            p++;
            tmp.count++;
        }
        for (; n != 0; n--) {
            QConstruct(p, val);
            p++;
            tmp.count++;
        }
        for (; q < end; q++) {
            QConstruct(p, q);
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            s32 t0 = tmp.cap;
            QENT *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.cap = v->cap;
            tmp.data = v->data;
            tmp.count = v->count;
            v->cap = t0;
            v->data = t1;
            v->count = t2;
        }
        QVecClear(&tmp);
        if (tmp.data != 0) {
            QVecFree(tmp.data);
        }
    }
}
#pragma dont_inline on


/* priority_queue::pop: pop_heap, then shrink. */
void fn_1_1A440(PQ *qv)
{
    u8 c = qv->cmp;
    u8 *pc = &c;
    QENT **pd = &qv->data;
    QENT *last = *pd + qv->count;
    QENT **pd2 = &qv->data;
    QENT *first = *pd2;
    QENT **pd3;
    QENT *e;

    fn_1_1A764(first, last, pc);
    pd3 = &qv->data;
    e = *pd3 + --qv->count;
}
#pragma dont_inline reset

extern char lbl_1_data_3AC[]; /* "vector::insert length error" */
extern char lbl_1_data_3C9[]; /* "Memory allocation failure" */
extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);

#pragma dont_inline off
static u16 *S16V_Begin(S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* vector<s16>::insert(pos, n, value). */
void fn_1_6B38(S16VEC *v, u16 *pos, u32 n, u16 *val)
{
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
            S16VEC *volatile vt = v;
            volatile u32 m1 = 0x7FFFFFFF;
            volatile u32 m2 = m1;
            volatile u32 m3 = m2;

            max = m3;
        }
        if (n > max || (u32)v->count > max - n) {
            fprintf(&__files[2], lbl_1_data_3AC);
            fn_800F6464();
        }
        {
            S16VEC *volatile cv = v;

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
                S16VEC *volatile ca = v;
                volatile u32 ct;

                if (ca->unk0 != 0) {
                    S16VEC *volatile cb = v;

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
                S16VEC *volatile av = v;
                u16 *volatile ap = __nw__FUl(cap * 2);
                u16 *volatile ap2;

                if (ap == 0) {
                    fprintf(&__files[2], lbl_1_data_3C9);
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
                __dl__FPv(old);
            }
            v->count = newCount;
            v->unk0 = cap;
        }
    }
}
#pragma dont_inline reset

extern void *lbl_1_data_404[];
extern void *lbl_1_data_628[];
extern void *lbl_1_data_638[];
extern PTMF lbl_1_data_610;
extern PTMF lbl_1_data_61C;
extern f32 lbl_1_rodata_30C;
extern s32 lbl_1_rodata_34C[5];

/* Hook object created from a delegate: vtable and the bound ptmf. */
typedef struct DHook_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ DELEGATE dg;
} DHOOK;

/* Table of five data numbers. */
typedef struct DataNums_s {
    s32 v[5];
} DATANUMS;

/* Engine object type 7 (0x4C bytes): a model wrapper plus eleven float fields, all zero. */
typedef struct EffObj_s {
    /* 0x00 */ ENGOBJ base;
    /* 0x10 */ MODELREF model;
    /* 0x14 */ f32 f[12];
    /* 0x44 */ u8 flag44;
    /* 0x48 */ f32 f48;
} EFFOBJ;

/* Engine object type 0 (selection / result object): two background model ids and a hook registry at +0x30. */
typedef struct SelObj_s {
    /* 0x00 */ ENGOBJ base;
    /* 0x10 */ s16 mdl0;
    /* 0x12 */ s16 mdl1;
    /* 0x14 */ u8 flag14;
    /* 0x15 */ u8 flag15;
    /* 0x16 */ u8 flag16;
    /* 0x18 */ s32 val18;
    /* 0x1C */ u8 flag1C;
    /* 0x20 */ s32 val20;
    /* 0x24 */ PTMF pm;
    /* 0x30 */ REGISTRY reg;
} SELOBJ;
extern void *lbl_1_data_600[];
extern void *lbl_1_data_648[];

#pragma dont_inline on
/* Random float in [0, scale). */
f32 fn_1_23FFC(f32 scale)
{
    return scale * fn_1_22A28((MT *)lbl_1_bss_90);
}


/* Create a hook object (vtable 404) from the delegate and register it under key. */
void fn_1_6FB0(REGISTRY *reg, DELEGATE *src, s32 key)
{
    DHOOK *o = __nw__FUl(0x14);

    if (o != 0) {
        DHOOK *a = o;
        DHOOK *b;

        a->vtbl = lbl_1_data_AC;
        a->vtbl = lbl_1_data_404;
        a->dg.pm = src->pm;
        a->dg.self = src->self;
        b = a;
        o = b;
    }
    fn_1_1AD14(reg, o, key);
}

/* Same with vtable 600. */
void fn_1_93B0(REGISTRY *reg, DELEGATE *src, s32 key)
{
    DHOOK *o = __nw__FUl(0x14);

    if (o != 0) {
        DHOOK *a = o;
        DHOOK *b;

        a->vtbl = lbl_1_data_AC;
        a->vtbl = lbl_1_data_600;
        a->dg.pm = src->pm;
        a->dg.self = src->self;
        b = a;
        o = b;
    }
    fn_1_1AD14(reg, o, key);
}

/* Same with vtable 648. */
void fn_1_A80C(REGISTRY *reg, DELEGATE *src, s32 key)
{
    DHOOK *o = __nw__FUl(0x14);

    if (o != 0) {
        DHOOK *a = o;
        DHOOK *b;

        a->vtbl = lbl_1_data_AC;
        a->vtbl = lbl_1_data_648;
        a->dg.pm = src->pm;
        a->dg.self = src->self;
        b = a;
        o = b;
    }
    fn_1_1AD14(reg, o, key);
}

/* Controller holder dtor: virtual delete of the controller, then itself. */
CTRLHOLDER *fn_1_A75C(register CTRLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        register CTRLOBJ *c;

        c = thisP->ctrl;

        if (c != 0) {
            asm {
                mr r3, c
                li r4, 1
                lwz r12, 8(r3)
                lwz r12, 8(r12)
                mtctr r12
                bctrl
                mr c, r3
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

CTRLHOLDER *fn_1_9228(CTRLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        register CTRLOBJ *c = thisP->ctrl;

        if (c != 0) {
            asm {
                mr r3, c
                li r4, 1
                lwz r12, 8(r3)
                lwz r12, 8(r12)
                mtctr r12
                bctrl
                mr c, r3
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Array of 0x50 controller holders. */
CTRLHOLDER *fn_1_A33C(CTRLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        __destroy_arr(thisP, fn_1_A75C, 4, 0x50);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Holder of the model holder cell: deletes it through fn_1_C774. */
MODELHOLDERREF *fn_1_21E0(MODELHOLDERREF *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_C774(thisP->cell, 1);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Creates the 0x50 effect objects (five models, sixteen each) into the holder array. */
CTRLHOLDER *fn_1_A114(CTRLHOLDER *thisP)
{
    DATANUMS tbl;
    s32 i;

    __construct_array(thisP, fn_1_A7D8, fn_1_A75C, 4, 0x50);
    tbl = *(DATANUMS *)lbl_1_rodata_34C;
    for (i = 0; i < 0x50; i++) {
        s32 grp = i / 16;
        EFFOBJ *o = __nw__FUl(0x4C);
        CTRLOBJ *old;
        CTRLOBJ *n;

        if (o != 0) {
            s32 num = tbl.v[grp];
            EFFOBJ *a = o;
            EFFOBJ *b;

            fn_1_1B810(&a->base, 7);
            fn_1_1F3D4(&a->model, num);
            a->base.vtbl = lbl_1_data_628;
            a->flag44 = 0;
            a->f[0] = lbl_1_rodata_30C;
            a->f[1] = lbl_1_rodata_30C;
            a->f[2] = lbl_1_rodata_30C;
            a->f[3] = lbl_1_rodata_30C;
            a->f[4] = lbl_1_rodata_30C;
            a->f[5] = lbl_1_rodata_30C;
            a->f[6] = lbl_1_rodata_30C;
            a->f[7] = lbl_1_rodata_30C;
            a->f[8] = lbl_1_rodata_30C;
            a->f[9] = lbl_1_rodata_30C;
            a->f[10] = lbl_1_rodata_30C;
            a->f[11] = lbl_1_rodata_30C;
            a->f48 = lbl_1_rodata_30C;
            fn_1_1FC14(&a->model, 6);
            fn_1_1F880(&a->model, 1);
            b = a;
            o = b;
        }
        n = (CTRLOBJ *)o;
        if (thisP[i].ctrl != n) {
            old = thisP[i].ctrl;
            if (old != 0) {
                old = old->vtbl->dtor(old, 1);
            }
            thisP[i].ctrl = n;
        }
    }
    return thisP;
}

/* Object type 0 constructor: takes the two background model ids from the view and hooks event 3. */
SELOBJ *fn_1_9518(SELOBJ *thisP)
{
    VIEW *v0;
    VIEW *v1;
    VIEW *v;
    MODELREF *ma;
    MODELREF *m1;
    MODELREF *mb;
    MODELREF *m2;
    s16 ida;
    s16 id1;
    s16 idb;
    s16 volatile idc;
    PTMF t;

    lbl_1_bss_8 = (struct SelObj_s *)thisP;
    fn_1_1B810(&thisP->base, 0);
    thisP->base.vtbl = lbl_1_data_638;
    thisP->flag14 = 0;
    thisP->flag15 = 0;
    thisP->flag16 = 0;
    thisP->val18 = -1;
    thisP->flag1C = 0;
    thisP->val20 = -1;
    fn_1_1AB40(&thisP->reg, 1);
    {
        PTMF a = lbl_1_data_610;
        PTMF b = a;
        PTMF c = b;
        PTMF *pc = &c;
        DELEGATE dg;
        DELEGATE *p0;
        DELEGATE *p1;
        DELEGATE *p2;

        dg.pm = c;
        p0 = &dg;
        dg.self = thisP;
        p1 = &dg;
        p2 = &dg;
        fn_1_A80C(&thisP->reg, p2, 3);
    }
    v0 = (VIEW *)lbl_1_bss_18[0];
    v1 = v0;
    v = v1;
    ma = v->bg;
    m1 = ma;
    ida = m1->id;
    id1 = ida;
    thisP->mdl0 = id1;
    mb = v->bg2;
    m2 = mb;
    idb = m2->id;
    idc = idb;
    thisP->mdl1 = idc;
    Hu3DModelAttrSet(thisP->mdl0, 0x40000002);
    Hu3DModelAttrSet(thisP->mdl1, 0x40000001);
    t = lbl_1_data_61C;
    thisP->pm = t;
    return thisP;
}

/* Event 4 handler: fades out the BGM stream. */
void fn_1_20EC(GAMEOBJ *thisP)
{
    HuAudSStreamFadeOut(thisP->bgm, 1000);
}

/* Event 5 handler: starts the BGM (stream 0x40). */
void fn_1_2120(GAMEOBJ *thisP)
{
    thisP->bgm = HuAudBGMPlay(0x40);
}

/* True once the game flag in the game state (+0x20) is set. */
u8 fn_1_2098(GAMEOBJ *thisP)
{
    GAMESTATE *a = lbl_1_bss_4;
    GAMESTATE *b = a;
    GAMESTATE *c = b;

    if (c->flag20 != 0) {
        return 1;
    }
    return 0;
}

/* Sub object holder dtor: tears down view, registry and hub holder, then frees all. */
SUBHOLDER *fn_1_2154(SUBHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        GAMESUB *sub = thisP->sub;

        if (sub != 0) {
            fn_1_FA4(&sub->view, -1);
            fn_1_1BA68(&sub->reg, -1);
            fn_1_15C84(sub, -1);
            __dl__FPv(sub);
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Model holder ctor (singleton bss_10): creates the background model (0x5F0007) and sets its look. */
MODELREF **fn_1_C694(MODELREF **thisP)
{
    MODELREF *m1;
    MODELREF *m0;
    MODELREF *n2;
    MODELREF *n;
    s16 ida;
    s16 idb;
    s16 id;

    lbl_1_bss_10 = thisP;
    *thisP = 0;
    n = __nw__FUl(2);
    if (n != 0) {
        n = fn_1_1F3D4(n, 0x5F0007);
    }
    n2 = n;
    if (*thisP != n2) {
        MODELREF *old = *thisP;

        if (old != 0) {
            if (old != 0) {
                fn_1_1F838(old, -1);
            }
            __dl__FPv(old);
        }
        *thisP = n2;
    }
    m0 = *thisP;
    m1 = m0;
    ida = (s16)(s32)m1->id;
    idb = ida;
    id = idb;
    Hu3DMotionCalc(id);
    Hu3DModelTPLvlSet(id, lbl_1_rodata_3C4);
    return thisP;
}

/* Game setup (vtable data_120 +0xC): creates the camera, the scene objects and the four players. */
void fn_1_1CB4(void)
{
    VIEW *v;
    CAMOBJ *cam;
    CHARLIST *list;
    void *a;
    void *b;
    void *c;
    SELOBJ *sel;
    VIEW *v0;
    VIEW *v1;

    cam = __nw__FUl(0xE8);
    if (cam != 0) {
        cam = fn_1_3C24(cam);
    }
    v0 = (VIEW *)lbl_1_bss_18[0];
    v1 = v0;
    v = v1;
    fn_1_1130(v);
    fn_1_13A4(v);
    fn_1_1408(v);
    fn_1_140C(v);
    fn_1_1410(v);
    list = __nw__FUl(0x84);
    if (list != 0) {
        list = fn_1_244C(list);
    }
    a = __nw__FUl(0x80);
    if (a != 0) {
        a = fn_1_3FF8(a);
    }
    b = __nw__FUl(0x58);
    if (b != 0) {
        b = fn_1_5DC4(b);
    }
    c = __nw__FUl(0x5C);
    if (c != 0) {
        c = fn_1_7AF0(c);
    }
    sel = __nw__FUl(0x38);
    if (sel != 0) {
        sel = fn_1_9518(sel);
    }
}

/* Game update (vtable data_120 +0x10): runs the script thread, the event hub and the engine objects. */
void fn_1_1DDC(GAMEOBJ *thisP)
{
    ThreadResume((struct CThread_s *)&thisP->thrVtbl, 0);
    fn_1_15D88();
    fn_1_1BF1C();
    MgActorExec();
}

/* vector<MOTENT> dtor shape: clear, free the buffer, free the object. */
MOTVEC *fn_1_21E88(MOTVEC *v, s16 del)
{
    if (v != 0) {
        MOTENT **p2;
        MOTENT **p3;
        MOTENT *d;

        fn_1_21F14(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            __dl__FPv(d);
        }
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

/* Model object dtor: motion cache, then the model wrapper. */
MDLOBJ *fn_1_21104(MDLOBJ *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_21E88(&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_1F838(&m->model, -1);
            }
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

/* Holder dtor: kills the local light, destroys the model object and frees it. */
LIGHTHOLDER *fn_1_3A78(LIGHTHOLDER *h, s16 del)
{
    if (h != 0) {
        LIGHTMDL *m = h->mdl;

        if (m != 0) {
            s16 id = (s16)(s32)m->model.id;

            Hu3DLLightKill(id, m->light);
            fn_1_21104((MDLOBJ *)m, 0);
            __dl__FPv(m);
        }
        if (del > 0) {
            __dl__FPv(h);
        }
    }
    return h;
}

/* Ambient colour of a model (stored R, B, G). */
void fn_1_1FD7C(MODELREF *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->id];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}
#pragma dont_inline reset

/* ===== Job r1p5 ===== */
extern void *lbl_1_data_14C[];
extern f64 lbl_1_rodata_C0;
#pragma dont_inline on

/* Derived base dtor (vtable 0x14C, then the root 0xAC). */
BASEOBJ *fn_1_22E8(BASEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_14C;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_AC;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Calls the delegate at +4 on the object at +0x10. */
void fn_1_2354(void *this0, s32 a1)
{
    register void *thisP = this0;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, thisP, 0x4
        bl fn_1_11348
        nop
    }
}

/* Static initializer: frame constants. */
void fn_1_23A0(void)
{
    lbl_1_bss_20 = MulSixty(2);
    lbl_1_bss_24 = (s32)FrameScale(lbl_1_rodata_C0);
    lbl_1_bss_28 = (s32)FrameScale(lbl_1_rodata_C0);
}

INTVEC *fn_1_24EC(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    __dl__FPv(d);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_284C(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    __dl__FPv(d);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_4674(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    __dl__FPv(d);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_2580(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                __dl__FPv(d);
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_28E0(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                __dl__FPv(d);
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_4708(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                __dl__FPv(d);
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Engine object base dtor: resets the vtable and unlinks from the list. */
ENGOBJ *fn_1_1B8EC(ENGOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_16A8;
        if (thisP != 0) {
            fn_1_1DDB0((LNODE *)thisP, 0);
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Player list dtor: frees the slot vector, clears the singleton. */
CHARLIST *fn_1_260C(CHARLIST *thisP, s16 del)
{
    if (thisP != 0) {
        ((ENGOBJ *)thisP)->vtbl = lbl_1_data_160;
        if (&thisP->slots != 0) {
            if (&thisP->slots != 0) {
                if (&thisP->slots != 0) {
                    s32 *const *p = &thisP->slots.data;

                    if (*p != 0) {
                        s32 **q = &thisP->slots.data;
                        s32 *d = *q;

                        __dl__FPv(d);
                    }
                }
            }
        }
        if (&thisP->slots != 0) {
            lbl_1_bss_2C = NULL;
        }
        fn_1_1B8EC((ENGOBJ *)thisP, 0);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Release of the player list base: clears the singleton. */
CHARLIST *fn_1_2AB4(CHARLIST *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_2C = NULL;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p5: model objects, camera object ===== */
extern f32 lbl_1_rodata_124;
extern f64 lbl_1_rodata_1D0;
#pragma dont_inline on

/* Model object dtor (secondary base of the type 6 engine object). */
MDLOBJ *fn_1_2C90(MDLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl38 = lbl_1_data_1B8;
        thisP->base.vtbl = lbl_1_data_1B8 + 2;
        fn_1_1B8EC(&thisP->base, 0);
        fn_1_21104(thisP, 0);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Model object tick: when the one shot motion has ended, go back to the idle motion. */
void fn_1_2D10(MDLOBJ *thisP)
{
    if (thisP->flag34 != 0) {
        s16 id;
        s16 id2;

        id = (s16)(s32)thisP->model.id;
        id2 = id;
        if (Hu3DMotionEndCheck(id2) != 0) {
            fn_1_2D98(thisP, 0x5F0003, 1, lbl_1_rodata_F0);
            thisP->flag34 = 0;
        }
    }
}

void fn_1_20734(MODELREF *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->id, t);
}

/* Restart the motion 0x5F0004 from time zero unless it is already the current one. */
void fn_1_2E88(MDLOBJ *thisP, u8 flag)
{
    fn_1_20734(&thisP->model, lbl_1_rodata_E4);
    if (thisP->curMot != 0x5F0004) {
        s32 flags;

        if (flag == 0) {
            flags = 0;
        } else {
            flags = 0x40000001;
        }
        fn_1_213E4(thisP, 0x5F0004, lbl_1_rodata_E4, lbl_1_rodata_E4, flags);
        thisP->curMot = 0x5F0004;
    }
}

/* Light model motion switch. */
void fn_1_32C4(LIGHTMDL *thisP, u32 mot, u8 flag, f32 blend)
{
    if (thisP->curMot != mot) {
        s32 flags;

        if (flag == 0) {
            flags = 0;
        } else {
            flags = 0x40000001;
        }
        fn_1_213E4((MDLOBJ *)thisP, mot, lbl_1_rodata_F0, blend, flags);
        thisP->curMot = mot;
    }
}

/* Light model ctor: loads the model, faces the camera, plays the two start motions and creates its light. */
LIGHTMDL *fn_1_2FE0(LIGHTMDL *thisP, s32 dataNum, Vec *pos)
{
    Vec p;
    Vec d;
    Vec lpos;
    Vec ldir;
    Vec amb;
    COL4 col;
    s16 ida;
    s16 id;

    fn_1_20F74((MDLOBJ *)thisP, dataNum);
    thisP->yaw = lbl_1_rodata_E4;
    thisP->curMot = -1;
    fn_1_2122C((MDLOBJ *)thisP, lbl_1_rodata_DC, 2);
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    p.x = lbl_1_rodata_E4;
    p.y = lbl_1_rodata_E4;
    p.z = lbl_1_rodata_E4;
    p.x = lbl_1_rodata_E4;
    p.y = lbl_1_rodata_E4;
    p.z = lbl_1_rodata_11C;
    PSVECSubtract(&p, &thisP->pos, &d);
    thisP->yaw = fn_1_C93C(&d);
    fn_1_202D8((s16 *)thisP);
    fn_1_32C4(thisP, 0x5F000D, 1, lbl_1_rodata_F0);
    thisP->curMot = -1;
    fn_1_32C4(thisP, 0x5F000C, 1, fn_1_23FFC(lbl_1_rodata_120));
    fn_1_1F9A0(&thisP->model, &thisP->pos);
    fn_1_1FAC0(&thisP->model, thisP->yaw);
    fn_1_1FC14(&thisP->model, 4);
    lpos = lbl_1_rodata_F4;
    ldir = lbl_1_rodata_100;
    col = *(COL4 *)lbl_1_rodata_10C;
    ida = (s16)(s32)thisP->model.id;
    id = ida;
    thisP->light = Hu3DLLightCreateV(id, (HuVecF *)&lpos, (HuVecF *)&ldir, (GXColor *)&col);
    Hu3DLLightStaticSet(id, thisP->light, 1);
    Hu3DLLightInfinitytSet(id, thisP->light);
    amb = lbl_1_rodata_110;
    fn_1_1FD7C(&thisP->model, &amb);
    Hu3DModelLightBitReset(id, 0);
    return thisP;
}

/* Light model dtor: kills the local light, then the model object. */
LIGHTMDL *fn_1_3250(LIGHTMDL *thisP, s16 del)
{
    if (thisP != 0) {
        s16 id = (s16)(s32)thisP->model.id;

        Hu3DLLightKill(id, thisP->light);
        fn_1_21104((MDLOBJ *)thisP, 0);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Light model: switch to the motion 0x5F000D with a random blend. */
void fn_1_3354(LIGHTMDL *thisP)
{
    f32 r = fn_1_23FFC(lbl_1_rodata_124);

    if (thisP->curMot != 0x5F000D) {
        fn_1_213E4((MDLOBJ *)thisP, 0x5F000D, lbl_1_rodata_F0, r, 0x40000001);
        thisP->curMot = 0x5F000D;
    }
}

/* Light model: switch to the motion 0x5F000C with a random blend. */
void fn_1_33E4(LIGHTMDL *thisP)
{
    f32 r = fn_1_23FFC(lbl_1_rodata_120);

    if (thisP->curMot != 0x5F000C) {
        fn_1_213E4((MDLOBJ *)thisP, 0x5F000C, lbl_1_rodata_F0, r, 0x40000001);
        thisP->curMot = 0x5F000C;
    }
}

/* Light set dtor: destroys the thirteen holders. */
LIGHTSET *fn_1_3860(LIGHTSET *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_1A8;
        __destroy_arr(thisP->h, fn_1_3A78, 4, 13);
        fn_1_1B8EC(&thisP->base, 0);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Static initializer: frame constants. */
void fn_1_3BA4(void)
{
    lbl_1_bss_40 = MulSixty(2);
    lbl_1_bss_44 = (s32)FrameScale(lbl_1_rodata_1D0);
    lbl_1_bss_48[0] = (s32)FrameScale(lbl_1_rodata_1D0);
}

/* Model reference dtor: kills the model. */
MODELREF *fn_1_3E04(MODELREF *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            fn_1_1F838(thisP, -1);
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Runs the delegate stored at +0xDC if one is set. */
void fn_1_3E64(register void *thisP)
{
    if (fn_1_11274((PTMF *)((u8 *)thisP + 0xDC))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0xDC
            bl fn_1_11348
            nop
        }
    }
}

void fn_1_1201C(CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_3EB0(CAMOBJ *thisP)
{
    fn_1_1201C((CAMENT *)&thisP->cam, 1);
}

/* Scene camera object dtor. */
CAMOBJ *fn_1_3EFC(CAMOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_1E4;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1F838(&thisP->model, -1);
            }
        }
        fn_1_1B8EC(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_34 = 0;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Release of the camera object base: clears the singleton. */
void *fn_1_3F9C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = 0;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p5: game state object ===== */
extern void *lbl_1_data_2C4[];
#pragma dont_inline on

extern PTMF lbl_1_data_21C;
extern PTMF lbl_1_data_228;
extern PTMF lbl_1_data_234;
extern PTMF lbl_1_data_240;
extern PTMF lbl_1_data_24C;
extern PTMF lbl_1_data_25C;
extern s32 lbl_1_data_258;
extern s32 lbl_1_data_218;
extern s32 lbl_1_data_204[];
extern s32 lbl_1_rodata_1F8[];

#define GS_HOOK(srcpm, reg, key) \
    { \
        PTMF a = srcpm; \
        PTMF b = a; \
        PTMF c = b; \
        PTMF *pc = &c; \
        DELEGATE dg; \
        DELEGATE *p1; \
        DELEGATE *p2; \
        dg.pm = c; \
        dg.self = thisP; \
        p1 = &dg; \
        p2 = &dg; \
        fn_1_5CC8(reg, (s32 *)&dg, key); \
    }

/* Game state constructor (bss_4): scripted object type 1, two registries with delegate hooks, the window object, a random
   assignment of the 4 players to the 5 slots, then the model object, helper object and controller holders. */
void *fn_1_3FF8(GAMESTATE *thisP)
{
    INTVEC iv;
    INTVEC *pv;
    s32 used[5];
    s32 i;
    s32 j;
    s32 idx;
    void *n1;
    void *n2;
    void *n3;
    void *n4;
    void *m2;
    void *m3;
    void *m4;
    PTMF tmp;

    lbl_1_bss_4 = thisP;
    fn_1_1B810(&thisP->base, 1);
    thisP->base.vtbl = lbl_1_data_2C4;
    thisP->slot = 0;
    thisP->flag14 = 0;
    thisP->cnt = 0x78;
    thisP->flag20 = 0;
    thisP->state = 0;
    thisP->flag40 = 0;
    thisP->obj54 = 0;
    thisP->obj58 = 0;
    thisP->ctrls = 0;
    fn_1_1AB40(&thisP->regA, 0);
    fn_1_1AB40(&thisP->regB, 1);
    GS_HOOK(lbl_1_data_21C, &thisP->regA, 2)
    GS_HOOK(lbl_1_data_228, &thisP->regA, 3)
    GS_HOOK(lbl_1_data_234, &thisP->regA, 4)
    GS_HOOK(lbl_1_data_240, &thisP->regB, 2)
    GS_HOOK(lbl_1_data_24C, &thisP->regB, 3)
    pv = &iv;
    pv->unk0 = 0;
    pv->count = 0;
    pv->data = NULL;
    iv.count = 0;
    fn_1_1518(&iv, iv.data + iv.count, 1, &lbl_1_data_258);
    n1 = __nw__FUl(sizeof(WINOBJ));
    if (n1 != 0) {
        n1 = fn_1_A974(n1, &iv);
    }
    thisP->view = n1;
    thisP->val38 = 0;
    thisP->val3C = lbl_1_data_218;
    for (i = 0; i < 5; i++) {
        used[i] = -1;
    }
    for (j = 0; j < 4; j++) {
        idx = fn_1_23F78(5);
        while (used[idx] != -1) {
            idx = fn_1_23F78(5);
        }
        thisP->val28[j] = lbl_1_rodata_1F8[idx];
        used[idx] = j;
        thisP->val44[j] = lbl_1_data_204[idx];
        thisP->flags[j] = 0;
    }
    n2 = __nw__FUl(0x3C);
    if (n2 != 0) {
        n2 = fn_1_2B10(n2, 0x5F0002);
    }
    m2 = n2;
    if (thisP->obj54 != m2) {
        register void *o = thisP->obj54;

        if (o != 0) {
            asm {
                mr r3, o
                li r4, 1
                lwz r12, 0x38(r3)
                lwz r12, 0x1c(r12)
                mtctr r12
                bctrl
                mr o, r3
            }
        }
        thisP->obj54 = m2;
    }
    n3 = __nw__FUl(0x44);
    if (n3 != 0) {
        n3 = fn_1_3474(n3);
    }
    m3 = n3;
    if (thisP->obj58 != m3) {
        register void *p = thisP->obj58;

        if (p != 0) {
            asm {
                mr r3, p
                li r4, 1
                lwz r12, 8(r3)
                lwz r12, 8(r12)
                mtctr r12
                bctrl
                mr p, r3
            }
        }
        thisP->obj58 = m3;
    }
    n4 = __nw__FUl(sizeof(CTRLHOLDER) * 0x50);
    if (n4 != 0) {
        n4 = fn_1_A114(n4);
    }
    m4 = n4;
    if (thisP->ctrls != m4) {
        fn_1_A33C(thisP->ctrls, 1);
        thisP->ctrls = m4;
    }
    tmp = lbl_1_data_25C;
    thisP->cb = tmp;
    if (iv.data != 0) {
        __dl__FPv(iv.data);
    }
    return thisP;
}

/* Window object dtor: kills the HuWin and frees the copied vector. */
WINOBJ *fn_1_AB10(WINOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        HuWinExKill(thisP->win);
        if (&thisP->vec != 0) {
            if (&thisP->vec != 0) {
                if (&thisP->vec != 0) {
                    s32 *const *p = &thisP->vec.data;

                    if (*p != 0) {
                        s32 **q = &thisP->vec.data;
                        s32 *d = *q;

                        __dl__FPv(d);
                    }
                }
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Runs the window delegate stored at +0x50 if one is set. */
void fn_1_ABC0(register void *thisP)
{
    if (fn_1_11274((PTMF *)((u8 *)thisP + 0x50))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x50
            bl fn_1_11348
            nop
        }
    }
}

/* Game state tick: own delegate at +0x64, then the window object's. */
void fn_1_48C4(register void *thisP)
{
    if (fn_1_11274((PTMF *)((u8 *)thisP + 0x64))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x64
            bl fn_1_11348
            nop
        }
    }
    fn_1_ABC0(*(void **)((u8 *)thisP + 0x18));
}

/* Game state object dtor (bss_4): window, controller holders, helper objects, registries. */
GAMESTATE *fn_1_4794(GAMESTATE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_2C4;
        fn_1_AB10((WINOBJ *)thisP->view, 1);
        fn_1_1ABD4(&thisP->regB, -1);
        fn_1_1ABD4(&thisP->regA, -1);
        if (&thisP->ctrls != 0) {
            fn_1_A33C(thisP->ctrls, 1);
        }
        if (&thisP->obj58 != 0) {
            register void *p = thisP->obj58;

            if (p != 0) {
                asm {
                    mr r3, p
                    li r4, 1
                    lwz r12, 8(r3)
                    lwz r12, 8(r12)
                    mtctr r12
                    bctrl
                    mr p, r3
                }
            }
        }
        if (&thisP->obj54 != 0) {
            register void *o = thisP->obj54;

            if (o != 0) {
                asm {
                    mr r3, o
                    li r4, 1
                    lwz r12, 0x38(r3)
                    lwz r12, 0x1c(r12)
                    mtctr r12
                    bctrl
                    mr o, r3
                }
            }
        }
        fn_1_1B8EC(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_4 = 0;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* ===== Job r1p5: player slot states ===== */
extern PTMF lbl_1_data_79C;
extern PTMF lbl_1_data_7A8;
extern PTMF lbl_1_data_7B4;
#pragma dont_inline on

/* Slot state: start the hit motion 0xB00001 and install the delegate data_79C. */
void fn_1_C30C(CHRSLOT *thisP)
{
    PTMF tmp;

    thisP->flag58 = 1;
    if (thisP->curMot != 0xB00001) {
        fn_1_147A8(&thisP->chr, 0xB00001, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0x40000001);
        thisP->curMot = 0xB00001;
    }
    tmp = lbl_1_data_79C;
    thisP->cb = tmp;
}

/* Slot state: same motion as fn_1_C30C, delegate data_7A8. */
void fn_1_C3C0(CHRSLOT *thisP)
{
    PTMF tmp;

    thisP->flag58 = 1;
    if (thisP->curMot != 0xB00001) {
        fn_1_147A8(&thisP->chr, 0xB00001, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0x40000001);
        thisP->curMot = 0xB00001;
    }
    tmp = lbl_1_data_7A8;
    thisP->cb = tmp;
}

/* Slot state: switch from the idle motion 0xB00000 to 0xB0001E. */
void fn_1_C4F4(CHRSLOT *thisP)
{
    if (thisP->curMot == 0xB00000 && thisP->curMot != 0xB0001E) {
        fn_1_147A8(&thisP->chr, 0xB0001E, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0);
        thisP->curMot = 0xB0001E;
    }
}

/* Installs the delegate data_7B4. */
void fn_1_C5CC(CHRSLOT *thisP)
{
    PTMF tmp = lbl_1_data_7B4;

    thisP->cb = tmp;
}

/* Slot state: voice on, motion 0xB0001F. */
void fn_1_C610(CHRSLOT *thisP)
{
    CharMotionVoiceOnSet((s16)thisP->charNo, 0x1F, 0);
    if (thisP->curMot != 0xB0001F) {
        fn_1_147A8(&thisP->chr, 0xB0001F, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0);
        thisP->curMot = 0xB0001F;
    }
}
#pragma dont_inline reset

/* ===== Job r1p5: score display, memory card object, windows, game state ===== */
extern char lbl_1_data_33C[]; /* vector assign length error */
extern char lbl_1_data_30F[]; /* "Memory allocation failure" */
extern f32 lbl_1_rodata_218[];
extern s16 lbl_1_rodata_1F0[];
extern PTMF lbl_1_data_390;
extern PTMF lbl_1_data_2A8;
extern PTMF lbl_1_data_2B4;
extern PTMF lbl_1_data_670;
extern PTMF lbl_1_data_67C;
extern void *lbl_1_data_27C[];

typedef struct Key4_s {
    s32 k[4];
} KEY4;
extern KEY4 lbl_1_rodata_374;

#define ABS(x) ((x) < 0 ? -(x) : (x))

#pragma dont_inline on
void fn_1_1F8B8(MODELREF *thisP, u32 attr)
{
    Hu3DModelAttrReset(thisP->id, attr);
}

/* Model object: restart the one shot motion flag. */
void fn_1_2E2C(MDLOBJ *thisP, u8 unused)
{
    s16 id = (s16)(s32)thisP->model.id;
    s16 id2 = id;

    Hu3DModelAttrReset(id2, 0x40000001);
    thisP->flag34 = 1;
}

/* Restart the motion 0x5F0005 from time zero unless it is already the current one. */
void fn_1_2F34(MDLOBJ *thisP, u8 flag)
{
    fn_1_20734(&thisP->model, lbl_1_rodata_E4);
    if (thisP->curMot != 0x5F0005) {
        s32 flags;

        if (flag == 0) {
            flags = 0;
        } else {
            flags = 0x40000001;
        }
        fn_1_213E4(thisP, 0x5F0005, lbl_1_rodata_E4, lbl_1_rodata_E4, flags);
        thisP->curMot = 0x5F0005;
    }
}

/* Light set: every model plays the motion 0x5F000C with a random blend. */
void fn_1_39AC(LIGHTSET *thisP)
{
    s32 i;

    for (i = 0; i < 13; i++) {
        LIGHTMDL *t = thisP->h[i].mdl;
        LIGHTMDL *m = t;
        f32 r = fn_1_23FFC(lbl_1_rodata_120);

        if (m->curMot != 0x5F000C) {
            fn_1_213E4((MDLOBJ *)m, 0x5F000C, lbl_1_rodata_F0, r, 0x40000001);
            m->curMot = 0x5F000C;
        }
    }
}

/* Score display: reset the digits to zero and show the "pending" marks. */
void fn_1_73F4(ROOT1 *thisP)
{
    s32 i;

    thisP->val = 0;
    for (i = 0; i < 4; i++) {
        Hu3DAnimBankSet(thisP->bank[i], 0);
    }
    Hu3DAnimBankSet(thisP->id2E, 13);
    Hu3DAnimBankSet(thisP->id26, 12);
    Hu3DAnimBankSet(thisP->id28, 0);
    Hu3DAnimBankSet(thisP->id2A, 0);
    Hu3DAnimBankSet(thisP->id2C, 0);
    Hu3DAnimBankSet(thisP->id30, 13);
}

/* Selection object: first call stops the motion and the sound effect. */
void fn_1_988C(SELOBJ *thisP)
{
    s32 t;

    if (thisP->flag14 == 0) {
        thisP->flag14 = 1;
        t = (s32)Hu3DMotionTimeGet(thisP->mdl0);
        Hu3DModelAttrReset(thisP->mdl0, 0x40000002);
        Hu3DModelAttrReset(thisP->mdl0, 0x40000004);
        Hu3DMotionTimeSet(thisP->mdl0, (f32)t);
        HuAudFXStop(thisP->val20);
        thisP->flag1C = 0;
    }
}

/* Plays the first twelve frames of the score model of player i. */
void fn_1_8B1C(ROOT0 *thisP, s32 i)
{
    PLAYERMDL *t = thisP->pl[i];
    PLAYERMDL *p = t;
    s32 a = 0;
    s32 b = 12;
    MODELREF *tm = p->model;
    MODELREF *m = tm;
    s16 id = (s16)(s32)m->id;
    s16 id2 = id;

    Hu3DMotionStartEndSet(id2, a, b);
    {
        MODELREF *tm2 = p->model;

        fn_1_1F8B8(tm2, 0x40000002);
    }
}

/* Game state: starts the score model motion of every player flagged 1. */
void fn_1_54B4(GAMESTATE *thisP)
{
    ROOT0 *r0;
    ROOT0 *t0;
    ROOT0 *t1;
    s32 i;

    t0 = lbl_1_bss_0;
    t1 = t0;
    r0 = t1;

    for (i = 0; i < 4; i++) {
        if (thisP->flags[i] == 1) {
            fn_1_8B1C(r0, i);
        }
    }
}

#pragma dont_inline off
static s32 VecDist3(s32 **first, s32 **last)
{
    return *last - *first;
}

static s32 VecDist2(s32 **first, s32 **last)
{
    return VecDist3(first, last);
}

static s32 VecDist(s32 **first, s32 **last)
{
    return VecDist2(first, last);
}

static s32 *VecBegin(INTVEC *v)
{
    s32 **p = &v->data;

    return *p;
}

static s32 *VecAlloc(INTVEC *v, u32 n)
{
    INTVEC *w = v;

    return __nw__FUl(n * 4);
}

/* vector<s32>::assign(first, last). */
void fn_1_5980(INTVEC *v, s32 *first, s32 *last, u8 *tag)
{
    u8 junk;
    u8 junk2;
    u32 n;
    s32 *dst;
    s32 *src;

    junk2 = junk;
    n = VecDist(&first, &last);
    if (n > VecCapacity(v)) {
        s32 *nbuf;
        s32 **dp;

        if (n > VecMaxSize(v)) {
            fprintf(&__files[2], lbl_1_data_33C);
            fn_800F6464();
        }
        v->count = 0;
        {
            s32 **p = &v->data;

            if (*p != 0) {
                s32 **q = &v->data;
                s32 *d = *q;
                s32 **r;
                s32 *u;

                __dl__FPv(d);
                r = &v->data;
                *r = 0;
                u = (s32 *)v;
                *u = 0;
            }
        }
        dp = &v->data;
        nbuf = VecAlloc(v, n);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_30F);
            fn_800F6464();
        }
        {
            s32 *nb = nbuf;
            s32 *c;

            *dp = nb;
            c = (s32 *)v;
            *c = n;
        }
    }
    dst = VecBegin(v);
    src = first;
    while (src < last) {
        *dst = *src;
        src++;
        dst++;
    }
    v->count = n;
}

#pragma dont_inline on
/* vector<s32>::operator=(src). */
INTVEC *fn_1_5898(INTVEC *v, INTVEC *src)
{
    if (v != src) {
        u8 tag2;
        u8 tag;
        u8 *tp;
        s32 **pe;
        s32 *last;
        s32 **pb;
        s32 *first;

        tag2 = tag;
        tp = &tag2;
        pe = &src->data;
        last = *pe + src->count;
        pb = &src->data;
        first = *pb;
        fn_1_5980(v, first, last, tp);
    }
    return v;
}

/* Memory card callback: when the card state and the button agree, applies the slot change. */
void fn_1_659C(MCCTX *ctx)
{
    if (ctx->a == 0 && ctx->b != 0) {
        GAMESTATE *gs;
        GAMESTATE *t;
        GAMESTATE *t2;

        t = lbl_1_bss_4;
        t2 = t;
        gs = t2;
        if (((HuMCProbe(0) == 0 || HuMCProbe(1) == 0) && HuMCButtonGet() != 0) || HuMCButtonGet() == 0) {
            if (ctx->p[0] == 0) {
                fn_1_57A8(gs);
                HuMCResponseGet();
            }
        }
    }
}

/* Memory card object: registers the callback for the player's session and shows the card window item. */
void fn_1_67E0(MCOBJ *thisP, s32 player)
{
    CHARLIST *t0;
    CHARLIST *t1;
    CHARLIST *list;
    u16 *ctxp;
    s32 *pp;
    CHRSLOT *a;
    CHRSLOT *slot;
    s32 grp;
    Vec t;

    t0 = lbl_1_bss_2C;
    t1 = t0;
    list = t1;
    if (list->flag2[player] == 0) {
        u16 **dpp = &thisP->ctx.data;
        s16 *pc = (s16 *)*dpp + 1;
        s16 *pc2 = pc;

        HuMCContextCallbackSet(*pc2, (MCResponseCallback)fn_1_659C);
    }
    thisP->flag2C = 1;
    pp = fn_1_5820(&list->slots, player);
    a = *(CHRSLOT **)pp;
    slot = a;
    grp = GwPlayerConf[slot->slot].padNo;
    HuMCSessionSet((s16)grp);
    HuMCSelWinItemSet(0x2D0003, 1, (s16)grp);
    t = *(Vec *)&lbl_1_data_390;
    thisP->v40 = t;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Player list update: copies the player slot objects (type 5) into the per player arrays. */
void fn_1_2994(CHARLIST *thisP)
{
    INTVEC tmp;
    INTVEC *tp = &tmp;
    INTVEC *tp2;
    CHRSLOT *obj;
    s32 i;

    tp2 = tp;
    tp2->unk0 = 0;
    tp2->count = 0;
    tp2->data = NULL;
    fn_1_1C45C(5, &tmp);
    for (i = 0; i < 4; i++) {
        s32 *pe = tmp.data + i;
        s32 *pe2 = pe;

        obj = (CHRSLOT *)*pe2;
        thisP->pos[i].x = obj->pos.x;
        *(f32 *)((u8 *)&thisP->pos[i] + 4) = obj->pos.y;
        *(f32 *)((u8 *)&thisP->pos[i] + 8) = obj->pos.z;
        thisP->val[i] = obj->val50;
        thisP->flag[i] = obj->flag58;
        thisP->num[i] = obj->val5C;
        thisP->flag2[i] = obj->flag61;
        thisP->pad[i] = fn_1_23038(&obj->player);
    }
    if (tmp.data != 0) {
        s32 *d = tmp.data;

        __dl__FPv(d);
    }
}
#pragma dont_inline reset

/* ===== Job r1p5: window open, state functions, score animation ===== */
extern f32 lbl_1_rodata_2E0;
extern f64 lbl_1_rodata_2E8;
extern f64 lbl_1_rodata_2F0;
#pragma dont_inline on

/* Opens the game window from a message: pad mask, inserted messages, per player key mask. */
void fn_1_AD40(WINOBJ *thisP, WINMSG *m)
{
    KEY4 keys;
    CHARLIST *t0;
    CHARLIST *t1;
    CHARLIST *list;
    s32 i;
    s32 **dp;
    s32 *d0;
    PTMF tmp;

    thisP->val4 = m->frames;
    thisP->mode = m->mode;
    thisP->val10 = m->val10;
    HuWinActivePadSet(thisP->win, (s16)(s32)m->pad);
    HuWinHomeClear(thisP->win);
    HuWinDispOn(thisP->win);
    HuWinInsertMesSet(thisP->win, m->mes0 + 0x10000, 0);
    HuWinInsertMesSet(thisP->win, (u32)m->mes1, 1);
    HuWinAttrSet(thisP->win, 0x4000);
    if (thisP->mode == 0 || thisP->mode == 1) {
        HuWinExOpen(thisP->win);
    }
    dp = &thisP->vec.data;
    d0 = *dp;
    HuWinMesSet(thisP->win, *d0);
    tmp = lbl_1_data_670;
    thisP->cb = tmp;
    keys = lbl_1_rodata_374;
    t0 = lbl_1_bss_2C;
    t1 = t0;
    list = t1;
    for (i = 0; i < 4; i++) {
        if (list->flag2[i] == 0) {
            s32 *pp = fn_1_5820(&list->slots, i);
            CHRSLOT *a = *(CHRSLOT **)pp;
            CHRSLOT *slot = a;
            s16 pad = GwPlayerConf[slot->slot].padNo;

            keys.k[pad] = -1;
        }
    }
    HuWinComKeySet(keys.k[0], keys.k[1], keys.k[2], keys.k[3]);
    thisP->flag8 = 1;
    tmp = lbl_1_data_67C;
    thisP->cb = tmp;
}

/* Game state: picks the player(s) whose value is closest to the target and flags them. */
void fn_1_5264(GAMESTATE *thisP)
{
    s32 bestA = 60000;
    s32 bestDiff = 60000;
    CHARLIST *t0 = lbl_1_bss_2C;
    CHARLIST *t1 = t0;
    CHARLIST *list = t1;
    s32 target = thisP->val3C * 100 / 60;
    s32 i;
    s32 j;
    PTMF tmp;

    for (i = 0; i < 4; i++) {
        s32 n0 = list->num[i];
        s32 n1 = n0;
        s32 a = n1 * 100 / 60;
        s32 b = thisP->val28[i] * 100 / 60;
        s32 d = ABS(a - b);
        s32 d2 = d;

        if (a != target && bestDiff >= d2) {
            bestA = a;
            bestDiff = d2;
        }
    }
    for (j = 0; j < 4; j++) {
        s32 n0 = list->num[j];
        s32 n1 = n0;
        s32 a = n1 * 100 / 60;
        s32 b = thisP->val28[j] * 100 / 60;
        s32 d = ABS(a - b);

        if (a != target && d == bestDiff) {
            s32 *pp = fn_1_5820(&list->slots, j);
            CHRSLOT *slot = *(CHRSLOT **)pp;

            slot->flag60 = 1;
            thisP->flags[j] = 1;
        }
    }
    tmp = lbl_1_data_2B4;
    thisP->cb = tmp;
}

/* Game state: after the round, resets the card object, shows the result window and the displays. */
void fn_1_506C(GAMESTATE *thisP)
{
    CHARLIST *t0 = lbl_1_bss_2C;
    CHARLIST *t1 = t0;
    CHARLIST *list = t1;
    s32 idx = thisP->slot;
    s32 *pp = fn_1_5820(&list->slots, idx);
    CHRSLOT *a = *(CHRSLOT **)pp;
    CHRSLOT *slot = a;
    s16 ch = (s16)slot->charNo;
    s32 ch2 = ch;
    s32 mask = 0;
    s32 cnt = 0;
    s32 i;
    WINMSG msg;
    ROOT0 *r0a;
    ROOT0 *r0b;
    ROOT0 *r0c;
    SELOBJ *so0;
    SELOBJ *so1;
    SELOBJ *so2;
    PTMF tmp;

    for (i = 0; i < 4; i++) {
        if (list->flag2[i] == 0) {
            s32 *pq = fn_1_5820(&list->slots, i);
            CHRSLOT *b = *(CHRSLOT **)pq;
            CHRSLOT *s2 = b;
            s32 g = s2->slot;

            mask |= lbl_1_rodata_1F0[GwPlayerConf[g].padNo];
        } else {
            cnt++;
        }
    }
    if (cnt == 4) {
        mask = 0xF;
    }
    {
        void *o = thisP->obj54;

        fn_1_2F34((MDLOBJ *)o, 1);
    }
    thisP->slot = 0;
    thisP->state = 0;
    msg.mode = 0;
    msg.val10 = 0;
    msg.pad = (s16)mask;
    msg.frames = 0x258;
    msg.mes0 = 0;
    msg.mes1 = lbl_1_data_27C;
    fn_1_AD40((WINOBJ *)thisP->view, &msg);
    r0a = lbl_1_bss_0;
    r0b = r0a;
    r0c = r0b;
    fn_1_73F4(r0c->r1);
    so0 = lbl_1_bss_8;
    so1 = so0;
    so2 = so1;
    fn_1_988C(so2);
    tmp = lbl_1_data_2A8;
    thisP->cb = tmp;
}

extern s32 lbl_1_data_268;
extern s32 lbl_1_data_26C;
extern PTMF lbl_1_data_270;
extern f32 lbl_1_rodata_20C;

/* Game state step: the per player turn state machine (state at +0x24): shows the player card windows, runs the
 * timing round (root0 / root1 / selection object) and advances to the next player; after player 4 installs the
 * idle delegate and sets flag20 (round finished). */
void fn_1_4918(GAMESTATE *thisP)
{
    CHARLIST *t0;
    CHARLIST *t1;
    CHARLIST *list;
    s32 idx;
    s32 *pp;
    CHRSLOT *a;
    CHRSLOT *b;
    CHRSLOT *slot;
    INTVEC v0;
    INTVEC *p0;
    INTVEC *q0;
    INTVEC v1;
    INTVEC *p1;
    INTVEC *q1;
    INTVEC v2;
    INTVEC *p2;
    INTVEC *q2;
    ROOT0 *r0a;
    ROOT0 *r0b;
    ROOT0 *r0;
    SELOBJ *s0;
    SELOBJ *s1;
    SELOBJ *sel;
    MCOBJ *m0;
    MCOBJ *m1;
    MCOBJ *mc;
    s16 ch;
    s32 ch2;
    WINMSG msg;
    PTMF tmp;

    t0 = lbl_1_bss_2C;
    t1 = t0;
    list = t1;
    idx = thisP->slot;
    pp = fn_1_5820(&list->slots, idx);
    a = *(CHRSLOT **)pp;
    b = a;
    slot = b;
    q0 = &v0;
    p0 = q0;
    p0->unk0 = 0;
    p0->count = 0;
    p0->data = NULL;
    q1 = &v1;
    p1 = q1;
    p1->unk0 = 0;
    p1->count = 0;
    p1->data = NULL;
    q2 = &v2;
    p2 = q2;
    p2->unk0 = 0;
    p2->count = 0;
    p2->data = NULL;
    r0a = lbl_1_bss_0;
    r0b = r0a;
    r0 = r0b;
    s0 = lbl_1_bss_8;
    s1 = s0;
    sel = s1;
    m0 = (MCOBJ *)lbl_1_bss_C;
    m1 = m0;
    mc = m1;
    ch = (s16)slot->charNo;
    ch2 = ch;
    switch (thisP->state) {
    case 0: {
        WINOBJ *w = (WINOBJ *)thisP->view;
        MDLOBJ *o;

        if (w->flag8 == 0) {
            fn_1_C30C(slot);
            fn_1_68E4(mc, ch2);
            o = (MDLOBJ *)thisP->obj54;
            fn_1_2E2C(o, 1);
            thisP->state = 1;
        }
        break;
    }
    case 1: {
        s32 p = thisP->slot;

        if (list->flag[p] == 0) {
            MDLOBJ *o;
            WINOBJ *w;
            s32 g;
            s32 *pos;
            s32 ev;

            fn_1_8820(r0, thisP->slot);
            o = (MDLOBJ *)thisP->obj54;
            fn_1_2F34(o, 1);
            v1.count = 0;
            pos = v1.data + v1.count;
            fn_1_1518(&v1, pos, 1, &lbl_1_data_268);
            w = (WINOBJ *)thisP->view;
            fn_1_5898(&w->vec, &v1);
            msg.mode = 1;
            msg.val10 = 0;
            g = slot->slot;
            msg.pad = (s16)(s32)lbl_1_rodata_1F0[GwPlayerConf[g].padNo];
            msg.frames = 0x258;
            msg.mes0 = ch2;
            msg.mes1 = (void *)thisP->val44[thisP->slot];
            fn_1_AD40((WINOBJ *)thisP->view, &msg);
            fn_1_8CF4(r0, 0, thisP->val28[thisP->slot], thisP->val3C);
            thisP->state = 2;
        }
        break;
    }
    case 2: {
        WINOBJ *w = (WINOBJ *)thisP->view;

        if (w->flag8 == 0) {
            WINOBJ *w2;
            s32 g;
            s32 *pos;
            s32 ev;

            fn_1_67E0(mc, thisP->slot);
            ev = thisP->slot;
            fn_1_16438(1, 0, &ev, lbl_1_rodata_20C);
            v1.count = 0;
            pos = v1.data + v1.count;
            fn_1_1518(&v1, pos, 1, &lbl_1_data_26C);
            w2 = (WINOBJ *)thisP->view;
            fn_1_5898(&w2->vec, &v1);
            msg.mode = 2;
            msg.val10 = 2;
            g = slot->slot;
            msg.pad = (s16)(s32)lbl_1_rodata_1F0[GwPlayerConf[g].padNo];
            msg.frames = 0x258;
            msg.mes0 = 0;
            msg.mes1 = lbl_1_data_27C;
            fn_1_AD40((WINOBJ *)thisP->view, &msg);
            thisP->state = 3;
        }
        break;
    }
    case 3: {
        WINOBJ *w = (WINOBJ *)thisP->view;

        if (w->flag8 == 0) {
            MDLOBJ *o;
            s32 ev;

            ev = thisP->slot;
            fn_1_16438(1, 1, &ev, lbl_1_rodata_20C);
            o = (MDLOBJ *)thisP->obj54;
            fn_1_2E2C(o, 1);
            thisP->state = 4;
            fn_1_C5CC(slot);
        }
        break;
    }
    case 4: {
        ROOT1 *ra;
        ROOT1 *rb;
        s32 v0_;
        s32 v1_;
        s32 v2_;
        s32 v3_;
        s32 ev;

        ra = r0->r1;
        rb = ra;
        v0_ = rb->val;
        v1_ = v0_;
        v2_ = v1_;
        v3_ = v2_;
        if (v3_ >= thisP->val3C) {
            thisP->flag14 = 1;
            ev = -1;
            fn_1_16438(1, 2, &ev, lbl_1_rodata_20C);
            HuMCResponseGet();
        }
        break;
    }
    case 5:
        if (thisP->flag40 == 0 && sel->flag15 != 0) {
            fn_1_8E94(r0, thisP->slot, thisP->val28[thisP->slot]);
            HuAudFXPlay(0xE);
            thisP->flag40 = 1;
        }
        thisP->cnt--;
        if (thisP->cnt < 0) {
            fn_1_166FC(1, 5, lbl_1_rodata_20C);
            if (thisP->flag14 == 0) {
                fn_1_C3C0(slot);
                HuAudFXPlay(0x57E);
                thisP->state = 8;
            } else {
                thisP->state = 7;
            }
        }
        break;
    case 6:
        thisP->cnt--;
        if (thisP->cnt <= 0xF0) {
            fn_1_C610(slot);
        }
        if (thisP->cnt < 0) {
            LIGHTSET *l;

            sel->flag16 = 0;
            l = (LIGHTSET *)thisP->obj58;
            fn_1_39AC(l);
            fn_1_C3C0(slot);
            HuAudFXPlay(0x57E);
            thisP->state = 8;
        }
        break;
    case 7: {
        WINOBJ *w = (WINOBJ *)thisP->view;

        if (w->flag8 == 0) {
            MDLOBJ *o;

            o = (MDLOBJ *)thisP->obj54;
            fn_1_2E2C(o, 1);
            fn_1_C3C0(slot);
            HuAudFXPlay(0x57E);
            thisP->state = 8;
        }
        break;
    }
    case 8: {
        s32 p = thisP->slot;

        if (list->flag[p] == 0) {
            thisP->flag40 = 0;
            thisP->slot++;
            if (thisP->slot >= 4) {
                tmp = lbl_1_data_270;
                thisP->cb = tmp;
                fn_1_8820(r0, thisP->slot);
                thisP->flag20 = 1;
            } else {
                s32 i2;
                s32 *pq;
                CHRSLOT *c;
                CHRSLOT *c2;
                CHRSLOT *s3;
                s16 ch3;
                s32 ch4;
                ROOT1 *rr;

                i2 = thisP->slot;
                pq = fn_1_5820(&list->slots, i2);
                c = *(CHRSLOT **)pq;
                c2 = c;
                s3 = c2;
                ch3 = (s16)s3->charNo;
                ch4 = ch3;
                rr = r0->r1;
                fn_1_73F4(rr);
                fn_1_C30C(s3);
                fn_1_68E4(mc, ch4);
                thisP->state = 1;
            }
        }
        break;
    }
    }
    if (p2->data != NULL) {
        __dl__FPv(p2->data);
    }
    if (p1->data != NULL) {
        __dl__FPv(p1->data);
    }
    if (p0->data != NULL) {
        __dl__FPv(p0->data);
    }
}

/* Time display of the memory card object: moves the bar model toward the step for idx. */
void fn_1_68E4(MCOBJ *thisP, s32 idx)
{
    s32 target = (s32)(lbl_1_rodata_218[idx] / (f32)thisP->cnt);

    if (thisP->frames != target) {
        u8 *base = (u8 *)thisP;
        u8 *b2;
        s16 s1;
        s16 s2;
        s16 id;

        if (base != 0) {
            base += 0x10;
        }
        b2 = base;
        s1 = (s16)(s32)*(s16 *)b2;
        s2 = s1;
        id = s2;
        fn_1_1F8B8(&thisP->model, 0x40000002);
        if (thisP->frames > target) {
            fn_1_1F880(&thisP->model, 0x40000004);
            Hu3DMotionStartEndSet(id, (f32)target, (f32)thisP->frames);
        } else {
            fn_1_1F8B8(&thisP->model, 0x40000004);
            Hu3DMotionStartEndSet(id, (f32)thisP->frames, (f32)target);
        }
        Hu3DMotionTimeSet(id, (f32)thisP->frames);
        thisP->frames = target;
    }
}

/* Score display setup: stores the three values, shows the seconds as tens and ones digit banks. */
void fn_1_8CF4(ROOT0 *thisP, s32 a, s32 frames, s32 c)
{
    ROOT1 *r1t;
    ROOT1 *r1;
    ROOT1 *r1bt;
    ROOT1 *r1b;
    s32 i;
    s32 secs;
    struct {
        s32 secs;
        s32 tens;
        s32 ones;
    } t;

    thisP->f10 = a;
    thisP->frames = frames;
    thisP->f18 = c;
    r1t = thisP->r1;
    r1 = r1t;
    r1->val = 0;
    for (i = 0; i < 4; i++) {
        Hu3DAnimBankSet(r1->bank[i], 0);
    }
    Hu3DAnimBankSet(r1->id2E, 13);
    Hu3DAnimBankSet(r1->id26, 12);
    Hu3DAnimBankSet(r1->id28, 0);
    Hu3DAnimBankSet(r1->id2A, 0);
    Hu3DAnimBankSet(r1->id2C, 0);
    Hu3DAnimBankSet(r1->id30, 13);
    r1bt = thisP->r1;
    r1b = r1bt;
    r1b->val14 = thisP->f10;
    r1b->val18 = thisP->f18;
    secs = thisP->frames / 60;
    t.secs = secs;
    t.tens = t.secs / 10;
    t.ones = t.secs - t.tens * 10;
    if (t.tens == 1) {
        Hu3DAnimBankSet(r1b->id26, 11);
    } else {
        Hu3DAnimBankSet(r1b->id26, 12);
    }
    Hu3DAnimBankSet(r1b->id28, t.ones);
    Hu3DAnimBankSet(r1b->id2A, 0);
    Hu3DAnimBankSet(r1b->id2C, 0);
    Hu3DAnimBankSet(r1b->id30, 13);
}

/* Score display: shows the difference between the current and the target value for player i. */
void fn_1_8E94(ROOT0 *thisP, s32 i, s32 t)
{
    if (thisP->done[i] != 1) {
        s32 a = t * 100 / 60;
        ROOT1 *t1 = thisP->r1;
        ROOT1 *r1 = t1;
        s32 v = r1->val;
        s32 *vp = &v;
        s32 v2 = *vp;
        s32 b = v2 * 100 / 60;
        s32 diff = b - a;
        u8 flag = 0;
        s32 ev;
        PLAYERMDL *pm;
        PLAYERMDL *p;

        if (v2 >= thisP->f18) {
            flag = 1;
        }
        ev = 0;
        if (diff == 0) {
            ev = 2;
            fn_1_16438(1, 3, &ev, lbl_1_rodata_2E0);
        } else {
            f64 ab = __fabs((f64)diff);

            if (ab < lbl_1_rodata_2E8) {
                f64 fb = __fabs((f64)diff);

                if (fb > lbl_1_rodata_2F0) {
                    ev = 1;
                    fn_1_16438(1, 3, &ev, lbl_1_rodata_2E0);
                }
            }
        }
        pm = thisP->pl[i];
        p = pm;
        if (flag == 0) {
            f64 ad = __fabs((f64)diff);
            s32 n = (s32)ad;
            s32 dig[4];
            s32 div = 1000;
            s32 j;
            s32 k;

            for (j = 0; j < 4; j++) {
                dig[j] = n / div;
                n -= div * dig[j];
                div /= 10;
            }
            for (k = 0; k < 4; k++) {
                Hu3DAnimBankSet(p->digit[k], dig[k]);
            }
            Hu3DAnimBankSet(p->mark, 13);
            if (diff > 0) {
                Hu3DAnimBankSet(p->sign, 14);
            } else if (diff < 0) {
                Hu3DAnimBankSet(p->sign, 15);
            }
        } else {
            s32 k2;

            for (k2 = 0; k2 < 4; k2++) {
                Hu3DAnimBankSet(p->digit[k2], 15);
            }
        }
        thisP->done[i] = 1;
    }
}

/* Plays the score model motion window: idx 0 frames 0 to 12, idx 4 frames 12 to 24, others both. */
void fn_1_8820(ROOT0 *thisP, s32 idx)
{
    if (idx == 0) {
        PLAYERMDL *t = thisP->pl[idx];
        PLAYERMDL *p = t;
        s32 a = 0;
        s32 b = 12;
        MODELREF *tm = p->model;
        MODELREF *m = tm;
        s16 s1 = (s16)(s32)m->id;
        s16 id = s1;
        MODELREF *tm2;

        Hu3DMotionStartEndSet(id, a, b);
        tm2 = p->model;
        fn_1_1F8B8(tm2, 0x40000002);
    } else if (idx == 4) {
        PLAYERMDL *t = thisP->pl[idx - 1];
        PLAYERMDL *p = t;
        s32 a = 12;
        s32 b = 24;
        MODELREF *tm = p->model;
        MODELREF *m = tm;
        s16 s1 = (s16)(s32)m->id;
        s16 id = s1;
        MODELREF *tm2;

        Hu3DMotionStartEndSet(id, a, b);
        tm2 = p->model;
        fn_1_1F8B8(tm2, 0x40000002);
    } else {
        PLAYERMDL *t = thisP->pl[idx - 1];
        PLAYERMDL *p = t;
        s32 a = 12;
        s32 b = 24;
        MODELREF *tm = p->model;
        MODELREF *m = tm;
        s16 s1 = (s16)(s32)m->id;
        s16 id = s1;
        MODELREF *tm2;
        PLAYERMDL *t2;
        PLAYERMDL *p2;
        s32 a2;
        s32 b2;
        MODELREF *tm3;
        MODELREF *m3;
        s16 s3;
        s16 id3;
        MODELREF *tm4;

        Hu3DMotionStartEndSet(id, a, b);
        tm2 = p->model;
        fn_1_1F8B8(tm2, 0x40000002);
        t2 = thisP->pl[idx];
        p2 = t2;
        a2 = 0;
        b2 = 12;
        tm3 = p2->model;
        m3 = tm3;
        s3 = (s16)(s32)m3->id;
        id3 = s3;
        Hu3DMotionStartEndSet(id3, a2, b2);
        tm4 = p2->model;
        fn_1_1F8B8(tm4, 0x40000002);
    }
}
#pragma dont_inline reset

/* ===== Job r1p6 ===== */
extern void *lbl_1_data_5D0[];

#pragma dont_inline off
/* genrand_real: the tempered word scaled to [0, 1). */
f32 fn_1_224CC(MT *r)
{
    return MtGenrand(r) * 2.3283064e-10f;
}
#pragma dont_inline on

/* Random float in [a, b). */
f32 fn_1_24034(f32 a, f32 b)
{
    return a + (b - a) * fn_1_224CC((MT *)lbl_1_bss_90);
}

/* Rotation set from a vector. */
void fn_1_1FA30(MODELREF *thisP, Vec *v)
{
    Hu3DModelRotSet(thisP->id, v->x, v->y, v->z);
}

/* Controller holder dtors: virtual delete of the held object, then the holder. */
CTRLHOLDER *fn_1_5B74(register CTRLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        register CTRLOBJ *c = thisP->ctrl;

        if (c != 0) {
            asm {
                mr r3, c
                li r4, 1
                lwz r12, 8(r3)
                lwz r12, 8(r12)
                mtctr r12
                bctrl
                mr c, r3
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

CTRLHOLDER *fn_1_5BF0(CTRLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        register CTRLOBJ *c;

        c = thisP->ctrl;

        if (c != 0) {
            asm {
                mr r3, c
                li r4, 1
                lwz r12, 0x38(r3)
                lwz r12, 0x1c(r12)
                mtctr r12
                bctrl
                mr c, r3
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

CTRLHOLDER *fn_1_92D0(CTRLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        register CTRLOBJ *c = thisP->ctrl;

        if (c != 0) {
            asm {
                mr r3, c
                li r4, 1
                lwz r12, 8(r3)
                lwz r12, 8(r12)
                mtctr r12
                bctrl
                mr c, r3
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Singleton releases: clear the global, then delete. */
void *fn_1_5C6C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4 = NULL;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

void *fn_1_6F54(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C = 0;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

void *fn_1_A700(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_8 = NULL;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

void *fn_1_9354(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_0 = NULL;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Derived dtors: own vtable, then the root one (data_AC). */
BASEOBJ *fn_1_5914(BASEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_32C;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_AC;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

BASEOBJ *fn_1_6EE8(BASEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_404;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_AC;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

BASEOBJ *fn_1_94AC(BASEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_600;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_AC;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

BASEOBJ *fn_1_A8BC(BASEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_648;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_AC;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Vector buffer owners. */
INTVEC *fn_1_62B4(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    __dl__FPv(d);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_6348(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                __dl__FPv(d);
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_6AB4(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            __dl__FPv(d);
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Engine object dtor: own vtable, then the engine base. */
ENGOBJ *fn_1_7258(ENGOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_5D0;
        fn_1_1B8EC(thisP, 0);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Loads a sprite file and locks it in memory. */
ANIMDATA *fn_1_70AC(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

/* Runs the delegate stored at +0x40 if one is set. */
void fn_1_665C(register void *thisP)
{
    if (fn_1_11274((PTMF *)((u8 *)thisP + 0x40))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x40
            bl fn_1_11348
            nop
        }
    }
}

/* Light set: every model plays the motion 0x5F000D with a random blend. */
void fn_1_38E0(LIGHTSET *thisP)
{
    s32 i;

    for (i = 0; i < 13; i++) {
        LIGHTMDL *t = thisP->h[i].mdl;
        LIGHTMDL *m = t;
        f32 r = fn_1_23FFC(lbl_1_rodata_120);

        if (m->curMot != 0x5F000D) {
            fn_1_213E4((MDLOBJ *)m, 0x5F000D, lbl_1_rodata_F0, r, 0x40000001);
            m->curMot = 0x5F000D;
        }
    }
}

/* Slot: copies the score display value. */
void fn_1_C574(CHRSLOT *thisP)
{
    ROOT0 *t0 = lbl_1_bss_0;
    ROOT0 *t1 = t0;
    ROOT0 *r0 = t1;
    ROOT1 *t2 = r0->r1;
    ROOT1 *r1 = t2;
    s32 v0 = r1->val;
    s32 v1 = v0;
    s32 v2 = v1;

    thisP->val5C = v2;
}

extern s32 lbl_1_data_2C0;

/* Game state step (state 4): on message 1 the current slot starts motion 0xAA007B; on message -1 the result window opens. */
void fn_1_5528(GAMESTATE *thisP, EVMSG *msg)
{
    if (thisP->state == 4) {
        INTVEC v;
        INTVEC *pv0 = &v;
        INTVEC *pv = pv0;
        s32 code;
        CHARLIST *t0;
        CHARLIST *cl;
        s32 idx;
        s32 *pp;
        CHRSLOT *a;
        CHRSLOT *b;
        CHRSLOT *slot;

        pv->unk0 = 0;
        pv->count = 0;
        pv->data = 0;
        code = *msg->c;
        t0 = lbl_1_bss_2C;
        cl = t0;
        idx = thisP->slot;
        pp = fn_1_5820(&cl->slots, idx);
        a = *(CHRSLOT **)pp;
        b = a;
        slot = b;
        thisP->cnt = 0x78;
        if (code == 1) {
            fn_1_C474(slot);
        } else if (code == -1) {
            MDLOBJ *o = (MDLOBJ *)thisP->obj54;
            MDLOBJ *o2 = o;
            s32 *pos;
            s32 idx2;
            s32 *pq;
            CHRSLOT *c;
            CHRSLOT *c1;
            CHRSLOT *d;
            WINMSG m;
            WINOBJ *w;

            fn_1_2F34(o2, 1);
            v.count = 0;
            pos = v.data + v.count;
            fn_1_1518(&v, pos, 1, &lbl_1_data_2C0);
            w = (WINOBJ *)thisP->view;
            fn_1_5898(&w->vec, &v);
            idx2 = thisP->slot;
            pq = fn_1_5820(&cl->slots, idx2);
            c = *(CHRSLOT **)pq;
            c1 = c;
            d = c1;
            m.mode = 0;
            m.val10 = 1;
            m.pad = lbl_1_rodata_1F0[GwPlayerConf[d->slot].padNo];
            m.frames = 300;
            m.mes0 = 0;
            m.mes1 = lbl_1_data_27C;
            fn_1_AD40((WINOBJ *)thisP->view, &m);
            fn_1_C4F4(slot);
        }
        {
            SELOBJ *so0;
            SELOBJ *so1;
            SELOBJ *so;

            fn_1_C574(slot);
            so0 = lbl_1_bss_8;
            so1 = so0;
            so = so1;
            fn_1_988C(so);
            thisP->state = 5;
        }
        if (v.data != 0) {
            s32 *dd = v.data;

            __dl__FPv(dd);
        }
    }
}

/* Game state step: calls fn_1_38E0 on the light set; on message 2 (and a ready slot) runs fn_1_A3A0 and arms the next state. */
void fn_1_573C(GAMESTATE *thisP, EVMSG *msg)
{
    s32 code = *msg->c;
    LIGHTSET *ls = (LIGHTSET *)thisP->obj58;

    fn_1_38E0(ls);
    if (code == 2) {
        void *o = thisP->ctrls;

        fn_1_A3A0(o);
        thisP->cnt = 300;
        thisP->state = 6;
    }
}

extern f32 lbl_1_rodata_320;
extern f32 lbl_1_rodata_324;
extern f32 lbl_1_rodata_328;
extern f32 lbl_1_rodata_32C;
extern f32 lbl_1_rodata_330;
extern f32 lbl_1_rodata_334;
extern f32 lbl_1_rodata_338;
extern f32 lbl_1_rodata_318;
extern f32 lbl_1_rodata_31C;
extern f32 lbl_1_rodata_33C;
extern f32 lbl_1_rodata_340;
extern f32 lbl_1_rodata_344;
extern f32 lbl_1_rodata_348;

/* Effect object: random position, rotation, direction, spin and speed, then shown (once). */
void fn_1_9DEC(EFFOBJ *e)
{
    if (e->flag44 != 1) {
        f64 px;
        f64 py;
        f64 pz;
        f64 rx;
        f64 ry;
        f64 rz;
        f64 db;
        f64 da;
        f64 sc;
        f64 sb;
        f64 sa;

        pz = fn_1_24034(lbl_1_rodata_320, lbl_1_rodata_324);
        py = fn_1_24034(lbl_1_rodata_328, lbl_1_rodata_32C);
        px = fn_1_24034(lbl_1_rodata_320, lbl_1_rodata_324);
        e->f[0] = px;
        e->f[1] = py;
        e->f[2] = pz;
        rz = fn_1_23F78(360);
        ry = fn_1_23F78(360);
        rx = fn_1_23F78(360);
        e->f[3] = rx;
        e->f[4] = ry;
        e->f[5] = rz;
        da = fn_1_24034(lbl_1_rodata_330, lbl_1_rodata_334);
        db = fn_1_24034(lbl_1_rodata_330, lbl_1_rodata_334);
        e->f[6] = db;
        e->f[7] = lbl_1_rodata_338;
        e->f[8] = da;
        sa = fn_1_24034(lbl_1_rodata_33C, lbl_1_rodata_340);
        sb = fn_1_24034(lbl_1_rodata_33C, lbl_1_rodata_340);
        sc = fn_1_24034(lbl_1_rodata_33C, lbl_1_rodata_340);
        e->f[9] = sc;
        e->f[10] = sb;
        e->f[11] = sa;
        PSVECNormalize((Vec *)&e->f[6], (Vec *)&e->f[6]);
        e->f48 = fn_1_24034(lbl_1_rodata_344, lbl_1_rodata_348);
        e->flag44 = 1;
        fn_1_1F9A0(&e->model, (Vec *)&e->f[0]);
        fn_1_1FA30(&e->model, (Vec *)&e->f[3]);
        fn_1_1F8B8(&e->model, 1);
    }
}

/* Same for all 0x50 effect objects of the holder array. */
void fn_1_A3A0(CTRLHOLDER *thisP)
{
    s32 i;

    for (i = 0; i < 0x50; i++) {
        EFFOBJ *e0 = (EFFOBJ *)thisP[i].ctrl;
        EFFOBJ *e = e0;

    if (e->flag44 != 1) {
            f64 px;
            f64 py;
            f64 pz;
            f64 rx;
            f64 ry;
            f64 rz;
            f64 db;
            f64 da;
            f64 sc;
            f64 sb;
            f64 sa;

            pz = fn_1_24034(lbl_1_rodata_320, lbl_1_rodata_324);
            py = fn_1_24034(lbl_1_rodata_328, lbl_1_rodata_32C);
            px = fn_1_24034(lbl_1_rodata_320, lbl_1_rodata_324);
            e->f[0] = px;
            e->f[1] = py;
            e->f[2] = pz;
            rz = fn_1_23F78(360);
            ry = fn_1_23F78(360);
            rx = fn_1_23F78(360);
            e->f[3] = rx;
            e->f[4] = ry;
            e->f[5] = rz;
            da = fn_1_24034(lbl_1_rodata_330, lbl_1_rodata_334);
            db = fn_1_24034(lbl_1_rodata_330, lbl_1_rodata_334);
            e->f[6] = db;
            e->f[7] = lbl_1_rodata_338;
            e->f[8] = da;
            sa = fn_1_24034(lbl_1_rodata_33C, lbl_1_rodata_340);
            sb = fn_1_24034(lbl_1_rodata_33C, lbl_1_rodata_340);
            sc = fn_1_24034(lbl_1_rodata_33C, lbl_1_rodata_340);
            e->f[9] = sc;
            e->f[10] = sb;
            e->f[11] = sa;
            PSVECNormalize((Vec *)&e->f[6], (Vec *)&e->f[6]);
            e->f48 = fn_1_24034(lbl_1_rodata_344, lbl_1_rodata_348);
            e->flag44 = 1;
            fn_1_1F9A0(&e->model, (Vec *)&e->f[0]);
            fn_1_1FA30(&e->model, (Vec *)&e->f[3]);
            fn_1_1F8B8(&e->model, 1);
        }
    }
}

/* Holder of a new'd model wrapper. */
typedef struct ModelHolder_s {
    /* 0x0 */ MODELREF *model;
} MODELHOLDER;

/* Model holder dtor: releases the model, deletes the wrapper, then itself. */
void *fn_1_91AC(MODELHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        MODELREF *m = thisP->model;

        if (m != 0) {
            if (m != 0) {
                fn_1_1F838(m, -1);
            }
            __dl__FPv(m);
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Effect object ctor (engine object type 7): model from dataNum, all fields zero, layer 6, hidden. */
EFFOBJ *fn_1_9A3C(EFFOBJ *thisP, s32 num)
{
    fn_1_1B810(&thisP->base, 7);
    fn_1_1F3D4(&thisP->model, num);
    thisP->base.vtbl = lbl_1_data_628;
    thisP->flag44 = 0;
    thisP->f[0] = lbl_1_rodata_30C;
    thisP->f[1] = lbl_1_rodata_30C;
    thisP->f[2] = lbl_1_rodata_30C;
    thisP->f[3] = lbl_1_rodata_30C;
    thisP->f[4] = lbl_1_rodata_30C;
    thisP->f[5] = lbl_1_rodata_30C;
    thisP->f[6] = lbl_1_rodata_30C;
    thisP->f[7] = lbl_1_rodata_30C;
    thisP->f[8] = lbl_1_rodata_30C;
    thisP->f[9] = lbl_1_rodata_30C;
    thisP->f[10] = lbl_1_rodata_30C;
    thisP->f[11] = lbl_1_rodata_30C;
    thisP->f48 = lbl_1_rodata_30C;
    fn_1_1FC14(&thisP->model, 6);
    fn_1_1F880(&thisP->model, 1);
    return thisP;
}

/* Effect object dtor. */
EFFOBJ *fn_1_9B80(EFFOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_628;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1F838(&thisP->model, -1);
            }
        }
        fn_1_1B8EC(&thisP->base, 0);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Effect object update: moves along its direction, spins, wraps the angles, hides below the floor. */
void fn_1_9C08(EFFOBJ *e)
{
    if (e->flag44 != 0) {
        Vec tmp;
        f32 speed = e->f48;

        PSVECScale((Vec *)&e->f[6], &tmp, speed);
        PSVECAdd((Vec *)&e->f[0], &tmp, (Vec *)&e->f[0]);
        PSVECAdd((Vec *)&e->f[3], (Vec *)&e->f[9], (Vec *)&e->f[3]);
        if (e->f[3] > lbl_1_rodata_318) {
            e->f[3] = e->f[3] - lbl_1_rodata_318;
        }
        if (e->f[3] < lbl_1_rodata_31C) {
            e->f[3] = e->f[3] + lbl_1_rodata_318;
        }
        if (e->f[4] > lbl_1_rodata_318) {
            e->f[4] = e->f[4] - lbl_1_rodata_318;
        }
        if (e->f[4] < lbl_1_rodata_31C) {
            e->f[4] = e->f[4] + lbl_1_rodata_318;
        }
        if (e->f[5] > lbl_1_rodata_318) {
            e->f[5] = e->f[5] - lbl_1_rodata_318;
        }
        if (e->f[5] < lbl_1_rodata_31C) {
            e->f[5] = e->f[5] + lbl_1_rodata_318;
        }
        if (e->f[1] <= lbl_1_rodata_30C) {
            fn_1_1F880(&e->model, 1);
            e->flag44 = 0;
        } else {
            fn_1_1F9A0(&e->model, (Vec *)&e->f[0]);
            fn_1_1FA30(&e->model, (Vec *)&e->f[3]);
        }
    }
}

/* Calls the delegate at +4 on the object at +0x10. */
void fn_1_5D78(void *this0, s32 a1)
{
    register void *thisP = this0;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, thisP, 0x4
        bl fn_1_11348
        nop
    }
}

/* alias bodies below */
void fn_1_7060(void *this0, s32 a1)
{
    register void *thisP = this0;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, thisP, 0x4
        bl fn_1_11348
        nop
    }
}

void fn_1_9460(void *this0, s32 a1)
{
    register void *thisP = this0;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, thisP, 0x4
        bl fn_1_11348
        nop
    }
}

void fn_1_A928(void *this0, s32 a1)
{
    register void *thisP = this0;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, thisP, 0x4
        bl fn_1_11348
        nop
    }
}

/* Array dtor holder: deletes the held holder array via fn_1_A33C, then itself. */
void *fn_1_5B1C(void **thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_A33C((CTRLHOLDER *)*thisP, 1);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

extern Vec lbl_1_data_384;

/* Memory card object dtor (vtable 39C): closes the card, frees the context vector, registries, model. */
MCOBJ *fn_1_63D4(MCOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_39C;
        HuMCClose();
        if (&thisP->ctx != 0) {
            if (&thisP->ctx != 0) {
                if (&thisP->ctx != 0) {
                    u16 *const *p = &thisP->ctx.data;

                    if (*p != 0) {
                        u16 **q = &thisP->ctx.data;
                        u16 *d = *q;

                        __dl__FPv(d);
                    }
                }
            }
        }
        fn_1_1ABD4(&thisP->regB, -1);
        fn_1_1ABD4(&thisP->regA, -1);
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_1F838(&thisP->model, -1);
            }
        }
        fn_1_1B8EC(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_C = 0;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Memory card callback (first context): same test as fn_1_659C, then posts event 1 / 2 with payload 1. */
void fn_1_64EC(MCCTX *ctx)
{
    if (ctx->a == 0 && ctx->b != 0) {
        if (((HuMCProbe(0) == 0 || HuMCProbe(1) == 0) && HuMCButtonGet() != 0) || HuMCButtonGet() == 0) {
            if (ctx->p[0] == 0) {
                s32 payload = 1;

                fn_1_16438(1, 2, &payload, lbl_1_rodata_288);
                HuMCResponseGet();
            }
        }
    }
}

/* Memory card object message handler: registers fn_1_64EC for the first context and shows the card window item. */
void fn_1_66D4(MCOBJ *thisP, EVMSG *msg)
{
    s32 code = *msg->c;
    CHARLIST *t0 = lbl_1_bss_2C;
    CHARLIST *t1 = t0;
    CHARLIST *list = t1;
    s32 *pp;
    CHRSLOT *a;
    CHRSLOT *slot;
    s32 grp;
    Vec t;

    thisP->flag2C = 0;
    HuMCResponseGet();
    if (list->flag2[code] == 0) {
        u16 **dpp = &thisP->ctx.data;
        s16 *pc = (s16 *)*dpp;
        s16 *pc2 = pc;

        HuMCContextCallbackSet(*pc2, (MCResponseCallback)fn_1_64EC);
    }
    pp = fn_1_5820(&list->slots, code);
    a = *(CHRSLOT **)pp;
    slot = a;
    grp = GwPlayerConf[slot->slot].padNo;
    HuMCSessionSet((s16)grp);
    HuMCSelWinItemSet(0x2D0002, 1, (s16)grp);
    t = lbl_1_data_384;
    thisP->v40 = t;
}

/* Engine object with a model holder at +0x1C. */
typedef struct HolderObj_s {
    /* 0x00 */ ENGOBJ base;
    /* 0x10 */ s16 anim[6];
    /* 0x1C */ MODELHOLDER mh;
} HOLDEROBJ;

extern void *lbl_1_data_5C0[];
extern void *lbl_1_data_5B0[];

/* Dtor: releases the held model, then the engine base. */
HOLDEROBJ *fn_1_7810(HOLDEROBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_5C0;
        if (&thisP->mh != 0) {
            MODELREF *m = thisP->mh.model;

            if (m != 0) {
                if (m != 0) {
                    fn_1_1F838(m, -1);
                }
                __dl__FPv(m);
            }
        }
        fn_1_1B8EC(&thisP->base, 0);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Score display dtor (vtable 5B0, singleton bss_0). */
ROOT0 *fn_1_849C(ROOT0 *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_5B0;
        fn_1_1ABD4(&thisP->regB, -1);
        fn_1_1ABD4(&thisP->regA, -1);
        if (&thisP->mdl != 0) {
            MODELREF *m = thisP->mdl;

            if (m != 0) {
                if (m != 0) {
                    fn_1_1F838(m, -1);
                }
                __dl__FPv(m);
            }
        }
        __destroy_arr(thisP->pl, fn_1_9228, 4, 4);
        if (&thisP->r1 != 0) {
            register ROOT1 *p = thisP->r1;

            if (p != 0) {
                asm {
                    mr r3, p
                    li r4, 1
                    lwz r12, 8(r3)
                    lwz r12, 8(r12)
                    mtctr r12
                    bctrl
                    mr p, r3
                }
            }
        }
        fn_1_1B8EC((ENGOBJ *)thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_0 = NULL;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

extern void *lbl_1_data_638[];

/* Selection object dtor (vtable 638, singleton bss_8). */
SELOBJ *fn_1_96D8(SELOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_638;
        fn_1_1ABD4(&thisP->reg, -1);
        fn_1_1B8EC(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_8 = NULL;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

extern PTMF lbl_1_data_5A4;
extern s32 lbl_1_rodata_2A0[];
extern s32 lbl_1_rodata_2F8[];
extern f32 lbl_1_rodata_300;
extern f32 lbl_1_rodata_304;
extern f32 lbl_1_rodata_308;
extern f32 lbl_1_rodata_30C;

/* Selection object: first call after a start (flag14) stops the motion, restarts it and the sound effect. */
void fn_1_9940(SELOBJ *thisP)
{
    if (thisP->flag14 != 0) {
        f32 t;

        thisP->flag14 = 0;
        thisP->flag15 = 0;
        t = Hu3DMotionTimeGet(thisP->mdl0);
        Hu3DModelAttrReset(thisP->mdl0, 0x40000002);
        Hu3DModelAttrSet(thisP->mdl0, 0x40000004);
        Hu3DMotionTimeSet(thisP->mdl0, t);
        HuAudFXStop(thisP->val18);
        thisP->val20 = HuAudFXPlay(lbl_1_rodata_2F8[0]);
    }
}

/* Score display step: when the counter is running, has reached 180 and the stop sound is not done, posts event 4 and arms the selection object. */
void fn_1_8758(ROOT0 *thisP)
{
    ROOT1 *t0 = thisP->r1;
    ROOT1 *t1 = t0;
    u8 act0 = t1->active;
    u8 act = act0;

    if (act != 0) {
        ROOT1 *t2 = thisP->r1;
        ROOT1 *t3 = t2;
        s32 v0 = t3->val;
        s32 v = v0;

        if (v >= 180 && thisP->flag38 == 0) {
            SELOBJ *s0;
            SELOBJ *s1;
            SELOBJ *s;

            if (thisP->snd != -1) {
                HuAudFXStop(thisP->snd);
            }
            thisP->snd = -1;
            fn_1_166FC(1, 4, lbl_1_rodata_2E0);
            s0 = lbl_1_bss_8;
            s1 = s0;
            s = s1;
            fn_1_9940(s);
            thisP->flag38 = 1;
        }
    }
}

/* Score display start: installs the state delegate data_5A4, starts the counting sound, activates the counter. */
void fn_1_8BEC(ROOT0 *thisP)
{
    PTMF tmp = lbl_1_data_5A4;
    ROOT1 *a;
    ROOT1 *b;

    thisP->cb = tmp;
    thisP->snd = HuAudFXPlay(lbl_1_rodata_2A0[0]);
    thisP->flag38 = 0;
    a = thisP->r1;
    b = a;
    b->active = 1;
}

/* Score display stop: deactivates the counter, stops the sound. */
void fn_1_8C88(ROOT0 *thisP)
{
    ROOT1 *a = thisP->r1;
    ROOT1 *b = a;

    b->active = 0;
    if (thisP->snd != -1) {
        HuAudFXStop(thisP->snd);
    }
    thisP->snd = -1;
    thisP->flag38 = 1;
}

extern char *lbl_1_data_440[10];
extern char *lbl_1_data_4E0[][6];
extern char *lbl_1_data_558[];
extern PTMF lbl_1_data_568;
extern PTMF lbl_1_data_574;
extern PTMF lbl_1_data_580;
extern PTMF lbl_1_data_58C;
extern PTMF lbl_1_data_598;

typedef struct V4_s {
    Vec v[4];
} V4;

extern V4 lbl_1_rodata_2B0;

#define R0_HOOK(reg, srcpm, key) \
    { \
        PTMF a = srcpm; \
        PTMF b = a; \
        PTMF c = b; \
        PTMF *pc = &c; \
        DELEGATE dg; \
        DELEGATE *p0; \
        DELEGATE *p1; \
        DELEGATE *p2; \
        dg.pm = c; \
        p0 = &dg; \
        dg.self = thisP; \
        p1 = &dg; \
        p2 = &dg; \
        fn_1_93B0(reg, p2, key); \
    }

/* Score display constructor (engine object type 3, singleton bss_0): counter (ROOT1), result model, four player icons, hooks. */
ROOT0 *fn_1_7AF0(ROOT0 *thisP)
{
    ROOT1 *r1;
    ROOT1 *volatile old1;
    ROOT1 *volatile rv;
    MODELREF *volatile mt;
    MODELREF *mm;
    MODELREF *volatile oldm;
    CHARLIST *cl0;
    CHARLIST *cl1;
    CHARLIST *cl;
    V4 tbl;
    s32 i;
    s32 j;
    s32 k;

    lbl_1_bss_0 = thisP;
    fn_1_1B810((ENGOBJ *)thisP, 3);
    thisP->vtbl = lbl_1_data_5B0;
    thisP->f10 = 0;
    thisP->f18 = 0;
    thisP->r1 = NULL;
    __construct_array(thisP->pl, fn_1_92A4, fn_1_9228, 4, 4);
    thisP->mdl = NULL;
    thisP->flag38 = 0;
    thisP->snd = -1;
    fn_1_1AB40(&thisP->regA, 0);
    fn_1_1AB40(&thisP->regB, 1);
    R0_HOOK(&thisP->regA, lbl_1_data_568, 2)
    R0_HOOK(&thisP->regA, lbl_1_data_574, 3)
    R0_HOOK(&thisP->regB, lbl_1_data_580, 1)
    R0_HOOK(&thisP->regB, lbl_1_data_58C, 2)
    r1 = __nw__FUl(0x34);
    if (r1 != 0) {
        ROOT1 *c = r1;
        VIEW *volatile v0;
        VIEW *volatile v1;
        VIEW *volatile v;
        void *volatile file;
        MODELREF *volatile ma;
        MODELREF *volatile m1;
        MODELREF *volatile m2;
        s16 volatile ida;
        s16 volatile id1;
        s16 volatile id;

        fn_1_1B810((ENGOBJ *)c, 4);
        c->vtbl = lbl_1_data_5D0;
        c->val = 0;
        c->val14 = 0;
        c->val18 = 0;
        c->active = 0;
        v0 = (VIEW *)lbl_1_bss_18[0];
        v1 = v0;
        v = v1;
        file = HuDataSelHeapReadNum(0x5F0006, 0x10000000, 2);
        ma = v->bg;
        m1 = ma;
        m2 = m1;
        ida = m2->id;
        id1 = ida;
        id = id1;
        for (i = 0; i < 10; i++) {
            c->bank[i] = Hu3DAnimCreate(file, id, lbl_1_data_440[i]);
        }
        for (j = 0; j < 4; j++) {
            Hu3DAnimBankSet(c->bank[j], 10);
        }
        Hu3DAnimBankSet(c->id2E, 13);
        Hu3DAnimBankSet(c->id26, 12);
        Hu3DAnimBankSet(c->id28, 10);
        Hu3DAnimBankSet(c->id2A, 10);
        Hu3DAnimBankSet(c->id2C, 10);
        Hu3DAnimBankSet(c->id30, 16);
        rv = c;
        r1 = rv;
    }
    old1 = r1;
    if (thisP->r1 != old1) {
        ROOT1 *volatile o = thisP->r1;

        if (o != 0) {
            o = ((ROOT1 * (*)(ROOT1 *, s32)) o->vtbl[2])(o, 1);
        }
        thisP->r1 = old1;
    }
    mm = __nw__FUl(2);
    if (mm != 0) {
        mm = fn_1_1F3D4(mm, 0x5F0009);
    }
    oldm = mm;
    if (thisP->mdl != oldm) {
        MODELREF *o = thisP->mdl;

        if (o != 0) {
            if (o != 0) {
                fn_1_1F838(o, -1);
            }
            __dl__FPv(o);
        }
        thisP->mdl = oldm;
    }
    mt = thisP->mdl;
    fn_1_1FC14(mt, 2);
    mt = thisP->mdl;
    fn_1_20400((s16 *)mt);
    mt = thisP->mdl;
    fn_1_1F880(mt, 0x40000002);
    cl0 = lbl_1_bss_2C;
    cl1 = cl0;
    cl = cl1;
    tbl = lbl_1_rodata_2B0;
    for (k = 0; k < 4; k++) {
        s32 *volatile pp = fn_1_5820(&cl->slots, k);
        CHRSLOT *volatile a = *(CHRSLOT **)pp;
        CHRSLOT *volatile slot = a;
        s16 t = slot->charNo;
        s16 bank = t;
        HOLDEROBJ *n = __nw__FUl(0x20);

        if (n != 0) {
            HOLDEROBJ *h = n;
            MODELREF *volatile mr0 = thisP->mdl;
            MODELREF *volatile mr1 = mr0;
            s16 mdl = mr1->id;
            Vec p0 = tbl.v[k];
            VIEW *volatile v0;
            VIEW *volatile v1;
            VIEW *volatile v2;
            void *volatile file;
            void *volatile file2;
            s16 volatile anim;
            Vec p;
            MODELREF *nm;
            MODELREF *nm2;
            MODELREF *old;

            fn_1_1B810((ENGOBJ *)h, 4);
            h->base.vtbl = lbl_1_data_5C0;
            h->mh.model = NULL;
            v0 = (VIEW *)lbl_1_bss_18[0];
            v1 = v0;
            v2 = v1;
            file = HuDataSelHeapReadNum(0x5F0006, 0x10000000, 2);
            for (j = 0; j < 6; j++) {
                h->anim[j] = Hu3DAnimCreate(file, mdl, lbl_1_data_4E0[k][j]);
            }
            file2 = HuDataSelHeapReadNum(0x5F000A, 0x10000000, 2);
            anim = Hu3DAnimCreate(file2, mdl, lbl_1_data_558[k]);
            Hu3DAnimBankSet(anim, bank);
            for (j = 0; j < 4; j++) {
                Hu3DAnimBankSet(h->anim[j], 10);
            }
            Hu3DAnimBankSet(h->anim[4], 0x11);
            Hu3DAnimBankSet(h->anim[5], 0x10);
            p = p0;
            nm = __nw__FUl(2);
            if (nm != 0) {
                nm = fn_1_1F3D4(nm, 0x5F000E);
            }
            nm2 = nm;
            if (h->mh.model != nm2) {
                old = h->mh.model;
                if (old != 0) {
                    if (old != 0) {
                        fn_1_1F838(old, -1);
                    }
                    __dl__FPv(old);
                }
                h->mh.model = nm2;
            }
            fn_1_1FC14(h->mh.model, 2);
            fn_1_1F9A0(h->mh.model, &p);
            fn_1_1F880(h->mh.model, 0x40000002);
            n = h;
        }
        if ((HOLDEROBJ *)thisP->pl[k] != n) {
            HOLDEROBJ *volatile o = (HOLDEROBJ *)thisP->pl[k];

            if (o != 0) {
                o = ((HOLDEROBJ * (*)(HOLDEROBJ *, s32)) o->base.vtbl[2])(o, 1);
            }
            thisP->pl[k] = (PLAYERMDL *)n;
        }
    }
    for (k = 0; k < 4; k++) {
        thisP->done[k] = 0;
    }
    thisP->cb = lbl_1_data_598;
    return thisP;
}

/* Selection object message: starts the second motion from its start time. */
void fn_1_99E0(SELOBJ *thisP, EVMSG *msg)
{
    s32 code = *msg->c;

    thisP->flag16 = 1;
    Hu3DMotionTimeSet(thisP->mdl1, lbl_1_rodata_304);
}

/* Selection object update: runs the delegate, plays the sound at frame 15 and loops the second motion. */
void fn_1_9760(register SELOBJ *thisP)
{
    if (fn_1_11274(&thisP->pm)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x24
            bl fn_1_11348
            nop
        }
    }
    if (thisP->flag14 != 0) {
        s32 t = (s32)Hu3DMotionTimeGet(thisP->mdl0);

        if (t >= 15 && thisP->flag1C == 0) {
            thisP->val18 = HuAudFXPlay(lbl_1_rodata_2F8[1]);
            thisP->flag1C = 1;
        }
        if (t >= 48) {
            thisP->flag15 = 1;
        }
    }
    if (thisP->flag16 != 0) {
        if (Hu3DMotionTimeGet(thisP->mdl1) >= lbl_1_rodata_300) {
            Hu3DMotionTimeSet(thisP->mdl1, lbl_1_rodata_304);
        }
    } else if (Hu3DMotionTimeGet(thisP->mdl1) >= lbl_1_rodata_308) {
        Hu3DMotionTimeSet(thisP->mdl1, lbl_1_rodata_30C);
    }
}

/* Score display update: runs the delegate, then steps the counter value toward the target and shows its digits. */
void fn_1_85C0(register ROOT0 *thisP)
{
    ROOT1 *r1;
    u8 done;
    u8 res;
    s32 n0;
    s32 digit[4];
    s32 div;
    volatile s32 n;
    s32 i;
    s32 j;

    if (fn_1_11274(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x50
            bl fn_1_11348
            nop
        }
    }
    r1 = thisP->r1;
    done = 0;
    if (r1->active == 0) {
        res = done;
    } else {
        if (r1->val14 <= r1->val18) {
            if (r1->val++ >= r1->val18) {
                done = 1;
            }
        } else {
            if (--r1->val <= r1->val18) {
                done = 1;
            }
        }
        n0 = r1->val * 100 / 60;
        n = n0;
        div = 1000;
        for (i = 0; i < 4; i++) {
            digit[i] = n / div;
            n = n - div * digit[i];
            div = div / 10;
        }
        for (j = 0; j < 4; j++) {
            Hu3DAnimBankSet(r1->bank[j], digit[j]);
        }
        res = done;
    }
    if (res != 0) {
        ROOT1 *t = thisP->r1;
        ROOT1 *u = t;

        u->active = 0;
    }
}

extern PTMF lbl_1_data_664;
extern PTMF lbl_1_data_688;
extern f64 lbl_1_rodata_2A8;

/* Counter reset: marks it inactive and clears the digits. */
void fn_1_73BC(ROOT1 *thisP)
{
    thisP->active = 0;
    fn_1_73F4(thisP);
}

/* Model object: plays the motion window [a, b] of its model. */
void fn_1_7A38(HOLDEROBJ *thisP, s32 a0, s32 b0)
{
    s32 a = a0;
    s32 b = b0;
    MODELREF *t = thisP->mh.model;
    MODELREF *m = t;
    s16 id = (s16)(s32)m->id;
    s16 id2 = id;

    Hu3DMotionStartEndSet(id2, a, b);
    t = thisP->mh.model;
    fn_1_1F8B8(t, 0x40000002);
}

/* Window close: clears the window, closes it (modes 0 and 2), resets the state delegate to data_688. */
void fn_1_AF3C(WINOBJ *thisP)
{
    PTMF tmp;

    HuWinHomeClear(thisP->win);
    thisP->vec.count = 0;
    if (thisP->mode == 0 || thisP->mode == 2) {
        HuWinExClose(thisP->win);
    }
    thisP->flag8 = 0;
    HuWinDispOff(thisP->win);
    tmp = lbl_1_data_688;
    thisP->cb = tmp;
}

/* Window tick: counts down val4 and, once the mode's wait is over, closes the window. */
void fn_1_AC1C(WINOBJ *thisP)
{
    PTMF tmp;

    thisP->val4 = thisP->val4 - 1;
    switch (thisP->val10) {
        case 0:
            if ((s16)HuWinStatGet(thisP->win) == 0) {
                break;
            }
            if (thisP->val4 <= 0) {
                break;
            }
            return;
        case 1:
            if (thisP->val4 <= 0) {
                break;
            }
            return;
        case 2:
            if (thisP->flag14 == 0 && thisP->val4 > 0) {
                return;
            }
            break;
    }
    thisP->flag14 = 0;
    if (thisP->mode == 0 || thisP->mode == 2) {
        fn_1_AF3C(thisP);
    } else {
        thisP->flag8 = 0;
        HuWinHomeClear(thisP->win);
        thisP->vec.count = 0;
        tmp = lbl_1_data_664;
        thisP->cb = tmp;
    }
}

extern void *lbl_1_data_5D0[];
extern char *lbl_1_data_440[10];
extern char *lbl_1_data_4E0[][6];
extern char *lbl_1_data_558[];

/* Counter display ctor (engine object type 4): creates the ten digit / sign animations of the view model. */
ROOT1 *fn_1_70F8(ROOT1 *thisP)
{
    VIEW *v;
    VIEW *v0;
    VIEW *v1;
    void *file;
    MODELREF *ma;
    MODELREF *m1;
    s16 ida;
    s16 id1;
    s16 id;
    s32 i;
    s32 j;

    fn_1_1B810((ENGOBJ *)thisP, 4);
    thisP->vtbl = lbl_1_data_5D0;
    thisP->val = 0;
    thisP->val14 = 0;
    thisP->val18 = 0;
    thisP->active = 0;
    v0 = (VIEW *)lbl_1_bss_18[0];
    v1 = v0;
    v = v1;
    file = HuDataSelHeapReadNum(0x5F0006, 0x10000000, 2);
    ma = v->bg;
    m1 = ma;
    ida = (s16)(s32)m1->id;
    id1 = ida;
    id = id1;
    for (i = 0; i < 10; i++) {
        *(s16 *)((u8 *)thisP + 0x1E + i * 2) = Hu3DAnimCreate(file, id, lbl_1_data_440[i]);
    }
    for (j = 0; j < 4; j++) {
        Hu3DAnimBankSet(thisP->bank[j], 10);
    }
    Hu3DAnimBankSet(thisP->id2E, 13);
    Hu3DAnimBankSet(thisP->id26, 12);
    Hu3DAnimBankSet(thisP->id28, 10);
    Hu3DAnimBankSet(thisP->id2A, 10);
    Hu3DAnimBankSet(thisP->id2C, 10);
    Hu3DAnimBankSet(thisP->id30, 16);
    return thisP;
}

/* Counter display: sets the start / end values and shows the time (seconds) in the tens / ones digits. */
void fn_1_72BC(ROOT1 *thisP, s32 *p14, s32 *pframes, s32 *p18)
{
    s32 secs;
    struct {
        s32 secs;
        s32 tens;
        s32 ones;
    } t;

    thisP->val14 = *p14;
    thisP->val18 = *p18;
    secs = *pframes / 60;
    t.secs = secs;
    t.tens = t.secs / 10;
    t.ones = t.secs - t.tens * 10;
    if (t.tens == 1) {
        Hu3DAnimBankSet(thisP->id26, 11);
    } else {
        Hu3DAnimBankSet(thisP->id26, 12);
    }
    Hu3DAnimBankSet(thisP->id28, t.ones);
    Hu3DAnimBankSet(thisP->id2A, 0);
    Hu3DAnimBankSet(thisP->id2C, 0);
    Hu3DAnimBankSet(thisP->id30, 13);
}

/* Counter display step: moves the value one unit toward the target; returns 1 when reached. */
u8 fn_1_74A0(ROOT1 *thisP)
{
    u8 done = 0;
    s32 n0;
    s32 digit[4];
    s32 div;
    volatile s32 n;
    s32 i;
    s32 j;

    if (thisP->active == 0) {
        return done;
    }
    if (thisP->val14 <= thisP->val18) {
        if (thisP->val++ >= thisP->val18) {
            done = 1;
        }
    } else {
        if (--thisP->val <= thisP->val18) {
            done = 1;
        }
    }
    n0 = thisP->val * 100 / 60;
    n = n0;
    div = 1000;
    for (i = 0; i < 4; i++) {
        digit[i] = n / div;
        n = n - div * digit[i];
        div = div / 10;
    }
    for (j = 0; j < 4; j++) {
        Hu3DAnimBankSet(thisP->bank[j], digit[j]);
    }
    return done;
}

/* Player icon ctor (engine object type 4, vtable 5C0): ten digit / sign animations plus the icon model at the position. */
HOLDEROBJ *fn_1_75F4(HOLDEROBJ *thisP, s32 idx, s16 bank, s16 mdl, Vec *pos)
{
    VIEW *v0;
    VIEW *v1;
    void *file;
    void *file2;
    s16 anim;
    s32 i;
    s32 j;
    Vec p;
    MODELREF *nm;
    MODELREF *nm2;
    MODELREF *old;

    fn_1_1B810((ENGOBJ *)thisP, 4);
    thisP->base.vtbl = lbl_1_data_5C0;
    thisP->mh.model = NULL;
    v0 = (VIEW *)lbl_1_bss_18[0];
    v1 = v0;
    file = HuDataSelHeapReadNum(0x5F0006, 0x10000000, 2);
    for (i = 0; i < 6; i++) {
        thisP->anim[i] = Hu3DAnimCreate(file, mdl, lbl_1_data_4E0[idx][i]);
    }
    file2 = HuDataSelHeapReadNum(0x5F000A, 0x10000000, 2);
    anim = Hu3DAnimCreate(file2, mdl, lbl_1_data_558[idx]);
    Hu3DAnimBankSet(anim, bank);
    for (j = 0; j < 4; j++) {
        Hu3DAnimBankSet(thisP->anim[j], 10);
    }
    Hu3DAnimBankSet(thisP->anim[4], 0x11);
    Hu3DAnimBankSet(thisP->anim[5], 0x10);
    p = *pos;
    nm = __nw__FUl(2);
    if (nm != 0) {
        nm = fn_1_1F3D4(nm, 0x5F000E);
    }
    nm2 = nm;
    if (thisP->mh.model != nm2) {
        old = thisP->mh.model;
        if (old != 0) {
            if (old != 0) {
                fn_1_1F838(old, -1);
            }
            __dl__FPv(old);
        }
        thisP->mh.model = nm2;
    }
    fn_1_1FC14(thisP->mh.model, 2);
    fn_1_1F9A0(thisP->mh.model, &p);
    fn_1_1F880(thisP->mh.model, 0x40000002);
    return thisP;
}

/* Player icon: shows the signed value v (digits, sign), or blanks the digits when flag is set. */
void fn_1_78B4(HOLDEROBJ *thisP, s32 v, u8 flag)
{
    volatile s32 n;
    s32 div;
    s32 digit[4];
    s32 i;
    s32 j;
    s32 k;
    f64 a;

    if (flag == 0) {
        a = __fabs((f64)v);
        n = (s32)a;
        div = 1000;
        for (i = 0; i < 4; i++) {
            digit[i] = n / div;
            n = n - div * digit[i];
            div = div / 10;
        }
        for (j = 0; j < 4; j++) {
            Hu3DAnimBankSet(thisP->anim[j], digit[j]);
        }
        Hu3DAnimBankSet(thisP->anim[5], 13);
        if (v > 0) {
            Hu3DAnimBankSet(thisP->anim[4], 14);
        } else if (v < 0) {
            Hu3DAnimBankSet(thisP->anim[4], 15);
        }
    } else {
        for (k = 0; k < 4; k++) {
            Hu3DAnimBankSet(thisP->anim[k], 15);
        }
    }
}

/* ===== Job r1p7 ===== */

/* Creates the controller for a player slot: COM = state object (fn_1_3F0), human = plain base (fn_1_E4). */
void *fn_1_B224(CHRSLOT *owner, s32 idx)
{
    if (GwPlayerConf[idx].iscom != 0) {
        void *p;

        owner->flag61 = 1;
        p = __nw__FUl(0x44);
        if (p != 0) {
            p = fn_1_3F0(p, (PLAYERREF *)owner, GwPlayerConf[idx].dif);
        }
        return p;
    } else {
        void *p = __nw__FUl(0x24);

        if (p != 0) {
            p = fn_1_E4(p, (PLAYERREF *)owner);
        }
        return p;
    }
}

/* for_each over the motion cache: fn(id, entry->mot). */
void fn_1_14CBC(MOTENT *it, MOTENT *last, KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/* vector<MOTENT> dtor shape: clear, free the buffer, free the object. */
MOTVEC *fn_1_1536C(MOTVEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_153F8((VECENTVEC *)v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            __dl__FPv(d);
        }
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and the model. */
CHAR *fn_1_14438(CHAR *c, s16 del)
{
    if (c != 0) {
        s16 id;
        KILLFN f;
        KILLFN *pf;
        KILLFN *pf2;
        KILLFN *pf3;
        KILLFN *pf4;
        KILLFN g;
        KILLFN *pg;
        MOTENT **pe;
        MOTENT **pb;
        MOTENT *first;
        MOTENT *last;
        void (*volatile kill)(s16, s32);

        kill = (void (*)(s16, s32))CharMotionKill;
        id = (s16)c->id;
        f.fn = kill;
        pf = &f;
        pf2 = pf;
        f.id = (s16)id;
        pf3 = &f;
        pf4 = &f;
        g = *pf4;
        pg = &g;
        pe = (MOTENT **)&c->motions.data;
        last = *pe + c->motions.count;
        pb = (MOTENT **)&c->motions.data;
        first = *pb;
        fn_1_14CBC(first, last, pg);
        CharMotionDataClose((s16)c->id);
        if (&c->motions != 0) {
            if (&c->motions != 0) {
                fn_1_1536C(&c->motions, 0);
            }
        }
        if (c != 0) {
            if (c != 0) {
                fn_1_1F838((MODELREF *)c, -1);
            }
        }
        if (del > 0) {
            __dl__FPv(c);
        }
    }
    return c;
}

CHAROBJ *fn_1_22FD8(CHAROBJ *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_14438(&thisP->chr, 0);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Player slot object dtor. */
CHRSLOT *fn_1_B7A4(CHRSLOT *thisP, s16 del)
{
    BASEOBJ *c;

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_7E4;
        fn_1_1ABD4(&thisP->reg, -1);
        if (&thisP->ctrl != 0) {
            c = thisP->ctrl;
            if (c != 0) {
                c = ((BASEOBJ * (*)(BASEOBJ *, s32))((void **)c->vtbl)[2])(c, 1);
            }
        }
        fn_1_22FD8((CHAROBJ *)&thisP->player, 0);
        fn_1_1B8EC((ENGOBJ *)thisP, 0);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Resets the controller input block and refreshes it through vslot 3. */
void fn_1_6C(CTRLIN *thisP)
{
    thisP->f4 = lbl_1_rodata_18;
    thisP->f8 = lbl_1_rodata_18;
    thisP->n10 = 0;
    thisP->fC = lbl_1_rodata_18;
    ((void (*)(CTRLIN *, f32 *))thisP->vtbl[3])(thisP, &thisP->f4);
}

/* Slot update: refresh the controller input, run the state delegate, sync the model. */
void fn_1_B8EC(register CHRSLOT *thisP)
{
    CTRLIN *c2;
    CTRLIN *c;

    c = (CTRLIN *)thisP->ctrl;
    c2 = c;
    fn_1_6C(c2);
    if (fn_1_11274(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x70
            bl fn_1_11348
            nop
        }
    }
    fn_1_1FAC0((MODELREF *)&thisP->chr, thisP->val50);
    fn_1_1F9A0((MODELREF *)&thisP->chr, &thisP->pos);
}

extern f32 lbl_1_rodata_3E4;
extern char *lbl_1_data_7D4[4];
extern PTMF lbl_1_data_718;

/* Current time of the background model motion. */
f32 fn_1_C810(MODELREF **h)
{
    MODELREF *m0 = *h;
    MODELREF *m1 = m0;
    s16 ida = (s16)(s32)m1->id;
    s16 idb = ida;

    return Hu3DMotionTimeGet(idb);
}

/* Reads position and rotation of the background model object slot idx (rot.y is raised); returns the motion end flag. */
u8 fn_1_C85C(MODELREF **h, s32 idx, Vec *pos, Vec *rot)
{
    MODELREF *m0 = *h;
    MODELREF *m1 = m0;
    s16 ida = (s16)(s32)m1->id;
    s16 idb = ida;
    s16 id = idb;
    f32 *o = (f32 *)Hu3DModelObjPtrGet(id, lbl_1_data_7D4[idx]);

    if (o != 0) {
        pos->x = o[0x10];
        pos->y = o[0x11];
        pos->z = o[0x12];
        rot->x = o[0x13];
        rot->y = o[0x14];
        rot->z = o[0x15];
        rot->y = rot->y + lbl_1_rodata_3E4;
    }
    return Hu3DMotionEndCheck(id) != 0;
}

/* Slot state: follows the background model object while the motion is before val54, then idles in motion 0xB00001. */
void fn_1_B970(CHRSLOT *thisP)
{
    Vec pos;
    Vec rot;
    PTMF tmp;
    MODELREF **h0 = lbl_1_bss_10;
    MODELREF **h1 = h0;
    MODELREF **h = h1;

    if (fn_1_C810(h) < (f32)thisP->val54) {
        fn_1_C85C(h, thisP->slot, &pos, &rot);
        rot.x = rot.z = lbl_1_rodata_3C4;
        Hu3DModelPosSetV((s16)thisP->model, &pos);
        Hu3DModelRotSetV((s16)thisP->model, &rot);
        thisP->pos.x = pos.x;
        thisP->pos.y = pos.y;
        thisP->pos.z = pos.z;
        thisP->val50 = rot.y;
    } else {
        thisP->vec44.x = thisP->pos.x;
        thisP->vec44.y = thisP->pos.y;
        thisP->vec44.z = thisP->pos.z;
        tmp = lbl_1_data_718;
        thisP->cb = tmp;
        if (thisP->curMot != 0xB00001) {
            fn_1_147A8(&thisP->chr, 0xB00001, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0x40000001);
            thisP->curMot = 0xB00001;
        }
    }
}

/* Turns *cur toward *tgt (degrees, wrapped to (-180, 180]) by at most *rate scaled by the angular distance; 1 = reached. */
#pragma dont_inline off
extern f32 lbl_1_rodata_400;
extern f32 lbl_1_rodata_404;
extern f32 lbl_1_rodata_408;
s32 fn_1_C994(f32 *cur, f32 *tgt, f32 *rate)
{
    f32 t;
    f32 ad;
    f32 k;
    f32 step;
    s32 dir;

    *cur = fmod(*cur, 360.0);
    if (*cur > lbl_1_rodata_400) {
        *cur = *cur - lbl_1_rodata_404;
    } else if (*cur <= lbl_1_rodata_408) {
        *cur = *cur + lbl_1_rodata_404;
    }
    t = fmod(*tgt, 360.0);
    if (t > lbl_1_rodata_400) {
        t = t - lbl_1_rodata_404;
    } else if (t <= lbl_1_rodata_408) {
        t = t + lbl_1_rodata_404;
    }
    if (*cur == t) {
        return 1;
    }
    ad = fabs(*cur - t);
    dir = 1;
    if (*cur < t) {
        dir *= -1;
    }
    if (ad > lbl_1_rodata_400) {
        dir *= -1;
    }
    k = 0.0f;
    if (ad > lbl_1_rodata_400) {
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
#pragma dont_inline on

extern Vec lbl_1_rodata_388;
extern f32 lbl_1_rodata_3D8;
extern f32 lbl_1_rodata_3DC;
extern f32 lbl_1_rodata_3E0;
extern f32 lbl_1_data_730;
extern f32 lbl_1_data_734;
extern f32 lbl_1_data_738;
extern f32 lbl_1_data_754;
extern f32 lbl_1_data_758;
extern f32 lbl_1_data_768;
extern PTMF lbl_1_data_724;
extern PTMF lbl_1_data_73C;
extern PTMF lbl_1_data_748;
extern PTMF lbl_1_data_75C;
extern PTMF lbl_1_data_76C;
extern PTMF lbl_1_data_778;
extern PTMF lbl_1_data_784;
extern PTMF lbl_1_data_790;

/* Slot state: walks toward the point (0, 0, -100); on arrival installs data_724. */
void fn_1_BB04(CHRSLOT *thisP)
{
    Mtx m;
    Vec diff;
    Vec v;
    PTMF tmp;
    f32 yaw;
    f32 dist;

    PSVECSubtract(&lbl_1_rodata_388, &thisP->pos, &diff);
    dist = PSVECMag(&diff);
    if (dist <= lbl_1_rodata_3D8) {
        thisP->pos.x = lbl_1_rodata_388.x;
        thisP->pos.y = lbl_1_rodata_388.y;
        thisP->pos.z = lbl_1_rodata_388.z;
        tmp = lbl_1_data_724;
        thisP->cb = tmp;
    } else {
        yaw = fn_1_C93C(&diff);
        fn_1_C994(&thisP->val50, &yaw, &lbl_1_data_730);
        v.x = lbl_1_rodata_3C4;
        v.y = lbl_1_rodata_3C4;
        v.z = lbl_1_rodata_3DC;
        PSMTXRotRad(m, 'y', lbl_1_rodata_3E0 * thisP->val50);
        PSMTXMultVec(m, &v, &v);
        PSVECAdd(&thisP->pos, &v, &thisP->pos);
    }
}

/* Slot state: turns to face data_734; when done stops and idles in motion 0xB00000. */
void fn_1_BC70(CHRSLOT *thisP)
{
    PTMF tmp;

    if ((u8)fn_1_C994(&thisP->val50, &lbl_1_data_734, &lbl_1_data_738)) {
        thisP->flag58 = 0;
        tmp = lbl_1_data_73C;
        thisP->cb = tmp;
        if (thisP->curMot != 0xB00000) {
            fn_1_147A8(&thisP->chr, 0xB00000, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0x40000001);
            thisP->curMot = 0xB00000;
        }
    }
}

/* Slot state: walks toward vec44; on arrival snaps to it and installs data_748. */
void fn_1_BD40(CHRSLOT *thisP)
{
    Mtx m;
    Vec diff;
    Vec v;
    PTMF tmp;
    f32 yaw;
    f32 dist;

    PSVECSubtract(&thisP->vec44, &thisP->pos, &diff);
    dist = PSVECMag(&diff);
    if (dist <= lbl_1_rodata_3D8) {
        thisP->pos.x = thisP->vec44.x;
        thisP->pos.y = thisP->vec44.y;
        thisP->pos.z = thisP->vec44.z;
        tmp = lbl_1_data_748;
        thisP->cb = tmp;
    } else {
        yaw = fn_1_C93C(&diff);
        fn_1_C994(&thisP->val50, &yaw, &lbl_1_data_754);
        v.x = lbl_1_rodata_3C4;
        v.y = lbl_1_rodata_3C4;
        v.z = lbl_1_rodata_3DC;
        PSMTXRotRad(m, 'y', lbl_1_rodata_3E0 * thisP->val50);
        PSMTXMultVec(m, &v, &v);
        PSVECAdd(&thisP->pos, &v, &thisP->pos);
    }
}

/* Slot state: turns to face vec44; when done installs data_75C. */
void fn_1_BE90(CHRSLOT *thisP)
{
    Vec diff;
    PTMF tmp;
    f32 yaw;

    PSVECSubtract(&thisP->vec44, &thisP->pos, &diff);
    yaw = fn_1_C93C(&diff);
    if ((u8)fn_1_C994(&thisP->val50, &yaw, &lbl_1_data_758)) {
        tmp = lbl_1_data_75C;
        thisP->cb = tmp;
    }
}

/* Slot state: turns to face the camera; when done stops and idles in motion 0xB00000. */
void fn_1_BF2C(CHRSLOT *thisP)
{
    Vec target;
    Vec diff;
    Vec camPos;
    PTMF tmp;
    f32 yaw;
    CAMOBJ *cam;
    CAMOBJ *c0;
    CAMOBJ *c1;

    c0 = (CAMOBJ *)lbl_1_bss_34;
    c1 = c0;
    cam = c1;

    fn_1_3EE0(&camPos, cam);
    target.x = camPos.x;
    target.y = camPos.y;
    target.z = camPos.z;
    PSVECSubtract(&target, &thisP->pos, &diff);
    yaw = fn_1_C93C(&diff);
    if ((u8)fn_1_C994(&thisP->val50, &yaw, &lbl_1_data_768)) {
        thisP->flag58 = 0;
        tmp = lbl_1_data_76C;
        thisP->cb = tmp;
        if (thisP->curMot != 0xB00000) {
            fn_1_147A8(&thisP->chr, 0xB00000, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0x40000001);
            thisP->curMot = 0xB00000;
        }
    }
}

/* Slot state: when the end-check of motion 0xAA007B / 0xB0001E fires, installs data_778 and idles in 0xB00000. */
void fn_1_C064(CHRSLOT *thisP)
{
    PTMF tmp;
    BASEOBJ *volatile d;
    BASEOBJ *c = thisP->ctrl;

    d = c;

    if (thisP->curMot == 0xAA007B || thisP->curMot == 0xB0001E) {
        if (CharMotionEndCheck((s16)thisP->charNo)) {
            tmp = lbl_1_data_778;
            thisP->cb = tmp;
            if (thisP->curMot != 0xB00000) {
                fn_1_147A8(&thisP->chr, 0xB00000, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0x40000001);
                thisP->curMot = 0xB00000;
            }
        }
    }
}

/* Slot state: plays motion 0xB00002 and installs data_784. */
void fn_1_C14C(CHRSLOT *thisP)
{
    PTMF tmp;

    if (thisP->curMot != 0xB00002) {
        fn_1_147A8(&thisP->chr, 0xB00002, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0x40000001);
        thisP->curMot = 0xB00002;
    }
    tmp = lbl_1_data_784;
    thisP->cb = tmp;
}

/* Installs data_790. */
void fn_1_C1F8(CHRSLOT *thisP)
{
    PTMF tmp = lbl_1_data_790;

    thisP->cb = tmp;
}

/* Result event: winners get motion 0xB00006 and are added to the shell winner list, the rest play 0xB00007. */
void fn_1_C23C(CHRSLOT *thisP)
{
    if (thisP->flag60 != 0) {
        if (thisP->curMot != 0xB00006) {
            fn_1_147A8(&thisP->chr, 0xB00006, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0);
            thisP->curMot = 0xB00006;
        }
        GameShell_WinnerAdd(thisP->slot);
    } else {
        if (thisP->curMot != 0xB00007) {
            fn_1_147A8(&thisP->chr, 0xB00007, lbl_1_rodata_3CC, lbl_1_rodata_3C4, 0);
            thisP->curMot = 0xB00007;
        }
    }
}

extern SNDVIEW lbl_1_data_808[16];
extern SNDRANGE lbl_1_data_8C8;
extern f64 lbl_1_rodata_410;

/* Controller holder dtor (virtual delete of the controller). */
CTRLHOLDER *fn_1_CCE0(CTRLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        register BASEOBJ *c = (BASEOBJ *)thisP->ctrl;

        if (c != 0) {
            asm {
                mr r3, c
                li r4, 1
                lwz r12, 0(r3)
                lwz r12, 8(r12)
                mtctr r12
                bctrl
                mr c, r3
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Singleton release: clears bss_10. */
void *fn_1_CD5C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* dtor (vtable 7F4, then AC). */
void *fn_1_CE68(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_7F4;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_AC;
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Calls the delegate at +4 on the object at +0x10. */
void fn_1_CED4(void *this0, s32 a1)
{
    register void *thisP = this0;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, thisP, 0x4
        bl fn_1_11348
        nop
    }
}

/* Static ctor: frame constants bss_50 / 54 / 58. */
void fn_1_CF20(void)
{
    lbl_1_bss_50 = MulSixty(2);
    lbl_1_bss_54 = (s32)FrameScale(lbl_1_rodata_410);
    lbl_1_bss_58[0] = (s32)FrameScale(lbl_1_rodata_410);
}

#pragma dont_inline off
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_CFA0(u16 mask)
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

/* First sound view whose bit is set in mask. */
SNDVIEW *fn_1_D004(u16 mask)
{
    s32 i;
    SNDVIEW *v;

    v = lbl_1_data_808;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_808;
}
#pragma dont_inline on

/* Sets the distance range table (data_8C8). */
void fn_1_D3F0(s32 lo, s32 hi, f32 far, f32 near)
{
    SNDRANGE *r = &lbl_1_data_8C8;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

#pragma dont_inline off
/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_D068(Vec *pos, Vec *out, HU3D_CAMERA *cam, SNDVIEW *view)
{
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

/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_D1BC(f32 dist)
{
    SNDRANGE *r = &lbl_1_data_8C8;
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
s16 fn_1_D2B0(f32 *x, s32 *range)
{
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

/* Sets the view entries of every camera bit in mask. */
void fn_1_D420(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    SNDVIEW *v;
    s32 i;

    v = lbl_1_data_808;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */
void fn_1_D480(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_D420(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_D420(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_D420(1, 0x30, 0x40, 0.59999996f);
        fn_1_D420(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_D420(5, 0x30, 0x40, 1.2f);
        fn_1_D420(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_D420(1, 0x30, 0x38, 0.29999998f);
        fn_1_D420(2, 0x38, 0x40, 0.29999998f);
        fn_1_D420(4, 0x40, 0x48, 0.29999998f);
        fn_1_D420(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_D8A8(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_CFA0(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_D1BC(PSVECMag(&d));
}

f32 Snd_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, SNDVIEW *view)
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

/* Pan of a sound at a position. */
s16 fn_1_DA2C(u16 mask, Vec *pos)
{
    SNDVIEW *view = fn_1_D004(mask);
    HU3D_CAMERA *cam = fn_1_CFA0(mask);
    Vec out;

    Snd_Proj(pos, &out, cam, view);
    return fn_1_D2B0(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_DCC4(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_D004(mask);
    dist = Snd_Proj(pos, &out, fn_1_CFA0(mask), view);
    *vol = (s16)fn_1_D1BC(dist);
    {
        s16 p = fn_1_D2B0(&out.x, (s32 *)view);

        *pan = p;
    }
}

/* Plays a sound panned for a position. */
void fn_1_E0A4(u16 mask, s32 id, Vec *pos)
{
    SNDVIEW *view;
    SNDVIEW *v;
    Vec out;
    s16 pan;

    v = fn_1_D004(mask);
    view = v;
    Snd_Proj(pos, &out, fn_1_CFA0(mask), view);
    pan = fn_1_D2B0(&out.x, (s32 *)view);
    HuAudFXPlayPan(id, pan);
}

/* Plays a sound panned for a position after a delay. */
void fn_1_E364(u16 mask, s32 id, Vec *pos, u16 delay)
{
    SNDVIEW *view;
    SNDVIEW *v;
    Vec out;
    s16 pan;

    v = fn_1_D004(mask);
    view = v;
    Snd_Proj(pos, &out, fn_1_CFA0(mask), view);
    pan = fn_1_D2B0(&out.x, (s32 *)view);
    HuAudFXPlayDelayPan(id, pan, delay);
}
#pragma dont_inline on

/* ===== Job r1p8 ===== */
#pragma dont_inline off

/* Volume and pan of a sound at a position, played. */
void fn_1_E62C(u16 mask, s32 id, Vec *pos)
{
    SNDVIEW *view;
    SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 vol;
    s32 pan;

    v = fn_1_D004(mask);
    view = v;
    dist = Snd_Proj(pos, &out, fn_1_CFA0(mask), view);
    vol = fn_1_D1BC(dist);
    pan = fn_1_D2B0(&out.x, (s32 *)view);
    HuAudFXPlayVolPan(id, vol, pan);
}

void fn_1_EA24(u16 mask, s32 id, Vec *pos, u16 delay)
{
    SNDVIEW *view;
    SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 vol;
    s32 pan;

    v = fn_1_D004(mask);
    view = v;
    dist = Snd_Proj(pos, &out, fn_1_CFA0(mask), view);
    vol = fn_1_D1BC(dist);
    pan = fn_1_D2B0(&out.x, (s32 *)view);
    HuAudFXPlayDelayVolPan(id, vol, pan, delay);
}

/* Pans a playing sound for a position; returns the pan. */
s16 fn_1_EE24(u16 mask, s32 id, Vec *pos)
{
    SNDVIEW *view;
    SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;

    v = fn_1_D004(mask);
    view = v;
    dist = Snd_Proj(pos, &out, fn_1_CFA0(mask), view);
    pan = fn_1_D2B0(&out.x, (s32 *)view);
    HuAudFXPanning(id, pan);
    return pan;
}

/* Pans a character voice for a position. */
void fn_1_F0F4(u16 mask, s32 charNo, Vec *pos)
{
    SNDVIEW *view;
    SNDVIEW *v;
    Vec out;
    s16 pan;

    v = fn_1_D004(mask);
    view = v;
    Snd_Proj(pos, &out, fn_1_CFA0(mask), view);
    pan = fn_1_D2B0(&out.x, (s32 *)view);
    CharModelVoicePanSet(charNo, pan);
}

/* Sets the volume of a playing sound for a position; returns 1 on failure. */
s32 fn_1_F3B4(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_CFA0(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_D1BC(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_F554(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_CFA0(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_D1BC(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Pan and volume of a character voice at a position. */
void fn_1_F6EC(u16 mask, s32 charNo, Vec *pos)
{
    SNDVIEW *view;
    SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;
    s16 vol;
    HU3D_CAMERA *cam;
    HU3D_CAMERA *c;
    Vec d;

    v = fn_1_D004(mask);
    view = v;
    dist = Snd_Proj(pos, &out, fn_1_CFA0(mask), view);
    pan = fn_1_D2B0(&out.x, (s32 *)view);
    CharModelVoicePanSet(charNo, pan);
    cam = fn_1_CFA0(mask);
    c = cam;
    PSVECSubtract(&c->pos, pos, &d);
    vol = fn_1_D1BC(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

#pragma dont_inline on
s32 fn_1_FB38(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

/* ---- Sprite cache: map<s32, ANIMDATA *> at bss_60 ---- */

/* map ctor */
void fn_1_1091C(TREE *m, u8 *cmp, u8 *alloc)
{
    TREENODE **pr;
    TREENODE **pb;

    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    pr = &m->root;
    pb = &m->begin;
    *pb = (TREENODE *)pr;
}

/* Creates the cache map on first use. */
void fn_1_FB70(void)
{
    TREE *m = lbl_1_bss_60;

    if (m == 0) {
        TREE *n = __nw__FUl(0x10);
        u8 alloc;
        u8 cmp;

        if (n != 0) {
            TREE *self = n;
            TREE *base;
            TREE *res;

            lbl_1_bss_60 = self;
            base = self;
            fn_1_1091C(base, &cmp, &alloc);
            res = self;
            n = res;
        }
    }
}

void fn_1_FDD0(void)
{
    TREE *m = lbl_1_bss_60;

    if (m == 0) {
        TREE *n = __nw__FUl(0x10);
        u8 alloc;
        u8 cmp;

        if (n != 0) {
            TREE *self = n;
            TREE *base;
            TREE *res;

            lbl_1_bss_60 = self;
            base = self;
            fn_1_1091C(base, &cmp, &alloc);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
static TREENODE **SprRoot(TREE *m)
{
    return &m->root;
}

TREE *fn_1_FBF0(TREE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            TREENODE **p = SprRoot(m);

            if (*p != 0) {
                TREENODE **q = SprRoot(m);

                fn_1_104B0(m, *q);
            }
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}
#pragma dont_inline on

#pragma dont_inline off
void fn_1_FC74(void)
{
    TREE *t = lbl_1_bss_60;
    TREE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                TREENODE **p = SprRoot(m);

                if (*p != 0) {
                    TREENODE **q = SprRoot(m);

                    fn_1_104B0(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_60 = NULL;
        }
        __dl__FPv(m);
    }
}

void fn_1_FE50(void)
{
    TREE *t = lbl_1_bss_60;
    TREE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                TREENODE **p = SprRoot(m);

                if (*p != 0) {
                    TREENODE **q = SprRoot(m);

                    fn_1_104B0(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_60 = NULL;
        }
        __dl__FPv(m);
    }
}

static TREEPAIR *SprDeref(TREEITER *it)
{
    return &it->node->pair;
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_FD10(s32 id)
{
    TREE *a = lbl_1_bss_60;
    TREE *b = a;
    TREE *m = b;
    TREEITER cur;
    TREEITER it;
    TREEITER end;
    ANIMDATA *anim;

    fn_1_103A4(&it.node, m, &id);
    cur = it;
    {
        TREENODE **er = SprRoot(m);

        end.node = (TREENODE *)er;
    }
    if (cur.node != end.node) {
        return (ANIMDATA *)SprDeref(&cur)->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, 2));
    {
        void **vp = &fn_1_1027C(m, &id)->val;

        *vp = anim;
    }
    HuSprAnimLock(anim);
    return anim;
}

/* Preloads a list of sprite data numbers. */
void fn_1_FEEC(s32 *ids, s32 count)
{
    s32 *end = ids + count;

    while (ids != end) {
        s32 k;
        TREEITER e;
        TREEITER it;
        TREEITER cur;
        TREE *a;
        TREE *b;
        TREE *m;
        TREE *m2;

        k = *ids++;
        a = lbl_1_bss_60;
        b = a;
        m = b;
        m2 = m;
        fn_1_103A4(&it.node, m2, &k);
        cur = it;
        {
            TREE *em = m;
            TREENODE **er = SprRoot(em);

            e.node = (TREENODE *)er;
        }
        if (cur.node != e.node) {
            TREEPAIR *pp = SprDeref(&cur);
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, 2));
            TREE *m3 = m;
            void **vp = &fn_1_1027C(m3, &k)->val;
            void **vp2 = vp;

            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_FFDC(s32 id)
{
    s32 k = id;
    TREE *a = lbl_1_bss_60;
    TREE *b = a;
    TREE *m = b;
    TREE *m2 = m;
    TREEITER cur;
    TREEITER it;
    TREEITER end;
    ANIMDATA *anim;
    ANIMDATA *ret;

    fn_1_103A4(&it.node, m2, &k);
    cur = it;
    {
        TREE *e = m;
        TREENODE **er = SprRoot(e);

        end.node = (TREENODE *)er;
    }
    if (cur.node != end.node) {
        ret = (ANIMDATA *)SprDeref(&cur)->val;
    } else {
        TREE *m3;

        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, 2));
        m3 = m;
        {
            void **vp = &fn_1_1027C(m3, &k)->val;
            void **vp2 = vp;

            *vp2 = anim;
        }
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */
void fn_1_100B8(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT)
{
    TREE *a;
    TREE *volatile b;
    TREE *m;
    TREE *m2;
    TREEITER cur;
    TREEITER it;
    TREEITER end;
    s32 k;
    ANIMDATA *anim;
    ANIMDATA *ret;
    s32 idx;
    s32 t;
    s32 idx2;

    k = id;
    a = lbl_1_bss_60;
    b = a;
    m = b;
    m2 = m;
    fn_1_103A4(&it.node, m2, &k);
    cur = it;
    {
        TREE *e = m;
        TREENODE **volatile er = &e->root;
        TREENODE **er2 = er;

        end.node = (TREENODE *)er2;
    }
    if (cur.node != end.node) {
        ret = (ANIMDATA *)SprDeref(&cur)->val;
    } else {
        TREE *m3;

        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, 2));
        m3 = m;
        {
            void **volatile vp = &fn_1_1027C(m3, &k)->val;
            void **vp2 = vp;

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

TREE *fn_1_10200(TREE *m, s16 del)
{
    if (m != 0) {
        TREENODE **p = SprRoot(m);

        if (*p != 0) {
            TREENODE **q = SprRoot(m);

            fn_1_104B0(m, *q);
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

/* std::less<int> with a spilled self (as the target compiled it). */
static u8 SprLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
TREEPAIR *fn_1_1027C(TREE *m, s32 *key)
{
    TREENODE *pred = NULL;
    TREENODE *parent = (TREENODE *)SprRoot(m);
    TREENODE **cr = SprRoot(m);
    TREENODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    TREEPAIR pair;

    while (cur != 0) {
        parent = cur;
        if (SprLess(&m->cmp, key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || SprLess(&m->cmp, &pred->pair.key, key) != 0) {
        void *volatile nul = NULL;
        TREEPAIR *pp;

        pair.key = *key;
        pair.val = nul;
        pp = &pair;
        return &fn_1_1095C(m, parent, left, upd, pp)->pair;
    }
    return &pred->pair;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
TREENODE **fn_1_103A4(TREENODE **out, TREE *m, s32 *key)
{
    TREENODE **cr = TRoot(m);
    TREENODE *cur = *cr;
    TREENODE *best = (TREENODE *)TRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (TREENODE *)&m->root || SprLess(&m->cmp, key, &best->pair.key) != 0) {
        TREEITER *p = TIterInit((TREEITER *)out, (TREENODE *)&m->root);
        TREEITER *q = p;
        TREENODE ***po = &out;

        return *po;
    } else {
        TREEITER *p = TIterInit((TREEITER *)out, best);
        TREEITER *q = p;
    }
}
#pragma dont_inline on

/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_104B0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_104B0(m, (c)->right); \
    } \
    fn_1_11120(fn_1_10918(m), &(c)->pair); \
    fn_1_110F8(fn_1_10910(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        TREENODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        TREENODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_10918(m); \
    fn_1_10910(m); \
    __dl__FPv(b);

#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        TREENODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        TREENODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_110F4(m); \
    fn_1_110F0(&m->root); \
    __dl__FPv(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_104B0(TREE *m, TREENODE *n)
{
    if (n->left != 0) {
        TREENODE *a = n->left;
        SPR_ERASE1(a)
    }
    if (n->right != 0) {
        TREENODE *a = n->right;
        SPR_ERASE1(a)
    }
    __dl__FPv(n);
}

extern char lbl_1_data_8D8[];
extern char lbl_1_data_8F3[];

/* Allocates a node under `parent`, links it and rebalances. */
TREENODE *fn_1_1095C(TREE *m, TREENODE *parent, u8 left, u8 upd, TREEPAIR *pair)
{
    TREENODE *n;
    TREENODE *n2;
    TREENODE *n3;
    TREE *base;
    s32 maxn = -1;

    u32 sz;

    base = m;
    sz = base->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_8D8);
        fn_800F6464();
    }
    {
        TREENODE **volatile unused = &m->root;
    }
    n = __nw__FUl(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_8F3);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        TREEPAIR *volatile dst = &n3->pair;
        TREEPAIR *d = dst;

        if (d != 0) {
            TREEPAIR *d2 = d;
            TREEPAIR *volatile t1;
            TREEPAIR *volatile t2;

            d2->key = pair->key;
            d2->val = pair->val;
            t1 = d2;
            t2 = t1;
            d = t2;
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
        TREE *m2 = m;
        s32 *sp = &m2->size;

        (*sp)++;
    }
    {
        TREENODE **volatile rp = &m->root;
        TREENODE **rp2 = rp;

        fn_1_10AC4(n3, *rp2);
    }
    if (upd != 0) {
        TREENODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* Cache holder release: clears the singleton. */
void *fn_1_11094(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_60 = NULL;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Allocates from the system or data heap depending on the build selector. */
void *fn_1_11124(s32 size)
{
    void *p;

    switch (lbl_1_rodata_4A0) {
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

/* PTMF inequality. */
#pragma optimization_level 4
s32 fn_1_112A4(s32 *a, s32 *b)
{
    if (a[0] != b[0] || a[1] != b[1] || a[2] != b[2]) {
        return 1;
    }
    return 0;
}
#pragma optimization_level reset

/* Member call thunks. */
asm void fn_1_112E0(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_end
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_end:
    mtctr r12
    bctr
}

asm void fn_1_11314(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_end
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_end:
    mtctr r12
    bctr
}

asm void fn_1_11370(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_end
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_end:
    mtctr r12
    bctr
}

/* PTMF copy with the this adjustment added: dst = {src.adj + base, src.vidx, src.fn}. */
s32 *fn_1_11398(s32 base, s32 *src, s32 *dst)
{
    dst[0] = src[0] + base;
    dst[1] = src[1];
    dst[2] = src[2];
    return dst;
}

/* ---- Camera look helpers (LOOK: pos, up, target) ---- */

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_11CAC(LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* Translates position and target by d. */
void fn_1_11E10(LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_118C8(LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_11CAC(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* Sets the camera pitch to an absolute angle (degrees). */
#pragma dont_inline off
void fn_1_1198C(LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_11CAC(look, &x, &y, &z);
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
void fn_1_11BE4(LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_11C50(LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_11CAC(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera to world matrix. */
void fn_1_11D54(LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* Moves the camera by v given in view space. */
void fn_1_11DA8(LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_11E10(look, &d);
}

/* Moves the camera to pos, dragging the target along. */
void fn_1_11EF8(LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_11F64(LOOK *look, Vec *a, Vec *b, f32 t)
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

void fn_1_1205C(CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_1209C(LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

#pragma dont_inline off
static Vec *VecDtor(Vec *x)
{
    return x;
}

/* vector<Vec> clear: destroys the elements back to front. */
void fn_1_13DC4(VEC3VEC *v)
{
    Vec *it;
    Vec *begin;
    Vec **pd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        VecDtor(it);
    }
    v->count = 0;
}
#pragma dont_inline on

/* ===== Job r1p9: camera solver, vector templates, small classes ===== */


extern char lbl_1_data_94D[]; /* "Memory allocation failure" */
extern char lbl_1_data_938[]; /* "vector length error\n" */
extern char lbl_1_data_967[]; /* "vector::insert length error\n" */
extern char lbl_1_data_984[]; /* "vector::reserve length error\n" */
extern f32 lbl_1_rodata_584;
extern f32 lbl_1_rodata_588;
extern f32 lbl_1_rodata_598;
extern f32 lbl_1_rodata_59C;
extern f32 lbl_1_rodata_5A0;
extern f32 lbl_1_rodata_5A4;
extern f32 lbl_1_rodata_5A8;
extern f32 lbl_1_rodata_5AC;
extern f32 lbl_1_rodata_5B0;
extern f32 lbl_1_rodata_5B8;
extern f32 lbl_1_rodata_5BC;
extern f32 lbl_1_rodata_600;
extern f32 lbl_1_rodata_678;
extern char lbl_1_data_15F4[]; /* "vector length error" */
extern char lbl_1_data_9A8[]; /* camera motion vtables */

#pragma dont_inline on
/* vector<Vec>::reserve(n). */
void fn_1_13BA0(GENVEC *v, u32 n)
{
    GENVEC tmp;
    GENVEC *volatile pv = v;
    Vec *nbuf;
    Vec *src;
    Vec *dst;

    if (n > (u32)pv->unk0) {
        if (n > 0x15555555) {
            fprintf(&__files[2], lbl_1_data_984);
            fn_800F6464();
        }
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        nbuf = __nw__FUl(n * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_94D);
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
            __dl__FPv(tmp.data);
        }
    }
}

/* vector<float>::reserve(n); the elements are moved as plain words. */
void fn_1_13478(GENVEC *v, u32 n)
{
    s32 *old;
    s32 *nbuf;
    s32 *src;
    s32 *dst;
    s32 *end;
    s32 *nb;

    if (n > (u32)v->unk0) {
        if (n > 0x3FFFFFFF) {
            fprintf(&__files[2], lbl_1_data_984);
            fn_800F6464();
        }
        old = v->data;
        nbuf = __nw__FUl(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_94D);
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
            __dl__FPv(old);
        }
        v->unk0 = n;
    }
}

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
void fn_1_135AC(GENVEC *v, Vec *pos, u32 n, Vec *val)
{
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
        fprintf(&__files[2], lbl_1_data_967);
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
        GENVEC tmp;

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
        nbuf = __nw__FUl(cap * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_94D);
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
            __dl__FPv(tmp.data);
        }
    }
}

/* Collects the sphere centers and radii into the solver and moves them into view space. */
struct M716IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
};
typedef struct M716Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M716SPHERE;
typedef struct M716IntVec_s M716INTVEC;
s32 fn_1_12678(SOLVE *s, LOOK *look, GENVEC *arr)
{
    f32 r;
    M716SPHERE **volatile ptmp;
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
    M716SPHERE *sp;
    M716SPHERE ***pd;
    M716SPHERE **pp;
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
    fn_1_13DC4((VEC3VEC *)(&s->a));
    s->b.count = 0;
    fn_1_13BA0(&s->a, cnt);
    fn_1_13478(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M716SPHERE ***)&arr->data;
        ptmp = (M716SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_584) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_135AC(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_1518((INTVEC *)((M716INTVEC *)&s->b), (s32 *)dstB, 1, (s32 *)&r);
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
static f32 Sv_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 Sv_Min2(f32 a, f32 b)
{
    return Sv_Min1(a, b);
}

static f32 Sv_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 Sv_Max2(f32 a, f32 b)
{
    return Sv_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
void fn_1_12840(SOLVE *s, void *b)
{
    VPORT *vp = b;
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

        m = Sv_Min2(cur, t);
        s->zmin = m;
    }
    s->aspect = vp->w / vp->h;
    s->tanHalf = (f32)tan(vp->fov / 2);
    s->halfW = s->aspect * (s->tanHalf * ((vp->w - (vp->mLeft + vp->mRight)) / vp->w));
    s->halfH = s->tanHalf * ((vp->h - (vp->mTop + vp->mBottom)) / vp->h);
}

/* Bounding box (in view space at the nearest depth) of all spheres. */
void fn_1_129E0(SOLVE *s)
{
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

        if (dz < lbl_1_rodata_584) {
            continue;
        }
        ex = s->halfW * dz + ((f32 *)s->b.data)[i];
        ey = s->halfH * dz + ((f32 *)s->b.data)[i];
        v = p->x - ex;
        cur = s->xmin;
        t1 = Sv_Min2(cur, v);
        t2 = t1;
        t3 = t2;
        s->xmin = t3;
        v = p->x + ex;
        cur = s->xmax;
        t1 = Sv_Max2(cur, v);
        t2 = t1;
        t3 = t2;
        s->xmax = t3;
        v = p->y + ey;
        cur = s->ymax;
        t1 = Sv_Max2(cur, v);
        t2 = t1;
        t3 = t2;
        s->ymax = t3;
        v = p->y - ey;
        cur = s->ymin;
        t1 = Sv_Min2(cur, v);
        t2 = t1;
        t3 = t2;
        s->ymin = t3;
    }
}

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_12CB8(SOLVE *s)
{
    f32 sx;
    f32 sy;
    f32 m;

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    sy = s->sy;
    sx = s->sx;
    m = Sv_Max2(sx, sy);
    s->result = m;
}

static f32 Sv_Clamp01(f32 x)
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
void fn_1_12D8C(SOLVE *s, void *b)
{
#define vp ((VPORT *)b)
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
        k = Sv_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = Sv_Clamp01(vp->biasX);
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
void fn_1_1309C(SOLVE *s, LOOK *look)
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

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_125E8(SOLVE *s, LOOK *look, void *b, GENVEC *arr)
{
    if (fn_1_12678(s, look, arr) > 0) {
        fn_1_12840(s, b);
        fn_1_129E0(s);
        fn_1_12CB8(s);
        fn_1_12D8C(s, b);
        fn_1_1309C(s, look);
    }
}

#pragma dont_inline off
void *fn_1_132C8(GENVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_13E20(v, 0);
        }
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

void *fn_1_13328(GENVEC *v, s16 del)
{
    if (v != 0) {
        fn_1_13E20(v, 0);
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
GENVEC *fn_1_13E20(GENVEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            --it;
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                __dl__FPv(d);
            }
        }
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

#pragma dont_inline on

/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_120D4(LOOK *look, void *b, GENVEC *list)
{
    SOLVE s;
    SOLVE *sp = &s;
    GENVEC *va = &sp->a;
    GENVEC *va2 = va;
    GENVEC *vb;
    GENVEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_125E8(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        __dl__FPv(d);
    }
    fn_1_13E20(&s.a, 0);
    return res;
}

SOLVE *fn_1_121A0(SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        __dl__FPv(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_13E20(&s->a, 0);
            }
        }
        if (del > 0) {
            __dl__FPv(s);
        }
    }
    return s;
}

extern void fn_1_13380(GENVEC *v, u32 n, s32 *valp);
/* Single target version of fn_1_120D4. */
struct M716Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
};
typedef struct M716Vec_s M716VEC;
typedef struct M716Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M716VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M716VEC b; /* f32[] sphere radii */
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
} M716SOLVE;
f32 fn_1_1238C(LOOK *look, void *b, void *target)
{
    M716SOLVE s;
    M716VEC list;
    M716VEC *lp = &list;
    M716VEC *lp2;
    M716SOLVE *sp;
    M716VEC *va;
    M716VEC *va2;
    M716VEC *vb;
    M716VEC *vb2;
    void *d2;
    void *d;
    f32 ret;
    f32 res2;
    f32 res;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_13380((GENVEC *)lp2, 1, (s32 *)&target);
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
    fn_1_125E8((SOLVE *)(&s), look, b, (GENVEC *)(&list));
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;
        __dl__FPv(d);
    }
    fn_1_13E20((GENVEC *)(&s.a), 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;
        __dl__FPv(d2);
    }
    return ret;
}

/* vector<T*>(n, value): n copies of *valp. */
void fn_1_13380(GENVEC *v, u32 n, s32 *valp)
{
    s32 *p;
    u32 k;
    s32 *it;

    if (n != 0) {
        if ((u32)n > 0x3FFFFFFF) {
            fprintf(&__files[2], lbl_1_data_938);
            fn_800F6464();
        }
        p = __nw__FUl(n * 4);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_94D);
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


#pragma dont_inline on
/* Vector buffer owners: free the buffer, then the object itself. */
INTVEC *fn_1_1226C(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    __dl__FPv(d);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_12300(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                __dl__FPv(d);
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_13164(VPORT *v)
{
    v->w = lbl_1_rodata_598;
    v->h = lbl_1_rodata_59C;
    v->mLeft = lbl_1_rodata_5A0;
    v->mRight = lbl_1_rodata_5A0;
    v->mTop = lbl_1_rodata_5A4;
    v->mBottom = lbl_1_rodata_5A4;
    v->fov = lbl_1_rodata_5A8;
    v->biasX = lbl_1_rodata_588;
    v->biasY = lbl_1_rodata_588;
}

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_131F8(VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_5AC * v->fov, near, far, v->w / v->h);
}

/* Reads the camera fov into the layout, converted to radians. */
void fn_1_13270(VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_5B0 * v->fov;
}

#pragma dont_inline off


#pragma dont_inline on
s32 fn_1_14128(CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

f32 fn_1_20940(MODELREF *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->id);
}

f32 fn_1_20854(MODELREF *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->id) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->id);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->id) - 1.0f;
    }
    return t;
}

u8 fn_1_20B84(MODELREF *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->id) < 0 && Hu3DMotionEndCheck((s16)thisP->id) != 0) {
        r = 1;
    }
    return r;
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_209DC(MODELREF *thisP, f32 speed, u8 inFrames)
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
    Hu3DMotionSpeedSet(thisP->id, sf);
    Hu3DMotionShiftSpeedSet(thisP->id, sf);
    for (i = 0; i < 4; i++) {
        if (Hu3DData[thisP->id].motIdCluster[i] >= 0) {
            Hu3DMotionClusterSpeedSet(thisP->id, i, sf);
        }
    }
}

void fn_1_13FEC(CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_1F838((MODELREF *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_1FC14((MODELREF *)thisP, 0);
    fn_1_209DC((MODELREF *)thisP, lbl_1_rodata_5B8, 1);
}

/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
CAMMOTION *fn_1_13EC4(CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1B810(&thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_9A8;
    thisP->base.vtbl = (void **)(lbl_1_data_9A8 + 8);
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_13FEC(thisP, bit);
    fn_1_1F880((MODELREF *)thisP, 0x40000002);
    return thisP;
}

CAMMOTION *fn_1_13F5C(CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_9A8;
        thisP->base.vtbl = (void **)(lbl_1_data_9A8 + 8);
        Hu3DMotionKill(thisP->motion);
        fn_1_1B8EC(&thisP->base, 0);
        if (thisP != 0) {
            fn_1_1F838((MODELREF *)thisP, -1);
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

void fn_1_14078(CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_14128(thisP)) {
        s16 m = (s16)(s32)thisP->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_140D4(CAMMOTION *thisP)
{
    if ((u8)fn_1_14128(thisP)) {
        s16 m = (s16)(s32)thisP->model;

        Hu3DCameraMotionOff(m);
    }
}

/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_1415C(CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_5BC;
    }
    return fn_1_20854((MODELREF *)thisP) / fn_1_20940((MODELREF *)thisP);
}

/* Releases the model once the motion is done. */
void fn_1_141D4(CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_20B84((MODELREF *)thisP)) {
        fn_1_1F838((MODELREF *)thisP, -1);
    }
}

MODELREF *fn_1_14244(MODELREF *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1F838((MODELREF *)thisP, -1);
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Default char wrapper: no model, no char id, empty motion cache. */
CHAR *fn_1_143E0(CHAR *c)
{
    CHAR *self = c;
    MOTVEC *m1;
    MOTVEC *m2;

    self->model = -1;
    c->id = -1;
    m1 = &c->motions;
    m2 = m1;
    m2->unk0 = 0;
    m2->count = 0;
    m2->data = NULL;
    return c;
}

void fn_1_1454C(CHAR *c, s16 del, s32 id)
{
    fn_1_1F838((MODELREF *)c, del);
    c->id = id;
}

/* Creates the char motion for key and caches it. */
void fn_1_14590(CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    MOTENT *pos;
    MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = (void **)&c->motions.data;
    pos = (MOTENT *)*pd + c->motions.count;
    fn_1_14D34(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
void fn_1_146D8(CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_14B28(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1F8B8((MODELREF *)c, resetBits);
        fn_1_1F880((MODELREF *)c, setBits);
    }
}

void fn_1_14898(CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_14B28(c, key), attr);
}

void fn_1_148D4(CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* Current motion time, or the shift time minus one frame while blending. */
f32 fn_1_14910(CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_600;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_1497C(CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_149B0(CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_149F4(CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

void fn_1_14A30(CHAR *c, u32 key)
{
    s16 model = (s16)(s32)c->model;

    Hu3DMotionOverlaySet(model, fn_1_14B28(c, key));
}

void fn_1_14A84(CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_14ACC(CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* Look copy. */
void fn_1_154C4(LOOK *dst, LOOK *src)
{
    LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

void fn_1_17640(EVMAP *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        EVNODE *r = (EVNODE *)&m->root;
        EVNODE **bp = &m->begin;

        *bp = r;
    }
}

/* vector<QENT> range construction: allocate and copy [first, last). */
void fn_1_19BBC(GENVEC *qv, QENT *first, QENT *last, u8 *a)
{
    PQ *q = (PQ *)qv;
    u32 n = last - first;
    QENT *buf;
    QENT *dst;
    s32 maxn = 0x0FFFFFFF;

    if ((u32)q->count > (u32)maxn) {
        fprintf(&__files[2], lbl_1_data_15F4);
        fn_800F6464();
    }
    if (n != 0) {
        buf = __nw__FUl(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_1609);
            fn_800F6464();
        }
        q->data = buf;
        q->cap = n;
        dst = q->data;
        for (; first != last; first++) {
            QENT *p = dst;

            if (p != 0) {
                QENT_COPY(p, first)
            }
            dst++;
            q->count++;
        }
    }
}


#pragma dont_inline on
/* priority_queue ctor from a vector: copy the elements, then make_heap. */
PQ *fn_1_1A558(PQ *v, u8 *cmp, GENVEC *src)
{
    GENVEC *self = (GENVEC *)v;
    GENVEC *self2 = self;
    GENVEC *src2 = src;
    u8 *pc1;
    u8 c1;
    QENT *last;
    QENT *first;
    QENT *mfirst;
    QENT *mlast;
    QENT **pd;
    u8 *pc2;
    u8 c2;

    u8 *pcmp;

    self2->unk0 = 0;
    self2->count = 0;
    self2->data = 0;
    pcmp = cmp;
    pc1 = &c1;
    pd = (QENT **)&src->data;
    last = *pd + src->count;
    pd = (QENT **)&src->data;
    first = *pd;
    fn_1_19BBC(self2, first, last, pc1);
    ((PQ *)v)->cmp = *pcmp;
    c2 = ((PQ *)v)->cmp;
    pc2 = &c2;
    pd = (QENT **)&v->data;
    mlast = *pd + v->count;
    pd = (QENT **)&v->data;
    mfirst = *pd;
    fn_1_1A888(mfirst, mlast, pc2);
    return v;
}

/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
EVHUB *fn_1_15524(EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    GENVEC vec;
    EVHUB *self = p;
    GENVEC *v1;
    GENVEC *v2;

    fn_1_17640(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1A558(&p->queue, &t2, &vec);
    fn_1_19AD4((PQ *)&vec, 0);
    lbl_1_bss_70 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_678;
    return p;
}

#pragma dont_inline off
void *fn_1_155DC(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_19AD4(p, 0);
            }
        }
        if (del > 0) {
            __dl__FPv(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* Vector buffer owners: free the buffer, then the object itself. */
INTVEC *fn_1_124C8(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    __dl__FPv(d);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_1255C(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                __dl__FPv(d);
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
void *fn_1_14328(MOTVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1536C(v, 0);
        }
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

void *fn_1_14388(MOTVEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1536C(v, 0);
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

#pragma dont_inline off
void *fn_1_15644(PQ *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_19AD4(v, 0);
        }
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

/* ===== Job r1p10: event hub / registry destructors, listener dispatch, model wrappers ===== */

#pragma dont_inline on
/* vector<QENT> holder dtor. */
PQ *fn_1_156A4(PQ *v, s16 del)
{
    if (v != 0) {
        fn_1_19AD4(v, 0);
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* map<s32, set> holder dtor. */
EVMAP *fn_1_156FC(EVMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            EVNODE **p = EvRoot(m);

            if (*p != 0) {
                EVNODE **q = EvRoot(m);

                fn_1_16D0C(m, *q);
            }
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

/* Event hub dtor: clears the singleton, frees the queue and the map. */
u8 *fn_1_15780(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_70 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_19AD4((PQ *)(p + 0x10), 0);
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

                    fn_1_16D0C((EVMAP *)p, (EVNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(p);
        }
    }
    return p;
}

/* map<s32, set>::value_type dtor (same as fn_1_159F8). */
EVPAIR *fn_1_15A8C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_17680((TREE *)&p->set, (TREENODE *)*q1);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(p);
        }
    }
    return p;
}

/* Calls fn(listener, f) for every listener of the set. */
void fn_1_15B20(EVMAP *m, void *f)
{
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;
    EVNODE **bp;
    EVNODE *b0;
    EVNODE *e0;
    EVNODE *e2;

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
        FNSET *s = &pr->set;

        fn_1_16AAC(s, (FUNCTOR **)&f);
        fn_1_16C54(&it);
    }
}

/* Posts an event with no payload pointer (same as fn_1_166FC, but the message is a parameter). */
void fn_1_16060(EVMSG *msg, f32 delay)
{
    EVHUB *volatile hubt = lbl_1_bss_70;
    EVHUB *hub = hubt;

    if (hub != 0) {
        if (delay > lbl_1_rodata_678) {
            f32 t = hub->time + delay;
            QENT ent;
            QENT *volatile qp;

            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_1A4C4(&hub->queue, qp);
        } else {
            EVMSG *mp = msg;

            {
                EVNODE *it;
                EVNODE *tmp;
                EVNODE *end;
                EVNODE *e0;

                fn_1_16B48(&tmp, &hub->map, &mp->key);
                it = tmp;
                e0 = (EVNODE *)&hub->map.root;
                end = e0;
                if (it != end && (it->pair.set.size != 0)) {
                    FNSET *set = &it->pair.set;
                    CALLER f;
                    CALLER g;
                    CALLER ret;
                    FNNODE *i;
                    FNNODE *i0;
                    FNNODE *last;

                    f.fn = (void *)fn_1_16020;
                    f.arg = mp;
                    g = f;
                    i0 = set->begin;
                    i = i0;
                    last = (FNNODE *)&set->root;
                    while (i != last) {
                        FNNODE **kp = &i;

                        g.fn(i->key, g.arg);
                        fn_1_16C54(kp);
                    }
                    ret = g;
                } else {
                    printf(lbl_1_data_15A8, mp->key);
                }
            }
        }
    }
}

/* Subtree free of the event map. Volatile locals reproduce the stack spills of the original at
 * some levels. */
#pragma dont_inline on
#define EV3(c) \
    if ((c)->left != 0) { \
        fn_1_16D0C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_16D0C(m, (c)->right); \
    } \
    fn_1_19934(fn_1_174E8(m), &(c)->pair); \
    fn_1_1990C(fn_1_174E0(m), (c), 1);

#define EV2(b, CV) \
    if ((b)->left != 0) { \
        EVNODE *CV c = (b)->left; \
        EV3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *CV c = (b)->right; \
        EV3(c) \
    } \
    fn_1_174E8(m); \
    fn_1_159F8(&(b)->pair, -1); \
    fn_1_174E0(m); \
    __dl__FPv(b);

#define EV1(a, CV) \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV2(b, CV) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV2(b, CV) \
    } \
    fn_1_198DC(m); \
    if (&(a)->pair != 0) { \
        fn_1_197D4((TREE *)&(a)->pair.set, -1); \
    } \
    fn_1_198D8(&m->root); \
    __dl__FPv(a);

#define SETP (&n->pair.set)
#define SET3(c) \
    if ((c)->left != 0) { \
        fn_1_17680((TREE *)SETP, (TREENODE *)(c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17680((TREE *)SETP, (TREENODE *)(c)->right); \
    } \
    fn_1_174DC(SETP); \
    fn_1_19908(SETP, &(c)->key); \
    fn_1_198E0(fn_1_174D4(SETP), (c), 1);

#define SET2(b) \
    if ((b)->left != 0) { \
        FNNODE *volatile c = (b)->left; \
        SET3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *volatile c = (b)->right; \
        SET3(c) \
    } \
    fn_1_174DC(SETP); \
    fn_1_174D4(SETP); \
    __dl__FPv(b);

#define SET1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        SET2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        SET2(b) \
    } \
    fn_1_198D0(SETP); \
    fn_1_198CC(&n->pair.set.root); \
    __dl__FPv(a);

void fn_1_16D0C(EVMAP *m, EVNODE *n)
{
    if (n->left != 0) {
        EVNODE *a = n->left;
        EV1(a, )
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EV1(a, volatile)
    }
    {
        EVMAP *volatile keep = m;
    }
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                
                FNNODE **volatile r1 = &n->pair.set.root;
                FNNODE **volatile r2 = r1;

                if (*r2 != 0) {
                    FNNODE **volatile r3 = (FNNODE **)fn_1_198D4(&n->pair.set.root);
                    FNNODE **volatile r4 = r3;
                    FNNODE *root = *r4;

                    SET1(root)
                }
            }
        }
    }
    __dl__FPv(n);
}
#pragma dont_inline reset

#pragma dont_inline off
/* map<s32, set> dtor (clears the tree). */
EVMAP *fn_1_169B4(EVMAP *m, s16 del)
{
    if (m != 0) {
        EVNODE **p = EvRoot(m);

        if (*p != 0) {
            EVNODE **q = EvRoot(m);

            fn_1_16D0C(m, *q);
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

#pragma dont_inline off
TREE *fn_1_16A30(TREE *m, s16 del)
{
    if (m != 0) {
        TREENODE **p = TRoot(m);

        if (*p != 0) {
            TREENODE **q = TRoot(m);

            fn_1_17680(m, *q);
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

/* Clears the sprite-cache style singleton pointer. */
s32 *fn_1_19858(s32 *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = 0;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}


/* ===== Job r1p10: registry (pre/post hooks), broadcaster, list helpers ===== */

#pragma dont_inline off
/* lower_bound: first node whose key is not less than *key (or end). */
void fn_1_1AFF0(TREENODE **out, TREE *m, s32 *key)
{
    TREENODE **cr;
    TREENODE *cur;
    TREENODE *best;
    TREENODE **o1;
    TREENODE **o2;

    cr = TRoot(m);
    cur = *cr;
    best = (TREENODE *)TRoot(m);
    while (cur != 0) {
        if (SprLess(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    *out = best;
    o1 = out;
    o2 = o1;
}

/* upper_bound: first node whose key is greater than *key (or end). */
void fn_1_1B088(TREENODE **out, TREE *m, s32 *key)
{
    TREENODE **cr;
    TREENODE *cur;
    TREENODE *best;
    TREENODE **o1;
    TREENODE **o2;

    cr = TRoot(m);
    cur = *cr;
    best = (TREENODE *)TRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, key, &cur->pair.key) != 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    *out = best;
    o1 = out;
    o2 = o1;
}

#pragma dont_inline on
/* Broadcasts an event: calls every listener registered under its channel (ev[1]). */
void fn_1_1AD7C(REGISTRY *b, s32 *ev)
{
    TREE *m = b->map;
    TREE *mp = m;
    TREENODE *it;
    TREENODE *volatile end;
    TREENODE *lo;
    TREENODE *hi;

    fn_1_1AFF0(&lo, mp, ev + 1);
    it = lo;
    fn_1_1B088(&hi, mp, ev + 1);
    end = hi;
    while (it != end) {
        TREEPAIR *pr = &it->pair;

        ((void (*)(void *, void *))(*(void ***)pr->val)[3])(pr->val, ev);
        fn_1_16C54(&it);
    }
}

#pragma dont_inline off
/* Broadcaster holder dtor: deletes the listener map, then itself. */
void *fn_1_1AE24(TREE **pp, s16 del)
{
    if (pp != 0) {
        TREE *t = *pp;

        if (t != 0) {
            if (t != 0) {
                if (t != 0) {
                    TREENODE **p = TRoot(t);

                    if (*p != 0) {
                        TREENODE **q = TRoot(t);

                        fn_1_1B120(t, *q);
                    }
                }
                __dl__FPv(t);
            }
        }
        if (del > 0) {
            __dl__FPv(pp);
        }
    }
    return pp;
}

TREE *fn_1_1AEC4(TREE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            TREENODE **p = TRoot(m);

            if (*p != 0) {
                TREENODE **q = TRoot(m);

                fn_1_1B120(m, *q);
            }
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

TREE *fn_1_1AF74(TREE *m, s16 del)
{
    if (m != 0) {
        TREENODE **p = TRoot(m);

        if (*p != 0) {
            TREENODE **q = TRoot(m);

            fn_1_1B120(m, *q);
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

TREE *fn_1_1B9E4(TREE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            TREENODE **p = TRoot(m);

            if (*p != 0) {
                TREENODE **q = TRoot(m);

                fn_1_1D18C(m, *q);
            }
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

TREE *fn_1_1C58C(TREE *m, s16 del)
{
    if (m != 0) {
        TREENODE **p = TRoot(m);

        if (*p != 0) {
            TREENODE **q = TRoot(m);

            fn_1_1D18C(m, *q);
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

TREE *fn_1_1C608(TREE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            TREENODE **p = TRoot(m);

            if (*p != 0) {
                TREENODE **q = TRoot(m);

                fn_1_1CB8C(m, *q);
            }
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

TREE *fn_1_1C68C(TREE *m, s16 del)
{
    if (m != 0) {
        TREENODE **p = TRoot(m);

        if (*p != 0) {
            TREENODE **q = TRoot(m);

            fn_1_1CB8C(m, *q);
        }
        if (del > 0) {
            __dl__FPv(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* List node holder dtor (unlinks, then frees). */
LNODE *fn_1_1B894(LNODE *v, s16 del)
{
    if (v != 0) {
        fn_1_1DDB0(v, 0);
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

LNODE *fn_1_1DCE4(LNODE *v, s16 del)
{
    if (v != 0) {
        fn_1_1DDB0(v, 0);
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

/* Clears the registry list-manager pointer (bss_30). */
s32 *fn_1_1DB98(s32 *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_30 = NULL;
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Number of objects registered under key. */
s32 fn_1_1C368(s32 volatile key)
{
    TREENODE *volatile end;
    TREENODE *found;
    TREENODE *volatile it;
    s32 keyc = key;
    LNODE *volatile t1;
    LNODE *volatile t2;
    LNODE *volatile hd;
    ENGREG *tmp = lbl_1_bss_30;
    ENGREG *tmp2 = tmp;
    ENGREG *tmp3 = tmp2;
    ENGREG *reg = tmp3;
    ENGREG *r23;
    TREENODE *e1;
    TREENODE *e2;
    TREEPAIR *pp;
    LNODE *head;
    LNODE *h2;
    LNODE *h3;
    LNODE *p;
    LNODE *p1;
    LNODE *p2;
    LNODE *q;
    s32 n;

    fn_1_1C708(&found, &reg->types, &keyc);
    it = found;
    r23 = tmp3;
    e1 = (TREENODE *)&r23->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        head = NULL;
    } else {
        pp = &it->pair;
        head = (LNODE *)pp->val;
    }
    h2 = head;
    if (h2 == 0) {
        return 0;
    }
    n = 0;
    p1 = h2->next;
    p2 = p1;
    p = p2;
    hd = h2;
    while (p != hd) {
        n++;
        q = p;
        t1 = q->next;
        t2 = t1;
        p = t2;
    }
    return n;
}


#pragma dont_inline off
/* Iterator equality, and inequality built on it. */
static u8 TIterEq(TREEITER *a, TREEITER *b)
{
    return a->node == b->node;
}

static u8 TIterNe(TREEITER *a, TREEITER *b)
{
    return TIterEq(a, b) == 0;
}

#pragma dont_inline off
/* Update step of one registry type: pre hook, update all objects of the type, post hook. */
void fn_1_1BDB0(struct EngReg_s *reg, TREEPAIR *pair)
{
    s32 key = pair->key;
    TREEITER end;
    TREEITER it;
    TREEITER found;
    TREENODE *e0;
    TREENODE *e1;

    if (fn_1_1C368(key) != 0) {
        e0 = (TREENODE *)&reg->pre.root;
        e1 = e0;
        end.node = e1;
        fn_1_1CA80(&found.node, &reg->pre, &key);
        it = found;
        if (TIterNe(&it, &end) != 0) {
            ((void (*)(void))fn_1_1C814(&reg->pre, &key)->val)();
        }
        fn_1_1DBF4((LNODE *)pair->val, (void (*)(void *))fn_1_1BD7C);
        e0 = (TREENODE *)&reg->post.root;
        e1 = e0;
        end.node = e1;
        fn_1_1CA80(&found.node, &reg->post, &key);
        it = found;
        if (TIterNe(&it, &end) != 0) {
            ((void (*)(void))fn_1_1C814(&reg->post, &key)->val)();
        }
    }
}

#pragma dont_inline off
/* Sets (fn != 0) or removes (fn == 0) the pre-update hook of a type. */
void fn_1_1C0CC(s32 key, void (*fn)(void))
{
    ENGREG *tmp = lbl_1_bss_30;
    ENGREG *tmp2 = tmp;
    ENGREG *reg = tmp2;
    TREEITER end;
    TREEITER it;
    TREEITER found;
    TREENODE *e0;
    TREENODE *e1;

    if (fn == 0) {
        fn_1_1C93C(&reg->pre, &key);
    } else {
        e0 = (TREENODE *)&reg->pre.root;
        e1 = e0;
        end.node = e1;
        fn_1_1CA80(&found.node, &reg->pre, &key);
        it = found;
        if (TIterNe(&it, &end) == 0) {
            TREEPAIR pair;
            TREEPAIR p2;
            TREEINS ins;

            pair.key = key;
            pair.val = fn;
            p2 = pair;
            fn_1_1D5F8(&ins, &reg->pre, &p2);
        } else {
            void **vp = &fn_1_1C814(&reg->pre, &key)->val;

            *vp = fn;
        }
    }
}

#pragma dont_inline off
/* Sets or removes the post-update hook of a type. */
void fn_1_1C1D4(s32 key, void (*fn)(void))
{
    ENGREG *tmp = lbl_1_bss_30;
    ENGREG *tmp2 = tmp;
    ENGREG *reg = tmp2;
    TREEITER end;
    TREEITER it;
    TREEITER found;
    TREENODE *e0;
    TREENODE *e1;

    if (fn == 0) {
        fn_1_1C93C(&reg->post, &key);
    } else {
        e0 = (TREENODE *)&reg->post.root;
        e1 = e0;
        end.node = e1;
        fn_1_1CA80(&found.node, &reg->post, &key);
        it = found;
        if (TIterNe(&it, &end) == 0) {
            TREEPAIR pair;
            TREEPAIR p2;
            TREEINS ins;

            pair.key = key;
            pair.val = fn;
            p2 = pair;
            fn_1_1D5F8(&ins, &reg->post, &p2);
        } else {
            void **vp = &fn_1_1C814(&reg->post, &key)->val;

            *vp = fn;
        }
    }
}

#pragma dont_inline on
/* Node insert (same body as fn_1_1D78C; another map instantiation). */
TREENODE *fn_1_1D8F4(TREE *m, TREENODE *parent, u8 left, u8 upd, TREEPAIR *pair)
{
    TREENODE *n;
    TREENODE *n2;
    TREENODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_16FF);
        fn_800F6464();
    }
    n = __nw__FUl(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_16E5);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        TREEPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            TREEPAIR *d2 = dst;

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
        TREENODE **volatile rp = &m->root;

        fn_1_10AC4(n3, *rp);
    }
    if (upd != 0) {
        TREENODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
TREEPAIR *fn_1_1C814(TREE *m, s32 *key)
{
    TREENODE *pred = NULL;
    TREENODE *parent = (TREENODE *)SprRoot(m);
    TREENODE **cr = SprRoot(m);
    TREENODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    TREEPAIR pair;

    while (cur != 0) {
        parent = cur;
        if (SprLess(&m->cmp, key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || SprLess(&m->cmp, &pred->pair.key, key) != 0) {
        pair.val = NULL;
        pair.key = *key;
        return &fn_1_1D8F4(m, parent, left, upd, &pair)->pair;
    }
    return &pred->pair;
}

/* Insert a unique key (same as fn_1_1CFF8, other instantiation). */
TREEINS *fn_1_1D5F8(TREEINS *out, TREE *m, TREEPAIR *pair)
{
    TREENODE *pred = NULL;
    TREENODE *parent = (TREENODE *)TRoot(m);
    TREENODE **cr = TRoot(m);
    TREENODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (TLess(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || TLess(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        TREENODE *volatile nn = fn_1_1D8F4(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_16C6;
        return out;
    }
    {
        TREENODE *volatile pv = pred;

        out->it = pv;
    }
    out->ok = lbl_1_data_16C7;
    return out;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
TREENODE **fn_1_1CA80(TREENODE **out, TREE *m, s32 *key)
{
    TREENODE **cr = TRoot(m);
    TREENODE *cur = *cr;
    TREENODE *best = (TREENODE *)TRoot(m);

    while (cur != 0) {
        if (TLess(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (TREENODE *)&m->root || TLess(&m->cmp, key, &best->pair.key) != 0) {
        TREEITER *p = TIterInit((TREEITER *)out, (TREENODE *)&m->root);
        TREEITER *q = p;
        TREENODE ***po = &out;

        return *po;
    } else {
        TREEITER *p = TIterInit((TREEITER *)out, best);
        TREEITER *q = p;
    }
}

#pragma dont_inline on
/* map::erase(iterator): unlinks the node, rebalances, frees it; the iterator advances. */
void fn_1_1DA5C(TREE *m, TREENODE **it)
{
    TREENODE *node = *it;
    TREENODE **pb = &m->begin;
    TREENODE *volatile bg = *pb;

    if (*it == bg) {
        TREENODE **pbeg = &m->begin;

        if ((*it)->right != 0) {
            TREENODE *x = (*it)->right;
            TREENODE *y;

            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            u32 *pq;
            u32 *pp;
            TREENODE *g;
            TREENODE *volatile a;
            TREENODE *volatile b;
            TREENODE *volatile vg;
            TREENODE *volatile e;
            TREENODE *volatile f;

            goto test;
        body:
            pp = &(*it)->parent;
            a = (TREENODE *)(*pp & ~1);
            b = a;
            *it = b;
        test:
            pq = &(*it)->parent;
            vg = (TREENODE *)(*pq & ~1);
            g = vg;
            if (*it != g->left) {
                goto body;
            }
            pp = &(*it)->parent;
            e = (TREENODE *)(*pp & ~1);
            f = e;
            *it = f;
        }
        {
            TREENODE **src = it;

            *pbeg = *src;
        }
    }
    {
        TREENODE **volatile rp = &m->root;

        fn_1_1899C((FNNODE *)node, (FNNODE *)*rp);
    }
    __dl__FPv(node);
    {
        s32 *sp = &m->size;

        (*sp)--;
    }
}

#pragma dont_inline off
/* map::erase(key): returns whether the key was present. */
u8 fn_1_1C93C(TREE *m, s32 *key)
{
    TREENODE **cr = TRoot(m);
    TREENODE *cur = *cr;
    TREENODE *best = (TREENODE *)TRoot(m);
    TREEITER res;
    TREEITER it;
    TREEITER end;
    TREEITER it2;
    TREENODE **volatile ip;

    while (cur != 0) {
        if (TLess(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (TREENODE *)&m->root || TLess(&m->cmp, key, &best->pair.key) != 0) {
        TREENODE *volatile v = (TREENODE *)&m->root;
        TREENODE *r = v;

        res.node = r;
    } else {
        TREENODE *r = best;

        res.node = r;
    }
    it = res;
    {
        TREENODE *volatile v = (TREENODE *)&m->root;
        TREENODE *e = v;

        end.node = e;
    }
    if (it.node == end.node) {
        return 0;
    }
    it2 = it;
    ip = &it2.node;
    fn_1_1DA5C(m, ip);
    return 1;
}

/* Circular list is empty (sentinel points at itself). */
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

#pragma dont_inline on
/* Moves all of `this` in front of `other`; `this` becomes empty. */
void fn_1_1DE98(LNODE *thisP, LNODE *other)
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

/* Unlinks n and makes it a singleton. */
void fn_1_1DE14(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */
void fn_1_1DE38(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Calls vfunc 3 (update) of the engine object. */
void fn_1_1BD7C(ENGOBJV *volatile obj)
{
    obj->vtbl->update(obj);
}

#pragma dont_inline off
/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
void fn_1_1DBF4(LNODE *list, void (*fn)(void *obj))
{
    u8 e1;
    u8 e2;

    e1 = 0;     if ((list)->next == (list) && (list)->next == (list)->prev) {         e1 = 1;     }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1DDA4((void **)t);
        fn_1_1DE98(list, &tmp);
        goto check;
        do {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_1DE14(n);
            fn_1_1DE68(n, list);
            fn(n);
        check:
            e2 = 0;     if ((&tmp)->next == (&tmp) && (&tmp)->next == (&tmp)->prev) {         e2 = 1;     }
        } while (e2 == 0);
        fn_1_1DDB0(&tmp, 0);
    }
}

#pragma dont_inline on
/* List head registered under key, or NULL. */
LNODE *fn_1_1C2DC(s32 key)
{
    TREENODE *volatile end;
    TREENODE *found;
    TREENODE *volatile it;
    ENGREG *tmp = lbl_1_bss_30;
    ENGREG *tmp2 = tmp;
    ENGREG *reg = tmp2;
    TREENODE *e1;
    TREENODE *e2;
    TREEPAIR *pp;

    fn_1_1C708(&found, &reg->types, &key);
    it = found;
    e1 = (TREENODE *)&reg->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        return NULL;
    }
    pp = &it->pair;
    return (LNODE *)pp->val;
}


/* ===== Job r1p10: list sort helpers, model wrapper methods, model object name vectors ===== */

#pragma dont_inline off
/* Merge sort of a next chain (recursive: split, sort halves, merge). */
LSN *fn_1_1DFD8(LSNCMP cmp, LSN *volatile head)
{
    LSN *a;
    LSN *second;

    if (head == 0) {
        return NULL;
    }
    if (head->next == 0) {
        return head;
    }
    a = head;
    second = fn_1_1E680(a);
    a = fn_1_1DFD8(cmp, a);
    second = fn_1_1DFD8(cmp, second);
    return fn_1_1E6D4(cmp, a, second);
}

#pragma dont_inline on
/* Splits the chain after its middle node; returns the second half. */
LSN *fn_1_1E680(LSN *a)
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

/* Merges two sorted chains (cmp(a, b) != 0 takes a first). */
LSN *fn_1_1E6D4(LSNCMP cmp, LSN *a, LSN *b)
{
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

/* Sorts a circular list in place (merge sort on the next chain, then rebuilds the prev links). */
void fn_1_1DF20(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1DFD8(cmp, (LSN *)thisP->next);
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

/* Default model attributes (the two debug flags set by the ctor at 0x23A0 and 0x3BA4). */
#pragma dont_inline off
void fn_1_1F2BC(MODELREF *thisP)
{
    if (lbl_1_bss_88 != 0) {
        fn_1_1F880(thisP, 0x4000);
    }
    if (lbl_1_bss_89[0] != 0) {
        fn_1_1F880(thisP, 0x40000040);
        fn_1_1F880(thisP, 0x40000001);
    }
}

/* Model wrapper from model data. */
MODELREF *fn_1_1F338(MODELREF *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->id = id;
    fn_1_1F2BC(thisP);
    return thisP;
}

/* Model wrapper from a hook function. */
MODELREF *fn_1_1F4B8(MODELREF *thisP, void *hook)
{
    s16 id = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)hook);

    thisP->id = id;
    fn_1_1F2BC(thisP);
    return thisP;
}

/* Bit mask of a camera index 0..4. */
s32 fn_1_1F554(s32 n)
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

/* Linked copy of another model wrapper. */
MODELREF *fn_1_1F6D4(MODELREF *thisP, MODELREF *volatile src)
{
    s16 link;
    s16 id = (s16)src->id;

    link = Hu3DModelLink(id);

    thisP->id = link;
    fn_1_1F2BC(thisP);
    return thisP;
}

#pragma dont_inline on
u32 fn_1_1F8F0(MODELREF *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->id);
}

/* Copies position, rotation and scale from a transform block (floats 6..14). */
void fn_1_1F924(MODELREF *thisP, f32 *src)
{
    s16 id = thisP->id;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

Vec *fn_1_1F9E8(MODELREF *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->id, v);
    return v;
}

Vec *fn_1_1FA78(MODELREF *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->id, v);
    return v;
}

/* Y rotation of the model. */
f32 fn_1_1FB10(MODELREF *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->id, &rot);
    return rot.y;
}

void fn_1_1FB4C(MODELREF *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->id, v->x, v->y, v->z);
}

void fn_1_1FB94(MODELREF *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->id, s, s, s);
}

void fn_1_1FBDC(MODELREF *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->id, lvl);
}

u8 fn_1_1FC84(MODELREF *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->id, bit) != 0;
}

/* Light of an object of the model: position, direction and color. */
void fn_1_1FCD0(MODELREF *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->id, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_1FDC0(MODELREF *thisP, void *p)
{

    Hu3DData[thisP->id].hookData = p;
}

Mtx *fn_1_1FDE0(MODELREF *thisP)
{
    return &Hu3DData[thisP->id].mtx;
}

void fn_1_1FE00(MODELREF *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->id].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_1FE68(MODELREF *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->id, objName, mtx);
}

/* Scale node of a named object of the model. */
HSF_OBJECT *fn_1_1FEAC(MODELREF *thisP, const char *name)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)thisP->id, (char *)name);

    return obj;
}

/* Collects every object of the model into the vector. */
void fn_1_1FEF8(MODELREF *thisP, INTVEC *out)
{
    out->count = 0;
    if (thisP->id >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->id].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            s32 **pd = (s32 **)&out->data;
            s32 *at = (s32 *)((u8 *)*pd + out->count * 4);

            fn_1_1518(out, at, 1, (s32 *)obj);
        }
    }
}

/* vector erase of one element (shifts the tail down). */
void **fn_1_20EE4(GENVEC *v, void **it)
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

/* Collects the objects of the model except those named in `names`. */
void fn_1_2015C(MODELREF *thisP, INTVEC *out, GENVEC *names)
{
    out->count = 0;
    if (thisP->id >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->id].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            HSF_OBJECT *o2 = obj;
            s32 **pd = (s32 **)&out->data;
            s32 *at = (s32 *)((u8 *)*pd + out->count * 4);

            fn_1_1518(out, at, 1, (s32 *)o2);
        }
    }
    if ((u32)out->count != 0 && (u32)names->count != 0) {
        u32 i = 0;
        u32 volatile cnt;

        /* the original passes every iterator through stack temps */
        goto chk;
        for (;;) {
            char **volatile b1;
            char **volatile b2;
            char **volatile e1;
            char **volatile e2;
            char **volatile pn;
            char **volatile er;
            char **it;
            void **pe = (void **)&out->data;
            void **pnd = (void **)&names->data;
            void **pb = (void **)&out->data;

            b1 = *(char ***)pb;
            b2 = b1;
            it = b2;
            goto ichk;
            for (;;) {
                pn = (char **)((u8 *)*pnd + i * 4);
                if (strcmp(*pn, *it) == 0) {
                    er = (char **)fn_1_20EE4((GENVEC *)out, (void **)it);
                    it = er - 1;
                }
                it++;
            ichk:
                e1 = (char **)((u8 *)*pe + out->count * 4);
                e2 = e1;
                if (it == e2) {
                    break;
                }
            }
            i++;
        chk:
            cnt = names->count;
            if (i >= cnt) {
                break;
            }
        }
    }
}

/* Collects the objects of the model except the one named `name`. */
void fn_1_1FFA4(MODELREF *thisP, INTVEC *out, char *name)
{
    GENVEC tmp;
    GENVEC *a = &tmp;
    GENVEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_13380(b, 1, (s32 *)&name);
    fn_1_2015C(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        __dl__FPv(d);
    }
}

INTVEC *fn_1_2003C(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    __dl__FPv(d);
                }
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

INTVEC *fn_1_200D0(INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                __dl__FPv(d);
            }
        }
        if (del > 0) {
            __dl__FPv(thisP);
        }
    }
    return thisP;
}

/* Sets the 0x400 flag in the const data of a named object. */
void fn_1_20308(MODELREF *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

/* ===== Job r1p11: model wrappers, Mersenne Twister, vibration ===== */

/* Clears the 0x400 flag in the const data of a named object. */
void fn_1_2036C(MODELREF *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_20430(MODELREF *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->id, objName);
}

void fn_1_20498(MODELREF *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* Hide / show an object (flag bit 0x400 in the object flags). */
void fn_1_204FC(MODELREF *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_2055C(MODELREF *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

/* Hide an object and zero its scale. */
void fn_1_205BC(MODELREF *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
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

/* Show an object and zero its scale (as the twin in m784). */
void fn_1_20650(MODELREF *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->id, objName);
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

Vec *fn_1_206E4(MODELREF *thisP, char *objName, Vec *out)
{
    Hu3DModelObjPosGet((s16)thisP->id, objName, out);
    return out;
}

void fn_1_2076C(MODELREF *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->id, t);
}

void fn_1_207A4(MODELREF *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->id, t);
}

void fn_1_207DC(MODELREF *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->id) < 0) {
        Hu3DMotionStartEndSet(thisP->id, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->id, start, end);
    }
}

f32 fn_1_208D8(MODELREF *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->id);
}

f32 fn_1_2090C(MODELREF *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->id);
}

f32 fn_1_20974(MODELREF *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->id);
}

f32 fn_1_209A8(MODELREF *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->id);
}

void fn_1_20AE4(MODELREF *thisP, f32 speed, u8 inFrames)
{
    f64 s;

    if (inFrames != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    {
        s16 id = (s16)thisP->id;

        Hu3DMotionShapeSpeedSet(id, s);
    }
}

/* Returns 1 when the shape motion has finished (or there is none). */
s32 fn_1_20BEC(MODELREF *thisP)
{
    u32 attr;
    f32 mx;
    f32 t0;
    f32 mx0;
    f32 t;

    if (Hu3DMotionShapeIDGet((s16)thisP->id) < 0) {
        return 1;
    }
    attr = Hu3DModelMotionAttrGet((s16)thisP->id) & ~0x40000000;
    if (attr & 0x40000040) {
        return 0;
    }
    t0 = Hu3DMotionShapeTimeGet((s16)thisP->id);
    t = t0;
    if (attr & 0x40000100) {
        return t <= 0.0f;
    }
    mx0 = Hu3DMotionShapeMaxTimeGet((s16)thisP->id);
    mx = mx0;
    return t >= mx;
}

u8 fn_1_20D14(MODELREF *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->id) != 0;
}

void fn_1_20DB8(MODELREF *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->id, objName, attr);
}

void fn_1_20DF8(MODELREF *thisP, char *objName, s16 hookMdl)
{
    Hu3DModelHookSet(thisP->id, objName, hookMdl);
}

/* Moves model dst to the position of an object of this model. */
void fn_1_20E68(MODELREF *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->id, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

MOTVEC *fn_1_20FE0(MOTVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_21E88(v, 0);
        }
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

MOTVEC *fn_1_21040(MOTVEC *v, s16 del)
{
    if (v != 0) {
        fn_1_21E88(v, 0);
        if (del > 0) {
            __dl__FPv(v);
        }
    }
    return v;
}

/* Copy of a model wrapper: links the model and applies the default attributes. */
MODELREF *fn_1_1F784(MODELREF *thisP, MODELREF *src)
{
    s16 link;
    s16 id = (s16)src->id;

    link = Hu3DModelLink(id);
    thisP->id = link;
    if (lbl_1_bss_88 != 0) {
        fn_1_1F880(thisP, 0x4000);
    }
    if (lbl_1_bss_89[0] != 0) {
        fn_1_1F880(thisP, 0x40000040);
        fn_1_1F880(thisP, 0x40000001);
    }
    return thisP;
}

/* Model object copy constructor: shares the model through Hu3DModelLink, empty motion cache. */
MDLOBJ *fn_1_21098(MDLOBJ *thisP, MDLOBJ *src)
{
    MOTVEC *m1;
    MOTVEC *m2;

    fn_1_1F784(&thisP->model, &src->model);
    m1 = &thisP->motions;
    m2 = m1;
    m2->unk0 = 0;
    m2->count = 0;
    m2->data = NULL;
    return thisP;
}

/* Creates the motion for one data number and caches it. */
void fn_1_21190(MDLOBJ *thisP, s32 dataNum)
{
    void *data;
    s16 id;
    s16 mot;
    s16 m2;
    s32 k2;
    MOTENT *pos;
    MOTENT ent;
    MOTENT **pd;


    data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    id = (s16)thisP->model.id;
    mot = Hu3DJointMotion(id, data);
    m2 = (s16)(s32)mot;
    k2 = dataNum;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &thisP->motions.data;
    pos = *pd + thisP->motions.count;
    fn_1_21850(&thisP->motions, pos, 1, &ent);
}

/* Starts a motion unless it is already playing; attr bits 0x40000007 are kept, the rest cleared. */
void fn_1_212F0(MDLOBJ *thisP, u32 key, u32 attr)
{
    s16 t;
    s16 cur;
    s16 mot;
    s16 m1 = (s16)thisP->model.id;
    s16 id1;
    s16 id2;
    u32 set;
    u32 clr;

    if (Hu3DMotionEndCheck(m1)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)thisP->model.id;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_216D4(thisP, key);
    if (mot != cur) {
        id1 = (s16)thisP->model.id;
        Hu3DMotionSet(id1, mot);
        id2 = (s16)thisP->model.id;
        Hu3DMotionSpeedSet(id2, lbl_1_rodata_810);
        set = attr & 0x40000007;
        clr = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1F8B8(&thisP->model, clr);
        fn_1_1F880(&thisP->model, set);
    }
}

void fn_1_214F8(MDLOBJ *thisP, u32 key)
{
    s16 id1 = (s16)thisP->model.id;
    s16 id2;

    Hu3DMotionOverlaySet(id1, fn_1_216D4(thisP, key));
    id2 = (s16)thisP->model.id;
    Hu3DMotionOverlaySpeedSet(id2, lbl_1_rodata_810);
}

void fn_1_21570(MDLOBJ *thisP, u32 key, u32 attr)
{
    s16 id1 = (s16)thisP->model.id;
    s16 id2;

    Hu3DMotionShapeSet(id1, fn_1_216D4(thisP, key));
    id2 = (s16)thisP->model.id;
    Hu3DMotionShapeSpeedSet(id2, lbl_1_rodata_810);
    fn_1_1F8B8(&thisP->model, 0x400001C0);
    fn_1_1F880(&thisP->model, attr & 0x400001C0);
    if ((attr & ~0x40000000) & 0x40000100) {
        fn_1_207A4(&thisP->model, fn_1_209A8(&thisP->model));
    }
}

void fn_1_21640(MDLOBJ *thisP, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_216D4(thisP, key), attr);
}

s32 fn_1_2167C(MODELREF *volatile thisP)
{
    s16 id = (s16)thisP->id;

    return Hu3DMotionShiftIDGet(id) < 0;
}

/* ===== Mersenne Twister (init, init_by_array, genrand and its float wrappers), RNG accessors ===== */

extern u32 lbl_1_rodata_850[2];

#pragma dont_inline off
/* init_genrand */
void fn_1_21F70(MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* init_by_array */
void fn_1_21FE4(MT *r, u32 *key, u32 len)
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

u32 fn_1_221A8(MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_850[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_850[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_850[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* [0, 1) */
f32 fn_1_22690(MT *r)
{
    return MtGenrand(r) * 2.3283064e-10f;
}

/* (0, 1) */
f32 fn_1_22854(MT *r)
{
    return (0.5f + MtGenrand(r)) * 2.3283064e-10f;
}

/* 23 bit resolution [0, 1) */
f32 fn_1_22DA0(MT *r)
{
    u32 v = MtGenrand(r) >> 9;

    return v * 1.1920929e-7f;
}
#pragma dont_inline on

/* The RNG singleton (bss_90) draws. */
u32 fn_1_23F50(void)
{
    return fn_1_22334((MT *)lbl_1_bss_90);
}

f32 fn_1_23FD4(void)
{
    return fn_1_22DA0((MT *)lbl_1_bss_90);
}

/* Static ctor: seeds the RNG with 5489. */
void fn_1_24084(void)
{
    fn_1_21F70((MT *)lbl_1_bss_90, 5489);
}

/* ===== Player config, vibration ===== */

extern u8 lbl_1_data_17C0; /* vibration enabled (set from GwCommon.vibrateF check in fn_1_231F0's caller) */
extern u16 lbl_1_data_17C2; /* s16 vector fill value (0) */
extern char lbl_1_data_17C4[]; /* "vector::insert length error" family */
extern char lbl_1_data_17D9[]; /* "Memory allocation failure" */
extern u32 lbl_1_rodata_888[4];

void fn_1_23E14(u8 on)
{
    lbl_1_data_17C0 = on;
}

/* Height of the character of a CharObj. */
f32 fn_1_23DC4(CHAROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

/* Rumbles the pad of a player (type 0 short, 1 medium, 2 long); *self is the player index. */
void fn_1_23120(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_17C0 != 0) {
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
            return;
        }
    }
}

/* std::vector<s16>(n, value) */
void fn_1_23E24(S16VEC *v, u32 n, u16 *valp)
{
    u16 *p;
    u16 **pd;
    S16VEC *volatile vv;
    S16VEC *v0;
    S16VEC *v2;
    u16 *p2;
    u32 k;
    u16 *it;
    u16 **pd2;
    u32 a;
    u32 b;
    u32 c;

    if (n != 0) {
        v0 = v;
        a = 0x7FFFFFFF;
        b = a;
        c = b;
        if (n > c) {
            fprintf(&__files[2], lbl_1_data_17C4);
            fn_800F6464();
        }
        pd = &v->data;
        vv = v;
        p = __nw__FUl(n * 2);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_17D9);
            fn_800F6464();
        }
        p2 = p;
        *pd = p2;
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

/* True when every human pad is connected and not rumbling. */
s32 fn_1_231F0(void)
{
    S16VEC v;
    S16VEC *pv;
    S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s32 ok;
    u16 *old;
    u16 *old2;
    u16 *at;
    s32 pad;
    s32 t;

    if ((s32)GwCommon.vibrateF == 0) {
        return 0;
    }
    pv = &v;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_23E24(pv2, 4, &lbl_1_data_17C2);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_6B38(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.count;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = v.data;
            __dl__FPv(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        s16 *pp = (s16 *)(v.data + j);
        s16 *pp2 = pp;

        pad = *pp2;
        if ((s16)HuPadStatGet((s16)pad) == 0) {
            if ((HuPadRumbleGet() & lbl_1_rodata_888[(s16)pad]) != 0) {
                cnt++;
            }
        }
    }
    ok = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        __dl__FPv(old2);
    }
    return ok;
}

/* ===== Pad readers for the pad of a char object (COM players read as 0) ===== */

#pragma dont_inline off
static s32 M716_ChrIsCom(void *p)
{
    return GwPlayerConf[((CHAROBJ *)p)->slot].iscom != 0;
}

static s32 M716_ChrPad(void *p)
{
    s32 pad;

    if ((u8)M716_ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((CHAROBJ *)p)->slot].padNo;
    }
    return pad;
}

u16 fn_1_233A8(void *p)
{
    s32 pad = M716_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtn[pad];
    }

    return v;
}

u16 fn_1_23458(void *p)
{
    s32 pad = M716_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnDown[pad];
    }

    return v;
}

u16 fn_1_23508(void *p)
{
    s32 pad = M716_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnRep[pad];
    }

    return v;
}

f32 fn_1_235B8(void *p)
{
    s32 pad = M716_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}

f32 fn_1_23680(void *p)
{
    s32 pad = M716_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkYf[pad];
    }

    return v;
}

f32 fn_1_23748(void *p)
{
    s32 pad = M716_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkXf[pad];
    }

    return v;
}

f32 fn_1_23810(void *p)
{
    s32 pad = M716_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkYf[pad];
    }

    return v;
}

f32 fn_1_238D8(void *p)
{
    s32 pad = M716_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigLf[pad];
    }

    return v;
}

f32 fn_1_239A0(void *p)
{
    s32 pad = M716_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigRf[pad];
    }

    return v;
}

u8 fn_1_23A68(void *p)
{
    s32 pad = M716_ChrPad(p);
    u8 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStk[pad];
    }

    return v;
}

u8 fn_1_23B14(void *p)
{
    s32 pad = M716_ChrPad(p);
    u8 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkRep[pad];
    }

    return v;
}

u8 fn_1_23BC0(void *p)
{
    s32 pad = M716_ChrPad(p);
    u8 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkDown[pad];
    }

    return v;
}

u16 fn_1_23C6C(void *p)
{
    s32 pad = M716_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = (u16)(s32)HuPadStkDirGet(pad);
    }

    return v;
}

u16 fn_1_23D18(void *p)
{
    s32 pad = M716_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = (u16)(s32)HuPadSubStkDirGet(pad);
    }

    return v;
}
#pragma dont_inline on

/* ===== Job r1p12: Game constructor, scene sub object constructors ===== */

#pragma dont_inline on
/* Pointer to member function plus its object (16 bytes). */
typedef struct PmBound_s {
    /* 0x00 */ PTMF mfn;
    /* 0x0C */ void *obj;
} PMBOUND;

/* Member function listener (functor vtable data_14C). */
typedef struct PmFunctor_s {
    /* 0x00 */ FUNCTORVTBL *vtbl;
    /* 0x04 */ PTMF mfn;
    /* 0x10 */ void *obj;
} PMFUNCTOR;

extern PTMF lbl_1_data_108;
extern PTMF lbl_1_data_114;
extern f32 lbl_1_rodata_A8;
extern u8 lbl_1_bss_90[0x9C8];
extern void *lbl_1_data_C0[];
extern void *lbl_1_data_14C[];
extern void *lbl_1_data_AC[];
extern void *lbl_1_data_120[];
extern void *lbl_1_data_1810[];
extern struct CThread_s *fn_1_24BC0(struct CThread_s *obj, u32 stackSize);

/* Reseeds the RNG (the Game ctor passes OSGetTick). */
void fn_1_23F20(u32 seed)
{
    fn_1_21F70((MT *)lbl_1_bss_90, seed);
}

/* map<s32, T *> header init (size, root, comparator, begin = end). */
void fn_1_1D14C(TREE *m, u8 *cmp, u8 *cmp2)
{
    TREENODE **bp;
    TREENODE *r;

    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    r = (TREENODE *)&m->root;
    bp = &m->begin;
    *bp = r;
}

void fn_1_1D74C(TREE *m, u8 *cmp, u8 *cmp2)
{
    TREENODE **bp;
    TREENODE *r;

    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    r = (TREENODE *)&m->root;
    bp = &m->begin;
    *bp = r;
}

/* Object registry ctor (bss_30): builds the type, pre-hook and post-hook maps. */
ENGREG *fn_1_1B958(ENGREG *thisP)
{
    ENGREG *self;
    TREE *pre;
    TREE *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_30 = thisP;
    self = thisP;
    fn_1_1D14C(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1D74C(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1D74C(post, &postCmp[0], &postCmp[1]);
    return thisP;
}

/* Hub holder ctor: registers itself in bss_14 and news the event hub (bss_70). */
void *fn_1_15BB0(void *self)
{
    EVHUB *hub;

    lbl_1_bss_14 = (s32)self;
    hub = __nw__FUl(sizeof(EVHUB));
    if (hub != 0) {
        EVHUB *h = hub;
        PQ vec;
        u8 t2;
        u8 t1;
        u8 t0;
        EVHUB *h3;
        EVHUB *h2;
        PQ *v;
        PQ *v2;

        h2 = h;
        fn_1_17640(&h2->map, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->cap = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1A558(&h->queue, &t2, (GENVEC *)&vec);
        fn_1_19AD4(&vec, 0);
        lbl_1_bss_70 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_678;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* Scene view ctor (bss_18 = this): registers for event keys 0 and 2 after readying its models. */
VIEW *fn_1_C7C(VIEW *w)
{
    s32 i;
    s32 n;
    PTRVEC *va;
    PTRVEC *va2;
    PTRVEC *vb;
    PTRVEC *vb2;
    s32 cnt;

    lbl_1_bss_18[0] = (s32)w;
    fn_1_162DC((FUNCTOR *)w);
    w->vtbl = lbl_1_data_C0;
    va = &w->anims;
    va2 = va;
    va2->unk0 = 0;
    va2->count = 0;
    va2->data = 0;
    vb = &w->models;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = 0;
    cnt = w->models.count;
    n = cnt;
    for (i = 0; i < n; i++) {
        void ***pd = &w->models.data;
        void **e = *pd + i;
        void **e2 = e;

        fn_1_1F880(*e2, 1);
    }
    fn_1_163E4((FUNCTOR *)w, 0);
    fn_1_163E4((FUNCTOR *)w, 2);
    return w;
}

/* Registers a member function listener (copied into a new functor) under event key. */
void fn_1_2238(REGISTRY *b, PMBOUND *bound, s32 key)
{
    PMFUNCTOR *f = __nw__FUl(sizeof(PMFUNCTOR));

    if (f != 0) {
        PMFUNCTOR *f2 = f;
        PMFUNCTOR *f3;

        f2->vtbl = (FUNCTORVTBL *)lbl_1_data_AC;
        f2->vtbl = (FUNCTORVTBL *)lbl_1_data_14C;
        f2->mfn = bound->mfn;
        f2->obj = bound->obj;
        f3 = f2;
        f = f3;
    }
    fn_1_1AD14(b, f, key);
}

#define PM_ADD(evt, tbl, key)                                  {                                                              PTMF a_ = tbl;                                             PTMF b_ = a_;                                              PTMF c_ = b_;                                              PMBOUND d_;                                                PMBOUND *p1_;                                              PMBOUND *p2_;                                              PMBOUND *p3_;                                              d_.mfn = c_;                                             d_.obj = game;                                             p1_ = &d_;                                                 p2_ = &d_;                                                 p3_ = &d_;                                                 fn_1_2238(evt, p3_, key);                              }

/* Game ctor: shell, script thread (0x10000 byte stack), scene sub object and the event broadcaster with two listeners. */
GAMEOBJ *fn_1_19C8(GAMEOBJ *game)
{
    GAMESUB *sub;
    GAMESUB *s2;
    GAMESUB *s3;
    GAMESUB *s4;

    GameShell_ctor((GAMESHELL *)game);
    fn_1_24BC0((struct CThread_s *)&game->thrVtbl, 0x10000);
    game->vtbl = lbl_1_data_120;
    game->thrVtbl = (void **)((u8 *)lbl_1_data_120 + 0x18);
    game->modelHolder = 0;
    sub = __nw__FUl(sizeof(GAMESUB));
    if (sub != 0) {
        s2 = sub;
        fn_1_15BB0(s2);
        fn_1_1B958(&s2->reg);
        fn_1_C7C(&s2->view);
        s3 = s2;
        sub = s3;
    }
    s4 = sub;
    game->sub = s4;
    fn_1_1AB40(&game->events, 1);
    PM_ADD(&game->events, lbl_1_data_108, 4);
    PM_ADD(&game->events, lbl_1_data_114, 5);
    fn_1_23F20(OSGetTick());
    fn_1_D420(1, 0x30, 0x50, lbl_1_rodata_A8);
    game->anyFlag = 0;
    return game;
}
#pragma dont_inline reset
