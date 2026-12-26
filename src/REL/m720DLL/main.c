#include "dolphin.h"
#include "game/audio.h"
#include "game/sprite.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/memory.h"
#include "game/mic.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"

/* m720DLL is a C++ minigame built on the same small engine as m784DLL: a game shell object
 * (derived from a thread class) runs the game on its own OS thread and an om object
 * (GameShell_ObjFunc) watches for exit. Section layout (splits.txt): main 0x0-0x2883C, runtime,
 * executor (0x29280), thread.c (0x29324), timer.c (0x299F4). */

#include "string.h"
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

/* Base shell (0x30 bytes); the derived M720GAME is 0x378 bytes. */
typedef struct GameShell_s {
    /* 0x00 */ GAMESHELLVTBL *vtbl;
    /* 0x04 */ s32 winner[8]; /* player slots, -1 = empty; the group is packed in the high half while sorting */
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
} GAMESHELL;

/* Derived game object, built by fn_1_69A8 (derived ctor) and allocated by ObjectSetup. */
typedef struct M720Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x338]; /* thread object: vtbl at +0x30 (data_388 + 0x18), OSThread at +0x38, see thread.c */
    /* 0x368 */ u8 unk368;
    /* 0x36C */ void *holders; /* array of 2 model record holders (fn_1_F89C) */
    /* 0x370 */ void *timer; /* 4 byte timer wrapper object (fn_1_299F4), MgTimer id at +0 */
    /* 0x374 */ struct M720Engine_s *engine; /* 0x54 byte object: hub holder (+0), registry (+4), world (+0x34) */
} M720GAME;

/* Virtual call that loads the vtable through the object pointer register. */
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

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

extern OPHEAP *lbl_1_bss_80;
extern s32 lbl_1_rodata_6C0;
extern s32 lbl_1_rodata_D38;
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);

/* Red-black tree nodes (std::map / std::set instances); bit 0 of parent is the colour (1 = red). */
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

/* std::map layout: size, root (&root doubles as the header node end()), comparator byte, begin. */
typedef struct SprCache_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRNODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRNODE *begin;
} SPRCACHE;

typedef struct M720Functor_s M720FUNCTOR;

typedef struct M720FnNode_s {
    /* 0x0 */ struct M720FnNode_s *left;
    /* 0x4 */ struct M720FnNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ M720FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also end()), begin. The empty comparator byte overlaps begin. */
typedef struct M720FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M720EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

typedef struct M720EvNode_s {
    /* 0x0 */ struct M720EvNode_s *left;
    /* 0x4 */ struct M720EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

typedef struct M720EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

typedef struct M720FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M720EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

/* Delayed event queue: vector (capacity, count, data) plus the comparator byte. */
typedef struct M720PQ_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ struct M720QEnt_s *data;
    /* 0xC */ u8 cmp;
} M720PQ;

/* Event hub (singleton at bss_88): map of key -> listener set, then the delayed queue. */
typedef struct M720EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M720PQ queue; /* delayed events: heap of M720QENT (std::priority_queue) */
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M720EVHUB;

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern int printf(const void *fmt, ...);
extern void fn_800F6464(void); /* abort */

/* Tree/set/map helpers (job r1p1). */
void fn_1_14688(SPRNODE *x, SPRNODE *root);
void fn_1_14AC8(SPRNODE *x, SPRNODE **root);
void fn_1_14B90(SPRNODE *x, SPRNODE **root);
void fn_1_19ECC(EVMAP *m, s32 key, M720FUNCTOR *f);
void fn_1_1AA64(M720FUNCTOR *f, s32 key);
void fn_1_1A95C(void *thisP);
EVNODE *fn_1_1B1C8(EVNODE **out, EVMAP *m, s32 *key);
void fn_1_1B2D4(void *itp);
EVINS *fn_1_1BB6C(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_1BD00(SPRCACHE *m, SPRNODE *n);
FNINS *fn_1_1C160(FNINS *out, FNSET *s, M720FUNCTOR **key);
FNSET *fn_1_1C29C(FNSET *dst, FNSET *src);
void fn_1_1C3A0(FNSET *s, u8 *a, u8 *b);
EVNODE *fn_1_1C4C8(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_1C608(FNSET *s, FNNODE *parent, u8 left, u8 upd, M720FUNCTOR **key);
FNNODE *fn_1_1C754(FNSET *dst, FNNODE *src);
void fn_1_1CE44(u32 *p, u8 red);
void fn_1_1CE70(FNNODE *n, u8 red);
u8 fn_1_1CE9C(FNNODE *n);
void fn_1_1CECC(u32 *p, u32 v);
EVPAIR *fn_1_1DDFC(EVPAIR *out, s32 key, FNSET *set);
void fn_1_1DF60(void *alloc, void *p, s32 n);
void fn_1_1DFE0(void *alloc, void *dst, void *src);
EVPAIR *fn_1_1E034(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1E080(FNSET *dst, FNSET *src);
void fn_1_1E0BC(void *alloc, M720FUNCTOR **dst, M720FUNCTOR **src);
void *fn_1_1E0F0(void *alloc, u32 n, void *hint);
void fn_1_1F184(char *msg);
void fn_1_1FCE0(SPRCACHE *m, u8 *cmp, u8 *unused);
typedef struct M720IntVec_s M720INTVEC;
typedef struct M720Vec_s M720VEC;
typedef struct M720MT_s M720MT;
typedef struct M720S16Vec_s M720S16VEC;
typedef struct M720MotVec_s M720MOTVEC;

typedef struct M720Head_s M720HEAD;
typedef struct M720Bound_s M720BOUND;
typedef struct M720Listeners_s M720LISTENERS;
typedef struct M720PlayerRef_s M720PLAYERREF;
typedef struct M720Ctrl_s M720CTRL;
typedef struct M720Com_s M720COM;
M720INTVEC *fn_1_7F0(M720INTVEC *thisP, s16 del);
M720INTVEC *fn_1_884(M720INTVEC *thisP, s16 del);
void fn_1_1F5C8(void *alloc, void *p, s32 n);
f32 *fn_1_15BCC(f32 *thisP, f32 a, f32 b, f32 v);
M720HEAD *fn_1_1548C(M720HEAD *thisP, u16 id, f32 v);
void fn_1_1FC0C(SPRNODE **out, SPRCACHE *m, SPRPAIR *pair);
void fn_1_1F394(M720LISTENERS *thisP, M720FUNCTOR *f, s32 key);
void fn_1_56CC(M720LISTENERS *thisP, M720BOUND *b, s32 key);
M720LISTENERS *fn_1_1F1C0(M720LISTENERS *thisP, s32 key);
s32 fn_1_4F68(Vec *pos);
M720CTRL *fn_1_3B68(M720CTRL *thisP, M720PLAYERREF *parent);
M720COM *fn_1_3E68(M720COM *thisP, M720PLAYERREF *parent, s32 dif);
void *fn_1_0(M720PLAYERREF *parent, s32 plIdx);
SPRNODE *fn_1_1FD20(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);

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
extern s32 ThreadYield(void *thread, s32 arg);
typedef struct M720Entity_s M720ENTITY;
void fn_1_2DF0(M720ENTITY *a0);
void *fn_1_2CC8(M720ENTITY *a0, s16 a1);
s32 SecToFrames(s32 sec);
f64 SecToFramesF(f64 sec);

/* ===== Data and bss objects (declared; section layout comes from splits.txt) ===== */
extern u8 lbl_1_data_0[0xC]; /* 0x0 */
extern u8 lbl_1_data_C[0xC]; /* 0xC */
extern u8 lbl_1_data_18[0xC]; /* 0x18 */
extern u8 lbl_1_data_24[0xC]; /* 0x24 */
extern u8 lbl_1_data_30[0xC]; /* 0x30 */
extern u8 lbl_1_data_3C[0xC]; /* 0x3C */
extern u8 lbl_1_data_48[0xC]; /* 0x48 */
extern u8 lbl_1_data_54[0xC]; /* 0x54 */
extern u8 lbl_1_data_60[0xC]; /* 0x60 */
extern u8 lbl_1_data_6C[0xC]; /* 0x6C */
extern u8 lbl_1_data_78[0xC]; /* 0x78 */
extern u8 lbl_1_data_84[0xC]; /* 0x84 */
extern u8 lbl_1_data_90[0xC]; /* 0x90 */
extern u8 lbl_1_data_9C[0xC]; /* 0x9C */
extern f32 lbl_1_data_A8; /* 0xA8 */
extern u8 lbl_1_data_AC[0xC]; /* 0xAC */
extern u8 lbl_1_data_B8[0xC]; /* 0xB8 */
extern u8 lbl_1_data_C4[0xC]; /* 0xC4 */
extern u8 lbl_1_data_D0[0xC]; /* 0xD0 */
extern u8 lbl_1_data_DC[0xC]; /* 0xDC */
extern u8 lbl_1_data_E8[0x10]; /* 0xE8 */
extern u8 lbl_1_data_F8[0x1E]; /* 0xF8 */
extern u8 lbl_1_data_116[0x1D]; /* 0x116 */
extern u8 lbl_1_data_133[0x1D]; /* 0x133 */
extern u8 lbl_1_data_150[0x10]; /* 0x150 */
extern u8 lbl_1_data_160[0x10]; /* 0x160 */
extern u8 lbl_1_data_170[0xC]; /* 0x170 */
extern u8 lbl_1_data_17C[0xC]; /* 0x17C */
extern u8 lbl_1_data_188[0xC]; /* 0x188 */
extern u8 lbl_1_data_194[0xC]; /* 0x194 */
extern u8 lbl_1_data_1A0[0xC]; /* 0x1A0 */
extern u8 lbl_1_data_1AC[0xC]; /* 0x1AC */
extern u8 lbl_1_data_1B8[0xC]; /* 0x1B8 */
extern u8 lbl_1_data_1C4[0xC]; /* 0x1C4 */
extern u8 lbl_1_data_1D0[0xC]; /* 0x1D0 */
extern u8 lbl_1_data_1DC[0xC]; /* 0x1DC */
extern u8 lbl_1_data_1E8[0xC]; /* 0x1E8 */
extern u8 lbl_1_data_1F4[0xC]; /* 0x1F4 */
extern u8 lbl_1_data_200[0x20]; /* 0x200 */
extern u8 lbl_1_data_220[0x10]; /* 0x220 */
extern u8 lbl_1_data_230[0xC]; /* 0x230 */
extern u8 lbl_1_data_23C[0xC]; /* 0x23C */
extern u8 lbl_1_data_248[0xC]; /* 0x248 */
extern u8 lbl_1_data_254[0xC]; /* 0x254 */
extern u8 lbl_1_data_260[0xC]; /* 0x260 */
extern u8 lbl_1_data_26C[0xC]; /* 0x26C */
extern u8 lbl_1_data_278[0xC]; /* 0x278 */
extern u8 lbl_1_data_284[0xC]; /* 0x284 */
extern u8 lbl_1_data_290[0xC]; /* 0x290 */
extern u8 lbl_1_data_29C[0xC]; /* 0x29C */
extern u8 lbl_1_data_2A8[0xC]; /* 0x2A8 */
extern u8 lbl_1_data_2B4[0x10]; /* 0x2B4 */
extern u8 lbl_1_data_2C4[0x14]; /* 0x2C4 */
extern u8 lbl_1_data_2D8[0x14]; /* 0x2D8 */
extern u8 lbl_1_data_2EC[0x10]; /* 0x2EC */
extern u8 lbl_1_data_2FC[0x14]; /* 0x2FC */
extern u8 lbl_1_data_310[0x10]; /* 0x310 */
extern u8 lbl_1_data_320[0x10]; /* 0x320 */
extern u8 lbl_1_data_330[0x10]; /* 0x330 */
extern u8 lbl_1_data_340[0x10]; /* 0x340 */
extern u8 lbl_1_data_350[0x1D]; /* 0x350 */
extern u8 lbl_1_data_36D[0x1B]; /* 0x36D */
extern u8 lbl_1_data_388[0x30]; /* 0x388 */
extern u8 lbl_1_data_3B8[0x10]; /* 0x3B8 */
extern char lbl_1_data_3C8[0x58]; /* 0x3C8 */
extern u8 lbl_1_data_420[0x24]; /* 0x420 */
extern u8 lbl_1_data_444[0x24]; /* 0x444 */
extern u8 lbl_1_data_468[0x18]; /* 0x468 */
extern u8 lbl_1_data_480[0x18]; /* 0x480 */
extern u8 lbl_1_data_498[0x10]; /* 0x498 */
extern u8 lbl_1_data_4A8[0x10]; /* 0x4A8 */
extern u8 lbl_1_data_4B8[0xC]; /* 0x4B8 */
extern u8 lbl_1_data_4C4[0xC]; /* 0x4C4 */
extern u8 lbl_1_data_4D0[0xC]; /* 0x4D0 */
extern u8 lbl_1_data_4DC[0xC]; /* 0x4DC */
extern u8 lbl_1_data_4E8[0x30]; /* 0x4E8 */
extern u8 lbl_1_data_518[0x10]; /* 0x518 */
extern u8 lbl_1_data_528[0xC]; /* 0x528 */
extern u8 lbl_1_data_534[0xC]; /* 0x534 */
extern u8 lbl_1_data_540[0xC]; /* 0x540 */
extern u8 lbl_1_data_54C[0x48]; /* 0x54C */
extern u8 lbl_1_data_594[0x14]; /* 0x594 */
extern u8 lbl_1_data_5A8[0xC]; /* 0x5A8 */
extern u8 lbl_1_data_5B4[0xC]; /* 0x5B4 */
extern u8 lbl_1_data_5C0[0x8]; /* 0x5C0 */
extern u8 lbl_1_data_5C8[0xC]; /* 0x5C8 */
extern u8 lbl_1_data_5D4[0x10]; /* 0x5D4 */
extern u8 lbl_1_data_5E4[0x10]; /* 0x5E4 */
extern u8 lbl_1_data_5F4[0x10]; /* 0x5F4 */
extern u8 lbl_1_data_604[0x10]; /* 0x604 */
extern u8 lbl_1_data_614[0x10]; /* 0x614 */
extern u8 lbl_1_data_624[0x14]; /* 0x624 */
extern u8 lbl_1_data_638[0x28]; /* 0x638 */
extern u8 lbl_1_data_660[0xC]; /* 0x660 */
extern u8 lbl_1_data_66C[0xC]; /* 0x66C */
extern u8 lbl_1_data_678[0xC]; /* 0x678 */
extern u8 lbl_1_data_684[0xC]; /* 0x684 */
extern u8 lbl_1_data_690[0xC]; /* 0x690 */
extern u8 lbl_1_data_69C[0xC]; /* 0x69C */
extern u8 lbl_1_data_6A8[0xC]; /* 0x6A8 */
extern u8 lbl_1_data_6B4[0xC]; /* 0x6B4 */
extern s32 lbl_1_data_6C0; /* 0x6C0 */
extern u8 lbl_1_data_6C4[0xC]; /* 0x6C4 */
extern u8 lbl_1_data_6D0[0xC]; /* 0x6D0 */
extern u8 lbl_1_data_6DC[0xC]; /* 0x6DC */
extern u8 lbl_1_data_6E8[0xC]; /* 0x6E8 */
extern u8 lbl_1_data_6F4[0x10]; /* 0x6F4 */
extern u8 lbl_1_data_704[0x14]; /* 0x704 */
extern u8 lbl_1_data_718[0xC]; /* 0x718 */
extern u8 lbl_1_data_724[0xC]; /* 0x724 */
extern u8 lbl_1_data_730[0xC]; /* 0x730 */
extern u8 lbl_1_data_73C[0xC]; /* 0x73C */
extern u8 lbl_1_data_748[0x5]; /* 0x748 */
extern u8 lbl_1_data_74D[0x7]; /* 0x74D */
extern char *lbl_1_data_754[2]; /* 0x754, node names */
extern u8 lbl_1_data_75C[0x20]; /* 0x75C */
extern u8 lbl_1_data_77C[0x14]; /* 0x77C */
extern u8 lbl_1_data_790[0xC0]; /* 0x790 */
extern u8 lbl_1_data_850[0x10]; /* 0x850 */
extern u8 lbl_1_data_860[0x1B]; /* 0x860 */
extern u8 lbl_1_data_87B[0x1D]; /* 0x87B */
extern char lbl_1_data_898[0xC]; /* 0x898 */
extern char lbl_1_data_8A4[0x8]; /* 0x8A4 */
extern char lbl_1_data_8AC[0x14]; /* 0x8AC */
extern u8 lbl_1_data_8C0[0x15]; /* 0x8C0 */
extern u8 lbl_1_data_8D5[0x1A]; /* 0x8D5 */
extern u8 lbl_1_data_8EF[0x1D]; /* 0x8EF */
extern u8 lbl_1_data_90C[0x24]; /* 0x90C */
extern u8 lbl_1_data_930[0x20]; /* 0x930 */
extern u8 lbl_1_data_950[0xB]; /* 0x950 */
extern u8 lbl_1_data_95B[0xB]; /* 0x95B */
extern u8 lbl_1_data_966[0xB]; /* 0x966 */
extern u8 lbl_1_data_971[0xB]; /* 0x971 */
extern u8 lbl_1_data_97C[0xB]; /* 0x97C */
extern u8 lbl_1_data_987[0xB]; /* 0x987 */
extern u8 lbl_1_data_992[0xB]; /* 0x992 */
extern u8 lbl_1_data_99D[0xB]; /* 0x99D */
extern u8 lbl_1_data_9A8[0xB]; /* 0x9A8 */
extern u8 lbl_1_data_9B3[0xB]; /* 0x9B3 */
extern u8 lbl_1_data_9BE[0xB]; /* 0x9BE */
extern u8 lbl_1_data_9C9[0xB]; /* 0x9C9 */
extern u8 lbl_1_data_9D4[0xB]; /* 0x9D4 */
extern u8 lbl_1_data_9DF[0xB]; /* 0x9DF */
extern u8 lbl_1_data_9EA[0xB]; /* 0x9EA */
extern u8 lbl_1_data_9F5[0xB]; /* 0x9F5 */
extern u8 lbl_1_data_A00[0xB]; /* 0xA00 */
extern u8 lbl_1_data_A0B[0xB]; /* 0xA0B */
extern u8 lbl_1_data_A16[0xB]; /* 0xA16 */
extern u8 lbl_1_data_A21[0xB]; /* 0xA21 */
extern u8 lbl_1_data_A2C[0xB]; /* 0xA2C */
extern u8 lbl_1_data_A37[0xB]; /* 0xA37 */
extern u8 lbl_1_data_A42[0xB]; /* 0xA42 */
extern u8 lbl_1_data_A4D[0xB]; /* 0xA4D */
extern u8 lbl_1_data_A58[0xB]; /* 0xA58 */
extern u8 lbl_1_data_A63[0xB]; /* 0xA63 */
extern u8 lbl_1_data_A6E[0xB]; /* 0xA6E */
extern u8 lbl_1_data_A79[0xB]; /* 0xA79 */
extern u8 lbl_1_data_A84[0xB]; /* 0xA84 */
extern u8 lbl_1_data_A8F[0xB]; /* 0xA8F */
extern u8 lbl_1_data_A9A[0xB]; /* 0xA9A */
extern u8 lbl_1_data_AA5[0xB]; /* 0xAA5 */
extern u8 lbl_1_data_AB0[0xB]; /* 0xAB0 */
extern u8 lbl_1_data_ABB[0xB]; /* 0xABB */
extern u8 lbl_1_data_AC6[0xB]; /* 0xAC6 */
extern u8 lbl_1_data_AD1[0xB]; /* 0xAD1 */
extern u8 lbl_1_data_ADC[0xB]; /* 0xADC */
extern u8 lbl_1_data_AE7[0xB]; /* 0xAE7 */
extern u8 lbl_1_data_AF2[0xB]; /* 0xAF2 */
extern u8 lbl_1_data_AFD[0xB]; /* 0xAFD */
extern u8 lbl_1_data_B08[0xB]; /* 0xB08 */
extern u8 lbl_1_data_B13[0xB]; /* 0xB13 */
extern u8 lbl_1_data_B1E[0xB]; /* 0xB1E */
extern u8 lbl_1_data_B29[0xB]; /* 0xB29 */
extern u8 lbl_1_data_B34[0xB]; /* 0xB34 */
extern u8 lbl_1_data_B3F[0xB]; /* 0xB3F */
extern u8 lbl_1_data_B4A[0xB]; /* 0xB4A */
extern u8 lbl_1_data_B55[0xB]; /* 0xB55 */
extern u8 lbl_1_data_B60[0xB]; /* 0xB60 */
extern u8 lbl_1_data_B6B[0xB]; /* 0xB6B */
extern u8 lbl_1_data_B76[0xB]; /* 0xB76 */
extern u8 lbl_1_data_B81[0xB]; /* 0xB81 */
extern u8 lbl_1_data_B8C[0xB]; /* 0xB8C */
extern u8 lbl_1_data_B97[0xB]; /* 0xB97 */
extern u8 lbl_1_data_BA2[0xB]; /* 0xBA2 */
extern u8 lbl_1_data_BAD[0xB]; /* 0xBAD */
extern u8 lbl_1_data_BB8[0xB]; /* 0xBB8 */
extern u8 lbl_1_data_BC3[0xB]; /* 0xBC3 */
extern u8 lbl_1_data_BCE[0xB]; /* 0xBCE */
extern u8 lbl_1_data_BD9[0xB]; /* 0xBD9 */
extern u8 lbl_1_data_BE4[0xB]; /* 0xBE4 */
extern u8 lbl_1_data_BEF[0xB]; /* 0xBEF */
extern u8 lbl_1_data_BFA[0xB]; /* 0xBFA */
extern u8 lbl_1_data_C05[0xB]; /* 0xC05 */
extern u8 lbl_1_data_C10[0xB]; /* 0xC10 */
extern u8 lbl_1_data_C1B[0xB]; /* 0xC1B */
extern u8 lbl_1_data_C26[0xB]; /* 0xC26 */
extern u8 lbl_1_data_C31[0xB]; /* 0xC31 */
extern u8 lbl_1_data_C3C[0xB]; /* 0xC3C */
extern u8 lbl_1_data_C47[0xB]; /* 0xC47 */
extern u8 lbl_1_data_C52[0xB]; /* 0xC52 */
extern u8 lbl_1_data_C5D[0xB]; /* 0xC5D */
extern u8 lbl_1_data_C68[0xB]; /* 0xC68 */
extern u8 lbl_1_data_C73[0xB]; /* 0xC73 */
extern u8 lbl_1_data_C7E[0xB]; /* 0xC7E */
extern u8 lbl_1_data_C89[0xB]; /* 0xC89 */
extern u8 lbl_1_data_C94[0xB]; /* 0xC94 */
extern u8 lbl_1_data_C9F[0xB]; /* 0xC9F */
extern u8 lbl_1_data_CAA[0xB]; /* 0xCAA */
extern u8 lbl_1_data_CB5[0xB]; /* 0xCB5 */
extern u8 lbl_1_data_CC0[0xB]; /* 0xCC0 */
extern u8 lbl_1_data_CCB[0xB]; /* 0xCCB */
extern u8 lbl_1_data_CD6[0xB]; /* 0xCD6 */
extern u8 lbl_1_data_CE1[0xB]; /* 0xCE1 */
extern u8 lbl_1_data_CEC[0xB]; /* 0xCEC */
extern u8 lbl_1_data_CF7[0xB]; /* 0xCF7 */
extern u8 lbl_1_data_D02[0xB]; /* 0xD02 */
extern u8 lbl_1_data_D0D[0xB]; /* 0xD0D */
extern u8 lbl_1_data_D18[0xB]; /* 0xD18 */
extern u8 lbl_1_data_D23[0xB]; /* 0xD23 */
extern u8 lbl_1_data_D2E[0xB]; /* 0xD2E */
extern u8 lbl_1_data_D39[0xB]; /* 0xD39 */
extern u8 lbl_1_data_D44[0xB]; /* 0xD44 */
extern u8 lbl_1_data_D4F[0xB]; /* 0xD4F */
extern u8 lbl_1_data_D5A[0xB]; /* 0xD5A */
extern u8 lbl_1_data_D65[0xB]; /* 0xD65 */
extern u8 lbl_1_data_D70[0xB]; /* 0xD70 */
extern u8 lbl_1_data_D7B[0xB]; /* 0xD7B */
extern u8 lbl_1_data_D86[0xB]; /* 0xD86 */
extern u8 lbl_1_data_D91[0xB]; /* 0xD91 */
extern u8 lbl_1_data_D9C[0xB]; /* 0xD9C */
extern u8 lbl_1_data_DA7[0xB]; /* 0xDA7 */
extern u8 lbl_1_data_DB2[0xB]; /* 0xDB2 */
extern u8 lbl_1_data_DBD[0xB]; /* 0xDBD */
extern u8 lbl_1_data_DC8[0xB]; /* 0xDC8 */
extern u8 lbl_1_data_DD3[0xB]; /* 0xDD3 */
extern u8 lbl_1_data_DDE[0xB]; /* 0xDDE */
extern u8 lbl_1_data_DE9[0xB]; /* 0xDE9 */
extern u8 lbl_1_data_DF4[0xB]; /* 0xDF4 */
extern u8 lbl_1_data_DFF[0xB]; /* 0xDFF */
extern u8 lbl_1_data_E0A[0xB]; /* 0xE0A */
extern u8 lbl_1_data_E15[0xB]; /* 0xE15 */
extern u8 lbl_1_data_E20[0xB]; /* 0xE20 */
extern u8 lbl_1_data_E2B[0xB]; /* 0xE2B */
extern u8 lbl_1_data_E36[0xB]; /* 0xE36 */
extern u8 lbl_1_data_E41[0xB]; /* 0xE41 */
extern u8 lbl_1_data_E4C[0xB]; /* 0xE4C */
extern u8 lbl_1_data_E57[0xB]; /* 0xE57 */
extern u8 lbl_1_data_E62[0xB]; /* 0xE62 */
extern u8 lbl_1_data_E6D[0xB]; /* 0xE6D */
extern u8 lbl_1_data_E78[0xB]; /* 0xE78 */
extern u8 lbl_1_data_E83[0xB]; /* 0xE83 */
extern u8 lbl_1_data_E8E[0xB]; /* 0xE8E */
extern u8 lbl_1_data_E99[0xB]; /* 0xE99 */
extern u8 lbl_1_data_EA4[0xB]; /* 0xEA4 */
extern u8 lbl_1_data_EAF[0xB]; /* 0xEAF */
extern u8 lbl_1_data_EBA[0xB]; /* 0xEBA */
extern u8 lbl_1_data_EC5[0xB]; /* 0xEC5 */
extern u8 lbl_1_data_ED0[0xB]; /* 0xED0 */
extern u8 lbl_1_data_EDB[0xB]; /* 0xEDB */
extern u8 lbl_1_data_EE6[0xB]; /* 0xEE6 */
extern u8 lbl_1_data_EF1[0xB]; /* 0xEF1 */
extern u8 lbl_1_data_EFC[0xB]; /* 0xEFC */
extern u8 lbl_1_data_F07[0xB]; /* 0xF07 */
extern u8 lbl_1_data_F12[0xB]; /* 0xF12 */
extern u8 lbl_1_data_F1D[0xB]; /* 0xF1D */
extern u8 lbl_1_data_F28[0xB]; /* 0xF28 */
extern u8 lbl_1_data_F33[0xB]; /* 0xF33 */
extern u8 lbl_1_data_F3E[0xB]; /* 0xF3E */
extern u8 lbl_1_data_F49[0xB]; /* 0xF49 */
extern u8 lbl_1_data_F54[0xB]; /* 0xF54 */
extern u8 lbl_1_data_F5F[0xB]; /* 0xF5F */
extern u8 lbl_1_data_F6A[0xB]; /* 0xF6A */
extern u8 lbl_1_data_F75[0xB]; /* 0xF75 */
extern u8 lbl_1_data_F80[0xB]; /* 0xF80 */
extern u8 lbl_1_data_F8B[0xB]; /* 0xF8B */
extern u8 lbl_1_data_F96[0xB]; /* 0xF96 */
extern u8 lbl_1_data_FA1[0xB]; /* 0xFA1 */
extern u8 lbl_1_data_FAC[0xB]; /* 0xFAC */
extern u8 lbl_1_data_FB7[0xB]; /* 0xFB7 */
extern u8 lbl_1_data_FC2[0xB]; /* 0xFC2 */
extern u8 lbl_1_data_FCD[0xB]; /* 0xFCD */
extern u8 lbl_1_data_FD8[0xB]; /* 0xFD8 */
extern u8 lbl_1_data_FE3[0xB]; /* 0xFE3 */
extern u8 lbl_1_data_FEE[0xB]; /* 0xFEE */
extern u8 lbl_1_data_FF9[0xB]; /* 0xFF9 */
extern u8 lbl_1_data_1004[0xB]; /* 0x1004 */
extern u8 lbl_1_data_100F[0xB]; /* 0x100F */
extern u8 lbl_1_data_101A[0xB]; /* 0x101A */
extern u8 lbl_1_data_1025[0xB]; /* 0x1025 */
extern u8 lbl_1_data_1030[0xB]; /* 0x1030 */
extern u8 lbl_1_data_103B[0xB]; /* 0x103B */
extern u8 lbl_1_data_1046[0xB]; /* 0x1046 */
extern u8 lbl_1_data_1051[0xB]; /* 0x1051 */
extern u8 lbl_1_data_105C[0xB]; /* 0x105C */
extern u8 lbl_1_data_1067[0xB]; /* 0x1067 */
extern u8 lbl_1_data_1072[0xB]; /* 0x1072 */
extern u8 lbl_1_data_107D[0xB]; /* 0x107D */
extern u8 lbl_1_data_1088[0xB]; /* 0x1088 */
extern u8 lbl_1_data_1093[0xB]; /* 0x1093 */
extern u8 lbl_1_data_109E[0xB]; /* 0x109E */
extern u8 lbl_1_data_10A9[0xB]; /* 0x10A9 */
extern u8 lbl_1_data_10B4[0xB]; /* 0x10B4 */
extern u8 lbl_1_data_10BF[0xB]; /* 0x10BF */
extern u8 lbl_1_data_10CA[0xB]; /* 0x10CA */
extern u8 lbl_1_data_10D5[0xB]; /* 0x10D5 */
extern u8 lbl_1_data_10E0[0xB]; /* 0x10E0 */
extern u8 lbl_1_data_10EB[0xB]; /* 0x10EB */
extern u8 lbl_1_data_10F6[0xB]; /* 0x10F6 */
extern u8 lbl_1_data_1101[0xB]; /* 0x1101 */
extern u8 lbl_1_data_110C[0xB]; /* 0x110C */
extern u8 lbl_1_data_1117[0xB]; /* 0x1117 */
extern u8 lbl_1_data_1122[0xB]; /* 0x1122 */
extern u8 lbl_1_data_112D[0xB]; /* 0x112D */
extern u8 lbl_1_data_1138[0xB]; /* 0x1138 */
extern u8 lbl_1_data_1143[0xB]; /* 0x1143 */
extern u8 lbl_1_data_114E[0xB]; /* 0x114E */
extern u8 lbl_1_data_1159[0xB]; /* 0x1159 */
extern u8 lbl_1_data_1164[0xB]; /* 0x1164 */
extern u8 lbl_1_data_116F[0xB]; /* 0x116F */
extern u8 lbl_1_data_117A[0xB]; /* 0x117A */
extern u8 lbl_1_data_1185[0xB]; /* 0x1185 */
extern u8 lbl_1_data_1190[0xB]; /* 0x1190 */
extern u8 lbl_1_data_119B[0xB]; /* 0x119B */
extern u8 lbl_1_data_11A6[0xB]; /* 0x11A6 */
extern u8 lbl_1_data_11B1[0xB]; /* 0x11B1 */
extern u8 lbl_1_data_11BC[0x310]; /* 0x11BC */
extern u8 lbl_1_data_14CC[0x28]; /* 0x14CC */
extern u8 lbl_1_data_14F4[0x1D]; /* 0x14F4 */
extern u8 lbl_1_data_1511[0x1F]; /* 0x1511 */
extern u8 lbl_1_data_1530[0x38]; /* 0x1530 */
extern u8 lbl_1_data_1568[0x10]; /* 0x1568 */
extern u8 lbl_1_data_1578; /* 0x1578 */
extern u8 lbl_1_data_1579; /* 0x1579 */
extern u8 lbl_1_data_157A; /* 0x157A */
extern u8 lbl_1_data_157B; /* 0x157B */
extern u8 lbl_1_data_157C[0x15]; /* 0x157C */
extern char lbl_1_data_1591[0x1A]; /* 0x1591 */
extern char lbl_1_data_15AB[0x1B]; /* 0x15AB */
extern u8 lbl_1_data_15C6[0x22]; /* 0x15C6 */
extern u8 lbl_1_data_15E8[0x10]; /* 0x15E8 */
extern char lbl_1_data_15F8[0x1B]; /* 0x15F8 */
extern char lbl_1_data_1613[0x1D]; /* 0x1613 */
extern u8 lbl_1_data_1630[0x10]; /* 0x1630 */
extern u8 lbl_1_data_1640[0xC]; /* 0x1640 */
extern u8 lbl_1_data_164C; /* 0x164C */
extern u8 lbl_1_data_164D; /* 0x164D */
extern u8 lbl_1_data_164E; /* 0x164E */
extern u8 lbl_1_data_164F[0x1E]; /* 0x164F */
extern u8 lbl_1_data_166D[0x1A]; /* 0x166D */
extern u8 lbl_1_data_1687[0x21]; /* 0x1687 */
extern u8 lbl_1_data_16A8[0x10]; /* 0x16A8 */
extern u8 lbl_1_data_1720[0x1D]; /* 0x1720 */
extern u8 lbl_1_data_173D[0x1B]; /* 0x173D */
extern u8 lbl_1_data_1758; /* 0x1758 */
extern u8 lbl_1_data_175A[0x2]; /* 0x175A */
extern u8 lbl_1_data_175C[0x15]; /* 0x175C */
extern u8 lbl_1_data_1771[0x37]; /* 0x1771 */
extern u8 lbl_1_data_17A8[0x10]; /* 0x17A8 */
extern u8 lbl_1_data_17B8[0xB]; /* 0x17B8 */
extern u8 lbl_1_data_17C3[0x19]; /* 0x17C3 */
extern u8 lbl_1_data_17DC[0x3D]; /* 0x17DC */
extern u8 lbl_1_data_1819[0x10]; /* 0x1819 */
extern s32 lbl_1_bss_0; /* 0x0 */
extern s32 lbl_1_bss_4; /* 0x4 */
extern s32 lbl_1_bss_8; /* 0x8 */
extern struct M720PlayerObj_s *lbl_1_bss_10; /* 0x10 */
extern struct M720Stage_s *lbl_1_bss_14; /* 0x14 */
extern void *lbl_1_bss_18; /* 0x18, object registry (M720REG *) */
extern s32 lbl_1_bss_1C; /* 0x1C */
extern void *lbl_1_bss_20; /* 0x20 */
extern s32 lbl_1_bss_28; /* 0x28 */
extern void *lbl_1_bss_2C; /* 0x2C */
extern void *lbl_1_bss_30; /* 0x30 */
extern void *lbl_1_bss_34; /* 0x34 */
extern s32 lbl_1_bss_38; /* 0x38 */
extern s32 lbl_1_bss_3C; /* 0x3C */
extern s32 lbl_1_bss_40; /* 0x40 */
extern f32 lbl_1_bss_44; /* 0x44 */
extern s8 lbl_1_bss_48; /* 0x48 */
extern void *lbl_1_bss_4C; /* 0x4C */
extern s32 lbl_1_bss_50; /* 0x50 */
extern s32 lbl_1_bss_54; /* 0x54 */
extern s32 lbl_1_bss_58; /* 0x58 */
extern s32 lbl_1_bss_60; /* 0x60 */
extern s32 lbl_1_bss_64; /* 0x64 */
extern s32 lbl_1_bss_68; /* 0x68 */
extern s32 lbl_1_bss_70; /* 0x70 */
extern u8 lbl_1_bss_74; /* 0x74 */
extern SPRCACHE *lbl_1_bss_78; /* 0x78 */
extern M720EVHUB *lbl_1_bss_88; /* 0x88 */
extern u8 lbl_1_bss_A0; /* 0xA0 */
extern u8 lbl_1_bss_A1[0x7]; /* 0xA1 */
extern u8 lbl_1_bss_A8[0x9C8]; /* 0xA8 */
extern u8 lbl_1_bss_A70; /* 0xA70 */

/* ===== Prototypes, address order ===== */
M720GAME *fn_1_69A8(M720GAME *thisP); /* 0x69A8, derived ctor */
void ObjectSetup(void); /* 0x9C40 */
GAMESHELL *GameShell_ctor(GAMESHELL *thisP); /* 0x22F0C */
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del); /* 0x22F90 */
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio); /* 0x23098 */
void GameShell_StartActor(GAMESHELL *shell); /* 0x2311C */
void GameShell_SetNoFade(void); /* 0x23184 */
void GameShell_ObjFunc(OMOBJ *obj); /* 0x23198 */
void GameShell_IsFinal(GAMESHELL *shell); /* 0x2323C */
void GameShell_ExitObjFunc(OMOBJ *obj); /* 0x232A8 */
void GameShell_WinnerAdd(s32 player); /* 0x233A4 */
s32 GameShell_IsWinner(s32 player); /* 0x23418 */
void GameShell_MesStart(void); /* 0x2348C */
void GameShell_MesFinish(void); /* 0x234EC */
s32 GameShell_MesDone(void); /* 0x2354C */
void GameShell_ShowResult(void); /* 0x235C8 */
void GameShell_ShowRecord(s32 record); /* 0x237A8 */
void WipeFadeIn(void); /* 0x23828 */
void WipeFadeOut(void); /* 0x23854 */
void GameShell_Finish(void); /* 0x23880 */
void GameShell_FadeOutWait(void *thread); /* 0x238A8 */
void GameShell_FadeInWait(void *thread); /* 0x23908 */
GAMESHELL *GameShell_Release(GAMESHELL *thisP, s16 del); /* 0x23968 */
void GameShell_InitTimes(void); /* 0x239C4 */
void fn_1_DE8(void); /* 0xDE8, 0x4 bytes */
void fn_1_2E44(void); /* 0x2E44, 0x4 bytes */
void fn_1_2E48(void); /* 0x2E48, 0x4 bytes */
void fn_1_32B4(void); /* 0x32B4, 0x4 bytes */
void fn_1_32FC(u8 *a0); /* 0x32FC, 0xC bytes */
void fn_1_3684(u8 *a0); /* 0x3684, 0x8 bytes */
void fn_1_368C(u8 *a0); /* 0x368C, 0x8 bytes */
void fn_1_4290(void); /* 0x4290, 0x4 bytes */
typedef struct M720Spawn_s M720SPAWN;
typedef struct M720LNode_s M720LNODE;
typedef struct M720ModelRec_s M720MODELREC;
typedef struct M720Reg_s M720REG;
typedef struct M720Engine_s M720ENGINE;
typedef struct M720World_s M720WORLD;
typedef struct M720PtrVec_s M720PTRVEC;
typedef struct M720AnimVec_s M720ANIMVEC;
void *fn_1_521C(M720SPAWN *a0, s16 a1); /* 0x521C, 0x78 bytes */
void fn_1_5294(M720SPAWN *a0, s32 volatile a1); /* 0x5294, 0x50 bytes */
void fn_1_52E4(void); /* 0x52E4, 0x4 bytes */
void fn_1_52E8(M720SPAWN *a0); /* 0x52E8, 0x1C8 bytes */
void fn_1_54B0(M720SPAWN *a0); /* 0x54B0, 0xF0 bytes */
void fn_1_55A0(M720SPAWN *a0); /* 0x55A0, 0x44 bytes */
void fn_1_55E4(void); /* 0x55E4, 0x4 bytes */
void *fn_1_55E8(M720CTRL *a0, s16 a1); /* 0x55E8, 0x78 bytes */
void *fn_1_5660(M720CTRL *a0, s16 a1); /* 0x5660, 0x6C bytes */
void *fn_1_582C(M720FUNCTOR *a0, s16 a1); /* 0x582C, 0x6C bytes */
void *fn_1_5898(M720FUNCTOR *a0, s16 a1); /* 0x5898, 0x6C bytes */
void fn_1_5904(M720FUNCTOR *a0, s32 volatile a1); /* 0x5904, 0x4C bytes */
void fn_1_5950(M720FUNCTOR *a0, s32 volatile a1); /* 0x5950, 0x4C bytes */
ANIMDATA *fn_1_599C(s32 a0); /* 0x599C, 0x4C bytes */
M720WORLD *fn_1_59E8(M720WORLD *w);
void *fn_1_5B98(M720INTVEC *a0, s16 a1); /* 0x5B98, 0x94 bytes */
void *fn_1_5C2C(M720INTVEC *a0, s16 a1); /* 0x5C2C, 0x8C bytes */
void *fn_1_5CB8(M720INTVEC *a0, s16 a1); /* 0x5CB8, 0x94 bytes */
void *fn_1_5D4C(M720INTVEC *a0, s16 a1); /* 0x5D4C, 0x8C bytes */
void *fn_1_5DD8(M720WORLD *a0, s16 a1); /* 0x5DD8, 0x18C bytes */
void fn_1_63EC(void *a0); /* 0x63EC, 0x4 bytes */
void fn_1_63F0(void *a0); /* 0x63F0, 0x4 bytes */
void fn_1_63F4(void *a0, s32 *a1); /* 0x63F4, 0x78 bytes */
void fn_1_646C(void *a0, void *a1); /* 0x646C, 0x4 bytes */
void fn_1_6470(void *a0, void *a1); /* 0x6470, 0x4 bytes */
void *fn_1_6474(M720INTVEC *a0, s16 a1); /* 0x6474, 0x84 bytes */
void fn_1_64F8(M720INTVEC *a0, s32 *a1, u32 a2, s32 *a3); /* 0x64F8, 0x3B8 bytes */
void *fn_1_68B0(void *a0, s16 a1); /* 0x68B0, 0x5C bytes */
void fn_1_690C(M720PTRVEC *a0); /* 0x690C, 0x9C bytes */
void *fn_1_6AF4(M720GAME *a0, s16 a1); /* 0x6AF4, 0xFC bytes */
void fn_1_6D54(M720GAME *a0); /* 0x6D54, 0x24C bytes */
u8 fn_1_6FA0(M720GAME *a0); /* 0x6FA0, 0x160 bytes */
u8 fn_1_7100(M720GAME *game); /* 0x7100, 0x70 bytes */
s32 fn_1_7170(M720GAME *game); /* 0x7170, 0x70 bytes */
void fn_1_71E0(void); /* 0x71E0, 0x4 bytes */
M720ENGINE **fn_1_71E4(M720ENGINE **a0, s16 a1); /* 0x71E4, 0x8C bytes */
void **fn_1_7270(void **a0, s16 a1); /* 0x7270, 0x58 bytes */
void **fn_1_72C8(void **a0, s16 a1); /* 0x72C8, 0x58 bytes */
void fn_1_7320(void); /* 0x7320, 0x80 bytes */
void fn_1_73A0(u8 *a0); /* 0x73A0, 0x8 bytes */
void fn_1_73A8(u8 *a0); /* 0x73A8, 0x8 bytes */
M720INTVEC *fn_1_7490(M720INTVEC *a0, s16 a1); /* 0x7490, 0x94 bytes */
M720INTVEC *fn_1_7524(M720INTVEC *a0, s16 a1); /* 0x7524, 0x8C bytes */
M720INTVEC *fn_1_75B0(M720INTVEC *a0, s16 a1); /* 0x75B0, 0x94 bytes */
M720INTVEC *fn_1_7644(M720INTVEC *a0, s16 a1); /* 0x7644, 0x8C bytes */
M720INTVEC *fn_1_76D0(M720INTVEC *a0, s16 a1); /* 0x76D0, 0x94 bytes */
M720INTVEC *fn_1_7764(M720INTVEC *a0, s16 a1); /* 0x7764, 0x8C bytes */
M720INTVEC *fn_1_7AF4(M720INTVEC *a0, s16 a1); /* 0x7AF4, 0x94 bytes */
M720INTVEC *fn_1_7B88(M720INTVEC *a0, s16 a1); /* 0x7B88, 0x8C bytes */
void fn_1_8490(void); /* 0x8490, 0x4 bytes */
void fn_1_8954(u8 *a0); /* 0x8954, 0x8 bytes */
void fn_1_895C(u8 *a0); /* 0x895C, 0x8 bytes */
void fn_1_8964(u8 *a0); /* 0x8964, 0x8 bytes */
void fn_1_A064(void); /* 0xA064, 0x4 bytes */
void fn_1_A068(void); /* 0xA068, 0x4 bytes */
void fn_1_A584(M720FUNCTOR *a0, s32 a1); /* 0xA584, 0x4C bytes */
void fn_1_ABA8(void); /* 0xABA8, 0x4 bytes */
void fn_1_ABAC(void); /* 0xABAC, 0x4 bytes */
void *fn_1_C6C8(struct M720RecHolder_s *a0, s16 a1); /* 0xC6C8, 0x7C bytes */
void fn_1_C744(s32 *a0); /* 0xC744, 0xC bytes */
void fn_1_C8A0(s32 *a0, s32 a1); /* 0xC8A0, 0x8 bytes */
void fn_1_C8A8(s32 *a0, s32 a1); /* 0xC8A8, 0x8 bytes */
void fn_1_DBD8(u8 *a0); /* 0xDBD8, 0x8 bytes */
void fn_1_DBE0(u8 *a0); /* 0xDBE0, 0x8 bytes */
void fn_1_E424(void); /* 0xE424, 0x4 bytes */
void *fn_1_F4D0(struct M720Entity2_s *a0, s16 a1);
void fn_1_F5EC(struct M720Entity2_s *a0);
void fn_1_F634(void); /* 0xF634, 0x4 bytes */
void fn_1_F708(void); /* 0xF708, 0x4 bytes */
void fn_1_F70C(void); /* 0xF70C, 0x4 bytes */
void *fn_1_F89C(struct M720RecHolder_s *a0, s16 a1); /* 0xF89C, 0x7C bytes */
void fn_1_FA7C(s32 *a0, s32 a1); /* 0xFA7C, 0x8 bytes */
void fn_1_FC48(u8 *a0); /* 0xFC48, 0x8 bytes */
void fn_1_FC50(u8 *a0); /* 0xFC50, 0x8 bytes */
void fn_1_10FE0(void); /* 0x10FE0, 0x4 bytes */
SPRCACHE *fn_1_137B4(SPRCACHE *m, s16 del);
void fn_1_13838(void);
ANIMDATA *fn_1_138D4(s32 id);
void fn_1_13994(void);
void fn_1_13A14(void);
void fn_1_13AB0(s32 *ids, s32 count);
ANIMDATA *fn_1_13BA0(s32 id);
void fn_1_13C7C(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_13DC4(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_13E40(SPRCACHE *m, s32 *key);
SPRNODE **fn_1_13F68(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_14074(SPRCACHE *m, SPRNODE *n);
void *fn_1_144D4(void *m);
void *fn_1_144DC(void *m);
SPRNODE *fn_1_14520(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_14CB4(void *a);
void fn_1_14CB8(void *a);
void fn_1_14CE4(void *alloc, void *p);
void *fn_1_14CE8(s32 size);
void fn_1_14D6C(void); /* 0x14D6C */
void *fn_1_15000(u32 size); /* 0x15000, second OpNew copy */
void fn_1_150E4(void *a0); /* 0x150E4, 0x64 bytes */
void *fn_1_15148(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_151DC(void *mem, s32 size);
void fn_1_1522C(OPHEAP *h, void *p);
void fn_1_15310(OPHEAP *h, HEAPBLK *blk);
void fn_1_15354(OPHEAP *h, void *base0, s32 size);
void *fn_1_153CC(OPHEAP *h, s32 n);
HEAPBLK *fn_1_15434(OPHEAP *h, s32 size);
f32 fn_1_15BC4(u8 *a0); /* 0x15BC4, 0x8 bytes */
struct M720CamMotion_s *fn_1_185DC(struct M720CamMotion_s *thisP, s16 del);
void fn_1_18854(struct M720CamMotion_s *thisP);
void fn_1_188B4(u8 *a0); /* 0x188B4, 0x8 bytes */
void fn_1_188BC(u8 *a0); /* 0x188BC, 0x8 bytes */
void fn_1_19AD4(void); /* 0x19AD4, 0x4 bytes */
void fn_1_19AD8(void); /* 0x19AD8, 0x4 bytes */
void fn_1_19B40(void); /* 0x19B40, 0x4 bytes */
void *fn_1_1A078(EVPAIR *a0, s16 a1); /* 0x1A078, 0x94 bytes */
void *fn_1_1A230(void *self);
void *fn_1_1A304(void *a0, s16 a1); /* 0x1A304, 0x104 bytes */
void fn_1_1AAB8(s32 a0, s32 a1, s32 *a2, f32 f1); /* 0x1AAB8, 0x2C4 bytes */
void fn_1_1B38C(EVMAP *a0, EVNODE *a1); /* 0x1B38C, 0x7C8 bytes */
void * fn_1_1BB54(u8 *a0); /* 0x1BB54, 0x8 bytes */
void *fn_1_1BB5C(void *a0); /* 0x1BB5C, 0x4 bytes */
void * fn_1_1BB60(u8 *a0); /* 0x1BB60, 0x8 bytes */
void *fn_1_1BB68(void *a0); /* 0x1BB68, 0x4 bytes */
void fn_1_1D01C(FNNODE *z, FNNODE *root); /* 0x1D01C, 0xDE0 bytes */
void *fn_1_1DE54(SPRCACHE *a0, s16 a1); /* 0x1DE54, 0x84 bytes */
void fn_1_1DF4C(void *a0); /* 0x1DF4C, 0x4 bytes */
void fn_1_1DF50(void *a0); /* 0x1DF50, 0x4 bytes */
void *fn_1_1DF54(void *a0); /* 0x1DF54, 0x4 bytes */
void fn_1_1DF58(void *a0); /* 0x1DF58, 0x4 bytes */
void fn_1_1DF5C(void *a0); /* 0x1DF5C, 0x4 bytes */
void fn_1_1DF88(void *a0, void *a1); /* 0x1DF88, 0x4 bytes */
void fn_1_1DF8C(void *a0, void *a1, s32 a2); /* 0x1DF8C, 0x28 bytes */
void fn_1_1DFB4(void *a0, EVPAIR *a1); /* 0x1DFB4, 0x2C bytes */
void *fn_1_1E154(M720PQ *a0, s16 a1); /* 0x1E154, 0x8C bytes */
void fn_1_1E1E0(M720PQ *a0); /* 0x1E1E0, 0x5C bytes */
void fn_1_1E3BC(struct M720PQ_s *v, struct M720QEnt_s *volatile pos, u32 n, struct M720QEnt_s *val); /* 0x1E3BC */
void *fn_1_1F17C(s32 a0, void *a1); /* 0x1F17C, 0x8 bytes */
void fn_1_1F5F0(void *a, void *b);
void * fn_1_1FC00(u8 *a0); /* 0x1FC00, 0x8 bytes */
void *fn_1_1FC08(void *a);
void fn_1_1FE88(void *a);
void fn_1_1FE8C(void *a);
void *fn_1_1FE90(void *a0, s32 a1); /* 0x1FE90, 0x84 bytes */
M720REG *fn_1_1FFD8(M720REG *thisP);
void *fn_1_200E8(M720REG *a0, s16 a1); /* 0x200E8, 0x22C bytes */
void fn_1_20314(M720REG *a0, struct M720BaseObj_s *a1); /* 0x20314, 0xE8 bytes */
void fn_1_20854(s32 key, void (*fn)(void)); /* 0x20854 */
void *fn_1_2095C(s32 key); /* 0x2095C */
SPRCACHE *fn_1_20C0C(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_20C88(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_20D0C(SPRCACHE *m, s16 del);
SPRNODE *fn_1_20D88(SPRNODE **a0, SPRCACHE *a1, s32 *a2); /* 0x20D88, 0x10C bytes */
void fn_1_2120C(SPRCACHE *a0, SPRNODE *a1); /* 0x2120C, 0x460 bytes */
void * fn_1_2166C(u8 *a0); /* 0x2166C, 0x8 bytes */
void *fn_1_21674(void *a0); /* 0x21674, 0x4 bytes */
struct M720SprIns_s *fn_1_21678(struct M720SprIns_s *a0, SPRCACHE *a1, SPRPAIR *a2); /* 0x21678, 0x154 bytes */
void fn_1_217CC(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_2180C(SPRCACHE *a0, SPRNODE *a1); /* 0x2180C, 0x460 bytes */
void * fn_1_21C6C(u8 *a0); /* 0x21C6C, 0x8 bytes */
void *fn_1_21C74(void *a0); /* 0x21C74, 0x4 bytes */
void fn_1_21DCC(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_21E0C(SPRCACHE *a0, SPRNODE *a1, u8 a2, u8 a3, SPRPAIR *a4); /* 0x21E0C, 0x168 bytes */
void *fn_1_22218(void *thisP, s16 del);
void *fn_1_22364(M720LNODE *thisP, s16 del);
void fn_1_223BC(void *a0); /* 0x223BC, 0x4 bytes */
void fn_1_223C0(void *a0); /* 0x223C0, 0x4 bytes */
void fn_1_223C4(void *a0); /* 0x223C4, 0x4 bytes */
void fn_1_223C8(void *a0); /* 0x223C8, 0x4 bytes */
void fn_1_223CC(void *a0, void *a1, s32 a2); /* 0x223CC, 0x28 bytes */
void fn_1_223F4(void *a0, void *a1); /* 0x223F4, 0x4 bytes */
void fn_1_223F8(void *a0, void *a1, s32 a2); /* 0x223F8, 0x28 bytes */
void fn_1_22420(void *a0, void *a1); /* 0x22420, 0x4 bytes */
void fn_1_22530(void **a0); /* 0x22530, 0xC bytes */
void fn_1_225C4(M720LNODE *thisP, M720LNODE *other);
void fn_1_225F4(M720LNODE *a0, M720LNODE *a1); /* 0x225F4, 0x30 bytes */
typedef struct M720Lsn_s M720LSN;
typedef u8 (*M720LSNCMP)(M720LSN *, M720LSN *);
void fn_1_226AC(M720LNODE *thisP, M720LSNCMP cmp);
M720LSN *fn_1_22764(M720LSNCMP cmp, M720LSN *head);
M720LSN *fn_1_22E0C(M720LSN *a);
M720LSN *fn_1_22E60(M720LSNCMP cmp, M720LSN *a, M720LSN *b);
void fn_1_23A44(void); /* 0x23A44, 0x4 bytes */
void fn_1_23A48(M720MODELREC *thisP);
M720MODELREC *fn_1_23AC4(M720MODELREC *thisP, void *data);
M720MODELREC *fn_1_23B60(M720MODELREC *a0, s32 a1); /* 0x23B60, 0x44 bytes */
void fn_1_23BA4(M720MODELREC *a0, s32 a1); /* 0x23BA4, 0xA0 bytes */
u8 fn_1_23CE0(s32 n);
M720MODELREC *fn_1_23E60(M720MODELREC *thisP, M720MODELREC *volatile src);
M720MODELREC *fn_1_23F10(M720MODELREC *thisP, M720MODELREC *src);
u32 fn_1_2407C(M720MODELREC *thisP);
void fn_1_240B0(M720MODELREC *thisP, f32 *src);
Vec *fn_1_24174(M720MODELREC *thisP, Vec *v);
Vec *fn_1_24204(M720MODELREC *thisP, Vec *v);
f32 fn_1_2429C(M720MODELREC *thisP);
void fn_1_24320(M720MODELREC *thisP, f32 s);
void fn_1_243A0(M720MODELREC *a0, s16 a1); /* 0x243A0, 0x38 bytes */
void fn_1_243D8(M720MODELREC *a0, u16 a1); /* 0x243D8, 0x38 bytes */
u8 fn_1_24410(M720MODELREC *thisP, u16 bit);
void fn_1_2445C(M720MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_244C4(M720MODELREC *a0, u8 a1); /* 0x244C4, 0x44 bytes */
void fn_1_24508(M720MODELREC *thisP, Vec *v);
Mtx *fn_1_2456C(M720MODELREC *thisP);
void fn_1_2458C(M720MODELREC *thisP, Mtx src);
void fn_1_245F4(M720MODELREC *thisP, char *objName, Mtx mtx);
HSF_OBJECT *fn_1_24638(M720MODELREC *thisP, const char *name);
void fn_1_24684(M720MODELREC *thisP, M720INTVEC *out);
void fn_1_24730(M720MODELREC *thisP, M720INTVEC *out, char *name);
M720INTVEC *fn_1_247C8(M720INTVEC *thisP, s16 del);
M720INTVEC *fn_1_2485C(M720INTVEC *thisP, s16 del);
void fn_1_248E8(M720MODELREC *thisP, M720INTVEC *out, M720VEC *names);
void fn_1_24A94(M720MODELREC *thisP, char *objName);
void fn_1_24AF8(M720MODELREC *thisP, char *objName);
void fn_1_24B5C(M720MODELREC *thisP);
void fn_1_24B8C(M720MODELREC *thisP);
void fn_1_24BBC(M720MODELREC *thisP, char *objName);
void fn_1_24BF4(M720MODELREC *thisP);
void fn_1_24C24(M720MODELREC *thisP, char *objName);
void fn_1_24C88(M720MODELREC *thisP, char *objName);
void fn_1_24CE8(M720MODELREC *thisP, char *objName);
void fn_1_24D48(M720MODELREC *thisP, char *objName);
void fn_1_24DDC(M720MODELREC *thisP, char *objName);
Vec *fn_1_24E70(M720MODELREC *thisP, char *objName, Vec *out);
void fn_1_24EC0(M720MODELREC *thisP, f32 t);
void fn_1_24EF8(M720MODELREC *thisP, f32 t);
void fn_1_24F30(M720MODELREC *thisP, f32 t);
void fn_1_24F68(M720MODELREC *thisP, f32 start, f32 end);
f32 fn_1_25064(M720MODELREC *thisP);
f32 fn_1_25098(M720MODELREC *thisP);
f32 fn_1_25100(M720MODELREC *thisP);
f32 fn_1_25134(M720MODELREC *thisP);
void fn_1_25270(M720MODELREC *thisP, f32 speed, u8 inFrames);
s32 fn_1_25378(M720MODELREC *thisP);
u8 fn_1_254A0(M720MODELREC *thisP);
void fn_1_254E4(M720MODELREC *thisP);
void fn_1_25514(M720MODELREC *thisP);
void fn_1_25544(M720MODELREC *thisP, char *objName, u32 attr);
void fn_1_25584(M720MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_255C4(M720MODELREC *thisP);
void fn_1_255F4(M720MODELREC *thisP, char *objName, s16 dst);
void fn_1_25648(void);
void fn_1_2565C(void);
s32 **fn_1_25670(M720INTVEC *v, s32 **it);
M720MOTVEC *fn_1_2576C(M720MOTVEC *thisP, s16 del);
M720MOTVEC *fn_1_257CC(M720MOTVEC *thisP, s16 del);
M720MODELREC *fn_1_25824(M720MODELREC *thisP, M720MODELREC *src);
void fn_1_2591C(M720MODELREC *thisP, s32 dataNum);
void fn_1_25A7C(M720MODELREC *thisP, s32 key, s32 attr);
void fn_1_25C84(M720MODELREC *thisP, s32 key);
void fn_1_25CFC(M720MODELREC *thisP, s32 key, u32 attr);
void fn_1_25DCC(M720MODELREC *thisP, s32 key, u16 attr);
s32 fn_1_25E08(M720MODELREC *volatile thisP);
void fn_1_25FDC(void *vec, void *pos, u32 n, void *val); /* 0x25FDC, motion vector insert */
void fn_1_266FC(M720MT *r, u32 seed);
void fn_1_26770(M720MT *r, u32 *key, u32 len);
f32 fn_1_26E1C(M720MT *r);
f32 fn_1_26FE0(M720MT *r);
f32 fn_1_2752C(M720MT *r);
void fn_1_277BC(s32 *a0, s32 a1); /* 0x277BC, 0x8 bytes */
s32 fn_1_27848(s32 *self);
s32 fn_1_27890(s32 *self);
void fn_1_278AC(s32 *self, s32 type, s32 time);
s32 fn_1_2797C(void);
u16 fn_1_27B34(void *p);
u16 fn_1_27BE4(void *p);
u16 fn_1_27C94(void *p);
f32 fn_1_27D44(void *p);
f32 fn_1_27E0C(void *p);
f32 fn_1_27ED4(void *p);
f32 fn_1_27F9C(void *p);
f32 fn_1_28064(void *p);
f32 fn_1_2812C(void *p);
u8 fn_1_281F4(void *p);
u8 fn_1_282A0(void *p);
u8 fn_1_2834C(void *p);
u16 fn_1_283F8(void *p);
u16 fn_1_284A4(void *p);
f32 fn_1_28550(struct M720CharObj_s *o);
void fn_1_285A0(u8 v);
void fn_1_285B0(M720S16VEC *v, u32 n, u16 *valp);
void fn_1_286AC(u32 seed);
u32 fn_1_26934(M720MT *r);
u32 fn_1_26AC0(M720MT *r);
f32 fn_1_26C58(M720MT *r);
s32 fn_1_28704(s32 n);
f32 fn_1_287C0(f32 lo, f32 hi); /* 0x286DC, 0x28 bytes */
f32 fn_1_28760(void);
void fn_1_28810(void); /* 0x28810, 0x2C bytes */

/* ===== Definitions (small functions and the shell glue) ===== */
void fn_1_DE8(void)
{
}

void fn_1_2E44(void)
{
}

void fn_1_2E48(void)
{
}

void fn_1_32B4(void)
{
}

void fn_1_32FC(u8 *a0)
{
    a0[0x6C] = 1;
}

asm void fn_1_3684(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_2DF0
}

asm void fn_1_368C(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_2CC8
}

void fn_1_4290(void)
{
}

void fn_1_52E4(void)
{
}

void fn_1_55E4(void)
{
}

void fn_1_63EC(void *a0)
{
}

void fn_1_63F0(void *a0)
{
}

void fn_1_646C(void *a0, void *a1)
{
}

void fn_1_6470(void *a0, void *a1)
{
}

void fn_1_71E0(void)
{
}

asm void fn_1_73A0(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_6D54
}

asm void fn_1_73A8(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_6AF4
}

void fn_1_8490(void)
{
}

struct M720Quad_s;
struct M720Quad_s *fn_1_896C(struct M720Quad_s *a0, s16 a1);
void fn_1_8494(struct M720Quad_s *a0, Mtx a1);
struct M720Quad_s *fn_1_83EC(struct M720Quad_s *a0, s16 a1);
struct M720Quad_s *fn_1_CF28(struct M720Quad_s *a0, s16 a1);
struct M720GridObj_s;
void fn_1_D174(struct M720GridObj_s *a0, Mtx a1);

asm void fn_1_8954(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_896C
}

asm void fn_1_895C(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8494
}

asm void fn_1_8964(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_83EC
}

/* Overlay entry: builds the game object (0x378 bytes) and starts the shell on an actor object manager. */
void ObjectSetup(void)
{
    M720GAME *game = OpNew(0x378);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_69A8(game);
    }
    shell = &game->shell;
    GameShell_StartActor(shell);
}

void fn_1_A064(void)
{
}

void fn_1_A068(void)
{
}

void fn_1_ABA8(void)
{
}

void fn_1_ABAC(void)
{
}

void fn_1_C744(s32 *a0)
{
    *a0 = 0;
}

void fn_1_C8A0(s32 *a0, s32 a1)
{
    *a0 = a1;
}

void fn_1_C8A8(s32 *a0, s32 a1)
{
    *a0 = a1;
}

asm void fn_1_DBD8(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_D174
}

asm void fn_1_DBE0(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_CF28
}

void fn_1_E424(void)
{
}

void fn_1_F634(void)
{
}

void fn_1_F708(void)
{
}

void fn_1_F70C(void)
{
}

void fn_1_FA7C(s32 *a0, s32 a1)
{
    *a0 = a1;
}

asm void fn_1_FC48(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_F5EC
}

asm void fn_1_FC50(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_F4D0
}

void fn_1_10FE0(void)
{
}

f32 fn_1_15BC4(u8 *a0)
{
    return *(f32 *)(a0 + 0xC);
}

asm void fn_1_188B4(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_18854
}

asm void fn_1_188BC(u8 *a0)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_185DC
}

void fn_1_19AD4(void)
{
}

void fn_1_19AD8(void)
{
}

void fn_1_19B40(void)
{
}

void * fn_1_1BB54(u8 *a0)
{
    return a0 + 4;
}

void *fn_1_1BB5C(void *a0)
{
    return a0;
}

void * fn_1_1BB60(u8 *a0)
{
    return a0 + 4;
}

void *fn_1_1BB68(void *a0)
{
    return a0;
}

void fn_1_1DF4C(void *a0)
{
}

void fn_1_1DF50(void *a0)
{
}

void *fn_1_1DF54(void *a0)
{
    return a0;
}

void fn_1_1DF58(void *a0)
{
}

void fn_1_1DF5C(void *a0)
{
}

void fn_1_1DF88(void *a0, void *a1)
{
}

void *fn_1_1F17C(s32 a0, void *a1)
{
    return a1;
}

void fn_1_1F5F0(void *a, void *b)
{
}

void * fn_1_1FC00(u8 *a0)
{
    return a0 + 4;
}

void *fn_1_1FC08(void *a)
{
    return a;
}

void fn_1_1FE88(void *a)
{
}

void fn_1_1FE8C(void *a)
{
}

void * fn_1_2166C(u8 *a0)
{
    return a0 + 4;
}

void *fn_1_21674(void *a0)
{
    return a0;
}

void * fn_1_21C6C(u8 *a0)
{
    return a0 + 4;
}

void *fn_1_21C74(void *a0)
{
    return a0;
}

void fn_1_223BC(void *a0)
{
}

void fn_1_223C0(void *a0)
{
}

void fn_1_223C4(void *a0)
{
}

void fn_1_223C8(void *a0)
{
}

void fn_1_223F4(void *a0, void *a1)
{
}

void fn_1_22420(void *a0, void *a1)
{
}

void fn_1_22530(void **a0)
{
    a0[0] = a0;
        a0[1] = a0;
}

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
            OpDelete(thisP);
        }
    }
    return thisP;
}

void GameShell_ObjFunc(OMOBJ *obj);
void GameShell_IsFinal(GAMESHELL *shell);
void GameShell_ExitObjFunc(OMOBJ *obj);

#pragma dont_inline on
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio)
{
    OMOBJMAN *objMan = omInitObjMan(objMax, prio);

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

void WipeFadeOut(void);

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
    GAMESHELL *shell = ShellGet();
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
    GAMESHELL *shell = ShellGet();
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
    GAMESHELL *shell = ShellGet();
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
    GAMESHELL *shell = ShellGet();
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

void fn_1_238A4(void)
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

GAMESHELL *GameShell_Release(GAMESHELL *thisP, s16 del)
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
    ShellTimeA = SecToFrames(2);
    ShellTimeB = (s32)SecToFramesF(3.5);
    ShellTimeC = (s32)SecToFramesF(3.5);
}

void fn_1_23A44(void)
{
}

void fn_1_277BC(s32 *a0, s32 a1)
{
    *a0 = a1;
}

/* ===== Job r1p1: operator new/delete heap ===== */
#pragma dont_inline on

/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_14D6C(void)
{
    if (lbl_1_bss_80 == 0) {
        s32 size = lbl_1_rodata_6C0;
        void *mem;

        switch (lbl_1_rodata_D38) {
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

            lbl_1_bss_80 = fn_1_151DC(m2, size);
        }
    }
}

void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_80 == 0) {
        fn_1_14D6C();
    }
    p = fn_1_153CC(lbl_1_bss_80, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_898, lbl_1_data_8A4, 0x20);
    return p;
}

/* Second copy of OpNew (used by the thread class for stacks). */
void *fn_1_15000(u32 size)
{
    void *p;

    if (lbl_1_bss_80 == 0) {
        fn_1_14D6C();
    }
    p = fn_1_153CC(lbl_1_bss_80, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_898, lbl_1_data_8A4, 0x20);
    return p;
}

void OpDelete(void *ptr)
{
    lbl_1_bss_80 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_8AC, lbl_1_data_8A4, 0x26);
    fn_1_1522C(lbl_1_bss_80, ptr);
}

/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_15148(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_151DC(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_15354(h, (u8 *)h + 0xC, size);
    return h;
}

/* Frees a block and merges it with free neighbours. */
void fn_1_1522C(OPHEAP *h, void *p)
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
        fn_1_15310(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_15310(h, blk);
    }
}

/* Unlinks a block from the free list. */
void fn_1_15310(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_15354(OPHEAP *h, void *base0, s32 size)
{
    void *volatile base = base0;
    HEAPBLK *volatile blk = (HEAPBLK *)(((u32)base + 0x1F) & ~0x1F);

    size = size - ((u32)blk - (u32)base);
    size &= ~0x1F;
    h->freeHead = blk;
    h->count = 1;
    h->last = blk;
    blk->prev = blk;
    blk->next = blk;
    blk->size = size;
    blk->nextFree = NULL;
}

void *fn_1_153CC(OPHEAP *h, s32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_15148(h, fn_1_15434(h, n), n);
}

/* First fit search of the free list. */
HEAPBLK *fn_1_15434(OPHEAP *h, s32 size)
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
#pragma dont_inline reset

/* ===== Job r1p1: tree / set / map template instances ===== */
#pragma dont_inline off
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

/* Signed std::less<s32> and std::less<T *>. */
static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 FnLessR(u8 *self, M720FUNCTOR **a, M720FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}
#pragma dont_inline off
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1BD00(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1BD00(m, (c)->right); \
    } \
    fn_1_1BB5C(m); \
    fn_1_1DF88(m, &(c)->pair); \
    fn_1_1DF60(fn_1_1BB54((u8 *)m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_1BB5C(m); \
    fn_1_1BB54((u8 *)m); \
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
    fn_1_1DF50(m); \
    fn_1_1DF4C(&m->root); \
    OpDelete(a);

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1BD00(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1BD00(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1BD00(m, (c)->right);      }      fn_1_1DF88(fn_1_1BB5C(m), &(c)->pair);      fn_1_1DF60(fn_1_1BB54((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1BD00(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1BD00(m, (c)->right);      }      fn_1_1DF88(fn_1_1BB5C(m), &(c)->pair);      fn_1_1DF60(fn_1_1BB54((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1BB5C(m);      fn_1_1BB54((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1BD00(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1BD00(m, (c)->right);      }      fn_1_1DF88(fn_1_1BB5C(m), &(c)->pair);      fn_1_1DF60(fn_1_1BB54((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1BD00(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1BD00(m, (c)->right);      }      fn_1_1DF88(fn_1_1BB5C(m), &(c)->pair);      fn_1_1DF60(fn_1_1BB54((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1BB5C(m);      fn_1_1BB54((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_1DF50(m);      fn_1_1DF4C(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1BD00(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1BD00(m, (c)->right);      }      fn_1_1DF88(fn_1_1BB5C(m), &(c)->pair);      fn_1_1DF60(fn_1_1BB54((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1BD00(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1BD00(m, (c)->right);      }      fn_1_1DF88(fn_1_1BB5C(m), &(c)->pair);      fn_1_1DF60(fn_1_1BB54((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1BB5C(m);      fn_1_1BB54((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1BD00(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1BD00(m, (c)->right);      }      fn_1_1DF88(fn_1_1BB5C(m), &(c)->pair);      fn_1_1DF60(fn_1_1BB54((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1BD00(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1BD00(m, (c)->right);      }      fn_1_1DF88(fn_1_1BB5C(m), &(c)->pair);      fn_1_1DF60(fn_1_1BB54((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1BB5C(m);      fn_1_1BB54((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_1DF50(m);      fn_1_1DF4C(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#pragma dont_inline off

/* Red-black insert fixup. */
void fn_1_14688(SPRNODE *x, SPRNODE *root)
{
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
                    fn_1_14B90(x, &root);
                }
                {
                    SPRNODE *t = SprParentOf(x);

                    t->parent &= ~1;
                }
                {
                    SPRNODE *t = SprParentOf(SprParentOf(x));

                    t->parent |= 1;
                }
                fn_1_14AC8(SprParentOf(SprParentOf(x)), &root);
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
                    fn_1_14AC8(x, &root);
                }
                {
                    SPRNODE *t = SprParentOf(x);

                    t->parent &= ~1;
                }
                {
                    SPRNODE *t = SprParentOf(SprParentOf(x));

                    t->parent |= 1;
                }
                fn_1_14B90(SprParentOf(SprParentOf(x)), &root);
            }
        }
    }
    {
        SPRNODE *r = root;

        r->parent &= ~1;
    }
}

/* Right rotation. */
void fn_1_14AC8(SPRNODE *x, SPRNODE **root)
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

/* Left rotation. */
void fn_1_14B90(SPRNODE *x, SPRNODE **root)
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

/* Sets/clears the colour bit. */
void fn_1_1CE44(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_1CE70(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_1CE9C(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

/* Sets the parent pointer, keeping the colour bit. */
void fn_1_1CECC(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

/* Print the message and abort (allocation failure). */
void fn_1_1F184(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

void fn_1_1DF60(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* Allocates n 16 byte nodes. */
void *fn_1_1E0F0(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1591);
        fn_800F6464();
    }
    return p;
}

/* map: empty tree with the comparator byte. */
void fn_1_1FCE0(SPRCACHE *m, u8 *cmp, u8 *unused)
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

/* set: empty tree with the comparator byte. */
void fn_1_1C3A0(FNSET *s, u8 *a, u8 *b)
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

/* Vtable pointer assignments of the base class constructor. */
void fn_1_1A95C(void *thisP)
{
    *(void **)thisP = lbl_1_data_160;
    *(void **)thisP = lbl_1_data_1568;
}

#pragma dont_inline on
/* Allocates a node under parent, links it and rebalances. */
SPRNODE *fn_1_1FD20(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    SPRNODE **volatile rpv;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_15F8);
        fn_800F6464();
    }
    rpv = &m->root;
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_1613);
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

        fn_1_14688(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

#pragma dont_inline off
/* map find: *out = the node with key, or end() (= &m->root). */
EVNODE *fn_1_1B1C8(EVNODE **out, EVMAP *m, s32 *key)
{
    EVNODE **cr = EvRoot(m);
    EVNODE *cur = *cr;
    EVNODE *best = (EVNODE *)EvRoot(m);

    while (cur != 0) {
        u8 *volatile self = &m->cmp;

        if (EvLessR(self, &cur->pair.key, key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (EVNODE *)&m->root || EvLessR(&m->cmp, key, &best->pair.key) != 0) {
        *out = (EVNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}

#pragma dont_inline on
/* set copy constructor: copies size/root/begin and deep copies the nodes. */
FNSET *fn_1_1C29C(FNSET *dst, FNSET *src)
{
    dst->size = src->size;
    dst->root = src->root;
    dst->begin = src->begin;
    if (src->root != 0) {
        FNNODE **volatile rp = &dst->root;
        FNNODE *copy;

        copy = fn_1_1C754(dst, src->root);
        *rp = copy;
        {
            FNNODE **volatile pp = &dst->root;
            u32 *par = &(*pp)->parent;

            *par = (u32)&dst->root | (*par & 1);
        }
        {
            FNNODE **volatile xp = &dst->root;
            FNNODE *x = *xp;

            while (x->left != 0) {
                x = x->left;
            }
            dst->begin = x;
        }
    } else {
        FNNODE **volatile bp = &dst->begin;

        *bp = (FNNODE *)&dst->root;
    }
    return dst;
}

FNSET *fn_1_1E080(FNSET *dst, FNSET *src)
{
    fn_1_1C29C(dst, src);
    return dst;
}

/* map<s32, set>::value_type copy. */
EVPAIR *fn_1_1E034(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1E080(&dst->set, &src->set);
    return dst;
}

EVPAIR *fn_1_1DDFC(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1C29C(dst, set);
    return self;
}

void fn_1_1DFE0(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1E034(p, srcv);
    }
}

/* construct(alloc, p, value) for a pointer element. */
void fn_1_1E0BC(void *alloc, M720FUNCTOR **dst, M720FUNCTOR **src)
{
    M720FUNCTOR **p = dst;
    M720FUNCTOR **volatile q = p;

    if (p != 0) {
        *q = *src;
        return;
    }
}

/* Allocates an event map node under parent, links it and rebalances. */
EVNODE *fn_1_1C4C8(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair)
{
    EVNODE *nn;
    EVNODE *nn2;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_15AB);
        fn_800F6464();
    }
    nn = OpNew(0x1C);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_1591);
        fn_800F6464();
    }
    nn2 = nn;
    fn_1_1DFE0(m, &nn2->pair, pair);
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

        fn_1_14688((SPRNODE *)nn2, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        EVNODE **bp = &m->begin;

        *bp = nn2;
    }
    return nn2;
}

/* Allocates a listener set node under parent, links it and rebalances. */
FNNODE *fn_1_1C608(FNSET *s, FNNODE *parent, u8 left, u8 upd, M720FUNCTOR **key)
{
    FNNODE *nn;
    FNNODE *nn2;
    s32 maxn = -1;

    if ((u32)s->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_15AB);
        fn_800F6464();
    }
    nn = OpNew(0x10);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_1591);
        fn_800F6464();
    }
    nn2 = nn;
    {
        M720FUNCTOR **volatile dst = &nn2->key;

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

        fn_1_14688((SPRNODE *)nn2, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        FNNODE **bp = &s->begin;

        *bp = nn2;
    }
    return nn2;
}

#pragma dont_inline on

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1E0F0(fn_1_1BB54((u8 *)dst), 1, 0); \
    c->left = c->right = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_1C754(dst, (s)->left); \
        fn_1_1CECC(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_1C754(dst, (s)->right); \
        fn_1_1CECC(&c->right->parent, (u32)c); \
    } \
    fn_1_1BB5C(dst); fn_1_1E0BC(dst, &c->key, &(s)->key); \
    fn_1_1CE70(c, fn_1_1CE9C(s)); \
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
            fn_1_1F184(lbl_1_data_1591); \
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
        M720FUNCTOR **kp = &p->key; \
        fn_1_1BB5C(dst); \
        kp = fn_1_1F17C(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_1CE9C(s); \
        fn_1_1CE44(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

FNNODE *fn_1_1C754(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M720FUNCTOR **volatile vb0;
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
    M720FUNCTOR **volatile v80;
    M720FUNCTOR **volatile v7c;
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
    M720FUNCTOR **volatile v50;
    M720FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M720FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M720FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M720FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_1591);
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
            fn_1_1F184(lbl_1_data_1591);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1E0F0(fn_1_1BB54((u8 *)dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_1C754(dst, ls1->left);
                fn_1_1CECC(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_1C754(dst, ls1->right);
                fn_1_1CECC(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1E0BC(fn_1_1BB5C(dst), (M720FUNCTOR * *)((s32 *)&c3a->key), (M720FUNCTOR * *)((s32 *)&ls1->key));
            fn_1_1CE70(c3a, fn_1_1CE9C(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1E0F0(fn_1_1BB54((u8 *)dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_1C754(dst, ls2->left);
                fn_1_1CECC(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_1C754(dst, ls2->right);
                fn_1_1CECC(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1E0BC(fn_1_1BB5C(dst), (M720FUNCTOR * *)((s32 *)&c3b->key), (M720FUNCTOR * *)((s32 *)&ls2->key));
            fn_1_1CE70(c3b, fn_1_1CE9C(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1BB5C(dst);
        if ((v80 = fn_1_1F17C(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M720FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1CE9C(s2a);
        v2c = v78 = p2a;
        fn_1_1CE44(&v78->parent, v0b != 0);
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
            fn_1_1F184(lbl_1_data_1591);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1E0F0(fn_1_1BB54((u8 *)dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_1C754(dst, ls3->left);
                fn_1_1CECC(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_1C754(dst, ls3->right);
                fn_1_1CECC(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1E0BC(fn_1_1BB5C(dst), (M720FUNCTOR * *)((s32 *)&c3c->key), (M720FUNCTOR * *)((s32 *)&ls3->key));
            fn_1_1CE70(c3c, fn_1_1CE9C(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1E0F0(fn_1_1BB54((u8 *)dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_1C754(dst, ls4->left);
                fn_1_1CECC(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_1C754(dst, ls4->right);
                fn_1_1CECC(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1E0BC(fn_1_1BB5C(dst), (M720FUNCTOR * *)((s32 *)&c3d->key), (M720FUNCTOR * *)((s32 *)&ls4->key));
            fn_1_1CE70(c3d, fn_1_1CE9C(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1BB5C(dst);
        if ((v50 = fn_1_1F17C(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M720FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1CE9C(s2b);
        v14 = v48 = p2b;
        fn_1_1CE44(&v48->parent, v0a != 0);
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

#pragma dont_inline off
/* map insert (unique): *out gets the node and whether it was inserted. */
EVINS *fn_1_1BB6C(EVINS *out, EVMAP *m, EVPAIR *pair)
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
        EVNODE *nn = fn_1_1C4C8(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_157A;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_157B;
    return out;
}

/* set insert (unique). */
FNINS *fn_1_1C160(FNINS *out, FNSET *s, M720FUNCTOR **key)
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
        FNNODE *volatile nn = fn_1_1C608(s, parent, left, upd, key);

        out->it = nn;
        out->ok = lbl_1_data_1578;
        return out;
    }
    {
        FNNODE *volatile pv = pred;

        out->it = pv;
    }
    out->ok = lbl_1_data_1579;
    return out;
}

#pragma dont_inline on
/* Iterator increment (std::set/map ++it): *itp is the current node. */
#define IT ((FNNODE **)itp)
void fn_1_1B2D4(void *itp)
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
        u32 *pq;
        FNNODE *g;
        FNNODE *h;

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

/* Registers listener f for event key (creating the listener set on first use). */
void fn_1_19ECC(EVMAP *m, s32 key, M720FUNCTOR *f)
{
    EVNODE *volatile it;
    EVNODE *tmp;
    EVNODE *volatile end;
    EVNODE *e1;

    fn_1_1B1C8(&tmp, m, &key);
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

        fn_1_1C3A0(&s, &ca, &cb);
        fn_1_1DDFC(&p, key, &s);
        q.key = p.key;
        fn_1_1C29C(&q.set, &p.set);
        fn_1_1BB6C(&res, m, &q);
        it = res.it;
        {
            FNNODE **rp = &q.set.root;

            if (*rp != 0) {
                FNNODE **rq = &q.set.root;

                fn_1_1BD00((SPRCACHE *)&q.set, (SPRNODE *)*rq);
            }
        }
        {
            FNNODE **rp = &p.set.root;

            if (*rp != 0) {
                FNNODE **rq = &p.set.root;

                fn_1_1BD00((SPRCACHE *)&p.set, (SPRNODE *)*rq);
            }
        }
        {
            FNNODE **rp = &s.root;

            if (*rp != 0) {
                FNNODE **rq = &s.root;

                fn_1_1BD00((SPRCACHE *)&s, (SPRNODE *)*rq);
            }
        }
    }
    {
        EVPAIR *pr = &it->pair;
        FNSET *vs = &pr->set;
        FNINS r;
        FNINS r2;

        fn_1_1C160(&r, vs, &f);
        r2 = r;
    }
}

/* Hub registration entry: adds listener f for event key. */
void fn_1_1AA64(M720FUNCTOR *f, s32 key)
{
    M720EVHUB *hub;
    M720EVHUB *tmp = lbl_1_bss_88;

    hub = tmp;
    fn_1_19ECC(&hub->map, key, f);
}

/* ===== Job r1p1: Mersenne twister wrappers ===== */
struct M720MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
};

extern u32 lbl_1_rodata_1140[2];

#pragma dont_inline off
u32 fn_1_26934(M720MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_1140[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_1140[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_1140[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* genrand_int31. */
u32 fn_1_26AC0(M720MT *r)
{
    return fn_1_26934(r) >> 1;
}

/* genrand_real (single precision, [0, 1]). */
f32 fn_1_26C58(M720MT *r)
{
    return fn_1_26934(r) * 2.3283064e-10f;
}
#pragma dont_inline on

/* Random number in [0, n). */
s32 fn_1_28704(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_26AC0((M720MT *)lbl_1_bss_A8) % n;
    }
    return r;
}

/* Random float in [lo, hi]. */
f32 fn_1_287C0(f32 lo, f32 hi)
{
    return lo + (hi - lo) * fn_1_26C58((M720MT *)lbl_1_bss_A8);
}

/* ===== Job r1p1: int vector dtors, listener objects, COM / pad player objects ===== */

/* Small int vector (random slot picker): capacity, count, data. */
struct M720IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
};

M720INTVEC *fn_1_7F0(M720INTVEC *thisP, s16 del)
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

M720INTVEC *fn_1_884(M720INTVEC *thisP, s16 del)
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

void fn_1_1F5C8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* Angle range: min, max, span and the value wrapped into [min, max). */
f32 *fn_1_15BCC(f32 *thisP, f32 a, f32 b, f32 v)
{
    f32 lo;
    f32 hi;
    f32 r;

    {
        f32 t;

        if (a < b) {
            t = a;
        } else {
            t = b;
        }
        lo = t;
    }
    thisP[0] = lo;
    {
        f32 t;

        if (a > b) {
            t = a;
        } else {
            t = b;
        }
        hi = t;
    }
    thisP[1] = hi;
    thisP[2] = thisP[1] - thisP[0];
    if (v < thisP[0]) {
        r = thisP[1] - (f32)fmod(thisP[0] - v, thisP[2]);
    } else if (v >= thisP[1]) {
        r = thisP[0] + (f32)fmod(v - thisP[1], thisP[2]);
    } else {
        r = v;
    }
    thisP[3] = r;
    return thisP;
}

/* Heading state: id, wrapped angle range (-pi..pi), two floats and two words. */
struct M720Head_s {
    /* 0x00 */ u16 id;
    /* 0x04 */ f32 ang[4];
    /* 0x14 */ f32 stkX;
    /* 0x18 */ f32 stkY;
    /* 0x1C */ s32 btnDown;
    /* 0x20 */ s32 btn;
};

M720HEAD *fn_1_1548C(M720HEAD *thisP, u16 id, f32 v)
{
    thisP->id = (u16)id;
    fn_1_15BCC(thisP->ang, -3.1415927f, 3.1415927f, v);
    thisP->stkX = 0.0f;
    thisP->stkY = 0.0f;
    thisP->btnDown = 0;
    thisP->btn = 0;
    return thisP;
}

/* Pointer to member function: {this adjust, vtable index or -1, function}. */
typedef struct M720Ptmf_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M720PTMF;

/* A ptmf bound to an object. */
struct M720Bound_s {
    /* 0x0 */ M720PTMF mfn;
    /* 0xC */ void *obj;
};

/* Functor node (new'd, 0x14 bytes). */
struct M720Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M720BOUND bound;
};

/* Listener holder: a map of event key -> functor, registered with the event hub on construction. */
struct M720Listeners_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ SPRCACHE *map;
};

#pragma dont_inline off
static u8 SprLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* Pushes a pair on the listener map (map::insert); *out receives the node. */
void fn_1_1FC0C(SPRNODE **out, SPRCACHE *m, SPRPAIR *pair)
{
    SPRNODE *parent = (SPRNODE *)&m->root;
    SPRNODE **cr = &m->root;
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    SPRNODE *n;

    while (cur != 0) {
        parent = cur;
        if (SprLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    n = fn_1_1FD20(m, parent, left, upd, pair);
    *out = n;
}

#pragma dont_inline on

/* Adds functor f under key to the listener map. */
void fn_1_1F394(M720LISTENERS *thisP, M720FUNCTOR *f, s32 key)
{
    SPRPAIR pair;
    SPRNODE *res;
    SPRCACHE *m;

    pair.key = key;
    pair.val = f;
    m = thisP->map;
    fn_1_1FC0C(&res, m, &pair);
}

/* Wraps a bound member function in a functor and registers it for key. */
void fn_1_56CC(M720LISTENERS *thisP, M720BOUND *b, s32 key)
{
    M720FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M720FUNCTOR *g = f;
        M720FUNCTOR *h;

        g->vtbl = lbl_1_data_160;
        g->vtbl = lbl_1_data_330;
        g->bound.mfn = b->mfn;
        g->bound.obj = b->obj;
        h = g;
        f = h;
    }
    fn_1_1F394(thisP, f, key);
}

/* Listener holder constructor: builds the map and registers itself with the event hub for key. */
M720LISTENERS *fn_1_1F1C0(M720LISTENERS *thisP, s32 key)
{
    SPRCACHE *map;
    u8 c2;
    u8 c1;

    fn_1_1A95C(thisP);
    thisP->vtbl = lbl_1_data_15E8;
    map = OpNew(0x10);
    if (map != 0) {
        SPRCACHE *m2 = map;

        fn_1_1FCE0(m2, &c1, &c2);
        map = m2;
    }
    thisP->map = map;
    fn_1_1AA64((M720FUNCTOR *)thisP, key);
    return thisP;
}

extern Vec lbl_1_rodata_2B8[9];

/* Index of the position table entry (9 Vec) nearest to pos. */
s32 fn_1_4F68(Vec *pos)
{
    f32 best = 10000.0f;
    s32 idx;
    s32 i;

    for (i = 0; i < 9; i++) {
        Vec p = lbl_1_rodata_2B8[i];
        Vec d;
        f32 dist;

        PSVECSubtract(&p, pos, &d);
        dist = PSVECMag(&d);
        if (!(dist > best)) {
            f32 m2 = PSVECMag(&d);

            best = m2;
            idx = i;
        }
    }
    return idx;
}

/* Controller vtable: +0x0C refreshes the input fields. */
typedef struct M720CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*update)(M720CTRL *ctrl, f32 *in);
} M720CTRLVTBL;

/* Parent (player) object as seen by the controllers. */
struct M720PlayerRef_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ Vec pos;
    /* 0x1C */ u8 pad1C[0x34 - 0x1C];
    /* 0x34 */ u8 alive;
    /* 0x35 */ u8 pad35[0x44 - 0x35];
    /* 0x44 */ s32 plIdx;
};

/* Controller base: vtable, parent, heading. Pad controller is exactly this (0x48 bytes). */
struct M720Ctrl_s {
    /* 0x00 */ void *vtbl; /* M720CTRLVTBL */
    /* 0x04 */ f32 inX;
    /* 0x08 */ f32 inY;
    /* 0x0C */ f32 inZ;
    /* 0x10 */ s32 buttons;
    /* 0x14 */ u8 pad14[0x8];
    /* 0x1C */ M720PLAYERREF *parent;
    /* 0x20 */ M720HEAD head;
    /* 0x44 */ s32 val44; /* pad number (pad controller) or CPU difficulty (COM controller) */
};

/* COM controller (0x94 bytes). */
struct M720Com_s {
    /* 0x00 */ M720CTRL base;
    /* 0x48 */ Vec pos;
    /* 0x54 */ Vec vel;
    /* 0x60 */ Vec target;
    /* 0x6C */ s32 nearIdx;
    /* 0x70 */ u8 unk70;
    /* 0x74 */ s32 delay;
    /* 0x78 */ s32 unk78;
    /* 0x7C */ s32 timer;
    /* 0x80 */ M720LISTENERS listeners;
    /* 0x88 */ M720PTMF state; /* state callback ptmf (data_248 / data_254) */
};

extern s32 lbl_1_rodata_368[4];
extern s32 lbl_1_rodata_378[4];

/* Pad controller constructor. */
M720CTRL *fn_1_3B68(M720CTRL *thisP, M720PLAYERREF *parent)
{
    M720CTRL *self = thisP;

    self->vtbl = lbl_1_data_2FC;
    self->parent = parent;
    fn_1_1548C(&self->head, 1, 0.0f);
    thisP->vtbl = lbl_1_data_2D8;
    {
        s32 idx = parent->plIdx;

        thisP->val44 = GwPlayerConf[idx].padNo;
    }
    return thisP;
}

/* COM controller constructor. */
M720COM *fn_1_3E68(M720COM *thisP, M720PLAYERREF *parent, s32 dif)
{
    M720COM *self = thisP;
    M720BOUND b1;
    M720BOUND b2;

    self->base.vtbl = lbl_1_data_2FC;
    self->base.parent = parent;
    fn_1_1548C(&self->base.head, 1, 0.0f);
    thisP->base.vtbl = lbl_1_data_2C4;
    thisP->base.val44 = dif;
    thisP->timer = 0x708;
    fn_1_1F1C0(&thisP->listeners, 0);
    b1.mfn = *(M720PTMF *)lbl_1_data_230;
    b1.obj = thisP;
    fn_1_56CC(&thisP->listeners, &b1, 1);
    b2.mfn = *(M720PTMF *)lbl_1_data_23C;
    b2.obj = thisP;
    fn_1_56CC(&thisP->listeners, &b2, 4);
    {
        M720PLAYERREF *p = thisP->base.parent;

        thisP->pos = p->pos;
    }
    thisP->vel.x = 0.0f;
    thisP->vel.y = 0.0f;
    thisP->vel.z = 0.0f;
    thisP->target = thisP->pos;
    thisP->nearIdx = fn_1_4F68(&thisP->pos);
    thisP->unk70 = 0;
    thisP->delay = fn_1_28704(lbl_1_rodata_368[thisP->base.val44] - lbl_1_rodata_378[thisP->base.val44]);
    thisP->delay += lbl_1_rodata_378[thisP->base.val44];
    thisP->unk78 = (s32)fn_1_287C0(30.0f, 120.0f);
    thisP->state = *(M720PTMF *)lbl_1_data_248;
    return thisP;
}

/* Creates the controller for player plIdx: COM controller for CPU players, pad controller otherwise. */
void *fn_1_0(M720PLAYERREF *parent, s32 plIdx)
{
    if (GwPlayerConf[plIdx].iscom != 0) {
        M720COM *com = OpNew(sizeof(M720COM));

        if (com != 0) {
            com = fn_1_3E68(com, parent, GwPlayerConf[plIdx].dif);
        }
        return com;
    } else {
        M720CTRL *pad = OpNew(sizeof(M720CTRL));

        if (pad != 0) {
            pad = fn_1_3B68(pad, parent);
        }
        return pad;
    }
}

/* ===== Job r1p2 ===== */

/* Doubly linked list node that every engine object starts with (prev, next), then the vtable. */
struct M720LNode_s {
    /* 0x0 */ struct M720LNode_s *prev;
    /* 0x4 */ struct M720LNode_s *next;
};

typedef struct M720VObj_s M720VOBJ;

typedef struct M720VObjVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ M720VOBJ *(*dtor)(M720VOBJ *obj, s16 del);
} M720VOBJVTBL;

/* Plain polymorphic object (vtable first). */
struct M720VObj_s {
    /* 0x0 */ M720VOBJVTBL *vtbl;
};

/* Engine object: list node, then vtable (dtor at slot 2). */
typedef struct M720Obj_s {
    /* 0x0 */ M720LNODE node;
    /* 0x8 */ M720VOBJVTBL *vtbl;
} M720OBJ;

typedef struct M720PlayerObj_s M720PLAYEROBJ;

void fn_1_1F7A0(SPRCACHE *m, SPRNODE *n);
FNNODE **fn_1_1C3E0(FNNODE **out, FNSET *s, M720FUNCTOR **key);
void fn_1_1CEE0(FNSET *s, FNNODE **it);
u8 fn_1_1B12C(FNSET *s, M720FUNCTOR **key);
void *fn_1_1A978(void *p, s16 del);
void *fn_1_1F254(M720LISTENERS *thisP, s16 del);
void *fn_1_2253C(M720LNODE *n, s16 del);
void *fn_1_1FF6C(M720OBJ *thisP, s16 del);
void *fn_1_910(M720PLAYEROBJ *thisP, s16 del);

#pragma dont_inline on
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1F7A0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1F7A0(m, (c)->right); \
    } \
    fn_1_1FC08(m); \
    fn_1_1F5F0(m, &(c)->pair); \
    fn_1_1F5C8(fn_1_1FC00((u8 *)m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_1FC08(m); \
    fn_1_1FC00((u8 *)m); \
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
    fn_1_1FE8C(m); \
    fn_1_1FE88(&m->root); \
    OpDelete(a);

/* Frees a subtree of the listener map (post order). The caller checks for null. */
void fn_1_1F7A0(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1F7A0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F7A0(m, (c)->right);      }      fn_1_1F5F0(fn_1_1FC08(m), &(c)->pair);      fn_1_1F5C8(fn_1_1FC00((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1F7A0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F7A0(m, (c)->right);      }      fn_1_1F5F0(fn_1_1FC08(m), &(c)->pair);      fn_1_1F5C8(fn_1_1FC00((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1FC08(m);      fn_1_1FC00((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1F7A0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F7A0(m, (c)->right);      }      fn_1_1F5F0(fn_1_1FC08(m), &(c)->pair);      fn_1_1F5C8(fn_1_1FC00((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1F7A0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F7A0(m, (c)->right);      }      fn_1_1F5F0(fn_1_1FC08(m), &(c)->pair);      fn_1_1F5C8(fn_1_1FC00((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1FC08(m);      fn_1_1FC00((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_1FE8C(m);      fn_1_1FE88(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1F7A0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F7A0(m, (c)->right);      }      fn_1_1F5F0(fn_1_1FC08(m), &(c)->pair);      fn_1_1F5C8(fn_1_1FC00((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1F7A0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F7A0(m, (c)->right);      }      fn_1_1F5F0(fn_1_1FC08(m), &(c)->pair);      fn_1_1F5C8(fn_1_1FC00((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1FC08(m);      fn_1_1FC00((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1F7A0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F7A0(m, (c)->right);      }      fn_1_1F5F0(fn_1_1FC08(m), &(c)->pair);      fn_1_1F5C8(fn_1_1FC00((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1F7A0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F7A0(m, (c)->right);      }      fn_1_1F5F0(fn_1_1FC08(m), &(c)->pair);      fn_1_1F5C8(fn_1_1FC00((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_1FC08(m);      fn_1_1FC00((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_1FE8C(m);      fn_1_1FE88(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#pragma dont_inline off
/* set<M720FUNCTOR *>::find: returns end() (&root) when key is absent. */
FNNODE **fn_1_1C3E0(FNNODE **out, FNSET *s, M720FUNCTOR **key)
{
    FNNODE **volatile ov = out;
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
        *ov = (FNNODE *)&s->root;
    } else {
        *ov = best;
    }
    return out;
}
#pragma dont_inline on

/* set<M720FUNCTOR *>::erase(iterator): unlinks the node, rebalances, frees it. */
void fn_1_1CEE0(FNSET *s, FNNODE **it)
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

        fn_1_1D01C((FNNODE *)node, (FNNODE *)*rp);
    }
    OpDelete(node);
    {
        u32 *sp = &s->size;

        (*sp)--;
    }
}

#pragma dont_inline off
static FNNODE *FnPar(FNNODE *n)
{
    u32 *pp = &n->parent;

    return (FNNODE *)(*pp & ~1);
}

static u8 FnRed(FNNODE *volatile n)
{
    u8 r = (n->parent & 1) != 0;

    return r;
}

static void FnSetCol(FNNODE *n, u8 red)
{
    if (red) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

static FNNODE *FnMin(FNNODE *volatile x)
{
    while (x->left != 0) {
        x = x->left;
    }
    return x;
}

static void FnSetPar2(FNNODE *n, FNNODE *volatile p)
{
    n->parent = (u32)p | (n->parent & 1);
}

/* Left rotation (w = x->right). */
static void FnRotL(FNNODE *x, FNNODE **root)
{
    FNNODE *y = x->right;

    if (*root == x) {
        *root = y;
    }
    x->right = y->left;
    if (y->left != 0) {
        u32 *pf = &y->left->parent;

        *pf = (u32)x | (*pf & 1);
    }
    {
        u32 *pf = &y->parent;

        *pf = (x->parent & ~1) | (*pf & 1);
    }
    {
        FNNODE *p1 = (FNNODE *)(x->parent & ~1);

        if (x == p1->left) {
            FNNODE *p2 = (FNNODE *)(x->parent & ~1);

            p2->left = y;
        } else {
            FNNODE *p3 = (FNNODE *)(x->parent & ~1);

            p3->right = y;
        }
    }
    y->left = x;
    FnSetPar2(x, y);
}

/* Right rotation (w = x->left). */
static void FnRotR(FNNODE *x, FNNODE **root)
{
    FNNODE *y = x->left;

    if (*root == x) {
        *root = y;
    }
    x->left = y->right;
    if (y->right != 0) {
        u32 *pf = &y->right->parent;

        *pf = (u32)x | (*pf & 1);
    }
    {
        u32 *pf = &y->parent;

        *pf = (x->parent & ~1) | (*pf & 1);
    }
    {
        FNNODE *p1 = (FNNODE *)(x->parent & ~1);

        if (x == p1->left) {
            FNNODE *p2 = (FNNODE *)(x->parent & ~1);

            p2->left = y;
        } else {
            FNNODE *p3 = (FNNODE *)(x->parent & ~1);

            p3->right = y;
        }
    }
    y->right = x;
    FnSetPar2(x, y);
}

#define FN_SETPAR(n, p) \
    { \
        u32 *pf = &(n)->parent; \
        *pf = (u32)(p) | (*pf & 1); \
    }

void fn_1_1D01C(FNNODE *z, FNNODE *root)
{
    FNNODE *y = z;
    FNNODE *x;
    FNNODE *xp;
    FNNODE *w;
    u8 left;
    u8 black;

    if (z->left != 0 && z->right != 0) {
        if (z->right != 0) {
            y = FnMin(z->right);
        }
    }
    if (y->left != 0) {
        x = y->left;
    } else {
        x = y->right;
    }
    xp = FnPar(y);
    if (x != 0) {
        FN_SETPAR(x, FnPar(y));
    }
    if (y == FnPar(y)->left) {
        FnPar(y)->left = x;
        left = 1;
    } else {
        FnPar(y)->right = x;
        left = 0;
    }
    black = !FnRed(y);
    if (y != z) {
        FN_SETPAR(y, z->parent & ~1);
        if (z == FnPar(z)->left) {
            FnPar(z)->left = y;
        } else {
            FnPar(z)->right = y;
        }
        y->left = z->left;
        if (y->left != 0) {
            FN_SETPAR(y->left, y);
        } else {
            xp = y;
        }
        y->right = z->right;
        if (y->right != 0) {
            FN_SETPAR(y->right, y);
        } else {
            xp = y;
        }
        FnSetCol(y, FnRed(z));
        if (root == z) {
            root = y;
        }
    } else if (x == 0 && z == root) {
        black = 0;
    }
    if (!black) {
        return;
    }
    while (x != root && (x == 0 || !FnRed(x))) {
        if (left) {
            w = xp->right;
            if (FnRed(w)) {
                w->parent &= ~1;
                xp->parent |= 1;
                FnRotL(xp, &root);
                w = xp->right;
            }
            if ((w->left == 0 || !FnRed(w->left)) && (w->right == 0 || !FnRed(w->right))) {
                w->parent |= 1;
                x = xp;
                xp = FnPar(xp);
                left = (x == xp->left);
            } else {
                if (w->right == 0 || !FnRed(w->right)) {
                    FNNODE *wl = w->left;

                    wl->parent &= ~1;
                    w->parent |= 1;
                    FnRotR(w, &root);
                    w = xp->right;
                }
                FnSetCol(w, FnRed(xp));
                xp->parent &= ~1;
                if (w->right != 0) {
                    w->right->parent &= ~1;
                }
                FnRotL(xp, &root);
                x = root;
                break;
            }
        } else {
            w = xp->left;
            if (FnRed(w)) {
                w->parent &= ~1;
                xp->parent |= 1;
                FnRotR(xp, &root);
                w = xp->left;
            }
            if ((w->right == 0 || !FnRed(w->right)) && (w->left == 0 || !FnRed(w->left))) {
                w->parent |= 1;
                x = xp;
                xp = FnPar(xp);
                left = (x == xp->left);
            } else {
                if (w->left == 0 || !FnRed(w->left)) {
                    FNNODE *wr = w->right;

                    wr->parent &= ~1;
                    w->parent |= 1;
                    FnRotL(w, &root);
                    w = xp->left;
                }
                FnSetCol(w, FnRed(xp));
                xp->parent &= ~1;
                if (w->left != 0) {
                    w->left->parent &= ~1;
                }
                FnRotR(xp, &root);
                x = root;
                break;
            }
        }
    }
    if (x != 0) {
        x->parent &= ~1;
    }
}
#pragma dont_inline on

/* set<M720FUNCTOR *>::erase(key): returns 1 if the key was present. */
u8 fn_1_1B12C(FNSET *s, M720FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1C3E0(&tmp, s, key);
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

        fn_1_1CEE0(s, px);
    }
    return 1;
}

/* Functor / listener base destructor: removes itself from every listener set of the event hub. */
void *fn_1_1A978(void *p, s16 del)
{
#define self ((M720FUNCTOR *)p)
    if (self != 0) {
        M720EVHUB *tmp;
        M720EVHUB *hub;

        self->vtbl = lbl_1_data_1568;
        tmp = lbl_1_bss_88;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M720FUNCTOR *fp;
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

                fn_1_1B12C(s, &fp);
                fn_1_1B2D4(&it);
            }
        }
        if (self != 0) {
            self->vtbl = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

/* Listener holder destructor: destroys every registered functor, frees the map, then the base. */
void *fn_1_1F254(M720LISTENERS *thisP, s16 del)
{
    if (thisP != 0) {
        SPRCACHE *mp;
        SPRNODE *it;
        SPRNODE *volatile b;
        SPRNODE *volatile end;
        SPRNODE *b0;
        SPRNODE *e0;

        thisP->vtbl = lbl_1_data_15E8;
        mp = thisP->map;
        b0 = mp->begin;
        b = b0;
        it = b;
        e0 = (SPRNODE *)&mp->root;
        end = e0;
        while (it != end) {
            SPRPAIR *pr = &it->pair;
            M720FUNCTOR *f = pr->val;

            if (f != 0) {
                f = (M720FUNCTOR *)((M720VOBJ *)f)->vtbl->dtor((M720VOBJ *)f, 1);
            }
            fn_1_1B2D4(&it);
        }
        if (&thisP->map != 0) {
            SPRCACHE *m = thisP->map;

            if (m != 0) {
                if (m != 0) {
                    if (m != 0) {
                        if (m->root != 0) {
                            fn_1_1F7A0(m, m->root);
                        }
                    }
                    OpDelete(m);
                }
            }
        }
        fn_1_1A978(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Unlinks an engine object from the object list. */
void *fn_1_2253C(M720LNODE *n, s16 del)
{
    if (n != 0) {
        n->prev->next = n->next;
        n->next->prev = n->prev;
        if (del > 0) {
            OpDelete(n);
        }
    }
    return n;
}

/* Engine object base destructor. */
void *fn_1_1FF6C(M720OBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (M720VOBJVTBL *)lbl_1_data_1630;
        if (thisP != 0) {
            fn_1_2253C(&thisP->node, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Job r1p2: player object (state functions, motion vector) ===== */

#define M720_SET_CB(dst, src) \
    do { \
        M720PTMF cbTmp = *(M720PTMF *)(src); \
        (dst) = cbTmp; \
    } while (0)

/* std::vector<s16> (motion ids): capacity, count, data. */
struct M720S16Vec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ s16 *data;
};

/* Camera / follow helper owned by the player object (0xF80+ bytes). */
typedef struct M720Sub_s {
    /* 0x000 */ M720OBJ base;
    /* 0x00C */ u8 pad0C[0x1C - 0xC];
    /* 0x01C */ Vec posA;
    /* 0x028 */ Vec posB;
    /* 0x034 */ Vec dir;
    /* 0x040 */ u8 pad40[0xF7C - 0x40];
    /* 0xF7C */ u8 init;
} M720SUB;

/* Stage cell table: nine cells with a centre and a state (2 = fallen / hole). */
typedef struct M720Stage_s {
    /* 0x00 */ M720OBJ base;
    /* 0x0C */ s32 type;
    /* 0x10 */ s32 plRank[3]; /* per type 3 player: its index (player +0x48) */
    /* 0x1C */ Vec plPos[3];
    /* 0x40 */ u8 plAlive[3];
    /* 0x43 */ u8 plOut[3];
    /* 0x46 */ u8 handCom; /* the type 2 object: slot is a COM */
    /* 0x47 */ u8 pad47;
    /* 0x48 */ s32 handSlot;
    /* 0x4C */ s32 handChar;
    /* 0x50 */ u8 handF50;
    /* 0x51 */ u8 pad51[3];
    /* 0x54 */ Vec cell[9];
    /* 0xC0 */ s32 cellF4C[9]; /* tile entity +0x4C */
    /* 0xE4 */ s32 state[9];
    /* 0x108 */ s32 timer[9]; /* frames until the cell falls */
    /* 0x12C */ M720INTVEC players; /* the type 3 player objects (M720PLAYEROBJ *) */
    /* 0x138 */ M720INTVEC hands; /* the type 2 object (M720CHARACT *) */
    /* 0x144 */ M720INTVEC tiles; /* the 9 tile entities (M720OBJ *, base of M720ENTITY) */
} M720STAGE;

/* Player object (derived from M720OBJ). */
struct M720PlayerObj_s {
    /* 0x00 */ M720OBJ base;
    /* 0x0C */ u8 pad0C[0x4];
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec rot;
    /* 0x28 */ u8 pad28[0x4];
    /* 0x2C */ f32 rotY;
    /* 0x30 */ u8 pad30[0x4];
    /* 0x34 */ u8 alive;
    /* 0x35 */ u8 out;
    /* 0x36 */ u8 pad36[0x38 - 0x36];
    /* 0x38 */ s32 unk38;
    /* 0x3C */ f32 f3C;
    /* 0x40 */ s32 dir40;
    /* 0x44 */ s32 plIdx;
    /* 0x48 */ s32 idx; /* creation order */
    /* 0x4C */ s16 model;
    /* 0x4E */ s16 charModel;
    /* 0x50 */ u8 unk50;
    /* 0x51 */ u8 pad51[0x3];
    /* 0x54 */ s32 unk54;
    /* 0x58 */ u32 motCur;
    /* 0x5C */ s32 cell;
    /* 0x60 */ M720SUB *sub;
    /* 0x64 */ MGPLAYER *player;
    /* 0x68 */ M720CTRL *ctrl;
    /* 0x6C */ M720LISTENERS lsnA;
    /* 0x74 */ M720LISTENERS lsnB;
    /* 0x7C */ M720PTMF cb;
    /* 0x88 */ M720S16VEC motions;
};

extern M720STAGE *lbl_1_bss_14;
extern Vec lbl_1_rodata_100; /* half extents of a cell */
extern Vec lbl_1_rodata_10C; /* player extents */
extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);

s16 *fn_1_1F60(M720S16VEC *v, u32 idx);
void fn_1_1FD8(M720S16VEC *v, s16 *pos, u32 n, s16 *val);
void fn_1_A68(M720PLAYEROBJ *thisP);
void fn_1_A80(M720PLAYEROBJ *thisP, u32 idx, u8 loop, f32 time);
void fn_1_B2C(M720PLAYEROBJ *thisP, u32 dataNum);
void fn_1_3838(M720CTRL *thisP);
s32 fn_1_14E38(M720PTMF *cb);
void fn_1_14F0C(void);
void fn_1_D80(M720PLAYEROBJ *thisP);
void fn_1_DEC(M720PLAYEROBJ *thisP);
u8 fn_1_1BC8(M720PLAYEROBJ *thisP, Vec *pos);
void fn_1_EDC(M720PLAYEROBJ *thisP);
void fn_1_1174(M720PLAYEROBJ *thisP);
void fn_1_DABC(M720SUB *thisP, Vec *a, Vec *b);
void fn_1_1264(M720PLAYEROBJ *thisP);

/* Entry hook: flags the object and counts up. */
void fn_1_A68(M720PLAYEROBJ *thisP)
{
    thisP->unk50 = 1;
    thisP->unk54++;
}

/* Checked vector<s16>::operator[]. */
s16 *fn_1_1F60(M720S16VEC *v, u32 idx)
{
    s16 *const *p;

    if (idx >= v->count) {
        fprintf(&__files[2], (char *)lbl_1_data_F8);
        fn_800F6464();
    }
    p = &v->data;
    return *p + idx;
}

/* Switches to motion idx (blended over time frames, looping when loop is set). */
void fn_1_A80(M720PLAYEROBJ *thisP, u32 idx, u8 loop, f32 time)
{
    if (thisP->motCur != idx) {
        s16 *p = fn_1_1F60(&thisP->motions, idx);
        s16 mot = *p;
        u32 attr;

        CharModelAttrSet(thisP->charModel, 0x40000002);
        if (loop != 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(thisP->charModel, mot, 0.0f, time, attr);
        thisP->motCur = idx;
    }
}

#define S16V_Begin(v) (*(s16 *const *)&(v)->data)

#pragma dont_inline off
static s16 *S16V_BeginF(M720S16VEC *v)
{
    s16 **p = &v->data;

    return *p;
}
#pragma dont_inline on

/* vector<s16>::insert(pos, n, value). */
void fn_1_1FD8(M720S16VEC *v, s16 *pos, u32 n, s16 *val)
{
    s16 *end;
    s16 *dst;
    s16 *old;
    s16 *nd;
    s16 *nd2;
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
            M720S16VEC *volatile vt = v;
            volatile u32 m1 = 0x7FFFFFFF;
            volatile u32 m2 = m1;
            volatile u32 m3 = m2;

            max = m3;
        }
        if (n > max || (u32)v->count > max - n) {
            fprintf(&__files[2], (char *)lbl_1_data_116);
            fn_800F6464();
        }
        {
            M720S16VEC *volatile cv = v;

            vcap = cv->cap;
        }
        if (v->count + n <= vcap) {
            {
                s16 **volatile epd = &v->data;
                s16 *volatile ev = *epd + v->count;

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
                s16 **volatile bpd = &v->data;
                s16 *volatile bv = *bpd;

                idx = pos - bv;
            }
            {
                s16 **volatile opd = &v->data;

                old = *opd;
            }
            newCount = v->count + n;
            {
                M720S16VEC *volatile ca = v;
                volatile u32 ct;

                if (ca->cap != 0) {
                    M720S16VEC *volatile cb = v;

                    ct = cb->cap;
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
                s16 **volatile apd = &v->data;
                M720S16VEC *volatile av = v;
                s16 *volatile ap = OpNew(cap * 2);
                s16 *volatile ap2;

                if (ap == 0) {
                    fprintf(&__files[2], (char *)lbl_1_data_133);
                    fn_800F6464();
                }
                ap2 = ap;
                *apd = ap2;
            }
            {
                s16 **volatile fpd = &v->data;

                dst = *fpd + idx;
            }
            for (k = n; k != 0; k--) {
                *dst = *val;
                dst++;
            }
            if (old != 0) {
                nd = S16V_BeginF(v);
                c1 = (old + idx) - old;
                memcpy(nd, old, c1 * 2);
                nd2 = S16V_BeginF(v) + (idx + n);
                c2 = (old + v->count) - (old + idx);
                memcpy(nd2, old + idx, c2 * 2);
                OpDelete(old);
            }
            v->count = newCount;
            v->cap = cap;
        }
    }
}

/* Creates the motion for data entry dataNum and appends it to the motion vector. */
void fn_1_B2C(M720PLAYEROBJ *thisP, u32 dataNum)
{
    s16 mot = CharMotionCreate(thisP->charModel, dataNum);
    s16 **pd = &thisP->motions.data;
    s16 *end = *pd + thisP->motions.count;

    fn_1_1FD8(&thisP->motions, end, 1, &mot);
}

/* Clears the controller input and lets it refresh. */
void fn_1_3838(M720CTRL *thisP)
{
    thisP->inX = 0.0f;
    thisP->inY = 0.0f;
    thisP->buttons = 0;
    thisP->inZ = 0.0f;
    ((M720CTRLVTBL *)thisP->vtbl)->update(thisP, &thisP->inX);
}

#pragma optimization_level 4
/* Is the member function pointer set? */
s32 fn_1_14E38(M720PTMF *m)
{
    s32 a = m->adj;
    s32 v = m->vidx;
    s32 f = (s32)m->fn;
    s32 r = 1;

    if (a == 0 && v == 0 && f == 0) {
        r = 0;
    }
    return r;
}

asm void fn_1_14F0C(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt skip
    lwzx r12, r3, r12
    lwzx r12, r12, r11
skip:
    mtctr r12
    bctr
}
#pragma optimization_level reset

/* Refreshes the controller, then runs the current state callback. */
void fn_1_D80(register M720PLAYEROBJ *thisP)
{
    M720CTRL *c = thisP->ctrl;
    M720CTRL *c2 = c;

    fn_1_3838(c2);
    if (fn_1_14E38(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x7C
            bl fn_1_14F0C
            nop
        }
    }
}

/* State: waiting for the motion to end, then back to the idle motion. */
void fn_1_DEC(M720PLAYEROBJ *thisP)
{
    if (thisP->motCur == 2 && CharMotionEndCheck(thisP->charModel) != 0) {
        if (thisP->motCur != 0) {
            s16 *p = fn_1_1F60(&thisP->motions, 0);
            s16 mot = *p;
            u32 attr;

            CharModelAttrSet(thisP->charModel, 0x40000002);
            attr = 0x40000001;
            CharMotionShiftSet(thisP->charModel, mot, 0.0f, 8.0f, attr);
            thisP->motCur = 0;
        }
        M720_SET_CB(thisP->cb, lbl_1_data_48);
    }
}

/* Is pos inside one of the fallen cells (state 2)? */
u8 fn_1_1BC8(M720PLAYEROBJ *thisP, Vec *pos)
{
    M720STAGE *st = lbl_1_bss_14;
    M720STAGE *st2 = st;
    u8 hit = 0;
    s32 i;

    for (i = 0; i < 9; i++) {
        Vec c = st2->cell[i];
        s32 state = st2->state[i];

        if (state == 2) {
            if (c.x + lbl_1_rodata_100.x >= pos->x - lbl_1_rodata_10C.x
                && c.x - lbl_1_rodata_100.x <= pos->x + lbl_1_rodata_10C.x
                && c.z + lbl_1_rodata_100.z >= pos->z - lbl_1_rodata_10C.z
                && c.z - lbl_1_rodata_100.z <= pos->z + lbl_1_rodata_10C.z
                && c.y >= pos->y
                && c.y <= pos->y + lbl_1_rodata_10C.y) {
                hit = 1;
                thisP->cell = i;
            }
        }
    }
    return hit;
}

/* State: playing. Falls out below -500 or into a fallen cell, then despawns. */
void fn_1_EDC(M720PLAYEROBJ *thisP)
{
    Vec pos;
    f32 rotY;

    MgActorPosGet(thisP->player->actor, &pos);
    MgActorRotYGet(thisP->player->actor, &rotY);
    if (pos.y <= -500.0f) {
        thisP->alive = 0;
        thisP->out = 1;
        MgPlayerVibrateKill(thisP->player);
        omVibrate((s16)thisP->plIdx, 45, 20, 0);
        MgPlayerDespawn(thisP->player);
        Hu3DModelAttrReset(thisP->model, 1);
        if (thisP->motCur != 3) {
            s16 *p = fn_1_1F60(&thisP->motions, 3);
            s16 mot = *p;

            CharModelAttrSet(thisP->charModel, 0x40000002);
            CharMotionShiftSet(thisP->charModel, mot, 0.0f, 8.0f, 0x40000001);
            thisP->motCur = 3;
        }
        M720_SET_CB(thisP->cb, lbl_1_data_54);
    } else if (fn_1_1BC8(thisP, &pos) != 0) {
        thisP->alive = 0;
        thisP->out = 1;
        MgPlayerVibrateKill(thisP->player);
        omVibrate((s16)thisP->plIdx, 45, 20, 0);
        MgPlayerDespawn(thisP->player);
        if (thisP->motCur != 4) {
            s16 *p = fn_1_1F60(&thisP->motions, 4);
            s16 mot = *p;

            CharModelAttrSet(thisP->charModel, 0x40000002);
            CharMotionShiftSet(thisP->charModel, mot, 0.0f, 0.0f, 0);
            thisP->motCur = 4;
        }
        Hu3DMotionShiftSpeedSet(thisP->model, 7.0f);
        Hu3DModelAttrReset(thisP->model, 1);
        M720_SET_CB(thisP->cb, lbl_1_data_60);
    }
    thisP->pos.x = pos.x;
    thisP->pos.y = pos.y;
    thisP->pos.z = pos.z;
    thisP->rotY = rotY;
    MgActorPosSetRaw(thisP->player->actor, &pos);
    MgActorRotYSet(thisP->player->actor, rotY);
}

/* State: falling out of the world; rises/sinks until it leaves the screen. */
void fn_1_1174(M720PLAYEROBJ *thisP)
{
    Vec p;

    Hu3DModelPosGet(thisP->model, &p);
    if (p.y < 2000.0f) {
        p.y = p.y + 33.333333333333336;
    } else {
        Hu3DModelAttrSet(thisP->model, 1);
        CharModelVoiceFlagSet(thisP->charModel, 0);
        M720_SET_CB(thisP->cb, lbl_1_data_6C);
    }
    thisP->pos.x = p.x;
    thisP->pos.y = p.y;
    thisP->pos.z = p.z;
    Hu3DModelPosSetV(thisP->model, &p);
    MgActorPosSetRaw(thisP->player->actor, &p);
}

/* Records where the player went down and picks the push direction (toward -x or +x). */
void fn_1_DABC(M720SUB *thisP, Vec *a, Vec *b)
{
    if (thisP->init != 1) {
        thisP->posA.x = a->x;
        thisP->posA.y = a->y;
        thisP->posA.z = a->z;
        thisP->posB.x = b->x;
        thisP->posB.y = b->y;
        thisP->posB.z = b->z;
        thisP->init = 1;
        thisP->posA.y = 0.0f;
        if (thisP->posA.x > 0.0) {
            thisP->dir.x = 0.7f;
            thisP->dir.y = 0.3f;
            thisP->dir.z = 0.0f;
        } else {
            thisP->dir.x = -0.7f;
            thisP->dir.y = 0.3f;
            thisP->dir.z = 0.0f;
        }
        PSVECNormalize(&thisP->dir, &thisP->dir);
    }
}

/* State: motion played out (time >= 10); lands on a fallen cell if above one. */
void fn_1_1264(M720PLAYEROBJ *thisP)
{
    Vec pos;
    Vec cell;
    Vec rot;
    Vec pos2;
    M720STAGE *st;
    M720STAGE *st2;
    M720STAGE *st3;
    s32 state;
    s32 unusedState;

    Hu3DModelPosGet(thisP->model, &pos);
    if (Hu3DMotionTimeGet(thisP->model) >= 10.0f) {
        Hu3DModelAttrSet(thisP->model, 0x40000002);
        Hu3DModelAttrSet(thisP->model, 1);
        Hu3DModelRotGet(thisP->model, &thisP->rot);
        rot = thisP->rot;
        pos2 = pos;
        fn_1_DABC(thisP->sub, &pos2, &rot);
    }
    st = lbl_1_bss_14;
    st2 = st;
    st3 = st2;
    state = st3->state[thisP->cell];
    if (state == 2) {
        cell = st3->cell[thisP->cell];
        if (pos.y > cell.y) {
            pos.y = cell.y;
        } else {
            pos.y = 0.1f;
        }
    }
    unusedState = st3->state[thisP->cell];
    if (unusedState == 4) {
        M720_SET_CB(thisP->cb, lbl_1_data_78);
    }
    thisP->pos.x = pos.x;
    thisP->pos.y = pos.y;
    thisP->pos.z = pos.z;
    Hu3DModelPosSetV(thisP->model, &pos);
    MgActorPosSetRaw(thisP->player->actor, &pos);
}

/* Player actor object destructor. */
void *fn_1_910(M720PLAYEROBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_E8;
        MgPlayerColDisable(thisP->player->actor);
        if (&thisP->motions != 0) {
            if (&thisP->motions != 0) {
                if (&thisP->motions != 0) {
                    s16 *const *p = &thisP->motions.data;

                    if (*p != 0) {
                        s16 **q = &thisP->motions.data;
                        s16 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        fn_1_1F254(&thisP->lsnB, -1);
        fn_1_1F254(&thisP->lsnA, -1);
        if (&thisP->ctrl != 0) {
            M720VOBJ *c = (M720VOBJ *)thisP->ctrl;

            if (c != 0) {
                c = c->vtbl->dtor(c, 1);
            }
        }
        if (&thisP->sub != 0) {
            M720OBJ *s = &thisP->sub->base;

            if (s != 0) {
                s = (M720OBJ *)s->vtbl->dtor((M720VOBJ *)s, 1);
            }
        }
        fn_1_1FF6C(&thisP->base, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Job r1p2: remaining player states, small destructors, entity class ===== */

typedef struct M720StateMsg_s {
    /* 0x0 */ u8 pad0[0x8];
    /* 0x8 */ s32 *arg; /* arg[0] = place / slot of the message */
} M720STATEMSG;

/* Holder of one owned polymorphic object. */
typedef struct M720VHolder_s {
    /* 0x0 */ M720VOBJ *obj;
} M720VHOLDER;

/* Holder of one owned engine object (vtable at +8 of the object). */
typedef struct M720OHolder_s {
    /* 0x0 */ M720OBJ *obj;
} M720OHOLDER;

typedef struct M720MotEnt_s {
    /* 0x0 */ s32 key; /* motion data number */
    /* 0x4 */ s16 mot; /* Hu3D motion id */
    /* 0x6 */ s16 pad6;
} M720MOTENT;

/* Vector of 8 byte entries: capacity, count, data. */
struct M720MotVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M720MOTENT *data;
};

/* Hu3D model id with the motion list that goes with it. */
struct M720ModelRec_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ M720MOTVEC mots;
};

/* Effect entity: model record, engine object (secondary base) and listener holders. */
struct M720Entity_s {
    /* 0x00 */ M720MODELREC rec;
    /* 0x10 */ M720OBJ base;
    /* 0x1C */ u8 pad1C[0x4];
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ f32 level; /* transparency, 0..1 */
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ f32 fallSpeed;
    /* 0x44 */ f32 riseSpeed;
    /* 0x48 */ s32 cell; /* stage cell 0..8 */
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ s32 state;
    /* 0x54 */ u32 motKey; /* current motion data number, -1 = none */
    /* 0x58 */ u8 pad58[0x4];
    /* 0x5C */ s32 holdTimer;
    /* 0x60 */ s32 fadeTimer;
    /* 0x64 */ s32 frame;
    /* 0x68 */ f32 speed;
    /* 0x6C */ u8 loop;
    /* 0x6D */ u8 pad6D[0x3];
    /* 0x70 */ void *vtbl;
    /* 0x74 */ M720LISTENERS lsnB;
    /* 0x7C */ M720LISTENERS lsnA;
    /* 0x84 */ M720PTMF cb;
};

void fn_1_A2A8(Vec *out, M720PLAYEROBJ *obj);
f32 fn_1_EB94(Vec *v);
s32 fn_1_EBEC(f32 *cur, f32 *tgt, f32 *rate);
void fn_1_17A4(M720PLAYEROBJ *thisP);
void fn_1_1914(M720PLAYEROBJ *thisP);
void fn_1_1958(M720PLAYEROBJ *thisP);
void fn_1_19C4(M720PLAYEROBJ *thisP);
void fn_1_1A3C(M720PLAYEROBJ *thisP, M720STATEMSG *msg);
s32 fn_1_14E68(M720PTMF *a, M720PTMF *b);
void fn_1_1AF4(M720PLAYEROBJ *thisP);
void fn_1_1448(M720PLAYEROBJ *thisP);
void fn_1_1D54(Vec *out, f32 *ang);
M720INTVEC *fn_1_1EDC(M720INTVEC *thisP, s16 del);
void *fn_1_2388(void **thisP, s16 del);
M720VHOLDER *fn_1_23F4(M720VHOLDER *thisP, s16 del);
M720OHOLDER *fn_1_2470(M720OHOLDER *thisP, s16 del);
void *fn_1_259C(void **thisP, s16 del);
void fn_1_25F4(M720FUNCTOR *thisP, s32 a1);
void fn_1_2640(void);
void fn_1_266A0(M720MOTVEC *v);
M720MOTVEC *fn_1_26614(M720MOTVEC *v, s16 del);
void fn_1_23FC4(M720MODELREC *thisP, s16 id);
void *fn_1_25890(M720MODELREC *thisP, s16 del);
void *fn_1_2CC8(M720ENTITY *thisP, s16 del);
void fn_1_24368(M720MODELREC *thisP, f32 lvl);
void fn_1_2DF0(M720ENTITY *thisP);

/* Copies the position of a player object. */
void fn_1_A2A8(Vec *out, M720PLAYEROBJ *obj)
{
    *out = obj->pos;
}

/* Heading angle (degrees) of the direction (x, z). */
f32 fn_1_EB94(Vec *v)
{
    return 180.0 * atan2(v->x, v->z) / 3.141592653589793;
}

#pragma dont_inline off
/* Turns cur toward tgt by at most rate (scaled by distance); returns 1 when it has arrived. */
s32 fn_1_EBEC(f32 *cur, f32 *tgt, f32 *rate)
{
    f32 t;
    f32 ad;
    f32 k;
    f32 step;
    s32 dir;

    *cur = fmod(*cur, 360.0);
    if (*cur > 180.0f) {
        *cur = *cur - 360.0f;
    } else if (*cur <= -180.0f) {
        *cur = *cur + 360.0f;
    }
    t = fmod(*tgt, 360.0);
    if (t > 180.0f) {
        t = t - 360.0f;
    } else if (t <= -180.0f) {
        t = t + 360.0f;
    }
    if (*cur == t) {
        return 1;
    }
    ad = fabs(*cur - t);
    dir = 1;
    if (*cur < t) {
        dir *= -1;
    }
    if (ad > 180.0f) {
        dir *= -1;
    }
    k = 0.0f;
    if (ad > 180.0f) {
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

/* State: turn toward the target player; once facing it, go back to idle. */
void fn_1_17A4(M720PLAYEROBJ *thisP)
{
    f32 rotY;
    Vec tmp;
    Vec target;
    Vec diff;
    f32 yaw;
    M720PLAYEROBJ *obj;
    M720PLAYEROBJ *obj2;
    M720PLAYEROBJ *obj3;

    MgActorRotYGet(thisP->player->actor, &rotY);
    obj = lbl_1_bss_10;
    obj2 = obj;
    obj3 = obj2;
    fn_1_A2A8(&tmp, obj3);
    target.x = tmp.x;
    target.y = tmp.y;
    target.z = tmp.z;
    PSVECSubtract(&target, &thisP->pos, &diff);
    yaw = fn_1_EB94(&diff);
    if ((u8)fn_1_EBEC(&rotY, &yaw, &lbl_1_data_A8)) {
        thisP->out = 1;
        M720_SET_CB(thisP->cb, lbl_1_data_AC);
        if (thisP->motCur != 0) {
            s16 *p = fn_1_1F60(&thisP->motions, 0);
            s16 mot = *p;

            CharModelAttrSet(thisP->charModel, 0x40000002);
            CharMotionShiftSet(thisP->charModel, mot, 0.0f, 8.0f, 0x40000001);
            thisP->motCur = 0;
        }
    }
    thisP->rotY = rotY;
    MgActorRotYSet(thisP->player->actor, rotY);
}

void fn_1_1914(M720PLAYEROBJ *thisP)
{
    M720_SET_CB(thisP->cb, lbl_1_data_B8);
}

void fn_1_1958(M720PLAYEROBJ *thisP)
{
    MgPlayerAttrReset(thisP->player, 1);
    M720_SET_CB(thisP->cb, lbl_1_data_C4);
}

void fn_1_19C4(M720PLAYEROBJ *thisP)
{
    if (thisP->alive != 0) {
        MgPlayerAttrSet(thisP->player, 1);
        M720_SET_CB(thisP->cb, lbl_1_data_D0);
    }
}

/* Message: the game is over for this player when its place is within the top three. */
void fn_1_1A3C(M720PLAYEROBJ *thisP, M720STATEMSG *msg)
{
    s32 slot = *msg->arg;

    if (slot < 3) {
        if (thisP->alive != 0 && thisP->motCur != 5) {
            s16 *p = fn_1_1F60(&thisP->motions, 5);
            s16 mot = *p;

            CharModelAttrSet(thisP->charModel, 0x40000002);
            CharMotionShiftSet(thisP->charModel, mot, 0.0f, 8.0f, 0);
            thisP->motCur = 5;
        }
        GameShell_WinnerAdd(thisP->plIdx);
    }
}

#pragma optimization_level 4
/* Member function pointers differ? */
s32 fn_1_14E68(M720PTMF *a, M720PTMF *b)
{
    s32 x0 = a->adj;
    s32 y0 = b->adj;
    s32 x1 = a->vidx;
    s32 y1 = b->vidx;
    s32 x2 = (s32)a->fn;
    s32 y2 = (s32)b->fn;
    s32 r = 1;

    if (x0 == y0 && x1 == y1 && x2 == y2) {
        r = 0;
    }
    return r;
}
#pragma optimization_level reset

/* State: hit reaction; plays the hurt motion and rumbles while the player is alive. */
void fn_1_1AF4(M720PLAYEROBJ *thisP)
{
    if (fn_1_14E68(&thisP->cb, (M720PTMF *)lbl_1_data_DC) == 0 && thisP->motCur != 2) {
        s16 *p = fn_1_1F60(&thisP->motions, 2);
        s16 mot = *p;

        CharModelAttrSet(thisP->charModel, 0x40000002);
        CharMotionShiftSet(thisP->charModel, mot, 0.0f, 8.0f, 0);
        thisP->motCur = 2;
    }
    if (thisP->alive != 0) {
        omVibrate((s16)thisP->plIdx, 45, 7, 3);
    }
}

/* State: like fn_1_EDC, with a countdown (unk38) before the idle motion starts. */
void fn_1_1448(M720PLAYEROBJ *thisP)
{
    Vec pos;
    f32 rotY;

    MgActorPosGet(thisP->player->actor, &pos);
    MgActorRotYGet(thisP->player->actor, &rotY);
    if (MgPlayerModeAttrCheck(thisP->player, 0x10) == 0) {
        if (thisP->unk38 > 0) {
            thisP->unk38--;
        } else {
            if (thisP->motCur != 1) {
                s16 *p = fn_1_1F60(&thisP->motions, 1);
                s16 mot = *p;

                CharModelAttrSet(thisP->charModel, 0x40000002);
                CharMotionShiftSet(thisP->charModel, mot, 0.0f, 8.0f, 0x40000001);
                thisP->motCur = 1;
            }
            M720_SET_CB(thisP->cb, lbl_1_data_84);
        }
    }
    if (pos.y <= -500.0f) {
        thisP->alive = 0;
        thisP->out = 1;
        MgPlayerVibrateKill(thisP->player);
        omVibrate((s16)thisP->plIdx, 45, 20, 0);
        MgPlayerDespawn(thisP->player);
        Hu3DModelAttrReset(thisP->model, 1);
        if (thisP->motCur != 3) {
            s16 *p = fn_1_1F60(&thisP->motions, 3);
            s16 mot = *p;

            CharModelAttrSet(thisP->charModel, 0x40000002);
            CharMotionShiftSet(thisP->charModel, mot, 0.0f, 8.0f, 0x40000001);
            thisP->motCur = 3;
        }
        M720_SET_CB(thisP->cb, lbl_1_data_90);
    } else if (fn_1_1BC8(thisP, &pos) != 0) {
        thisP->alive = 0;
        thisP->out = 1;
        MgPlayerVibrateKill(thisP->player);
        omVibrate((s16)thisP->plIdx, 45, 20, 0);
        MgPlayerDespawn(thisP->player);
        if (thisP->motCur != 4) {
            s16 *p = fn_1_1F60(&thisP->motions, 4);
            s16 mot = *p;

            CharModelAttrSet(thisP->charModel, 0x40000002);
            CharMotionShiftSet(thisP->charModel, mot, 0.0f, 8.0f, 0);
            thisP->motCur = 4;
        }
        Hu3DMotionShiftSpeedSet(thisP->model, 7.0f);
        M720_SET_CB(thisP->cb, lbl_1_data_9C);
    }
    thisP->pos.x = pos.x;
    thisP->pos.y = pos.y;
    thisP->pos.z = pos.z;
    thisP->rotY = rotY;
    MgActorPosSetRaw(thisP->player->actor, &pos);
    MgActorRotYSet(thisP->player->actor, rotY);
}

#pragma dont_inline off
/* Unit direction (sin, 0, cos) of an angle in degrees (wrapped into range first). */
void fn_1_1D54(Vec *out, f32 *ang)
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

/* Int vector destructor (data only). */
M720INTVEC *fn_1_1EDC(M720INTVEC *thisP, s16 del)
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

/* Class destructor chain (two vtable stores). */
void *fn_1_2388(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = lbl_1_data_150;
        if (thisP != 0) {
            *thisP = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M720VHOLDER *fn_1_23F4(M720VHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        M720VOBJ *c = thisP->obj;

        if (c != 0) {
            c = c->vtbl->dtor(c, 1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M720OHOLDER *fn_1_2470(M720OHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        M720OBJ *c = thisP->obj;

        if (c != 0) {
            c = (M720OBJ *)c->vtbl->dtor((M720VOBJ *)c, 1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Base class destructor: restores the base vtable. */
void *fn_1_259C(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = lbl_1_data_160;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Invokes the bound member function of a functor with one argument. */
void fn_1_25F4(register M720FUNCTOR *thisP, register s32 a1)
{
    register void *obj = thisP->bound.obj;

    asm {
        mr r3, obj
        mr r4, a1
        addi r12, thisP, 4
        bl fn_1_14F0C
        nop
    }
}

/* Time constants in frames: 2 s, 3.5 s, 3.5 s. */
void fn_1_2640(void)
{
    lbl_1_bss_0 = SecToFrames(2);
    lbl_1_bss_4 = (s32)SecToFramesF(3.5);
    lbl_1_bss_8 = (s32)SecToFramesF(3.5);
}

#pragma dont_inline off
static M720MOTENT *M720MotDtor(M720MOTENT *x)
{
    return x;
}
#pragma dont_inline on

#pragma dont_inline off
/* Clears the vector (entries have trivial destructors). */
void fn_1_266A0(M720MOTVEC *v)
{
    M720MOTENT *it;
    M720MOTENT *dd;
    M720MOTENT *begin;
    M720MOTENT **pd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = M720MotDtor(it);
    }
    v->count = 0;
}
#pragma dont_inline on

M720MOTVEC *fn_1_26614(M720MOTVEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_266A0(v);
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

/* Kills the current model (if any) and stores id. */
void fn_1_23FC4(M720MODELREC *thisP, s16 id)
{
    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    thisP->model = id;
}

/* Model record destructor. */
void *fn_1_25890(M720MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->mots != 0) {
            if (&thisP->mots != 0) {
                fn_1_26614(&thisP->mots, 0);
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_23FC4(thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Effect entity destructor. */
void *fn_1_2CC8(M720ENTITY *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_200;
        thisP->base.vtbl = (M720VOBJVTBL *)(lbl_1_data_200 + 8);
        fn_1_1F254(&thisP->lsnA, -1);
        fn_1_1F254(&thisP->lsnB, -1);
        fn_1_1FF6C(&thisP->base, 0);
        fn_1_25890(&thisP->rec, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_24368(M720MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

/* Entity update: runs the callback (if set), then applies the transparency level. */
void fn_1_2DF0(register M720ENTITY *thisP)
{
    if (fn_1_14E38(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x84
            bl fn_1_14F0C
            nop
        }
    }
    fn_1_24368(&thisP->rec, thisP->level);
}

#pragma dont_inline on
f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}

s32 SecToFrames(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset

/* ===== Job r1p3 ===== */
#pragma dont_inline on

/* Event payload: key plus two words. */
typedef struct M720EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M720EVMSG;

/* A queued event: due time follows the message. */
typedef struct M720QEnt_s {
    /* 0x0 */ M720EVMSG msg;
    /* 0xC */ f32 time;
} M720QENT;

/* for_each functor: calls fn(element, arg). */
typedef struct M720Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M720CALLER;


/* Motion time of the model (the shift time minus one frame while a shift is running). */
f32 fn_1_24FE0(M720MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_25168(M720MODELREC *thisP, f32 speed, u8 inFrames)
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

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

#pragma dont_inline off
static u32 QMax1(void)
{
    u32 r = 0x0FFFFFFF;

    return r;
}

static u32 QMax2(void)
{
    u32 r = QMax1();

    return r;
}

static u32 QMax3(void)
{
    u32 r = QMax2();

    return r;
}

static u32 QMax4(M720PQ *self)
{
    return QMax3();
}

static u32 QCapOf(M720PQ *self)
{
    u32 c = self->cap;

    return c;
}

static M720QENT *QEndOf(M720PQ *self)
{
    M720QENT **pd = &self->data;

    return *pd + self->count;
}

static M720QENT *QCopy(M720QENT *d, M720QENT *s)
{
    QENT_COPY(d, s)
    return d;
}

/* Placement new of a copy: skips a null slot. */
static M720QENT *QPlace(M720QENT *p, M720QENT *s)
{
    M720QENT *q = p;

    if (q != 0) {
        M720QENT *r = QCopy(q, s);

        q = r;
    }
    return q;
}

/* vector<M720QENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_1E3BC(M720PQ *v, M720QENT *volatile pos, u32 n, M720QENT *val)
{
    M720QENT *end;
    M720QENT *old;
    M720QENT *p;
    M720QENT *q;
    M720PQ tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = QMax4(v);
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], (char *)lbl_1_data_15C6);
        fn_800F6464();
    }
    if (v->count + n <= QCapOf(v)) {
        end = QEndOf(v);
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                QPlace(p, val);
                p++;
                n--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                QPlace(p, q);
                p++;
                v->count++;
            }
            for (p = pos, k = n; k != 0; k--) {
                QENT_COPY(p, val)
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                QPlace(p, q);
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
        M720QENT **pd = &v->data;

        old = *pd;
        newCount = v->count + n;
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->cap != 0) ? v->cap : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        p = OpNew(cap << 4);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_1591);
            fn_800F6464();
        }
        tmp.data = p;
        tmp.cap = cap;
        q = old;
        end = old + v->count;
        for (; q < pos; q++) {
            QPlace(p, q);
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            QPlace(p, val);
            p++;
            tmp.count++;
        }
        for (; q < end; q++) {
            QPlace(p, q);
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            u32 t0 = tmp.cap;
            M720QENT *t1 = tmp.data;
            u32 t2 = tmp.count;

            tmp.cap = v->cap;
            tmp.data = v->data;
            tmp.count = v->count;
            v->cap = t0;
            v->data = t1;
            v->count = t2;
        }
        old = tmp.data;
        q = old + tmp.count;
        while (q > old) {
            --q;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            OpDelete(tmp.data);
        }
    }
}

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M720QENT *a, M720QENT *b)
{
    u8 r = a->time > b->time;

    return r;
}

#define QENT_TMP(t, s) \
    (t).msg = (s)->msg; \
    (t).time = (s)->time;

/* push_heap. */
void fn_1_1ECBC(M720QENT *first, M720QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M720QENT *pp;
    M720QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M720QENT tmp;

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
/* Event queue push: append at the end, then push_heap. */
void fn_1_1EB44(M720PQ *qv, M720QENT *volatile ep)
{
#define Q qv
    M720QENT **pd = &Q->data;
    M720QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M720QENT **pd2;
    M720QENT *last;
    M720QENT **pd3;
    M720QENT *first;

    fn_1_1E3BC(qv, end, 1, ep);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_1ECBC(first, last, pc);
#undef Q
}

#pragma dont_inline off
/* Calls the functor's vfunc 3. */
s32 fn_1_1A6A0(M720FUNCTOR *f, void *arg)
{
    ((void (*)(M720FUNCTOR *, void *))(*(void ***)f)[3])(f, arg);
    return 0;
}
#pragma dont_inline on

/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1B1C8(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M720CALLER f; \
            M720CALLER g; \
            M720CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1A6A0; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1B2D4(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1530, (mp)->key); \
        } \
    }

/* Event send: fire now, or queue it for delay frames. */
void fn_1_1AD7C(s32 a, s32 b, f32 delay)
{
    M720EVMSG msg = { 0, 0, 0 };
    M720EVHUB *volatile hubt;
    M720EVHUB *hub;

    msg.key = a;
    msg.b = b;
    hubt = lbl_1_bss_88;
    hub = hubt;
    if (hub != 0) {
        if (delay > 0.0f) {
            f32 t = hub->time + delay;
            M720QENT ent;
            M720QENT *volatile qp;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_1EB44(&hub->queue, qp);
        } else {
            M720EVMSG *mp = &msg;

            EV_FIRE(hub, mp)
        }
    }
}

/* ===== Model record: motion lookup and motion calls ===== */
#pragma dont_inline on

typedef struct M720Bind_s {
    /* 0x0 */ u8 (*fn)(M720MOTENT *, s32);
    /* 0x4 */ s32 arg;
} M720BIND;

s32 fn_1_25E4C(s32 *p, s32 v)
{
    return *p == v;
}

#pragma dont_inline off
static M720MOTENT *M720MotDtor2(M720MOTENT *x)
{
    return x;
}
#pragma dont_inline on

/* Finds the cached motion for a motion data number, loading it (Hu3DJointMotion) when missing. */
s16 fn_1_25E60(M720MODELREC *c, s32 volatile key)
{
    M720BIND b2;
    M720BIND b1;
    M720MOTENT ent;
    u8 (*volatile fnslot)(M720MOTENT *, s32);
    s32 volatile kslot;
    M720MOTENT *volatile first0;
    M720MOTENT *volatile last0;
    M720MOTENT *volatile pos0;
    s16 volatile motslot;
    s16 volatile midslot;
    M720MOTENT *first;
    M720MOTENT *last;
    M720MOTENT *it;
    M720MOTENT *found;
    M720MOTENT *found2;
    M720MOTENT **pd;
    void *d;
    s32 k1;
    s32 k2;
    s16 mot;

    pd = &c->mots.data;
    first0 = *pd;
    first = first0;
    pd = &c->mots.data;
    last0 = *pd + c->mots.count;
    last = last0;
    fnslot = (u8 (*)(M720MOTENT *, s32))fn_1_25E4C;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    for (it = first; it != last && b2.fn(it, b2.arg) == 0; it++) {
    }
    found = it;
    found2 = found;
    if (found2 == last) {
        k2 = key;
        d = HuDataSelHeapReadNum(k2, 0x10000000, 2);
        midslot = (s16)c->model;
        mot = Hu3DJointMotion(midslot, d);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd = &c->mots.data;
        pos0 = *pd + c->mots.count;
        fn_1_25FDC(&c->mots, pos0, 1, &ent);
        pd = &c->mots.data;
        return (*pd + (c->mots.count - 1))->mot;
    }
    return found2->mot;
}

void fn_1_2400C(M720MODELREC *thisP, s32 attr)
{
    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_2412C(M720MODELREC *thisP, Vec *v)
{
    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

/* Blends into the cached motion for key unless it is already current or being shifted to. */
extern f32 lbl_1_rodata_1100;
void fn_1_25B70(M720MODELREC *c, s32 key, f32 a, f32 b, s32 flags)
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

    e0 = (s16)(s32)c->model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    e2 = (s16)(s32)c->model;
    shift = Hu3DMotionShiftIDGet(e2);
    if (shift > 0) {
        sel = shift;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_25E60(c, key);
    if (mot != target) {
        fn_1_2400C((M720MODELREC *)c, 0x40000002);
        e3 = (s16)(s32)c->model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->model;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_1100);
    }
}

/* ===== Effect entity states and controller classes ===== */
#pragma dont_inline on

static const s32 CellTbl[2][9] = {
    { 0, 2, 1, 1, 2, 0, 0, 2, 1 },
    { 1, 0, 1, 0, 1, 0, 1, 0, 1 },
};

/* Entity state: 1 fade in and play the intro motion, 2 fall, 3 land, 4 rise, 5 fade out and hold. */
void fn_1_2E4C(M720ENTITY *thisP)
{
    Vec *pos = &thisP->pos;

    thisP->frame++;
    switch (thisP->state) {
        case 1:
            if (thisP->level < 1.0f) {
                thisP->level += 0.03333333333333333;
                if (thisP->level > 1.0f) {
                    thisP->level = 1.0f;
                }
            }
            if (fn_1_24FE0(&thisP->rec) < 88.0f) {
                return;
            }
            fn_1_25168(&thisP->rec, thisP->speed, 1);
            if (thisP->loop == 1) {
                M720_SET_CB(thisP->cb, lbl_1_data_1B8);
                return;
            }
            thisP->state = 2;
            break;
        case 2: {
            f32 old = thisP->fallSpeed;
            f32 dy;
            Vec d = { 0.0f, 0.0f, 0.0f };

            thisP->fallSpeed += -1.0896277f;
            dy = 0.5f * (old + thisP->fallSpeed);
            d.y = dy;
            PSVECAdd(pos, &d, pos);
            if (pos->y < 0.0f) {
                pos->y = 0.0f;
                fn_1_1AD7C(1, 1, 0.0f);
                thisP->state = 3;
                fn_1_25168(&thisP->rec, 1.0f, 1);
                HuAudFXPlay(0x591);
            }
            break;
        }
        case 3:
            if (--thisP->holdTimer <= 0) {
                thisP->state = 4;
            }
            break;
        case 4: {
            Vec d = { 0.0f, 0.0f, 0.0f };

            d.y = thisP->riseSpeed;
            PSVECAdd(pos, &d, pos);
            if (pos->y > 666.6667f && thisP->level > 0.0f) {
                thisP->level -= 0.06666666666666667;
                if (thisP->level < 0.0f) {
                    thisP->level = 0.0f;
                }
            }
            if (pos->y > 800.0f) {
                pos->y = 800.0f;
                thisP->unk4C = -1;
                thisP->state = 5;
                fn_1_25168(&thisP->rec, 1.0f, 1);
                if (thisP->motKey != 0x620004) {
                    fn_1_25B70(&thisP->rec, 0x620004, 0.0f, 8.0f, 0x40000001);
                    thisP->motKey = 0x620004;
                }
            }
            break;
        }
        case 5:
            if (thisP->level > 0.0f) {
                thisP->level -= 0.06666666666666667;
                if (thisP->level < 0.0f) {
                    thisP->level = 0.0f;
                }
            }
            if (--thisP->fadeTimer <= 0) {
                thisP->state = 0;
                M720_SET_CB(thisP->cb, lbl_1_data_1C4);
            }
            break;
    }
    fn_1_2412C(&thisP->rec, pos);
}

void fn_1_32B8(M720ENTITY *thisP)
{
    M720_SET_CB(thisP->cb, lbl_1_data_1D0);
}

void fn_1_3308(M720ENTITY *thisP)
{
    if (fn_1_14E68(&thisP->cb, (M720PTMF *)lbl_1_data_1DC) != 0 || thisP->state < 2) {
        M720_SET_CB(thisP->cb, lbl_1_data_1E8);
    }
}

/* Cell event: when the event row / column matches this entity's cell and no stage cell is fallen, start it. */
void fn_1_338C(M720ENTITY *thisP, M720STATEMSG *msg)
{
    s32 a = *msg->arg;
    M720STAGE *st;
    M720STAGE *st2;
    M720STAGE *st3;
    s32 i;
    s32 s;

    if (a < 3) {
        if (a != CellTbl[0][thisP->cell]) {
            return;
        }
    } else {
        if (CellTbl[1][thisP->cell] != a - 3) {
            return;
        }
    }
    st = lbl_1_bss_14;
    st2 = st;
    st3 = st2;
    for (i = 0; i < 9; i++) {
        s = st3->state[i];
        if (s != 0) {
            return;
        }
    }
    thisP->holdTimer = 30;
    thisP->fadeTimer = 6;
    thisP->frame = 0;
    fn_1_25168(&thisP->rec, 9.0f, 1);
    if (thisP->motKey != 0x620005) {
        fn_1_25B70(&thisP->rec, 0x620005, 0.0f, 8.0f, 0);
        thisP->motKey = 0x620005;
    }
    thisP->state = 1;
    thisP->fallSpeed = 0.0f;
    M720_SET_CB(thisP->cb, lbl_1_data_1F4);
}

/* Functor destructor (derived vtable data_220, then the base vtable). */
void *fn_1_35CC(M720FUNCTOR *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_220;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Functor call: invokes the bound member function with one argument. */
void fn_1_3638(M720FUNCTOR *thisP, s32 volatile a1)
{
    register M720FUNCTOR *self = thisP;
    register void *obj = self->bound.obj;

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, self, 4
        bl fn_1_14F0C
        nop
    }
}

/* Controller base constructor. */
void fn_1_3694(M720CTRL *thisP, M720PLAYERREF *parent)
{
    thisP->vtbl = lbl_1_data_310;
    thisP->parent = parent;
}

void *fn_1_36A8(M720CTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_310;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Controller with heading: sets the parent and resets the heading. */
M720CTRL *fn_1_3778(M720CTRL *thisP, M720PLAYERREF *parent)
{
    thisP->vtbl = lbl_1_data_2FC;
    thisP->parent = parent;
    fn_1_1548C(&thisP->head, 1, 0.0f);
    return thisP;
}

M720HEAD *fn_1_15520(M720HEAD *thisP, s16 del)
{
    if (thisP != 0) {
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_37D4(M720CTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2FC;
        fn_1_15520(&thisP->head, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* ===== Controller input ===== */

/* Player slot holder (the controllers read the slot from the object at parent + 0x10). */
typedef struct M720PlSlot_s {
    /* 0x0 */ s32 slot;
} M720PLSLOT;

/* One sample of the input: stick, stick length, pressed and held buttons. */
typedef struct M720PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} M720PADIN;

s32 fn_1_27864(M720PLSLOT *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}

/* Pad number of the slot, -1 for COM players. */
s32 fn_1_277C4(M720PLSLOT *p)
{
    s32 pad;

    if ((u8)fn_1_27864(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[p->slot].padNo;
    }
    return pad;
}

/* Samples the stick (sub stick Y) and buttons of the controlled player. */
#pragma dont_inline off
void fn_1_38D0(M720CTRL *thisP, M720PADIN *out)
{
    s32 pad = fn_1_277C4((M720PLSLOT *)((u8 *)thisP->parent + 0x10));
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadSubStkYf[pad];
    f64 len = sqrt(x * x + y * y);

    out->x = x;
    out->y = y;
    out->len = len;
    out->btnDown = HuPadBtnDown[pad];
    out->btn = HuPadBtn[pad];
}

/* Samples the main stick and buttons of the pad stored in the controller. */
void fn_1_3C04(M720CTRL *thisP, M720PADIN *out)
{
    s32 pad = thisP->val44;
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadStkYf[pad];
    f64 len = sqrt(x * x + y * y);

    out->x = x;
    out->y = y;
    out->len = len;
    out->btnDown = HuPadBtnDown[pad];
    out->btn = HuPadBtn[pad];
}
#pragma dont_inline on

/* COM controller destructor. */
void *fn_1_416C(M720COM *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_2C4;
        fn_1_1F254(&thisP->listeners, -1);
        if (&thisP->base != 0) {
            thisP->base.vtbl = lbl_1_data_2FC;
            fn_1_15520(&thisP->base.head, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* COM controller update: runs the state callback, and resets it once the player is gone. */
void fn_1_41F0(register M720COM *self, s32 volatile arg)
{
    M720PLAYERREF *parent;

    if (fn_1_14E38(&self->state)) {
        asm {
            mr r3, self
            lwz r4, arg
            addi r12, self, 0x88
            bl fn_1_14F0C
            nop
        }
    }
    parent = self->base.parent;
    if (parent->alive == 0) {
        M720_SET_CB(self->state, lbl_1_data_254);
    }
}

/* ===== Virtual pad (heading state), COM states ===== */

/* Virtual stick decay: the stick shrinks each frame, the buttons are cleared. */
void fn_1_159F0(M720HEAD *o)
{
    o->stkX *= 0.9;
    o->stkY *= 0.9;
    o->btnDown = 0;
    o->btn = 0;
}

/* Converts the virtual stick (+-10 range) to pad values and feeds the player. */
void fn_1_15854(M720HEAD *o, MGPLAYER *player)
{
    f32 cx;
    f32 x;
    f32 cy;
    f32 y;
    s32 ix;
    s32 iy;

    x = o->stkX / 10.0f;
    if (x < -1.0f) {
        cx = -1.0f;
    } else if (x > 1.0f) {
        cx = 1.0f;
    } else {
        cx = x;
    }
    ix = 56.0f * cx;
    y = o->stkY / 10.0f;
    if (y < -1.0f) {
        cy = -1.0f;
    } else if (y > 1.0f) {
        cy = 1.0f;
    } else {
        cy = y;
    }
    iy = 56.0f * cy;
    MgPlayerPadSet(player, ix, iy, o->btnDown, o->btn | o->btnDown);
    fn_1_159F0(o);
}

/* Virtual button A (0x100) pressed. */
void fn_1_15604(M720HEAD *o)
{
    o->btnDown |= 0x100;
}

u32 fn_1_286DC(void)
{
    return fn_1_26AC0((M720MT *)lbl_1_bss_A8);
}

/* vector<s32>::at with the range check (prints and aborts when out of range). */
s32 *fn_1_8208(M720INTVEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], lbl_1_data_3C8);
        fn_800F6464();
    }
    {
        s32 **dp = &thisP->data;

        return *dp + idx;
    }
}

/* Element idx (0..3) of the int vector at +0x12C, 0 when idx is above 3. */
s32 fn_1_81A8(void *volatile thisP, s32 volatile n)
{
    s32 idx = n;

    if (idx > 3) {
        return 0;
    } else {
        s32 *pp = fn_1_8208((M720INTVEC *)((u8 *)thisP + 0x12C), idx);

        return *pp;
    }
}


void fn_1_4838(M720COM *thisP);

void fn_1_4BEC(M720COM *thisP)
{
    fn_1_4838(thisP);
}

/* COM state setters (pointer to member function copies). */
void fn_1_4EE0(M720COM *thisP)
{
    M720_SET_CB(thisP->state, lbl_1_data_260);
}

void fn_1_4F24(M720COM *thisP)
{
    M720_SET_CB(thisP->state, lbl_1_data_26C);
}

/* ===== Wrapped angle (range min..max, length len, current value) ===== */

typedef struct M720Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M720WRAP;

#define M720_WRAP(out, w, t) \
    do { \
        if ((t) < (w)->min) { \
            (out) = (w)->max - (f32)fmod((w)->min - (t), (w)->len); \
        } else if ((t) >= (w)->max) { \
            (out) = (w)->min + (f32)fmod((t) - (w)->max, (w)->len); \
        } else { \
            (out) = (t); \
        } \
    } while (0)

/* Shortest signed distance from a to b on the wrapped range (|d| < len / 2 stays, else goes the other way round). */
f32 fn_1_15D30(M720WRAP *w, f32 a, f32 b)
{
    f32 d;
    f32 x;
    f32 y;
    f32 ad;
    f32 t;
    f32 r;
    s32 sgn;

    M720_WRAP(x, w, b);
    M720_WRAP(y, w, a);
    d = x - y;
    if (d < 0.0f) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->len * 0.5f) {
        r = d;
    } else {
        if (d < 0.0f) {
            sgn = 1;
        } else {
            sgn = -1;
        }
        r = (w->len - ad) * sgn;
    }
    return r;
}

/* Wraps t into [min, max). */
f32 fn_1_15B28(M720WRAP *w, f32 t)
{
    if (t < w->min) {
        return w->max - (f32)fmod(w->min - t, w->len);
    } else if (t >= w->max) {
        return w->min + (f32)fmod(t - w->max, w->len);
    }
    return t;
}

/* Turns the current value towards target by the fraction rate of the shortest distance. */
void fn_1_15AB4(M720WRAP *w, f32 target, f64 rate)
{
    f32 d = fn_1_15D30(w, w->val, target);

    w->val = fn_1_15B28(w, w->val + rate * d);
}

/* Shortest signed distance from the current value to d. */
f32 fn_1_15A78(M720WRAP *w, f32 d)
{
    return fn_1_15D30(w, w->val, d);
}

/* Fills the virtual stick from a world direction: converts it to the camera frame, turns the heading
 * towards it and sets the stick (length scaled by how far the heading still has to turn). */
void fn_1_15624(M720HEAD *o, Vec *dir, f32 speed)
{
    Vec v = { 0.0f, 0.0f, 0.0f };
    Vec pos;
    Vec up;
    Vec target;
    Mtx mtx;
    f32 angle;
    f32 k;
    f32 diff;
    f32 t;
    f32 absDiff;
    f32 mag;
    f32 len;
    f32 rate;

    v.x = dir->x;
    v.z = dir->z;
    Hu3DCameraPosGet(o->id, &pos, &up, &target);
    target.y = pos.y;
    C_MTXLookAt(mtx, &pos, &up, &target);
    PSMTXMultVecSR(mtx, &v, &v);
    angle = atan2(v.x, v.z);
    diff = fn_1_15A78((M720WRAP *)o->ang, angle) * 0.5f;
    t = __fabsf(diff);
    absDiff = t;
    k = 1.0 - absDiff / 3.141592653589793;
    mag = PSVECMag(&v);
    len = k * mag;
    if (speed < 0.1f) {
        rate = 0.1f;
    } else if (speed > 1.0f) {
        rate = 1.0f;
    } else {
        rate = speed;
    }
    fn_1_15AB4((M720WRAP *)o->ang, angle, rate);
    o->stkX = len * sin(fn_1_15BC4((u8 *)o->ang));
    o->stkY = -len * cos(fn_1_15BC4((u8 *)o->ang));
}
#pragma dont_inline on

/* ===== COM player AI ===== */
#pragma dont_inline on

#define COM_PARENT(c) ((M720PLAYEROBJ *)(c)->base.parent)

/* Shuffles the four directions (0 up, 1 down, 2 left, 3 right) with 20 random swaps. */
#define COM_SHUFFLE(dirs) \
    do { \
        s32 k; \
        \
        for (k = 0; k < 20; k++) { \
            s32 a = (s32)fn_1_286DC() % 4; \
            s32 b = (s32)fn_1_286DC() % 4; \
            s32 t = (dirs)[a]; \
            \
            (dirs)[a] = (dirs)[b]; \
            (dirs)[b] = t; \
        } \
    } while (0)

/* Is direction dir (0 up, 1 down, 2 left, 3 right) blocked by the stage edge from (row, col)? */
#define COM_EDGE(dir, row, col) \
    (((row) == 0 && (dir) == 0) || ((row) == 2 && (dir) == 1) || ((col) == 0 && (dir) == 2) \
        || ((col) == 2 && (dir) == 3))

/* Cell index after stepping in direction dir. */
#define COM_STEP(dir, row, col, outCell) \
    do { \
        s32 nc = (col); \
        s32 nr = (row); \
        \
        switch (dir) { \
            case 0: \
                nr = (row) - 1; \
                break; \
            case 1: \
                nr = (row) + 1; \
                break; \
            case 2: \
                nc = (col) - 1; \
                break; \
            case 3: \
                nc = (col) + 1; \
                break; \
        } \
        (outCell) = nc + nr * 3; \
    } while (0)

/* Is another living player on the COM player's cell and below it (returns 1)? Walks the stage player list. */
u8 fn_1_470C(M720COM *thisP)
{
    u8 found = 0;
    s32 myIdx = fn_1_4F68(&thisP->pos);
    M720STAGE *st0 = lbl_1_bss_14;
    M720STAGE *st1 = st0;
    M720STAGE *stage = st1;
    s32 i;

    for (i = 0; i < 3; i++) {
        M720PLAYEROBJ *other = (M720PLAYEROBJ *)fn_1_81A8(stage, i);
        M720PLAYEROBJ *par = COM_PARENT(thisP);
        s32 t = par->plIdx;
        s32 myPl = t;
        s32 otherPl = other->plIdx;

        if (myPl != otherPl && other->alive != 0) {
            Vec p = other->pos;
            Vec *pp = &p;
            Vec q = *pp;

            if (!(q.y < 0.0f)) {
                s32 oi = fn_1_4F68(&q);
                Vec d;

                if (myIdx == oi) {
                    PSVECSubtract(&q, &thisP->pos, &d);
                    if (d.y < 0.0f) {
                        found = 1;
                    }
                }
            }
        }
    }
    return found;
}

/* Picks the next cell to walk to: tries the directions in random order, takes the first that stays on the stage
 * and is not a fallen cell. */
void fn_1_447C(M720COM *thisP)
{
    s32 idx = fn_1_4F68(&thisP->pos);
    s32 col = idx % 3;
    s32 row = idx / 3;
    M720STAGE *s0 = lbl_1_bss_14;
    M720STAGE *s1 = s0;
    M720STAGE *stage = s1;
    s32 timer = stage->timer[idx];

    if (thisP->delay <= timer && timer <= 180) {
        s32 dirs[4] = { 0, 1, 2, 3 };
        s32 cell;
        s32 i;

        COM_SHUFFLE(dirs);
        cell = 0;
        for (i = 0; i < 4; i++) {
            s32 state;

            if (COM_EDGE(dirs[i], row, col)) {
                continue;
            }
            COM_STEP(dirs[i], row, col, cell);
            state = stage->state[cell];
            if (state == 0) {
                break;
            }
        }
        thisP->nearIdx = cell;
        {
            Vec *p = &lbl_1_rodata_2B8[thisP->nearIdx];

            thisP->target.x = p->x;
            thisP->target.y = p->y;
            thisP->target.z = p->z;
        }
        thisP->unk70 = 1;
    }
}

/* Picks a destination cell that no other player stands on (and, on the harder levels late in the round,
 * avoids cells about to fall). */
void fn_1_4838(M720COM *thisP)
{
    M720STAGE *s0 = lbl_1_bss_14;
    M720STAGE *s1 = s0;
    M720STAGE *stage = s1;
    s32 idx = fn_1_4F68(&thisP->pos);
    s32 col = idx % 3;
    s32 row = idx / 3;
    s32 dirs[4] = { 0, 1, 2, 3 };
    s32 cell;
    s32 i;

    COM_SHUFFLE(dirs);
    for (i = 0; i < 4; i++) {
        u8 taken;
        s32 j;

        if (COM_EDGE(dirs[i], row, col)) {
            continue;
        }
        COM_STEP(dirs[i], row, col, cell);
        taken = 0;
        for (j = 0; j < 3; j++) {
            M720PLAYEROBJ *other = (M720PLAYEROBJ *)fn_1_81A8(stage, j);
            M720PLAYEROBJ *par = COM_PARENT(thisP);
            s32 t = par->plIdx;
            s32 myPl = t;
            s32 otherPl = other->plIdx;

            if (myPl != otherPl && other->alive != 0) {
                Vec p = other->pos;
                Vec *pp = &p;
                Vec q = *pp;

                if (!(q.y < 0.0f)) {
                    s32 oi = fn_1_4F68(&q);

                    if (cell == oi) {
                        taken = 1;
                        break;
                    }
                }
            }
        }
        if (taken) {
            continue;
        }
        if (thisP->timer > 600) {
            if (thisP->base.val44 == 2 || thisP->base.val44 == 3) {
                s32 state = stage->state[cell];
                s32 cellTimer = stage->timer[cell];

                if (state != 0 && cellTimer < 180) {
                    continue;
                }
            }
        }
        break;
    }
    if (i == 4) {
        thisP->nearIdx = idx;
    } else {
        thisP->nearIdx = cell;
    }
    {
        Vec *p = &lbl_1_rodata_2B8[thisP->nearIdx];

        thisP->target.x = p->x;
        thisP->target.y = p->y;
        thisP->target.z = p->z;
    }
    thisP->unk70 = 1;
}

/* Walks towards the target cell: jumps now and then (button A), steers along the heading, and picks the next
 * wait time when it arrives. */
void fn_1_4C14(M720COM *thisP)
{
    s32 idx = fn_1_4F68(&thisP->pos);
    Vec cellPos = lbl_1_rodata_2B8[idx];
    Vec d;
    f32 dist;
    s32 thr;
    M720PLAYEROBJ *par;
    Vec dir;
    f32 len;

    PSVECSubtract(&cellPos, &thisP->pos, &d);
    d.y = 0.0f;
    dist = PSVECMag(&d);
    if (dist > 60.000004f) {
        fn_1_15604(&thisP->base.head);
    }
    thr = (s32)(30.0f + (f32)fn_1_28704(30));
    par = COM_PARENT(thisP);
    {
        s32 t = par->unk54;
        s32 cur = t;

        if (cur >= thr) {
            M720PLAYEROBJ *p2 = COM_PARENT(thisP);

            p2->unk54 = 0;
            fn_1_15604(&thisP->base.head);
        }
    }
    PSVECSubtract(&thisP->target, &thisP->pos, &dir);
    dir.y = 0.0f;
    if (!(0.0f == dir.x && 0.0f == dir.z)) {
        PSVECNormalize(&dir, &thisP->vel);
    }
    len = PSVECMag(&dir);
    if (len < 40.0f) {
        thisP->unk70 = 0;
        thisP->unk78 = (s32)fn_1_287C0(30.0f, 120.0f);
        if (thisP->timer < 600 && (thisP->base.val44 == 2 || thisP->base.val44 == 3)) {
            s32 hi = lbl_1_rodata_368[thisP->base.val44 - 2];
            s32 lo = lbl_1_rodata_378[thisP->base.val44 - 2];
            s32 rng = hi - lo;

            thisP->delay = fn_1_28704(rng);
            thisP->delay += lo;
        } else {
            s32 rng = lbl_1_rodata_368[thisP->base.val44] - lbl_1_rodata_378[thisP->base.val44];

            thisP->delay = fn_1_28704(rng);
            thisP->delay += lbl_1_rodata_378[thisP->base.val44];
        }
    }
}

/* COM state: one step of the AI each frame, then feed the heading with the movement. */
void fn_1_4294(M720COM *thisP)
{
    M720PLAYEROBJ *par;
    MGPLAYER *pl;
    M720STAGE *s0;
    M720STAGE *s1;
    M720STAGE *stage;
    s32 idx;
    s32 col;
    s32 row;
    Vec cellPos;
    s32 state;
    Vec mv;

    thisP->timer--;
    par = COM_PARENT(thisP);
    pl = par->player;
    fn_1_15854(&thisP->base.head, pl);
    s0 = lbl_1_bss_14;
    s1 = s0;
    stage = s1;
    par = COM_PARENT(thisP);
    thisP->pos = par->pos;
    thisP->vel.x = 0.0f;
    thisP->vel.y = 0.0f;
    thisP->vel.z = 0.0f;
    idx = fn_1_4F68(&thisP->pos);
    col = idx % 3;
    row = idx / 3;
    cellPos = lbl_1_rodata_2B8[idx];
    state = stage->state[idx];
    if (thisP->unk70 == 0) {
        if (state != 0) {
            fn_1_447C(thisP);
        } else if ((u8)fn_1_470C(thisP)) {
            fn_1_4838(thisP);
        } else if (thisP->unk78 > 0) {
            thisP->unk78--;
        } else {
            fn_1_4BEC(thisP);
        }
    } else {
        fn_1_4C14(thisP);
    }
    PSVECScale(&thisP->vel, &mv, 9.333333f);
    fn_1_15624(&thisP->base.head, &mv, 0.2f);
}

/* ===== Job r1p4 ===== */
#pragma dont_inline on

/* Spawner object (vtbl data_2B4): countdown +0x20, level +0x24, last pick +0x28, listeners +0x2C, state ptmf +0x34. */
struct M720Spawn_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad04[0x1C - 0x4];
    /* 0x1C */ void *owner;
    /* 0x20 */ s32 timer;
    /* 0x24 */ s32 level;
    /* 0x28 */ s32 last;
    /* 0x2C */ M720LISTENERS lsn;
    /* 0x34 */ M720PTMF cb;
};

/* Vector of owned model records: capacity, count, data. */
struct M720PtrVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M720MODELREC **data;
};

/* Vector of animation data: capacity, count, data. */
struct M720AnimVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ ANIMDATA **data;
};

/* Spawner destructor (derived vtbl, then the base vtbl). */
void *fn_1_521C(M720SPAWN *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2B4;
        fn_1_1F254(&thisP->lsn, -1);
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_310;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Spawner update: runs the state callback when set. */
void fn_1_5294(register M720SPAWN *thisP, s32 volatile a1)
{
    if (fn_1_14E38(&thisP->cb)) {
        asm {
            mr r3, thisP
            lwz r4, a1
            addi r12, thisP, 0x34
            bl fn_1_14F0C
            nop
        }
    }
}

extern s32 lbl_1_rodata_3F4[4];
extern s32 lbl_1_rodata_404[4];

/* Event send with a payload pointer: fire now, or queue it for delay frames. */
void fn_1_1AAB8(s32 a, s32 b, s32 *c, f32 delay)
{
    M720EVMSG msg = { 0, 0, 0 };
    M720EVHUB *volatile hubt;
    M720EVHUB *hub;

    msg.key = a;
    msg.b = b;
    msg.c = c;
    hubt = lbl_1_bss_88;
    hub = hubt;
    if (hub != 0) {
        if (delay > 0.0f) {
            f32 t = hub->time + delay;
            M720QENT ent;
            M720QENT *volatile qp;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_1EB44(&hub->queue, qp);
        } else {
            M720EVMSG *mp = &msg;

            EV_FIRE(hub, mp)
        }
    }
}

/* Spawner state: counts down, then posts event 1 with a random column (never the same twice at higher levels);
   re-arms the countdown once every cell is whole. */
void fn_1_52E8(M720SPAWN *thisP)
{
    M720STAGE *s0 = lbl_1_bss_14;
    M720STAGE *s1 = s0;
    M720STAGE *s2 = s1;
    s32 pick;
    s32 n;
    s32 i;
    s32 s;

    if (thisP->timer > 0) {
        thisP->timer--;
    }
    if (thisP->timer == 0) {
        pick = 0;
        if (thisP->level == 0 || thisP->level == 1) {
            pick = (s32)fn_1_286DC() % 5;
        } else {
            do {
                pick = (s32)fn_1_286DC() % 5;
            } while (pick == thisP->last);
            thisP->last = pick;
        }
        fn_1_1AAB8(1, 0, &pick, 0.0f);
        thisP->timer--;
    } else {
        n = 0;
        for (i = 0; i < 9; i++) {
            s = s2->state[i];
            if (s != 0) {
                break;
            }
            n++;
        }
        if (n == 9 && thisP->timer < 0) {
            s32 range = lbl_1_rodata_3F4[thisP->level] - lbl_1_rodata_404[thisP->level];

            thisP->timer = fn_1_28704(range);
            thisP->timer += lbl_1_rodata_404[thisP->level];
        }
    }
}

/* Spawner init for the start: first countdown, then the wait state. */
void fn_1_54B0(M720SPAWN *thisP)
{
    s32 range = lbl_1_rodata_3F4[thisP->level] - lbl_1_rodata_404[thisP->level];

    thisP->timer = fn_1_28704(range);
    thisP->timer = 30.0f + thisP->timer;
    M720_SET_CB(thisP->cb, lbl_1_data_29C);
}

void fn_1_55A0(M720SPAWN *thisP)
{
    M720_SET_CB(thisP->cb, lbl_1_data_2A8);
}

/* Controller class destructors that only reset the vtable (data_2D8 / 2EC / 310). */
void *fn_1_55E8(M720CTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2D8;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_2FC;
            fn_1_15520(&thisP->head, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_5660(M720CTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2EC;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_310;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Functor destructors (derived vtable, then the base vtable data_160). */
void *fn_1_582C(M720FUNCTOR *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_320;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_5898(M720FUNCTOR *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_330;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Functor calls: invoke the bound member function with one argument. */
void fn_1_5904(M720FUNCTOR *thisP, s32 volatile a1)
{
    register M720FUNCTOR *self = thisP;
    register void *obj = self->bound.obj;

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, self, 4
        bl fn_1_14F0C
        nop
    }
}

void fn_1_5950(M720FUNCTOR *thisP, s32 volatile a1)
{
    register M720FUNCTOR *self = thisP;
    register void *obj = self->bound.obj;

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, self, 4
        bl fn_1_14F0C
        nop
    }
}

/* Loads sprite animation data (heap read of data number a0) and locks it. */
ANIMDATA *fn_1_599C(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

/* Int vector destructors. */
void *fn_1_5B98(M720INTVEC *thisP, s16 del)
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

void *fn_1_5C2C(M720INTVEC *thisP, s16 del)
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

void *fn_1_5CB8(M720INTVEC *thisP, s16 del)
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

void *fn_1_5D4C(M720INTVEC *thisP, s16 del)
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

/* Dispatches on the message type: 0 -> fn_1_646C, 2 -> fn_1_6470. */
void fn_1_63F4(void *a0, s32 *msg)
{
    switch (*msg) {
    case 0:
        fn_1_646C(a0, msg);
        break;
    case 2:
        fn_1_6470(a0, msg);
        break;
    }
}

void *fn_1_6474(M720INTVEC *thisP, s16 del)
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

/* Singleton holder destructor: clears the global pointer (bss_20). */
void *fn_1_68B0(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Deletes every model record in the vector, then empties it. */
void fn_1_690C(M720PTRVEC *thisP)
{
    M720MODELREC *m;
    M720MODELREC **it;
    M720MODELREC ***pb;
    M720MODELREC ***pe;
    M720MODELREC **end;
    M720MODELREC **b0;
    M720MODELREC **b1;
    M720MODELREC **e0;
    M720MODELREC **e1;

    pb = &thisP->data;
    b0 = *pb;
    b1 = b0;
    it = b1;
    pe = &thisP->data;
    e0 = *pe + thisP->count;
    e1 = e0;
    end = e1;
    while (it != end) {
        m = *it++;
        if (m != 0) {
            if (m != 0) {
                fn_1_23FC4(m, -1);
            }
            OpDelete(m);
        }
    }
    thisP->count = 0;
}

/* World vector helpers (for_each over animation data). */
#pragma dont_inline off
void **M720AnimVec_Begin(M720ANIMVEC *v)
{
    void **pd = (void **)&v->data;

    return (void **)*pd;
}

void **M720AnimVec_End(M720ANIMVEC *v)
{
    void **pd = (void **)&v->data;

    return (void **)*pd + v->count;
}

/* for_each: calls f on every element (f is passed and returned by value, hence the copies). */
void (*M720AnimVec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
#pragma dont_inline on

/* World object (data_340): +4 animation data vector, +0x10 model record vector. */
struct M720World_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ M720ANIMVEC anims;
    /* 0x10 */ M720PTRVEC things;
};

/* World destructor: kills the animations, deletes the model records, clears the singleton. */
#pragma dont_inline off
void *fn_1_5DD8(M720WORLD *w, s16 del)
{
    if (w != 0) {
        void (*kill)(ANIMDATA *) = HuSprAnimKill;

        w->vtbl = lbl_1_data_340;
        kill = M720AnimVec_ForEach(M720AnimVec_Begin(&w->anims), M720AnimVec_End(&w->anims), kill);
        fn_1_690C(&w->things);
        if (&w->things != 0) {
            if (&w->things != 0) {
                if (&w->things != 0) {
                    if (w->things.data != 0) {
                        M720MODELREC **d = w->things.data;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&w->anims != 0) {
            if (&w->anims != 0) {
                if (&w->anims != 0) {
                    if (w->anims.data != 0) {
                        ANIMDATA **d = w->anims.data;

                        OpDelete(d);
                    }
                }
            }
        }
        fn_1_1A978(w, 0);
        if (w != 0) {
            lbl_1_bss_20 = 0;
        }
        if (del > 0) {
            OpDelete(w);
        }
    }
    return w;
}
#pragma dont_inline on

/* Event queue element destructor (trivial). */
#pragma dont_inline off
static M720QENT *QEntDtor(M720QENT *x)
{
    return x;
}

/* Queue clear: destroys the elements back to front, then resets the count. */
void fn_1_1E1E0(M720PQ *vp)
{
#define v ((M720PQ *)vp)
    M720QENT *it;
    M720QENT *begin;
    M720QENT **pd;
    M720QENT *dd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = QEntDtor(it);
    }
    v->count = 0;
}
#undef v
#pragma dont_inline on

/* Queue destructor. */
void *fn_1_1E154(M720PQ *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1E1E0(v);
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

/* map<s32, set> value destructor: frees the listener set tree. */
void *fn_1_1A078(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1BD00((SPRCACHE *)&p->set, (SPRNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void fn_1_1DFB4(void *alloc, EVPAIR *elem)
{
    fn_1_1A078(elem, -1);
}

void fn_1_1DF8C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* Listener map destructor (tree erase from the root). */
void *fn_1_1DE54(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = &m->root;
            SPRNODE **p1 = p;

            if (*p1 != 0) {
                SPRNODE **q = &m->root;
                SPRNODE **q1 = q;

                fn_1_1BD00(m, *q1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_223F8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_223CC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* Event map subtree erase (post order). */
#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1B38C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1B38C(m, (c)->right); \
    } \
    fn_1_1DFB4(fn_1_1BB68(m), &(c)->pair); \
    fn_1_1DF8C(fn_1_1BB60((u8 *)m), (c), 1);

#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_1BB68(m); \
    fn_1_1A078(&(b)->pair, -1); \
    fn_1_1BB60((u8 *)m); \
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
    fn_1_1DF5C(m); \
    if (&(a)->pair != 0) { \
        fn_1_1DE54((SPRCACHE *)&(a)->pair.set, -1); \
    } \
    fn_1_1DF58(&m->root); \
    OpDelete(a);

/* Same erase for the listener set tree of the top node (its set is addressed, not a local). */
#define FS (&n->pair.set)
#define FS_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1BD00((SPRCACHE *)FS, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1BD00((SPRCACHE *)FS, (c)->right); \
    } \
    fn_1_1BB5C(FS); \
    fn_1_1DF88(FS, &(c)->pair); \
    fn_1_1DF60(fn_1_1BB54((u8 *)FS), (c), 1);

#define FS_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        FS_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        FS_ERASE3(c) \
    } \
    fn_1_1BB5C(FS); \
    fn_1_1BB54((u8 *)FS); \
    OpDelete(b);

#define FS_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        FS_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        FS_ERASE2(b) \
    } \
    fn_1_1DF50(FS); \
    fn_1_1DF4C(&FS->root); \
    OpDelete(a);

void fn_1_1B38C(EVMAP *m, EVNODE *n)
{
    if (n->left != 0) {
        EVNODE *a = n->left;
        EV_ERASE1(a)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EV_ERASE1(a)
    }
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                FNNODE **r = &n->pair.set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    SPRNODE **rr = (SPRNODE **)fn_1_1DF54(&n->pair.set.root);
                    SPRNODE **rr1 = rr;
                    SPRNODE *root = *rr1;

                    FS_ERASE1(root)
                }
            }
        }
    }
    OpDelete(n);
}
#undef FS
/* Event hub holder destructor: destroys the hub (queue, listener map) and clears both singletons. */
void *fn_1_1A304(void *self, s16 del)
{
    if (self != 0) {
        M720EVHUB *tmp = lbl_1_bss_88;
        M720EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_88 = 0;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1E154(&hub->queue, 0);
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

                        fn_1_1B38C(&hub->map, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_1C = 0;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Tree erase of the other two template instances (same shape as fn_1_1BD00, different helper functions). */
#define TR_ERASE3(c, SELF, H1, H2, H3, H4) \
    if ((c)->left != 0) { \
        SELF(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        SELF(m, (c)->right); \
    } \
    H1(m); \
    H2(m, &(c)->pair); \
    H4(H3((u8 *)m), (c), 1);

#define TR_ERASE2(b, SELF, H1, H2, H3, H4) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        TR_ERASE3(c, SELF, H1, H2, H3, H4) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        TR_ERASE3(c, SELF, H1, H2, H3, H4) \
    } \
    H1(m); \
    H3((u8 *)m); \
    OpDelete(b);

#define TR_ERASE1(a, SELF, H1, H2, H3, H4, H5, H6) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        TR_ERASE2(b, SELF, H1, H2, H3, H4) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        TR_ERASE2(b, SELF, H1, H2, H3, H4) \
    } \
    H5(m); \
    H6(&m->root); \
    OpDelete(a);

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_2120C(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2120C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2120C(m, (c)->right);      }      fn_1_223F4(fn_1_21674(m), &(c)->pair);      fn_1_223CC(fn_1_2166C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2120C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2120C(m, (c)->right);      }      fn_1_223F4(fn_1_21674(m), &(c)->pair);      fn_1_223CC(fn_1_2166C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21674(m);      fn_1_2166C((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2120C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2120C(m, (c)->right);      }      fn_1_223F4(fn_1_21674(m), &(c)->pair);      fn_1_223CC(fn_1_2166C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2120C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2120C(m, (c)->right);      }      fn_1_223F4(fn_1_21674(m), &(c)->pair);      fn_1_223CC(fn_1_2166C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21674(m);      fn_1_2166C((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_223C0(m);      fn_1_223BC(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2120C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2120C(m, (c)->right);      }      fn_1_223F4(fn_1_21674(m), &(c)->pair);      fn_1_223CC(fn_1_2166C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2120C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2120C(m, (c)->right);      }      fn_1_223F4(fn_1_21674(m), &(c)->pair);      fn_1_223CC(fn_1_2166C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21674(m);      fn_1_2166C((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2120C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2120C(m, (c)->right);      }      fn_1_223F4(fn_1_21674(m), &(c)->pair);      fn_1_223CC(fn_1_2166C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2120C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2120C(m, (c)->right);      }      fn_1_223F4(fn_1_21674(m), &(c)->pair);      fn_1_223CC(fn_1_2166C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21674(m);      fn_1_2166C((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_223C0(m);      fn_1_223BC(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

void fn_1_2180C(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2180C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2180C(m, (c)->right);      }      fn_1_22420(fn_1_21C74(m), &(c)->pair);      fn_1_223F8(fn_1_21C6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2180C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2180C(m, (c)->right);      }      fn_1_22420(fn_1_21C74(m), &(c)->pair);      fn_1_223F8(fn_1_21C6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21C74(m);      fn_1_21C6C((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2180C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2180C(m, (c)->right);      }      fn_1_22420(fn_1_21C74(m), &(c)->pair);      fn_1_223F8(fn_1_21C6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2180C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2180C(m, (c)->right);      }      fn_1_22420(fn_1_21C74(m), &(c)->pair);      fn_1_223F8(fn_1_21C6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21C74(m);      fn_1_21C6C((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_223C8(m);      fn_1_223C4(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2180C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2180C(m, (c)->right);      }      fn_1_22420(fn_1_21C74(m), &(c)->pair);      fn_1_223F8(fn_1_21C6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2180C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2180C(m, (c)->right);      }      fn_1_22420(fn_1_21C74(m), &(c)->pair);      fn_1_223F8(fn_1_21C6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21C74(m);      fn_1_21C6C((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_2180C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2180C(m, (c)->right);      }      fn_1_22420(fn_1_21C74(m), &(c)->pair);      fn_1_223F8(fn_1_21C6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_2180C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_2180C(m, (c)->right);      }      fn_1_22420(fn_1_21C74(m), &(c)->pair);      fn_1_223F8(fn_1_21C6C((u8 *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21C74(m);      fn_1_21C6C((u8 *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_223C8(m);      fn_1_223C4(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#pragma dont_inline off
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

static u8 LNodeEmpty(M720LNODE *h)
{
    return h->prev == h && h->prev == h->next;
}
#pragma dont_inline on

/* Object registry: three maps. types (+0x00): object type -> list head of objects of that type; pre (+0x10) and post (+0x20). */
struct M720Reg_s {
    /* 0x00 */ SPRCACHE types;
    /* 0x10 */ SPRCACHE pre;
    /* 0x20 */ SPRCACHE post;
};

/* Registry destructor: deletes every object of every type (their destructors unlink them), frees the list heads and the maps. */
void *fn_1_200E8(M720REG *thisP, s16 del)
{
    if (thisP != 0) {
        SPRNODE *it;
        SPRNODE *volatile end;
        SPRNODE *volatile b;
        SPRNODE *volatile e1;
        SPRNODE *volatile e2;
        SPRNODE *volatile e0;
        SPRNODE *b0;
        SPRNODE **bp;

        bp = &thisP->types.begin;
        b0 = *bp;
        b = b0;
        it = b;
        e0 = (SPRNODE *)&thisP->types.root;
        e2 = e0;
        e1 = e2;
        end = e1;
        while (it != end) {
            SPRPAIR *pr = &it->pair;
            M720LNODE *head = pr->val;
            SPRPAIR *pr2;
            M720LNODE *h2;

            while (!(u8)(head->prev == head && head->prev == head->next)) {
                M720LNODE *volatile t1 = head->next;
                M720LNODE *volatile t2 = t1;
                M720OBJ *o = (M720OBJ *)t2;

                if (o != 0) {
                    o = (M720OBJ *)((void *(**)(M720OBJ *, s32))o->vtbl)[2](o, 1);
                }
            }
            pr2 = &it->pair;
            h2 = pr2->val;
            if (h2 != 0) {
                fn_1_2253C(h2, 0);
                OpDelete(h2);
            }
            fn_1_1B2D4(&it);
        }
        if (&thisP->post != 0) {
            if (&thisP->post != 0) {
                SPRNODE **volatile pt = &thisP->post.root;
                SPRNODE **p = pt;

                if (*p != 0) {
                    SPRNODE **volatile qt = &thisP->post.root;
                    SPRNODE **q = qt;

                    fn_1_2180C(&thisP->post, *q);
                }
            }
        }
        if (&thisP->pre != 0) {
            if (&thisP->pre != 0) {
                SPRNODE **volatile pt = &thisP->pre.root;
                SPRNODE **p = pt;

                if (*p != 0) {
                    SPRNODE **volatile qt = &thisP->pre.root;
                    SPRNODE **q = qt;

                    fn_1_2180C(&thisP->pre, *q);
                }
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                SPRNODE **volatile pt = &thisP->types.root;
                SPRNODE **p = pt;

                if (*p != 0) {
                    SPRNODE **volatile qt = &thisP->types.root;
                    SPRNODE **q = qt;

                    fn_1_2120C(&thisP->types, *q);
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_18 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Second copy of operator delete (called by the stack class). */
void fn_1_150E4(void *ptr)
{
    lbl_1_bss_80 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_8AC, lbl_1_data_8A4, 0x26);
    fn_1_1522C(lbl_1_bss_80, ptr);
}

/* Holder of one owned model record (deleted with its destructor). */
struct M720RecHolder_s {
    /* 0x0 */ M720MODELREC *rec;
};

extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
extern void *Timer_dtor(void *thisP, s16 del);
extern void *fn_1_293C8(void *thisP, s16 del);

void *fn_1_C6C8(struct M720RecHolder_s *thisP, s16 del)
{
    if (thisP != 0) {
        M720MODELREC *m = thisP->rec;

        if (m != 0) {
            if (m != 0) {
                fn_1_23FC4(m, -1);
            }
            OpDelete(m);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Destroys the 2 model record holders and clears the singleton (bss_28). */
void *fn_1_F89C(struct M720RecHolder_s *thisP, s16 del)
{
    if (thisP != 0) {
        __destroy_arr(thisP, fn_1_C6C8, 4, 2);
        if (thisP != 0) {
            lbl_1_bss_28 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Engine object (0x54 bytes) owned by the game. */
struct M720Engine_s {
    /* 0x00 */ u8 hub[4]; /* event hub holder (fn_1_1A304) */
    /* 0x04 */ M720REG reg; /* object registry */
    /* 0x34 */ M720WORLD world;
    /* 0x50 */ u8 pad50[4];
};

/* Game object destructor (derived vtbl data_388): destroys the engine, timer, holders and thread, then the shell base. */
void *fn_1_6AF4(M720GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_388;
        *(void **)thisP->thread = lbl_1_data_388 + 0x18;
        if (&thisP->engine != 0) {
            struct M720Engine_s *e = thisP->engine;

            if (e != 0) {
                fn_1_5DD8(&e->world, -1);
                fn_1_200E8(&e->reg, -1);
                fn_1_1A304(e, -1);
                OpDelete(e);
            }
        }
        if (&thisP->timer != 0) {
            Timer_dtor(thisP->timer, 1);
        }
        if (&thisP->holders != 0) {
            fn_1_F89C(thisP->holders, 1);
        }
        fn_1_293C8(thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#define M720_VEC_MAX 0x3FFFFFFF

#pragma dont_inline off
static u32 VecAllocMax(void)
{
    return M720_VEC_MAX;
}

static u32 VecMaxSize2(M720INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(M720INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M720INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M720INTVEC *vec)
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
void fn_1_64F8(M720INTVEC *vec, s32 *pos, u32 n, s32 *val)
{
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
        fprintf(&__files[2], (char *)lbl_1_data_350);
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
    buf = OpNew(cap * 4);
    if (buf == 0) {
        fprintf(&__files[2], (char *)lbl_1_data_36D);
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
        OpDelete(old);
    }
    vec->count = newCount;
    vec->unk0 = cap;
}
#pragma dont_inline on

/* Model record: loads and creates the model from data number dataNum, then applies the global attribute flags. */
void fn_1_23BA4(M720MODELREC *thisP, s32 dataNum)
{
    fn_1_23FC4(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    if (lbl_1_bss_A0 != 0) {
        fn_1_2400C(thisP, 0x4000);
    }
    if (lbl_1_bss_A1[0] != 0) {
        fn_1_2400C(thisP, 0x40000040);
        fn_1_2400C(thisP, 0x40000001);
    }
}

M720MODELREC *fn_1_23B60(M720MODELREC *thisP, s32 dataNum)
{
    thisP->model = -1;
    fn_1_23BA4(thisP, dataNum);
    return thisP;
}

void fn_1_244C4(M720MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

void fn_1_243A0(M720MODELREC *thisP, s16 layer)
{
    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_243D8(M720MODELREC *thisP, u16 bit)
{
    Hu3DModelCameraSet(thisP->model, bit);
}

/* Registry node alloc/insert/find for the type map (same shapes as fn_1_1FD20 / fn_1_1BB6C / fn_1_1B1C8). */
SPRNODE *fn_1_21E0C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], (char *)lbl_1_data_1687);
        fn_800F6464();
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], (char *)lbl_1_data_166D);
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

        fn_1_14688(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* Result of map::insert: node and whether it was new. */
struct M720SprIns_s {
    /* 0x0 */ SPRNODE *it;
    /* 0x4 */ u8 ok;
};

#pragma dont_inline off
static SPRNODE **SprRoot2(SPRCACHE *m)
{
    return &m->root;
}

static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

struct M720SprIns_s *fn_1_21678(struct M720SprIns_s *out, SPRCACHE *m, SPRPAIR *pair)
{
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot2(m);
    SPRNODE **cr = SprRoot2(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (SprLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || SprLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        SPRNODE *nn = fn_1_21E0C(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_164E;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_164F[0];
    return out;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
SPRNODE *fn_1_20D88(SPRNODE **out, SPRCACHE *m, s32 *key)
{
    SPRNODE **cr = SprRoot2(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot2(m);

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

/* Insert n after pos. */
void fn_1_225F4(M720LNODE *n, M720LNODE *pos)
{
    M720LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Engine base object (list node, vtable data_1630, type key). */
struct M720BaseObj_s {
    /* 0x0 */ M720LNODE node;
    /* 0x8 */ void *vtbl;
    /* 0xC */ s32 type;
};

/* Adds an object to the list of its type; creates the list (and map entry) the first time. */
void fn_1_20314(M720REG *reg, struct M720BaseObj_s *obj)
{
    s32 key = obj->type;
    SPRNODE *found;
    SPRNODE *it;
    SPRNODE *end;

    fn_1_20D88(&found, &reg->types, &key);
    it = found;
    end = (SPRNODE *)&reg->types.root;
    if (it == end) {
        M720LNODE *head = OpNew(8);
        SPRPAIR pair;
        struct M720SprIns_s ins;

        if (head != 0) {
            M720LNODE *h2 = head;

            fn_1_22530((void **)h2);
            head = h2;
        }
        pair.key = obj->type;
        pair.val = head;
        fn_1_21678(&ins, &reg->types, &pair);
        it = ins.it;
    }
    fn_1_225F4(&obj->node, (M720LNODE *)it->pair.val);
}

/* Base object constructor: list node, vtable, type; registers itself under its type. */
void *fn_1_1FE90(void *obj, s32 type)
{
    struct M720BaseObj_s *thisP = obj;
    struct M720BaseObj_s *base = thisP;
    M720REG *tmp;
    M720REG *reg;

    fn_1_22530((void **)base);
    thisP->vtbl = lbl_1_data_1630;
    thisP->type = type;
    tmp = (M720REG *)lbl_1_bss_18;
    reg = tmp;
    fn_1_20314(reg, thisP);
    return thisP;
}

/* ===== Job r1p5: model record / char model wrappers, functor registration, hook trampolines ===== */

typedef struct M720Char_s M720CHAR;
typedef struct M720CharObj_s M720CHAROBJ;

/* Char model: model id, character number, motion cache (key -> motion id). */
struct M720Char_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ s32 id;
    /* 0x8 */ M720MOTVEC mots;
};

/* Slot index followed by its char model. */
struct M720CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M720CHAR ch;
};

typedef struct M720CBind_s {
    /* 0x0 */ u8 (*fn)(M720MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M720CBIND;

M720MODELREC *fn_1_23C44(M720MODELREC *thisP, void *fn);
void fn_1_2454C(M720MODELREC *thisP, void *p);
void fn_1_8CD0(HU3D_MODEL *model, Mtx mtx);
void fn_1_95DC(HU3D_MODEL *model, Mtx mtx);
void fn_1_8D08(void *self, Mtx mtx);
void fn_1_9614(void *self, Mtx mtx);
M720MODELREC *fn_1_25700(M720MODELREC *thisP, s32 dataNum);
void fn_1_351C(M720LISTENERS *thisP, M720BOUND *b, s32 key);
void fn_1_577C(M720LISTENERS *thisP, M720BOUND *b, s32 key);
void fn_1_C9C4(M720LISTENERS *thisP, M720BOUND *b, s32 key);
void fn_1_EFB4(M720LISTENERS *thisP, M720BOUND *b, s32 key);
void fn_1_FAE0(M720LISTENERS *thisP, M720BOUND *b, s32 key);
void fn_1_24A64(M720MODELREC *thisP);
void fn_1_241BC(M720MODELREC *thisP, Vec *v);
void fn_1_2424C(M720MODELREC *thisP, f32 y);
void *fn_1_38B0(void *p, s32 owner);
M720MODELREC *fn_1_23D4C(M720MODELREC *thisP, s32 charNo, s32 kind);
M720CHAR *fn_1_1891C(M720CHAR *c, s32 id, s32 arg);
M720CHAROBJ *fn_1_276FC(M720CHAROBJ *p, s32 slot, s32 arg);
s32 fn_1_2782C(s32 *slot);
s32 fn_1_19194(M720MOTENT *e, s32 key);
void fn_1_19A78(M720MOTVEC *v);
void fn_1_18CA0(M720CHAR *c, u32 *keys, s32 n);
s16 fn_1_191A8(M720CHAR *c, u32 key);
void fn_1_193B4(M720MOTVEC *vec, M720MOTENT *pos, u32 n, M720MOTENT *val);

/* Hook model: Hu3DHookFuncCreate, then the global attribute flags. */
M720MODELREC *fn_1_23C44(M720MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    if (lbl_1_bss_A0 != 0) {
        fn_1_2400C(thisP, 0x4000);
    }
    if (lbl_1_bss_A1[0] != 0) {
        fn_1_2400C(thisP, 0x40000040);
        fn_1_2400C(thisP, 0x40000001);
    }
    return thisP;
}

void fn_1_2454C(M720MODELREC *thisP, void *p)
{
    Hu3DData[thisP->model].hookData = p;
}

/* Model hook trampoline (hookData = the owning object). */
void fn_1_8CD0(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_8D08(model->hookData, mtx);
}

void fn_1_95DC(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_9614(model->hookData, mtx);
}

/* Model record with a motion cache: ctor from a data number. */
M720MODELREC *fn_1_25700(M720MODELREC *thisP, s32 dataNum)
{
    fn_1_23B60(thisP, dataNum);
    {
        M720MOTVEC *m1 = &thisP->mots;
        M720MOTVEC *m2 = m1;

        m2->cap = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return thisP;
}

void fn_1_24A64(M720MODELREC *thisP)
{
    Hu3DModelShadowSet(thisP->model);
}

void fn_1_241BC(M720MODELREC *thisP, Vec *v)
{
    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

/* Y rotation only. */
void fn_1_2424C(M720MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

/* Registers a functor bound to the listener's object under key (vtable data_220). */
void fn_1_351C(M720LISTENERS *thisP, M720BOUND *b, s32 key)
{
    M720FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M720FUNCTOR *g = f;
        M720FUNCTOR *h;

        g->vtbl = lbl_1_data_160;
        g->vtbl = lbl_1_data_220;
        g->bound.mfn = b->mfn;
        g->bound.obj = b->obj;
        h = g;
        f = h;
    }
    fn_1_1F394(thisP, f, key);
}

/* Same with vtable data_320. */
void fn_1_577C(M720LISTENERS *thisP, M720BOUND *b, s32 key)
{
    M720FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M720FUNCTOR *g = f;
        M720FUNCTOR *h;

        g->vtbl = lbl_1_data_160;
        g->vtbl = lbl_1_data_320;
        g->bound.mfn = b->mfn;
        g->bound.obj = b->obj;
        h = g;
        f = h;
    }
    fn_1_1F394(thisP, f, key);
}

/* Same with vtable data_624. */
void fn_1_C9C4(M720LISTENERS *thisP, M720BOUND *b, s32 key)
{
    M720FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M720FUNCTOR *g = f;
        M720FUNCTOR *h;

        g->vtbl = lbl_1_data_160;
        g->vtbl = lbl_1_data_624;
        g->bound.mfn = b->mfn;
        g->bound.obj = b->obj;
        h = g;
        f = h;
    }
    fn_1_1F394(thisP, f, key);
}

/* Same with vtable data_704. */
void fn_1_EFB4(M720LISTENERS *thisP, M720BOUND *b, s32 key)
{
    M720FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M720FUNCTOR *g = f;
        M720FUNCTOR *h;

        g->vtbl = lbl_1_data_160;
        g->vtbl = lbl_1_data_704;
        g->bound.mfn = b->mfn;
        g->bound.obj = b->obj;
        h = g;
        f = h;
    }
    fn_1_1F394(thisP, f, key);
}

/* Same with vtable data_77C. */
void fn_1_FAE0(M720LISTENERS *thisP, M720BOUND *b, s32 key)
{
    M720FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M720FUNCTOR *g = f;
        M720FUNCTOR *h;

        g->vtbl = lbl_1_data_160;
        g->vtbl = lbl_1_data_77C;
        g->bound.mfn = b->mfn;
        g->bound.obj = b->obj;
        h = g;
        f = h;
    }
    fn_1_1F394(thisP, f, key);
}

/* Controller-like object: vtable data_2EC (base data_310), owner at +0x1C. */
#pragma optimization_level 4
void *fn_1_38B0(void *p, s32 owner)
{
    struct {
        void *vtbl;
        u8 pad[0x18];
        s32 owner;
    } *thisP = p;

    thisP->vtbl = lbl_1_data_310;
    thisP->owner = owner;
    thisP->vtbl = lbl_1_data_2EC;
    return p;
}
#pragma optimization_level reset

/* Char model from a character number; kind (0..4) selects the CharModel flag bit. */
M720MODELREC *fn_1_23D4C(M720MODELREC *thisP, s32 charNo, s32 kind)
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
    if (lbl_1_bss_A0 != 0) {
        fn_1_2400C(thisP, 0x4000);
    }
    if (lbl_1_bss_A1[0] != 0) {
        fn_1_2400C(thisP, 0x40000040);
        fn_1_2400C(thisP, 0x40000001);
    }
    return thisP;
}

/* Char model ctor: base model, character id, empty motion cache. */
M720CHAR *fn_1_1891C(M720CHAR *c, s32 id, s32 arg)
{
    fn_1_23D4C((M720MODELREC *)c, id, arg);
    c->id = id;
    {
        M720MOTVEC *m1 = &c->mots;
        M720MOTVEC *m2 = m1;

        m2->cap = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

M720CHAROBJ *fn_1_276FC(M720CHAROBJ *p, s32 slot, s32 arg)
{
    fn_1_277BC(&p->slot, slot);
    fn_1_1891C(&p->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

s32 fn_1_2782C(s32 *slot)
{
    return GwPlayerConf[*slot].charNo;
}

s32 fn_1_19194(M720MOTENT *e, s32 key)
{
    return e->key == key;
}

#pragma dont_inline off
void fn_1_19A78(M720MOTVEC *v)
{
    M720MOTENT *it;
    M720MOTENT *begin;
    M720MOTENT **pd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        M720MotDtor2(it);
    }
    v->count = 0;
}
#pragma dont_inline on

#define MENT_COPY(d, s)     (d)->key = (s)->key;     (d)->mot = (s)->mot;

#pragma dont_inline off
static u32 MMax1(void *a)
{
    return 0x1FFFFFFF;
}

static u32 MMax2(void *a)
{
    return MMax1(a);
}

static u32 MMax4(M720MOTVEC *self)
{
    return MMax2(&self->cap);
}

static u32 MCapOf(M720MOTVEC *self)
{
    return *&self->cap;
}

static M720MOTENT *MEndOf(M720MOTVEC *self)
{
    M720MOTENT **pd = &self->data;

    return *pd + self->count;
}

static M720MOTENT *MCopy(M720MOTENT *d, M720MOTENT *s)
{
    MENT_COPY(d, s)
    return d;
}

static M720MOTENT *MPlace(M720MOTENT *p, M720MOTENT *s)
{
    M720MOTENT *q = p;

    if (q != 0) {
        M720MOTENT *r = MCopy(q, s);

        q = r;
    }
    return q;
}

static void MMoveBack(M720MOTENT *s, M720MOTENT *d)
{
    MENT_COPY(d, s)
}

static void MFree(void *p)
{
    OpDelete(p);
}

/* vector<M720MOTENT>::insert(pos, n, val): fill insert with growth (MSL headers). */
void fn_1_193B4(M720MOTVEC *v, M720MOTENT *volatile pos, u32 n, M720MOTENT *val)
{
    M720MOTENT *end;
    M720MOTENT *old;
    M720MOTENT *p;
    M720MOTENT *q;
    M720MOTVEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = MMax4(v);
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], (char *)lbl_1_data_14F4);
        fn_800F6464();
    }
    if (v->count + n <= MCapOf(v)) {
        end = MEndOf(v);
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                MPlace(p, val);
                p++;
                n--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                MPlace(p, q);
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                MENT_COPY(p, val)
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                MPlace(p, q);
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                MMoveBack(--q, --p);
            }
            for (p = pos, k = n; k != 0; k--) {
                MENT_COPY(p, val)
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (MCapOf(v) != 0) ? MCapOf(v) : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        p = OpNew(cap * sizeof(M720MOTENT));
        if (p == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_1511);
            fn_800F6464();
        }
        tmp.data = p;
        tmp.cap = cap;
        q = old;
        end = old + v->count;
        for (; q < pos; q++) {
            MPlace(p, q);
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            MPlace(p, val);
            p++;
            tmp.count++;
        }
        for (; q < end; q++) {
            MPlace(p, q);
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            u32 t0 = tmp.cap;
            M720MOTENT *t1 = tmp.data;
            u32 t2 = tmp.count;

            tmp.cap = v->cap;
            tmp.data = v->data;
            tmp.count = v->count;
            v->cap = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_19A78(&tmp);
        if (tmp.data != 0) {
            MFree(tmp.data);
        }
    }
}
#pragma dont_inline on

/* Loads the motions of a list of keys into the cache. */
void fn_1_18CA0(M720CHAR *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        void **pd;
        u32 key = *p;
        s16 mot;
        u32 k2;
        s16 m2;
        M720MOTENT *pos;
        M720MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = (void **)&c->mots.data;
        pos = (M720MOTENT *)*pd + c->mots.count;
        fn_1_193B4(&c->mots, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}

/* Motion id for a key; creates and caches the char motion on first use. */
s16 fn_1_191A8(M720CHAR *c, u32 key)
{
    M720CBIND b2;
    M720CBIND b1;
    M720MOTENT ent;
    u8 (*volatile fnslot)(M720MOTENT *, u32);
    u32 volatile kslot;
    M720MOTENT *volatile first0;
    M720MOTENT *volatile last0;
    M720MOTENT *volatile pos0;
    s16 volatile motslot;
    M720MOTENT *first;
    M720MOTENT *last;
    M720MOTENT *it;
    M720MOTENT *found;
    M720MOTENT *found2;
    M720MOTENT **pd1;
    M720MOTENT **pd2;
    M720MOTENT **pd3;
    M720MOTENT **pd4;
    M720MOTENT *res;
    u32 k1;
    u32 k2;
    s16 mot;

    pd1 = &c->mots.data;
    first0 = *pd1;
    first = first0;
    pd2 = &c->mots.data;
    last0 = *pd2 + c->mots.count;
    last = last0;
    fnslot = (u8 (*)(M720MOTENT *, u32))fn_1_19194;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    for (it = first; it != last && b2.fn(it, b2.arg) == 0; it++) {
    }
    found = it;
    found2 = found;
    if (found2 == last) {
        printf((char *)lbl_1_data_14CC, ((char **)lbl_1_data_11BC)[(u16)key]);
        k2 = key;
        mot = CharMotionCreate((s16)c->id, k2);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd3 = &c->mots.data;
        pos0 = *pd3 + c->mots.count;
        fn_1_193B4(&c->mots, pos0, 1, &ent);
        CharMotionDataClose((s16)c->id);
        pd4 = &c->mots.data;
        res = *pd4 + (c->mots.count - 1);
        return res->mot;
    }
    return found2->mot;
}

/* ===== Job r1p5: entity classes (stage tiles / effects) ===== */

/* Second effect entity class (vtable data_75C): model record, engine object, one listener holder. */
struct M720Entity2_s {
    /* 0x00 */ M720MODELREC rec;
    /* 0x10 */ M720OBJ base;
    /* 0x1C */ u8 pad1C[0x4];
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 unk38; /* ctor argument */
    /* 0x3C */ u32 motKey; /* current motion data number, -1 = none */
    /* 0x40 */ void *vtbl;
    /* 0x44 */ M720LISTENERS lsn;
    /* 0x4C */ M720PTMF cb;
};

typedef struct M720Entity2_s M720ENTITY2;

M720ENTITY *fn_1_26DC(M720ENTITY *thisP, s32 dataNum, s32 cell, ANIMDATA *unused);
void fn_1_2D60(M720ENTITY *thisP, u32 mot, u8 flag, f32 blend);
void fn_1_259B8(M720MODELREC *c, u32 *keys, s32 n);
M720ENTITY2 *fn_1_F19C(M720ENTITY2 *thisP, s32 dataNum, s32 arg);
void fn_1_F55C(M720ENTITY2 *thisP, u32 mot, u8 flag, f32 blend);

extern Vec lbl_1_rodata_150[9]; /* tile centres */

/* Same expansion with the temporaries declared at function scope (numbered). */
#define M720_BD_DECL(n) \
    M720PTMF a##n; \
    M720PTMF b##n; \
    M720PTMF c##n; \
    M720PTMF *pc##n; \
    M720BOUND bd##n; \
    M720BOUND *p1_##n; \
    M720BOUND *p2_##n; \
    M720BOUND *p3_##n;
#define M720_BIND_N(n, bindfn, lisp, tbl, key) \
    a##n = *(M720PTMF *)(tbl); \
    b##n = a##n; \
    c##n = b##n; \
    pc##n = &c##n; \
    bd##n.mfn = c##n; \
    p1_##n = &bd##n; \
    bd##n.obj = thisP; \
    p2_##n = &bd##n; \
    p3_##n = &bd##n; \
    bindfn(lisp, p3_##n, key);

#define M720_BIND_G(bindfn, lisp, tbl, key) \
    { \
        M720PTMF a = *(M720PTMF *)(tbl); \
        M720PTMF b = a; \
        M720PTMF c = b; \
        M720PTMF *pc = &c; \
        M720BOUND bd; \
        M720BOUND *p1; \
        M720BOUND *p2; \
        M720BOUND *p3; \
        bd.mfn = c; \
        p1 = &bd; \
        bd.obj = thisP; \
        p2 = &bd; \
        p3 = &bd; \
        bindfn(lisp, p3, key); \
    }


/* Loads the joint motions of a list of data numbers into the motion cache. */
void fn_1_259B8(M720MODELREC *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        void **pd;
        void *d;
        u32 key = *p;
        s16 mid;
        s16 mot;
        u32 k2;
        s16 m2;
        M720MOTENT *pos;
        M720MOTENT ent;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = (void **)&c->mots.data;
        pos = (M720MOTENT *)*pd + c->mots.count;
        fn_1_25FDC(&c->mots, pos, 1, &ent);
    }
}

/* Switches the tile entity to motion mot (blend frames) unless it is already current. */
void fn_1_2D60(M720ENTITY *thisP, u32 mot, u8 flag, f32 blend)
{
    if (thisP->motKey != mot) {
        s32 flags;

        if (flag == 0) {
            flags = 0;
        } else {
            flags = 0x40000001;
        }
        fn_1_25B70(&thisP->rec, mot, 0.0f, blend, flags);
        thisP->motKey = mot;
    }
}

void fn_1_F55C(M720ENTITY2 *thisP, u32 mot, u8 flag, f32 blend)
{
    if (thisP->motKey != mot) {
        s32 flags;

        if (flag == 0) {
            flags = 0;
        } else {
            flags = 0x40000001;
        }
        fn_1_25B70(&thisP->rec, mot, blend, 0.0f, flags);
        thisP->motKey = mot;
    }
}

/* Tile entity ctor: model with motions, engine object type 5, fall/rise parameters, listeners for events 0..3. */
M720ENTITY *fn_1_26DC(M720ENTITY *thisP, s32 dataNum, s32 cell, ANIMDATA *unused)
{
    M720_BD_DECL(1)
    M720_BD_DECL(2)
    M720_BD_DECL(3)
    M720_BD_DECL(4)
    M720_BD_DECL(5)
    Vec *centre;
    f32 acc;
    f32 prev;
    f32 half;
    s32 n;

    fn_1_25700(&thisP->rec, dataNum);
    fn_1_1FE90(&thisP->base, 5);
    thisP->vtbl = lbl_1_data_200;
    thisP->base.vtbl = (M720VOBJVTBL *)(lbl_1_data_200 + 8);
    thisP->unk3C = 16.666666f;
    thisP->fallSpeed = 0.0f;
    thisP->riseSpeed = 13.333333f;
    thisP->cell = cell;
    thisP->unk4C = 0;
    thisP->state = 0;
    thisP->motKey = -1;
    thisP->frame = 0;
    thisP->speed = 0.0f;
    thisP->loop = 0;
    fn_1_1F1C0(&thisP->lsnB, 0);
    fn_1_1F1C0(&thisP->lsnA, 1);
    M720_BIND_N(1, fn_1_351C, &thisP->lsnB, lbl_1_data_170, 0)
    M720_BIND_N(2, fn_1_351C, &thisP->lsnB, lbl_1_data_17C, 1)
    M720_BIND_N(3, fn_1_351C, &thisP->lsnB, lbl_1_data_188, 2)
    M720_BIND_N(4, fn_1_351C, &thisP->lsnB, lbl_1_data_194, 3)
    M720_BIND_N(5, fn_1_351C, &thisP->lsnA, lbl_1_data_1A0, 0)
    centre = &lbl_1_rodata_150[thisP->cell];
    thisP->pos.x = centre->x;
    thisP->pos.y = centre->y;
    thisP->pos.z = centre->z;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    thisP->level = 0.0f;
    fn_1_243A0(&thisP->rec, 4);
    fn_1_2412C(&thisP->rec, &thisP->pos);
    fn_1_24368(&thisP->rec, thisP->level);
    acc = 0.0f;
    n = 0;
    {
        Vec p = { 0.0f, 800.0f, 0.0f };

        do {
            n++;
            prev = acc;
            acc += -1.0896277f;
            half = 0.5f * (prev + acc);
            {
                Vec d = { 0.0f, 0.0f, 0.0f };

                d.y = half;
                PSVECAdd(&p, &d, &p);
            }
        } while (p.y >= 0.0f);
    }
    thisP->speed = 13.0 / n;
    {
        static const u32 keys[2] = { 0x620004, 0x620005 };

        fn_1_259B8(&thisP->rec, (u32 *)keys, 2);
    }
    fn_1_2D60(thisP, 0x620004, 1, 8.0f);
    fn_1_24A64(&thisP->rec);
    M720_SET_CB(thisP->cb, lbl_1_data_1AC);
    return thisP;
}

/* Second effect entity ctor: object type 6, one listener holder with three handlers. */
M720ENTITY2 *fn_1_F19C(M720ENTITY2 *thisP, s32 dataNum, s32 arg)
{
    fn_1_25700(&thisP->rec, dataNum);
    fn_1_1FE90(&thisP->base, 6);
    thisP->vtbl = lbl_1_data_75C;
    thisP->base.vtbl = (M720VOBJVTBL *)(lbl_1_data_75C + 8);
    thisP->unk38 = arg;
    thisP->motKey = -1;
    fn_1_1F1C0(&thisP->lsn, 0);
    M720_BIND_G(fn_1_FAE0, &thisP->lsn, lbl_1_data_718, 0)
    M720_BIND_G(fn_1_FAE0, &thisP->lsn, lbl_1_data_724, 1)
    M720_BIND_G(fn_1_FAE0, &thisP->lsn, lbl_1_data_730, 3)
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    fn_1_24A64(&thisP->rec);
    fn_1_243A0(&thisP->rec, 4);
    fn_1_2400C(&thisP->rec, 1);
    fn_1_2412C(&thisP->rec, &thisP->pos);
    fn_1_241BC(&thisP->rec, &thisP->rot);
    {
        static const u32 keys[2] = { 0x62000B, 0x62000C };

        fn_1_259B8(&thisP->rec, (u32 *)keys, 2);
    }
    fn_1_F55C(thisP, 0x62000C, 1, 8.0f);
    M720_SET_CB(thisP->cb, lbl_1_data_73C);
    return thisP;
}

/* ===== Job r1p5: render-to-texture objects and the background / shadow setup ===== */

typedef struct M720Rtt_s M720RTT;
M720RTT *fn_1_89EC(M720RTT *thisP, ANIMDATA *anim);
M720RTT *fn_1_9334(M720RTT *thisP, ANIMDATA *anim);
void fn_1_5F64(M720WORLD *w);

/* Screen capture object (engine object type 8): a hook model that draws the stage background, with a
 * 640x480 RGB565 texture buffer. Two classes share the layout (vtables data_4A8 and data_498). */
struct M720Rtt_s {
    /* 0x00000 */ M720OBJ base;
    /* 0x0000C */ s32 type;
    /* 0x00010 */ s16 model; /* hook model id (M720MODELREC with no motion cache) */
    /* 0x00014 */ GXTexObj tex;
    /* 0x00034 */ u8 pad34[0xC];
    /* 0x00040 */ u8 image[0x96000];
    /* 0x96040 */ ANIMDATA *anim;
    /* 0x96044 */ f32 f44;
    /* 0x96048 */ f32 f48;
    /* 0x9604C */ f32 f4c;
    /* 0x96050 */ u8 pad96050[0x10];
};

M720RTT *fn_1_89EC(M720RTT *thisP, ANIMDATA *anim)
{
    fn_1_1FE90(thisP, 8);
    fn_1_23C44((M720MODELREC *)&thisP->model, (void *)fn_1_8CD0);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_4A8;
    thisP->anim = anim;
    fn_1_243A0((M720MODELREC *)&thisP->model, 1);
    fn_1_2454C((M720MODELREC *)&thisP->model, thisP);
    GXInitTexObj(&thisP->tex, thisP->image, 640, 480, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&thisP->tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    thisP->f44 = 0.0f;
    thisP->f48 = 0.0f;
    thisP->f4c = 0.0f;
    return thisP;
}

M720RTT *fn_1_9334(M720RTT *thisP, ANIMDATA *anim)
{
    fn_1_1FE90(thisP, 8);
    fn_1_23C44((M720MODELREC *)&thisP->model, (void *)fn_1_95DC);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_498;
    thisP->anim = anim;
    fn_1_243A0((M720MODELREC *)&thisP->model, 6);
    fn_1_2454C((M720MODELREC *)&thisP->model, thisP);
    GXInitTexObj(&thisP->tex, thisP->image, 640, 480, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&thisP->tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    thisP->f44 = 0.0f;
    thisP->f48 = 0.0f;
    thisP->f4c = 0.0f;
    thisP->f48 = fn_1_287C0(0.0f, 1.0f);
    return thisP;
}

/* Builds the scene backdrop: two plain models (data 0x620000 / 0x620008), the multi shadow light and the two
 * capture objects. */
void fn_1_5F64(M720WORLD *w)
{
    M720MODELREC *volatile rec1;
    M720MODELREC *volatile rec2;
    M720MODELREC ***pd;
    M720MODELREC **pos;
    M720MODELREC *m;
    M720RTT *o;
    Vec lightPos;
    Vec target;
    GXColor col;
    Vec dir;
    Vec scaled;
    Vec up;

    m = OpNew(2);
    if (m != 0) {
        m = fn_1_23B60(m, 0x620000);
    }
    rec1 = m;
    fn_1_244C4(rec1, 0);
    fn_1_243A0(rec1, 2);
    fn_1_243D8(rec1, 1);
    pd = &w->things.data;
    pos = *pd + w->things.count;
    fn_1_64F8((M720INTVEC *)&w->things, (s32 *)pos, 1, (s32 *)&rec1);
    m = OpNew(2);
    if (m != 0) {
        m = fn_1_23B60(m, 0x620008);
    }
    rec2 = m;
    fn_1_243A0(rec2, 0);
    fn_1_2400C(rec2, 0x40000001);
    pd = &w->things.data;
    pos = *pd + w->things.count;
    fn_1_64F8((M720INTVEC *)&w->things, (s32 *)pos, 1, (s32 *)&rec2);
    Hu3DBGColorSet(0, 0, 0);
    lightPos = (Vec){ 0.0f, 4500.0f, 0.1f };
    target = (Vec){ 0.0f, 0.0f, 0.0f };
    col = (GXColor){ 255, 255, 255, 255 };
    PSVECSubtract(&target, &lightPos, &dir);
    PSVECNormalize(&dir, &dir);
    Hu3DShadowMultiCreate(1.0f, 100.0f, 100000.0f, 1);
    PSVECScale(&dir, &scaled, -100000.0f);
    PSVECAdd(&scaled, &target, &scaled);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    Hu3DShadowMultiPosSet(&scaled, &up, &target, 1);
    Hu3DShadowMultiColSet(0, 0, 0x40, 1);
    Hu3DShadowMultiTPLvlSet(0.4f, 1);
    Hu3DShadowMultiSizeSet(0x80, 1);
    o = OpNew(sizeof(M720RTT));
    if (o != 0) {
        ANIMDATA **ad = &w->anims.data[0];
        ANIMDATA **a2 = ad;

        o = fn_1_89EC(o, *a2);
    }
    o = OpNew(sizeof(M720RTT));
    if (o != 0) {
        ANIMDATA **ad = &w->anims.data[0];
        ANIMDATA **a2 = ad;

        o = fn_1_9334(o, *a2);
    }
}

/* ===== Sort of s32 arrays (introsort-like quicksort, selection sort below 21): job r1p5 ===== */

/* Comparator functor: compares against the pivot the pointer refers to. */
typedef struct M720Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M720CMP;

void fn_1_1005C(s32 *first, s32 *last);
void fn_1_102C0(s32 *a, s32 *b, s32 *c);
s32 *fn_1_103B0(s32 *first, s32 *last, M720CMP *cmp);
s32 *fn_1_106DC(s32 *first, s32 *last, M720CMP *cmp);
void fn_1_10AC4(s32 *first, s32 *last);

#define M720_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_70. */
void fn_1_1005C(s32 *first, s32 *last)
{
    s32 n;
    s32 *piv;
    s32 *i;
    s32 *j;
    s32 *k;
    M720CMP cmp;
    M720CMP cmp2;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_10AC4(first, last);
            break;
        }
        if (lbl_1_bss_74 == 0) {
            lbl_1_bss_70 = -4;
            lbl_1_bss_74 = 1;
        }
        i = first + (n / 4 + lbl_1_bss_70 % 5);
        if ((lbl_1_bss_70 = lbl_1_bss_70 + 1) >= 5) {
            lbl_1_bss_70 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_70 % 5);
        if ((lbl_1_bss_70 = lbl_1_bss_70 + 1) >= 5) {
            lbl_1_bss_70 = -4;
        }
        piv = last - 1;
        fn_1_102C0(i, j, piv);
        cmp.piv = piv;
        k = fn_1_103B0(first, piv, &cmp);
        if (k == first) {
            M720_SWAP(k, first);
            k++;
            cmp2.piv = first;
            k = fn_1_106DC(k, last, &cmp2);
            first = k;
        } else if (k - first < last - k) {
            fn_1_1005C(first, k);
            first = k;
        } else {
            fn_1_1005C(k, last);
            last = k;
        }
    }
}

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_102C0(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M720_SWAP(a, b);
        } else {
            if (*b < *a) {
                M720_SWAP(a, b);
            }
            if ((u8)ac) {
                M720_SWAP(b, c);
            } else {
                M720_SWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
static u8 M720_Lt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M720_Lt1(M720CMP *c, s32 *a)
{
    return M720_Lt0(a, c->piv);
}

static u8 M720_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M720_Gt1(M720CMP *c, s32 *a)
{
    return M720_Gt0(c->piv, a);
}

/* Partition with the predicate x < *piv. */
s32 *fn_1_103B0(s32 *first, s32 *last, M720CMP *cmp)
{
    u8 a;
    u8 b;
    s32 *i;
    s32 *j;

    if (first == last) {
        return first;
    }
    a = M720_Lt1(cmp, first);
    last--;
    b = !M720_Lt1(cmp, last);
    if (a && b) {
        j = last;
        first++;
        i = first;
        for (;;) {
            while (M720_Lt1(cmp, i)) {
                i++;
            }
            do {
                j--;
            } while (!(M720_Lt1(cmp, j)));
            if (i < j) {
                M720_SWAP(i, j);
                i++;
            } else {
                return i;
            }
        }
    } else if (b) {
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                break;
            }
        } while (!(M720_Lt1(cmp, last)));
        if (first == last) {
            return first;
        }
    } else if (a) {
        last++;
        first++;
        while (first != last && M720_Lt1(cmp, first)) {
            first++;
        }
        if (first == last) {
            return first;
        }
        last--;
    }
    M720_SWAP(first, last);
    j = last;
    first++;
    i = first;
    for (;;) {
        while (M720_Lt1(cmp, i)) {
            i++;
        }
        do {
            j--;
        } while (!(M720_Lt1(cmp, j)));
        if (i < j) {
            M720_SWAP(i, j);
            i++;
        } else {
            return i;
        }
    }
}

/* Same partition with the predicate !(*piv < x). */
s32 *fn_1_106DC(s32 *first, s32 *last, M720CMP *cmp)
{
    u8 a;
    u8 b;
    s32 *i;
    s32 *j;

    if (first == last) {
        return first;
    }
    a = !M720_Gt1(cmp, first);
    last--;
    b = !!M720_Gt1(cmp, last);
    if (a && b) {
        j = last;
        first++;
        i = first;
        for (;;) {
            while (!(M720_Gt1(cmp, i))) {
                i++;
            }
            do {
                j--;
            } while ((M720_Gt1(cmp, j)));
            if (i < j) {
                M720_SWAP(i, j);
                i++;
            } else {
                return i;
            }
        }
    } else if (b) {
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                break;
            }
        } while ((M720_Gt1(cmp, last)));
        if (first == last) {
            return first;
        }
    } else if (a) {
        last++;
        first++;
        while (first != last && !(M720_Gt1(cmp, first))) {
            first++;
        }
        if (first == last) {
            return first;
        }
        last--;
    }
    M720_SWAP(first, last);
    j = last;
    first++;
    i = first;
    for (;;) {
        while (!(M720_Gt1(cmp, i))) {
            i++;
        }
        do {
            j--;
        } while ((M720_Gt1(cmp, j)));
        if (i < j) {
            M720_SWAP(i, j);
            i++;
        } else {
            return i;
        }
    }
}

#pragma dont_inline on

/* Selection sort. */
void fn_1_10AC4(s32 *first, s32 *last)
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
                M720_SWAP(m3, first);
            }
            first++;
        }
    }
}

/* Sorts the 4 players by group and writes their player numbers to out. */
void fn_1_FDE8(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1005C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* ===== Job r1p5: tile floor object, third entity class, scene object spawner ===== */

typedef struct M720Entity3_s M720ENTITY3;
typedef struct M720Tiles_s M720TILES;
M720ENTITY3 *fn_1_B208(M720ENTITY3 *thisP, s32 dataNum);
void fn_1_62FC(M720WORLD *w);
M720TILES *fn_1_AE10(M720TILES *thisP);

extern void __construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void OpDelete(void *p);

/* Third entity class (vtable data_5F4, engine object type 0): model with motions and two listener holders. */
struct M720Entity3_s {
    /* 0x00 */ M720OBJ base;
    /* 0x0C */ s32 type;
    /* 0x10 */ M720MODELREC rec;
    /* 0x20 */ Vec pos;
    /* 0x2C */ s32 timer;
    /* 0x30 */ s32 unk30; /* -1 */
    /* 0x34 */ M720LISTENERS lsnA;
    /* 0x3C */ M720LISTENERS lsnB;
};

/* Floor tiles object (singleton bss_34, engine object type 1): nine tile models, one floor model. */
struct M720Tiles_s {
    /* 0x00 */ M720OBJ base;
    /* 0x0C */ s32 type;
    /* 0x10 */ struct M720RecHolder_s tile[9];
    /* 0x34 */ struct M720RecHolder_s floor;
};

M720ENTITY3 *fn_1_B208(M720ENTITY3 *thisP, s32 dataNum)
{
    M720_BD_DECL(1)
    M720_BD_DECL(2)

    fn_1_1FE90(thisP, 0);
    fn_1_25700(&thisP->rec, dataNum);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_5F4;
    thisP->unk30 = -1;
    fn_1_1F1C0(&thisP->lsnA, 0);
    fn_1_1F1C0(&thisP->lsnB, 1);
    M720_BIND_N(1, fn_1_C9C4, &thisP->lsnA, lbl_1_data_5A8, 0)
    M720_BIND_N(2, fn_1_C9C4, &thisP->lsnB, lbl_1_data_5B4, 0)
    fn_1_243A0(&thisP->rec, 2);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    fn_1_2412C(&thisP->rec, &thisP->pos);
    fn_1_2400C(&thisP->rec, 0xC0000003);
    return thisP;
}

/* Spawns the nine tile entities, the two effect entities and the third entity. */
void fn_1_62FC(M720WORLD *w)
{
    s32 i;
    s32 j;
    M720ENTITY *tile;
    M720ENTITY2 *fx;
    M720ENTITY3 *ent;

    for (i = 0; i < 9; i++) {
        tile = OpNew(sizeof(M720ENTITY));
        if (tile != 0) {
            ANIMDATA ***pd = &w->anims.data;
            ANIMDATA **p1 = *pd + 1;
            ANIMDATA **p2 = p1;

            tile = fn_1_26DC(tile, 0x620003, i, *p2);
        }
    }
    for (j = 0; j < 2; j++) {
        fx = OpNew(sizeof(M720ENTITY2));
        if (fx != 0) {
            fx = fn_1_F19C(fx, 0x62000A, j);
        }
    }
    ent = OpNew(sizeof(M720ENTITY3));
    if (ent != 0) {
        ent = fn_1_B208(ent, 0x620002);
    }
}

#pragma dont_inline off
static s16 M720_RecId(M720MODELREC *rec)
{
    return rec->model;
}

static s16 M720_RecId2(M720MODELREC *rec)
{
    return M720_RecId(rec);
}
#pragma dont_inline on

/* Floor tiles ctor: nine tile models (data 0x620010) and the floor model (0x620001); registers the collision
 * map with the ten models. */
M720TILES *fn_1_AE10(M720TILES *thisP)
{
    s16 ids[10];
    Vec zero;
    s32 i;
    M720MODELREC *m;
    M720MODELREC *nm;
    M720MODELREC *old;

    lbl_1_bss_34 = thisP;
    fn_1_1FE90(thisP, 1);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_604;
    __construct_array(thisP->tile, fn_1_C744, fn_1_C6C8, 4, 9);
    thisP->floor.rec = 0;
    for (i = 0; i < 9; i++) {
        m = OpNew(2);
        if (m != 0) {
            m = fn_1_23B60(m, 0x620010);
        }
        nm = m;
        if (thisP->tile[i].rec != nm) {
            old = thisP->tile[i].rec;
            if (old != 0) {
                if (old != 0) {
                    fn_1_23FC4(old, -1);
                }
                OpDelete(old);
            }
            thisP->tile[i].rec = nm;
        }
    }
    m = OpNew(2);
    if (m != 0) {
        m = fn_1_23B60(m, 0x620001);
    }
    nm = m;
    if (thisP->floor.rec != nm) {
        old = thisP->floor.rec;
        if (old != 0) {
            if (old != 0) {
                fn_1_23FC4(old, -1);
            }
            OpDelete(old);
        }
        thisP->floor.rec = nm;
    }
    for (i = 0; i < 9; i++) {
        zero = (Vec){ 0.0f, 0.0f, 0.0f };
        fn_1_2400C(thisP->tile[i].rec, 1);
        fn_1_2412C(thisP->tile[i].rec, &zero);
    }
    fn_1_2400C(thisP->floor.rec, 1);
    for (i = 0; i < 9; i++) {
        ids[i] = M720_RecId2(thisP->tile[i].rec);
    }
    ids[9] = M720_RecId2(thisP->floor.rec);
    MgActorColMapInit(ids, 10, 0x28);
    for (i = 0; i < 10; i++) {
        MgActorColMapMaskSet(i, 1 << i);
    }
    return thisP;
}

/* ===== Job r1p5: spawner ctor ===== */
M720SPAWN *fn_1_504C(M720SPAWN *thisP, void *owner, s32 level);

/* Spawner ctor: base part (data_310), countdown, level, listeners for events 1 and 3, initial state. */
M720SPAWN *fn_1_504C(M720SPAWN *thisP, void *owner, s32 level)
{
    M720_BD_DECL(1)
    M720_BD_DECL(2)

    thisP->vtbl = lbl_1_data_310;
    thisP->owner = owner;
    thisP->vtbl = lbl_1_data_2B4;
    thisP->timer = 0;
    thisP->level = level;
    thisP->last = -1;
    fn_1_1F1C0(&thisP->lsn, 0);
    M720_BIND_N(1, fn_1_577C, &thisP->lsn, lbl_1_data_278, 1)
    M720_BIND_N(2, fn_1_577C, &thisP->lsn, lbl_1_data_284, 3)
    thisP->cb = *(M720PTMF *)lbl_1_data_290;
    return thisP;
}

/* ===== Job r1p6: char model motion helper, event hub dispatch, camera look, hook trampoline, heap sort ===== */

typedef struct M720Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M720LOOK;

/* Camera look record plus its three flag bits. */
typedef struct M720LookEx_s {
    /* 0x00 */ M720LOOK look;
    /* 0x24 */ u8 f0 : 1;
    /* 0x24 */ u8 f1 : 1;
    /* 0x24 */ u8 f2 : 1;
} M720LOOKEX;

/* Hook model object: model record, then a vtable at +4 (slot 3 = draw). */
typedef struct M720Hook_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ struct M720HookVtbl_s *vtbl;
} M720HOOK;

typedef struct M720HookVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*draw)(M720HOOK *hook, Mtx *mtx);
} M720HOOKVTBL;

/* Switch the char model to the motion (data number key), shifting over a b / a frames, unless it is already playing. */
void fn_1_18E28(M720CHAR *c, u32 key, f32 a, f32 b, s32 flags)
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
    mot = fn_1_191A8(c, key);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
}

/* Camera look record init: up = +Y, pos = (0, 0, 5000), target = 0. */
void fn_1_164E4(void *p)
{
#define LK ((M720LOOK *)p)
    LK->up.x = 0.0f;
    LK->up.y = 1.0f;
    LK->up.z = 0.0f;
    LK->pos.x = 0.0f;
    LK->pos.y = 0.0f;
    LK->pos.z = 5000.0f;
    LK->target.x = 0.0f;
    LK->target.y = 0.0f;
    LK->target.z = 0.0f;
#undef LK
}

void *fn_1_19ADC(void *p)
{
#define P ((M720LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_164E4(p);
    return p;
#undef P
}

/* Hook model draw callback: calls vtable slot 3 of the hook object stored in hookData. */
void fn_1_224EC(HU3D_MODEL *model, Mtx *mtx)
{
    void *h = model->hookData;

    ((void (*)(void *, Mtx *))(*(void ***)((u8 *)h + 4))[3])(h, mtx);
}

M720HOOK *fn_1_22424(M720HOOK *thisP)
{
    fn_1_23C44((M720MODELREC *)thisP, fn_1_224EC);
    thisP->vtbl = (M720HOOKVTBL *)lbl_1_data_16A8;
    fn_1_2454C((M720MODELREC *)thisP, thisP);
    return thisP;
}

#pragma dont_inline on
void fn_1_1F090(M720QENT *first, s32 len, s32 hole, M720QENT *val, u8 *cmp);
void fn_1_1EDE4(M720QENT *first, M720QENT *last, u8 *cmp);
void fn_1_1EAC0(M720PQ *qv);
void fn_1_1A4D8(M720EVHUB *hub, M720EVMSG *msg);
f32 fn_1_1DF34(f32 frames);

/* Frames to seconds. */
f32 fn_1_1DF34(f32 frames)
{
    return 0.016666666666666666 * frames;
}

/* Fire an event now: call every functor registered for its key (the hub's delayed queue pops through here). */
void fn_1_1A4D8(M720EVHUB *hub, M720EVMSG *msg)
{
    EV_FIRE(hub, msg)
}

/* Heap sift down: place val at the hole, moving the earlier-due child up (greater<>). */
#pragma dont_inline off
void fn_1_1F090(M720QENT *first, s32 len, s32 hole, M720QENT *val, u8 *cmp)
{
    M720QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M720QENT *cp;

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

/* pop_heap: move the top to the end and sift the old last element down. */
#pragma dont_inline on
void fn_1_1EDE4(M720QENT *first, M720QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M720QENT t2;
    M720QENT t1;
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
            fn_1_1F090(first, n, 0, &t2, pc);
        }
    }
}

/* Event queue pop. */
void fn_1_1EAC0(M720PQ *qv)
{
#define Q qv
    u8 c = Q->cmp;
    u8 *pc = &c;
    M720QENT **pd = &Q->data;
    M720QENT *last = *pd + Q->count;
    M720QENT **pd2 = &Q->data;
    M720QENT *first = *pd2;
    M720QENT **pd3;
    M720QENT *e;

    fn_1_1EDE4(first, last, pc);
    pd3 = &Q->data;
    e = *pd3 + --Q->count;
#undef Q
}

/* Per frame event pump: advance the hub clock and fire every queued event that is due. */
void fn_1_1A408(void)
{
    M720EVHUB *tmp = lbl_1_bss_88;
    M720EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M720PQ *q;

        t = fn_1_1DF34((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            M720QENT **dp = &q->data;
            M720QENT *e1 = *dp;
            M720QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1A4D8(hub, (M720EVMSG *)e);
            fn_1_1EAC0(q);
        }
    }
}

/* Collects the engine objects of one type into out (a vector of object pointers). */
void fn_1_20ADC(s32 key, M720INTVEC *out)
{
    M720REG *tmp = (M720REG *)lbl_1_bss_18;
    M720REG *tmp2 = tmp;
    M720REG *reg = tmp2;
    SPRNODE *found;
    SPRNODE *end;
    M720LNODE *head;
    M720LNODE *it;

    out->count = 0;
    fn_1_20D88(&found, &reg->types, &key);
    end = (SPRNODE *)&reg->types.root;
    if (found == end) {
        head = NULL;
    } else {
        head = (M720LNODE *)found->pair.val;
    }
    if (head != 0) {
        it = head->prev; /* +0: creation order */
        while (it != head) {
            fn_1_64F8(out, out->data + out->count, 1, (s32 *)&it);
            it = it->prev;
        }
    }
}

/* Calls fn_1_14F0C (ptmf call) on every object list of the registry, bound to the registry itself. */
void fn_1_2059C(void)
{
    M720REG *tmp = (M720REG *)lbl_1_bss_18;
    M720REG *tmp2 = tmp;
    M720REG *reg = tmp2;
    M720BOUND b;
    SPRNODE *it;
    SPRNODE *end;

    b.mfn = *(M720PTMF *)lbl_1_data_1640;
    b.obj = reg;
    it = reg->types.begin;
    end = (SPRNODE *)&reg->types.root;
    while (it != end) {
        register void *o = b.obj;
        register SPRPAIR *pp = &it->pair;
        register M720PTMF *mp = &b.mfn;

        asm {
            mr r3, o
            mr r4, pp
            mr r12, mp
            bl fn_1_14F0C
            nop
        }
        fn_1_1B2D4(&it);
    }
}

/* ===== Job r1p6: listener registration, small destructors, player motion setup, grid object ===== */
#pragma dont_inline on

/* The four registration helpers below are fn_1_351C with a different functor vtable. */
void fn_1_24EC(M720LISTENERS *volatile thisP, M720BOUND *b, s32 volatile key)
{
    M720FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M720FUNCTOR *g = f;
        M720FUNCTOR *h;

        g->vtbl = lbl_1_data_160;
        g->vtbl = lbl_1_data_150;
        g->bound.mfn = b->mfn;
        g->bound.obj = b->obj;
        h = g;
        f = h;
    }
    fn_1_1F394(thisP, f, key);
}

void fn_1_A4D4(M720LISTENERS *volatile thisP, M720BOUND *b, s32 volatile key)
{
    M720FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M720FUNCTOR *g = f;
        M720FUNCTOR *h;

        g->vtbl = lbl_1_data_160;
        g->vtbl = lbl_1_data_518;
        g->bound.mfn = b->mfn;
        g->bound.obj = b->obj;
        h = g;
        f = h;
    }
    fn_1_1F394(thisP, f, key);
}

void fn_1_AD14(M720LISTENERS *volatile thisP, M720BOUND *b, s32 volatile key)
{
    M720FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M720FUNCTOR *g = f;
        M720FUNCTOR *h;

        g->vtbl = lbl_1_data_160;
        g->vtbl = lbl_1_data_594;
        g->bound.mfn = b->mfn;
        g->bound.obj = b->obj;
        h = g;
        f = h;
    }
    fn_1_1F394(thisP, f, key);
}

void fn_1_CA74(M720LISTENERS *volatile thisP, M720BOUND *b, s32 volatile key)
{
    M720FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M720FUNCTOR *g = f;
        M720FUNCTOR *h;

        g->vtbl = lbl_1_data_160;
        g->vtbl = lbl_1_data_614;
        g->bound.mfn = b->mfn;
        g->bound.obj = b->obj;
        h = g;
        f = h;
    }
    fn_1_1F394(thisP, f, key);
}

/* Always 0 (the original tests a field of the second argument first). */
s32 fn_1_A4C(s32 a0, void *a1)
{
    if (*(s32 *)((u8 *)a1 + 8) != 0) {
        return 0;
    }
    return 0;
}

void fn_1_C8A8(s32 *a0, s32 a1);
void fn_1_C8A0(s32 *a0, s32 a1);

void fn_1_C7C4(s32 *volatile p)
{
    fn_1_C8A8(p, 0);
}

void fn_1_C874(s32 *volatile p)
{
    fn_1_C8A0(p, 0);
}

/* Holder of one model record: deletes the record. */
typedef struct M720MdlHolder_s {
    /* 0x0 */ M720MODELREC *rec;
} M720MDLHOLDER;

M720MDLHOLDER *fn_1_C750(M720MDLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        M720MODELREC *r = thisP->rec;

        if (r != 0) {
            fn_1_25890(r, 0);
            OpDelete(r);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Holder of a bare (2 byte) model record. */
M720MDLHOLDER *fn_1_C7F0(M720MDLHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        M720MODELREC *r = thisP->rec;

        if (r != 0) {
            if (r != 0) {
                if (r != 0) {
                    fn_1_23FC4(r, -1);
                }
            }
            OpDelete(r);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Motion list of the player's character model (7 motions), then the character motion data is closed. */
#pragma dont_inline off
static void M720_AddMot(M720PLAYEROBJ *thisP, u32 dataNum)
{
    s16 mot = CharMotionCreate(thisP->charModel, dataNum);
    s16 **pd = &thisP->motions.data;
    s16 *end = *pd + thisP->motions.count;

    fn_1_1FD8(&thisP->motions, end, 1, &mot);
}

void fn_1_BA0(M720PLAYEROBJ *thisP)
{
    thisP->motions.count = 0;
    M720_AddMot(thisP, 0xB00000);
    M720_AddMot(thisP, 0xB00001);
    M720_AddMot(thisP, 0xB00018);
    M720_AddMot(thisP, 0xB00013);
    M720_AddMot(thisP, 0xB00021);
    M720_AddMot(thisP, 0xB0001F);
    M720_AddMot(thisP, 0xAA0031);
    CharMotionDataClose(thisP->charModel);
}
#pragma dont_inline on

/* Backdrop grid object (type 4): hook model plus an 18x18 grid of positions. */
typedef struct M720GridObj_s {
    /* 0x000 */ M720OBJ base;
    /* 0x00C */ s32 type;
    /* 0x010 */ M720HOOK hook;
    /* 0x018 */ ANIMDATA *anim;
    /* 0x01C */ Vec a;
    /* 0x028 */ Vec b;
    /* 0x034 */ Vec dir; /* travel direction */
    /* 0x040 */ Vec grid[18][18];
    /* 0xF70 */ f32 scaleX;
    /* 0xF74 */ f32 scaleY;
    /* 0xF78 */ f32 scaleZ;
    /* 0xF7C */ u8 ready;
    /* 0xF80 */ s32 timer;
    /* 0xF84 */ f32 fF84;
    /* 0xF88 */ f32 fF88;
    /* 0xF8C */ f32 fF8C;
    /* 0xF90 */ s32 kind;
    /* 0xF94 */ f32 fF94;
    /* 0xF98 */ f32 fF98;
    /* 0xF9C */ s32 snd; /* sound effect handle */
} M720GRIDOBJ;

extern s32 lbl_1_rodata_A28[12];

/* Fills the grid with positions spread over the (scaled) image size. */
void fn_1_D408(M720GRIDOBJ *thisP)
{
    Vec *v = &thisP->grid[0][0];
    s32 j;
    s32 i;

    for (j = 0; j < 18; j++) {
        for (i = 0; i < 18;) {
            v->x = thisP->scaleX * (209.99998f * (0.0625f * i - 0.5f));
            v->y = 1.0f;
            v->z = thisP->scaleZ * (209.99998f * (0.0625f * j - 0.5f));
            i++;
            v++;
        }
    }
}

M720GRIDOBJ *fn_1_CC94(M720GRIDOBJ *thisP, s32 volatile arg)
{
    M720GRIDOBJ *self = thisP;

    fn_1_1FE90(self, 4);
    fn_1_22424(&self->hook);
    self->base.vtbl = (M720VOBJVTBL *)lbl_1_data_444;
    ((void **)self)[5] = lbl_1_data_444 + 0x10;
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_638;
    ((void **)thisP)[5] = lbl_1_data_638 + 0x10;
    thisP->ready = 0;
    thisP->timer = (s32)(30.0f + (f32)fn_1_28704(6));
    thisP->fF84 = 8.333333f;
    thisP->fF88 = 0.0f;
    thisP->fF8C = 0.0f;
    thisP->kind = 9;
    thisP->fF94 = 0.0f;
    thisP->fF98 = 0.0f;
    thisP->anim = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_A28[arg], 0x10000000, 2));
    HuSprAnimLock(thisP->anim);
    thisP->a.x = 0.0f;
    thisP->a.y = 0.0f;
    thisP->a.z = 0.0f;
    thisP->b.x = 0.0f;
    thisP->b.y = 0.0f;
    thisP->b.z = 0.0f;
    thisP->scaleX = 2.0f * (0.00390625f * (f32)thisP->anim->bmp->sizeX);
    thisP->scaleY = 0.0f;
    thisP->scaleZ = 2.0f * ((f32)thisP->anim->bmp->sizeY * 0.00390625f);
    fn_1_243A0((M720MODELREC *)&thisP->hook, 4);
    fn_1_D408(thisP);
    return thisP;
}

/* ===== Job r1p6: HAND player (slot 0) and player creation ===== */

/* Object built for player slot 0 (0x7C bytes): char model with a pad or COM controller. */
typedef struct M720CharAct_s {
    /* 0x00 */ M720OBJ base;
    /* 0x0C */ s32 type;
    /* 0x10 */ M720CHAROBJ chObj;
    /* 0x28 */ s32 slot;
    /* 0x2C */ s32 index;
    /* 0x30 */ s32 modelId;
    /* 0x34 */ s32 charNo;
    /* 0x38 */ u32 mot;
    /* 0x3C */ Vec pos;
    /* 0x48 */ f32 rotY;
    /* 0x4C */ u8 f4C;
    /* 0x50 */ s32 f50;
    /* 0x54 */ s32 isCom;
    /* 0x58 */ u8 f58;
    /* 0x5C */ M720VOBJ *ctrl;
    /* 0x60 */ M720LISTENERS lsnA;
    /* 0x68 */ M720LISTENERS lsnB;
    /* 0x70 */ M720PTMF cb;
} M720CHARACT;

void fn_1_FDE8(s32 *out);
void fn_1_E334(M720CHARACT *thisP, u32 mot, u8 loop, f32 time);
M720CHARACT *fn_1_DCB8(M720CHARACT *thisP, s32 idx, s32 slot);

/* Switch to the motion unless it is already the current one. */
void fn_1_E334(M720CHARACT *thisP, u32 mot, u8 loop, f32 time)
{
    if (thisP->mot != mot) {
        s32 flags;

        if (loop != 0) {
            flags = 0x40000001;
        } else {
            flags = 0;
        }
        fn_1_18E28(&thisP->chObj.ch, mot, time, 0.0f, flags);
        thisP->mot = mot;
    }
}

extern Vec lbl_1_rodata_A0[4];

/* Player object (slots 1..3): marioparty player actor (MgPlayerCreate), char model, the hit-grid sub object, a pad
 * (human) or COM controller, and 5 event listeners (+0x6C: 4, +0x74: 1). Rodata_A0 holds the start positions. */
M720PLAYEROBJ *fn_1_C8(M720PLAYEROBJ *thisP, s32 idx, s32 slot)
{
    M720_BD_DECL(1)
    M720_BD_DECL(2)
    M720_BD_DECL(3)
    M720_BD_DECL(4)
    M720_BD_DECL(5)
    MGACTOR_PARAM param;
    M720S16VEC *v1;
    M720S16VEC *v2;
    M720VOBJ *ctl;
    M720CTRL *nc1;
    M720CTRL *nc2;
    M720CTRL *newCtl;
    M720GRIDOBJ *g;
    M720GRIDOBJ *g2;
    Vec *start;

    fn_1_1FE90(thisP, 3);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_E8;
    thisP->alive = 1;
    thisP->out = 0;
    thisP->unk38 = 30;
    thisP->f3C = 6.6666665f;
    thisP->plIdx = slot;
    thisP->idx = idx;
    thisP->unk50 = 0;
    thisP->unk54 = 0;
    thisP->motCur = -1;
    thisP->cell = 0;
    thisP->sub = 0;
    thisP->ctrl = 0;
    fn_1_1F1C0(&thisP->lsnA, 0);
    fn_1_1F1C0(&thisP->lsnB, 1);
    v1 = &thisP->motions;
    v2 = v1;
    v2->cap = 0;
    v2->count = 0;
    v2->data = 0;
    M720_BIND_N(1, fn_1_24EC, &thisP->lsnA, lbl_1_data_0, 0)
    M720_BIND_N(2, fn_1_24EC, &thisP->lsnA, lbl_1_data_C, 1)
    M720_BIND_N(3, fn_1_24EC, &thisP->lsnA, lbl_1_data_18, 3)
    M720_BIND_N(4, fn_1_24EC, &thisP->lsnA, lbl_1_data_24, 4)
    M720_BIND_N(5, fn_1_24EC, &thisP->lsnB, lbl_1_data_30, 1)
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    start = &lbl_1_rodata_A0[thisP->idx];
    thisP->pos.x = start->x;
    thisP->pos.y = start->y;
    thisP->pos.z = start->z;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    *(f32 *)((u8 *)thisP + 0x28) = 0.0f;
    thisP->rotY = 0.0f;
    *(f32 *)((u8 *)thisP + 0x30) = 0.0f;
    if ((s32)fn_1_286DC() % 2 == 0) {
        thisP->dir40 = 1;
    } else {
        thisP->dir40 = -1;
    }
    if (GwPlayerConf[slot].iscom != 0) {
        nc1 = OpNew(0x94);
        if (nc1 != 0) {
            nc1 = (M720CTRL *)fn_1_3E68((M720COM *)nc1, (M720PLAYERREF *)thisP, GwPlayerConf[slot].dif);
        }
        ctl = (M720VOBJ *)nc1;
    } else {
        nc2 = OpNew(0x48);
        if (nc2 != 0) {
            nc2 = fn_1_3B68(nc2, (M720PLAYERREF *)thisP);
        }
        ctl = (M720VOBJ *)nc2;
    }
    newCtl = (M720CTRL *)ctl;
    if (thisP->ctrl != newCtl) {
        M720VOBJ *old = (M720VOBJ *)thisP->ctrl;

        if (old != 0) {
            old = old->vtbl->dtor(old, 1);
        }
        thisP->ctrl = newCtl;
    }
    param.height = 150.0f;
    param.radius = 60.000004f;
    param.param = idx;
    param.type = 0;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_A4C;
    param.attr = 0;
    param.correctHookParam = 0;
    param.correctHook = 0;
    thisP->player = MgPlayerCreate(slot, &param, 2, 1, 0x23, 0);
    thisP->model = thisP->player->actor->mdlId;
    thisP->charModel = thisP->player->charNo;
    Hu3DModelShadowSet(thisP->model);
    CharEffectLayerSet(4);
    Hu3DModelLayerSet(thisP->model, 4);
    fn_1_BA0(thisP);
    Hu3DModelPosSetV(thisP->model, &thisP->pos);
    MgActorPosSet(thisP->player->actor, &thisP->pos);
    MgPlayerVibrateCreate(thisP->player);
    g = OpNew(0xFA0);
    if (g != 0) {
        g = fn_1_CC94(g, thisP->charModel);
    }
    g2 = g;
    if ((M720GRIDOBJ *)thisP->sub != g2) {
        M720OBJ *old = thisP->sub ? &thisP->sub->base : 0;

        if (old != 0) {
            old = (M720OBJ *)old->vtbl->dtor((M720VOBJ *)old, 1);
        }
        thisP->sub = (M720SUB *)g2;
    }
    MgPlayerAttrSet(thisP->player, 1);
    M720_SET_CB(thisP->cb, lbl_1_data_3C);
    return thisP;
}

/* Creates the four player objects in group order: the first one is the CHARACT type, the rest are the full player objects. */
void fn_1_6240(void *world)
{
    s32 order[4];
    s32 i;

    fn_1_FDE8(order);
    for (i = 0; i < 4; i++) {
        if (i == 0) {
            void *o = OpNew(0x7C);

            if (o != 0) {
                o = fn_1_DCB8(o, i, order[i]);
            }
        } else {
            void *o = OpNew(0x94);

            if (o != 0) {
                o = fn_1_C8(o, i, order[i]);
            }
        }
    }
}

/* Player slot 0 object: char model, listeners for the 5 game events, and a pad (human) or spawner (COM) controller. */
M720CHARACT *fn_1_DCB8(M720CHARACT *thisP, s32 idx, s32 slot)
{
    static const u32 keys[5] = { 0xB00000, 0xB00001, 0xAA007B, 0xB0001F, 0xAA0031 };
    M720_BD_DECL(1)
    M720_BD_DECL(2)
    M720_BD_DECL(3)
    M720_BD_DECL(4)
    M720_BD_DECL(5)
    M720VOBJ *ctl;
    M720VOBJ *nc1;
    M720VOBJ *nc2;
    M720VOBJ *newCtl;
    M720CHAR *m;
    M720CHAR *m2;

    fn_1_1FE90(thisP, 2);
    fn_1_276FC(&thisP->chObj, slot, 3);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_6F4;
    thisP->slot = slot;
    thisP->index = idx;
    thisP->mot = -1;
    thisP->f4C = 0;
    thisP->f50 = 6;
    thisP->isCom = 0;
    thisP->f58 = 0;
    thisP->ctrl = 0;
    fn_1_1F1C0(&thisP->lsnA, 0);
    fn_1_1F1C0(&thisP->lsnB, 1);
    M720_BIND_N(1, fn_1_EFB4, &thisP->lsnA, lbl_1_data_660, 0)
    M720_BIND_N(2, fn_1_EFB4, &thisP->lsnA, lbl_1_data_66C, 1)
    M720_BIND_N(3, fn_1_EFB4, &thisP->lsnA, lbl_1_data_678, 3)
    M720_BIND_N(4, fn_1_EFB4, &thisP->lsnA, lbl_1_data_684, 4)
    M720_BIND_N(5, fn_1_EFB4, &thisP->lsnB, lbl_1_data_690, 0)
    fn_1_18CA0(&thisP->chObj.ch, (u32 *)keys, 5);
    if (GwPlayerConf[slot].iscom != 0) {
        thisP->isCom = 1;
        nc1 = OpNew(0x40);
        if (nc1 != 0) {
            nc1 = (M720VOBJ *)fn_1_504C((M720SPAWN *)nc1, thisP, GwPlayerConf[slot].dif);
        }
        ctl = nc1;
    } else {
        nc2 = OpNew(0x24);
        if (nc2 != 0) {
            nc2 = fn_1_38B0(nc2, (s32)thisP);
        }
        ctl = nc2;
    }
    newCtl = ctl;
    if (thisP->ctrl != newCtl) {
        M720VOBJ *old = thisP->ctrl;

        if (old != 0) {
            old = old->vtbl->dtor(old, 1);
        }
        thisP->ctrl = newCtl;
    }
    thisP->charNo = fn_1_2782C(&thisP->chObj.slot);
    m = thisP ? &thisP->chObj.ch : 0;
    m2 = m;
    {
        s16 t1 = m2->model;
        s16 t2 = t1;

        thisP->modelId = t2;
    }
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->pos.x = 900.0f;
    thisP->pos.y = 100.0f;
    thisP->pos.z = 0.0f;
    thisP->rotY = -90.0f;
    fn_1_2412C((M720MODELREC *)&thisP->chObj.ch, &thisP->pos);
    fn_1_2424C((M720MODELREC *)&thisP->chObj.ch, thisP->rotY);
    Hu3DModelShadowSet(thisP->modelId);
    fn_1_243A0((M720MODELREC *)&thisP->chObj.ch, 4);
    M720_SET_CB(thisP->cb, lbl_1_data_69C);
    fn_1_E334(thisP, 0xB00000, 1, 8.0f);
    return thisP;
}

/* ===== Job r1p6: scene setup and per-frame update (shell vtable slots 3 and 4) ===== */
extern s32 ThreadResume(void *thread, s32 arg);

struct M720CamObj_s *fn_1_9D18(struct M720CamObj_s *thisP);
void *fn_1_73B0(M720STAGE *thisP);
struct M720MicObj_s *fn_1_A63C(struct M720MicObj_s *thisP);
struct M720EffA_s *fn_1_B81C(struct M720EffA_s *thisP);
struct M720EffB_s *fn_1_C048(struct M720EffB_s *thisP);

/* Shell setup: backdrop and tiles, then every game object (players, hands, cell rows, effects). */
void fn_1_6BF0(void)
{
    M720WORLD *w1 = lbl_1_bss_20;
    M720WORLD *w2 = w1;
    M720WORLD *world = w2;
    void *o1;
    void *o2;
    void *o3;
    void *o4;
    void *o5;
    void *o6;

    fn_1_5F64(world);
    fn_1_62FC(world);
    o1 = OpNew(0x38);
    if (o1 != 0) {
        o1 = fn_1_AE10(o1);
    }
    fn_1_63EC(world);
    fn_1_63F0(world);
    fn_1_6240(world);
    o2 = OpNew(0xF0);
    if (o2 != 0) {
        o2 = fn_1_9D18(o2);
    }
    o3 = OpNew(0x150);
    if (o3 != 0) {
        o3 = fn_1_73B0(o3);
    }
    o4 = OpNew(0x38);
    if (o4 != 0) {
        o4 = fn_1_A63C(o4);
    }
    o5 = OpNew(0x3C);
    if (o5 != 0) {
        o5 = fn_1_B81C(o5);
    }
    o6 = OpNew(0x2C);
    if (o6 != 0) {
        o6 = fn_1_C048(o6);
    }
}

/* Shell update: run the game thread one step, pump events and the registry, then the actor manager. */
void fn_1_6D18(M720GAME *volatile thisP)
{
    ThreadResume(&thisP->thread, 0);
    fn_1_1A408();
    fn_1_2059C();
    MgActorExec();
}

/* ===== Job r1p6: stage object (type 9): snapshot of players, hand object and tiles ===== */

/* Copies per-player data of the 3 type 3 player objects and keeps the object list. */
void fn_1_7984(M720STAGE *thisP)
{
    M720INTVEC v;
    M720INTVEC *pv = &v;
    s32 i;

    pv->unk0 = 0;
    pv->count = 0;
    pv->data = 0;
    fn_1_20ADC(3, &v);
    for (i = 0; i < 3; i++) {
        M720PLAYEROBJ **pp = (M720PLAYEROBJ **)v.data + i;
        M720PLAYEROBJ **pp2 = pp;
        M720PLAYEROBJ *volatile cur = *pp2;
        M720PLAYEROBJ *pa;
        M720PLAYEROBJ *pb;
        M720PLAYEROBJ *pc;
        M720PLAYEROBJ *pd4;
        s32 st1;
        s32 st2;
        Vec pv3;
        volatile u8 b34;
        volatile u8 b35a;
        volatile u8 b35b;
        s32 **pd;
        s32 *volatile pos;

        pa = cur;
        st1 = pa->idx;
        st2 = st1;
        thisP->plRank[i] = st2;
        pb = cur;
        pv3 = pb->pos;
        thisP->plPos[i].x = pv3.x;
        *(f32 *)((u8 *)&thisP->plPos[i] + 4) = pv3.y;
        *(f32 *)((u8 *)&thisP->plPos[i] + 8) = pv3.z;
        pc = cur;
        b34 = pc->alive;
        thisP->plAlive[i] = b34;
        pd4 = cur;
        b35a = pd4->out;
        b35b = b35a;
        thisP->plOut[i] = b35b;
        pd = (s32 **)&thisP->players.data;
        pos = *pd + thisP->players.count;
        fn_1_64F8(&thisP->players, pos, 1, (s32 *)&cur);
    }
    if (v.data != 0) {
        OpDelete(v.data);
    }
}

/* Copies the data of the type 2 (hand) object. */
void fn_1_7C14(M720STAGE *thisP)
{
    M720INTVEC v;
    M720INTVEC *a;
    M720INTVEC *pv;
    M720CHARACT **d1;
    M720CHARACT **d2;
    M720CHARACT *volatile cur;
    M720CHARACT *pa;
    M720CHARACT *pb;
    M720CHARACT *pc;
    M720CHARACT *pd4;
    u8 x1;
    u8 x2;
    s32 y1;
    s32 y2;
    volatile s32 t1;
    volatile s32 t2;
    volatile u8 b1;
    volatile u8 b2;
    s32 **pd;
    s32 *volatile pos;

    a = &v;
    pv = a;
    pv->unk0 = 0;
    pv->count = 0;
    pv->data = 0;
    fn_1_20ADC(2, &v);
    d1 = (M720CHARACT **)v.data;
    d2 = d1;
    cur = *d2;
    pa = cur;
    x1 = (pa->isCom != 0);
    x2 = x1;
    thisP->handCom = x2;
    pb = cur;
    y1 = pb->slot;
    y2 = y1;
    thisP->handSlot = y2;
    pc = cur;
    t1 = pc->charNo;
    t2 = t1;
    thisP->handChar = t2;
    pd4 = cur;
    b1 = pd4->f58;
    b2 = b1;
    thisP->handF50 = b2;
    pd = (s32 **)&thisP->hands.data;
    pos = *pd + thisP->hands.count;
    fn_1_64F8(&thisP->hands, pos, 1, (s32 *)&cur);
    if (v.data != 0) {
        OpDelete(v.data);
    }
}

/* Copies the data of the 9 tile entities (type 5). */
void fn_1_7D2C(M720STAGE *thisP)
{
    M720INTVEC v;
    M720INTVEC *pv = &v;
    s32 i;

    pv->unk0 = 0;
    pv->count = 0;
    pv->data = 0;
    fn_1_20ADC(5, &v);
    for (i = 0; i < 9; i++) {
        M720OBJ **pp = (M720OBJ **)v.data + i;
        M720OBJ **pp2 = pp;
        M720OBJ *o = *pp2;
        M720ENTITY *pa;
        M720ENTITY *pb;
        M720ENTITY *pc;
        M720ENTITY *pd4;
        M720ENTITY *volatile cur;
        Vec pv3;
        s32 f1;
        s32 f2;
        volatile s32 t1;
        volatile s32 t2;
        volatile s32 t3;
        volatile s32 t4;
        s32 **pd;
        s32 *volatile pos;

        if (o != 0) {
            o = (M720OBJ *)((u8 *)o - 0x10);
        }
        cur = (M720ENTITY *)o;
        pa = cur;
        pv3 = pa->pos;
        thisP->cell[i].x = pv3.x;
        *(f32 *)((u8 *)&thisP->cell[i] + 4) = pv3.y;
        *(f32 *)((u8 *)&thisP->cell[i] + 8) = pv3.z;
        pb = cur;
        f1 = pb->unk4C;
        f2 = f1;
        thisP->cellF4C[i] = f2;
        pc = cur;
        t1 = pc->state;
        t2 = t1;
        thisP->state[i] = t2;
        pd4 = cur;
        t3 = pd4->frame;
        t4 = t3;
        thisP->timer[i] = t4;
        pd = (s32 **)&thisP->tiles.data;
        pos = *pd + thisP->tiles.count;
        fn_1_64F8(&thisP->tiles, pos, 1, (s32 *)&cur);
    }
    if (v.data != 0) {
        OpDelete(v.data);
    }
}

/* Stage object ctor: registers itself as the stage singleton and snapshots the players, hand object and tiles. */
void *fn_1_73B0(M720STAGE *thisP)
{
    M720INTVEC *a;
    M720INTVEC *b;
    M720INTVEC *c;

    fn_1_1FE90(thisP, 9);
    {
        u8 *q = (u8 *)thisP + 0x10;

        if (q != 0) {
            q -= 0x10;
        }
        lbl_1_bss_14 = (M720STAGE *)q;
    }
    ((M720OBJ *)thisP)->vtbl = (M720VOBJVTBL *)lbl_1_data_3B8;
    a = &thisP->players;
    {
        M720INTVEC *p = a;

        p->unk0 = 0;
        p->count = 0;
        p->data = 0;
    }
    b = &thisP->hands;
    {
        M720INTVEC *p = b;

        p->unk0 = 0;
        p->count = 0;
        p->data = 0;
    }
    c = &thisP->tiles;
    {
        M720INTVEC *p = c;

        p->unk0 = 0;
        p->count = 0;
        p->data = 0;
    }
    fn_1_7984(thisP);
    fn_1_7C14(thisP);
    fn_1_7D2C(thisP);
    return thisP;
}

/* ===== Job r1p6: camera object (type 9) ===== */

/* Camera view: current pose, the pose it returns to, and a flag. */
typedef struct M720CamView_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
    /* 0x24 */ Vec savedPos;
    /* 0x30 */ Vec savedTarget;
    /* 0x3C */ Vec extra;
    /* 0x48 */ f32 extra2;
} M720CAMVIEW;

/* Camera object (0xF0 bytes, singleton bss_10): drives camera 1 (the 3D view) and keeps a backup of its view. */
typedef struct M720CamObj_s {
    /* 0x00 */ M720OBJ base;
    /* 0x0C */ s32 type;
    /* 0x10 */ M720CAMVIEW view;
    /* 0x5C */ u8 viewFlag;
    /* 0x60 */ M720CAMVIEW backup;
    /* 0xAC */ u8 backupFlag;
    /* 0xB0 */ M720LOOKEX look;
    /* 0xD8 */ f32 fD8;
    /* 0xDC */ M720PTMF cb;
    /* 0xE8 */ M720LISTENERS lis;
} M720CAMOBJ;

struct M720CamObj_s *fn_1_9D18(struct M720CamObj_s *thisP)
{
    M720WORLD *w1;
    M720WORLD *w2;
    M720WORLD *w3;
    M720MODELREC **pp;
    M720MODELREC *rec1;
    M720MODELREC *rec;
    M720CAMVIEW *v;
    s16 id1;
    s16 id2;

    lbl_1_bss_10 = (struct M720PlayerObj_s *)thisP;
    fn_1_1FE90(thisP, 9);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_4E8;
    fn_1_19ADC(&thisP->look);
    fn_1_1F1C0(&thisP->lis, 1);
    thisP->fD8 = 0.0f;
    M720_BIND_G(fn_1_A4D4, &thisP->lis, lbl_1_data_4B8, 1)
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 0x280, 0x1E0);
    w1 = lbl_1_bss_20;
    w2 = w1;
    w3 = w2;
    pp = (M720MODELREC **)fn_1_8208((M720INTVEC *)&w3->things, 0);
    rec1 = *pp;
    rec = rec1;
    Hu3DCameraCreate(1);
    id1 = (s16)(s32)rec->model;
    Hu3DModelCameraInfoSet(id1, 1);
    v = &thisP->view;
    Hu3DCameraPosGet(1, &v->pos, &v->up, &v->target);
    v->savedPos.x = v->pos.x;
    v->savedPos.y = v->pos.y;
    v->savedPos.z = v->pos.z;
    v->savedTarget.x = v->target.x;
    v->savedTarget.y = v->target.y;
    v->savedTarget.z = v->target.z;
    thisP->viewFlag = 0;
    thisP->backup = thisP->view;
    thisP->backupFlag = thisP->viewFlag;
    fn_1_164E4(&thisP->look);
    id2 = rec->model;
    Hu3DCameraMotionOff(id2);
    M720_SET_CB(thisP->cb, lbl_1_data_4C4);
    return thisP;
}

/* ===== Job r1p6: microphone object, effect model arrays ===== */

/* Microphone object (type 7, singleton bss_4C): loads the voice words context and shows the pad window for the hand slot. */
typedef struct M720MicObj_s {
    /* 0x00 */ M720OBJ base;
    /* 0x0C */ s32 type;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ s32 padNo;
    /* 0x18 */ M720LISTENERS lis;
    /* 0x20 */ M720PTMF cb;
    /* 0x2C */ M720S16VEC ctxs; /* mic context ids */
} M720MICOBJ;

struct M720MicObj_s;
struct M720MicObj_s *fn_1_A63C(struct M720MicObj_s *thisP);

struct M720MicObj_s *fn_1_A63C(struct M720MicObj_s *thisP)
{
    M720_BD_DECL(1)
    M720_BD_DECL(2)
    M720S16VEC *v1;
    M720S16VEC *v2;
    M720STAGE *m1;
    M720STAGE *m2;
    M720STAGE *m3;
    s32 slot;
    s16 mc;
    s16 ctx;
    s16 **pd;
    s16 *volatile pos;

    lbl_1_bss_4C = thisP;
    fn_1_1FE90(thisP, 7);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_54C;
    fn_1_1F1C0(&thisP->lis, 0);
    v1 = &thisP->ctxs;
    v2 = v1;
    v2->cap = 0;
    v2->count = 0;
    v2->data = 0;
    M720_BIND_N(1, fn_1_AD14, &thisP->lis, lbl_1_data_528, 1)
    M720_BIND_N(2, fn_1_AD14, &thisP->lis, lbl_1_data_534, 3)
    m1 = lbl_1_bss_14;
    m2 = m1;
    m3 = m2;
    slot = m3->handSlot;
    thisP->padNo = GwPlayerConf[slot].padNo;
    mc = HuMCInit(0);
    HuMCSelWinCreate(-10000.0f, -10002.0f);
    {
        char path[0x14] = "/mic/ctx/m720_words";

        ctx = HuMCContextCreate(path);
    }
    pd = &thisP->ctxs.data;
    pos = *pd + thisP->ctxs.count;
    fn_1_1FD8(&thisP->ctxs, pos, 1, &ctx);
    HuMCSessionSet(thisP->padNo);
    HuMCSelWinItemSet(0x2D0008, 5, thisP->padNo);
    M720_SET_CB(thisP->cb, lbl_1_data_540);
    return thisP;
}

/* Effect model holders (type 0 object, singleton bss_30): ten models of data 0x62000F. */
typedef struct M720EffA_s {
    /* 0x00 */ M720OBJ base;
    /* 0x0C */ s32 type;
    /* 0x10 */ s32 timer;
    /* 0x14 */ M720MDLHOLDER mdl[10];
} M720EFFA;

/* A model record (data 0x62000F) with an own position and a level. */
typedef struct M720EffModel_s {
    /* 0x00 */ M720MODELREC rec;
    /* 0x10 */ Vec pos;
    /* 0x1C */ u8 f1C;
    /* 0x1D */ u8 pad1D[3];
    /* 0x20 */ s32 f20;
} M720EFFMODEL;

extern void __construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);

struct M720EffA_s *fn_1_B81C(struct M720EffA_s *thisP);

struct M720EffA_s *fn_1_B81C(struct M720EffA_s *thisP)
{
    s32 i;

    lbl_1_bss_30 = thisP;
    fn_1_1FE90(thisP, 0);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_5E4;
    __construct_array(&thisP->mdl[0], fn_1_C7C4, fn_1_C750, 4, 10);
    for (i = 0; i < 10; i++) {
        M720EFFMODEL *m = OpNew(sizeof(M720EFFMODEL));
        M720EFFMODEL *nm;

        if (m != 0) {
            M720EFFMODEL *g = m;
            M720EFFMODEL *h;

            fn_1_25700(&g->rec, 0x62000F);
            g->f1C = 0;
            g->f20 = -1;
            g->pos.x = 0.0f;
            g->pos.y = 0.0f;
            g->pos.z = 0.0f;
            fn_1_2412C(&g->rec, &g->pos);
            fn_1_243A0(&g->rec, 2);
            fn_1_2400C(&g->rec, 0x40000003);
            h = g;
            m = h;
        }
        nm = m;
        if (thisP->mdl[i].rec != &nm->rec) {
            M720MODELREC *old = thisP->mdl[i].rec;

            if (old != 0) {
                fn_1_25890(old, 0);
                OpDelete(old);
            }
            thisP->mdl[i].rec = &nm->rec;
        }
    }
    thisP->timer = (s32)(6.0f + (f32)fn_1_28704(60));
    return thisP;
}

/* Spark effect (bare model record 0x620009 with ten float fields). */
typedef struct M720Spark_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ Vec pos;
    /* 0x10 */ Vec rot;
    /* 0x1C */ Vec scale;
    /* 0x28 */ f32 vy; /* vertical speed */
    /* 0x2C */ s32 delay; /* frames before it starts to fall */
    /* 0x30 */ u8 active;
} M720SPARK;

/* Spark holders (type 0 object, singleton bss_2C): five spark models and a listener for event 1. */
typedef struct M720EffB_s {
    /* 0x00 */ M720OBJ base;
    /* 0x0C */ s32 type;
    /* 0x10 */ M720MDLHOLDER spark[5];
    /* 0x24 */ M720LISTENERS lis;
} M720EFFB;

struct M720EffB_s *fn_1_C048(struct M720EffB_s *thisP);

struct M720EffB_s *fn_1_C048(struct M720EffB_s *thisP)
{
    M720_BD_DECL(1)
    s32 i;

    lbl_1_bss_2C = thisP;
    fn_1_1FE90(thisP, 0);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_5D4;
    __construct_array(&thisP->spark[0], fn_1_C874, fn_1_C7F0, 4, 5);
    fn_1_1F1C0(&thisP->lis, 1);
    M720_BIND_N(1, fn_1_CA74, &thisP->lis, lbl_1_data_5C8, 1)
    for (i = 0; i < 5; i++) {
        M720SPARK *m = OpNew(sizeof(M720SPARK));
        M720SPARK *nm;

        if (m != 0) {
            M720SPARK *g = m;
            s32 k;

            fn_1_23B60((M720MODELREC *)g, 0x620009);
            g->pos.x = 0.0f;
            g->pos.y = 0.0f;
            g->pos.z = 0.0f;
            g->rot.x = 0.0f;
            g->rot.y = 0.0f;
            g->rot.z = 0.0f;
            g->scale.x = 0.0f;
            g->scale.y = 0.0f;
            g->scale.z = 0.0f;
            g->vy = 0.0f;
            g->delay = 0;
            g->active = 0;
            fn_1_243A0((M720MODELREC *)g, 2);
            fn_1_2400C((M720MODELREC *)g, 1);
            m = g;
        }
        nm = m;
        if (thisP->spark[i].rec != (M720MODELREC *)nm) {
            M720MODELREC *old = thisP->spark[i].rec;

            if (old != 0) {
                if (old != 0) {
                    if (old != 0) {
                        fn_1_23FC4(old, -1);
                    }
                }
                OpDelete(old);
            }
            thisP->spark[i].rec = (M720MODELREC *)nm;
        }
    }
    return thisP;
}

/* Two model holders (singleton bss_28): records 0x62000D / 0x62000E, shown with full transparency. */
struct M720RecHolder_s *fn_1_F710(struct M720RecHolder_s *thisP);

struct M720RecHolder_s *fn_1_F710(struct M720RecHolder_s *thisP)
{
    M720MODELREC *m;
    M720MODELREC *nm;
    M720MODELREC *m2;
    M720MODELREC *nm2;
    s32 i;

    lbl_1_bss_28 = (s32)thisP;
    __construct_array(thisP, fn_1_C744, fn_1_C6C8, 4, 2);
    m = OpNew(2);
    if (m != 0) {
        m = fn_1_23B60(m, 0x62000D);
    }
    nm = m;
    if (thisP[0].rec != nm) {
        M720MODELREC *old = thisP[0].rec;

        if (old != 0) {
            if (old != 0) {
                fn_1_23FC4(old, -1);
            }
            OpDelete(old);
        }
        thisP[0].rec = nm;
    }
    m2 = OpNew(2);
    if (m2 != 0) {
        m2 = fn_1_23B60(m2, 0x62000E);
    }
    nm2 = m2;
    if (thisP[1].rec != nm2) {
        M720MODELREC *old = thisP[1].rec;

        if (old != 0) {
            if (old != 0) {
                fn_1_23FC4(old, -1);
            }
            OpDelete(old);
        }
        thisP[1].rec = nm2;
    }
    for (i = 0; i < 2; i++) {
        M720MODELREC *r1 = thisP[i].rec;
        M720MODELREC *r2 = r1;
        s16 id1 = r2->model;
        s16 id2 = id1;
        s16 id = id2;

        Hu3DMotionCalc(id);
        Hu3DModelTPLvlSet(id, 0.0f);
        fn_1_2400C(thisP[i].rec, 0x40000001);
    }
    return thisP;
}

/* ===== Job r1p7 ===== */
#pragma dont_inline on

extern void Timer_ParamSet(void *timer, s32 maxTime, s32 endTime, s32 recordTime);
extern void Timer_ModeOn(void *timer, s32 offType);
extern void Timer_Start(void *timer);
extern u8 Timer_DoneCheck(void *timer);

/* Round end test: the MgTimer is done, or all three type 3 players are out (+0x40 flags clear). Also fires event 2 once. */
u8 fn_1_6FA0(M720GAME *game)
{
    void *t;
    M720STAGE *m1;
    M720STAGE *m2;
    M720STAGE *m3;
    s32 n;
    s32 i;

    if (lbl_1_bss_48 == 0) {
        lbl_1_bss_44 = 0.0f;
        lbl_1_bss_48 = 1;
    }
    lbl_1_bss_44 += 1.0 / 60.0;
    t = game->timer;
    if (Timer_DoneCheck(t)) {
        return 1;
    }
    if (game->unk368 == 0 && lbl_1_bss_44 >= 29.0f) {
        fn_1_1AD7C(0, 2, 0.0f);
        game->unk368 = 1;
    }
    n = 0;
    m1 = lbl_1_bss_14;
    m2 = m1;
    m3 = m2;
    for (i = 0; i < 3; i++) {
        if (m3->plAlive[i] == 0) {
            n++;
        }
    }
    if (n == 3) {
        return 1;
    }
    return 0;
}

/* True when all three type 3 players have their +0x43 flag set. */
u8 fn_1_7100(M720GAME *game)
{
    M720STAGE *m1;
    M720STAGE *m2;
    M720STAGE *m3;
    s32 i;

    m1 = lbl_1_bss_14;
    m2 = m1;
    m3 = m2;
    for (i = 0; i < 3; i++) {
        if (m3->plOut[i] == 0) {
            return 0;
        }
    }
    return 1;
}

/* Number of type 3 players whose +0x40 flag is clear. */
s32 fn_1_7170(M720GAME *game)
{
    M720STAGE *m1;
    M720STAGE *m2;
    M720STAGE *m3;
    s32 n;
    s32 i;

    n = 0;
    m1 = lbl_1_bss_14;
    m2 = m1;
    m3 = m2;
    for (i = 0; i < 3; i++) {
        if (m3->plAlive[i] == 0) {
            n++;
        }
    }
    return n;
}

/* Game thread body (vtbl data_388 slot via thunk 73A8): intro, 0x708 frame round, result messages, then park forever. */
void fn_1_6D54(M720GAME *game)
{
    s32 fx;
    s32 bgm;
    s32 cnt;
    s32 i;
    s32 j;
    s32 k;
    struct M720RecHolder_s *h;
    struct M720RecHolder_s *h2;
    void *t1;
    void *t2;
    void *t3;

    fx = HuAudFXPlay(0x594);
    h = OpNew(8);
    if (h != 0) {
        h = fn_1_F710(h);
    }
    h2 = h;
    if (game->holders != h2) {
        fn_1_F89C(game->holders, 1);
        game->holders = h2;
    }
    WipeFadeIn();
    fn_1_1AD7C(0, 0, 0.0f);
    for (i = 0; i < 240; i++) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    bgm = HuAudBGMPlay(0x38);
    GameShell_MesStart();
    while (!(u8)GameShell_MesDone()) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    fn_1_1AD7C(0, 1, 0.0f);
    t1 = game->timer;
    Timer_ParamSet(t1, 0x708, 0, 0);
    t2 = game->timer;
    Timer_ModeOn(t2, 1);
    while (!fn_1_6FA0(game)) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_1AD7C(0, 3, 0.0f);
    t3 = game->timer;
    Timer_Start(t3);
    GameShell_MesFinish();
    while (!fn_1_7100(game)) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    for (j = 0; (f64)j < 120.0; j++) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    HuAudJinglePlay(0x68);
    cnt = fn_1_7170(game);
    fn_1_1AAB8(0, 4, &cnt, 0.0f);
    GameShell_ShowResult();
    for (k = 0; k < 240; k++) {
        ThreadYield((u8 *)game + 0x30, 0);
    }
    HuAudFXStop(fx);
    GameShell_Finish();
    while (1) {
        ThreadYield((u8 *)game + 0x30, -1);
    }
}


/* Dtor of the engine pointer holder (the same teardown as the engine part of the game dtor 6AF4). */
M720ENGINE **fn_1_71E4(M720ENGINE **thisP, s16 del)
{
    M720ENGINE *e;

    if (thisP != 0) {
        e = *thisP;
        if (e != 0) {
            fn_1_5DD8(&e->world, -1);
            fn_1_200E8(&e->reg, -1);
            fn_1_1A304(e, -1);
            OpDelete(e);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Dtor of the timer wrapper pointer holder. */
void **fn_1_7270(void **thisP, s16 del)
{
    if (thisP != 0) {
        Timer_dtor(*thisP, 1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Dtor of the model record holder pointer holder. */
void **fn_1_72C8(void **thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_F89C(*thisP, 1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Static init: 2 s, 3.5 s, 3.5 s in frames. */
void fn_1_7320(void)
{
    lbl_1_bss_38 = SecToFrames(2);
    lbl_1_bss_3C = (s32)SecToFramesF(3.5);
    lbl_1_bss_40 = (s32)SecToFramesF(3.5);
}

/* Vector owners: free the buffer, then the object. */
#define M720_VEC_OWNER3(name) \
    M720INTVEC *name(M720INTVEC *thisP, s16 del) \
    { \
        if (thisP != 0) { \
            if (thisP != 0) { \
                if (thisP != 0) { \
                    s32 *const *p = &thisP->data; \
 \
                    if (*p != 0) { \
                        s32 **q = &thisP->data; \
                        s32 *d = *q; \
 \
                        OpDelete(d); \
                    } \
                } \
            } \
            if (del > 0) { \
                OpDelete(thisP); \
            } \
        } \
        return thisP; \
    }

#define M720_VEC_OWNER2(name) \
    M720INTVEC *name(M720INTVEC *thisP, s16 del) \
    { \
        if (thisP != 0) { \
            if (thisP != 0) { \
                s32 *const *p = &thisP->data; \
 \
                if (*p != 0) { \
                    s32 **q = &thisP->data; \
                    s32 *d = *q; \
 \
                    OpDelete(d); \
                } \
            } \
            if (del > 0) { \
                OpDelete(thisP); \
            } \
        } \
        return thisP; \
    }

M720_VEC_OWNER3(fn_1_7490)
M720_VEC_OWNER2(fn_1_7524)
M720_VEC_OWNER3(fn_1_75B0)
M720_VEC_OWNER2(fn_1_7644)
M720_VEC_OWNER3(fn_1_76D0)
M720_VEC_OWNER2(fn_1_7764)
M720_VEC_OWNER3(fn_1_7AF4)
M720_VEC_OWNER2(fn_1_7B88)

/* Invokes the bound member function of a functor with one argument. */
void fn_1_A584(M720FUNCTOR *p, s32 a1)
{
    register M720FUNCTOR *thisP = p;
    register void *obj = thisP->bound.obj;

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, thisP, 4
        bl fn_1_14F0C
        nop
    }
}

/* Dtor of a small state holder that only clears the stage singleton. */
M720STAGE *fn_1_8280(M720STAGE *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Dtor of a state holder that clears the camera object singleton. */
struct M720PlayerObj_s *fn_1_A478(struct M720PlayerObj_s *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Dtor of a state holder that clears the mic object singleton. */
void *fn_1_ACB8(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4C = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Model record dtor: releases the model. */
M720MODELREC *fn_1_8B08(M720MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            fn_1_23FC4(thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Hook object dtor (hook vtbl data_16A8). */
M720HOOK *fn_1_22478(M720HOOK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (M720HOOKVTBL *)lbl_1_data_16A8;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_23FC4((M720MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Screen quad object (type 9): hook model at +0x10, anchor position and size. */
typedef struct M720Quad_s {
    /* 0x00 */ M720OBJ base;
    /* 0x0C */ s32 type;
    /* 0x10 */ M720HOOK hook;
    /* 0x18 */ ANIMDATA *anim;
    /* 0x1C */ Vec pos;
    /* 0x28 */ f32 size;
    /* 0x2C */ f32 scale;
} M720QUAD;

/* Quad dtor, derived (data_420) and base (data_444) classes. */
M720QUAD *fn_1_83EC(M720QUAD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_420;
        thisP->hook.vtbl = (M720HOOKVTBL *)(lbl_1_data_420 + 0x10);
        if (thisP != 0) {
            thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_444;
            thisP->hook.vtbl = (M720HOOKVTBL *)(lbl_1_data_444 + 0x10);
            fn_1_22478(&thisP->hook, 0);
            fn_1_1FF6C(&thisP->base, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M720QUAD *fn_1_896C(M720QUAD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_444;
        thisP->hook.vtbl = (M720HOOKVTBL *)(lbl_1_data_444 + 0x10);
        fn_1_22478(&thisP->hook, 0);
        fn_1_1FF6C(&thisP->base, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Quad ctor: hook model on layer 3 at (pos.x, 0.1, pos.z). */
M720QUAD *fn_1_82DC(M720QUAD *thisP, ANIMDATA *anim, Vec *pos)
{
    M720QUAD *base = thisP;
    f64 x;
    f64 z;

    fn_1_1FE90(base, 9);
    fn_1_22424(&base->hook);
    base->base.vtbl = (M720VOBJVTBL *)lbl_1_data_444;
    base->hook.vtbl = (M720HOOKVTBL *)(lbl_1_data_444 + 0x10);
    thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_420;
    thisP->hook.vtbl = (M720HOOKVTBL *)(lbl_1_data_420 + 0x10);
    thisP->anim = anim;
    z = pos->z;
    x = pos->x;
    thisP->pos.x = x;
    thisP->pos.y = 0.1f;
    thisP->pos.z = z;
    thisP->scale = 1.0f;
    thisP->size = 1.0f;
    fn_1_243A0((M720MODELREC *)&thisP->hook, 3);
    return thisP;
}

/* Screen capture object dtor (vtbl data_4A8, the model record sits at +0x10). */
M720RTT *fn_1_8B68(M720RTT *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_4A8;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_23FC4((M720MODELREC *)&thisP->model, -1);
            }
        }
        fn_1_1FF6C(&thisP->base, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M720RTT *fn_1_9474(M720RTT *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_498;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_23FC4((M720MODELREC *)&thisP->model, -1);
            }
        }
        fn_1_1FF6C(&thisP->base, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Update of RTT object A: scrolls f48 by 0.0005 per frame, wrapping at 1. */
void fn_1_8BF0(M720RTT *thisP)
{
    thisP->f48 += 0.0005f;
    if (thisP->f48 > 1.0f) {
        thisP->f48 -= 1.0f;
    }
}

/* Update of RTT object B: same wrap with 0.001 per frame. */
void fn_1_94FC(M720RTT *thisP)
{
    thisP->f48 += 0.001f;
    if (thisP->f48 > 1.0f) {
        thisP->f48 -= 1.0f;
    }
}

/* Copies the frame buffer to the screen capture texture and loads it with the sprite texture. */
void fn_1_8C48(M720RTT *thisP)
{
    GXSetTexCopySrc(0, 0, 640, 480);
    GXSetTexCopyDst(640, 480, GX_TF_RGB565, GX_FALSE);
    GXCopyTex(thisP->image, GX_FALSE);
    GXLoadTexObj(&thisP->tex, GX_TEXMAP0);
    HuSprTexLoad(thisP->anim, 0, 1, 1, 1, 1);
}

void fn_1_9554(M720RTT *thisP)
{
    GXSetTexCopySrc(0, 0, 640, 480);
    GXSetTexCopyDst(640, 480, GX_TF_RGB565, GX_FALSE);
    GXCopyTex(thisP->image, GX_FALSE);
    GXLoadTexObj(&thisP->tex, GX_TEXMAP0);
    HuSprTexLoad(thisP->anim, 0, 1, 1, 1, 1);
}

/* Draw callback of screen capture object A: projects the captured frame (texture 0) onto the ground with an
 * indirect warp texture (stage 1, scrolled by f44/f48) and draws one big quad (-2000..2000, y -500, z -2000..1500). */
#pragma dont_inline off
void fn_1_8D08(void *self, Mtx cam)
{
    GXColor col;
    Mtx scroll;
    Mtx proj;
    Mtx texMtx;
    HU3D_CAMERA *camp;
    static const f32 v[6] = { -2000.0f, -500.0f, -2000.0f, 2000.0f, -500.0f, 1500.0f };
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
    GXCopyTex(((M720RTT *)self)->image, GX_FALSE);
    GXLoadTexObj(&((M720RTT *)self)->tex, GX_TEXMAP0);
    HuSprTexLoad(((M720RTT *)self)->anim, 0, 1, 1, 1, 1);
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZCompLoc(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetNumTevStages(1);
    col = tint;
    GXSetTevColor(GX_TEVREG0, col);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    PSMTXTrans(scroll, ((M720RTT *)self)->f44, ((M720RTT *)self)->f48, 0.0f);
    GXLoadTexMtxImm(scroll, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetIndTexMtx(GX_ITM_1, (f32 (*)[3])lbl_1_data_468, 0);
    GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_ZERO, GX_LO_SET);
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
#pragma dont_inline on

/* Draw callback of screen capture object B (same setup as fn_1_8D08): projects the captured frame (texture 0) onto the ground with an
 * indirect warp texture (stage 1, scrolled by f44/f48) and draws one big quad (x +-1500, y 0..5, z -2000..1000). */
#pragma dont_inline off
void fn_1_9614(void *self, Mtx cam)
{
    GXColor col;
    Mtx scroll;
    Mtx proj;
    Mtx texMtx;
    HU3D_CAMERA *camp;
    static const f32 v[6] = { -1500.0f, 0.0f, -2000.0f, 1500.0f, 5.0f, 1000.0f };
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
    GXCopyTex(((M720RTT *)self)->image, GX_FALSE);
    GXLoadTexObj(&((M720RTT *)self)->tex, GX_TEXMAP0);
    HuSprTexLoad(((M720RTT *)self)->anim, 0, 1, 1, 1, 1);
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZCompLoc(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetNumTevStages(1);
    col = tint;
    GXSetTevColor(GX_TEVREG0, col);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    PSMTXTrans(scroll, ((M720RTT *)self)->f44, ((M720RTT *)self)->f48, 0.0f);
    GXLoadTexMtxImm(scroll, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetIndTexMtx(GX_ITM_1, (f32 (*)[3])lbl_1_data_480, 0);
    GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_ZERO, GX_LO_SET);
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
#pragma dont_inline on

/* Moves the quad to the given ground position (y = 1). */
void fn_1_88C4(M720QUAD *thisP, Vec *pos)
{
    f64 x;
    f64 z;
    Vec *p1;
    Vec *p2;
    Vec *p3;

    z = pos->z;
    x = pos->x;
    thisP->pos.x = x;
    thisP->pos.y = 0.5f;
    thisP->pos.z = z;
    p1 = &thisP->pos;
    p2 = p1;
    p3 = p2;
    thisP->pos.x = p3->x;
    thisP->pos.y = p3->y;
    thisP->pos.z = p3->z;
}

/* Dtor: sets the class vtable, then the shared base vtable data_160. */
void *fn_1_A5D0(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_518;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_AC4C(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_594;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Functor with an argument: calls the bound member function (same as A584). */
void fn_1_ADC4(M720FUNCTOR *p, s32 a1)
{
    register M720FUNCTOR *thisP = p;
    register void *obj = thisP->bound.obj;

    asm {
        mr r3, obj
        lwz r4, a1
        addi r12, thisP, 4
        bl fn_1_14F0C
        nop
    }
}

/* Camera view: pushes the view to Hu3D camera `bit`. */
void fn_1_1669C(M720CAMVIEW *thisP, u16 bit)
{
    Hu3DCameraPosSetV(bit, &thisP->pos, &thisP->up, &thisP->target);
}

/* Camera object update: runs the state callback, then applies the view to camera 1. */
void fn_1_A010(register M720CAMOBJ *thisP)
{
    if (fn_1_14E38(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0xDC
            bl fn_1_14F0C
            nop
        }
    }
    fn_1_1669C(&thisP->view, 1);
}

/* Camera object dtor. */
M720CAMOBJ *fn_1_A3F0(M720CAMOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_4E8;
        fn_1_1F254(&thisP->lis, -1);
        fn_1_1FF6C(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_10 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Mic object dtor. */
M720MICOBJ *fn_1_A978(M720MICOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_54C;
        HuMCClose();
        if (&thisP->ctxs != 0) {
            if (&thisP->ctxs != 0) {
                if (&thisP->ctxs != 0) {
                    s16 **p2 = &thisP->ctxs.data;

                    if (*p2 != 0) {
                        s16 **p3 = &thisP->ctxs.data;
                        s16 *d = *p3;

                        OpDelete(d);
                    }
                }
            }
        }
        fn_1_1F254(&thisP->lis, -1);
        fn_1_1FF6C(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_4C = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Mic object update: runs the state callback if one is set. */
void fn_1_AB60(register M720MICOBJ *thisP)
{
    if (fn_1_14E38(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x20
            bl fn_1_14F0C
            nop
        }
    }
}

/* Static init: 2 s, 3.5 s, 3.5 s in frames. */
void fn_1_9C98(void)
{
    lbl_1_bss_50 = SecToFrames(2);
    lbl_1_bss_54 = (s32)SecToFramesF(3.5);
    lbl_1_bss_58 = (s32)SecToFramesF(3.5);
}

/* Refreshes the type 3 player part of the stage snapshot (positions, alive and out flags). */
void fn_1_7EB8(M720STAGE *thisP)
{
    M720INTVEC v;
    M720INTVEC *a = &v;
    M720INTVEC *pv = a;
    s32 i;
    s32 *d;

    pv->unk0 = 0;
    pv->count = 0;
    pv->data = 0;
    fn_1_20ADC(3, &v);
    for (i = 0; i < 3; i++) {
        M720PLAYEROBJ **pp = (M720PLAYEROBJ **)v.data + i;
        M720PLAYEROBJ **pp2 = pp;
        M720PLAYEROBJ *cur = *pp2;
        s32 st1;
        Vec pv3;
        u8 b34;
        u8 b35;

        st1 = cur->idx;
        thisP->plRank[i] = st1;
        pv3 = cur->pos;
        thisP->plPos[i].x = pv3.x;
        *(f32 *)((u8 *)&thisP->plPos[i] + 4) = pv3.y;
        *(f32 *)((u8 *)&thisP->plPos[i] + 8) = pv3.z;
        b34 = cur->alive;
        thisP->plAlive[i] = b34;
        b35 = cur->out;
        thisP->plOut[i] = b35;
    }
    if (v.data != 0) {
        d = v.data;
        OpDelete(d);
    }
}

/* Refreshes the type 2 object part of the stage snapshot. */
void fn_1_7FCC(M720STAGE *thisP)
{
    M720INTVEC v;
    M720INTVEC *a = &v;
    M720INTVEC *pv = a;
    s32 *d;
    M720CHARACT **d1;
    M720CHARACT **d2;
    M720CHARACT *cur;
    u8 x1;
    s32 y1;
    s32 y2;
    u8 b1;

    pv->unk0 = 0;
    pv->count = 0;
    pv->data = 0;
    fn_1_20ADC(2, &v);
    d1 = (M720CHARACT **)v.data;
    d2 = d1;
    cur = *d2;
    x1 = (cur->isCom != 0);
    thisP->handCom = x1;
    y1 = cur->slot;
    thisP->handSlot = y1;
    y2 = cur->charNo;
    thisP->handChar = y2;
    b1 = cur->f58;
    thisP->handF50 = b1;
    if (v.data != 0) {
        d = v.data;
        OpDelete(d);
    }
}

/* Refreshes the 9 tile entities part of the stage snapshot (position, +0x4C, state, frame). */
void fn_1_807C(M720STAGE *thisP)
{
    M720INTVEC v;
    M720INTVEC *a = &v;
    M720INTVEC *pv = a;
    s32 *d;
    s32 i;

    pv->unk0 = 0;
    pv->count = 0;
    pv->data = 0;
    fn_1_20ADC(5, &v);
    for (i = 0; i < 9; i++) {
        M720OBJ **pp = (M720OBJ **)v.data + i;
        M720OBJ **pp2 = pp;
        M720OBJ *o = *pp2;
        M720ENTITY *cur;
        Vec pv3;
        s32 f1;
        s32 f2;
        s32 f3;

        if (o != 0) {
            o = (M720OBJ *)((u8 *)o - 0x10);
        }
        cur = (M720ENTITY *)o;
        pv3 = cur->pos;
        thisP->cell[i].x = pv3.x;
        *(f32 *)((u8 *)&thisP->cell[i] + 4) = pv3.y;
        *(f32 *)((u8 *)&thisP->cell[i] + 8) = pv3.z;
        f1 = cur->unk4C;
        thisP->cellF4C[i] = f1;
        f2 = cur->state;
        thisP->state[i] = f2;
        f3 = cur->frame;
        thisP->timer[i] = f3;
    }
    if (v.data != 0) {
        d = v.data;
        OpDelete(d);
    }
}

/* Stage update: refreshes the snapshot from the live objects. */
void fn_1_7944(M720STAGE *thisP)
{
    fn_1_7EB8(thisP);
    fn_1_7FCC(thisP);
    fn_1_807C(thisP);
}

/* Stage dtor (vtbl data_3B8): frees the three vectors and clears the singleton. */
#define M720_VEC_FREE(v) \
    if (&(v) != 0) { \
        if (&(v) != 0) { \
            if (&(v) != 0) { \
                s32 *const *p = &(v).data; \
 \
                if (*p != 0) { \
                    s32 **q = &(v).data; \
                    s32 *d = *q; \
 \
                    OpDelete(d); \
                } \
            } \
        } \
    }

M720STAGE *fn_1_77F0(M720STAGE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_3B8;
        M720_VEC_FREE(thisP->tiles)
        M720_VEC_FREE(thisP->hands)
        M720_VEC_FREE(thisP->players)
        if (&thisP->plRank != 0) {
            lbl_1_bss_14 = 0;
        }
        fn_1_1FF6C((M720OBJ *)thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Quad draw: a 180 x 180 ground quad at pos, scaled, tinted by a dark blue constant colour whose alpha follows `size`. */
void fn_1_8494(M720QUAD *thisP, Mtx cam)
{
    Mtx m;

    PSMTXTrans(m, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    mtxScaleCat(m, thisP->scale, thisP->scale, thisP->scale);
    PSMTXConcat(cam, m, m);
    GXLoadPosMtxImm(m, 0);
    HuSprTexLoad(thisP->anim, 0, 0, 0, 0, 1);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    {
        GXColor tint = { 0x00, 0x00, 0x40, 0x80 };

        tint.a = (u8)(tint.a * thisP->size);
        GXSetTevColor(GX_TEVREG0, tint);
    }
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_A0, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT0, GX_DF_CLAMP, GX_AF_SPOT);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXWGFifo.f32 = -90.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = -90.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = 90.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = -90.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = 90.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = 90.0f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = -90.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = 90.0f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = 0.0f;
}

/* Camera shake easing: moves the current position and target a fraction t of the way to the saved ones. */
void fn_1_A2C4(M720CAMOBJ *thisP, f32 t)
{
    Vec *p2;
    Vec *p1;
    M720CAMVIEW *v = &thisP->view;

    p1 = &v->pos;
    p2 = &v->target;

    p1->x = p1->x + t * (v->savedPos.x - p1->x);
    p1->y = p1->y + t * (v->savedPos.y - p1->y);
    p1->z = p1->z + t * (v->savedPos.z - p1->z);
    p2->x = p2->x + t * (v->savedTarget.x - p2->x);
    p2->y = p2->y + t * (v->savedTarget.y - p2->y);
    p2->z = p2->z + t * (v->savedTarget.z - p2->z);
}

/* Camera state: shake. Jitters the saved pose around the backup pose by a random offset that fades out, then restores the backup. */
void fn_1_A06C(M720CAMOBJ *thisP)
{
    M720CAMVIEW *v = &thisP->view;
    M720CAMVIEW *b = &thisP->backup;
    f64 rx;
    f64 rz;
    f32 scale;
    Vec off;

    rz = 100.0f * fn_1_287C0(-0.5f, 0.5f);
    rx = 100.0f * fn_1_287C0(-0.5f, 0.5f);
    off.x = rx;
    off.y = 0.0f;
    off.z = rz;
    scale = thisP->fD8;
    PSVECScale(&off, &off, scale);
    PSVECAdd(&off, &b->pos, &v->savedPos);
    PSVECAdd(&off, &b->target, &v->savedTarget);
    fn_1_A2C4(thisP, 0.5f);
    thisP->fD8 = thisP->fD8 - 1.0 / 30.0;
    if (!(thisP->fD8 > 0.1f)) {
        thisP->view = thisP->backup;
        thisP->viewFlag = thisP->backupFlag;
        M720_SET_CB(thisP->cb, lbl_1_data_4D0);
    }
}

/* Camera state setter: starts the shake (strength 1, callback data_4DC). */
void fn_1_A39C(M720CAMOBJ *thisP)
{
    thisP->fD8 = 1.0f;
    M720_SET_CB(thisP->cb, lbl_1_data_4DC);
}

/* Mic object teardown helper. */
void fn_1_AC24(void)
{
    HuMCSessionClose();
    HuMCSelWinKill();
    HuMCListenerKill();
}

/* Mic listener: forwards a recognised word (0 to 4) to the event hub (event 1, key 0). */
void fn_1_AA60(MCResponse_s *r)
{
    s32 payload;

    if (r->status == 0 && r->count != 0) {
        if (((HuMCProbe(0) == 0 || HuMCProbe(1) == 0) && HuMCButtonGet() != 0) || HuMCButtonGet() == 0) {
            switch (r->result[0]) {
                case 0:
                    payload = 0;
                    break;
                case 1:
                    payload = 1;
                    break;
                case 2:
                    payload = 2;
                    break;
                case 3:
                    payload = 3;
                    break;
                case 4:
                    payload = 4;
                    break;
            }
            fn_1_1AAB8(1, 0, &payload, 0.0f);
        }
    }
}

/* Mic object state: starts the listener for the COM-less hand slot. */
void fn_1_ABB0(M720MICOBJ *thisP)
{
    M720STAGE *m1;
    M720STAGE *m2;
    M720STAGE *m3;
    s16 **pd;
    s16 *d;
    s16 *d2;

    m1 = lbl_1_bss_14;
    m2 = m1;
    m3 = m2;
    if (m3->handCom == 0) {
        pd = &thisP->ctxs.data;
        d = *pd;
        d2 = d;
        HuMCListenerCreate(d2[0], (MCResponseCallback)fn_1_AA60, (u8)thisP->padNo);
    }
}

/* Resets Hu3D model attribute bits. */
void fn_1_24044(M720MODELREC *thisP, s32 attr)
{
    Hu3DModelAttrReset(thisP->model, attr);
}

/* Effect model ctor: bare record at data number dataNum, hidden at the origin, layer 2. */
M720EFFMODEL *fn_1_B5FC(M720EFFMODEL *thisP, s32 dataNum)
{
    fn_1_25700(&thisP->rec, dataNum);
    thisP->f1C = 0;
    thisP->f20 = -1;
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    fn_1_2412C(&thisP->rec, &thisP->pos);
    fn_1_243A0(&thisP->rec, 2);
    fn_1_2400C(&thisP->rec, 0x40000003);
    return thisP;
}

M720EFFMODEL *fn_1_B6A0(M720EFFMODEL *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_25890(&thisP->rec, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Effect model update: when its motion has ended, hides the model again. */
void fn_1_B6F8(M720EFFMODEL *thisP)
{
    if (thisP->f1C != 0) {
        s16 id = (s16)(s32)thisP->rec.model;

        if (Hu3DMotionEndCheck(id) != 0) {
            fn_1_2400C(&thisP->rec, 1);
            fn_1_2400C(&thisP->rec, 0x40000002);
            thisP->f1C = 0;
        }
    }
}

/* Effect model start: shows it at pos and restarts its motion. */
void fn_1_B770(M720EFFMODEL *thisP, Vec *pos)
{
    if (thisP->f1C == 0) {
        s16 id;

        thisP->pos.x = pos->x;
        thisP->pos.y = pos->y;
        thisP->pos.z = pos->z;
        thisP->f1C = 1;
        fn_1_2412C(&thisP->rec, &thisP->pos);
        id = (s16)(s32)thisP->rec.model;
        Hu3DMotionTimeSet(id, 0.0f);
        fn_1_24044(&thisP->rec, 1);
        fn_1_24044(&thisP->rec, 0x40000002);
    }
}

/* Tiles dtor (vtbl data_604): frees the floor model and the tile model holders. */
M720TILES *fn_1_B0A4(M720TILES *thisP, s16 del)
{
    if (thisP != 0) {
        M720MODELREC *m;

        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_604;
        if (&thisP->floor != 0) {
            m = thisP->floor.rec;
            if (m != 0) {
                if (m != 0) {
                    fn_1_23FC4(m, -1);
                }
                OpDelete(m);
            }
        }
        __destroy_arr(thisP->tile, fn_1_C6C8, 4, 9);
        fn_1_1FF6C(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_34 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Tiles update: moves each tile model to its stage cell centre. */
void fn_1_B174(M720TILES *thisP)
{
    M720STAGE *m1;
    M720STAGE *m2;
    M720STAGE *m3;
    s32 i;

    for (i = 0; i < 9; i++) {
        Vec *pc;
        Vec p;
        M720MODELREC *rec;

        m1 = lbl_1_bss_14;
        m2 = m1;
        m3 = m2;
        pc = &m3->cell[i];
        p = *pc;
        rec = thisP->tile[i].rec;
        fn_1_2412C(rec, &p);
    }
}

/* Entity 3 dtor (vtbl data_5F4). */
M720ENTITY3 *fn_1_B3F4(M720ENTITY3 *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_5F4;
        fn_1_1F254(&thisP->lsnB, -1);
        fn_1_1F254(&thisP->lsnA, -1);
        fn_1_25890(&thisP->rec, 0);
        fn_1_1FF6C(&thisP->base, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Entity 3 countdown: when it runs out, sets bit 0xC0000002 on the model. */
void fn_1_B47C(M720ENTITY3 *thisP)
{
    if (--thisP->timer < 0) {
        fn_1_2400C(&thisP->rec, 0xC0000002);
    }
}

extern f32 lbl_1_rodata_8E4[]; /* ashi2 object height per hand character */

/* Entity 3 setup: raises the "ashi2" mesh to the height of the hand character. */
void fn_1_B4C8(M720ENTITY3 *thisP)
{
    M720STAGE *m1;
    M720STAGE *m2;
    M720STAGE *m3;
    s32 ch;
    s32 t1;
    M720MODELREC *rec2;
    M720MODELREC *rec;
    HSF_OBJECT *obj;
    s16 id1;
    s16 id2;

    m1 = lbl_1_bss_14;
    m2 = m1;
    m3 = m2;
    t1 = m3->handChar;
    ch = t1;
    rec2 = (M720MODELREC *)thisP;
    if (rec2 != 0) {
        rec2 = &((M720ENTITY3 *)rec2)->rec;
    }
    rec = rec2;
    id1 = (s16)(s32)rec->model;
    id2 = id1;
    obj = Hu3DModelObjPtrGet(id2, (char *)lbl_1_data_5C0);
    obj->mesh.base.pos.y = lbl_1_rodata_8E4[ch];
}

/* Entity 3 listener: when no stage cell is gone, picks the countdown (0x13 for a COM hand, 0x14 otherwise) and shows the model. */
void fn_1_B560(M720ENTITY3 *thisP)
{
    M720STAGE *m1;
    M720STAGE *m2;
    M720STAGE *m3;
    s32 i;
    s32 st;

    m1 = lbl_1_bss_14;
    m2 = m1;
    m3 = m2;
    for (i = 0; i < 3; i++) {
        st = m3->state[i];
        if (st != 0) {
            return;
        }
    }
    if (m3->handCom != 0) {
        thisP->timer = 0x13;
    } else {
        thisP->timer = 0x14;
    }
    fn_1_24044(&thisP->rec, 0xC0000002);
}

/* ===== Job r1p8 ===== */
#pragma dont_inline on

/* Effect model holders dtor (type 0 object, singleton bss_30). */
M720EFFA *fn_1_B9D8(M720EFFA *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_5E4;
        __destroy_arr(thisP->mdl, fn_1_C750, sizeof(M720MDLHOLDER), 10);
        fn_1_1FF6C(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_30 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Update of the ten effect models: hides the ones whose motion ended, and when the timer runs out shows one at a random spot outside the middle. */
void fn_1_BA6C(M720EFFA *thisP)
{
    s32 i;
    s32 j;
    Vec p;

    for (i = 0; i < 10; i++) {
        M720EFFMODEL *e1 = (M720EFFMODEL *)thisP->mdl[i].rec;
        M720EFFMODEL *m1 = e1;

        if (m1->f1C != 0) {
            s16 id1 = (s16)(s32)m1->rec.model;

            if (Hu3DMotionEndCheck(id1)) {
                fn_1_2400C(&m1->rec, 1);
                fn_1_2400C(&m1->rec, 0x40000002);
                m1->f1C = 0;
            }
        }
    }
    if (--thisP->timer <= 0) {
        for (j = 0; j < 10; j++) {
            M720EFFMODEL *e2 = (M720EFFMODEL *)thisP->mdl[j].rec;
            M720EFFMODEL *m2 = e2;

            if (m2->f1C == 0) {
                M720EFFMODEL *e3;
                M720EFFMODEL *m3;

                do {
                    p.x = fn_1_287C0(-900.0f, 700.0f);
                    p.y = -498.99997f;
                    p.z = fn_1_287C0(-1000.0f, 250.0f);
                } while (p.x >= -450.0f && p.x <= 450.0f && p.z >= -450.0f && p.z <= 450.0);
                e3 = (M720EFFMODEL *)thisP->mdl[j].rec;
                m3 = e3;
                if (m3->f1C == 0) {
                    s16 id3;

                    m3->pos.x = p.x;
                    m3->pos.y = p.y;
                    m3->pos.z = p.z;
                    m3->f1C = 1;
                    fn_1_2412C(&m3->rec, &m3->pos);
                    id3 = (s16)(s32)m3->rec.model;
                    Hu3DMotionTimeSet(id3, 0.0f);
                    fn_1_24044(&m3->rec, 1);
                    fn_1_24044(&m3->rec, 0x40000002);
                }
                thisP->timer = (s32)(6.0 + fn_1_28704(60));
                break;
            }
        }
    }
}

/* Spark constructor. */
M720SPARK *fn_1_BCDC(M720SPARK *thisP, s32 id)
{
    fn_1_23B60((M720MODELREC *)thisP, id);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    thisP->scale.x = 0.0f;
    thisP->scale.y = 0.0f;
    thisP->scale.z = 0.0f;
    thisP->vy = 0.0f;
    thisP->delay = 0;
    thisP->active = 0;
    fn_1_243A0((M720MODELREC *)thisP, 2);
    fn_1_2400C((M720MODELREC *)thisP, 1);
    return thisP;
}

/* Spark dtor (bare model record). */
void *fn_1_BDE0(M720MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_23FC4(thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Spark update: after the delay it falls with a growing speed and hides below the floor. */
void fn_1_BE48(M720SPARK *thisP)
{
    if (thisP->active != 0) {
        if (--thisP->delay <= 0) {
            f32 old;
            f32 dy;

            old = thisP->vy;
            thisP->vy += -1.0896277f;
            dy = 0.5f * (old + thisP->vy);
            {
                Vec v = { 0.0f, 0.0f, 0.0f };

                v.y = dy;
                PSVECAdd(&thisP->pos, &v, &thisP->pos);
            }
            if (thisP->pos.y <= -100.0f) {
                thisP->active = 0;
                fn_1_2400C((M720MODELREC *)thisP, 1);
            }
            fn_1_2412C((M720MODELREC *)thisP, &thisP->pos);
        }
    }
}

void fn_1_242D8(M720MODELREC *thisP, Vec *v)
{
    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

/* Starts a spark at a position with a rotation, scale and start delay. */
void fn_1_BF54(M720SPARK *thisP, Vec *pos, Vec *rot, Vec *scale, s32 delay)
{
    if (thisP->active != 1) {
        thisP->pos.x = pos->x;
        thisP->pos.y = pos->y;
        thisP->pos.z = pos->z;
        thisP->rot.x = rot->x;
        thisP->rot.y = rot->y;
        thisP->rot.z = rot->z;
        thisP->scale.x = scale->x;
        thisP->scale.y = scale->y;
        thisP->scale.z = scale->z;
        thisP->vy = 0.0f;
        thisP->delay = delay;
        thisP->active = 1;
        fn_1_2412C((M720MODELREC *)thisP, &thisP->pos);
        fn_1_241BC((M720MODELREC *)thisP, &thisP->rot);
        fn_1_242D8((M720MODELREC *)thisP, &thisP->scale);
        fn_1_24044((M720MODELREC *)thisP, 1);
    }
}

/* Spark holders dtor (type 0 object, singleton bss_2C). */
M720EFFB *fn_1_C2C0(M720EFFB *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_5D4;
        fn_1_1F254(&thisP->lis, -1);
        __destroy_arr(thisP->spark, fn_1_C7F0, sizeof(M720MDLHOLDER), 5);
        fn_1_1FF6C(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_2C = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Update of the five sparks. */
void fn_1_C360(M720EFFB *thisP)
{
    s32 i;
    M720SPARK *s;
    M720SPARK *m;

    for (i = 0; i < 5; i++) {
        s = (M720SPARK *)thisP->spark[i].rec;
        m = s;
        if (m->active != 0) {
            if (--m->delay <= 0) {
                f32 dy;
                f32 old;

                old = m->vy;
                m->vy += -1.0896277f;
                dy = 0.5f * (old + m->vy);
                {
                    Vec v = { 0.0f, 0.0f, 0.0f };

                    v.y = dy;
                    PSVECAdd(&m->pos, &v, &m->pos);
                }
                if (m->pos.y <= -100.0f) {
                    m->active = 0;
                    fn_1_2400C((M720MODELREC *)m, 1);
                }
                fn_1_2412C((M720MODELREC *)m, &m->pos);
            }
        }
    }
}

/* Random value in [0, 1] (53 bit). */
#pragma dont_inline off
f64 fn_1_271B4(M720MT *r)
{
    u32 a = fn_1_26934(r) >> 5;
    u32 b = fn_1_26934(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}
#pragma dont_inline on

f32 fn_1_28788(f32 scale)
{
    return scale * fn_1_271B4((M720MT *)lbl_1_bss_A8);
}

/* Event 1 listener of the spark holders: starts 3 to 4 sparks high above the stage with a random rotation and scale. */
void fn_1_C4A8(M720EFFB *thisP)
{
    s32 n;
    s32 i;
    s32 delay;
    M720SPARK *s;
    M720SPARK *m;
    Vec pos;
    Vec rot;
    Vec sc;

    n = fn_1_28704(2) + 3;
    for (i = 0; i < n; i++) {
        pos.x = fn_1_28788(1000.0f) - 500.0f;
        pos.y = 800.0f;
        pos.z = 300.0f + fn_1_28788(100.0f);
        rot.x = (f32)fn_1_28704(0x168);
        rot.y = (f32)fn_1_28704(0x168);
        rot.z = (f32)fn_1_28704(0x168);
        sc.x = sc.y = sc.z = 0.05f + fn_1_28788(0.2f);
        delay = fn_1_28704(30);
        s = (M720SPARK *)thisP->spark[i].rec;
        m = s;
        if (m->active != 1) {
            m->pos.x = pos.x;
            m->pos.y = pos.y;
            m->pos.z = pos.z;
            m->rot.x = rot.x;
            m->rot.y = rot.y;
            m->rot.z = rot.z;
            m->scale.x = sc.x;
            m->scale.y = sc.y;
            m->scale.z = sc.z;
            m->vy = 0.0f;
            m->delay = delay;
            m->active = 1;
            fn_1_2412C((M720MODELREC *)m, &m->pos);
            fn_1_241BC((M720MODELREC *)m, &m->rot);
            fn_1_242D8((M720MODELREC *)m, &m->scale);
            fn_1_24044((M720MODELREC *)m, 1);
        }
    }
}

void *fn_1_C8B0(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_C90C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_30 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_C968(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_2C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Derived object dtors: set the own vtable, then the base one (data_160). */
void *fn_1_CB24(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_614;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_CB90(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_624;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Functor call: (obj->*mfn)(arg), through the ptmf call helper. */
void fn_1_CBFC(M720FUNCTOR *fp, void *arg)
{
    register M720FUNCTOR *f = fp;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl fn_1_14F0C
        nop
    }
}

void fn_1_CC48(M720FUNCTOR *fp, void *arg)
{
    register M720FUNCTOR *f = fp;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl fn_1_14F0C
        nop
    }
}

/* Screen quad subclass dtor (data_638): kills its sprite animation, then the base quad part. */
M720QUAD *fn_1_CF28(M720QUAD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_638;
        thisP->hook.vtbl = (M720HOOKVTBL *)(lbl_1_data_638 + 0x10);
        if (thisP->anim != 0) {
            HuSprAnimKill(thisP->anim);
        }
        if (thisP != 0) {
            thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_444;
            thisP->hook.vtbl = (M720HOOKVTBL *)(lbl_1_data_444 + 0x10);
            fn_1_22478(&thisP->hook, 0);
            fn_1_1FF6C(&thisP->base, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Holder of one owned controller. */
M720VHOLDER *fn_1_EF38(M720VHOLDER *thisP, s16 del)
{
    M720VOBJ *c;

    if (thisP != 0) {
        c = thisP->obj;
        if (c != 0) {
            c = c->vtbl->dtor(c, 1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

typedef struct M720KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M720KILLFN;

/* for_each over the motion cache: fn(id, entry->mot). */
void fn_1_1933C(M720MOTENT *it, M720MOTENT *last, M720KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/* vector<M720MOTENT> dtor shape: clear, free the buffer, free the object. */
M720MOTVEC *fn_1_199EC(M720MOTVEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_19A78(v);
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

/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
M720CHAR *fn_1_18AB8(M720CHAR *c, s16 del)
{
    if (c != 0) {
        void (*volatile kill)(s16, u32);
        s16 id;
        M720KILLFN f;
        register M720KILLFN *pf;
        register M720KILLFN *pf2;
        register M720KILLFN *pf3;
        register M720KILLFN *pf4;
        M720KILLFN g;
        register M720KILLFN *pg;
        register M720MOTENT **pe;
        register M720MOTENT **pb;
        register M720MOTENT *first;
        register M720MOTENT *last;

        kill = (void (*)(s16, u32))CharMotionKill;
        id = (s16)c->id;
        f.fn = kill;
        pf = &f;
        pf2 = pf;
        f.id = (s16)id;
        pf3 = &f;
        pf4 = &f;
        g = *pf4;
        pg = &g;
        pe = (M720MOTENT **)&c->mots.data;
        last = *pe + c->mots.count;
        pb = (M720MOTENT **)&c->mots.data;
        first = *pb;
        fn_1_1933C(first, last, pg);
        CharMotionDataClose((s16)c->id);
        if (&c->mots != 0) {
            if (&c->mots != 0) {
                fn_1_199EC(&c->mots, 0);
            }
        }
        if (c != 0) {
            if (c != 0) {
                fn_1_23FC4((M720MODELREC *)c, -1);
            }
        }
        if (del > 0) {
            OpDelete(c);
        }
    }
    return c;
}

M720CHAROBJ *fn_1_27764(M720CHAROBJ *o, s16 del)
{
    if (o != 0) {
        fn_1_18AB8(&o->ch, 0);
        if (del > 0) {
            OpDelete(o);
        }
    }
    return o;
}

/* Slot 0 player dtor. */
M720CHARACT *fn_1_E270(M720CHARACT *thisP, s16 del)
{
    M720VOBJ *c;

    if (thisP != 0) {
        thisP->base.vtbl = (M720VOBJVTBL *)lbl_1_data_6F4;
        fn_1_1F254(&thisP->lsnB, -1);
        fn_1_1F254(&thisP->lsnA, -1);
        if (&thisP->ctrl != 0) {
            c = thisP->ctrl;
            if (c != 0) {
                c = c->vtbl->dtor(c, 1);
            }
        }
        fn_1_27764(&thisP->chObj, 0);
        fn_1_1FF6C(&thisP->base, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Update of the slot 0 player: runs the state callback, then moves its model to the current rotation and position. */
void fn_1_E3C4(register M720CHARACT *thisP)
{
    if (fn_1_14E38(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x70
            bl fn_1_14F0C
            nop
        }
    }
    fn_1_2424C((M720MODELREC *)&thisP->chObj.ch, thisP->rotY);
    fn_1_2412C((M720MODELREC *)&thisP->chObj.ch, &thisP->pos);
}

#define M720_PLAY_MOT(o, m, flg) \
    if ((o)->mot != (m)) { \
        fn_1_18E28(&(o)->chObj.ch, (m), 8.0f, 0.0f, (flg)); \
        (o)->mot = (m); \
    }

/* Creates the controller of GwPlayerConf slot idx for the slot 0 player: a spawner (also flags the owner as COM) or a pad one. */
void *fn_1_DBE8(M720CHARACT *owner, s32 idx)
{
    if (GwPlayerConf[idx].iscom != 0) {
        void *p;

        owner->isCom = 1;
        p = OpNew(0x40);
        if (p != 0) {
            p = fn_1_504C(p, owner, GwPlayerConf[idx].dif);
        }
        return p;
    } else {
        void *p = OpNew(0x24);

        if (p != 0) {
            p = fn_1_38B0(p, (s32)owner);
        }
        return p;
    }
}

/* Resets a controller input source. */
void fn_1_3700(M720CTRL *thisP)
{
    thisP->inX = 0.0f;
    thisP->inY = 0.0f;
    thisP->buttons = 0;
    thisP->inZ = 0.0f;
    ((M720CTRLVTBL *)thisP->vtbl)->update(thisP, &thisP->inX);
}

/* State (data_6DC): clears the controller; once the 0xAA007B motion ends goes back to motion 0xB00000. */
void fn_1_E60C(M720CHARACT *thisP)
{
    M720VOBJ *c2;
    M720VOBJ *c1 = thisP->ctrl;

    c2 = c1;
    fn_1_3700((M720CTRL *)c2);
    if (thisP->mot == 0xAA007B) {
        if (CharMotionEndCheck((s16)thisP->charNo)) {
            M720_PLAY_MOT(thisP, 0xB00000, 0x40000001)
        }
    }
}

/* State (data_6E8): once the 0xAA007B motion ends (or is not playing) idles with motion 0xB00001. */
void fn_1_E6BC(M720CHARACT *thisP)
{
    if (thisP->mot != 0xAA007B || CharMotionEndCheck((s16)thisP->charNo)) {
        M720_PLAY_MOT(thisP, 0xB00001, 0x40000001)
        M720_SET_CB(thisP->cb, lbl_1_data_6B4);
    }
}

/* State (data_6B4): turns to face the camera object; when done sets the flag and idles. */
void fn_1_E78C(M720CHARACT *thisP)
{
    M720PLAYEROBJ *obj3;
    M720PLAYEROBJ *obj;
    M720PLAYEROBJ *obj2;
    Vec target;
    Vec diff;
    Vec tmp;
    f32 yaw;

    obj = lbl_1_bss_10;
    obj2 = obj;
    obj3 = obj2;
    fn_1_A2A8(&tmp, obj3);
    target.x = tmp.x;
    target.y = tmp.y;
    target.z = tmp.z;
    PSVECSubtract(&target, &thisP->pos, &diff);
    yaw = fn_1_EB94(&diff);
    if ((u8)fn_1_EBEC(&thisP->rotY, &yaw, (f32 *)&lbl_1_data_6C0)) {
        thisP->f58 = 1;
        M720_SET_CB(thisP->cb, lbl_1_data_6C4);
        M720_PLAY_MOT(thisP, 0xB00000, 0x40000001)
    }
}

/* State (data_660): idle motion 0xB00001 and switch to data_6D0. */
void fn_1_E8C4(M720CHARACT *thisP)
{
    M720_PLAY_MOT(thisP, 0xB00001, 0x40000001)
    M720_SET_CB(thisP->cb, lbl_1_data_6D0);
}

/* Sets the state callback (data_6DC). */
void fn_1_E970(M720CHARACT *thisP)
{
    M720_SET_CB(thisP->cb, lbl_1_data_6DC);
}

/* Sets the state callback (data_6E8). */
void fn_1_E9B4(M720CHARACT *thisP)
{
    M720_SET_CB(thisP->cb, lbl_1_data_6E8);
}

/* Message handler: payload 3 = won (motion 0xB0001F, registers as winner), else lost (0xAA0031). */
void fn_1_E9F8(M720CHARACT *thisP, M720STATEMSG *msg)
{
    s32 kind = msg->arg[0];

    if (kind == 3) {
        M720_PLAY_MOT(thisP, 0xB0001F, 0)
        GameShell_WinnerAdd(thisP->slot);
    } else {
        M720_PLAY_MOT(thisP, 0xAA0031, 0)
    }
}

/* Listener: when no stage cell is gone, plays the 0xAA007B motion. */
void fn_1_EAE0(M720CHARACT *thisP)
{
    M720STAGE *m1;
    M720STAGE *m2;
    M720STAGE *m3;
    s32 i;
    s32 st;

    m1 = lbl_1_bss_14;
    m2 = m1;
    m3 = m2;
    for (i = 0; i < 9; i++) {
        st = m3->state[i];
        if (st != 0) {
            return;
        }
    }
    M720_PLAY_MOT(thisP, 0xAA007B, 0)
}

/* State (data_6D0): while the player is past x = 680 it slides toward 680 at 5 per frame and then idles; else waits out a countdown and posts event 1 with payload 3; else after the 0xAA007B motion goes idle. */
void fn_1_E428(M720CHARACT *thisP)
{
    if (thisP->pos.x > 680.0f) {
        Vec v = { -1.0f, 0.0f, 0.0f };

        PSVECScale(&v, &v, 5.0f);
        PSVECAdd(&thisP->pos, &v, &thisP->pos);
        if (!(thisP->pos.x > 680.0f)) {
            thisP->pos.x = 680.0f;
            M720_PLAY_MOT(thisP, 0xB00000, 0x40000001)
        }
    } else if (thisP->f50 > 0) {
        s32 pay;

        if (--thisP->f50 <= 0) {
            pay = 3;
            fn_1_1AAB8(1, 0, &pay, 0.0f);
        }
    } else if (thisP->mot == 0xAA007B) {
        if (CharMotionEndCheck((s16)thisP->charNo)) {
            M720_PLAY_MOT(thisP, 0xB00000, 0x40000001)
            M720_SET_CB(thisP->cb, lbl_1_data_6A8);
        }
    }
}


/* One entry per camera bit: the range a sound pans over. */
typedef struct M720SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M720SNDVIEW;

/* Value range lo..hi, distance range near..far. */
typedef struct M720Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M720RANGE;

#pragma dont_inline off
M720SNDVIEW *fn_1_10BC8(u16 mask)
{
    s32 i;
    M720SNDVIEW *v;

    v = (M720SNDVIEW *)lbl_1_data_790;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return (M720SNDVIEW *)lbl_1_data_790;
}

/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_10B64(u16 mask)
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

/* Projects a position into the view: x, y on the -1..1 screen, z = depth; returns the distance to the camera. */
f32 fn_1_10C2C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M720SNDVIEW *view)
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

/* Distance -> an eased volume in [lo, hi] (squared falloff between near and far). */
s32 fn_1_10D80(f32 dist)
{
    M720RANGE *r = (M720RANGE *)lbl_1_data_850;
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
s16 fn_1_10E74(f32 *x, s32 *range)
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

void fn_1_D52C(M720GRIDOBJ *thisP);
s16 fn_1_115F0(u16 mask, Vec *pos);
s32 fn_1_121F0(u16 mask, s32 id, Vec *pos);

/* Update: drifts along the direction vector with a sine sway and the wave sound, and stops once far enough out. */
#pragma dont_inline off
void fn_1_CFE0(M720GRIDOBJ *thisP)
{
    if (thisP->ready != 0) {
        if (--thisP->timer <= 0) {
            f32 speed;
            Vec move;
            f32 ax;
            f64 ab;

            if (thisP->timer == 0) {
                thisP->snd = fn_1_121F0(1, 0x593, &thisP->a);
            } else {
                s16 pan = fn_1_115F0(1, &thisP->a);

                HuAudFXPanning(thisP->snd, pan);
            }
            speed = thisP->fF84;
            PSVECScale(&thisP->dir, &move, speed);
            PSVECAdd(&thisP->a, &move, &thisP->a);
            thisP->fF8C += 4.5;
            thisP->fF88 = 100.0 * (2.0 * sin(3.141592653589793 * thisP->fF8C / 180.0));
            fn_1_D52C(thisP);
            ax = thisP->a.x;
            ab = fabs(ax);
            if (ab >= 2000.0) {
                thisP->ready = 0;
            }
        }
    }
}

/* Pan of a world position as seen by the cameras in mask. */
s16 fn_1_115F0(u16 mask, Vec *pos)
{
    M720SNDVIEW *view = fn_1_10BC8(mask);
    HU3D_CAMERA *cam = fn_1_10B64(mask);
    Vec out;

    fn_1_10C2C(pos, &out, cam, view);
    return fn_1_10E74(&out.x, (s32 *)view);
}

/* Plays a sound effect at a world position with distance volume and screen pan. */
s32 fn_1_121F0(u16 mask, s32 id, Vec *pos)
{
    M720SNDVIEW *view;
    M720SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 vol;
    s32 pan;

    v = fn_1_10BC8(mask);
    view = v;
    dist = fn_1_10C2C(pos, &out, fn_1_10B64(mask), view);
    vol = fn_1_10D80(dist);
    pan = fn_1_10E74(&out.x, (s32 *)view);
    return HuAudFXPlayVolPan(id, vol, pan);
}
#pragma dont_inline on

/* Wave animation: after a short countdown ripples the grid heights along z with a growing amplitude. */
void fn_1_D52C(M720GRIDOBJ *thisP)
{
    Vec *v;
    s32 j;
    s32 i;
    f32 y;

    if (thisP->kind-- <= 0) {
        v = &thisP->grid[0][0];
        for (j = 0; j < 18; j++) {
            y = thisP->fF94 * sin(3.141592653589793 * (thisP->fF98 + 1440.0f * j / 18.0f) / 180.0);
            for (i = 0; i < 18;) {
                v->y = y;
                i++;
                v++;
            }
        }
        if (thisP->fF94 < 4.0f) {
            thisP->fF94 += 0.06666666666666667;
        }
        thisP->fF98 += 6.0;
        if (thisP->fF98 >= 360.0f) {
            thisP->fF98 = thisP->fF98 - 360.0f;
        }
    }
}

/* Draws one 17x17 grid of textured quads. */
#pragma dont_inline off
void fn_1_D6C4(M720GRIDOBJ *thisP)
{
    s32 j;
    s32 i;
    f32 v0;
    f32 v1;
    f32 u0;
    f32 u1;

    GXBegin(GX_QUADS, GX_VTXFMT0, 0x484);
    for (j = 0; j < 17; j++) {
        v0 = 0.05882353f * j;
        v1 = 0.05882353f * (j + 1);
        for (i = 0; i < 17; i++) {
            u0 = 0.05882353f * i;
            u1 = 0.05882353f * (i + 1);
            GXPosition3f32(thisP->grid[j][i].x, thisP->grid[j][i].y, thisP->grid[j][i].z);
            GXTexCoord2f32(u0, v0);
            GXPosition3f32(thisP->grid[j][i + 1].x, thisP->grid[j][i + 1].y, thisP->grid[j][i + 1].z);
            GXTexCoord2f32(u1, v0);
            GXPosition3f32(thisP->grid[j + 1][i + 1].x, thisP->grid[j + 1][i + 1].y, thisP->grid[j + 1][i + 1].z);
            GXTexCoord2f32(u1, v1);
            GXPosition3f32(thisP->grid[j + 1][i].x, thisP->grid[j + 1][i].y, thisP->grid[j + 1][i].z);
            GXTexCoord2f32(u0, v1);
        }
    }
}

#pragma dont_inline on

/* Draw (hook callback, secondary base): when the wave is active builds the model matrix (rotation about y, translation with the sway) and draws the textured grid with additive blending. */
void fn_1_D174(M720GRIDOBJ *thisP, Mtx cam)
{
    Mtx m2;
    Mtx rot;

    if (thisP->ready != 0) {
        PSMTXRotRad(rot, 'y', 0.017453292f * thisP->b.y);
        PSMTXTrans(m2, thisP->a.x, thisP->a.y, thisP->a.z + thisP->fF88);
        PSMTXConcat(m2, rot, m2);
        PSMTXConcat(cam, m2, m2);
        GXLoadPosMtxImm(m2, 0);
        HuSprTexLoad(thisP->anim, 0, 0, 0, 0, 1);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXSetZCompLoc(GX_TRUE);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        {
            GXColor color = { 0xFF, 0xFF, 0xFF, 0x80 };

            GXSetTevColor(GX_TEVREG0, color);
        }
        GXSetNumChans(0);
        GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_NONE);
        GXSetNumTexGens(1);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetCullMode(GX_CULL_NONE);
        fn_1_D6C4(thisP);
    }
}

/* ===== Job r1p9 ===== */
#pragma dont_inline on

void fn_1_24044(M720MODELREC *thisP, s32 v);

/* Listener functor destructor, vtable data_704. */
void *fn_1_F064(M720FUNCTOR *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_704;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Calls the bound member function pointer of a functor (vtable data_704). */
void fn_1_F0D0(M720FUNCTOR *thisP, void *arg)
{
    register M720FUNCTOR *self = thisP;
    register void *obj = self->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, self, 4
        bl fn_1_14F0C
        nop
    }
}

/* Static init: 2 s, 3.5 s, 3.5 s in frames. */
void fn_1_F11C(void)
{
    lbl_1_bss_60 = SecToFrames(2);
    lbl_1_bss_64 = (s32)SecToFramesF(3.5);
    lbl_1_bss_68 = (s32)SecToFramesF(3.5);
}

/* Second effect entity destructor. */
void *fn_1_F4D0(M720ENTITY2 *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_75C;
        thisP->base.vtbl = (M720VOBJVTBL *)(lbl_1_data_75C + 8);
        fn_1_1F254(&thisP->lsn, -1);
        fn_1_1FF6C(&thisP->base, 0);
        fn_1_25890(&thisP->rec, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Second effect entity update: runs the callback if set. */
void fn_1_F5EC(register M720ENTITY2 *thisP)
{
    if (fn_1_14E38(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x4C
            bl fn_1_14F0C
            nop
        }
    }
}

/* Reads position and rotation of the node names[which] of the model in holder `which`.
 * Returns whether that model's motion has ended. */
u8 fn_1_F974(struct M720RecHolder_s *holders, Vec *a, Vec *b, s32 which)
{
    M720MODELREC *r0 = holders[which].rec;
    M720MODELREC *r1 = r0;
    s16 m0 = r1->model;
    s16 m1 = m0;
    s16 id = m1;
    u8 *obj = (u8 *)Hu3DModelObjPtrGet(id, lbl_1_data_754[which]);

    if (obj != 0) {
        a->x = *(f32 *)(obj + 0x40);
        a->y = *(f32 *)(obj + 0x44);
        a->z = *(f32 *)(obj + 0x48);
        b->x = *(f32 *)(obj + 0x4C);
        b->y = *(f32 *)(obj + 0x50);
        b->z = *(f32 *)(obj + 0x54);
        if (which == 0) {
            b->y = b->y + 90.0f;
        }
        if (which == 1) {
            b->y = b->y - 90.0f;
        }
    }
    return Hu3DMotionEndCheck(id) != 0;
}

/* Second effect entity state: follows the node of the holder model (unk38 = holder index). */
void fn_1_F638(M720ENTITY2 *thisP)
{
    struct M720RecHolder_s *h0 = (struct M720RecHolder_s *)lbl_1_bss_28;
    struct M720RecHolder_s *h1 = h0;
    struct M720RecHolder_s *h = h1;

    fn_1_F974(h, &thisP->pos, &thisP->rot, thisP->unk38);
    thisP->rot.z = thisP->rot.x = 0.0f;
    thisP->pos.y = 0.0f;
    fn_1_2412C(&thisP->rec, &thisP->pos);
    fn_1_241BC(&thisP->rec, &thisP->rot);
}

/* Listener handler (data_718 event): applies attribute 1 to the entity model record. */
void fn_1_F6DC(M720MODELREC *thisP)
{
    fn_1_24044(thisP, 1);
}

/* Motion time of the model in holder idx. */
f32 fn_1_F918(struct M720RecHolder_s *holders, s32 idx)
{
    M720MODELREC *r0 = holders[idx].rec;
    M720MODELREC *r1 = r0;
    s16 m0 = r1->model;
    s16 m1 = m0;
    s16 id = m1;

    return Hu3DMotionTimeGet(id);
}

/* Singleton holder dtor: clears bss_28. */
void *fn_1_FA84(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Listener functor destructor, vtable data_77C. */
void *fn_1_FB90(M720FUNCTOR *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_77C;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_160;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Calls the bound member function pointer of a functor (vtable data_77C). */
void fn_1_FBFC(M720FUNCTOR *thisP, void *arg)
{
    register M720FUNCTOR *self = thisP;
    register void *obj = self->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, self, 4
        bl fn_1_14F0C
        nop
    }
}

/* Writes the first n player numbers sorted by group (introsort on player | group << 16). */
void fn_1_FC58(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1005C(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* Sorts the 4 players by group and writes the first 2 player numbers to out. */
void fn_1_FD0C(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1005C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* Same as fn_1_FD0C (second template instance). */
void fn_1_FEC4(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1005C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Sorts all 8 player slots by group, writing the player numbers to out[8]. */
void fn_1_FFA0(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1005C(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

void fn_1_10F64(s32 id)
{
    HuAudFXPlay(id);
}

void fn_1_10F8C(s32 id)
{
    HuAudFXStop(id);
}

/* Sets the distance range table (data_850). */
void fn_1_10FB4(s32 lo, s32 hi, f32 far, f32 near)
{
    M720RANGE *r = (M720RANGE *)lbl_1_data_850;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

#pragma dont_inline off
/* Sets the pan range and aspect of every camera whose bit is set in mask. */
void fn_1_10FE4(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M720SNDVIEW *v;
    s32 i;

    v = (M720SNDVIEW *)lbl_1_data_790;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* Splits the screen between the cameras for a viewport layout 0..4. */
void fn_1_11044(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_10FE4(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_10FE4(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_10FE4(1, 0x30, 0x40, 0.59999996f);
        fn_1_10FE4(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_10FE4(5, 0x30, 0x40, 1.2f);
        fn_1_10FE4(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_10FE4(1, 0x30, 0x38, 0.29999998f);
        fn_1_10FE4(2, 0x38, 0x40, 0.29999998f);
        fn_1_10FE4(4, 0x40, 0x48, 0.29999998f);
        fn_1_10FE4(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound at pos for the cameras in mask. */
s32 fn_1_1146C(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_10B64(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_10D80(PSVECMag(&d));
}

/* Volume and pan of a sound at pos. */
void fn_1_11888(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M720SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_10BC8(mask);
    dist = fn_1_10C2C(pos, &out, fn_1_10B64(mask), view);
    *vol = fn_1_10D80(dist);
    *pan = fn_1_10E74(&out.x, (s32 *)view);
}

/* Plays a sound with the pan of a world position. */
void fn_1_11C68(u16 mask, s32 id, Vec *pos)
{
    M720SNDVIEW *view;
    M720SNDVIEW *v;
    Vec out;
    s16 pan;

    v = fn_1_10BC8(mask);
    view = v;
    fn_1_10C2C(pos, &out, fn_1_10B64(mask), view);
    pan = fn_1_10E74(&out.x, (s32 *)view);
    HuAudFXPlayPan(id, pan);
}

/* Same with a start delay. */
void fn_1_11F28(u16 mask, s32 id, Vec *pos, u16 delay)
{
    M720SNDVIEW *view;
    M720SNDVIEW *v;
    Vec out;
    s16 pan;

    v = fn_1_10BC8(mask);
    view = v;
    fn_1_10C2C(pos, &out, fn_1_10B64(mask), view);
    pan = fn_1_10E74(&out.x, (s32 *)view);
    HuAudFXPlayDelayPan(id, pan, delay);
}

/* Same with volume and delay. */
void fn_1_125E8(u16 mask, s32 id, Vec *pos, u16 delay)
{
    M720SNDVIEW *view;
    M720SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 vol;
    s32 pan;

    v = fn_1_10BC8(mask);
    view = v;
    dist = fn_1_10C2C(pos, &out, fn_1_10B64(mask), view);
    vol = fn_1_10D80(dist);
    pan = fn_1_10E74(&out.x, (s32 *)view);
    HuAudFXPlayDelayVolPan(id, vol, pan, delay);
}

/* Re-pans a playing sound at a world position. */
s16 fn_1_129E8(u16 mask, s32 id, Vec *pos)
{
    M720SNDVIEW *view;
    M720SNDVIEW *v;
    Vec out;
    s16 pan;

    v = fn_1_10BC8(mask);
    view = v;
    fn_1_10C2C(pos, &out, fn_1_10B64(mask), view);
    pan = fn_1_10E74(&out.x, (s32 *)view);
    HuAudFXPanning(id, pan);
    return pan;
}

/* Sets the voice pan of a character from a world position. */
void fn_1_12CB8(u16 mask, s32 charNo, Vec *pos)
{
    M720SNDVIEW *view;
    M720SNDVIEW *v;
    Vec out;
    s16 pan;

    v = fn_1_10BC8(mask);
    view = v;
    fn_1_10C2C(pos, &out, fn_1_10B64(mask), view);
    pan = fn_1_10E74(&out.x, (s32 *)view);
    CharModelVoicePanSet(charNo, pan);
}

/* Sets the volume of a playing sound from the distance to the camera. */
s32 fn_1_12F78(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_10B64(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_10D80(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

/* Sets the voice volume of a character from the distance to the camera. */
void fn_1_13118(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_10B64(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_10D80(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Sets voice pan and volume of a character from a world position. */
void fn_1_132B0(u16 mask, s32 charNo, Vec *pos)
{
    M720SNDVIEW *view;
    M720SNDVIEW *v;
    Vec out;
    s16 pan;
    s16 vol;
    HU3D_CAMERA *cam;
    HU3D_CAMERA *c;
    Vec d;

    v = fn_1_10BC8(mask);
    view = v;
    fn_1_10C2C(pos, &out, fn_1_10B64(mask), view);
    pan = fn_1_10E74(&out.x, (s32 *)view);
    CharModelVoicePanSet(charNo, pan);
    cam = fn_1_10B64(mask);
    c = cam;
    PSVECSubtract(&c->pos, pos, &d);
    vol = fn_1_10D80(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}
#pragma dont_inline on

s32 fn_1_136FC(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

/* std::map header init (see SPRCACHE). */
void fn_1_144E0(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* Creates the bss_78 map singleton. */
void fn_1_13734(void)
{
    SPRCACHE *m = lbl_1_bss_78;

    if (m == 0) {
        SPRCACHE *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            SPRCACHE *self = n;
            SPRCACHE *base;
            SPRCACHE *res;

            lbl_1_bss_78 = self;
            base = self;
            fn_1_144E0(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

void *fn_1_144D4(void *m)
{
    return (u8 *)m + 4;
}

void *fn_1_144DC(void *m)
{
    return m;
}

void fn_1_14CB4(void *a)
{
}

void fn_1_14CB8(void *a)
{
}

void fn_1_14CE4(void *alloc, void *p)
{
}

/* operator delete(allocator, ptr, n). */
void fn_1_14CBC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* ===== Job r1p10: sprite cache (std::map<int, ANIMDATA *>) ===== */
#pragma dont_inline on
#pragma dont_inline off
static SPRNODE **SprRootA(SPRCACHE *m)
{
    return &m->root;
}

static u32 SprSizeA(SPRCACHE *m)
{
    return m->size;
}

static u8 SprLessP(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
#pragma dont_inline on
#pragma dont_inline off
void fn_1_13994(void)
{
    SPRCACHE *m = lbl_1_bss_78;

    if (m == 0) {
        SPRCACHE *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            SPRCACHE *self = n;
            SPRCACHE *base;
            SPRCACHE *res;

            lbl_1_bss_78 = self;
            base = self;
            fn_1_144E0(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_137B4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRootA(m);

            if (*p != 0) {
                SPRNODE **q = SprRootA(m);

                fn_1_14074(m, *q);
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
void fn_1_13838(void)
{
    SPRCACHE *t = lbl_1_bss_78;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRootA(m);

                if (*p != 0) {
                    SPRNODE **q = SprRootA(m);

                    fn_1_14074(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_78 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline on

#pragma dont_inline off
void fn_1_13A14(void)
{
    SPRCACHE *t = lbl_1_bss_78;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRootA(m);

                if (*p != 0) {
                    SPRNODE **q = SprRootA(m);

                    fn_1_14074(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_78 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline on

/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

#pragma dont_inline off
static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_138D4(s32 id)
{
    SPRCACHE *a = lbl_1_bss_78;
    SPRCACHE *b = a;
    SPRCACHE *m = b;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    ANIMDATA *anim;

    fn_1_13F68(&it.n, m, &id);
    cur = it;
    {
        SPRNODE **er = SprRootA(m);

        end.n = (SPRNODE *)er;
    }
    if (cur.n != end.n) {
        return (ANIMDATA *)SprDeref(&cur)->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    {
        ANIMDATA **vp = (ANIMDATA **)&fn_1_13E40(m, &id)->val;

        *vp = anim;
    }
    HuSprAnimLock(anim);
    return anim;
}
#pragma dont_inline on


/* Preloads a list of sprite data numbers. */
#pragma dont_inline off
void fn_1_13AB0(s32 *ids, s32 count)
{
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
        a = lbl_1_bss_78;
        b = a;
        m = b;
        m2 = m;
        fn_1_13F68(&it.n, m2, &k);
        cur = it;
        {
            SPRCACHE *em = m;
            SPRNODE **er = SprRootA(em);

            e.n = (SPRNODE *)er;
        }
        if (cur.n != e.n) {
            SPRPAIR *pp = SprDeref(&cur);
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            SPRCACHE *m3 = m;
            ANIMDATA **vp = (ANIMDATA **)&fn_1_13E40(m3, &k)->val;
            ANIMDATA **vp2 = vp;

            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
#pragma dont_inline on

#pragma dont_inline off
ANIMDATA *fn_1_13BA0(s32 id)
{
    s32 k = id;
    SPRCACHE *a = lbl_1_bss_78;
    SPRCACHE *b = a;
    SPRCACHE *m = b;
    SPRCACHE *m2 = m;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    ANIMDATA *anim;
    ANIMDATA *ret;

    fn_1_13F68(&it.n, m2, &k);
    cur = it;
    {
        SPRCACHE *e = m;
        SPRNODE **er = SprRootA(e);

        end.n = (SPRNODE *)er;
    }
    if (cur.n != end.n) {
        ret = (ANIMDATA *)SprDeref(&cur)->val;
    } else {
        SPRCACHE *m3;

        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = (ANIMDATA **)&fn_1_13E40(m3, &k)->val;
            ANIMDATA **vp2 = vp;

            *vp2 = anim;
        }
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}
#pragma dont_inline on

/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */
#pragma dont_inline off
void fn_1_13C7C(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT)
{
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
    a = lbl_1_bss_78;
    b = a;
    m = b;
    m2 = m;
    fn_1_13F68(&it.n, m2, &k);
    cur = it;
    {
        SPRCACHE *e = m;
        SPRNODE **volatile er = &e->root;
        SPRNODE **er2 = er;

        end.n = (SPRNODE *)er2;
    }
    if (cur.n != end.n) {
        ret = (ANIMDATA *)SprDeref(&cur)->val;
    } else {
        SPRCACHE *m3;

        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **volatile vp = (ANIMDATA **)&fn_1_13E40(m3, &k)->val;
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
#pragma dont_inline on

#pragma dont_inline off
SPRCACHE *fn_1_13DC4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRootA(m);

        if (*p != 0) {
            SPRNODE **q = SprRootA(m);

            fn_1_14074(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
SPRPAIR *fn_1_13E40(SPRCACHE *m, s32 *key)
{
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRootA(m);
    SPRNODE **cr = SprRootA(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    ANIMDATA *v;
    SPRPAIR pair;

    while (cur != 0) {
        parent = cur;
        if (SprLessP(&m->cmp, key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || SprLessP(&m->cmp, &pred->pair.key, key) != 0) {
        v = NULL;
        pair.key = *key;
        pair.val = v;
        return &fn_1_14520(m, parent, left, upd, &pair)->pair;
    }
    return &pred->pair;
}

/* lower_bound-style find: returns out (the iterator slot), *out = the node with key, or end() (= &m->root). */
SPRNODE **fn_1_13F68(SPRNODE **out, SPRCACHE *m, s32 *key)
{
    SPRNODE **volatile ret = out;
    SPRNODE **cr = SprRootA(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRootA(m);

    while (cur != 0) {
        u8 *volatile cmp = &m->cmp;

        if (SprLessP(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best != (SPRNODE *)&m->root) {
        u8 *volatile c1 = &m->cmp;
        u8 *volatile c2 = c1;

        if (SprLessP(&m->cmp, key, &best->pair.key) == 0) {
            *ret = best;
            return ret;
        }
    }
    *ret = (SPRNODE *)&m->root;
    return ret;
}

#pragma dont_inline on

#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3
/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_14074(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_14074(m, (c)->right); \
    } \
    fn_1_144DC(m); \
    fn_1_14CE4(m, &(c)->pair); \
    fn_1_14CBC(fn_1_144D4(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_144DC(m); \
    fn_1_144D4(m); \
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
    fn_1_14CB8(m); \
    fn_1_14CB4(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_14074(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14074(m, (c)->right);      }      fn_1_14CE4(fn_1_144DC(m), &(c)->pair);      fn_1_14CBC(fn_1_144D4((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14074(m, (c)->right);      }      fn_1_14CE4(fn_1_144DC(m), &(c)->pair);      fn_1_14CBC(fn_1_144D4((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_144DC(m);      fn_1_144D4((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14074(m, (c)->right);      }      fn_1_14CE4(fn_1_144DC(m), &(c)->pair);      fn_1_14CBC(fn_1_144D4((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14074(m, (c)->right);      }      fn_1_14CE4(fn_1_144DC(m), &(c)->pair);      fn_1_14CBC(fn_1_144D4((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_144DC(m);      fn_1_144D4((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_14CB8(m);      fn_1_14CB4(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14074(m, (c)->right);      }      fn_1_14CE4(fn_1_144DC(m), &(c)->pair);      fn_1_14CBC(fn_1_144D4((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14074(m, (c)->right);      }      fn_1_14CE4(fn_1_144DC(m), &(c)->pair);      fn_1_14CBC(fn_1_144D4((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_144DC(m);      fn_1_144D4((void *)((SPRCACHE *)m));      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14074(m, (c)->right);      }      fn_1_14CE4(fn_1_144DC(m), &(c)->pair);      fn_1_14CBC(fn_1_144D4((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14074(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_14074(m, (c)->right);      }      fn_1_14CE4(fn_1_144DC(m), &(c)->pair);      fn_1_14CBC(fn_1_144D4((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_144DC(m);      fn_1_144D4((void *)((SPRCACHE *)m));      OpDelete(b);      }      fn_1_14CB8(m);      fn_1_14CB4(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#pragma dont_inline off
/* Allocates a node under `parent`, links it and rebalances. */
SPRNODE *fn_1_14520(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if (SprSizeA(m) > (u32)(maxn - 1)) {
        fprintf(&__files[2], (const char *)lbl_1_data_860);
        fn_800F6464();
    }
    {
        SPRNODE **volatile hdr = &m->root;

        n = OpNew(0x14);
    }
    if (n == 0) {
        fprintf(&__files[2], (const char *)lbl_1_data_87B);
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

        fn_1_14688(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}


/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_14CE8(s32 size)
{
    void *p;

    switch (lbl_1_rodata_D38) {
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

/* ===== Job r1p10 part 2 ===== */

/* Member function pointer thunks. */
asm void fn_1_14EA4(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt skip
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
skip:
    mtctr r12
    bctr
}

asm void fn_1_14ED8(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt skip
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
skip:
    mtctr r12
    bctr
}

asm void fn_1_14F34(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt skip
    lwzx r12, r4, r12
    lwzx r12, r12, r11
skip:
    mtctr r12
    bctr
}

/* Binds a ptmf to an object adjustment. */
M720PTMF *fn_1_14F5C(s32 adj, M720PTMF *src, M720PTMF *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* Sprite cache holder release: clears the singleton. */
SPRCACHE *fn_1_14C58(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        lbl_1_bss_78 = NULL;
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Heading state helpers. */
void fn_1_15A3C(M720WRAP *w, f32 t);

void fn_1_1556C(M720HEAD *h, f32 v)
{
    fn_1_15A3C((M720WRAP *)h->ang, v);
    h->stkX = 0.0f;
    h->stkY = 0.0f;
    h->btnDown = 0;
    h->btn = 0;
}

void fn_1_15A3C(M720WRAP *w, f32 t)
{
    w->val = fn_1_15B28(w, t);
}

void fn_1_155D4(M720HEAD *h, s32 bits)
{
    h->btn |= bits;
}

void fn_1_155E4(M720HEAD *h, s32 bits)
{
    h->btnDown |= bits;
}

void fn_1_155F4(M720HEAD *h)
{
    h->btnDown |= 0x200;
}

void fn_1_15614(M720HEAD *h)
{
    h->btn |= 0x100;
}

/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
struct M720Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
};

typedef struct M720CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M720CAMENT;

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_16C68. */
typedef struct M720Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M720VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M720VEC b; /* f32[] sphere radii */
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
} M720SOLVE;

/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M720Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M720SPHERE;

/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M720Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M720VPORT;

#pragma dont_inline on

void fn_1_18444(M720VEC *v);
M720VEC *fn_1_184A0(M720VEC *v, s16 del);


#pragma dont_inline on

/* std::vector accessors. */
#pragma dont_inline off
static u32 GVec_Cap(M720VEC *v)
{
    return v->unk0;
}

static u32 GVec_MaxA(void *a)
{
    return 0x3FFFFFFF;
}

static u32 GVec_MaxB(void *a)
{
    return GVec_MaxA(a);
}

static u32 GVec_MaxC(M720VEC *v)
{
    return GVec_MaxB(v);
}

static void **GVec_DataRef(M720VEC *v)
{
    return &v->data;
}

static u32 GVec_Size1(M720VEC *v)
{
    return v->count;
}

static u32 GVec_Size2(M720VEC *v)
{
    return GVec_Size1(v);
}

static Vec *GVec_Begin(M720VEC *v)
{
    Vec **pd = (Vec **)&v->data;

    return *pd;
}

static Vec *GVec_PtAt(M720VEC *v, s32 i)
{
    Vec **pd = (Vec **)&v->data;

    return *pd + i;
}

static void **GVec_PPAt(M720VEC *v, s32 i)
{
    void ***pd = (void ***)&v->data;

    return *pd + i;
}

static f32 *GVec_FAt(M720VEC *v, s32 i)
{
    f32 **pd = (f32 **)&v->data;

    return *pd + i;
}
#pragma dont_inline on

/* vector<float>::reserve(n); the elements are moved as plain words. */
void fn_1_17AF8(M720VEC *v, u32 n)
{
    s32 *old;
    s32 *nbuf;
    s32 *src;
    s32 *dst;
    s32 *end;
    s32 *nb;

    if (n > GVec_Cap(v)) {
        void **pd;
        void **pd2;
        M720VEC *volatile al;

        if (n > GVec_MaxC(v)) {
            fprintf(&__files[2], (const char *)lbl_1_data_90C);
            fn_800F6464();
        }
        pd = GVec_DataRef(v);
        old = *pd;
        pd2 = GVec_DataRef(v);
        al = v;
        nbuf = OpNew(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], (const char *)lbl_1_data_8D5);
            fn_800F6464();
        }
        {
            s32 *t = nbuf;

            *pd2 = t;
        }
        if (old != 0) {
            void **pd3 = GVec_DataRef(v);

            nb = *pd3;
            end = old + v->count;
            dst = nb;
            for (src = old; src < end; src++) {
                *dst = *src;
                dst++;
            }
            OpDelete(old);
        }
        {
            M720VEC *self = v;

            self->unk0 = n;
        }
    }
}

/* vector<Vec>::reserve(n). */
void fn_1_18220(M720VEC *v, u32 n)
{
    M720VEC tmp;
    Vec *nbuf;
    Vec *src;
    Vec *dst;

    if (n > (u32)v->unk0) {
        if (n > 0x15555555) {
            fprintf(&__files[2], (const char *)lbl_1_data_90C);
            fn_800F6464();
        }
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        nbuf = OpNew(n * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], (const char *)lbl_1_data_8D5);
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
            OpDelete(tmp.data);
        }
    }
}

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
void fn_1_17C2C(M720VEC *v, Vec *pos, u32 n, Vec *val)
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
        fprintf(&__files[2], (const char *)lbl_1_data_8EF);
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
        M720VEC tmp;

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
        nbuf = OpNew(cap * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], (const char *)lbl_1_data_8D5);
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
            OpDelete(tmp.data);
        }
    }
}

#pragma dont_inline off
/* Collects the sphere centers and radii into the solver and moves them into view space. */
extern f32 lbl_1_rodata_E74;
s32 fn_1_16CF8(M720SOLVE *s, M720LOOK *look, M720VEC *arr)
{
    f32 r;
    M720SPHERE **volatile ptmp;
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
    M720SPHERE *sp;
    M720SPHERE ***pd;
    M720SPHERE **pp;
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
    fn_1_18444(&s->a);
    s->b.count = 0;
    fn_1_18220(&s->a, cnt);
    fn_1_17AF8(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M720SPHERE ***)&arr->data;
        ptmp = (M720SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_E74) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_17C2C(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_64F8((M720INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
static f32 M720_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M720_Min2(f32 a, f32 b)
{
    return M720_Min1(a, b);
}

static f32 M720_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M720_Max2(f32 a, f32 b)
{
    return M720_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
void fn_1_16EC0(M720SOLVE *s, void *b)
{
    M720VPORT *vp = b;
    s32 n = s->a.count;
    s32 cnt = n;
    s32 i;
    f32 *radii;
    Vec *pts;

    {
        f32 **pr = (f32 **)&s->b.data;
        f32 *r1 = *pr;

        radii = r1;
    }
    {
        Vec **pp = (Vec **)&s->a.data;
        Vec *p1 = *pp;

        pts = p1;
    }
    s->zmin = pts[0].z - radii[0];
    for (i = 1; i < cnt; i++) {
        f32 *rp;
        Vec *pp2;
        f32 t;
        f32 cur;
        f32 m;

        {
            f32 **q = (f32 **)&s->b.data;
            f32 *x = *q + i;

            rp = x;
        }
        {
            Vec **q = (Vec **)&s->a.data;

            pp2 = *q + i;
        }
        t = pp2->z - *rp;
        cur = s->zmin;
        m = M720_Min2(cur, t);
        s->zmin = m;
    }
    s->aspect = vp->w / vp->h;
    s->tanHalf = (f32)tan(vp->fov / 2);
    s->halfW = s->aspect * (s->tanHalf * ((vp->w - (vp->mLeft + vp->mRight)) / vp->w));
    s->halfH = s->tanHalf * ((vp->h - (vp->mTop + vp->mBottom)) / vp->h);
}

/* Bounding box (in view space at the nearest depth) of all spheres. */
void fn_1_17060(M720SOLVE *s)
{
    s32 cnt = GVec_Size1(&s->a);
    s32 i;

    s->xmin = GVec_Begin(&s->a)->x;
    s->xmax = GVec_Begin(&s->a)->x;
    s->ymax = GVec_Begin(&s->a)->y;
    s->ymin = GVec_Begin(&s->a)->y;
    for (i = 0; i < cnt; i++) {
        Vec *p = GVec_PtAt(&s->a, i);
        f32 dz = p->z - s->zmin;
        f32 ex;
        f32 ey;
        f32 cur;
        f32 v;
        volatile f32 t2;
        volatile f32 t3;

        if (dz < 0.0f) {
            continue;
        }
        ex = s->halfW * dz + *GVec_FAt(&s->b, i);
        ey = s->halfH * dz + *GVec_FAt(&s->b, i);
        v = p->x - ex;
        cur = s->xmin;
        t2 = M720_Min2(cur, v);
        t3 = t2;
        s->xmin = t3;
        v = p->x + ex;
        cur = s->xmax;
        t2 = M720_Max2(cur, v);
        t3 = t2;
        s->xmax = t3;
        v = p->y + ey;
        cur = s->ymax;
        t2 = M720_Max2(cur, v);
        t3 = t2;
        s->ymax = t3;
        v = p->y - ey;
        cur = s->ymin;
        t2 = M720_Min2(cur, v);
        t3 = t2;
        s->ymin = t3;
    }
}

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_17338(M720SOLVE *s)
{
    f32 sx;
    f32 sy;
    f32 m;

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    sy = s->sy;
    sx = s->sx;
    m = M720_Max2(sx, sy);
    s->result = m;
}
#pragma dont_inline on

#pragma dont_inline off
static f32 M720_Clamp01(f32 x)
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
void fn_1_1740C(M720SOLVE *s, void *b)
{
#define vp ((M720VPORT *)b)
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
        k = M720_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M720_Clamp01(vp->biasX);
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
void fn_1_1771C(M720SOLVE *s, M720LOOK *look)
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

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_16C68(M720SOLVE *s, M720LOOK *look, void *b, M720VEC *arr)
{
    if (fn_1_16CF8(s, look, arr) > 0) {
        fn_1_16EC0(s, b);
        fn_1_17060(s);
        fn_1_17338(s);
        fn_1_1740C(s, b);
        fn_1_1771C(s, look);
    }
}

/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_16754(M720LOOK *look, void *b, M720VEC *list)
{
    M720SOLVE s;
    M720SOLVE *sp = &s;
    M720VEC *va = &sp->a;
    M720VEC *va2 = va;
    M720VEC *vb;
    M720VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_16C68(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_184A0(&s.a, 0);
    return res;
}

#pragma dont_inline off
/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M720_VecDtor(Vec *x)
{
    return x;
}
/* vector<Vec>::clear (Vec has no destructor). */
void fn_1_18444(M720VEC *v)
{
    Vec *it;
    Vec *begin;
    Vec **pd;

    pd = (Vec **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        M720_VecDtor(it);
    }
    v->count = 0;
}

/* vector<Vec> dtor shape/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
M720VEC *fn_1_184A0(M720VEC *v, s16 del)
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
            M720_VecDtor(it);
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline on

#pragma dont_inline on

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_1632C(M720LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_15F48(M720LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1632C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off

/* Sets the camera pitch to an absolute angle (degrees). */
void fn_1_1600C(M720LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1632C(look, &x, &y, &z);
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
void fn_1_16264(M720LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_162D0(M720LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1632C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera to world matrix. */
void fn_1_163D4(M720LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

void fn_1_16490(M720LOOK *look, Vec *d);

/* Moves the camera by v given in view space. */
void fn_1_16428(M720LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_16490(look, &d);
}

/* Translates position and target by d. */
void fn_1_16490(M720LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* Moves the camera to pos, dragging the target along. */
void fn_1_16578(M720LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_165E4(M720LOOK *look, Vec *a, Vec *b, f32 t)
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

void fn_1_166DC(M720CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_1671C(M720LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* ===== Job r1p11: small vector / registry / map / camera motion / char model helpers ===== */

/* Camera solver destructor: frees the radii buffer and the sphere vector. */
M720SOLVE *fn_1_16820(M720SOLVE *s, s16 del)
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
                fn_1_184A0(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

/* std::vector<int> destructors (free the buffer, optionally the object). */
M720INTVEC *fn_1_168EC(M720INTVEC *thisP, s16 del)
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

M720INTVEC *fn_1_16980(M720INTVEC *thisP, s16 del)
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

/* vector<void *> fill constructor. */
#pragma dont_inline off
void fn_1_17A00(M720VEC *v, u32 n, s32 *valp)
{
    s32 **pd;
    s32 *volatile tmp;
    s32 *p;
    s32 *p2;
    M720VEC *self;
    u32 k;
    s32 *it;
    s32 **pd2;

    if (n != 0) {
        if (n > VecMaxSize((M720INTVEC *)v)) {
            fprintf(&__files[2], (char *)lbl_1_data_8C0);
            fn_800F6464();
        }
        pd = (s32 **)&v->data;
        tmp = (s32 *)v;
        p = OpNew(n * 4);
        if (p == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_8D5);
            fn_800F6464();
        }
        p2 = p;
        *pd = p2;
        self = v;
        v->count = n;
        self->unk0 = n;
        k = n;
        pd2 = (s32 **)&v->data;
        it = *pd2;
        while (k != 0) {
            *it = *valp;
            it++;
            k--;
        }
    }
}

#pragma dont_inline on
/* Solve the camera for a single target pointer: builds the one element list, runs the solver, returns the result. */
f32 fn_1_16A0C(M720LOOK *look, void *b, void *target)
{
    M720SOLVE s;
    M720VEC list;
    M720VEC *lp = &list;
    M720VEC *lp2;
    M720SOLVE *sp;
    M720VEC *va;
    M720VEC *va2;
    M720VEC *vb;
    M720VEC *vb2;
    void *d2;
    void *d;
    f32 ret;
    f32 res2;
    f32 res;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_17A00(lp2, 1, (s32 *)&target);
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
    fn_1_16C68(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;
        OpDelete(d);
    }
    fn_1_184A0(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;
        OpDelete(d2);
    }
    return ret;
}

M720INTVEC *fn_1_16B48(M720INTVEC *thisP, s16 del)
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

M720INTVEC *fn_1_16BDC(M720INTVEC *thisP, s16 del)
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

/* Viewport record defaults: 576x480, margins 16/16/40/40, fov pi/4, bias 0.5. */
void fn_1_177E4(M720VPORT *v)
{
    v->w = 576.0f;
    v->h = 480.0f;
    v->mLeft = 16.0f;
    v->mRight = 16.0f;
    v->mTop = 40.0f;
    v->mBottom = 40.0f;
    v->fov = 0.7853982f;
    v->biasX = 0.5f;
    v->biasY = 0.5f;
}

/* Apply the viewport fov (radians converted to degrees) and aspect to camera bit. */
void fn_1_17878(M720VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, 57.29578f * v->fov, near, far, v->w / v->h);
}

/* Read the camera fov back into the viewport record (degrees to radians). */
void fn_1_178F0(M720VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = 0.017453292f * v->fov;
}

void *fn_1_17948(M720VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_184A0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_179A8(M720VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_184A0(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Camera motion object: model record (s16 handle), base object at +4, camera motion id. */
typedef struct M720CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M720CAMMOTION;

/* Create the camera model for the motion, start it on camera bit, hide it and set its speed to 1. */
void fn_1_1866C(M720CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_23FC4((M720MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_243A0((M720MODELREC *)thisP, 0);
    fn_1_25168((M720MODELREC *)thisP, 1.0f, 1);
}

M720CAMMOTION *fn_1_18544(M720CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1FE90(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_930;
    thisP->vtbl = lbl_1_data_930 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1866C(thisP, bit);
    fn_1_2400C((M720MODELREC *)thisP, 0x40000002);
    return thisP;
}

M720CAMMOTION *fn_1_185DC(M720CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_930;
        thisP->vtbl = lbl_1_data_930 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1FF6C((M720OBJ *)thisP->base, 0);
        if (thisP != 0) {
            fn_1_23FC4((M720MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* True while the model handle is valid. */
s32 fn_1_187A8(M720CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

void fn_1_186F8(M720CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_187A8(thisP)) {
        s16 m = (s16)(s32)thisP->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_18754(M720CAMMOTION *thisP)
{
    if ((u8)fn_1_187A8(thisP)) {
        s16 m = (s16)(s32)thisP->model;

        Hu3DCameraMotionOff(m);
    }
}

/* Longest motion time of the model. */
f32 fn_1_250CC(M720MODELREC *thisP)
{
    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

/* Progress 0..1 of the camera motion (time / max time); 0 when the model is gone. */
f32 fn_1_187DC(M720CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return 0.0f;
    }
    return fn_1_24FE0((M720MODELREC *)thisP) / fn_1_250CC((M720MODELREC *)thisP);
}

/* True when no motion shift is running and the motion has ended. */
u8 fn_1_25310(M720MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* Releases the model once its motion has ended. */
void fn_1_18854(M720CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_25310((M720MODELREC *)thisP)) {
        fn_1_23FC4((M720MODELREC *)thisP, -1);
    }
}

M720MODELREC *fn_1_188C4(M720MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_23FC4((M720MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M720MOTVEC *fn_1_189A8(M720MOTVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_199EC(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

M720MOTVEC *fn_1_18A08(M720MOTVEC *v, s16 del)
{
    if (v != 0) {
        fn_1_199EC(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Char model default ctor: no model, no char id, empty motion cache. */
M720CHAR *fn_1_18A60(M720CHAR *c)
{
    M720CHAR *self = c;
    M720MOTVEC *m1;
    M720MOTVEC *m2;

    self->model = -1;
    c->id = -1;
    m1 = &c->mots;
    m2 = m1;
    m2->cap = 0;
    m2->count = 0;
    m2->data = NULL;
    return c;
}

void fn_1_18BCC(M720CHAR *c, s16 model, s32 id)
{
    fn_1_23FC4((M720MODELREC *)c, model);
    c->id = id;
}

/* Create the char motion for data number key and add it to the motion cache. */
void fn_1_18C10(M720CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M720MOTENT *pos;
    M720MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = (void **)&c->mots.data;
    pos = (M720MOTENT *)*pd + c->mots.count;
    fn_1_193B4(&c->mots, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* Switch the char to the motion of data number key unless it is already playing; attr picks the attribute bits. */
void fn_1_18D58(M720CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_191A8(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_24044((M720MODELREC *)c, resetBits);
        fn_1_2400C((M720MODELREC *)c, setBits);
    }
}

void fn_1_18F18(M720CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_191A8(c, key), attr);
}

void fn_1_18F54(M720CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* Motion time of the char (minus one frame while a shift is running). */
f32 fn_1_18F90(M720CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - 1.0f;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_18FFC(M720CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_19030(M720CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_19074(M720CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

void fn_1_190B0(M720CHAR *c, u32 key)
{
    s16 model = (s16)(s32)c->model;

    Hu3DMotionOverlaySet(model, fn_1_191A8(c, key));
}

void fn_1_19104(M720CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_1914C(M720CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* Copies a camera look record (pos, up, target). */
void fn_1_19B44(M720LOOK *dst, M720LOOK *src)
{
    M720LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/* Event map constructor: empty map (size 0, root null, begin = end). */
void fn_1_1BCC0(EVMAP *m, u8 *cmp, u8 *cmp2)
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

/* Priority queue range constructor: copies [first, last) into a fresh buffer (vector(first, last)). */
void fn_1_1E23C(M720PQ *q, M720QENT *first, M720QENT *last, u8 *a)
{
    u32 n = last - first;
    M720QENT *buf;
    M720QENT *dst;
    s32 maxn = 0x0FFFFFFF;

    if ((u32)q->count > (u32)maxn) {
        fprintf(&__files[2], (char *)lbl_1_data_157C);
        fn_800F6464();
    }
    if (n != 0) {
        buf = OpNew(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_1591);
            fn_800F6464();
        }
        q->data = buf;
        q->cap = n;
        dst = q->data;
        for (; first != last; first++) {
            M720QENT *p = dst;

            if (p != 0) {
                QENT_COPY(p, first)
            }
            dst++;
            q->count++;
        }
    }
}

/* make_heap for the event queue (earlier due time on top). */
void fn_1_1EF08(M720QENT *first, M720QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M720QENT *pp;
    M720QENT *cr;
    M720QENT *cl;
    s32 child;
    s32 ci;
    M720QENT *cp;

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
                M720QENT tmp;
                u8 c;
                u8 *pc;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                c = *cmp;
                pc = &c;
                fn_1_1F090(first, n, child, &tmp, pc);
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

/* Priority queue copy constructor: copy the range, then make_heap. */
M720PQ *fn_1_1EBD8(M720PQ *v, u8 *cmp, M720PQ *src)
{
    M720PQ *self = v;
    M720PQ *self2 = self;
    M720PQ *src2 = src;
    u8 c1;
    u8 *pc1;
    u8 c2;
    u8 *pc2;
    M720QENT *last;
    M720QENT *first;
    M720QENT *mfirst;
    M720QENT *mlast;
    M720QENT **pd;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    pc1 = &c1;
    pd = &src->data;
    last = *pd + src->count;
    pd = &src->data;
    first = *pd;
    fn_1_1E23C(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd = &v->data;
    mlast = *pd + v->count;
    pd = &v->data;
    mfirst = *pd;
    fn_1_1EF08(mfirst, mlast, pc2);
    return v;
}

/* Event hub constructor: empty map, empty queue, registers itself as the singleton (bss_88), frame 0, time 0. */
M720EVHUB *fn_1_19BA4(M720EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M720PQ vec;
    M720EVHUB *self = p;
    M720PQ *v1;
    M720PQ *v2;

    fn_1_1BCC0(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->cap = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1EBD8(&p->queue, &t2, &vec);
    fn_1_1E154(&vec, 0);
    lbl_1_bss_88 = p;
    p->frame = 0;
    p->time = 0.0f;
    return p;
}

void *fn_1_19C5C(M720PQ *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1E154(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_19CC4(M720PQ *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1E154(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_19D24(M720PQ *v, s16 del)
{
    if (v != 0) {
        fn_1_1E154(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* Listener map destructor (tree erase from the root). */
EVMAP *fn_1_19D7C(EVMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            EVNODE **p = EvRoot(m);

            if (*p != 0) {
                EVNODE **q = EvRoot(m);

                fn_1_1B38C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* Event hub destructor: clears the singleton, destroys the queue and the listener map. */
M720EVHUB *fn_1_19E00(M720EVHUB *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_88 = NULL;
        if (&p->queue != 0) {
            if (&p->queue != 0) {
                if (&p->queue != 0) {
                    fn_1_1E154(&p->queue, 0);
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

                    fn_1_1B38C(&p->map, (EVNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* Listener set destructor inside the event map pair. */
EVPAIR *fn_1_1A10C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1BD00((SPRCACHE *)&p->set, (SPRNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* Calls f on the listener set of every key of the map. */
void fn_1_1A1A0(EVMAP *m, M720FUNCTOR *f)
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

        fn_1_1B12C(s, &f);
        fn_1_1B2D4(&it);
    }
}

/* Event send for a prepared message: delay > 0 queues it, otherwise it fires now. */
void fn_1_1A6E0(M720EVMSG *msg, f32 delay)
{
    M720EVHUB *volatile hubt = lbl_1_bss_88;
    M720EVHUB *hub = hubt;

    if (hub != 0) {
        if (delay > 0.0f) {
            f32 t = hub->time + delay;
            M720QENT ent;
            M720QENT *volatile qp;

            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_1EB44(&hub->queue, qp);
        } else {
            EV_FIRE(hub, msg)
        }
    }
}

#pragma dont_inline off
/* Listener map destructor (tree erase from the root). */
EVMAP *fn_1_1B034(EVMAP *m, s16 del)
{
    if (m != 0) {
        EVNODE **p = EvRoot(m);

        if (*p != 0) {
            EVNODE **q = EvRoot(m);

            fn_1_1B38C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Map destructor (tree erase from the root). */
SPRCACHE *fn_1_1B0B0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1BD00(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* View holder destructor: clears the singleton. */
void *fn_1_1DED8(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* map::lower_bound(key) by int key: *out = first node whose key is not less than *key (or end). */
SPRNODE **fn_1_1F670(SPRNODE **out, SPRCACHE *m, s32 *key)
{
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);
    SPRNODE **o1;
    SPRNODE **o2;

    while (cur != 0) {
        if (SprLessR(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    *out = best;
    o1 = out;
    o2 = o1;
    return out;
}

/* map::upper_bound(key): *out = first node whose key is greater than *key (or end). */
SPRNODE **fn_1_1F708(SPRNODE **out, SPRCACHE *m, s32 *key)
{
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);
    SPRNODE **o1;
    SPRNODE **o2;

    while (cur != 0) {
        if (SprLessR(&m->cmp, key, &cur->pair.key) != 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    *out = best;
    o1 = out;
    o2 = o1;
    return out;
}
#pragma dont_inline on

typedef struct M720FVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*call)(M720FUNCTOR *f, s32 *ev);
} M720FVTBL;

/* Broadcast an event: call every listener registered for its key (ev[1]). */
void fn_1_1F3FC(M720LISTENERS *b, s32 *ev)
{
    SPRCACHE *m = b->map;
    SPRCACHE *mp = m;
    SPRNODE *it;
    SPRNODE *end;
    SPRNODE *lo;
    SPRNODE *hi;

    fn_1_1F670(&lo, mp, ev + 1);
    it = lo;
    fn_1_1F708(&hi, mp, ev + 1);
    end = hi;
    while (it != end) {
        SPRPAIR *pr = &it->pair;
        M720FUNCTOR *f = pr->val;

        ((M720FVTBL *)f->vtbl)->call(f, ev);
        fn_1_1B2D4(&it);
    }
}

#pragma dont_inline off
/* Holder of one listener map: destroys the map and frees it. */
void *fn_1_1F4A4(SPRCACHE **pp, s16 del)
{
    if (pp != 0) {
        SPRCACHE *m = *pp;

        if (m != 0) {
            if (m != 0) {
                if (m != 0) {
                    SPRNODE **p = SprRoot(m);

                    if (*p != 0) {
                        SPRNODE **q = SprRoot(m);

                        fn_1_1F7A0(m, *q);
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

SPRCACHE *fn_1_1F544(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1F7A0(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1F5F4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1F7A0(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* Unlinks an engine object from its type list (via its own list node). */
void *fn_1_1FF14(M720LNODE *v, s16 del)
{
    if (v != 0) {
        fn_1_2253C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline off
SPRCACHE *fn_1_20064(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_2180C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* Number of engine objects of a type: walks the type's list. */
s32 fn_1_209E8(s32 key)
{
    SPRNODE *volatile end;
    SPRNODE *found;
    SPRNODE *volatile it;
    s32 keyc;
    M720LNODE *volatile t1;
    M720LNODE *volatile t2;
    M720LNODE *volatile hd;
    M720REG *tmp = (M720REG *)lbl_1_bss_18;
    M720REG *tmp2 = tmp;
    M720REG *tmp3 = tmp2;
    M720REG *reg = tmp3;
    M720REG *r23;
    SPRNODE *e1;
    SPRNODE *e2;
    SPRPAIR *pp;
    M720LNODE *head;
    M720LNODE *p;
    M720LNODE *p1;
    M720LNODE *p2;
    s32 n;

    keyc = key;
    fn_1_20D88(&found, &reg->types, &keyc);
    it = found;
    r23 = tmp3;
    e1 = (SPRNODE *)&r23->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        head = NULL;
    } else {
        pp = &it->pair;
        head = (M720LNODE *)pp->val;
    }
    if (head == 0) {
        return 0;
    }
    n = 0;
    p1 = head->prev;
    p2 = p1;
    p = p2;
    hd = head;
    while (p != hd) {
        n++;
        t1 = p->prev;
        t2 = t1;
        p = t2;
    }
    return n;
}

#pragma dont_inline off
/* Map find: *out = node of key, or end(). */
SPRNODE *fn_1_21100(SPRNODE **out, SPRCACHE *m, s32 *key)
{
    SPRNODE **cr = SprRoot2(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot2(m);

    while (cur != 0) {
        if (SprLessR(&m->cmp, &cur->pair.key, key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLessR(&m->cmp, key, &best->pair.key) != 0) {
        *out = (SPRNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}
#pragma dont_inline on

/* Node alloc + insert + rebalance for the hook maps (same as fn_1_21E0C). */
SPRNODE *fn_1_21F74(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], (char *)lbl_1_data_1687);
        fn_800F6464();
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], (char *)lbl_1_data_166D);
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

        fn_1_14688(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

#pragma dont_inline off
/* map::operator[](key): finds or inserts a null value, returns the pair. */
SPRPAIR *fn_1_20E94(SPRCACHE *m, s32 *key)
{
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot2(m);
    SPRNODE **cr = SprRoot2(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    SPRPAIR pair;

    while (cur != 0) {
        parent = cur;
        if (SprLessR(&m->cmp, key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || SprLessR(&m->cmp, &pred->pair.key, key) != 0) {
        pair.val = NULL;
        pair.key = *key;
        return &fn_1_21F74(m, parent, left, upd, &pair)->pair;
    }
    return &pred->pair;
}
#pragma dont_inline on

/* Moves all nodes of this list to the end of other (splice), unless this is empty. */
void fn_1_22624(M720LNODE *thisP, M720LNODE *other)
{
    u8 empty = 0;

    if (thisP->prev == thisP && thisP->prev == thisP->next) {
        empty = 1;
    }
    if (empty == 0) {
        M720LNODE *o = other;
        M720LNODE *first = thisP->prev;
        M720LNODE *last = thisP->next;

        thisP->prev = thisP;
        thisP->next = thisP;
        first->next = o->next;
        last->prev = o;
        o->next->prev = first;
        o->next = last;
    }
}

/* Unlinks a list node (and makes it a lone node). */
void fn_1_225A0(M720LNODE *n)
{
    n->prev->next = n->next;
    n->next->prev = n->prev;
    n->prev = n;
    n->next = n;
}

#define LNODE_EMPTY(var, h)     var = 0;     if ((h)->prev == (h) && (h)->prev == (h)->next) {         var = 1;     }

/* Calls fn on every object of the list; fn may unlink the object, so the list is walked through a temporary one. */
void fn_1_22274(M720LNODE *list, void (*fn)(void *obj))
{
    u8 e1;
    u8 e2;

    LNODE_EMPTY(e1, list)
    if (e1 == 0) {
        M720LNODE tmp;
        M720LNODE *t = &tmp;

        fn_1_22530((void **)t);
        fn_1_22624(list, &tmp);
        goto check;
        do {
            M720LNODE *a = tmp.prev;
            M720LNODE *b = a;
            M720LNODE *n = b;

            fn_1_225A0(n);
            fn_1_225F4(n, list);
            fn(n);
        check:
            LNODE_EMPTY(e2, &tmp)
        } while (e2 == 0);
        fn_1_2253C(&tmp, 0);
    }
}

/* Calls virtual slot 3 (update) of an engine object. */
void fn_1_203FC(void *volatile obj)
{
    ((void (**)(void *))((M720OBJ *)obj)->vtbl)[3](obj);
}

/* Iterator operator!=: result in ne. */
#define ITER_NE(ne, a, b)     eq = (*(a) == *(b));     eq2 = eq;     ne = (eq2 == 0);

/* Runs one type of the registry: pre hook, update of every object of the type, post hook. */
void fn_1_20430(M720REG *reg, SPRPAIR *pair)
{
    s32 key = pair->key;
    SPRNODE *found;
    SPRNODE *it;
    SPRNODE *end;
    SPRNODE *e0;
    SPRNODE *e1;
    SPRNODE **pend;
    SPRNODE **pit;
    SPRNODE **pit2;
    u8 eq;
    u8 eq2;
    u8 ne;

    if (fn_1_209E8(key) != 0) {
        e0 = (SPRNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pend = &end;
        fn_1_21100(&found, &reg->pre, &key);
        it = found;
        pit = &it;
        pit2 = &it;
        ITER_NE(ne, pit, pend)
        if (ne != 0) {
            ((void (*)(void))fn_1_20E94(&reg->pre, &key)->val)();
        }
        fn_1_22274((M720LNODE *)pair->val, fn_1_203FC);
        e0 = (SPRNODE *)&reg->post.root;
        e1 = e0;
        end = e1;
        pend = &end;
        fn_1_21100(&found, &reg->post, &key);
        it = found;
        pit = &it;
        ITER_NE(ne, pit, pend)
        if (ne != 0) {
            ((void (*)(void))fn_1_20E94(&reg->post, &key)->val)();
        }
    }
}

/* Set erase(iterator): advances the iterator, fixes begin, rebalances and frees the node. */
void fn_1_220DC(SPRCACHE *s, SPRNODE **it)
{
    SPRNODE *node = *it;
    SPRNODE **pb = &s->begin;
    SPRNODE *volatile bg = *pb;

    if (*it == bg) {
        SPRNODE **pbeg = &s->begin;

        if ((*it)->right != 0) {
            SPRNODE *x = (*it)->right;
            SPRNODE *y;

            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            u32 *pq;
            SPRNODE *g;
            SPRNODE *vg;

            pq = &(*it)->parent;
            vg = (SPRNODE *)(*pq & ~1);
            g = vg;
            while (*it != g->left) {
                u32 *pp = &(*it)->parent;
                SPRNODE *a = (SPRNODE *)(*pp & ~1);
                SPRNODE *b = a;

                *it = b;
                pq = &(*it)->parent;
                vg = (SPRNODE *)(*pq & ~1);
                g = vg;
            }
            {
                u32 *pp = &(*it)->parent;
                SPRNODE *e = (SPRNODE *)(*pp & ~1);
                SPRNODE *f = e;

                *it = f;
            }
        }
        {
            SPRNODE **src = it;

            *pb = *src;
        }
    }
    {
        SPRNODE **rp = &s->root;

        fn_1_1D01C((FNNODE *)node, (FNNODE *)*rp);
    }
    OpDelete(node);
    {
        s32 *sp = &s->size;

        (*sp)--;
    }
}

#pragma dont_inline off
/* map::erase(key): returns 1 when the key was present. */
u8 fn_1_20FBC(SPRCACHE *m, s32 *key)
{
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);
    SPRNODE *res;
    SPRNODE *it;

    while (cur != 0) {
        if (SprLessR(&m->cmp, &cur->pair.key, key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLessR(&m->cmp, key, &best->pair.key) != 0) {
        res = (SPRNODE *)&m->root;
    } else {
        res = best;
    }
    if (res == (SPRNODE *)&m->root) {
        return 0;
    }
    it = res;
    fn_1_220DC(m, &it);
    return 1;
}
#pragma dont_inline on

#pragma dont_inline off
/* map::insert(pair) for the hook maps. */
struct M720SprIns_s *fn_1_21C78(struct M720SprIns_s *out, SPRCACHE *m, SPRPAIR *pair)
{
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot2(m);
    SPRNODE **cr = SprRoot2(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (SprLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || SprLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        SPRNODE *nn = fn_1_21F74(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_164C;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_164D;
    return out;
}
#pragma dont_inline on

/* Set (fn != 0) or clear (fn == 0) the pre hook of a type. */
void fn_1_2074C(s32 key, void (*fn)(void))
{
    M720REG *tmp = (M720REG *)lbl_1_bss_18;
    M720REG *tmp2 = tmp;
    M720REG *reg = tmp2;
    SPRNODE *found;
    SPRNODE *it;
    SPRNODE *end;
    SPRNODE *e0;
    SPRNODE *e1;
    SPRNODE **pend;
    SPRNODE **pit;
    SPRNODE **pit2;
    u8 eq;
    u8 eq2;
    u8 ne;

    if (fn == 0) {
        fn_1_20FBC(&reg->pre, &key);
    } else {
        e0 = (SPRNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pend = &end;
        fn_1_21100(&found, &reg->pre, &key);
        it = found;
        pit = &it;
        pit2 = &it;
        ITER_NE(ne, pit, pend)
        if (ne == 0) {
            SPRPAIR pair;
            struct M720SprIns_s ins;

            pair.key = key;
            pair.val = fn;
            fn_1_21C78(&ins, &reg->pre, &pair);
        } else {
            fn_1_20E94(&reg->pre, &key)->val = fn;
        }
    }
}

/* ===== Job r1p12 ===== */

/* Set (fn != 0) or clear (fn == 0) the post hook of a type. */
void fn_1_20854(s32 key, void (*fn)(void))
{
    M720REG *tmp = (M720REG *)lbl_1_bss_18;
    M720REG *tmp2 = tmp;
    M720REG *reg = tmp2;
    SPRNODE *found;
    SPRNODE *it;
    SPRNODE *end;
    SPRNODE *e0;
    SPRNODE *e1;
    SPRNODE **pend;
    SPRNODE **pit;
    SPRNODE **pit2;
    u8 eq;
    u8 eq2;
    u8 ne;

    if (fn == 0) {
        fn_1_20FBC(&reg->post, &key);
    } else {
        e0 = (SPRNODE *)&reg->post.root;
        e1 = e0;
        end = e1;
        pend = &end;
        fn_1_21100(&found, &reg->post, &key);
        it = found;
        pit = &it;
        pit2 = &it;
        ITER_NE(ne, pit, pend)
        if (ne == 0) {
            SPRPAIR pair;
            struct M720SprIns_s ins;

            pair.key = key;
            pair.val = fn;
            fn_1_21C78(&ins, &reg->post, &pair);
        } else {
            fn_1_20E94(&reg->post, &key)->val = fn;
        }
    }
}

/* Returns the object list head of a type, or NULL. */
void *fn_1_2095C(s32 key)
{
    M720REG *tmp = (M720REG *)lbl_1_bss_18;
    M720REG *tmp2 = tmp;
    M720REG *reg = tmp2;
    SPRNODE *found;
    SPRNODE *volatile it;
    SPRNODE *volatile end;
    SPRNODE *e0;
    SPRNODE *e1;
    SPRPAIR *pp;

    fn_1_20D88(&found, &reg->types, &key);
    it = found;
    e0 = (SPRNODE *)&reg->types.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        return NULL;
    }
    pp = &it->pair;
    return pp->val;
}

#pragma dont_inline off
/* Map destructors (std::map<int, ptr>): free all nodes. */
SPRCACHE *fn_1_20C0C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_2180C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_20C88(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_2120C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_20D0C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_2120C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* Registry holder destructor: clears the singleton. */
void *fn_1_22218(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Engine object dtor that only unlinks the node. */
void *fn_1_22364(M720LNODE *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_2253C(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Inserts this before other in a circular list. */
void fn_1_225C4(M720LNODE *thisP, M720LNODE *other)
{
    M720LNODE *o = other;

    thisP->next = o;
    thisP->prev = o->prev;
    o->prev->next = thisP;
    o->prev = thisP;
}

/* Singly linked view of a list node (merge sort works on the first-word chain). */
typedef struct M720Lsn_s {
    struct M720Lsn_s *next;
} M720LSN;

typedef u8 (*M720LSNCMP)(M720LSN *, M720LSN *);

/* Splits the chain in the middle: cuts after the middle node and returns the second half. */
M720LSN *fn_1_22E0C(M720LSN *a)
{
    M720LSN *fast = a->next;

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

/* Merges two sorted chains. */
M720LSN *fn_1_22E60(M720LSNCMP cmp, M720LSN *a, M720LSN *b)
{
    M720LSN *head;
    M720LSN **tail = &head;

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

/* list::sort(cmp): sort the first-word chain, then rebuild the back links. */
void fn_1_226AC(M720LNODE *thisP, M720LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->prev == thisP && thisP->prev == thisP->next) {
        empty = 1;
    }
    if (empty == 0) {
        M720LSN *n;
        M720LNODE *p;

        thisP->next->prev = NULL;
        n = fn_1_22764(cmp, (M720LSN *)thisP->prev);
        thisP->prev = (M720LNODE *)n;
        p = thisP;
        while (n != 0) {
            ((M720LNODE *)n)->next = p;
            p = (M720LNODE *)n;
            n = n->next;
        }
        thisP->next = p;
        p->prev = thisP;
    }
}

#pragma dont_inline reset
M720LSN *fn_1_22764(M720LSNCMP cmp, M720LSN *volatile head)
{
    M720LSN *a;
    M720LSN *second;

    if (head == 0) {
        return NULL;
    }
    if (head->next == 0) {
        return head;
    }
    a = head;
    second = fn_1_22E0C(a);
    a = fn_1_22764(cmp, a);
    second = fn_1_22764(cmp, second);
    return fn_1_22E60(cmp, a, second);
}
#pragma dont_inline on

#pragma dont_inline off
/* Default attributes applied to every new model. */
void fn_1_23A48(M720MODELREC *thisP)
{
    if (lbl_1_bss_A0 != 0) {
        fn_1_2400C(thisP, 0x4000);
    }
    if (lbl_1_bss_A1[0] != 0) {
        fn_1_2400C(thisP, 0x40000040);
        fn_1_2400C(thisP, 0x40000001);
    }
}

M720MODELREC *fn_1_23AC4(M720MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_23A48(thisP);
    return thisP;
}

/* Model wrappers: the model id is the first field of M720MODELREC. */
u8 fn_1_23CE0(s32 n)
{
    u8 r = 0;

    switch (n) {
        case 0:
            r = 1;
            break;
        case 1:
            r = 2;
            break;
        case 2:
            r = 4;
            break;
        case 3:
            r = 8;
            break;
        case 4:
            r = 16;
            break;
    }
    return r;
}

M720MODELREC *fn_1_23E60(M720MODELREC *thisP, M720MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_23A48(thisP);
    return thisP;
}

M720MODELREC *fn_1_23F10(M720MODELREC *thisP, M720MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_23A48(thisP);
    return thisP;
}
#pragma dont_inline on

u32 fn_1_2407C(M720MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

void fn_1_240B0(M720MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

Vec *fn_1_24174(M720MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

Vec *fn_1_24204(M720MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

f32 fn_1_2429C(M720MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_24320(M720MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

u8 fn_1_24410(M720MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_2445C(M720MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

/* Ambient colour (x, y, z = R, G, B). */
void fn_1_24508(M720MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

Mtx *fn_1_2456C(M720MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_2458C(M720MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);
}

void fn_1_245F4(M720MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

HSF_OBJECT *fn_1_24638(M720MODELREC *thisP, const char *name)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* Collects every HSF object of the model into out (vector of object pointers). */
void fn_1_24684(M720MODELREC *thisP, M720INTVEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            s32 **pd = (s32 **)&out->data;
            s32 *at = (s32 *)((u8 *)*pd + out->count * 4);

            fn_1_64F8(out, at, 1, (s32 *)obj);
        }
    }
}

/* vector<ptr>::erase(it): shifts the tail down, returns it. */
s32 **fn_1_25670(M720INTVEC *v, s32 **it)
{
    s32 **end;
    s32 **dst;
    s32 **src;
    s32 ***pd;
    u32 n;
    s32 **e0;

    pd = (s32 ***)&v->data;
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

/* Collects every HSF object of the model into out, then removes the ones whose name is not in names. */
void fn_1_248E8(M720MODELREC *thisP, M720INTVEC *out, M720VEC *names)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            s32 *o2 = (s32 *)obj;
            s32 **pd = (s32 **)&out->data;
            s32 *at = (s32 *)((u8 *)*pd + out->count * 4);

            fn_1_64F8(out, at, 1, o2);
        }
    }
    if ((u32)out->count != 0 && (u32)names->count != 0) {
        u32 i;
        u32 volatile cnt;

        for (i = 0; i < (cnt = names->count); i++) {
            char **volatile b1;
            char **volatile b2;
            char **volatile e1;
            char **volatile e2;
            char **volatile pn;
            char **volatile er;
            char **it;
            void **pb = (void **)&out->data;

            b1 = *pb;
            b2 = b1;
            it = b2;

            while (it != (e2 = (e1 = (char **)((u8 *)*(void **)&out->data + out->count * 4)))) {
                void **pnd = (void **)&names->data;
                char **p2;

                pn = (char **)((u8 *)*pnd + i * 4);
                p2 = pn;
                if (strcmp(*p2, *it) == 0) {
                    er = (char **)fn_1_25670(out, (s32 **)it);
                    it = er - 1;
                }
                it++;
            }
        }
    }
}

void fn_1_24730(M720MODELREC *thisP, M720INTVEC *out, char *name)
{
    M720VEC tmp;
    M720VEC *a = &tmp;
    M720VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_17A00(b, 1, (s32 *)&name);
    fn_1_248E8(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

M720INTVEC *fn_1_247C8(M720INTVEC *thisP, s16 del)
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

M720INTVEC *fn_1_2485C(M720INTVEC *thisP, s16 del)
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

/* Object visibility bits live in the const data (+8) flags. */
void fn_1_24A94(M720MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_24AF8(M720MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_24B5C(M720MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_24B8C(M720MODELREC *thisP)
{
    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_24BBC(M720MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_24BF4(M720MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_24C24(M720MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_24C88(M720MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_24CE8(M720MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_24D48(M720MODELREC *thisP, char *objName)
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

void fn_1_24DDC(M720MODELREC *thisP, char *objName)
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

Vec *fn_1_24E70(M720MODELREC *thisP, char *objName, Vec *out)
{
    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_24EC0(M720MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

void fn_1_24EF8(M720MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

void fn_1_24F30(M720MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_24F68(M720MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_25064(M720MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_25098(M720MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_25100(M720MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_25134(M720MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

void fn_1_25270(M720MODELREC *thisP, f32 speed, u8 inFrames)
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

/* 1 when the shape motion is absent or finished. */
s32 fn_1_25378(M720MODELREC *thisP)
{
    u32 attr;
    f32 t0;
    f32 t;
    f32 mx0;
    f32 mx;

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

u8 fn_1_254A0(M720MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_254E4(M720MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void fn_1_25514(M720MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_25544(M720MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_25584(M720MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_255C4(M720MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

/* Moves model dst to the position of an object of this model. */
void fn_1_255F4(M720MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

void fn_1_25648(void)
{
    lbl_1_bss_A0 = 1;
}

void fn_1_2565C(void)
{
    lbl_1_bss_A1[0] = 1;
}

/* Motion vector destructor wrappers. */
M720MOTVEC *fn_1_2576C(M720MOTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            fn_1_26614(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M720MOTVEC *fn_1_257CC(M720MOTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_26614(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Copy ctor: links the model of src and starts with an empty motion cache. */
M720MODELREC *fn_1_25824(M720MODELREC *thisP, M720MODELREC *src)
{
    M720MOTVEC *a;
    M720MOTVEC *v;

    fn_1_23F10(thisP, src);
    a = &thisP->mots;
    v = a;
    v->cap = 0;
    v->count = 0;
    v->data = NULL;
    return thisP;
}

/* Loads the motion of a data number into the model and caches it. */
void fn_1_2591C(M720MODELREC *thisP, s32 dataNum)
{
    void *d;
    s16 id;
    s16 mot;
    s16 m2;
    s32 k;
    M720MOTENT ent;
    M720MOTENT **pd;
    M720MOTENT *pos;

    d = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    id = (s16)thisP->model;
    mot = Hu3DJointMotion(id, d);
    m2 = (s16)mot;
    k = dataNum;
    ent.key = k;
    ent.mot = (s16)m2;
    pd = &thisP->mots.data;
    pos = *pd + thisP->mots.count;
    fn_1_25FDC(&thisP->mots, pos, 1, &ent);
}

/* Plays the cached motion for key unless it is already current. attr bits 7 set, others reset. */
void fn_1_25A7C(M720MODELREC *thisP, s32 key, s32 attr)
{
    s16 mot;
    s16 t;
    s16 cur;
    s32 setBits;
    s32 resetBits;
    s16 e0;
    s16 mdl;
    s16 e1;
    s16 e2;

    e0 = (s16)(s32)thisP->model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)thisP->model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_25E60(thisP, key);
    if (mot != cur) {
        e1 = (s16)(s32)thisP->model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)thisP->model;
        Hu3DMotionSpeedSet(e2, lbl_1_rodata_1100);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_24044((M720MODELREC *)thisP, resetBits);
        fn_1_2400C((M720MODELREC *)thisP, setBits);
    }
}

void fn_1_25C84(M720MODELREC *thisP, s32 key)
{
    s16 id = (s16)thisP->model;
    s16 id2;

    Hu3DMotionOverlaySet(id, fn_1_25E60(thisP, key));
    id2 = (s16)thisP->model;
    Hu3DMotionOverlaySpeedSet(id2, 1.0f);
}

void fn_1_25CFC(M720MODELREC *thisP, s32 key, u32 attr)
{
    s16 id = (s16)thisP->model;
    s16 id2;

    Hu3DMotionShapeSet(id, fn_1_25E60(thisP, key));
    id2 = (s16)thisP->model;
    Hu3DMotionShapeSpeedSet(id2, 1.0f);
    fn_1_24044(thisP, 0x400001C0);
    fn_1_2400C(thisP, attr & 0x400001C0);
    if ((attr & ~0x40000000) & 0x40000100) {
        fn_1_24F30(thisP, fn_1_25134(thisP));
    }
}

void fn_1_25DCC(M720MODELREC *thisP, s32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_25E60(thisP, key), attr);
}

/* 1 when no shift motion is playing. */
s32 fn_1_25E08(M720MODELREC *volatile thisP)
{
    s16 id = (s16)thisP->model;

    return Hu3DMotionShiftIDGet(id) < 0;
}

/* vector<M720MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_25FDC(void *vec, void *posp, u32 n, void *valp)
{
    M720MOTVEC *v = vec;
    M720MOTENT *pos = posp;
    M720MOTENT *val = valp;
    M720MOTENT *end;
    M720MOTENT *old;
    M720MOTENT *nbuf;
    M720MOTENT *p;
    M720MOTENT *q;
    M720MOTVEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x1FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], (char *)lbl_1_data_1720);
        fn_800F6464();
    }
    if (v->count + n <= v->cap) {
        end = v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                p->key = q->key;
                p->mot = q->mot;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                p->key = q->key;
                p->mot = q->mot;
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
                p->key = q->key;
                p->mot = q->mot;
            }
            for (p = pos, k = n; k != 0; k--) {
                p->key = val->key;
                p->mot = val->mot;
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->cap != 0) ? v->cap : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = OpNew(cap * sizeof(M720MOTENT));
        if (nbuf == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_173D);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.cap = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            p->key = q->key;
            p->mot = q->mot;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            p->key = val->key;
            p->mot = val->mot;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            p->key = q->key;
            p->mot = q->mot;
            p++;
            tmp.count++;
        }
        {
            u32 t0 = tmp.cap;
            M720MOTENT *t1 = tmp.data;
            u32 t2 = tmp.count;

            tmp.cap = v->cap;
            tmp.data = v->data;
            tmp.count = v->count;
            v->cap = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_266A0(&tmp);
        if (tmp.data != 0) {
            OpDelete(tmp.data);
        }
    }
}

/* init_by_array. */
void fn_1_26770(M720MT *r, u32 *key, u32 len)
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

/* genrand_real variants. */
#pragma dont_inline off
f32 fn_1_26E1C(M720MT *r)
{
    return fn_1_26934(r) * 2.3283064e-10f;
}

f32 fn_1_26FE0(M720MT *r)
{
    return (0.5f + fn_1_26934(r)) * 2.3283064e-10f;
}
#pragma dont_inline on

/* Group (team) of a player slot. */
s32 fn_1_27848(s32 *self)
{
    return GwPlayerConf[*self].grp;
}

/* Difficulty of a player slot. */
s32 fn_1_27890(s32 *self)
{
    return GwPlayerConf[*self].dif;
}

/* Rumble of a player slot (type 0 short, 1 medium, 2 long); lbl_1_data_1758 = rumble enabled. */
void fn_1_278AC(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_1758 != 0) {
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

/* vector<u16>(n, value) constructor body: allocates n entries and fills them. */
void fn_1_285B0(M720S16VEC *v, u32 n, u16 *valp)
{
    u16 *p;
    u16 **pd;
    M720S16VEC *vv;
    M720S16VEC *v2;
    u32 k;
    u16 *it;
    u16 **pd2;
    u32 a;
    u32 b;
    u32 c;
    M720S16VEC *t0;
    u16 *p2;

    if (n != 0) {
        t0 = v;
        a = 0x7FFFFFFF;
        b = a;
        c = b;
        if (n > c) {
            fprintf(&__files[2], (char *)lbl_1_data_175C);
            fn_800F6464();
        }
        pd = (u16 **)&v->data;
        vv = v;
        p = OpNew(n * 2);
        if (p == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_1771);
            fn_800F6464();
        }
        p2 = p;
        *pd = p2;
        v2 = v;
        v->count = n;
        v2->cap = n;
        k = n;
        pd2 = (u16 **)&v->data;
        it = *pd2;
        while (k != 0) {
            *it = (u16)*valp;
            it++;
            k--;
        }
    }
}

/* ===== Job r1p13: pad readers, rumble check, RNG entry points ===== */

extern u8 lbl_1_data_175A[2]; /* s16 vector fill value (0) */
extern u32 lbl_1_rodata_1178[4]; /* rumble bit per pad */

#define M720_CHROBJ ((M720CHAROBJ *)p)

/* init_genrand. */
void fn_1_266FC(M720MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

#pragma dont_inline off
f32 fn_1_2752C(M720MT *r)
{
    u32 v = fn_1_26934(r) >> 9;

    return v * 1.1920929e-7f;
}
#pragma dont_inline on

/* True when every human player's pad is connected and has rumble. */
s32 fn_1_2797C(void)
{
    M720S16VEC v;
    M720S16VEC *pv;
    M720S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s32 ok;
    s16 *old;
    s16 *old2;
    s16 *at;
    s16 pad;
    s32 t;

    if ((s32)GwCommon.vibrateF == 0) {
        return 0;
    }
    pv = &v;
    pv2 = pv;
    pv2->cap = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_285B0(pv2, 4, (u16 *)lbl_1_data_175A);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_1FD8(&v, at, 1, &GwPlayerConf[i].padNo);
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
        s16 *pp = v.data + j;
        s16 *pp2 = pp;

        pad = *pp2;
        if ((s16)HuPadStatGet(pad) == 0) {
            if ((HuPadRumbleGet() & lbl_1_rodata_1178[(s16)pad]) != 0) {
                cnt++;
            }
        }
    }
    ok = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        OpDelete(old2);
    }
    return ok;
}

/* Pad readers for the char object's pad (padNo -1 = COM / no pad -> 0). */
#pragma dont_inline off
static s32 M720_ChrIsCom(void *p)
{
    return GwPlayerConf[M720_CHROBJ->slot].iscom != 0;
}

static s32 M720_ChrPad(void *p)
{
    s32 pad;

    if ((u8)M720_ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[M720_CHROBJ->slot].padNo;
    }
    return pad;
}

#define M720_PADREAD_U16(name, expr) \
    u16 name(void *p) \
    { \
        s32 pad = M720_ChrPad(p); \
        u16 v; \
        if (pad < 0) { \
            v = 0; \
        } else { \
            v = (expr); \
        } \
        return v; \
    }
#define M720_PADREAD_F32(name, expr) \
    f32 name(void *p) \
    { \
        s32 pad = M720_ChrPad(p); \
        f32 v; \
        if (pad < 0) { \
            v = 0.0f; \
        } else { \
            v = (expr); \
        } \
        return v; \
    }
#define M720_PADREAD_U8(name, expr) \
    u8 name(void *p) \
    { \
        s32 pad = M720_ChrPad(p); \
        u8 v; \
        if (pad < 0) { \
            v = 0; \
        } else { \
            v = (expr); \
        } \
        return v; \
    }

u16 fn_1_27B34(void *p)
{
    s32 pad = M720_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtn[pad];
    }

    return v;
}

u16 fn_1_27BE4(void *p)
{
    s32 pad = M720_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnDown[pad];
    }

    return v;
}

u16 fn_1_27C94(void *p)
{
    s32 pad = M720_ChrPad(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnRep[pad];
    }

    return v;
}

f32 fn_1_27D44(void *p)
{
    s32 pad = M720_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}
M720_PADREAD_F32(fn_1_27E0C, HuPadStkYf[pad])
M720_PADREAD_F32(fn_1_27ED4, HuPadSubStkXf[pad])
M720_PADREAD_F32(fn_1_27F9C, HuPadSubStkYf[pad])
M720_PADREAD_F32(fn_1_28064, HuPadTrigLf[pad])
M720_PADREAD_F32(fn_1_2812C, HuPadTrigRf[pad])
M720_PADREAD_U8(fn_1_281F4, HuPadDStk[pad])
M720_PADREAD_U8(fn_1_282A0, HuPadDStkRep[pad])
M720_PADREAD_U8(fn_1_2834C, HuPadDStkDown[pad])
M720_PADREAD_U16(fn_1_283F8, (u16)(s32)HuPadStkDirGet(pad))
M720_PADREAD_U16(fn_1_284A4, (u16)(s32)HuPadSubStkDirGet(pad))
#pragma dont_inline on

/* Height of the character in the char object's slot. */
f32 fn_1_28550(M720CHAROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

/* Sets the rumble enabled flag. */
void fn_1_285A0(u8 v)
{
    lbl_1_data_1758 = v;
}

/* Seeds the game RNG (instance bss_A8). */
void fn_1_286AC(u32 seed)
{
    fn_1_266FC((M720MT *)lbl_1_bss_A8, seed);
}

/* Random float in [0, 1) with 24 bits. */
f32 fn_1_28760(void)
{
    return fn_1_2752C((M720MT *)lbl_1_bss_A8);
}

/* Static init: seeds the RNG with the MT default seed. */
void fn_1_28810(void)
{
    fn_1_266FC((M720MT *)lbl_1_bss_A8, 5489);
}

/* ===== Job r1p13: engine object construction (game ctor and its parts) ===== */

extern void *Timer_ctor(void *timer, s32 type);
extern void Timer_PosSet(void *timer, f32 x, f32 y);
extern void fn_1_2934C(void *thread, u32 stackSize);
extern void fn_1_286AC(u32 seed);
extern u32 OSGetTick(void);

/* Empty map constructors of the registry (types, then pre and post hooks). */
void fn_1_217CC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

void fn_1_21DCC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* Event hub holder ctor: registers itself in bss_1C and news the event hub (bss_88). */
void *fn_1_1A230(void *self)
{
    M720EVHUB *hub;

    lbl_1_bss_1C = (s32)self;
    hub = OpNew(sizeof(M720EVHUB));
    if (hub != 0) {
        M720EVHUB *h = hub;
        M720PQ vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M720PQ *v;
        M720PQ *v2;
        M720EVHUB *h2;
        M720EVHUB *h3;

        h2 = h;
        fn_1_1BCC0(&h2->map, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->cap = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1EBD8(&h->queue, &t2, &vec);
        fn_1_1E154(&vec, 0);
        lbl_1_bss_88 = h;
        h->frame = 0;
        h->time = 0.0f;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* Registry ctor: becomes the singleton (bss_18), builds the three maps. */
M720REG *fn_1_1FFD8(M720REG *thisP)
{
    M720REG *self;
    SPRCACHE *mpre;
    SPRCACHE *mpost;
    u8 types[2];
    u8 pre[2];
    u8 post[2];

    lbl_1_bss_18 = thisP;
    self = thisP;
    fn_1_217CC(&self->types, &types[0], &types[1]);
    mpre = &thisP->pre;
    fn_1_21DCC(mpre, &pre[0], &pre[1]);
    mpost = &thisP->post;
    fn_1_21DCC(mpost, &post[0], &post[1]);
    return thisP;
}

/* World ctor (singleton bss_20): loads the two animation banks and hides every model record. */
M720WORLD *fn_1_59E8(M720WORLD *thisP)
{
    M720ANIMVEC *v1;
    M720ANIMVEC *v1b;
    M720PTRVEC *v2;
    M720PTRVEC *v2b;
    ANIMDATA *anim;
    ANIMDATA *anim2;
    ANIMDATA *a1;
    ANIMDATA *a2;
    ANIMDATA *a3;
    ANIMDATA *volatile t3;
    ANIMDATA ***pd1;
    ANIMDATA ***pd2;
    ANIMDATA **volatile pos1;
    ANIMDATA *volatile t1;
    ANIMDATA *volatile t2;
    ANIMDATA **volatile pos2;
    M720MODELREC ***pd;
    M720MODELREC **pe;
    volatile s32 cnt;
    s32 n;
    s32 j;

    lbl_1_bss_20 = thisP;
    fn_1_1A95C(thisP);
    thisP->vtbl = lbl_1_data_340;
    v1 = &thisP->anims;
    v1b = v1;
    v1b->cap = 0;
    v1b->count = 0;
    v1b->data = 0;
    v2 = &thisP->things;
    v2b = v2;
    v2b->cap = 0;
    v2b->count = 0;
    v2b->data = 0;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x620007, 0x10000000, 2));
    HuSprAnimLock(anim);
    a1 = anim;
    a2 = a1;
    a3 = a2;
    pd1 = &thisP->anims.data;
    pos1 = *pd1 + thisP->anims.count;
    fn_1_64F8((M720INTVEC *)&thisP->anims, (s32 *)pos1, 1, (s32 *)&a3);
    anim2 = HuSprAnimRead(HuDataSelHeapReadNum(0x620006, 0x10000000, 2));
    HuSprAnimLock(anim2);
    t1 = anim2;
    t2 = t1;
    t3 = t2;
    pd2 = &thisP->anims.data;
    pos2 = *pd2 + thisP->anims.count;
    fn_1_64F8((M720INTVEC *)&thisP->anims, (s32 *)pos2, 1, (s32 *)&t3);
    cnt = thisP->things.count;
    n = cnt;
    for (j = 0; j < n; j++) {
        M720MODELREC **volatile ep;

        pd = &thisP->things.data;
        ep = *pd + j;
        pe = ep;
        fn_1_2400C(*pe, 1);
    }
    fn_1_1AA64((M720FUNCTOR *)thisP, 0);
    fn_1_1AA64((M720FUNCTOR *)thisP, 2);
    return thisP;
}

/* Game object ctor: shell base, thread, timer, engine object, RNG seed and sound ranges. */
M720GAME *fn_1_69A8(M720GAME *thisP)
{
    void *timer;
    u8 *holder;
    void *timer2;
    u8 *holder2;
    u8 *holder3;
    u8 *holder4;
    void *tm;

    GameShell_ctor(&thisP->shell);
    fn_1_2934C(thisP->thread, 0x10000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_388;
    *(void **)thisP->thread = lbl_1_data_388 + 0x18;
    thisP->unk368 = 0;
    thisP->holders = 0;
    timer = OpNew(4);
    if (timer != 0) {
        timer = Timer_ctor(timer, 0);
    }
    timer2 = timer;
    thisP->timer = timer2;
    holder = OpNew(sizeof(M720ENGINE));
    if (holder != 0) {
        holder2 = holder;
        fn_1_1A230(holder2);
        fn_1_1FFD8((M720REG *)(holder2 + 4));
        fn_1_59E8((M720WORLD *)(holder2 + 0x34));
        holder3 = holder2;
        holder = holder3;
    }
    holder4 = holder;
    thisP->engine = (M720ENGINE *)holder4;
    tm = thisP->timer;
    Timer_PosSet(tm, 50.0f, 420.0f);
    fn_1_286AC(OSGetTick());
    fn_1_10FE4(1, 0x30, 0x50, 1.2f);
    fn_1_10FB4(0x68, 0x7F, 100.0f, 1.0f);
    return thisP;
}
