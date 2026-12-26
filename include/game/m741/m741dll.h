#ifndef M741DLL_H
#define M741DLL_H

#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"
#include "game/object.h"
#include "game/hu3d.h"
#include "game/mgtimer.h"
#include "humath.h"

/* m741DLL (the "kumo" cloud minigame) is built on the same C++ engine as m781DLL, m784DLL and
 * m777DLL: operator new heap, std::map / vector / deque templates, a game shell object, an OS
 * thread wrapper and a model wrapper class. The types below are the engine-level layouts; game
 * classes are added by later jobs. */

#define GAME_FLAG_BATTLE_MG 0x10010

/* Hu3D model handle wrapper (first field is the Hu3D model id). */
typedef struct M741Model_s {
    /* 0x0 */ s16 model;
} M741MODEL;

/* MgTimer wrapper (first field is the MgTimer). */
typedef struct M741Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M741TIMER;

/* Game shell base class. Size 0x30; the derived game object is 0x3A8 bytes. */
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

/* Thread wrapper object: the game runs on its own OS thread (OSThread at +8, semaphore at +0x328). */
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

typedef struct M741Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M741DELEGATE;

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M741LNode_s {
    /* 0x0 */ struct M741LNode_s *next;
    /* 0x4 */ struct M741LNode_s *prev;
} LNODE;

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M741Lsn_s {
    struct M741Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

/* Base of every engine object: list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M741Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M741OBJ;

/* M741OBJ seen through a typed vtable (dtor at +8 of the table). */
struct M741VObj_s;

typedef struct M741VObjVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M741VObj_s *(*dtor)(struct M741VObj_s *obj, s16 del);
    /* 0x0C */ void (*update)(struct M741VObj_s *obj);
} M741VOBJVTBL;

typedef struct M741VObj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ M741VOBJVTBL *vtbl;
    /* 0xC */ s32 type;
} M741VOBJ;

/* Virtual call with one extra argument. */
#define VCALL1(obj, fn, a) ((obj)->vtbl->fn((obj), (a)))

/* std::vector<T> layout: capacity, size, buffer. */
typedef struct M741Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M741VEC;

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

/* Red-black tree node of a std::map; bit 0 of parent is the colour (1 = red). */
typedef struct SprNode_s SPRNODE;
struct SprNode_s {
    /* 0x00 */ SPRNODE *left;
    /* 0x04 */ SPRNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ s32 key;
    /* 0x10 */ void *val;
};

/* The map object. `root` doubles as the header node: &root is end(), root is end()->left. */
typedef struct SprCache_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRNODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRNODE *begin;
} SPRCACHE;

/* std::map<s32, T *>::value_type of the sprite cache, and the {iterator, inserted} result of insert. */
typedef struct SprPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} SPRPAIR;

typedef struct SprIns_s {
    /* 0x0 */ SPRNODE *it;
    /* 0x4 */ u8 ok;
} SPRINS;

/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

/* Particle model wrapper: Hu3D particle model id and the per-frame update callback. */
typedef struct M741Particle_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ HU3D_PARTICLE_HOOK cb;
    /* 0x8 */ struct M741Emitter_s *owner;
} M741PARTICLE;

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */

/* Camera look: position, up vector and target. */
typedef struct M741Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M741LOOK;

/* Look with the bit flags the owner keeps behind it. */
typedef struct M741LookEx_s {
    /* 0x00 */ M741LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M741LOOKEX;

/* Camera pose: position and orientation quaternion. */
typedef struct M741Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M741POSE;

/* Screen layout the camera solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M741Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M741VPORT;

/* Sphere the camera solver has to keep in view. */
typedef struct M741Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M741SPHERE;

/* Camera solver object (0x78): result, view matrix, sphere centers and radii, fitted frustum box. */
typedef struct M741Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M741VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M741VEC b; /* f32[] sphere radii */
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
} M741SOLVE;

typedef struct M741CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M741CAMENT;

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M741CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M741CAMMOTION;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct M741Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M741VEC motions;
} M741CHAR;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M741MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M741MOTENT;

typedef struct M741KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M741KILLFN;

/* One entry per camera bit: the range a sound pans over. */
typedef struct M741SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M741SNDVIEW;

/* Value range lo..hi, distance range near..far. */
typedef struct M741Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M741RANGE;

/* Linear tween over limit + 1 steps from `from` to `to`. */
typedef struct M741Tween_s {
    /* 0x00 */ s32 limit;
    /* 0x04 */ s32 count;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M741TWEEN; /* size 0x14 */

/* Camera focus node (0x1C): linked into a list; val/flags are bitfields. */
typedef struct M741Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M741Focus_s *next;
} M741FOCUS;

/* Listener set node (std::set<functor *>, 0x10 bytes). */
struct M741Functor_s;
typedef struct M741FnNode_s {
    /* 0x0 */ struct M741FnNode_s *left;
    /* 0x4 */ struct M741FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ struct M741Functor_s *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M741FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M741EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

typedef struct ZeroV_s {
    s32 v;
} ZEROV;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). Registered in the event hub sets. */
typedef struct M741Functor_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ M741DELEGATE mfn;
    /* 0x10 */ void *obj;
} M741FUNCTOR;

/* Event map node (0x1C bytes): std::map<s32, set<functor *>> node. */
typedef struct M741EvNode_s {
    /* 0x00 */ struct M741EvNode_s *left;
    /* 0x04 */ struct M741EvNode_s *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ EVPAIR pair;
} EVNODE;

/* std::map layout: size, root (also end()), comparator byte, begin. */
typedef struct M741EvMap_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ EVNODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ EVNODE *begin;
} EVMAP;

/* {iterator, inserted} results of the map / set insert. */
typedef struct M741EvIns_s {
    /* 0x0 */ EVNODE *it;
    /* 0x4 */ u8 ok;
} EVINS;

typedef struct M741FnIns_s {
    /* 0x0 */ FNNODE *it;
    /* 0x4 */ u8 ok;
} FNINS;

/* An event: key plus two payload words. */
typedef struct M741EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M741EVMSG;

/* A queued event: the message and its due time. */
typedef struct M741QEnt_s {
    /* 0x0 */ M741EVMSG msg;
    /* 0xC */ f32 time;
} M741QENT;

/* Delayed event queue: std::vector<M741QENT> kept as a min-heap on time, plus the comparator byte. */
typedef struct M741PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M741QENT *data;
    /* 0xC */ u8 cmp;
} M741PQ;

/* for_each functor: calls fn(element, arg). */
typedef struct M741Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M741CALLER;

/* Event hub singleton (0x28 bytes): listener map, delayed queue, frame counter and clock. */
typedef struct M741EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M741VEC queue; /* heap of M741QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} EVHUB;

/* Pointer-to-member delegate bound to an object (the engine's std::bind1st-like functor). */
typedef struct M741Bound_s {
    /* 0x00 */ M741DELEGATE mfn;
    /* 0x0C */ void *obj;
} M741BOUND;

/* std::vector<int> (capacity, size, buffer). */
typedef struct M741IntVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ s32 *data;
} M741INTVEC;

/* std::vector<s16> (capacity, size, buffer). */
typedef struct M741S16Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M741S16VEC;

extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);

/* "CShadow": wrapper around the multi-camera shadow (Hu3DShadowMulti*). One instance owns one camera bit and two
 * 16 entry arrays of int vectors. It is an engine object (type 0x3E9) with a viewport-shaped config at +0x10. */
typedef struct M741Shadow_s {
    /* 0x000 */ M741OBJ obj;
    /* 0x010 */ M741VPORT cfg; /* mLeft..mBottom are the shadow extents; fov in radians */
    /* 0x034 */ u16 camBit;
    /* 0x036 */ u8 enable : 1;
    /* 0x036 */ u8 flags : 7;
    /* 0x038 */ Vec dir;
    /* 0x044 */ M741INTVEC slotA[16];
    /* 0x104 */ M741INTVEC slotB[16];
} M741SHADOW; /* size 0x1C4 */

/* Model wrapper followed by a vector of created motions (+4). */
typedef struct M741Model2_s {
    /* 0x00 */ M741MODEL m;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ M741VEC motions;
} M741MODEL2;

/* Char object slot: player slot at +0, char wrapper at +4. */
typedef struct M741CharObj_s {
    /* 0x00 */ s32 slot;
    /* 0x04 */ M741CHAR ch;
    /* 0x18 */ u8 pad18[0x48];
    /* 0x60 */ Vec pos;
} M741CHAROBJ;

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M741Bind_s {
    /* 0x0 */ u8 (*fn)(M741MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M741BIND;

/* Mersenne twister state: 624 words and the index. */
typedef struct M741MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M741MT;

/* Unnamed 0x1C byte state object initialised by fn_1_63F4. */
typedef struct M741State63_s {
    /* 0x00 */ s32 init;
    /* 0x04 */ s32 w[4];
    /* 0x14 */ s32 f14;
    /* 0x18 */ s32 f18;
} M741STATE63;

/* Cloud model set (0x20 bytes): five model wrappers (data dir 0x77) and five parts looked up in the last one. */
typedef struct M741Clouds_s {
    /* 0x00 */ M741MODEL model[5];
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ HSF_OBJECT *part[5];
} M741CLOUDS;

/* Object registry (bss_68): map of type -> list head, plus two more maps. */
typedef struct M741Reg_s {
    /* 0x00 */ SPRCACHE types;
    /* 0x10 */ SPRCACHE pre;
    /* 0x20 */ SPRCACHE post;
} M741REG;

/* Camera object (0xDC bytes, engine type 0x8000): three looks and two tweens. */
typedef struct M741CamObj_s {
    /* 0x00 */ M741OBJ obj;
    /* 0x10 */ Vec v10;
    /* 0x1C */ M741LOOK lookA;
    /* 0x40 */ M741LOOK lookB;
    /* 0x64 */ u8 pad64[0x24];
    /* 0x88 */ M741LOOKEX look;
    /* 0xB0 */ M741TWEEN tw0;
    /* 0xC4 */ M741TWEEN tw1;
    /* 0xD8 */ s32 fD8;
} M741CAMOBJ; /* size 0xDC */

/* Cloud model table entry: data number of the model and of its motion. */
typedef struct M741MdlTbl_s {
    /* 0x0 */ s32 model;
    /* 0x4 */ s32 motion;
} M741MDLTBL;

/* Particle emitter: spawn position, direction and speed, the Hu3D particle model wrapper and gravity. */
typedef struct M741Emitter_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec dir;
    /* 0x18 */ f32 speed;
    /* 0x1C */ M741PARTICLE part;
    /* 0x28 */ f32 gravity;
} M741EMITTER; /* size 0x2C */

/* MSL cdeque<T *>: circular buffer of pointers. */
typedef struct M741CDeque_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ u32 start;
    /* 0xC */ void **data;
} M741CDEQUE; /* size 0x10 */

/* cdeque iterator: owner, logical index, element pointer. */
typedef struct M741CDequeIt_s {
    /* 0x0 */ M741CDEQUE *dq;
    /* 0x4 */ u32 idx;
    /* 0x8 */ void **ptr;
} M741CDEQUEIT;

/* cdeque iterator as passed by value to assign() (one padding word). */
typedef struct M741CDequeIt4_s {
    /* 0x0 */ M741CDEQUE *dq;
    /* 0x4 */ u32 idx;
    /* 0x8 */ void **ptr;
    /* 0xC */ u32 pad;
} M741CDEQUEIT4;

/* MSL deque<T *>: a cdeque of blocks of blockSize pointers. */
typedef struct M741Deque_s {
    /* 0x00 */ u32 blockSize;
    /* 0x04 */ M741CDEQUE map;
    /* 0x14 */ u32 start; /* element offset of the first element in map[0] */
    /* 0x18 */ u32 size;
} M741DEQUE; /* size 0x1C */

/* deque iterator: map position, element pointer, end of its block, element index. */
typedef struct M741DequeIt_s {
    /* 0x00 */ M741CDEQUEIT node;
    /* 0x0C */ void **cur;
    /* 0x10 */ void **last;
    /* 0x14 */ u32 idx;
} M741DEQUEIT; /* size 0x18 */

/* One cloud side of the match (two live in lbl_1_bss_2C, 0x158 bytes, built by fn_1_2BB8). Partly typed. */
typedef struct M741View_s {
    /* 0x00 */ M741OBJ base;
    /* 0x10 */ s32 pad10;
    /* 0x14 */ s32 state;
    /* 0x18 */ Vec goal; /* last target set by fn_1_50DC */
    /* 0x24 */ s32 camIdx;
    /* 0x28 */ f32 f28;
    /* 0x2C */ f32 score;
    /* 0x30 */ f32 f30;
    /* 0x34 */ f32 f34;
    /* 0x38 */ s32 f38;
    /* 0x3C */ u8 done;
    /* 0x3D */ u8 pad3D; /* set once the result reactions were started */
    /* 0x3E */ u8 timeUp; /* set when the round timer ends */
    /* 0x3F */ u8 pad3F;
    /* 0x40 */ s32 stage; /* intro sequence step */
    /* 0x44 */ f32 f44;
    /* 0x48 */ f32 f48;
    /* 0x4C */ s32 cnt[2]; /* frames until each side's next idle event */
    /* 0x54 */ M741MODEL2 body;
    /* 0x64 */ M741MODEL m64;
    /* 0x66 */ M741MODEL m66;
    /* 0x68 */ M741MODEL m68;
    /* 0x6A */ u8 pad6A[2];
    /* 0x6C */ M741CHAROBJ *chars[2];
    /* 0x74 */ s32 players[2];
    /* 0x7C */ M741TWEEN tw7C;
    /* 0x90 */ s32 f90;
    /* 0x94 */ M741TWEEN twSide[2];
    /* 0xBC */ M741TWEEN tw;
    /* 0xD0 */ M741EMITTER *emitter;
    /* 0xD4 */ M741MODEL2 model;
    /* 0xE4 */ M741DEQUE dq0;
    /* 0x100 */ M741DEQUE dq1;
    /* 0x11C */ M741FOCUS fa;
    /* 0x138 */ M741FOCUS fb;
    /* 0x154 */ void *p154;
} M741VIEW; /* size 0x158 */

/* Cloud rider: a char model (slot +0, char wrapper +4) that jumps onto a cloud. focus.pos is the current position, goal the
 * landing spot. Second vtable (data_D4) at +0x80, the engine object at +0x18 uses data_D4 + 8. */
typedef struct M741Rider_s {
    /* 0x00 */ s32 slot;
    /* 0x04 */ M741CHAR ch;
    /* 0x18 */ M741OBJ obj;
    /* 0x28 */ s32 state; /* 0 start, 1..4 jump phases, -1 landed */
    /* 0x2C */ u8 side;
    /* 0x30 */ f32 yaw;
    /* 0x34 */ f32 yawGoal;
    /* 0x38 */ M741FOCUS focus;
    /* 0x54 */ Vec vel;
    /* 0x60 */ Vec goal;
    /* 0x6C */ M741TWEEN tw;
    /* 0x80 */ void *vtbl80;
} M741RIDER; /* size 0x84 */

/* One-shot dust particle effect: engine object (type 0x10) plus a particle model whose callback is fn_1_A454. */
typedef struct M741Fx_s {
    /* 0x00 */ M741OBJ obj;
    /* 0x10 */ M741PARTICLE part;
} M741FX;

/* MgScoreBox wrapper (score window): box id, size and the position clamp limits derived from the layout margins. */
typedef struct M741ScoreBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 box;
    /* 0x08 */ s32 f8;
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min x, max x, min y, max y; -1 = unlimited */
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M741SCOREBOX; /* size 0x2C */

/* Event hub listener base: just the vtable pointer, set to the base vtable and then the derived one. */
typedef struct M741Listener_s {
    /* 0x0 */ void *vtbl;
} M741LISTENER;

/* Derived game object (0x3A8 bytes). Only the parts the ctor/dtor touch are named so far. */
typedef struct M741Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ THREADOBJ thread; /* game sequence thread, size 0x338 */
    /* 0x368 */ M741LISTENER listener; /* event hub listener (vtable only) */
    /* 0x36C */ M741TWEEN tw[2];
    /* 0x394 */ f32 goal[2]; /* next score step that plays the cheer, per side */
    /* 0x39C */ M741CLOUDS *clouds;
    /* 0x3A0 */ M741TIMER timer;
    /* 0x3A4 */ u8 pad3A4[4];
} M741GAME; /* size 0x3A8 */

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
extern void __msl_assertion_failed(char *cond, char *file, s32 line);
extern void OSInitSemaphore(void *sem, s32 count);
extern s32 OSWaitSemaphore(void *sem);
extern s32 OSSignalSemaphore(void *sem);

/* thread.c: OS thread wrapper class and MgTimer wrapper class. */
extern void ThreadBaseNop(void);
extern OSPriority ThreadCurrentPriority(void);
extern THREADOBJ *ThreadCtor(THREADOBJ *obj, u32 stackSize);
extern THREADOBJ *ThreadDtor(THREADOBJ *obj, s16 del);
extern u8 ThreadIsTerminated(THREADOBJ *obj);
extern void *ThreadResume(THREADOBJ *obj, void *arg);
extern void *ThreadYield(THREADOBJ *obj, void *val);
extern void *ThreadEntry(void *arg);
extern M741TIMER *TimerCtor(M741TIMER *t, s32 kind);
extern M741TIMER *TimerDtor(M741TIMER *t, s16 del);
extern void TimerParamSet(M741TIMER *t, s32 maxTime, s32 endTime, s32 recordTime);
extern s32 TimerValueGet(M741TIMER *t);
extern void TimerPosSet(M741TIMER *t, f32 x, f32 y);
extern M741TIMER *TimerPosPreset(M741TIMER *t, s32 xIdx, s32 yIdx);
extern void TimerPosGet(M741TIMER *t, f32 *x, f32 *y);
extern void TimerModeOnSet(M741TIMER *t, s32 offType);
extern void TimerModeOffSet(M741TIMER *t);
extern void TimerStart(M741TIMER *t);
extern void TimerRecordDispOn(M741TIMER *t);
extern void TimerRestart(M741TIMER *t);
extern BOOL TimerDoneCheck(M741TIMER *t);
extern void TimerRecordSet(M741TIMER *t, s32 recordTime);
extern void TimerBackColorSet(M741TIMER *t, u8 r, u8 g, u8 b);

/* .data / .bss / .rodata objects: name = lbl_1_<section>_<offset>. Retype as functions claim them. */
extern s32 lbl_1_rodata_10; /* 0x10 */
extern f64 lbl_1_rodata_18; /* 0x18 */
extern f64 lbl_1_rodata_20; /* 0x20 */
extern f32 lbl_1_rodata_28; /* 0x28 */
extern M741MDLTBL lbl_1_rodata_2C[4]; /* 0x2C */
extern f32 lbl_1_rodata_4C; /* 0x4C */
extern f32 lbl_1_rodata_50; /* 0x50 */
extern f32 lbl_1_rodata_54; /* 0x54 */
extern f32 lbl_1_rodata_58; /* 0x58 */
extern f32 lbl_1_rodata_5C; /* 0x5C */
extern f32 lbl_1_rodata_60; /* 0x60 */
extern f32 lbl_1_rodata_64; /* 0x64 */
extern f32 lbl_1_rodata_68; /* 0x68 */
extern f32 lbl_1_rodata_6C; /* 0x6C */
extern f32 lbl_1_rodata_70; /* 0x70 */
extern f32 lbl_1_rodata_74; /* 0x74 */
extern f64 lbl_1_rodata_78; /* 0x78 */
extern f64 lbl_1_rodata_80; /* 0x80 */
extern f32 lbl_1_rodata_88; /* 0x88 */
extern f64 lbl_1_rodata_90[2]; /* 0x90 */
extern f64 lbl_1_rodata_A0; /* 0xA0 */
extern f32 lbl_1_rodata_A8; /* 0xA8 */
extern f32 lbl_1_rodata_AC; /* 0xAC */
extern f32 lbl_1_rodata_B0; /* 0xB0 */
extern f32 lbl_1_rodata_B4; /* 0xB4 */
extern f32 lbl_1_rodata_B8; /* 0xB8 */
extern f32 lbl_1_rodata_BC; /* 0xBC */
extern f32 lbl_1_rodata_C0; /* 0xC0 */
extern f32 lbl_1_rodata_C4; /* 0xC4 */
extern f32 lbl_1_rodata_C8; /* 0xC8 */
extern f32 lbl_1_rodata_CC; /* 0xCC */
extern s32 lbl_1_rodata_D0[7]; /* 0xD0 */
extern f32 lbl_1_rodata_EC; /* 0xEC */
extern f32 lbl_1_rodata_F0; /* 0xF0 */
extern f32 lbl_1_rodata_F4; /* 0xF4 */
extern f64 lbl_1_rodata_F8; /* 0xF8 */
extern f64 lbl_1_rodata_100; /* 0x100 */
extern u8 lbl_1_rodata_108[56]; /* 0x108 */
extern u8 lbl_1_rodata_140[44]; /* 0x140 */
extern f32 lbl_1_rodata_16C; /* 0x16C */
extern f64 lbl_1_rodata_170; /* 0x170 */
extern f64 lbl_1_rodata_178; /* 0x178 */
extern f32 lbl_1_rodata_180; /* 0x180 */
extern f32 lbl_1_rodata_184; /* 0x184 */
extern f64 lbl_1_rodata_188; /* 0x188 */
extern f64 lbl_1_rodata_190; /* 0x190 */
extern f64 lbl_1_rodata_198; /* 0x198 */
extern f32 lbl_1_rodata_1A0; /* 0x1A0 */
extern f32 lbl_1_rodata_1A4; /* 0x1A4 */
extern f64 lbl_1_rodata_1A8; /* 0x1A8 */
extern f64 lbl_1_rodata_1B0; /* 0x1B0 */
extern f64 lbl_1_rodata_1B8; /* 0x1B8 */
extern f32 lbl_1_rodata_1C0; /* 0x1C0 */
extern f32 lbl_1_rodata_1C4; /* 0x1C4 */
extern f32 lbl_1_rodata_1C8; /* 0x1C8 */
extern f32 lbl_1_rodata_1CC; /* 0x1CC */
extern f32 lbl_1_rodata_1D0; /* 0x1D0 */
extern f32 lbl_1_rodata_1D4; /* 0x1D4 */
extern f32 lbl_1_rodata_1D8; /* 0x1D8 */
extern f32 lbl_1_rodata_1DC; /* 0x1DC */
extern f32 lbl_1_rodata_1E0; /* 0x1E0 */
extern f64 lbl_1_rodata_1E8; /* 0x1E8 */
extern f64 lbl_1_rodata_1F0; /* 0x1F0 */
extern Vec lbl_1_rodata_1F8; /* 0x1F8 */
extern f32 lbl_1_rodata_204; /* 0x204 */
extern f32 lbl_1_rodata_208; /* 0x208 */
extern f32 lbl_1_rodata_20C; /* 0x20C */
extern s32 lbl_1_rodata_210[3]; /* 0x210 */
extern f32 lbl_1_rodata_21C; /* 0x21C */
extern f32 lbl_1_rodata_220; /* 0x220 */
extern f32 lbl_1_rodata_224; /* 0x224 */
extern f32 lbl_1_rodata_228; /* 0x228 */
extern f32 lbl_1_rodata_22C; /* 0x22C */
extern f32 lbl_1_rodata_230; /* 0x230 */
extern f32 lbl_1_rodata_234; /* 0x234 */
extern f32 lbl_1_rodata_238; /* 0x238 */
extern s32 lbl_1_rodata_23C[3]; /* 0x23C */
extern f64 lbl_1_rodata_248; /* 0x248 */
extern f32 lbl_1_rodata_250; /* 0x250 */
extern f32 lbl_1_rodata_254; /* 0x254 */
extern f32 lbl_1_rodata_258; /* 0x258 */
extern f32 lbl_1_rodata_25C; /* 0x25C */
extern f32 lbl_1_rodata_260; /* 0x260 */
extern f32 lbl_1_rodata_264; /* 0x264 */
extern f32 lbl_1_rodata_268; /* 0x268 */
extern f32 lbl_1_rodata_26C; /* 0x26C */
extern f32 lbl_1_rodata_270; /* 0x270 */
extern s32 lbl_1_rodata_274[3]; /* 0x274 */
extern f64 lbl_1_rodata_280; /* 0x280 */
extern f64 lbl_1_rodata_288; /* 0x288 */
extern f64 lbl_1_rodata_290; /* 0x290 */
extern f32 lbl_1_rodata_298; /* 0x298 */
extern f32 lbl_1_rodata_29C; /* 0x29C */
extern f64 lbl_1_rodata_2A0; /* 0x2A0 */
extern f32 lbl_1_rodata_2A8; /* 0x2A8 */
extern f32 lbl_1_rodata_2AC; /* 0x2AC */
extern f32 lbl_1_rodata_2B0; /* 0x2B0 */
extern f32 lbl_1_rodata_2B4; /* 0x2B4 */
extern f32 lbl_1_rodata_2B8; /* 0x2B8 */
extern f32 lbl_1_rodata_2BC; /* 0x2BC */
extern f32 lbl_1_rodata_2C0; /* 0x2C0 */
extern f32 lbl_1_rodata_2C4; /* 0x2C4 */
extern f32 lbl_1_rodata_2C8; /* 0x2C8 */
extern f64 lbl_1_rodata_2D0; /* 0x2D0 */
extern f32 lbl_1_rodata_2D8; /* 0x2D8 */
extern f32 lbl_1_rodata_2DC[3]; /* 0x2DC */
extern s32 lbl_1_rodata_2E8[2]; /* 0x2E8 */
extern f32 lbl_1_rodata_2F0; /* 0x2F0 */
extern f32 lbl_1_rodata_2F4; /* 0x2F4 */
extern f32 lbl_1_rodata_2F8; /* 0x2F8 */
extern f32 lbl_1_rodata_2FC; /* 0x2FC */
extern f32 lbl_1_rodata_300; /* 0x300 */
extern f32 lbl_1_rodata_304; /* 0x304 */
extern f32 lbl_1_rodata_308; /* 0x308 */
extern f32 lbl_1_rodata_30C; /* 0x30C */
extern Vec lbl_1_rodata_310[7]; /* 0x310 */
extern f32 lbl_1_rodata_364; /* 0x364 */
extern f64 lbl_1_rodata_368; /* 0x368 */
extern f32 lbl_1_rodata_370; /* 0x370 */
extern f32 lbl_1_rodata_374; /* 0x374 */
extern f32 lbl_1_rodata_378; /* 0x378 */
extern f32 lbl_1_rodata_37C; /* 0x37C */
extern f32 lbl_1_rodata_380; /* 0x380 */
extern f32 lbl_1_rodata_384; /* 0x384 */
extern f32 lbl_1_rodata_388; /* 0x388 */
extern GXColor lbl_1_rodata_38C; /* 0x38C */
extern f64 lbl_1_rodata_390; /* 0x390 */
extern f64 lbl_1_rodata_398; /* 0x398 */
extern f32 lbl_1_rodata_3A0; /* 0x3A0 */
extern f32 lbl_1_rodata_3A4; /* 0x3A4 */
extern f32 lbl_1_rodata_3A8; /* 0x3A8 */
extern f32 lbl_1_rodata_3AC; /* 0x3AC */
extern f32 lbl_1_rodata_3B0; /* 0x3B0 */
extern f32 lbl_1_rodata_3B4; /* 0x3B4 */
extern f32 lbl_1_rodata_3B8[19]; /* 0x3B8 */
extern f32 lbl_1_rodata_404; /* 0x404 */
extern f32 lbl_1_rodata_408; /* 0x408 */
extern f64 lbl_1_rodata_410; /* 0x410 */
extern f64 lbl_1_rodata_418; /* 0x418 */
extern f32 lbl_1_rodata_420; /* 0x420 */
extern f64 lbl_1_rodata_428; /* 0x428 */
extern f32 lbl_1_rodata_430; /* 0x430 */
extern f32 lbl_1_rodata_434[5]; /* 0x434 */
extern f32 lbl_1_rodata_448; /* 0x448 */
extern f32 lbl_1_rodata_44C; /* 0x44C */
extern f64 lbl_1_rodata_450; /* 0x450 */
extern f64 lbl_1_rodata_458; /* 0x458 */
extern f32 lbl_1_rodata_460; /* 0x460 */
extern f32 lbl_1_rodata_464; /* 0x464 */
extern f32 lbl_1_rodata_468; /* 0x468 */
extern f32 lbl_1_rodata_46C; /* 0x46C */
extern f32 lbl_1_rodata_470; /* 0x470 */
extern f32 lbl_1_rodata_474; /* 0x474 */
extern f32 lbl_1_rodata_478; /* 0x478 */
extern f32 lbl_1_rodata_47C; /* 0x47C */
extern f32 lbl_1_rodata_480; /* 0x480 */
extern f32 lbl_1_rodata_484; /* 0x484 */
extern f32 lbl_1_rodata_488; /* 0x488 */
extern f32 lbl_1_rodata_48C; /* 0x48C */
extern f32 lbl_1_rodata_490; /* 0x490 */
extern f64 lbl_1_rodata_498; /* 0x498 */
extern f32 lbl_1_rodata_4A0; /* 0x4A0 */
extern f32 lbl_1_rodata_4A4; /* 0x4A4 */
extern f32 lbl_1_rodata_4A8; /* 0x4A8 */
extern f32 lbl_1_rodata_4AC; /* 0x4AC */
extern f32 lbl_1_rodata_4B0; /* 0x4B0 */
extern f32 lbl_1_rodata_4B4; /* 0x4B4 */
extern s32 lbl_1_rodata_4B8; /* 0x4B8 */
extern s32 lbl_1_rodata_4BC; /* 0x4BC */
extern s32 lbl_1_rodata_4C0; /* 0x4C0 */
extern s32 lbl_1_rodata_4C4[19]; /* 0x4C4 */
extern s32 lbl_1_rodata_510; /* 0x510 */
extern f32 lbl_1_rodata_588; /* 0x588 */
extern f64 lbl_1_rodata_590; /* 0x590 */
extern f64 lbl_1_rodata_598; /* 0x598 */
extern f64 lbl_1_rodata_5A0; /* 0x5A0 */
extern f32 lbl_1_rodata_5A8; /* 0x5A8 */
extern f32 lbl_1_rodata_5AC; /* 0x5AC */
extern f32 lbl_1_rodata_5B0; /* 0x5B0 */
extern f32 lbl_1_rodata_5F4; /* 0x5F4 */
extern f32 lbl_1_rodata_5F8; /* 0x5F8 */
extern f32 lbl_1_rodata_5FC; /* 0x5FC */
extern f64 lbl_1_rodata_600; /* 0x600 */
extern f32 lbl_1_rodata_608; /* 0x608 */
extern f32 lbl_1_rodata_60C; /* 0x60C */
extern f32 lbl_1_rodata_610; /* 0x610 */
extern f32 lbl_1_rodata_614; /* 0x614 */
extern f32 lbl_1_rodata_618; /* 0x618 */
extern f32 lbl_1_rodata_61C; /* 0x61C */
extern f32 lbl_1_rodata_620; /* 0x620 */
extern f32 lbl_1_rodata_664; /* 0x664 */
extern f32 lbl_1_rodata_668; /* 0x668 */
extern f32 lbl_1_rodata_670; /* 0x670 */
extern f32 lbl_1_rodata_674; /* 0x674 */
extern f32 lbl_1_rodata_6B8; /* 0x6B8 */
extern f32 lbl_1_rodata_730; /* 0x730 */
extern f64 lbl_1_rodata_738; /* 0x738 */
extern s32 lbl_1_rodata_740[3]; /* 0x740 */
extern s32 lbl_1_rodata_74C[69]; /* 0x74C */
extern f64 lbl_1_rodata_860[10]; /* 0x860 */
extern f64 lbl_1_rodata_8B0; /* 0x8B0 */
extern f64 lbl_1_rodata_8B8; /* 0x8B8 */
extern f64 lbl_1_rodata_8C0; /* 0x8C0 */
extern f32 lbl_1_rodata_8C8; /* 0x8C8 */
extern f32 lbl_1_rodata_8CC; /* 0x8CC */
extern f64 lbl_1_rodata_8D0; /* 0x8D0 */
extern f32 lbl_1_rodata_8D8[2]; /* 0x8D8 */
extern f32 lbl_1_rodata_8E0; /* 0x8E0 */
extern u32 lbl_1_rodata_920[2]; /* 0x920: mag01 */
extern f32 lbl_1_rodata_928; /* 0x928 */
extern f64 lbl_1_rodata_930; /* 0x930 */
extern f32 lbl_1_rodata_938; /* 0x938 */
extern f64 lbl_1_rodata_940; /* 0x940 */
extern f64 lbl_1_rodata_948; /* 0x948 */
extern f32 lbl_1_rodata_950[18]; /* 0x950 */
extern u32 lbl_1_rodata_998[4]; /* 0x998 */
extern f32 lbl_1_rodata_9A8[16]; /* 0x9A8 */
extern f64 __constants[3]; /* 0x9E8 */
extern u8 lbl_1_rodata_A00[64]; /* 0xA00 */
extern f32 lbl_1_rodata_A40; /* 0xA40 */
extern f32 lbl_1_rodata_A44; /* 0xA44 */
extern f64 lbl_1_rodata_A48; /* 0xA48 */
extern f32 lbl_1_rodata_A50[2]; /* 0xA50 */
extern f64 lbl_1_rodata_A58; /* 0xA58 */
extern f32 lbl_1_rodata_A60; /* 0xA60 */
extern f32 lbl_1_rodata_A64; /* 0xA64 */
extern f32 lbl_1_rodata_A68; /* 0xA68 */
extern f64 lbl_1_rodata_A70; /* 0xA70 */
extern f64 lbl_1_rodata_A78; /* 0xA78 */
extern f32 lbl_1_rodata_A80; /* 0xA80 */
extern f64 lbl_1_rodata_A88; /* 0xA88 */
extern f32 lbl_1_rodata_A90[46]; /* 0xA90 */
extern f64 lbl_1_rodata_B48; /* 0xB48 */
extern f64 lbl_1_rodata_B50[8]; /* 0xB50 */
extern f32 lbl_1_rodata_B90[3][3]; /* 0xB90 */
extern f32 lbl_1_rodata_BB4[3][2]; /* 0xBB4 */
extern char lbl_1_data_0[7]; /* 0x0 */
extern char lbl_1_data_7[7]; /* 0x7 */
extern char lbl_1_data_E[6]; /* 0xE */
extern char lbl_1_data_14[7]; /* 0x14 */
extern char lbl_1_data_1B[7]; /* 0x1B */
extern u8 lbl_1_data_22[14]; /* 0x22 */
extern u8 lbl_1_data_30[64]; /* 0x30 */
extern s32 lbl_1_data_70[3]; /* 0x70 */
extern s32 lbl_1_data_7C[3]; /* 0x7C */
extern u8 lbl_1_data_88[16]; /* 0x88 */
extern char lbl_1_data_98[8]; /* 0x98 */
extern char lbl_1_data_A0[5]; /* 0xA0 */
extern u8 lbl_1_data_A5[7]; /* 0xA5 */
extern f32 lbl_1_data_AC[3]; /* 0xAC */
extern f32 lbl_1_data_B8[3]; /* 0xB8 */
extern u8 lbl_1_data_C4[16]; /* 0xC4 */
extern u8 lbl_1_data_D4[32]; /* 0xD4 */
extern char lbl_1_data_F4[32]; /* 0xF4 */
extern char lbl_1_data_114[30]; /* 0x114 */
extern char lbl_1_data_132[26]; /* 0x132 */
extern s32 lbl_1_data_14C; /* 0x14C */
extern s32 lbl_1_data_150; /* 0x150 */
extern char lbl_1_data_154[29]; /* 0x154 */
extern char lbl_1_data_171[29]; /* 0x171 */
extern u8 lbl_1_data_18E[34]; /* 0x18E */
extern u8 lbl_1_data_1B0[16]; /* 0x1B0 */
extern M741SNDVIEW lbl_1_data_1C0[16]; /* 0x1C0 */
extern M741RANGE lbl_1_data_280; /* 0x280 */
extern u16 lbl_1_data_290; /* 0x290 */
extern s32 lbl_1_data_294; /* 0x294 */
extern f32 lbl_1_data_298; /* 0x298 */
extern f32 lbl_1_data_29C[16]; /* 0x29C */
extern char lbl_1_data_2E0[]; /* 0x2E0 */
extern char lbl_1_data_2FB[]; /* 0x2FB */
extern char lbl_1_data_318[]; /* 0x318 */
extern char lbl_1_data_324[]; /* 0x324 */
extern char lbl_1_data_32C[]; /* 0x32C */
extern char lbl_1_data_340[]; /* 0x340 */
extern char lbl_1_data_355[]; /* 0x355 */
extern char lbl_1_data_36F[]; /* 0x36F */
extern char lbl_1_data_38C[]; /* 0x38C */
extern char lbl_1_data_3E8[]; /* 0x3E8 */
extern char lbl_1_data_408[11]; /* 0x408 */
extern char lbl_1_data_413[11]; /* 0x413 */
extern char lbl_1_data_41E[11]; /* 0x41E */
extern char lbl_1_data_429[11]; /* 0x429 */
extern char lbl_1_data_434[11]; /* 0x434 */
extern char lbl_1_data_43F[11]; /* 0x43F */
extern char lbl_1_data_44A[11]; /* 0x44A */
extern char lbl_1_data_455[11]; /* 0x455 */
extern char lbl_1_data_460[11]; /* 0x460 */
extern char lbl_1_data_46B[11]; /* 0x46B */
extern char lbl_1_data_476[11]; /* 0x476 */
extern char lbl_1_data_481[11]; /* 0x481 */
extern char lbl_1_data_48C[11]; /* 0x48C */
extern char lbl_1_data_497[11]; /* 0x497 */
extern char lbl_1_data_4A2[11]; /* 0x4A2 */
extern char lbl_1_data_4AD[11]; /* 0x4AD */
extern char lbl_1_data_4B8[11]; /* 0x4B8 */
extern char lbl_1_data_4C3[11]; /* 0x4C3 */
extern char lbl_1_data_4CE[11]; /* 0x4CE */
extern char lbl_1_data_4D9[11]; /* 0x4D9 */
extern char lbl_1_data_4E4[11]; /* 0x4E4 */
extern char lbl_1_data_4EF[11]; /* 0x4EF */
extern char lbl_1_data_4FA[11]; /* 0x4FA */
extern char lbl_1_data_505[11]; /* 0x505 */
extern char lbl_1_data_510[11]; /* 0x510 */
extern char lbl_1_data_51B[11]; /* 0x51B */
extern char lbl_1_data_526[11]; /* 0x526 */
extern char lbl_1_data_531[11]; /* 0x531 */
extern char lbl_1_data_53C[11]; /* 0x53C */
extern char lbl_1_data_547[11]; /* 0x547 */
extern char lbl_1_data_552[11]; /* 0x552 */
extern char lbl_1_data_55D[11]; /* 0x55D */
extern char lbl_1_data_568[11]; /* 0x568 */
extern char lbl_1_data_573[11]; /* 0x573 */
extern char lbl_1_data_57E[11]; /* 0x57E */
extern char lbl_1_data_589[11]; /* 0x589 */
extern char lbl_1_data_594[11]; /* 0x594 */
extern char lbl_1_data_59F[11]; /* 0x59F */
extern char lbl_1_data_5AA[11]; /* 0x5AA */
extern char lbl_1_data_5B5[11]; /* 0x5B5 */
extern char lbl_1_data_5C0[11]; /* 0x5C0 */
extern char lbl_1_data_5CB[11]; /* 0x5CB */
extern char lbl_1_data_5D6[11]; /* 0x5D6 */
extern char lbl_1_data_5E1[11]; /* 0x5E1 */
extern char lbl_1_data_5EC[11]; /* 0x5EC */
extern char lbl_1_data_5F7[11]; /* 0x5F7 */
extern char lbl_1_data_602[11]; /* 0x602 */
extern char lbl_1_data_60D[11]; /* 0x60D */
extern char lbl_1_data_618[11]; /* 0x618 */
extern char lbl_1_data_623[11]; /* 0x623 */
extern char lbl_1_data_62E[11]; /* 0x62E */
extern char lbl_1_data_639[11]; /* 0x639 */
extern char lbl_1_data_644[11]; /* 0x644 */
extern char lbl_1_data_64F[11]; /* 0x64F */
extern char lbl_1_data_65A[11]; /* 0x65A */
extern char lbl_1_data_665[11]; /* 0x665 */
extern char lbl_1_data_670[11]; /* 0x670 */
extern char lbl_1_data_67B[11]; /* 0x67B */
extern char lbl_1_data_686[11]; /* 0x686 */
extern char lbl_1_data_691[11]; /* 0x691 */
extern char lbl_1_data_69C[11]; /* 0x69C */
extern char lbl_1_data_6A7[11]; /* 0x6A7 */
extern char lbl_1_data_6B2[11]; /* 0x6B2 */
extern char lbl_1_data_6BD[11]; /* 0x6BD */
extern char lbl_1_data_6C8[11]; /* 0x6C8 */
extern char lbl_1_data_6D3[11]; /* 0x6D3 */
extern char lbl_1_data_6DE[11]; /* 0x6DE */
extern char lbl_1_data_6E9[11]; /* 0x6E9 */
extern char lbl_1_data_6F4[11]; /* 0x6F4 */
extern char lbl_1_data_6FF[11]; /* 0x6FF */
extern char lbl_1_data_70A[11]; /* 0x70A */
extern char lbl_1_data_715[11]; /* 0x715 */
extern char lbl_1_data_720[11]; /* 0x720 */
extern char lbl_1_data_72B[11]; /* 0x72B */
extern char lbl_1_data_736[11]; /* 0x736 */
extern char lbl_1_data_741[11]; /* 0x741 */
extern char lbl_1_data_74C[11]; /* 0x74C */
extern char lbl_1_data_757[11]; /* 0x757 */
extern char lbl_1_data_762[11]; /* 0x762 */
extern char lbl_1_data_76D[11]; /* 0x76D */
extern char lbl_1_data_778[11]; /* 0x778 */
extern char lbl_1_data_783[11]; /* 0x783 */
extern char lbl_1_data_78E[11]; /* 0x78E */
extern char lbl_1_data_799[11]; /* 0x799 */
extern char lbl_1_data_7A4[11]; /* 0x7A4 */
extern char lbl_1_data_7AF[11]; /* 0x7AF */
extern char lbl_1_data_7BA[11]; /* 0x7BA */
extern char lbl_1_data_7C5[11]; /* 0x7C5 */
extern char lbl_1_data_7D0[11]; /* 0x7D0 */
extern char lbl_1_data_7DB[11]; /* 0x7DB */
extern char lbl_1_data_7E6[11]; /* 0x7E6 */
extern char lbl_1_data_7F1[11]; /* 0x7F1 */
extern char lbl_1_data_7FC[11]; /* 0x7FC */
extern char lbl_1_data_807[11]; /* 0x807 */
extern char lbl_1_data_812[11]; /* 0x812 */
extern char lbl_1_data_81D[11]; /* 0x81D */
extern char lbl_1_data_828[11]; /* 0x828 */
extern char lbl_1_data_833[11]; /* 0x833 */
extern char lbl_1_data_83E[11]; /* 0x83E */
extern char lbl_1_data_849[11]; /* 0x849 */
extern char lbl_1_data_854[11]; /* 0x854 */
extern char lbl_1_data_85F[11]; /* 0x85F */
extern char lbl_1_data_86A[11]; /* 0x86A */
extern char lbl_1_data_875[11]; /* 0x875 */
extern char lbl_1_data_880[11]; /* 0x880 */
extern char lbl_1_data_88B[11]; /* 0x88B */
extern char lbl_1_data_896[11]; /* 0x896 */
extern char lbl_1_data_8A1[11]; /* 0x8A1 */
extern char lbl_1_data_8AC[11]; /* 0x8AC */
extern char lbl_1_data_8B7[11]; /* 0x8B7 */
extern char lbl_1_data_8C2[11]; /* 0x8C2 */
extern char lbl_1_data_8CD[11]; /* 0x8CD */
extern char lbl_1_data_8D8[11]; /* 0x8D8 */
extern char lbl_1_data_8E3[11]; /* 0x8E3 */
extern char lbl_1_data_8EE[11]; /* 0x8EE */
extern char lbl_1_data_8F9[11]; /* 0x8F9 */
extern char lbl_1_data_904[11]; /* 0x904 */
extern char lbl_1_data_90F[11]; /* 0x90F */
extern char lbl_1_data_91A[11]; /* 0x91A */
extern char lbl_1_data_925[11]; /* 0x925 */
extern char lbl_1_data_930[11]; /* 0x930 */
extern char lbl_1_data_93B[11]; /* 0x93B */
extern char lbl_1_data_946[11]; /* 0x946 */
extern char lbl_1_data_951[11]; /* 0x951 */
extern char lbl_1_data_95C[11]; /* 0x95C */
extern char lbl_1_data_967[11]; /* 0x967 */
extern char lbl_1_data_972[11]; /* 0x972 */
extern char lbl_1_data_97D[11]; /* 0x97D */
extern char lbl_1_data_988[11]; /* 0x988 */
extern char lbl_1_data_993[11]; /* 0x993 */
extern char lbl_1_data_99E[11]; /* 0x99E */
extern char lbl_1_data_9A9[11]; /* 0x9A9 */
extern char lbl_1_data_9B4[11]; /* 0x9B4 */
extern char lbl_1_data_9BF[11]; /* 0x9BF */
extern char lbl_1_data_9CA[11]; /* 0x9CA */
extern char lbl_1_data_9D5[11]; /* 0x9D5 */
extern char lbl_1_data_9E0[11]; /* 0x9E0 */
extern char lbl_1_data_9EB[11]; /* 0x9EB */
extern char lbl_1_data_9F6[11]; /* 0x9F6 */
extern char lbl_1_data_A01[11]; /* 0xA01 */
extern char lbl_1_data_A0C[11]; /* 0xA0C */
extern char lbl_1_data_A17[11]; /* 0xA17 */
extern char lbl_1_data_A22[11]; /* 0xA22 */
extern char lbl_1_data_A2D[11]; /* 0xA2D */
extern char lbl_1_data_A38[11]; /* 0xA38 */
extern char lbl_1_data_A43[11]; /* 0xA43 */
extern char lbl_1_data_A4E[11]; /* 0xA4E */
extern char lbl_1_data_A59[11]; /* 0xA59 */
extern char lbl_1_data_A64[11]; /* 0xA64 */
extern char lbl_1_data_A6F[11]; /* 0xA6F */
extern char lbl_1_data_A7A[11]; /* 0xA7A */
extern char lbl_1_data_A85[11]; /* 0xA85 */
extern char lbl_1_data_A90[11]; /* 0xA90 */
extern char lbl_1_data_A9B[11]; /* 0xA9B */
extern char lbl_1_data_AA6[11]; /* 0xAA6 */
extern char lbl_1_data_AB1[11]; /* 0xAB1 */
extern char lbl_1_data_ABC[11]; /* 0xABC */
extern char lbl_1_data_AC7[11]; /* 0xAC7 */
extern char lbl_1_data_AD2[11]; /* 0xAD2 */
extern char lbl_1_data_ADD[11]; /* 0xADD */
extern char lbl_1_data_AE8[11]; /* 0xAE8 */
extern char lbl_1_data_AF3[11]; /* 0xAF3 */
extern char lbl_1_data_AFE[11]; /* 0xAFE */
extern char lbl_1_data_B09[11]; /* 0xB09 */
extern char lbl_1_data_B14[11]; /* 0xB14 */
extern char lbl_1_data_B1F[11]; /* 0xB1F */
extern char lbl_1_data_B2A[11]; /* 0xB2A */
extern char lbl_1_data_B35[11]; /* 0xB35 */
extern char lbl_1_data_B40[11]; /* 0xB40 */
extern char lbl_1_data_B4B[11]; /* 0xB4B */
extern char lbl_1_data_B56[11]; /* 0xB56 */
extern char lbl_1_data_B61[11]; /* 0xB61 */
extern char lbl_1_data_B6C[11]; /* 0xB6C */
extern char lbl_1_data_B77[11]; /* 0xB77 */
extern char lbl_1_data_B82[11]; /* 0xB82 */
extern char lbl_1_data_B8D[11]; /* 0xB8D */
extern char lbl_1_data_B98[11]; /* 0xB98 */
extern char lbl_1_data_BA3[11]; /* 0xBA3 */
extern char lbl_1_data_BAE[11]; /* 0xBAE */
extern char lbl_1_data_BB9[11]; /* 0xBB9 */
extern char lbl_1_data_BC4[11]; /* 0xBC4 */
extern char lbl_1_data_BCF[11]; /* 0xBCF */
extern char lbl_1_data_BDA[11]; /* 0xBDA */
extern char lbl_1_data_BE5[11]; /* 0xBE5 */
extern char lbl_1_data_BF0[11]; /* 0xBF0 */
extern char lbl_1_data_BFB[11]; /* 0xBFB */
extern char lbl_1_data_C06[11]; /* 0xC06 */
extern char lbl_1_data_C11[11]; /* 0xC11 */
extern char lbl_1_data_C1C[11]; /* 0xC1C */
extern char lbl_1_data_C27[11]; /* 0xC27 */
extern char lbl_1_data_C32[11]; /* 0xC32 */
extern char lbl_1_data_C3D[11]; /* 0xC3D */
extern char lbl_1_data_C48[11]; /* 0xC48 */
extern char lbl_1_data_C53[11]; /* 0xC53 */
extern char lbl_1_data_C5E[11]; /* 0xC5E */
extern char lbl_1_data_C69[11]; /* 0xC69 */
extern char * lbl_1_data_C74[]; /* 0xC74 */
extern char lbl_1_data_F84[]; /* 0xF84 */
extern char lbl_1_data_FAC[]; /* 0xFAC */
extern char lbl_1_data_FC9[]; /* 0xFC9 */
extern char lbl_1_data_FE8[56]; /* 0xFE8 */
extern void * lbl_1_data_1020; /* 0x1020 */
extern u8 lbl_1_data_1030; /* 0x1030 */
extern u8 lbl_1_data_1040; /* 0x1040 */
extern u8 lbl_1_data_1041; /* 0x1041 */
extern u8 lbl_1_data_1042; /* 0x1042 */
extern u8 lbl_1_data_1043; /* 0x1043 */
extern char lbl_1_data_1044[]; /* 0x1044 */
extern char lbl_1_data_1059[]; /* 0x1059 */
extern char lbl_1_data_1073[]; /* 0x1073 */
extern char lbl_1_data_108E[]; /* 0x108E */
extern u8 lbl_1_data_10B0[]; /* 0x10B0 */
extern M741DELEGATE lbl_1_data_10C0; /* 0x10C0 */
extern u8 lbl_1_data_10CC; /* 0x10CC */
extern u8 lbl_1_data_10CD; /* 0x10CD */
extern u8 lbl_1_data_10CE; /* 0x10CE */
extern u8 lbl_1_data_10CF; /* 0x10CF */
extern char lbl_1_data_10ED[]; /* 0x10ED */
extern char lbl_1_data_1107[]; /* 0x1107 */
extern u8 lbl_1_data_1128[]; /* 0x1128 */
extern GAMESHELLVTBL ShellBaseVtbl; /* 0x1140 */
extern char lbl_1_data_11A8[]; /* 0x11A8 */
extern char lbl_1_data_11C5[]; /* 0x11C5 */
extern u8 lbl_1_data_11E0; /* 0x11E0 */
extern u16 lbl_1_data_11E2; /* 0x11E2 */
extern char lbl_1_data_11E4[]; /* 0x11E4 */
extern char lbl_1_data_11F9[]; /* 0x11F9 */
extern char lbl_1_data_1213[]; /* 0x1213 */
extern u8 lbl_1_data_1230[]; /* 0x1230 */
extern u8 lbl_1_data_1234[16]; /* 0x1234 */
extern char lbl_1_data_1244[29]; /* 0x1244 */
extern char lbl_1_data_1261[26]; /* 0x1261 */
extern char lbl_1_data_127B[29]; /* 0x127B */
extern u8 lbl_1_data_1298[16]; /* 0x1298 */
extern u8 ThreadVtbl[16]; /* 0x12A8 */
extern char lbl_1_data_12B8[]; /* 0x12B8 */
extern char lbl_1_data_12C3[]; /* 0x12C3 */
extern char lbl_1_data_12DC[]; /* 0x12DC */
extern char lbl_1_data_1319[]; /* 0x1319 */
extern s32 lbl_1_bss_0; /* 0x0 */
extern s32 lbl_1_bss_4; /* 0x4 */
extern s32 lbl_1_bss_8; /* 0x8 */
extern void * lbl_1_bss_C; /* 0xC */
extern GAMESHELL *ShellInst; /* 0x10 */
extern s32 lbl_1_bss_18; /* 0x18 */
extern s32 lbl_1_bss_1C; /* 0x1C */
extern s32 lbl_1_bss_20; /* 0x20 */
extern M741SHADOW *lbl_1_bss_24; /* 0x24: shadow */
extern f32 lbl_1_bss_28; /* 0x28 */
extern M741VIEW *lbl_1_bss_2C[2]; /* 0x2C: two view objects */
extern M741MODEL2 *lbl_1_bss_34[2][4]; /* 0x34: two sets of four cloud models */
extern s32 lbl_1_bss_54; /* 0x54 */
extern s32 lbl_1_bss_58[4]; /* 0x58 */
extern M741REG *lbl_1_bss_68; /* 0x68: object registry */
extern M741CAMOBJ *lbl_1_bss_6C; /* 0x6C: camera object */
extern s32 lbl_1_bss_78; /* 0x78 */
extern s32 lbl_1_bss_7C; /* 0x7C */
extern s32 lbl_1_bss_80; /* 0x80 */
extern s8 lbl_1_bss_84; /* 0x84 */
extern s8 lbl_1_bss_85; /* 0x85 */
extern u8 lbl_1_bss_86; /* 0x86 */
extern u8 lbl_1_bss_88[12]; /* 0x88 */
extern M741SCOREBOX *lbl_1_bss_94; /* 0x94: left score box */
extern u8 lbl_1_bss_98[12]; /* 0x98 */
extern M741SCOREBOX *lbl_1_bss_A4; /* 0xA4: right score box */
extern u8 lbl_1_bss_A8; /* 0xA8 */
extern MGSCORE *lbl_1_bss_AC[3]; /* 0xAC */
extern f32 lbl_1_bss_B8; /* 0xB8 */
extern f32 lbl_1_bss_BC; /* 0xBC */
extern s32 lbl_1_bss_C0; /* 0xC0 */
extern s8 lbl_1_bss_C4; /* 0xC4 */
extern u16 lbl_1_bss_C8; /* 0xC8 */
extern SPRCACHE *lbl_1_bss_D0; /* 0xD0: sprite cache */
extern OPHEAP *lbl_1_bss_D8; /* 0xD8: operator new heap */
extern void * lbl_1_bss_E0; /* 0xE0 */
extern void * lbl_1_bss_E8; /* 0xE8 */
extern EVHUB *lbl_1_bss_F0; /* 0xF0 */
extern u8 lbl_1_bss_F8[12]; /* 0xF8 */
extern s32 lbl_1_bss_104[2]; /* 0x104 */
extern s32 lbl_1_bss_10C; /* 0x10C */
extern s32 ShellTimeA; /* 0x110 */
extern s32 ShellTimeB; /* 0x114 */
extern s32 ShellTimeC; /* 0x118 */
extern u8 ShellExitNormal; /* 0x11C */
extern u8 ShellNoFade; /* 0x11D */
extern u8 lbl_1_bss_120; /* 0x120 */
extern u8 lbl_1_bss_121; /* 0x121 */
extern M741MT RandState; /* 0x128 */
extern u8 lbl_1_bss_AF0; /* 0xAF0 */
extern u8 lbl_1_bss_AF1; /* 0xAF1 */
extern u8 lbl_1_bss_AF2; /* 0xAF2 */
extern u8 lbl_1_bss_AF3; /* 0xAF3 */
extern u8 lbl_1_bss_AF4; /* 0xAF4 */
extern u8 lbl_1_bss_AF5[7]; /* 0xAF5 */
extern u8 lbl_1_bss_AFC; /* 0xAFC */
extern u8 lbl_1_bss_AFD; /* 0xAFD */
extern u8 lbl_1_bss_B00; /* 0xB00 */

#endif
