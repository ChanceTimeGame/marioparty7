#ifndef M781DLL_H
#define M781DLL_H

#include "dolphin.h"

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */

/* Hu3D model handle wrapper (first field is the Hu3D model id). */
typedef struct M781Model_s {
    /* 0x0 */ s16 id;
} M781MODEL;

/* MgTimer wrapper (first field is the MgTimer id). */
typedef struct M781Timer_s {
    /* 0x0 */ struct MgTimer_s *timer;
} M781TIMER;

/* Game shell base class (same engine as m784DLL). Size 0x30; the derived game object is 0x370 bytes. */
struct GameShell_s;

typedef struct GameShellVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct GameShell_s *(*dtor)(struct GameShell_s *shell, s16 del);
    /* 0x0C */ void (*setup)(struct GameShell_s *shell, OMOBJMAN *objMan);
    /* 0x10 */ void (*update)(struct GameShell_s *shell);
    /* 0x14 */ void (*onExit)(struct GameShell_s *shell);
} GAMESHELLVTBL;

typedef struct GameShell_s {
    /* 0x00 */ GAMESHELLVTBL *vtbl;
    /* 0x04 */ s32 winner[8]; /* player slots, -1 = empty */
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
} GAMESHELL;

/* Virtual call that loads the vtable through the object pointer register. */
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

/* Generic tree/list header: head pointer at +0xC points at the end field. */
typedef struct M781Tree_s {
    /* 0x0 */ void *begin;
    /* 0x4 */ void *end;
    /* 0x8 */ u8 flag;
    /* 0xC */ void **head;
} M781TREE;

/* Vector-like object whose data pointer sits at +4. */
typedef struct M781Vec_s {
    /* 0x0 */ void *unk0;
    /* 0x4 */ void *data;
} M781VEC;

typedef struct M781Ptr3_s {
    /* 0x0 */ void *a;
    /* 0x4 */ void *b;
    /* 0x8 */ void *c;
} M781PTR3;

/* Object with an embedded base whose vtable sits at +8. */
struct M781VObj_s;
typedef struct M781VObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ struct M781VObj_s *(*dtor)(struct M781VObj_s *obj, s16 del);
} M781VOBJVTBL;

typedef struct M781VObj_s {
    /* 0x0 */ u8 pad0[8];
    /* 0x8 */ M781VOBJVTBL *vtbl;
} M781VOBJ;

typedef struct M781Owner_s {
    /* 0x0 */ M781VOBJ *obj;
} M781OWNER;

typedef struct M781Owner2_s {
    /* 0x0 */ M781MODEL *model;
} M781OWNER2;

typedef struct M781StateHolder_s {
    /* 0x0 */ struct M781State_s *state;
} M781STATEHOLDER;

typedef struct M781BufHolder_s {
    /* 0x0 */ u8 pad0[8];
    /* 0x8 */ void *data;
} M781BUFHOLDER;

#define GAME_FLAG_BATTLE_MG 0x10010

extern void __msl_assertion_failed(char *cond, char *file, s32 line);
extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);

/* Thread wrapper object: the game runs on its own OS thread (OSThread at +8, semaphore at +0x328). */
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

#define STACK_PATTERN 0xDEADBABE

/* The OSThread followed by the allocated stack block. */
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

extern int printf(const char *fmt, ...);
extern void OSPanic(const char *file, int line, const char *msg, ...);

/* One entry per camera bit: the range a sound pans over (data_368). */
typedef struct M781SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M781SNDVIEW;

/* Value range lo..hi, distance range near..far (data_428). */
typedef struct M781Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M781RANGE;

/* Game object (size 0x370): shell, thread base at +0x30, state object at +0x368, MgTimer wrapper at +0x36C. */
typedef struct M781Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ THREADOBJ thread;
    /* 0x368 */ struct M781State_s *state;
    /* 0x36C */ M781TIMER timer;
} M781GAME;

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

/* Red-black tree node of a std::map<s32, T*>; bit 0 of parent is the colour (1 = red). */
typedef struct SprNode_s SPRNODE;
typedef struct SprPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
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
typedef struct M781LNode_s {
    /* 0x0 */ struct M781LNode_s *next;
    /* 0x4 */ struct M781LNode_s *prev;
} LNODE;

/* Base of every engine object (see fn_1_1AEF0): list node, vtable (+8 dtor) and the type key. */
typedef struct M781Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M781OBJ;

/* Engine object as the update loop sees it: vtable at +8, update at vtable +0xC. */
struct M781UpdObj_s;
typedef struct M781UpdVtbl_s {
    void *rtti[2];
    void *dtor;
    void (*update)(struct M781UpdObj_s *self);
} M781UPDVTBL;

typedef struct M781UpdObj_s {
    LNODE node;
    M781UPDVTBL *vtbl;
} M781UPDOBJ;

/* Spark effect (0x14 bytes): base object (vtbl data_74) plus a linked copy of a template model. */
typedef struct M781Fx_s {
    /* 0x00 */ M781OBJ base;
    /* 0x10 */ M781MODEL model;
} M781FX;

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M781CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ M781OBJ base;
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M781CAMMOTION;

/* Singly linked view of a list node (list::sort works on the next chain). */
typedef struct M781Lsn_s {
    struct M781Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

/* Result of map::insert: iterator and "inserted" flag. */
typedef struct M781RegIns_s {
    SPRNODE *it;
    u8 ok;
} REGINS;

/* map iterator (one node pointer). */
typedef struct M781RegIter_s {
    /* 0x0 */ SPRNODE *n;
} REGITER;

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

/* One entry of the char motion cache: motion key and created motion id. */
typedef struct M781MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M781MOTENT;

typedef struct M781KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M781KILLFN;

/* std::vector<s16> layout. */
typedef struct M781S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M781S16VEC;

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

/* Mersenne twister state: 624 words and the index. */
typedef struct M781MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M781MT;

/* C++ pointer-to-member delegate: this adjustment, vtable index (< 0: plain function), function or vtable offset. */
typedef struct M781Delegate_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M781DELEGATE;

struct M781Ent_s;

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

/* Event pair (map value): two words and a map at +8. */
typedef struct M781EvPair_s {
    /* 0x0 */ u8 pad0[8];
    /* 0x8 */ SPRBMAP set;
} M781EVPAIR;

/* Linear tween over limit + 1 steps from `from` to `to`. */
typedef struct M781Tween_s {
    /* 0x00 */ s32 limit;
    /* 0x04 */ s32 count;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M781TWEEN; /* size 0x14 */

/* Comparator functor of the sort: compares against the pivot the pointer refers to. */
typedef struct M781Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M781CMP;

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


/* Arena (singleton bss_88): center at +0x10, ground plane at +0x44. */
typedef struct M781Arena_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ Vec center;
    /* 0x1C */ u8 pad1C[0x44 - 0x1C];
    /* 0x44 */ M781PLANE plane;
} M781ARENA;

/* Pair object holding a state map at +8 (root at +0xC). */
typedef struct M781SetPair_s {
    /* 0x0 */ u8 pad0[8];
    /* 0x8 */ SPRBMAP set;
} M781SETPAIR;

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

/* An event: key plus two payload words. */
typedef struct M781QMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M781QMSG;

/* A queued event: due time follows the message. */
typedef struct M781QEnt_s {
    /* 0x0 */ M781QMSG msg;
    /* 0xC */ f32 time;
} M781QENT;

/* Delayed event queue: vector<M781QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M781PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M781QENT *data;
    /* 0xC */ u8 cmp;
} M781PQ;

/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M781Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M781SPHERE;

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

/* Look with the bit flags the owner keeps behind it. */
typedef struct M781LookEx_s {
    /* 0x00 */ M781LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M781LOOKEX;

/* Camera pose: position and orientation quaternion. */
typedef struct M781Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M781POSE;

/* Camera state entry: position, up, target, goal position, goal target. */
typedef struct M781CamEnt_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ Vec c;
    /* 0x24 */ Vec d;
    /* 0x30 */ Vec e;
} M781CAMENT;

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
} M781SHADOW; /* size 0x1C4 */

/* Hu3DShadowBuf entry as this module sees it (stride 0x9C): fov at +0x14, then pos / target / up. */
typedef struct M781ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M781SHBUF;

/* ---- Event hub (map<s32, set<M781FUNCTOR *>> plus a delayed event queue); same shape as m784DLL ---- */

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M781Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M781DELEGATE mfn;
    /* 0x10 */ void *obj;
} M781FUNCTOR;

/* Listener set node (std::set<M781FUNCTOR *>, 0x10 bytes). */
typedef struct M781FnNode_s {
    /* 0x0 */ struct M781FnNode_s *left;
    /* 0x4 */ struct M781FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M781FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M781FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M781EvPair2_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M781EvNode_s {
    /* 0x0 */ struct M781EvNode_s *left;
    /* 0x4 */ struct M781EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M781EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* The event hub (0x28 bytes, singleton bss_110). */
typedef struct M781EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M781PQ queue; /* heap of M781QENT, data = top */
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} EVHUB;

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M781FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M781EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

/* for_each functor: calls fn(element, arg). */
typedef struct M781Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M781CALLER;

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern f32 lbl_1_rodata_8EC;
extern u32 lbl_1_rodata_840[4];
extern f32 lbl_1_rodata_8E8;
extern f32 lbl_1_rodata_8F8;
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
extern f64 lbl_1_rodata_7F0;
extern f64 lbl_1_rodata_7F8;
extern f64 lbl_1_rodata_8F0;
extern f64 lbl_1_rodata_900;
extern f32 lbl_1_rodata_908;
extern f32 lbl_1_rodata_90C;
extern f32 lbl_1_rodata_910;
extern f64 lbl_1_rodata_918;
extern f64 lbl_1_rodata_920;


/* Registry: three std::map<s32, T> (type -> object list head, type -> pre hook, type -> post hook). Same layout as SPRCACHE. */
typedef struct M781Reg_s {
    /* 0x00 */ SPRCACHE types;
    /* 0x10 */ SPRCACHE pre;
    /* 0x20 */ SPRCACHE post;
} M781REG;

/* Game state object (size 0xD4, singleton bss_90; its registry is also bss_B0). */
typedef struct M781State_s {
    /* 0x00 */ M781REG reg;
    /* 0x30 */ M781MODEL *models[6];
    /* 0x48 */ M781OBJ *obj48;
    /* 0x4C */ M781LOOK cur; /* blended camera */
    /* 0x70 */ M781LOOK goal; /* solved camera */
    /* 0x94 */ M781LOOKEX look;
    /* 0xBC */ M781OBJ *objBC;
    /* 0xC0 */ M781TWEEN tween;
} M781STATE;

/* .data / .bss objects not yet typed: name = lbl_1_<section>_<offset>. Retype as functions claim
 * them. */
/* .rodata (only those claimed by C) */
extern f32 lbl_1_rodata_26C;
extern const f64 lbl_1_rodata_178; /* 1 / 60 */
extern f32 lbl_1_rodata_190; /* 25 */
extern f32 lbl_1_rodata_194; /* 1 */
extern f64 lbl_1_rodata_198; /* 9.8 */
extern f64 lbl_1_rodata_1A0; /* 100 */
extern f64 lbl_1_rodata_1C0; /* 5 */
extern f32 lbl_1_rodata_1CC; /* 0.95 */
extern f64 lbl_1_rodata_1D0; /* 0.1 */
extern f32 lbl_1_rodata_1D8; /* 20 */
extern f32 lbl_1_rodata_1DC; /* -0.1 */
extern f32 lbl_1_rodata_1E0; /* 0.8 */
extern f32 lbl_1_rodata_1E4; /* 3 degrees */
extern f32 lbl_1_rodata_1E8; /* 1192.365: fall radius */
extern f64 lbl_1_rodata_1F0; /* 180 */
extern f32 lbl_1_rodata_1F8; /* -1 */
extern f32 lbl_1_rodata_1FC; /* 1000 */
extern void fn_800A7FB0(const Quaternion *src, Quaternion *dst); /* PSQUATNormalize */
extern f32 lbl_1_rodata_268;
extern f32 lbl_1_rodata_270; /* 100 */
extern f32 lbl_1_rodata_274;
extern f32 lbl_1_rodata_27C; /* 610 */
extern f32 lbl_1_rodata_2D0; /* 0 */
extern f32 lbl_1_rodata_2D4; /* 1 */
extern f32 lbl_1_rodata_2D8; /* -1 */
extern f32 lbl_1_rodata_2DC; /* pi / 180 */
extern Vec lbl_1_rodata_2E0; /* (0, 1, 0) */
extern f64 lbl_1_rodata_2F0; /* 1 */
extern f32 lbl_1_rodata_2F8; /* 100 */
extern f32 lbl_1_rodata_308; /* 3 */
extern f32 lbl_1_rodata_30C; /* 2 */
extern f32 lbl_1_rodata_310;
extern f32 lbl_1_rodata_314;
extern f32 lbl_1_rodata_318; /* 10 */
extern f32 lbl_1_rodata_31C; /* 25 */
extern f32 lbl_1_rodata_320; /* 2.5 */
extern f32 lbl_1_rodata_324; /* 1.4 */
extern f32 lbl_1_rodata_278; /* -1 */
extern f32 lbl_1_rodata_280; /* 500 */
extern f32 lbl_1_rodata_284; /* 710 */
extern f32 lbl_1_rodata_288; /* 2 */
extern f32 lbl_1_rodata_28C; /* 5 */
extern f64 lbl_1_rodata_290; /* 1 / 60 */
extern f32 lbl_1_rodata_2A0; /* epsilon */
extern f32 lbl_1_rodata_2A4; /* -epsilon */
extern f32 lbl_1_rodata_1C8;
extern f64 lbl_1_rodata_300; /* 925: arena radius */
extern f32 lbl_1_rodata_800;
extern f32 lbl_1_rodata_7D8; /* 2^-32 */
extern f32 lbl_1_rodata_7E8; /* 0.5 */
extern u32 lbl_1_rodata_7D0[2];
extern s32 lbl_1_rodata_3B8;
extern s32 lbl_1_rodata_10;
extern f32 lbl_1_rodata_458;
extern f32 lbl_1_rodata_454;
extern f32 lbl_1_rodata_430; /* pi / 180 */
extern f32 lbl_1_rodata_450;
extern f32 lbl_1_rodata_560; /* 1 */
extern f32 lbl_1_rodata_5D8;
extern f32 lbl_1_rodata_518; /* 1 */
extern f32 lbl_1_rodata_51C; /* 0 */
extern f32 lbl_1_rodata_780; /* 0 */
extern f32 lbl_1_rodata_784; /* 1 */
extern f64 lbl_1_rodata_788; /* 1 / 60 */
extern f32 lbl_1_rodata_790; /* 60 */
extern f32 lbl_1_rodata_4C4; /* 180 / pi */
extern f32 lbl_1_rodata_4C8; /* pi / 180 */
extern f32 lbl_1_rodata_28;
extern f32 lbl_1_rodata_88; /* 3 */
extern f32 lbl_1_rodata_8C; /* 2 */
extern f32 lbl_1_rodata_90; /* 1 */
extern f32 lbl_1_rodata_94; /* 1800 */
extern f32 lbl_1_rodata_98; /* 1500 */
extern f64 lbl_1_rodata_A0; /* 1.5 */
extern f64 lbl_1_rodata_30; /* 1500 */
extern f32 lbl_1_rodata_38; /* 500 */
extern f32 lbl_1_rodata_3C; /* 0.99 */
extern f32 lbl_1_rodata_40; /* 3000 */
extern f32 lbl_1_rodata_44; /* 10000 */
extern f32 lbl_1_rodata_48; /* 5 */
extern f64 lbl_1_rodata_50; /* 2 pi */
extern f64 lbl_1_rodata_58; /* 0.25 */
extern f64 lbl_1_rodata_60; /* 3 pi / 4 */
extern f64 lbl_1_rodata_68; /* 0.2443 */
extern f64 lbl_1_rodata_70; /* 600: circle radius */
extern f32 lbl_1_rodata_78; /* -4000: start height */
extern f32 lbl_1_rodata_154; /* 0.0 */
extern f32 lbl_1_rodata_158; /* 100 */
extern f32 lbl_1_rodata_15C; /* 30 */
extern u32 lbl_1_rodata_CC[4]; /* char motion keys */
typedef struct M781StartPos_s {
    s32 id;
    f32 x;
    f32 y;
    f32 z;
} M781STARTPOS;
extern M781STARTPOS lbl_1_rodata_DC[5]; /* per character start offsets */
extern f32 lbl_1_rodata_1A8; /* 0.5 */
extern f32 lbl_1_rodata_200; /* 200: collision distance */
extern f32 lbl_1_rodata_204; /* 50: spark height offset */
extern f32 lbl_1_rodata_208; /* 3: bounce impulse scale */
extern f32 lbl_1_rodata_510; /* focus node default weight */
extern f32 lbl_1_rodata_49C; /* 0.0 */
extern f32 lbl_1_rodata_4A0; /* 0.5 */
extern f32 lbl_1_rodata_4B0; /* 576 */
extern f32 lbl_1_rodata_4B4; /* 480 */
extern f32 lbl_1_rodata_50C; /* 1.0 */
extern f32 lbl_1_rodata_4B8; /* 16 */
extern f32 lbl_1_rodata_4BC; /* 40 */
extern f32 lbl_1_rodata_4C0; /* pi / 4 */
extern f32 lbl_1_rodata_20C; /* -0.5 */
extern M781POSE lbl_1_data_0; /* 0x0 */
extern M781POSE lbl_1_data_1C; /* 0x1C */
extern u8 lbl_1_data_38[0x1C]; /* 0x38 */
extern s32 lbl_1_data_54[8]; /* 0x54: circle slot order {0,1,2,3,6,7,4,5} */
extern u8 lbl_1_data_74[0x10]; /* 0x74 */
extern u8 lbl_1_data_84[0x2C]; /* 0x84 */
extern u8 lbl_1_data_B0[0xC]; /* 0xB0 */
extern u8 lbl_1_data_BC[0xC]; /* 0xBC */
extern u8 lbl_1_data_C8[0xC]; /* 0xC8 */
extern u8 lbl_1_data_D4[0xC]; /* 0xD4 */
extern u8 lbl_1_data_E0[0xC]; /* 0xE0 */
extern u8 lbl_1_data_EC[0xC]; /* 0xEC */
extern u8 lbl_1_data_F8[0xC]; /* 0xF8 */
extern u8 lbl_1_data_104[0xC]; /* 0x104 */
extern u8 lbl_1_data_110[0xC]; /* 0x110 */
extern u8 lbl_1_data_11C[0xC]; /* 0x11C */
extern u8 lbl_1_data_128[0xC]; /* 0x128 */
extern u8 lbl_1_data_134[0xC]; /* 0x134 */
extern u8 lbl_1_data_140[0x5]; /* 0x140 */
extern u8 lbl_1_data_145[0x5]; /* 0x145 */
extern u8 lbl_1_data_14A[0x4]; /* 0x14A */
extern u8 lbl_1_data_14E[0x6]; /* 0x14E */
extern u8 lbl_1_data_154[0x10]; /* 0x154 */
extern u8 lbl_1_data_164[0x1D]; /* 0x164 */
extern u8 lbl_1_data_181[0x1A]; /* 0x181 */
extern u8 lbl_1_data_19B[0x1D]; /* 0x19B */
extern u8 lbl_1_data_1B8[0xC]; /* 0x1B8 */
extern u8 lbl_1_data_1C4[0xC]; /* 0x1C4 */
extern u8 lbl_1_data_1D0[0xC]; /* 0x1D0 */
extern u8 lbl_1_data_1DC[0xC]; /* 0x1DC */
extern u8 lbl_1_data_1E8[0xC]; /* 0x1E8 */
extern u8 lbl_1_data_1F4[0xC]; /* 0x1F4 */
extern u8 lbl_1_data_200[0xC]; /* 0x200 */
extern u8 lbl_1_data_20C[0xC]; /* 0x20C */
extern u8 lbl_1_data_218[0xC]; /* 0x218 */
extern u8 lbl_1_data_224[0xC]; /* 0x224 */
extern u8 lbl_1_data_230[0xC]; /* 0x230 */
extern u8 lbl_1_data_23C[0xC]; /* 0x23C */
extern u8 lbl_1_data_248[0x8]; /* 0x248 */
extern u8 lbl_1_data_250[0x6]; /* 0x250 */
extern u8 lbl_1_data_256[0x6]; /* 0x256 */
extern u8 lbl_1_data_25C[0xA]; /* 0x25C */
extern u8 lbl_1_data_266[0x1B]; /* 0x266 */
extern u8 lbl_1_data_281[0x1F]; /* 0x281 */
extern u8 lbl_1_data_2A0[0xC]; /* 0x2A0 */
extern u8 lbl_1_data_2AC[0xC]; /* 0x2AC */
extern u8 lbl_1_data_2B8[0xC]; /* 0x2B8 */
extern u8 lbl_1_data_2C4[0xC]; /* 0x2C4 */
extern u8 lbl_1_data_2D0[0xC]; /* 0x2D0 */
extern u8 lbl_1_data_2DC[0xC]; /* 0x2DC */
extern u8 lbl_1_data_2E8[0xC]; /* 0x2E8 */
extern u8 lbl_1_data_2F4[0xC]; /* 0x2F4 */
extern u8 lbl_1_data_300[0xC]; /* 0x300 */
extern u8 lbl_1_data_30C[0x5]; /* 0x30C */
extern u8 lbl_1_data_311[0x5]; /* 0x311 */
extern u8 lbl_1_data_316[0x6]; /* 0x316 */
extern u8 lbl_1_data_31C[0x10]; /* 0x31C */
extern u8 lbl_1_data_32C[0x1B]; /* 0x32C */
extern u8 lbl_1_data_347[0x21]; /* 0x347 */
extern M781SNDVIEW lbl_1_data_368[16]; /* 0x368 */
extern M781RANGE lbl_1_data_428; /* 0x428 */
extern u8 lbl_1_data_438[0x1B]; /* 0x438 */
extern u8 lbl_1_data_453[0x1D]; /* 0x453 */
extern u8 lbl_1_data_470[0xC]; /* 0x470 */
extern u8 lbl_1_data_47C[0x8]; /* 0x47C */
extern u8 lbl_1_data_484[0x14]; /* 0x484 */
extern u8 lbl_1_data_498[0x15]; /* 0x498 */
extern u8 lbl_1_data_4AD[0x1A]; /* 0x4AD */
extern u8 lbl_1_data_4C7[0x1D]; /* 0x4C7 */
extern u8 lbl_1_data_4E4[0x5C]; /* 0x4E4 */
extern u8 lbl_1_data_540[0x20]; /* 0x540 */
extern u8 lbl_1_data_560[0xB]; /* 0x560 */
extern u8 lbl_1_data_56B[0xB]; /* 0x56B */
extern u8 lbl_1_data_576[0xB]; /* 0x576 */
extern u8 lbl_1_data_581[0xB]; /* 0x581 */
extern u8 lbl_1_data_58C[0xB]; /* 0x58C */
extern u8 lbl_1_data_597[0xB]; /* 0x597 */
extern u8 lbl_1_data_5A2[0xB]; /* 0x5A2 */
extern u8 lbl_1_data_5AD[0xB]; /* 0x5AD */
extern u8 lbl_1_data_5B8[0xB]; /* 0x5B8 */
extern u8 lbl_1_data_5C3[0xB]; /* 0x5C3 */
extern u8 lbl_1_data_5CE[0xB]; /* 0x5CE */
extern u8 lbl_1_data_5D9[0xB]; /* 0x5D9 */
extern u8 lbl_1_data_5E4[0xB]; /* 0x5E4 */
extern u8 lbl_1_data_5EF[0xB]; /* 0x5EF */
extern u8 lbl_1_data_5FA[0xB]; /* 0x5FA */
extern u8 lbl_1_data_605[0xB]; /* 0x605 */
extern u8 lbl_1_data_610[0xB]; /* 0x610 */
extern u8 lbl_1_data_61B[0xB]; /* 0x61B */
extern u8 lbl_1_data_626[0xB]; /* 0x626 */
extern u8 lbl_1_data_631[0xB]; /* 0x631 */
extern u8 lbl_1_data_63C[0xB]; /* 0x63C */
extern u8 lbl_1_data_647[0xB]; /* 0x647 */
extern u8 lbl_1_data_652[0xB]; /* 0x652 */
extern u8 lbl_1_data_65D[0xB]; /* 0x65D */
extern u8 lbl_1_data_668[0xB]; /* 0x668 */
extern u8 lbl_1_data_673[0xB]; /* 0x673 */
extern u8 lbl_1_data_67E[0xB]; /* 0x67E */
extern u8 lbl_1_data_689[0xB]; /* 0x689 */
extern u8 lbl_1_data_694[0xB]; /* 0x694 */
extern u8 lbl_1_data_69F[0xB]; /* 0x69F */
extern u8 lbl_1_data_6AA[0xB]; /* 0x6AA */
extern u8 lbl_1_data_6B5[0xB]; /* 0x6B5 */
extern u8 lbl_1_data_6C0[0xB]; /* 0x6C0 */
extern u8 lbl_1_data_6CB[0xB]; /* 0x6CB */
extern u8 lbl_1_data_6D6[0xB]; /* 0x6D6 */
extern u8 lbl_1_data_6E1[0xB]; /* 0x6E1 */
extern u8 lbl_1_data_6EC[0xB]; /* 0x6EC */
extern u8 lbl_1_data_6F7[0xB]; /* 0x6F7 */
extern u8 lbl_1_data_702[0xB]; /* 0x702 */
extern u8 lbl_1_data_70D[0xB]; /* 0x70D */
extern u8 lbl_1_data_718[0xB]; /* 0x718 */
extern u8 lbl_1_data_723[0xB]; /* 0x723 */
extern u8 lbl_1_data_72E[0xB]; /* 0x72E */
extern u8 lbl_1_data_739[0xB]; /* 0x739 */
extern u8 lbl_1_data_744[0xB]; /* 0x744 */
extern u8 lbl_1_data_74F[0xB]; /* 0x74F */
extern u8 lbl_1_data_75A[0xB]; /* 0x75A */
extern u8 lbl_1_data_765[0xB]; /* 0x765 */
extern u8 lbl_1_data_770[0xB]; /* 0x770 */
extern u8 lbl_1_data_77B[0xB]; /* 0x77B */
extern u8 lbl_1_data_786[0xB]; /* 0x786 */
extern u8 lbl_1_data_791[0xB]; /* 0x791 */
extern u8 lbl_1_data_79C[0xB]; /* 0x79C */
extern u8 lbl_1_data_7A7[0xB]; /* 0x7A7 */
extern u8 lbl_1_data_7B2[0xB]; /* 0x7B2 */
extern u8 lbl_1_data_7BD[0xB]; /* 0x7BD */
extern u8 lbl_1_data_7C8[0xB]; /* 0x7C8 */
extern u8 lbl_1_data_7D3[0xB]; /* 0x7D3 */
extern u8 lbl_1_data_7DE[0xB]; /* 0x7DE */
extern u8 lbl_1_data_7E9[0xB]; /* 0x7E9 */
extern u8 lbl_1_data_7F4[0xB]; /* 0x7F4 */
extern u8 lbl_1_data_7FF[0xB]; /* 0x7FF */
extern u8 lbl_1_data_80A[0xB]; /* 0x80A */
extern u8 lbl_1_data_815[0xB]; /* 0x815 */
extern u8 lbl_1_data_820[0xB]; /* 0x820 */
extern u8 lbl_1_data_82B[0xB]; /* 0x82B */
extern u8 lbl_1_data_836[0xB]; /* 0x836 */
extern u8 lbl_1_data_841[0xB]; /* 0x841 */
extern u8 lbl_1_data_84C[0xB]; /* 0x84C */
extern u8 lbl_1_data_857[0xB]; /* 0x857 */
extern u8 lbl_1_data_862[0xB]; /* 0x862 */
extern u8 lbl_1_data_86D[0xB]; /* 0x86D */
extern u8 lbl_1_data_878[0xB]; /* 0x878 */
extern u8 lbl_1_data_883[0xB]; /* 0x883 */
extern u8 lbl_1_data_88E[0xB]; /* 0x88E */
extern u8 lbl_1_data_899[0xB]; /* 0x899 */
extern u8 lbl_1_data_8A4[0xB]; /* 0x8A4 */
extern u8 lbl_1_data_8AF[0xB]; /* 0x8AF */
extern u8 lbl_1_data_8BA[0xB]; /* 0x8BA */
extern u8 lbl_1_data_8C5[0xB]; /* 0x8C5 */
extern u8 lbl_1_data_8D0[0xB]; /* 0x8D0 */
extern u8 lbl_1_data_8DB[0xB]; /* 0x8DB */
extern u8 lbl_1_data_8E6[0xB]; /* 0x8E6 */
extern u8 lbl_1_data_8F1[0xB]; /* 0x8F1 */
extern u8 lbl_1_data_8FC[0xB]; /* 0x8FC */
extern u8 lbl_1_data_907[0xB]; /* 0x907 */
extern u8 lbl_1_data_912[0xB]; /* 0x912 */
extern u8 lbl_1_data_91D[0xB]; /* 0x91D */
extern u8 lbl_1_data_928[0xB]; /* 0x928 */
extern u8 lbl_1_data_933[0xB]; /* 0x933 */
extern u8 lbl_1_data_93E[0xB]; /* 0x93E */
extern u8 lbl_1_data_949[0xB]; /* 0x949 */
extern u8 lbl_1_data_954[0xB]; /* 0x954 */
extern u8 lbl_1_data_95F[0xB]; /* 0x95F */
extern u8 lbl_1_data_96A[0xB]; /* 0x96A */
extern u8 lbl_1_data_975[0xB]; /* 0x975 */
extern u8 lbl_1_data_980[0xB]; /* 0x980 */
extern u8 lbl_1_data_98B[0xB]; /* 0x98B */
extern u8 lbl_1_data_996[0xB]; /* 0x996 */
extern u8 lbl_1_data_9A1[0xB]; /* 0x9A1 */
extern u8 lbl_1_data_9AC[0xB]; /* 0x9AC */
extern u8 lbl_1_data_9B7[0xB]; /* 0x9B7 */
extern u8 lbl_1_data_9C2[0xB]; /* 0x9C2 */
extern u8 lbl_1_data_9CD[0xB]; /* 0x9CD */
extern u8 lbl_1_data_9D8[0xB]; /* 0x9D8 */
extern u8 lbl_1_data_9E3[0xB]; /* 0x9E3 */
extern u8 lbl_1_data_9EE[0xB]; /* 0x9EE */
extern u8 lbl_1_data_9F9[0xB]; /* 0x9F9 */
extern u8 lbl_1_data_A04[0xB]; /* 0xA04 */
extern u8 lbl_1_data_A0F[0xB]; /* 0xA0F */
extern u8 lbl_1_data_A1A[0xB]; /* 0xA1A */
extern u8 lbl_1_data_A25[0xB]; /* 0xA25 */
extern u8 lbl_1_data_A30[0xB]; /* 0xA30 */
extern u8 lbl_1_data_A3B[0xB]; /* 0xA3B */
extern u8 lbl_1_data_A46[0xB]; /* 0xA46 */
extern u8 lbl_1_data_A51[0xB]; /* 0xA51 */
extern u8 lbl_1_data_A5C[0xB]; /* 0xA5C */
extern u8 lbl_1_data_A67[0xB]; /* 0xA67 */
extern u8 lbl_1_data_A72[0xB]; /* 0xA72 */
extern u8 lbl_1_data_A7D[0xB]; /* 0xA7D */
extern u8 lbl_1_data_A88[0xB]; /* 0xA88 */
extern u8 lbl_1_data_A93[0xB]; /* 0xA93 */
extern u8 lbl_1_data_A9E[0xB]; /* 0xA9E */
extern u8 lbl_1_data_AA9[0xB]; /* 0xAA9 */
extern u8 lbl_1_data_AB4[0xB]; /* 0xAB4 */
extern u8 lbl_1_data_ABF[0xB]; /* 0xABF */
extern u8 lbl_1_data_ACA[0xB]; /* 0xACA */
extern u8 lbl_1_data_AD5[0xB]; /* 0xAD5 */
extern u8 lbl_1_data_AE0[0xB]; /* 0xAE0 */
extern u8 lbl_1_data_AEB[0xB]; /* 0xAEB */
extern u8 lbl_1_data_AF6[0xB]; /* 0xAF6 */
extern u8 lbl_1_data_B01[0xB]; /* 0xB01 */
extern u8 lbl_1_data_B0C[0xB]; /* 0xB0C */
extern u8 lbl_1_data_B17[0xB]; /* 0xB17 */
extern u8 lbl_1_data_B22[0xB]; /* 0xB22 */
extern u8 lbl_1_data_B2D[0xB]; /* 0xB2D */
extern u8 lbl_1_data_B38[0xB]; /* 0xB38 */
extern u8 lbl_1_data_B43[0xB]; /* 0xB43 */
extern u8 lbl_1_data_B4E[0xB]; /* 0xB4E */
extern u8 lbl_1_data_B59[0xB]; /* 0xB59 */
extern u8 lbl_1_data_B64[0xB]; /* 0xB64 */
extern u8 lbl_1_data_B6F[0xB]; /* 0xB6F */
extern u8 lbl_1_data_B7A[0xB]; /* 0xB7A */
extern u8 lbl_1_data_B85[0xB]; /* 0xB85 */
extern u8 lbl_1_data_B90[0xB]; /* 0xB90 */
extern u8 lbl_1_data_B9B[0xB]; /* 0xB9B */
extern u8 lbl_1_data_BA6[0xB]; /* 0xBA6 */
extern u8 lbl_1_data_BB1[0xB]; /* 0xBB1 */
extern u8 lbl_1_data_BBC[0xB]; /* 0xBBC */
extern u8 lbl_1_data_BC7[0xB]; /* 0xBC7 */
extern u8 lbl_1_data_BD2[0xB]; /* 0xBD2 */
extern u8 lbl_1_data_BDD[0xB]; /* 0xBDD */
extern u8 lbl_1_data_BE8[0xB]; /* 0xBE8 */
extern u8 lbl_1_data_BF3[0xB]; /* 0xBF3 */
extern u8 lbl_1_data_BFE[0xB]; /* 0xBFE */
extern u8 lbl_1_data_C09[0xB]; /* 0xC09 */
extern u8 lbl_1_data_C14[0xB]; /* 0xC14 */
extern u8 lbl_1_data_C1F[0xB]; /* 0xC1F */
extern u8 lbl_1_data_C2A[0xB]; /* 0xC2A */
extern u8 lbl_1_data_C35[0xB]; /* 0xC35 */
extern u8 lbl_1_data_C40[0xB]; /* 0xC40 */
extern u8 lbl_1_data_C4B[0xB]; /* 0xC4B */
extern u8 lbl_1_data_C56[0xB]; /* 0xC56 */
extern u8 lbl_1_data_C61[0xB]; /* 0xC61 */
extern u8 lbl_1_data_C6C[0xB]; /* 0xC6C */
extern u8 lbl_1_data_C77[0xB]; /* 0xC77 */
extern u8 lbl_1_data_C82[0xB]; /* 0xC82 */
extern u8 lbl_1_data_C8D[0xB]; /* 0xC8D */
extern u8 lbl_1_data_C98[0xB]; /* 0xC98 */
extern u8 lbl_1_data_CA3[0xB]; /* 0xCA3 */
extern u8 lbl_1_data_CAE[0xB]; /* 0xCAE */
extern u8 lbl_1_data_CB9[0xB]; /* 0xCB9 */
extern u8 lbl_1_data_CC4[0xB]; /* 0xCC4 */
extern u8 lbl_1_data_CCF[0xB]; /* 0xCCF */
extern u8 lbl_1_data_CDA[0xB]; /* 0xCDA */
extern u8 lbl_1_data_CE5[0xB]; /* 0xCE5 */
extern u8 lbl_1_data_CF0[0xB]; /* 0xCF0 */
extern u8 lbl_1_data_CFB[0xB]; /* 0xCFB */
extern u8 lbl_1_data_D06[0xB]; /* 0xD06 */
extern u8 lbl_1_data_D11[0xB]; /* 0xD11 */
extern u8 lbl_1_data_D1C[0xB]; /* 0xD1C */
extern u8 lbl_1_data_D27[0xB]; /* 0xD27 */
extern u8 lbl_1_data_D32[0xB]; /* 0xD32 */
extern u8 lbl_1_data_D3D[0xB]; /* 0xD3D */
extern u8 lbl_1_data_D48[0xB]; /* 0xD48 */
extern u8 lbl_1_data_D53[0xB]; /* 0xD53 */
extern u8 lbl_1_data_D5E[0xB]; /* 0xD5E */
extern u8 lbl_1_data_D69[0xB]; /* 0xD69 */
extern u8 lbl_1_data_D74[0xB]; /* 0xD74 */
extern u8 lbl_1_data_D7F[0xB]; /* 0xD7F */
extern u8 lbl_1_data_D8A[0xB]; /* 0xD8A */
extern u8 lbl_1_data_D95[0xB]; /* 0xD95 */
extern u8 lbl_1_data_DA0[0xB]; /* 0xDA0 */
extern u8 lbl_1_data_DAB[0xB]; /* 0xDAB */
extern u8 lbl_1_data_DB6[0xB]; /* 0xDB6 */
extern u8 lbl_1_data_DC1[0xB]; /* 0xDC1 */
extern u8 lbl_1_data_DCC[0x310]; /* 0xDCC */
extern u8 lbl_1_data_10DC[0x28]; /* 0x10DC */
extern u8 lbl_1_data_1104[0x1D]; /* 0x1104 */
extern u8 lbl_1_data_1121[0x1F]; /* 0x1121 */
extern u8 lbl_1_data_1140[0x38]; /* 0x1140 */
extern u8 lbl_1_data_1178[0x10]; /* 0x1178 */
extern u8 lbl_1_data_1188[0x10]; /* 0x1188 */
extern u8 lbl_1_data_1198[0x1]; /* 0x1198 */
extern u8 lbl_1_data_1199[0x1]; /* 0x1199 */
extern u8 lbl_1_data_119A[0x1]; /* 0x119A */
extern u8 lbl_1_data_119B[0x1]; /* 0x119B */
extern u8 lbl_1_data_119C[0x15]; /* 0x119C */
extern u8 lbl_1_data_11B1[0x1A]; /* 0x11B1 */
extern u8 lbl_1_data_11CB[0x1B]; /* 0x11CB */
extern u8 lbl_1_data_11E6[0x22]; /* 0x11E6 */
extern u8 lbl_1_data_1208[0x10]; /* 0x1208 */
extern u8 lbl_1_data_1218[0xC]; /* 0x1218 */
extern u8 lbl_1_data_1224; /* 0x1224 */
extern u8 lbl_1_data_1225; /* 0x1225 */
extern u8 lbl_1_data_1226; /* 0x1226 */
extern u8 lbl_1_data_1227; /* 0x1227 */
extern u8 lbl_1_data_1228[0x1D]; /* 0x1228 */
extern u8 lbl_1_data_1245[0x1A]; /* 0x1245 */
extern u8 lbl_1_data_125F[0x21]; /* 0x125F */
extern GAMESHELLVTBL ShellBaseVtbl; /* 0x1280 */
extern u8 lbl_1_data_12E8[0x1]; /* 0x12E8 */
extern u8 lbl_1_data_12EA[0x2]; /* 0x12EA */
extern u8 lbl_1_data_12EC[0x15]; /* 0x12EC */
extern u8 lbl_1_data_1301[0x1A]; /* 0x1301 */
extern u8 lbl_1_data_131B[0x1D]; /* 0x131B */
extern u8 lbl_1_data_1338[0x4]; /* 0x1338 */
extern u8 lbl_1_data_133C[0x10]; /* 0x133C */
extern u8 lbl_1_data_134C[0x1D]; /* 0x134C */
extern u8 lbl_1_data_1369[0x1A]; /* 0x1369 */
extern u8 lbl_1_data_1383[0x1D]; /* 0x1383 */
extern void *lbl_1_data_13A0[4]; /* 0x13A0 */
extern u8 lbl_1_data_13B0[0xB]; /* 0x13B0 */
extern u8 lbl_1_data_13BB[0x19]; /* 0x13BB */
extern u8 lbl_1_data_13D4[0x3D]; /* 0x13D4 */
extern u8 lbl_1_data_1411[0x10]; /* 0x1411 */
extern s32 lbl_1_bss_0; /* 0x0 */
extern s32 lbl_1_bss_4; /* 0x4 */
extern s32 lbl_1_bss_8; /* 0x8 */
extern GAMESHELL *ShellInst; /* 0xC */
extern s32 lbl_1_bss_10; /* 0x10 */
extern s32 lbl_1_bss_14; /* 0x14 */
extern s32 lbl_1_bss_18; /* 0x18 */
extern f32 lbl_1_bss_20[9]; /* 0x20 */
extern u8 lbl_1_bss_44[0x1]; /* 0x44 */
extern u8 lbl_1_bss_45[0x1]; /* 0x45 */
extern u8 lbl_1_bss_46; /* 0x46 */
extern s32 lbl_1_bss_48[8]; /* 0x48: character slot per position */
extern M781ENT *lbl_1_bss_68[8]; /* 0x68: the 8 entities */
extern M781ARENA *lbl_1_bss_88; /* 0x88 */
extern M781MODEL *lbl_1_bss_8C; /* 0x8C: template model for the spark effect */
extern M781STATE *lbl_1_bss_90; /* 0x90 */
extern u8 lbl_1_bss_94[0x2]; /* 0x94 */
extern M781POSE *lbl_1_bss_98; /* 0x98 */
extern M781POSE *lbl_1_bss_9C; /* 0x9C */
extern s32 lbl_1_bss_A0; /* 0xA0 */
extern s8 lbl_1_bss_A4; /* 0xA4 */
extern s32 lbl_1_bss_A8; /* 0xA8: live spark effect count */
extern s32 lbl_1_bss_AC; /* 0xAC */
extern M781REG *lbl_1_bss_B0; /* 0xB0 */
extern f32 lbl_1_bss_B8; /* 0xB8: fall radius, set on first use (guard bss_BC) */
extern s8 lbl_1_bss_BC; /* 0xBC */
extern s32 lbl_1_bss_C0; /* 0xC0: round-end code (fn_1_4B0C) */
extern s32 *lbl_1_bss_C4; /* 0xC4: entity pointer array of the last AI tick */
extern s32 lbl_1_bss_C8; /* 0xC8: its count */
extern u8 lbl_1_bss_CC[0xC]; /* 0xCC */
extern M781GVEC lbl_1_bss_D8; /* 0xD8: entity list used by fn_1_5B34 */
extern s32 lbl_1_bss_E8; /* 0xE8: pivot offset cycling -4..4 */
extern s8 lbl_1_bss_EC; /* 0xEC: offset initialised */
extern M781TREE *lbl_1_bss_F0; /* 0xF0 */
extern OPHEAP *lbl_1_bss_F8; /* 0xF8 */
extern void **lbl_1_bss_100; /* 0x100: head of the global destructor chain (node: next, dtor, object) */
extern M781FOCUS *lbl_1_bss_108; /* 0x108 */
extern u8 lbl_1_bss_10C[0x4]; /* 0x10C */
extern EVHUB *lbl_1_bss_110; /* 0x110: event hub singleton */
extern void *lbl_1_bss_114; /* 0x114 */
extern s32 ShellTimeA; /* 0x118 */
extern s32 ShellTimeB; /* 0x11C */
extern s32 ShellTimeC; /* 0x120 */
extern u8 ShellExitNormal; /* 0x124 */
extern u8 ShellNoFade; /* 0x125 */
extern u8 lbl_1_bss_128; /* 0x128: default attr 0x4000 for new models */
extern u8 lbl_1_bss_129; /* 0x129: default attrs 0x40000040 + 0x40000001 */
extern u8 lbl_1_bss_12A[0x6]; /* 0x12A */
extern M781MT lbl_1_bss_130; /* 0x130 */
extern u8 lbl_1_bss_AF8[0x1]; /* 0xAF8 */
extern u8 lbl_1_bss_AF9[0x1]; /* 0xAF9 */
extern u8 lbl_1_bss_AFA[0x1]; /* 0xAFA */
extern u8 lbl_1_bss_AFB[0x1]; /* 0xAFB */
extern u8 lbl_1_bss_AFC[0x1]; /* 0xAFC */
extern u8 lbl_1_bss_AFD[0x7]; /* 0xAFD */
extern u8 lbl_1_bss_B04[0x1]; /* 0xB04 */
extern u8 lbl_1_bss_B05[0x1]; /* 0xB05 */
extern u8 lbl_1_bss_B08[0x1]; /* 0xB08 */

/* Functions in address order. Signatures are inferred from argument/return register use. */
void ObjectSetup(void);
void fn_1_60(void);
f64 SecToFramesF(f64 sec);
s32 SecToFrames(s32 sec);
M781STATE *fn_1_FC(M781STATE *thisP);
void fn_1_19C(M781STATE *thisP);
void fn_1_810(void);
f32 fn_1_A48(f32 t);
void fn_1_AA0(M781STATE *thisP);
M781INTVEC *fn_1_C28(M781INTVEC *thisP, s16 del);
M781INTVEC *fn_1_CBC(M781INTVEC *thisP, s16 del);
void *fn_1_D48(M781STATE *thisP, s16 del);
M781GAME *fn_1_F48(M781GAME *game);
void *fn_1_10D8(M781GAME *thisP, s16 del);
void fn_1_1338(void);
void fn_1_15BC(M781GAME *thisP);
s32 fn_1_17D4(void);
s32 fn_1_1864(void);
s32 fn_1_1A3C(void);
void fn_1_1CD0(M781GAME *thisP);
void fn_1_244C(void);
void fn_1_2470(Vec *pos);
void *fn_1_2564(M781MODEL *thisP, s16 del);
void *fn_1_25C4(M781FX *thisP, s16 del);
void fn_1_2668(M781FX *thisP);
M781OWNER *fn_1_26D4(M781OWNER *thisP, s16 del);
M781OWNER *fn_1_2750(M781OWNER *thisP, s16 del);
void *fn_1_27CC(M781OWNER2 *thisP, s16 del);
void *fn_1_2848(M781STATEHOLDER *holder, s16 del);
void *fn_1_2A5C(M781BUFHOLDER *thisP, s16 del);
void fn_1_2AE0(M781TWEEN *t, f32 to, s32 mode);
void fn_1_2B24(M781TWEEN *t, f32 from, f32 to, s32 limit);
f32 fn_1_2B58(M781TWEEN *r);
void fn_1_2C38(void);
asm void fn_1_2C6C(void);
asm void fn_1_2C74(void);
f32 fn_1_2C7C(f32 frames);
M781ENT *fn_1_2C94(M781ENT *thisP, M781CHROBJ *holder, s32 index);
f32 fn_1_360C(f64 a, f64 b);
f64 fn_1_36C4(f64 a, f64 b, f64 limit);
void fn_1_3828(M781ENT *thisP);
void fn_1_3C60(M781ENT *thisP);
void fn_1_3EF8(M781ENT *thisP);
void fn_1_3F88(M781ENT *thisP);
void fn_1_4170(register M781ENT *thisP);
void fn_1_4244(M781ENT *e);
void fn_1_42D0(M781ENT *thisP);
void fn_1_4760(void);
void fn_1_4764(void);
void fn_1_4768(void);
void fn_1_476C(void);
void fn_1_4770(M781ENT *thisP);
void fn_1_4838(M781ENT *thisP);
void fn_1_4B08(void);
void fn_1_4B0C(s32 a0);
void fn_1_4B48(M781ENT *thisP);
void fn_1_4C40(M781ENT *thisP);
void fn_1_4EB8(void);
void fn_1_4EBC(M781ENT *e, f32 t);
void fn_1_4F18(void);
void fn_1_4F54(void);
M781INTVEC *fn_1_5044(M781INTVEC *thisP, s16 del);
M781INTVEC *fn_1_50D8(M781INTVEC *thisP, s16 del);
void fn_1_5164(void);
void fn_1_55D4(void);
void fn_1_5B34(void);
void fn_1_5BEC(void);
s32 fn_1_5CA8(M781ENT *a, M781ENT *b);
void *fn_1_5CE4(M781ENT *thisP, s16 del);
void *fn_1_5E10(void **thisP, s16 del);
M781SETPAIR *fn_1_5E64(M781SETPAIR *p, s16 del);
SPRBMAP *fn_1_5EF8(SPRBMAP *m, s16 del);
void fn_1_5F7C(void *unused, void *ptr, s32 flag);
void fn_1_5FA4(void *m, void *pair);
M781VEC *fn_1_5FA8(M781VEC *thisP, s16 del);
SPRBPAIR *fn_1_6024(SPRBMAP *m, s32 *key);
void fn_1_618C(SPRBNODE **out, SPRBMAP *m, s32 *key);
void fn_1_6298(SPRBMAP *m, SPRBNODE *n);
void *fn_1_66F8(void *p);
void fn_1_6700(void *a);
M781TREE *fn_1_6704(M781TREE *thisP, u8 *flag, u8 *flag2);
SPRBNODE *fn_1_6744(SPRBMAP *m, SPRBNODE *parent, u8 left, u8 upd, SPRBPAIR *pair);
void fn_1_68F4(SPRNODE *x, SPRNODE *root);
void fn_1_6D34(SPRNODE *x, SPRNODE **root);
void fn_1_6DFC(SPRNODE *x, SPRNODE **root);
void fn_1_6EC4(void);
M781INTVEC *fn_1_6F38(M781INTVEC *thisP, s16 del);
M781INTVEC *fn_1_6FCC(M781INTVEC *thisP, s16 del);
void VecInsert(M781INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
void fn_1_7410(void *a);
void fn_1_7414(void *a);
M781FSM *fn_1_7418(M781FSM *thisP, M781ENT *ent);
M781SETPAIR *fn_1_7BB4(M781SETPAIR *p, s16 del);
SPRBMAP *fn_1_7C48(SPRBMAP *m, s16 del);
/* C++ bool functions (no mask on the returned compare); C callers still mask the result. */
#pragma cplusplus on
extern "C" bool fn_1_7CCC(M781FSM *f, M781ENT *other);
#pragma cplusplus reset
M781ENT *fn_1_7ED0(M781FSM *f);
M781ENT *fn_1_8154(M781FSM *f);
void fn_1_8260(M781FSM *f);
#pragma cplusplus on
extern "C" bool fn_1_82D4(M781FSM *f);
#pragma cplusplus reset
s32 fn_1_8430(void);
#pragma cplusplus on
extern "C" bool fn_1_8438(M781FSM *f);
#pragma cplusplus reset
void fn_1_8768(void);
void fn_1_876C(M781FSM *thisP);
void fn_1_8D94(void);
void fn_1_8D98(void);
void fn_1_8D9C(M781FSM *thisP);
void fn_1_8FD4(void);
void fn_1_8FD8(void);
void fn_1_8FDC(void);
void fn_1_8FE0(void);
void fn_1_8FE4(M781FSM *thisP);
void fn_1_9044(M781FSM *thisP);
void fn_1_9498(void);
void fn_1_949C(M781ACC *thisP, Vec *v, f32 s);
void fn_1_94F4(M781ENT *e);
s32 fn_1_9764(f32 *out, Vec *p0, Vec *p1, f32 r0, Vec *q0, Vec *q1, f32 r1);
M781VEC *fn_1_9A58(M781VEC *thisP, s16 del);
SPRBPAIR *fn_1_9AD4(SPRBMAP *m, s32 *key);
void fn_1_9C3C(SPRBNODE **out, SPRBMAP *m, s32 *key);
void fn_1_9D48(SPRBMAP *m, SPRBNODE *n);
void *fn_1_A1A8(void *p);
void fn_1_A1B0(void *a);
M781TREE *fn_1_A1B4(M781TREE *thisP, u8 *flag, u8 *flag2);
SPRBNODE *fn_1_A1F4(SPRBMAP *m, SPRBNODE *parent, u8 left, u8 upd, SPRBPAIR *pair);
void fn_1_A3A4(void *a);
void fn_1_A3A8(void *a);
void fn_1_A3AC(void *unused, void *ptr, s32 flag);
void fn_1_A3D4(void *m, void *pair);
M781SMOBJ *fn_1_A3D8(M781SMOBJ *thisP, M781MODEL *mdlMtx, M781MODEL *mdlPos);
M781EVPAIR *fn_1_AA38(M781EVPAIR *thisP, s16 del);
SPRBMAP *fn_1_AACC(SPRBMAP *m, s16 del);
M781SMOBJ *fn_1_AB50(M781SMOBJ *thisP, s16 del);
void fn_1_AC08(register M781SMOBJ *thisP);
void fn_1_ACDC(register M781SMOBJ *thisP);
void fn_1_ADB0(register M781SMOBJ *thisP);
void fn_1_AE84(M781SMOBJ *thisP, f32 sec, f32 ang);
void fn_1_B038(M781SMOBJ *thisP);
s32 fn_1_B2E8(M781ARENA *a, Vec *p);
f32 fn_1_B360(f32 t);
void fn_1_B3B8(M781SMOBJ *thisP);
void fn_1_B410(M781SMOBJ *thisP);
void fn_1_B500(void);
void fn_1_B504(M781SMOBJ *thisP);
void fn_1_B554(M781SMOBJ *thisP);
void fn_1_B788(void);
void fn_1_B78C(M781SMOBJ *thisP);
void fn_1_B828(void);
void fn_1_B82C(void);
M781VEC *fn_1_B830(M781VEC *thisP, s16 del);
SPRBPAIR *fn_1_B8AC(SPRBMAP *m, s32 *key);
void fn_1_BA14(SPRBNODE **out, SPRBMAP *m, s32 *key);
void fn_1_BB20(SPRBMAP *m, SPRBNODE *n);
void *fn_1_BF80(void *p);
void *fn_1_BF88(void *a);
M781TREE *fn_1_BF8C(M781TREE *thisP, u8 *flag, u8 *flag2);
SPRBNODE *fn_1_BFCC(SPRBMAP *m, SPRBNODE *parent, u8 left, u8 upd, SPRBPAIR *pair);
f32 SecToFramesF32(f32 sec);
void fn_1_C190(void *a);
void fn_1_C194(void *a);
void fn_1_C198(void *alloc, void *ptr, s32 n);
void fn_1_C1C0(void *alloc, void *p);
void fn_1_C1C4(s32 *arr, s32 n);
void fn_1_C278(s32 *out);
void fn_1_C354(s32 *out);
void fn_1_C430(s32 *out);
void fn_1_C50C(s32 *out);
void fn_1_C5C8(s32 *first, s32 *last);
void fn_1_C82C(s32 *a, s32 *b, s32 *c);
s32 *fn_1_C91C(s32 *first, s32 *last, M781CMP *cmp);
s32 *fn_1_CC48(s32 *first, s32 *last, M781CMP *cmp);
void fn_1_D030(s32 *first, s32 *last);
HU3D_CAMERA *fn_1_D0D0(u16 mask);
M781SNDVIEW *fn_1_D134(u16 mask);
f32 fn_1_D198(Vec *pos, Vec *out, HU3D_CAMERA *cam, M781SNDVIEW *view);
s32 fn_1_D2EC(f32 dist);
s16 fn_1_D3E0(f32 *x, s32 *range);
void fn_1_D4D0(s32 id);
void fn_1_D4F8(s32 id);
void fn_1_D520(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_D54C(void);
void fn_1_D550(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_D5B0(s32 layout);
s32 fn_1_D9D8(u16 mask, Vec *pos);
s16 fn_1_DB5C(u16 mask, Vec *pos);
void fn_1_DDF4(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_E1D4(u16 mask, s32 id, Vec *pos);
void fn_1_E494(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_E75C(u16 mask, s32 id, Vec *pos);
void fn_1_EB54(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_EF54(u16 mask, s32 id, Vec *pos);
void fn_1_F224(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_F4E4(u16 mask, s32 id, Vec *pos);
void fn_1_F684(u16 mask, s32 charNo, Vec *pos);
void fn_1_F81C(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_FC68(s32 id, s16 pitch);
void fn_1_FCA0(void);
SPRCACHE *fn_1_FD20(SPRCACHE *m, s16 del);
void fn_1_FDA4(void);
ANIMDATA *fn_1_FE40(s32 id);
void fn_1_FF00(void);
void fn_1_FF80(void);
void fn_1_1001C(s32 *ids, s32 count);
ANIMDATA *fn_1_1010C(s32 id);
void fn_1_101E8(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
M781VEC *fn_1_10330(M781VEC *thisP, s16 del);
SPRPAIR *fn_1_103AC(SPRCACHE *m, s32 *key);
void fn_1_104D4(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_105E0(SPRCACHE *m, SPRNODE *n);
void *fn_1_10A40(void *p);
void fn_1_10A48(void *a);
M781TREE *fn_1_10A4C(M781TREE *thisP, u8 *flag, u8 *flag2);
SPRNODE *fn_1_10A8C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void *fn_1_10BF4(void *thisP, s16 del);
void fn_1_10C50(void *a);
void fn_1_10C54(void *a);
void fn_1_10C58(void *unused, void *ptr, s32 n);
void fn_1_10C80(void *alloc, void *p);
void *fn_1_10C84(s32 size);
void fn_1_10D08(void);
void fn_1_10DD4(void *obj, void *dtor, void **node);
void fn_1_10DFC(void);
u8 fn_1_10E5C(M781DELEGATE *m);
u8 fn_1_10E8C(M781DELEGATE *a, M781DELEGATE *b);
asm void fn_1_10EC8(void);
asm void fn_1_10EFC(void);
asm void __ptmf_scall(void);
asm void fn_1_10F58(void);
M781DELEGATE *fn_1_10F80(s32 adj, M781DELEGATE *src, M781DELEGATE *dst);
void *OpNew(u32 size);
void *fn_1_11024(u32 size);
void OpDelete(void *obj);
void fn_1_11108(void *ptr);
void *fn_1_1116C(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_11200(void *mem, s32 size);
void fn_1_11250(OPHEAP *h, void *ptr);
void fn_1_11334(OPHEAP *h, HEAPBLK *blk);
void fn_1_11378(OPHEAP *h, void *base0, s32 size);
void *fn_1_113F0(OPHEAP *h, u32 n);
HEAPBLK *fn_1_11458(OPHEAP *h, s32 size);
void fn_1_114B0(M781LOOK *look, f32 pitch, f32 yaw);
void fn_1_11574(M781LOOK *look, f32 pitch);
void fn_1_117CC(M781LOOK *look, f32 roll);
void fn_1_11838(M781LOOK *look);
void fn_1_11894(M781LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_1193C(M781LOOK *look, Mtx m);
void fn_1_11990(M781LOOK *look, Vec *v);
void fn_1_119F8(M781LOOK *look, Vec *d);
void fn_1_11A4C(M781LOOK *look);
void fn_1_11AE0(M781LOOK *look, Vec *pos);
void fn_1_11B4C(M781LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_11C04(M781CAMENT *e, u16 bit);
void fn_1_11C44(M781CAMENT *e, u16 bit);
void fn_1_11C84(M781LOOK *look);
f32 fn_1_11CBC(M781LOOK *look, void *b, M781GVEC *list);
M781SOLVE *fn_1_11D88(M781SOLVE *s, s16 del);
M781INTVEC *fn_1_11E54(M781INTVEC *thisP, s16 del);
M781INTVEC *fn_1_11EE8(M781INTVEC *thisP, s16 del);
f32 fn_1_11F74(M781LOOK *look, void *b, void *target);
void fn_1_120B0(M781SOLVE *s, M781LOOK *look, void *b, M781GVEC *arr);
s32 fn_1_12140(M781SOLVE *s, M781LOOK *look, M781GVEC *arr);
void fn_1_12308(M781SOLVE *s, void *b);
void fn_1_124A8(M781SOLVE *s);
void fn_1_12780(M781SOLVE *s);
void fn_1_12854(M781SOLVE *s, void *b);
void fn_1_12B64(M781SOLVE *s, M781LOOK *look);
void fn_1_12C2C(M781VPORT *vp);
void fn_1_12CC0(M781VPORT *v, u16 bit);
void fn_1_12D38(M781VPORT *v, u16 bit);
void *fn_1_12D90(void *thisP, s16 del);
void *fn_1_12DF0(void *thisP, s16 del);
void fn_1_12E48(M781GVEC *v, u32 n, s32 *valp);
void fn_1_12F40(M781GVEC *v, u32 n);
void fn_1_13074(M781GVEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_13668(M781GVEC *v, u32 n);
void fn_1_1388C(M781GVEC *v);
M781GVEC *fn_1_138E8(M781GVEC *v, s16 del);
void fn_1_1398C(M781LOOK *look, M781POSE *pose);
void fn_1_13A2C(M781LOOK *look, M781POSE *pose);
void fn_1_13A90(M781LOOK *out, M781POSE *a, M781POSE *b, f32 t);
void fn_1_13BA0(M781LOOK *out, M781LOOK *a, M781LOOK *b, f32 t);
M781FOCUS *fn_1_13D10(M781FOCUS *p, s32 v);
M781FOCUS *fn_1_13D88(M781FOCUS *p, M781FOCUS *src);
M781FOCUS *fn_1_13DCC(M781FOCUS *p, f32 *v, s32 val);
M781FOCUS *fn_1_13E60(M781FOCUS *p, Vec *v, s32 val);
void fn_1_13EFC(M781FOCUS *dst, M781FOCUS *src);
void fn_1_13F64(f32 *dst, f32 *src);
void fn_1_13F88(f32 *dst, f32 *src);
void *fn_1_13FA4(void *p, s16 del);
void fn_1_13FF8(M781INTVEC *vec, s32 id);
void fn_1_140B8(M781INTVEC *vec, s32 id);
void fn_1_14178(M781FOCUS *p);
void fn_1_14198(M781FOCUS *p);
void fn_1_141D4(M781FOCUS *p, s32 v);
void fn_1_141E4(M781FOCUS *p);
void fn_1_141F8(M781FOCUS *p);
void fn_1_1420C(M781FOCUS *p);
void fn_1_14220(M781FOCUS *p);
M781CAMMOTION *fn_1_14234(M781CAMMOTION *thisP, s32 dataNum, u16 bit);
M781CAMMOTION *fn_1_142CC(M781CAMMOTION *thisP, s16 del);
void fn_1_1435C(M781CAMMOTION *thisP, u16 bit);
void fn_1_143E8(M781CAMMOTION *thisP, u16 bit);
void fn_1_14444(M781CAMMOTION *thisP);
s32 fn_1_14498(M781CAMMOTION *thisP);
f32 fn_1_144CC(M781CAMMOTION *thisP);
void fn_1_14544(M781CAMMOTION *thisP);
asm void fn_1_145A4(void);
asm void fn_1_145AC(void);
M781MODEL *fn_1_145B4(M781MODEL *thisP, s16 del);
M781CHAR *fn_1_1460C(M781CHAR *c, s32 id, s32 arg);
void *fn_1_14698(void *thisP, s16 del);
void *fn_1_146F8(void *thisP, s16 del);
void fn_1_14750(M781CHAR *c);
M781CHAR *fn_1_147A8(M781CHAR *c, s16 del);
void fn_1_148BC(M781CHAR *c, s16 del, s32 id);
void fn_1_14900(M781CHAR *c, u32 key);
void fn_1_14990(M781CHAR *c, u32 *keys, s32 n);
void fn_1_14A48(M781CHAR *c, u32 key, u32 attr);
void fn_1_14B18(M781CHAR *c, u32 anim, f32 a, f32 b, s32 flags);
void fn_1_14C08(M781CHAR *c, u32 key, u16 attr);
void fn_1_14C44(M781CHAR *c, f32 time);
f32 fn_1_14C80(M781CHAR *c);
f32 fn_1_14CEC(M781CHAR *c);
u8 fn_1_14D20(M781CHAR *c);
s32 fn_1_14D64(M781CHAR *c);
void fn_1_14DA0(M781CHAR *c, u32 key);
void fn_1_14DF4(M781CHAR *c);
void fn_1_14E3C(M781CHAR *c);
u32 fn_1_14E84(M781MOTENT *e, u32 key);
s16 fn_1_14E98(M781CHAR *c, u32 key);
void fn_1_1502C(M781MOTENT *it, M781MOTENT *last, M781KILLFN *f);
void fn_1_150A4(M781INTVEC *v, M781MOTENT *pos, u32 n, M781MOTENT *val);
M781GVEC *fn_1_156DC(M781GVEC *v, s16 del);
void fn_1_15768(M781INTVEC *v);
void fn_1_157C4(void);
void fn_1_157C8(void);
M781LOOKEX *fn_1_157CC(M781LOOKEX *thisP);
void fn_1_15830(M781LOOKEX *look, s32 a, s32 b);
void fn_1_15834(M781LOOK *dst, M781LOOK *src);
void *fn_1_15894(EVHUB *p);
void *fn_1_1594C(void *p, s16 del);
void *fn_1_159B4(void *thisP, s16 del);
void *fn_1_15A14(void *thisP, s16 del);
EVMAP *fn_1_15A6C(EVMAP *m, s16 del);
u8 *fn_1_15AF0(u8 *p, s16 del);
void fn_1_15BBC(EVMAP *m, s32 key, M781FUNCTOR *f);
EVPAIR *fn_1_15D68(EVPAIR *p, s16 del);
EVPAIR *fn_1_15DFC(EVPAIR *p, s16 del);
void fn_1_15E90(EVMAP *m, M781FUNCTOR *f);
void *fn_1_15F20(void *self);
void *fn_1_15FF4(void *self, s16 del);
void fn_1_160F8(void);
void fn_1_161C8(EVHUB *hub, M781QMSG *msg);
s32 fn_1_16390(M781FUNCTOR *f, void *arg);
void fn_1_163D0(M781QMSG *msg, f32 delay);
void fn_1_1664C(u32 *obj);
void *fn_1_16668(void *p, s16 del);
void fn_1_16754(void *f, s32 key);
void fn_1_167A8(s32 a, s32 b, s32 *c, f32 delay);
void fn_1_16A6C(s32 a, s32 b, f32 delay);
M781VEC *fn_1_16D24(M781VEC *thisP, s16 del);
M781VEC *fn_1_16DA0(M781VEC *thisP, s16 del);
u8 fn_1_16E1C(FNSET *s, M781FUNCTOR **key);
void fn_1_16EB8(EVNODE **out, EVMAP *m, s32 *key);
void fn_1_16FC4(void *itp);
void fn_1_1707C(EVMAP *m, EVNODE *n);
void *fn_1_17844(void *p);
void *fn_1_1784C(void *a);
void *fn_1_17850(void *p);
void *fn_1_17858(void *a);
void fn_1_1785C(EVINS *out, EVMAP *m, EVPAIR *pair);
M781TREE *fn_1_179B0(M781TREE *thisP, u8 *flag, u8 *flag2);
void fn_1_179F0(FNSET *s, FNNODE *n);
void fn_1_17E50(FNINS *out, FNSET *s, M781FUNCTOR **key);
FNSET *fn_1_17F8C(FNSET *dst, FNSET *src);
void fn_1_18090(FNSET *s, u8 *a, u8 *b);
void fn_1_180D0(FNNODE **out, FNSET *s, M781FUNCTOR **key);
EVNODE *fn_1_181B8(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_182F8(FNSET *s, FNNODE *parent, u8 left, u8 upd, M781FUNCTOR **key);
FNNODE *fn_1_18444(FNSET *dst, FNNODE *src);
void fn_1_18B34(u32 *p, u8 red);
void fn_1_18B60(FNNODE *n, u8 red);
u8 fn_1_18B8C(FNNODE *n);
void fn_1_18BBC(u32 *p, u32 v);
void fn_1_18BD0(FNSET *s, FNNODE **it);
void fn_1_18D0C(SPRNODE *n, SPRNODE *root);
EVPAIR *fn_1_19AEC(EVPAIR *out, s32 key, FNSET *set);
FNSET *fn_1_19B44(FNSET *m, s16 del);
void *fn_1_19BC8(void *thisP, s16 del);
void *fn_1_19C24(void **thisP, s16 del);
void fn_1_19C7C(void *a);
void fn_1_19C80(void *a);
void *fn_1_19C84(void *a);
void fn_1_19C88(void *a);
void fn_1_19C8C(void *a);
void fn_1_19C90(void *unused, void *ptr, s32 n);
void fn_1_19CB8(void *a, void *b);
void fn_1_19CBC(void *unused, void *ptr, s32 n);
void fn_1_19CE4(void *alloc, EVPAIR *elem);
void fn_1_19D10(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_19D64(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_19DB0(FNSET *dst, FNSET *src);
void fn_1_19DEC(void *alloc, s32 *dst, s32 *src);
void *fn_1_19E20(void *alloc, u32 n, void *hint);
M781GVEC *fn_1_19E84(M781GVEC *v, s16 del);
void fn_1_19F10(M781GVEC *vp);
void fn_1_19F6C(M781GVEC *qv, M781QENT *first, M781QENT *last, u8 *a);
void fn_1_1A0EC(M781GVEC *v, M781QENT *pos, s32 n, M781QENT *ent);
void fn_1_1A7F0(M781PQ *q);
void fn_1_1A874(M781PQ *q, M781QENT *ent);
M781PQ *fn_1_1A908(M781PQ *v, u8 *cmp, M781PQ *src);
void fn_1_1A9EC(M781QENT *first, M781QENT *last, u8 *cmp);
void fn_1_1AB14(M781QENT *first, M781QENT *last, u8 *cmp);
void fn_1_1AC38(M781QENT *first, M781QENT *last, u8 *cmp);
void fn_1_1ADC0(M781QENT *first, s32 len, s32 hole, M781QENT *val, u8 *cmp);
void *fn_1_1AEAC(s32 size, void *p);
void fn_1_1AEB4(char *msg);
M781OBJ *fn_1_1AEF0(M781OBJ *thisP, s32 type);
void *fn_1_1AF74(void *thisP, s16 del);
void *fn_1_1AFCC(M781OBJ *thisP, s16 del);
M781REG *fn_1_1B038(M781REG *thisP);
SPRCACHE *fn_1_1B0C4(SPRCACHE *m, s16 del);
void *fn_1_1B148(M781REG *thisP, s16 del);
void fn_1_1B374(M781REG *reg, M781OBJ *obj);
void fn_1_1B45C(M781UPDOBJ *obj);
void fn_1_1B490(M781REG *reg, SPRPAIR *pair);
void fn_1_1B5FC(void);
void fn_1_1B7AC(s32 key, void (*fn)(void));
void fn_1_1B8B4(s32 key, void (*fn)(void));
LNODE *fn_1_1B9BC(s32 key);
s32 fn_1_1BA48(s32 key);
void fn_1_1BB3C(s32 key, M781INTVEC *out);
M781VEC *fn_1_1BC6C(M781VEC *thisP, s16 del);
M781VEC *fn_1_1BCE8(M781VEC *thisP, s16 del);
M781VEC *fn_1_1BD6C(M781VEC *thisP, s16 del);
void fn_1_1BDE8(SPRNODE **out, SPRCACHE *m, s32 *key);
SPRPAIR *fn_1_1BEF4(SPRCACHE *m, s32 *key);
u8 fn_1_1C01C(SPRCACHE *m, s32 *key);
void fn_1_1C160(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1C26C(SPRCACHE *m, SPRNODE *n);
void *fn_1_1C6CC(void *p);
void fn_1_1C6D4(void *m);
void fn_1_1C6D8(REGINS *out, SPRCACHE *m, SPRPAIR *pair);
M781TREE *fn_1_1C82C(M781TREE *thisP, u8 *flag, u8 *flag2);
void fn_1_1C86C(SPRCACHE *m, SPRNODE *n);
void *fn_1_1CCCC(void *p);
void fn_1_1CCD4(void *m);
void fn_1_1CCD8(REGINS *out, SPRCACHE *m, SPRPAIR *pair);
M781TREE *fn_1_1CE2C(M781TREE *thisP, u8 *flag, u8 *flag2);
SPRNODE *fn_1_1CE6C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
SPRNODE *fn_1_1CFD4(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_1D13C(SPRCACHE *s, SPRNODE **it);
void *fn_1_1D278(void *thisP, s16 del);
void fn_1_1D2D4(LNODE *list, void (*fn)(void *obj));
void *fn_1_1D3C4(void *thisP, s16 del);
void fn_1_1D41C(void *root);
void fn_1_1D420(void *m);
void fn_1_1D424(void *root);
void fn_1_1D428(void *m);
void fn_1_1D42C(void *unused, void *ptr, s32 del);
void fn_1_1D454(void *m, void *pair);
void fn_1_1D458(void *unused, void *ptr, s32 del);
void fn_1_1D480(void *m, void *pair);
void fn_1_1D484(LNODE *n);
void *fn_1_1D490(LNODE *n, s16 del);
void fn_1_1D4F4(LNODE *n);
void fn_1_1D518(LNODE *n, LNODE *pos);
void fn_1_1D548(LNODE *n, LNODE *pos);
void fn_1_1D578(LNODE *thisP, LNODE *other);
void fn_1_1D600(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1D6B8(LSNCMP cmp, LSN *head);
LSN *fn_1_1DD60(LSN *a);
LSN *fn_1_1DDB4(LSNCMP cmp, LSN *a, LSN *b);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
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
void fn_1_1E7F8(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
GAMESHELL *GameShell_Release(GAMESHELL *thisP, s16 del);
void GameShell_InitTimes(void);
void fn_1_1E998(void);
void fn_1_1E99C(Quaternion *q, Vec *a, Vec *b);
void fn_1_1ECF8(M781MODEL *thisP);
M781MODEL *fn_1_1ED74(M781MODEL *thisP, void *data);
M781MODEL *fn_1_1EE10(M781MODEL *thisP, s32 dataNum);
void fn_1_1EE54(M781MODEL *thisP, s32 dataNum);
M781MODEL *fn_1_1EEF4(M781MODEL *thisP, void *fn);
s32 fn_1_1EF90(s32 n);
M781MODEL *fn_1_1EFFC(M781MODEL *thisP, s32 charNo, s32 kind);
M781MODEL *fn_1_1F110(M781MODEL *thisP, M781MODEL *volatile src);
M781MODEL *fn_1_1F1C0(M781MODEL *thisP, M781MODEL *src);
s16 fn_1_1F274(M781MODEL *m, s16 id);
void fn_1_1F2BC(M781MODEL *m, u32 attr);
void fn_1_1F2F4(M781MODEL *m, u32 attr);
u32 fn_1_1F32C(M781MODEL *m);
void fn_1_1F360(M781MODEL *m, f32 *xf);
void fn_1_1F3DC(M781MODEL *m, Vec *pos);
Vec *fn_1_1F424(M781MODEL *m, Vec *pos);
void fn_1_1F46C(M781MODEL *m, Vec *rot);
Vec *fn_1_1F4B4(M781MODEL *m, Vec *rot);
void fn_1_1F4FC(M781MODEL *thisP, f32 y);
f32 fn_1_1F54C(M781MODEL *m);
void fn_1_1F588(M781MODEL *m, Vec *scale);
void fn_1_1F5D0(M781MODEL *m, f32 scale);
void fn_1_1F618(M781MODEL *m, f32 level);
void fn_1_1F650(M781MODEL *m, s16 layer);
void fn_1_1F688(M781MODEL *m, u16 camBit);
u8 fn_1_1F6C0(M781MODEL *m, u16 camBit);
void fn_1_1F70C(M781MODEL *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_1F774(M781MODEL *m, u8 dynamic);
void fn_1_1F7B8(M781MODEL *m, Vec *v);
void fn_1_1F7FC(M781MODEL *thisP, void *p);
Mtx *fn_1_1F81C(M781MODEL *m);
void fn_1_1F83C(M781MODEL *thisP, Mtx src);
void fn_1_1F8A4(M781MODEL *m, char *objName, Mtx mtx);
HSF_OBJECT *fn_1_1F8E8(M781MODEL *m, char *objName);
void fn_1_1F934(M781MODEL *thisP, M781GVEC *out);
void fn_1_1F9E0(M781MODEL *thisP, M781GVEC *out, char *name);
M781INTVEC *fn_1_1FA78(M781INTVEC *thisP, s16 del);
M781INTVEC *fn_1_1FB0C(M781INTVEC *thisP, s16 del);
void fn_1_1FB98(M781MODEL *thisP, M781GVEC *out, M781GVEC *names);
void fn_1_1FD14(M781MODEL *m);
void fn_1_1FD44(M781MODEL *thisP, char *objName);
void fn_1_1FDA8(M781MODEL *thisP, char *objName);
void fn_1_1FE0C(M781MODEL *m);
void fn_1_1FE3C(M781MODEL *m);
void fn_1_1FE6C(M781MODEL *m, char *objName);
void fn_1_1FEA4(M781MODEL *m);
void fn_1_1FED4(M781MODEL *thisP, char *objName);
void fn_1_1FF38(M781MODEL *thisP, char *objName);
void fn_1_1FF98(M781MODEL *thisP, char *objName);
void fn_1_1FFF8(M781MODEL *thisP, char *objName);
void fn_1_2008C(M781MODEL *thisP, char *objName);
Vec *fn_1_20120(M781MODEL *m, char *objName, Vec *pos);
void fn_1_20170(M781MODEL *m, f32 time);
void fn_1_201A8(M781MODEL *m, f32 time);
void fn_1_201E0(M781MODEL *m, f32 time);
void fn_1_20218(M781MODEL *m, f32 start, f32 end);
f32 fn_1_20290(M781MODEL *thisP);
f32 fn_1_20314(M781MODEL *m);
f32 fn_1_20348(M781MODEL *m);
f32 fn_1_2037C(M781MODEL *m);
f32 fn_1_203B0(M781MODEL *m);
f32 fn_1_203E4(M781MODEL *m);
void fn_1_20418(M781MODEL *thisP, f32 speed, u8 inFrames);
void fn_1_20520(M781MODEL *thisP, f32 speed, u8 inFrames);
u8 fn_1_205C0(M781MODEL *m);
s32 fn_1_20628(M781MODEL *thisP);
u8 fn_1_20750(M781MODEL *m);
void fn_1_20794(M781MODEL *m);
void fn_1_207C4(M781MODEL *m);
void fn_1_207F4(M781MODEL *m, char *objName, u32 attr);
void fn_1_20834(M781MODEL *m, char *objName, s16 hookId);
void fn_1_20874(M781MODEL *m);
void fn_1_208A4(M781MODEL *m, char *objName, s16 hookId);
void fn_1_208F8(void);
void fn_1_2090C(void);
void **fn_1_20920(M781GVEC *v, void **it);
void fn_1_209B0(M781MT *r, u32 seed);
void fn_1_20A24(M781MT *r, u32 *key, u32 len);
u32 fn_1_20BE8(M781MT *r);
s32 fn_1_20D74(M781MT *r);
f32 fn_1_20F0C(M781MT *r);
f32 fn_1_210D0(M781MT *r);
f32 fn_1_21294(M781MT *r);
f64 fn_1_21468(M781MT *r);
f32 fn_1_217E0(M781MT *r);
void fn_1_219B0(M781PLANE *pl, Vec *p0, Vec *p1, Vec *p2);
void fn_1_21A34(M781PLANE *pl, Vec *dir, Vec *pt);
void *fn_1_21A90(void *p, s32 slot, s32 arg);
void *fn_1_21AF8(void *p, s16 del);
void fn_1_21B50(s32 *p, s32 v);
s32 fn_1_21B58(void *p);
s32 fn_1_21BC0(s32 *p);
s32 fn_1_21BDC(s32 *p);
s32 fn_1_21BF8(s32 *p);
s32 fn_1_21C24(s32 *p);
void fn_1_21C40(s32 *self, s32 type, s32 time);
s32 fn_1_21D10(void);
M781INTVEC *fn_1_21EC8(M781INTVEC *thisP, s16 del);
M781INTVEC *fn_1_21F5C(M781INTVEC *thisP, s16 del);
u16 fn_1_21FE8(s32 *p);
u16 fn_1_22098(s32 *p);
u16 fn_1_22148(s32 *p);
f32 fn_1_221F8(s32 *p);
f32 fn_1_222C0(s32 *p);
f32 fn_1_22388(s32 *p);
f32 fn_1_22450(s32 *p);
f32 fn_1_22518(s32 *p);
f32 fn_1_225E0(s32 *p);
u8 fn_1_226A8(s32 *p);
u8 fn_1_22754(s32 *p);
u8 fn_1_22800(s32 *p);
u16 fn_1_228AC(s32 *p);
u16 fn_1_22958(s32 *p);
f32 fn_1_22A04(s32 *p);
void fn_1_22A54(u8 v);
M781INTVEC *fn_1_22A64(M781INTVEC *thisP, s16 del);
void fn_1_22AE8(M781S16VEC *v, u32 n, u16 *valp);
void fn_1_22BE4(M781S16VEC *v, u16 *pos, u32 n, u16 *val);
void RandSeed(s32 seed);
s32 RandNext(void);
s32 RandMod(s32 n);
f32 fn_1_23048(void);
f32 fn_1_23070(f32 range);
f32 fn_1_230A8(f32 f0, f32 f1);
void fn_1_230F8(void);
Vec *fn_1_23B68(const Vec *dir, Vec *up);
f32 fn_1_23C04(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov);
void fn_1_23CA8(s16 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg);
M781SHADOW *fn_1_23F14(M781SHADOW *s, u16 camBit, Vec *dir, f32 fovDeg);
M781SHADOW *fn_1_2412C(M781SHADOW *s, s16 del);
void fn_1_241C0(M781SHADOW *s);
void fn_1_241D4(M781SHADOW *s);
void fn_1_241E8(M781SHADOW *s, u8 lowRes);
void fn_1_24244(M781SHADOW *s, u8 *rgba);
void fn_1_242D4(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a);
void fn_1_24368(M781SHADOW *s, f32 tpLvl);
void fn_1_243A4(M781SHADOW *s, Vec *dir);
void fn_1_243D8(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_24578(M781SHADOW *s, s32 val, u16 mask);
void fn_1_24628(M781SHADOW *s, s32 val, u16 mask);
void fn_1_246E0(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_2478C(M781SHADOW *s, s32 val, u16 mask);
void fn_1_24850(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_249F0(M781SHADOW *s);
void fn_1_24DCC(s32 unused);
void fn_1_24DD0(M781PTR3 *thisP);
M781INTVEC *fn_1_24E00(M781INTVEC *thisP, s16 del);
void fn_1_24E94(M781PTR3 *thisP);
M781INTVEC *fn_1_24EC4(M781INTVEC *thisP, s16 del);
void fn_1_24F50(M781INTVEC *v, s32 *pos, M781IT *first, M781IT *last, u8 *tag);
void fn_1_25448(M781INTVEC *v, s32 *pos, M781IT *first, M781IT *last, u8 *tag);
M781INTVEC *fn_1_25940(M781INTVEC *v, M781INTVEC *src);
void fn_1_259BC(M781INTVEC *v, s32 *first, s32 *last, u8 *tag);
void ThreadBaseNop(void);
OSPriority ThreadCurrentPriority(void);
THREADOBJ *ThreadCtor(THREADOBJ *obj, s32 stackSize);
THREADOBJ *ThreadDtor(THREADOBJ *obj, s16 del);
u8 ThreadIsTerminated(THREADOBJ *obj);
s32 ThreadResume(THREADOBJ *obj, s32 arg);
s32 ThreadYield(THREADOBJ *obj, s32 arg);
void *ThreadEntry(THREADOBJ *obj);
CTHREAD *fn_1_25E8C(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 stackSize, s32 prio, u16 attr);
CTHREAD *fn_1_25F14(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_25F90(CTHREAD *t, void *(*func)(THREADOBJ *), THREADOBJ *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
CTHREAD *fn_1_26054(CTHREAD *t, s16 del);
s32 fn_1_2616C(CTHREAD *t);
s32 fn_1_2620C(u32 *p, s32 mode);
void fn_1_26280(u32 *stack, s32 words);
M781TIMER *fn_1_262CC(M781TIMER *t, s32 kind);
M781TIMER *fn_1_26364(M781TIMER *thisP, s16 del);
void fn_1_263B8(M781TIMER *t, s32 maxTime, s32 endTime, s32 recordTime);
s32 fn_1_26400(M781TIMER *t);
void fn_1_26430(M781TIMER *t, f32 x, f32 y);
void fn_1_26470(M781TIMER *t, s32 xIdx, s32 yIdx);
void fn_1_26520(M781TIMER *t, f32 *x, f32 *y);
void fn_1_26560(M781TIMER *t, s32 offType);
void fn_1_265E4(M781TIMER *t);
void fn_1_26614(M781TIMER *t);
void fn_1_26640(M781TIMER *t);
void fn_1_26670(M781TIMER *t);
u8 fn_1_266AC(M781TIMER *t);
void fn_1_266EC(M781TIMER *t, s32 recordTime);
void fn_1_26738(M781TIMER *t, u8 r, u8 g, u8 b);

#endif
