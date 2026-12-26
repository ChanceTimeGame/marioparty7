#define M749DLL_IMPL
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
#include "humath.h"
#include "string.h"
#include "game/animdata.h"
#include "game/misc.h"
#include "game/mgseq.h"
#include "game/process.h"
#include "game/sprite.h"
#define STD_DELETE fn_1_13F2C
#define STD_NEW fn_1_13E2C
#include "REL/std_views.h"

/* C++ `new` expressions: operator new is fn_1_13E2C, and the two effect constructors are fn_1_2B80 / fn_1_34EC. The C
 * definitions carry the mangled names through these defines (symbols.txt names them the same way), so that C++ code
 * can write `new M749BURST(anim)`. */
#define fn_1_13E2C __nw__FUl
#define fn_1_2B80 __ct__11M749Burst_sFP10AnimData_s
#define fn_1_34EC __ct__10M749Dust_sFP10AnimData_s

typedef struct M749Player_s M749PLAYER;
typedef struct M749Com_s M749COM;
typedef struct M749Item_s M749ITEM;
typedef struct M749Pair_s M749PAIR;
typedef struct M749Game_s M749GAME;

typedef struct Ptmf_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} PTMF;
/* Real member function pointer views of a PTMF, for calls from C++ regions (emit __ptmf_scall). */
#pragma cplusplus on
struct M749Cls;
typedef void (M749Cls::*M749PMF)(void);
typedef void (M749Cls::*M749PMFARG)(void *);
#pragma cplusplus reset
typedef struct PlayerRef_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ s32 player;
} PLAYERREF;
typedef struct BaseObj_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[0x18];
    /* 0x1C */ PLAYERREF *owner;
} BASEOBJ;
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
#define GAME_FLAG_BATTLE_MG 0x10010
typedef struct GameShellVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct GameShell_s *(*dtor)(struct GameShell_s *shell, s16 del);
    /* 0x0C */ void (*setup)(struct GameShell_s *shell, OMOBJMAN *objMan);
    /* 0x10 */ void (*update)(struct GameShell_s *shell);
    /* 0x14 */ void (*onExit)(struct GameShell_s *shell);
} GAMESHELLVTBL;
typedef struct GameShell_s {
    /* 0x00 */ GAMESHELLVTBL *vtbl;
    /* 0x04 */ s32 winner[8]; /* player slots, -1 = empty; the group is packed in the high half while sorting */
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
} GAMESHELL;
typedef struct M784IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M784INTVEC;

#define M784_SET_CB(dst, src) \
    do { \
        PTMF cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
typedef struct M784ModelRec_s {
    /* 0x00 */ s16 model;
} M784MODELREC;
typedef struct M784Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M784NODE;
typedef struct M784SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M784SNDVIEW;
typedef struct M784Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M784RANGE;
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
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;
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
typedef struct M784Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M784SPHERE;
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
typedef struct M784Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M784PTMF;
typedef struct M784Bound_s {
    /* 0x0 */ M784PTMF mfn;
    /* 0xC */ void *obj;
} M784BOUND;
typedef struct M784Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M784BOUND bound;
} M784FUNCTOR;
typedef struct M784FnNode_s {
    /* 0x0 */ struct M784FnNode_s *left;
    /* 0x4 */ struct M784FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M784FUNCTOR *key;
} FNNODE;
typedef struct M784FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;
typedef struct M784EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;
typedef struct M784EvNode_s {
    /* 0x0 */ struct M784EvNode_s *left;
    /* 0x4 */ struct M784EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;
typedef struct M784EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;
typedef struct M784EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M784EVMSG;
typedef struct M784QEnt_s {
    /* 0x0 */ M784EVMSG msg;
    /* 0xC */ f32 time;
} M784QENT;
typedef struct M784EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M784VEC queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB;
typedef struct M784PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M784QENT *data;
    /* 0xC */ u8 cmp;
} M784PQ;
typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE;

typedef struct M784RegNode_s {
    /* 0x0 */ struct M784RegNode_s *left;
    /* 0x4 */ struct M784RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ TREEPAIR pair;
} REGNODE;
typedef struct M784RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;
typedef struct M784Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M784REG;
typedef struct M784Lsn_s {
    /* 0x0 */ struct M784Lsn_s *next;
    /* 0x4 */ struct M784Lsn_s *prev;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);
typedef struct M784MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M784MT;
typedef struct M784S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M784S16VEC;


typedef struct M708RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;
typedef struct SprNode_s_781 SPRNODE_781;

struct SprNode_s_781 {
    /* 0x00 */ SPRNODE_781 *left;
    /* 0x04 */ SPRNODE_781 *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ TREEPAIR pair;
};
typedef struct SprCache_s_781 {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRNODE_781 *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRNODE_781 *begin;
} SPRCACHE_781;


typedef struct M781Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ PTMF mfn;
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
typedef struct M781EvHub_s {
    /* 0x00 */ EVMAP_781 map;
    /* 0x10 */ M784PQ queue; /* heap of M784QENT, data = top */
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} EVHUB;
typedef struct M781Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M781CALLER;
typedef struct M781Reg_s {
    /* 0x00 */ SPRCACHE_781 types;
    /* 0x10 */ SPRCACHE_781 pre;
    /* 0x20 */ SPRCACHE_781 post;
} M781REG;
#define SPR_PARR(n) ((SPRNODE_781 *)((n)->parent & ~1))
#define RB_PARRAW(n) ((SPRNODE_781 *)((n)->parent & ~1u))
#define RB_PAR(n) RbParRaw(n)
#define RB_RED(n) RbRedRaw(n)
#define RB_SETPAR(n, p) RbSetParRaw(&(n)->parent, (u32)(p))
#define RB_SETRED(n) ((n)->parent |= 1)
#define RB_SETBLK(n) ((n)->parent &= ~1u)
#define RB_ROTL(xp, w) \
    (xp)->right = (w)->left; \
    if ((w)->left != 0) { \
        RB_SETPAR((w)->left, xp); \
    } \
    RB_SETPAR(w, RB_PARRAW(xp)); \
    if ((xp) == RbParV(xp)->left) { \
        RbParV(xp)->left = (w); \
    } else { \
        RbParV(xp)->right = (w); \
    } \
    (w)->left = (xp); \
    RB_SETPAR(xp, w);
#define RB_ROTR(xp, w) \
    (xp)->left = (w)->right; \
    if ((w)->right != 0) { \
        RB_SETPAR((w)->right, xp); \
    } \
    RB_SETPAR(w, RB_PARRAW(xp)); \
    if ((xp) == RbParV(xp)->right) { \
        RbParV(xp)->right = (w); \
    } else { \
        RbParV(xp)->left = (w); \
    } \
    (w)->right = (xp); \
    RB_SETPAR(xp, w);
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
typedef struct EvIter_s {
    EVNODE_716 *node;
} EVITER;
typedef struct FnIns_s {
    FNNODE_716 *it;
    u8 ok;
} FNINS;
typedef struct EvIns_s {
    EVNODE_716 *it;
    u8 ok;
} EVINS;
typedef struct Delegate_s {
    /* 0x0 */ PTMF pm;
    /* 0xC */ void *self;
} DELEGATE;
typedef struct EngReg_s {
    /* 0x00 */ TREE types;
    /* 0x10 */ TREE pre;
    /* 0x20 */ TREE post;
} ENGREG;

typedef struct M783Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M783OBJ;


#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#define QENT_TMP(t, s) \
    (t).msg = (s)->msg; \
    (t).time = (s)->time;

#define M783_VEC_MAX 0x3FFFFFFF


typedef struct M783TNode_s M783TNODE;

struct M783TNode_s {
    /* 0x00 */ M783TNODE *left;
    /* 0x04 */ M783TNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ TREEPAIR pair;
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
typedef struct M783TIter_s {
    M783TNODE *n;
} M783TIT;
#define QCONS(D, S) \
    { \
        M784QENT *volatile ta = (D); \
        M784QENT *volatile pa = ta; \
        if (pa != 0) { \
            M784QENT *cp = pa; \
            QENT_COPY(cp, (S)) \
            { \
                M784QENT *volatile tb = cp; \
                M784QENT *volatile tc = tb; \
                pa = tc; \
            } \
        } \
    }
#define QCONSV(D, S) \
    { \
        M784QENT *volatile ta = (D); \
        M784QENT *volatile pa = ta; \
        if (pa != 0) { \
            M784QENT *volatile cp = pa; \
            QENT_COPY(cp, (S)) \
            { \
                M784QENT *volatile tb = cp; \
                M784QENT *volatile tc = tb; \
                pa = tc; \
            } \
        } \
    }
typedef struct MgGame_s MGGAME;
typedef struct MgGameVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ MGGAME *(*dtor)(MGGAME *game, s16 del);
    /* 0x0C */ void (*init)(MGGAME *game, OMOBJMAN *objman);
    /* 0x10 */ void (*update)(MGGAME *game);
    /* 0x14 */ void (*end)(MGGAME *game);
} MGGAMEVTBL;
struct MgGame_s {
    /* 0x00 */ MGGAMEVTBL *vtbl;
    /* 0x04 */ s32 players[8];
    /* 0x24 */ s32 result; /* argument of omOvlReturnEx */
    /* 0x28 */ s16 mesId;
    /* 0x2C */ s32 timer;
};

typedef struct M782Model_s {
    /* 0x0 */ s16 id;
} M782MODEL;


typedef struct M782ObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *(*dtor)(void *obj, s16 del);
    /* 0xC */ void (*vf3)(void *obj);
} M782OBJVTBL;
typedef struct M782Obj_s {
    /* 0x00 */ LNODE link;
    /* 0x08 */ M782OBJVTBL *vtbl;
    /* 0x0C */ s32 key;
} M782OBJ;
typedef struct M782Reg_s {
    /* 0x00 */ REGMAP objs;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M782REG;


typedef struct SprNode_s_741 SPRNODE_741;
struct SprNode_s_741 {
    /* 0x00 */ SPRNODE_741 *left;
    /* 0x04 */ SPRNODE_741 *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ s32 key;
    /* 0x10 */ void *val;
};
typedef struct SprCache_s_741 {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRNODE_741 *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRNODE_741 *begin;
} SPRCACHE_741;

typedef struct M741Reg_s {
    /* 0x00 */ SPRCACHE_741 types;
    /* 0x10 */ SPRCACHE_741 pre;
    /* 0x20 */ SPRCACHE_741 post;
} M741REG;
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))
typedef struct M725Timer_s {
    /* 0x0 */ MGTIMER *timer;
    /* 0x4 */ u8 unk4[4];
} M725TIMER;
typedef struct M725Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x338];
    /* 0x368 */ M783REG events;
    /* 0x398 */ M725TIMER timer;
} M725GAME;
typedef struct M725Shot_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ PTMF state;
    /* 0x14 */ u8 active; /* cleared when it hits or is collected */
    /* 0x15 */ u8 dead; /* deleted on the next update */
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 frame;
    /* 0x40 */ s32 sound;
    /* 0x44 */ M784MODELREC model;
} M725SHOT;
typedef struct M725Listener_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
} M725LISTENER;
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
    /* 0x50 */ PTMF state;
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
struct M708Tween_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 frame;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 a;
    /* 0x10 */ f32 b;
};
typedef struct M708Tween_s M708TWEEN;
typedef struct M708SprQ_s M708SPRQ;


struct M708SprQ_s {
    /* 0x00 */ s32 id; /* sprite data number */
    /* 0x04 */ s32 f4;
    /* 0x08 */ s32 bmpNum;
    /* 0x0C */ s32 f0C;
    /* 0x10 */ f32 u0;
    /* 0x14 */ f32 u1;
    /* 0x18 */ f32 v0;
    /* 0x1C */ f32 v1;
    /* 0x20 */ f32 w;
    /* 0x24 */ f32 h;
    /* 0x28 */ f32 x; /* quad centre */
    /* 0x2C */ f32 y;
    /* 0x30 */ f32 sx;
    /* 0x34 */ f32 sy;
    /* 0x38 */ GXColor color;
    /* 0x3C */ M708TWEEN tween;
};
typedef struct M708Ovl_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ s16 grp;
} M708OVL;
typedef struct M741ScoreBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 box;
    /* 0x08 */ s32 f8;
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min x, max x, min y, max y; -1 = unlimited */
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M741SCOREBOX;
typedef struct M784Timer_s M784TIMER;
struct M784Timer_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl0C;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ MGTIMER *timer;
    /* 0x18 */ u8 started; /* set once elapsed passes 270 (the MgTimer is then switched on) */
    /* 0x19 */ u8 unk19;
    /* 0x1C */ f32 elapsed; /* frames/60 since the state started (compared with 270) */
    /* 0x20 */ PTMF cb;
};
typedef struct M725SprRec_s {
    u8 raw[0x50];
} M725SPRREC;
typedef struct M725Icon_s {
    /* 0x00 */ M725SPRREC lit;
    /* 0x50 */ M725SPRREC frame;
} M725ICON;
typedef struct M725IconVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M725ICON *data;
} M725ICONVEC;
typedef struct M725LifeBox_s {
    /* 0x00 */ M783OBJ base; /* vtbl lbl_1_data_898 */
    /* 0x10 */ M741SCOREBOX box; /* vtbl lbl_1_data_898 + 0x10 */
    /* 0x3C */ M725ICONVEC icons;
    /* 0x48 */ s32 max;
    /* 0x4C */ s32 count; /* lit icons */
} M725LIFEBOX;
typedef struct M784Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M784GAME;
typedef struct M784Cell_s {
    /* 0x00 */ M784MODELREC *mdl;
    /* 0x04 */ Vec vel;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec home;
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ M784NODE *node;
} M784CELL;
typedef struct M784ModelSet_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M784MODELREC *bg;
    /* 0x018 */ M784MODELREC *rec[4];
    /* 0x028 */ M784MODELREC *rec2[4];
    /* 0x038 */ M784MODELREC *marks[4][6];
    /* 0x098 */ u8 pad98[0xF8 - 0x98];
    /* 0x0F8 */ s32 arr[4][2];
    /* 0x118 */ s32 timer;
    /* 0x11C */ M784CELL cells[4][6];
    /* 0x65C */ u8 pad65C[4];
    /* 0x660 */ s32 sound;
    /* 0x664 */ PTMF cb;
} M784MODELSET;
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
    /* 0x6C */ PTMF cb;
} M784MARK;
typedef struct M784Particle_s {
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
} M784PARTICLE;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
#define M784_VEC_MAX 0x3FFFFFFF
typedef struct M784GameData_s {
    /* 0x00 */ M784INTVEC vecA;
    /* 0x0C */ M784INTVEC vecB;
} M784GAMEDATA;
typedef struct M784Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M784VEC motions;
} M784CHAR;
typedef struct M784MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M784MOTENT;
typedef struct M784KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M784KILLFN;
typedef struct M784Bind_s {
    /* 0x0 */ u8 (*fn)(M784MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M784BIND;
typedef struct M784Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M784HOOK;
typedef struct M784CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M784CHAR ch;
} M784CHROBJ;
#define CHROBJ ((M784CHROBJ *)p)


typedef struct M782Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M782BCAST;
typedef struct M782Event_s {
    /* 0x0 */ s32 type;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ s32 *id;
} M782EVENT;
typedef struct M782World_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ void *objs[4];
    /* 0x14 */ M784VEC anims; /* ANIMDATA*, killed in the dtor */
    /* 0x20 */ M784VEC things; /* objects with a virtual dtor at fn_1_1D1B4 */
} M782WORLD;
typedef struct M782Spot_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ M782MODEL model;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ s32 slot;
    /* 0x18 */ s32 side;
    /* 0x1C */ Vec goal;
    /* 0x28 */ Vec cur;
    /* 0x34 */ Vec dir;
    /* 0x40 */ Vec rot; /* z is the swing angle */
    /* 0x4C */ f32 spd;
    /* 0x50 */ s32 state;
    /* 0x54 */ M784PTMF cb;
    /* 0x60 */ M782BCAST bc;
} M782SPOT;

typedef struct M782BcPair_s {
    s32 key;
    M784FUNCTOR *f;
} BCPAIR;
typedef struct M782BcNode_s {
    /* 0x0 */ struct M782BcNode_s *left;
    /* 0x4 */ struct M782BcNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ BCPAIR pair;
} BCNODE;
typedef struct M782BcMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ BCNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ BCNODE *begin;
} BCMAP;
typedef struct M782FVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M784FUNCTOR *(*dtor)(M784FUNCTOR *f, s16 del);
    /* 0xC */ void (*call)(M784FUNCTOR *f, s32 *ev);
} M782FVTBL;

#define MOT_COPY(dst, src)     do {         M784MOTENT *c0 = (dst);         M784MOTENT *c1 = c0;         if (c1 != 0) {             M784MOTENT *c2 = c1;             M784MOTENT *c3;             M784MOTENT *c4;             c2->key = (src)->key;             c2->mot = (src)->mot;             c3 = c2;             c4 = c3;             c1 = c4;         }     } while (0)
typedef struct FRange_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} FRANGE;
typedef struct AngleObj_s {
    /* 0x00 */ u16 id;
    /* 0x04 */ FRANGE range;
    /* 0x14 */ f32 f14;
    /* 0x18 */ f32 f18;
    /* 0x1C */ void *p1C;
    /* 0x20 */ void *p20;
} ANGLEOBJ;
typedef struct Functor_s_732 FUNCTOR_732;
typedef struct FnNode_s_732 {
    /* 0x0 */ struct FnNode_s_732 *left;
    /* 0x4 */ struct FnNode_s_732 *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ FUNCTOR_732 *key;
} FNNODE_732;
typedef struct FnSet_s_732 {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE_732 *root;
    /* 0x8 */ FNNODE_732 *begin;
} FNSET_732;
typedef struct EvPair_s_732 {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET_732 set;
} EVPAIR_732;
typedef struct EvNode_s_732 {
    /* 0x0 */ struct EvNode_s_732 *left;
    /* 0x4 */ struct EvNode_s_732 *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR_732 pair;
} EVNODE_732;
typedef struct EvMap_s_732 {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE_732 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE_732 *begin;
} EVMAP_732;
typedef struct SprNode_s_732 SPRNODE_732;

struct SprNode_s_732 {
    /* 0x00 */ SPRNODE_732 *left;
    /* 0x04 */ SPRNODE_732 *right;
    /* 0x08 */ u32 parent; /* bit 0 = red */
    /* 0x0C */ TREEPAIR pair;
};
typedef struct SprMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ SPRNODE_732 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ SPRNODE_732 *begin;
} SPRMAP;
typedef struct Listener_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ SPRMAP *map;
} LISTENER;
typedef struct CtrlOwner_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ Vec pos;
    /* 0x1C */ u8 pad1C[0x1C];
    /* 0x38 */ s32 playerNo;
} CTRLOWNER;
typedef struct CtrlBase_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[0x18];
    /* 0x1C */ CTRLOWNER *owner;
    /* 0x20 */ ANGLEOBJ ang;
} CTRLBASE;
typedef struct PadCtrl_s {
    /* 0x00 */ CTRLBASE base;
    /* 0x44 */ s32 padNo;
} PADCTRL;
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
typedef struct VObj_s {
    struct VObjVtbl_s *vtbl;
} VOBJ;
typedef struct VObjVtbl_s {
    void *rtti[2];
    struct VObj_s *(*dtor)(VOBJ *, s16);
} VOBJVTBL;
typedef struct M777Model_s {
    /* 0x0 */ s16 id;
} M777MODEL;
typedef struct M777VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M777VECV;
typedef struct M777Model2_s {
    /* 0x00 */ M777MODEL m;
    /* 0x04 */ M777VECV motions;
    /* 0x10 */ f32 unk10;
} M777MODEL2;

typedef struct M777HookVt_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *dtor;
    /* 0xC */ void (*draw)(struct M777HookObj_s *obj, void *mtx);
} M777HOOKVT;
typedef struct M777HookObj_s {
    /* 0x0 */ s16 id;
    /* 0x4 */ M777HOOKVT *vt;
} M777HOOKOBJ;


typedef struct M741Particle_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ HU3D_PARTICLE_HOOK cb;
    /* 0x8 */ struct M741Emitter_s *owner;
} M741PARTICLE;

typedef struct M741Model2_s {
    /* 0x00 */ M784MODELREC m;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ M784VEC motions;
} M741MODEL2;

typedef struct M741Emitter_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec dir;
    /* 0x18 */ f32 speed;
    /* 0x1C */ M741PARTICLE part;
    /* 0x28 */ f32 gravity;
} M741EMITTER;

BASEOBJ *fn_1_3C4(BASEOBJ *self, s16 del);
void fn_1_43C(register void *thisP, s32 a1);
void fn_1_48C(void);
void fn_1_E44(M749COM *thisP);
void fn_1_EAC(M725PLAYER *thisP);
void *fn_1_EF0(void *thisP, s16 del);
void *fn_1_F5C(void **thisP, s16 del);
void fn_1_FB4(M782BCAST *b, M784BOUND *bound, s32 key);
void *fn_1_1064(void **thisP, s16 del);
void *fn_1_10BC(void *thisP, s16 del);
void fn_1_1128(register M784FUNCTOR *fp, register void *ap);
void fn_1_15EC(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
void fn_1_1C28(Vec *dst, Vec *src);
void fn_1_1DA8(M725SHOT *thisP);
M784MODELREC *fn_1_2138(M784MODELREC *r, s16 del);
void fn_1_2250(register void *thisP);
void fn_1_2298(M725SHOT *thisP);
void fn_1_2EE0(void);
void fn_1_32C0(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
M784PARTICLE *fn_1_3874(M784PARTICLE *thisP, s16 del);
void fn_1_38EC(void);
ANIMDATA *fn_1_3C98(s32 dataNum);
M784INTVEC *fn_1_3EFC(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_3F90(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_401C(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_40B0(M784INTVEC *thisP, s16 del);
void fn_1_4A48(void *thisP);
void fn_1_4A4C(void *thisP);
void fn_1_4A50(M782WORLD *w, M782EVENT *ev);
M784INTVEC *fn_1_4C00(M784INTVEC *thisP, s16 del);
void fn_1_4C84(M784INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
void fn_1_503C(void);
void fn_1_5044(void);
M784TIMER *fn_1_504C(M784TIMER *thisP, s16 del);
void fn_1_50A8(M784VEC *v);
void fn_1_5418(M784GAME *game);
s32 fn_1_5A18(M749PAIR *a, M749PAIR *b);
void fn_1_5AEC(void);
u8 fn_1_5AF0(M749GAME *thisP);
void *fn_1_5AF8(void **p, s16 del);
u8 **fn_1_5B50(u8 **thisP, s16 del);
f64 fn_1_5BDC(f64 sec);
s32 fn_1_5BF0(s32 sec);
void fn_1_62F4(void);
void fn_1_6328(void);
void fn_1_6330(void);
void *fn_1_6430(void *p, s16 del);
void *fn_1_6490(void *obj, s16 del);
void fn_1_65B0(void);
void *fn_1_69D4(void *p, s16 del);
void *fn_1_6A34(void *obj, s16 del);
void fn_1_6B54(void);
M784MARK *fn_1_7B84(M784MARK *thisP, s16 del);
M784TIMER *fn_1_7C04(M784TIMER *thisP, s16 del);
void fn_1_82C8(M784VEC *v, Vec *pos, u32 n, Vec *volatile val);
M784VEC *fn_1_8878(M784VEC *v, s16 del);
M784VEC *fn_1_8904(M784VEC *v, s16 del);
void fn_1_8990(M784INTVEC *v);
void fn_1_89EC(M784INTVEC *v);
void fn_1_8A48(void);
void fn_1_8A50(void);
void fn_1_8A58(void);
void fn_1_8AC0(void);
void fn_1_909C(void);
void fn_1_90A0(void);
void fn_1_919C(M725PLAYER *thisP);
void fn_1_9444(M782BCAST *b, M784BOUND *bound, s32 key);
void *fn_1_94F4(void *thisP, s16 del);
void fn_1_9560(register M784FUNCTOR *fp, register void *ap);
f32 fn_1_96B0(Vec *v);
void fn_1_A23C(void);
void fn_1_B7A0(M782BCAST *b, M784BOUND *bound, s32 key);
void *fn_1_B850(void *thisP, s16 del);
void fn_1_B8BC(register M784FUNCTOR *fp, register void *ap);
void *fn_1_BDE0(void *p, s16 del);
void *fn_1_BE40(void *obj, s16 del);
void *fn_1_BE98(void *p, s16 del);
void *fn_1_BEF8(void *obj, s16 del);
M784MODELREC *fn_1_C90C(M784MODELREC *thisP, s16 del);
f64 fn_1_C964(f64 sec);
M784VEC *fn_1_CC30(M784VEC *v, s16 del);
M784VEC *fn_1_CCBC(M784VEC *v, s16 del);
void fn_1_CDBC(M784INTVEC *v);
void fn_1_CE18(void);
void *fn_1_CEC4(M749PLAYER *owner, s32 idx);
void fn_1_DFBC(M725SHOT *thisP);
void fn_1_DFC8(void);
void fn_1_E8D4(void);
void fn_1_E8D8(void);
void fn_1_EAA0(M725PLAYER *thisP);
CTRLHOLDER *fn_1_F108(register CTRLHOLDER *thisP, s16 del);
void fn_1_F184(M782BCAST *b, M784BOUND *bound, s32 key);
void *fn_1_F234(void *thisP, s16 del);
void fn_1_F2A0(register M784FUNCTOR *fp, register void *ap);
void fn_1_F2EC(void);
void fn_1_F78C(void);
CTRLHOLDER *fn_1_F904(register CTRLHOLDER *thisP, s16 del);
void fn_1_F980(void *alloc, void *elem);
void fn_1_F9AC(M708SPRQ *thisP, s32 bmp);
M784TIMER *fn_1_F9B4(M784TIMER *thisP, s16 del);
HU3D_CAMERA *fn_1_FA10(u16 mask);
M784SNDVIEW *fn_1_FA74(u16 mask);
f32 fn_1_FAD8(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view);
s16 fn_1_FC2C(f32 dist);
s16 fn_1_FD20(f32 *x, s32 *range);
s32 fn_1_FE10(s32 id);
void fn_1_FE38(s32 id);
void fn_1_FE60(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_FE8C(void);
void fn_1_FE90(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_FEF0(s32 layout);
s16 fn_1_10318(u16 mask, Vec *pos);
s16 fn_1_1049C(u16 mask, Vec *pos);
void fn_1_10734(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_10B14(u16 mask, s32 id, Vec *pos);
void fn_1_10DD4(u16 mask, s32 id, Vec *pos, u16 delay);
s32 fn_1_1109C(u16 mask, s32 id, Vec *pos);
void fn_1_11494(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_11894(u16 mask, s32 id, Vec *pos);
void fn_1_11B64(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_11E24(u16 mask, s32 id, Vec *pos);
void fn_1_11FC4(u16 mask, s32 charNo, Vec *pos);
void fn_1_1215C(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_125A8(s32 id, s16 pitch);
void fn_1_125E0(void);
SPRCACHE *fn_1_12660(SPRCACHE *m, s16 del);
void fn_1_126E4(void);
ANIMDATA *fn_1_12780(s32 id);
void fn_1_12840(void);
void fn_1_128C0(void);
void fn_1_1295C(s32 *ids, s32 count);
ANIMDATA *fn_1_12A4C(s32 id);
void fn_1_12B28(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
REGMAP *fn_1_12C70(REGMAP *m, s16 del);
TREEPAIR *fn_1_12CEC(REGMAP *m, s32 *key);
SPRNODE_781 *fn_1_12E14(SPRNODE_781 **out, SPRCACHE_781 *m, s32 *key);
void fn_1_12F20(FNSET *s, FNNODE *n);
void *fn_1_13380(void *p);
void *fn_1_13388(void *p);
void fn_1_1338C(SPRCACHE *m, u8 *cmp, u8 *cmp2);
REGNODE *fn_1_133CC(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, TREEPAIR *pair);
void fn_1_13534(SPRNODE_781 *x, SPRNODE_781 *root);
void fn_1_13974(SPRNODE_781 *x, SPRNODE_781 **root);
void fn_1_13A3C(SPRNODE_781 *x, SPRNODE_781 **root);
M784TIMER *fn_1_13B04(M784TIMER *thisP, s16 del);
void fn_1_13B60(void *p);
void fn_1_13B64(void *p);
void fn_1_13B68(void *alloc, void *p, s32 n);
void fn_1_13B90(void *alloc, void *p);
void *fn_1_13B94(s32 size);
void fn_1_13C18(void);
int fn_1_13CE4(PTMF *d);
int fn_1_13D14(void);
void fn_1_13D50(void);
void fn_1_13D84(void);
void __ptmf_scall(void);
void fn_1_13DE0(void);
PTMF *fn_1_13E08(s32 adj, PTMF *src, PTMF *dst);
void *fn_1_13E2C(u32 size);
void *fn_1_13EAC(u32 size);
void fn_1_13F2C(void *ptr);
void fn_1_13F90(void *ptr);
void *fn_1_13FF4(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_14088(void *volatile mem, s32 size);
void fn_1_140D8(OPHEAP *h, void *p);
void fn_1_141BC(OPHEAP *h, HEAPBLK *blk);
void fn_1_14200(OPHEAP *h, void *base0, s32 size);
void *fn_1_14278(OPHEAP *h, u32 n);
HEAPBLK *fn_1_142E0(OPHEAP *h, s32 size);
void fn_1_14338(M784LOOK *look, f32 pitch, f32 yaw);
void fn_1_143FC(M784LOOK *look, f32 pitch);
void fn_1_14654(M784LOOK *look, f32 roll);
void fn_1_146C0(M784LOOK *look);
void fn_1_1471C(M784LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_147C4(M784LOOK *look, Mtx m);
void fn_1_14818(M784LOOK *look, Vec *v);
void fn_1_14880(M784LOOK *look, Vec *d);
void fn_1_148D4(void *p);
void fn_1_14968(M784LOOK *look, Vec *pos);
void fn_1_149D4(M784LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_14A8C(M784CAMENT *e, u16 bit);
void fn_1_14ACC(M784CAMENT *e, u16 bit);
void fn_1_14B0C(M784LOOK *look);
f32 fn_1_14B44(M784LOOK *look, void *b, M784VEC *list);
M784SOLVE *fn_1_14C10(M784SOLVE *s, s16 del);
M784INTVEC *fn_1_14CDC(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_14D70(M784INTVEC *thisP, s16 del);
f32 fn_1_14DFC(M784LOOK *look, void *b, void *target);
M784INTVEC *fn_1_14F38(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_14FCC(M784INTVEC *thisP, s16 del);
void fn_1_15058(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr);
s32 fn_1_150E8(M784SOLVE *s, M784LOOK *look, M784VEC *arr);
void fn_1_152B0(M784SOLVE *s, M784VPORT *vp);
void fn_1_15450(M784SOLVE *s);
void fn_1_15728(M784SOLVE *s);
void fn_1_157FC(M784SOLVE *s, void *b);
void fn_1_15B0C(M784SOLVE *s, M784LOOK *look);
void fn_1_15BD4(M784VPORT *v);
void fn_1_15C68(M784VPORT *v, u16 bit);
void fn_1_15CE0(M784VPORT *v, u16 bit);
void fn_1_15D38(M784VEC *v, u32 n, s32 *valp);
void fn_1_15E30(M784VEC *v, u32 n);
void fn_1_15F64(M784VEC *v, u32 n);
M784CHAR *fn_1_16188(M784CHAR *c, s32 id, s32 arg);
void *fn_1_16214(void *p, s16 del);
void *fn_1_16274(void *obj, s16 del);
void fn_1_162CC(M784CHAR *c);
M784CHAR *fn_1_16324(M784CHAR *c, s16 del);
void fn_1_16438(M784CHAR *c, s16 del, s32 id);
void fn_1_1647C(M784CHAR *c, u32 key);
void fn_1_1650C(M784CHAR *c, u32 *keys, s32 n);
void fn_1_165C4(M784CHAR *c, u32 key, u32 attr);
void fn_1_16694(void *model, s32 anim, f32 a, f32 b, s32 flags);
void fn_1_16784(M784CHAR *c, u32 key, u16 attr);
void fn_1_167C0(M784CHAR *c, f32 time);
f32 fn_1_167FC(M784CHAR *c);
f32 fn_1_16868(M784CHAR *c);
u8 fn_1_1689C(M784CHAR *c);
s32 fn_1_168E0(M784CHAR *c);
void fn_1_1691C(M784CHAR *c, u32 key);
void fn_1_16970(M784CHAR *c);
void fn_1_169B8(M784CHAR *c);
u32 fn_1_16A00(M784MOTENT *e, u32 key);
s16 fn_1_16A14(M784CHAR *c, u32 key);
void fn_1_16BA8(M784MOTENT *it, M784MOTENT *last, M784KILLFN *f);
void fn_1_16C20(M784INTVEC *v, M784MOTENT *pos, u32 n, M784MOTENT *val);
M784VEC *fn_1_17258(M784VEC *v, s16 del);
void fn_1_172E4(M784VEC *vp);
M784EVHUB *fn_1_17340(M784EVHUB *p);
void *fn_1_173F8(void *p, s16 del);
void *fn_1_17460(void *p, s16 del);
void *fn_1_174C0(void *obj, s16 del);
SPRCACHE *fn_1_17518(SPRCACHE *m, s16 del);
u8 *fn_1_1759C(u8 *p, s16 del);
void fn_1_17668(EVMAP_716 *m, s32 key, FUNCTOR *f);
EVPAIR *fn_1_17814(EVPAIR *p, s16 del);
EVPAIR *fn_1_178A8(EVPAIR *p, s16 del);
void fn_1_1793C(EVMAP *m, M784FUNCTOR *f);
void *fn_1_179CC(void *self);
void *fn_1_17AA0(void *self, s16 del);
void fn_1_17BA4(void);
void fn_1_17C74(EVHUB *volatile hub, M784EVMSG *msg);
s32 fn_1_17E3C(M781FUNCTOR *volatile f, void *volatile arg);
void fn_1_17E7C(M784EVMSG *msg, f32 delay);
void fn_1_180F8(void *p);
void *fn_1_18114(void *p, s16 del);
void fn_1_18200(void *f, s32 key);
void fn_1_18254(s32 a, s32 b, s32 *c, f32 delay);
void fn_1_18518(s32 a, s32 b, f32 delay);
REGMAP *fn_1_187D0(REGMAP *m, s16 del);
REGMAP *fn_1_1884C(REGMAP *m, s16 del);
u8 fn_1_188C8(FNSET *s, M784FUNCTOR **key);
EVNODE_781 **fn_1_18964(EVNODE_781 **out, EVMAP_781 *m, s32 *key);
void fn_1_18A70(void *itp);
void fn_1_18B28(EVMAP *m, EVNODE *n);
void *fn_1_192F0(void *p);
void *fn_1_192F8(void *p);
void *fn_1_192FC(void *p);
void *fn_1_19304(void *p);
REGINS *fn_1_19308(REGINS *out, REGMAP *m, TREEPAIR *pair);
void fn_1_1945C(void *pv, u8 *a, u8 *b);
void fn_1_1949C(FNSET *s, FNNODE *n);
FNINS *fn_1_198FC(FNINS *out, FNSET_716 *s, FUNCTOR **key);
FNSET_781 *fn_1_19A38(FNSET_781 *dst, FNSET_781 *src);
void fn_1_19B3C(FNSET_716 *s, u8 *a, u8 *b);
FNNODE_781 **fn_1_19B7C(FNNODE_781 **out, FNSET_781 *s, M781FUNCTOR **key);
EVNODE *fn_1_19C64(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE_716 *fn_1_19DA4(FNSET_716 *s, FNNODE_716 *parent, u8 left, u8 upd, FUNCTOR **key);
FNNODE *fn_1_19EF0(FNSET *dst, FNNODE *src);
void fn_1_1A5E0(u32 *p, u8 red);
void fn_1_1A60C(FNNODE *n, u8 red);
u8 fn_1_1A638(FNNODE *n);
void fn_1_1A668(u32 *p, u32 v);
void fn_1_1A67C(FNSET_716 *s, FNNODE_716 **it);
void fn_1_1A7B8(SPRNODE_781 *z, SPRNODE_781 *root);
EVPAIR_716 *fn_1_1B598(EVPAIR_716 *out, s32 key, FNSET_716 *set);
void *fn_1_1B5F0(void *sv, s16 del);
M784TIMER *fn_1_1B674(M784TIMER *thisP, s16 del);
f32 fn_1_1B6D0(f32 x);
void fn_1_1B6E8(void *p);
void fn_1_1B6EC(void *p);
void *fn_1_1B6F0(void *p);
void fn_1_1B6F4(void *p);
void fn_1_1B6F8(void *p);
void fn_1_1B6FC(void *alloc, void *p, s32 n);
void fn_1_1B724(void *alloc, void *p);
void fn_1_1B728(void *alloc, void *p, s32 n);
void fn_1_1B750(void *alloc, void *elem);
void fn_1_1B77C(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_1B7D0(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1B81C(FNSET *dst, FNSET *src);
void fn_1_1B858(void *alloc, s32 *dst, s32 *src);
void *fn_1_1B88C(void *alloc, u32 n, void *hint);
M784VEC *fn_1_1B8F0(M784VEC *v, s16 del);
void fn_1_1B97C(M784VEC *vp);
void fn_1_1B9D8(M784PQ *q, M784QENT *first, M784QENT *volatile last, u8 *a);
void fn_1_1BB58(M784PQ *v, M784QENT *volatile pos, u32 n, M784QENT *val);
void fn_1_1C25C(M784VEC *qv);
void fn_1_1C2E0(M784PQ *qv, M784QENT *volatile ent);
void *fn_1_1C374(M784PQ *v, u8 *volatile cmp, M784PQ *src);
void fn_1_1C458(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_1C580(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_1C6A4(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_1C82C(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 *cmp);
void *fn_1_1C918(s32 size, void *p);
void fn_1_1C920(char *msg);
LISTENER *fn_1_1C95C(LISTENER *thisP, s32 key);
void *fn_1_1C9F0(LISTENER *thisP, s16 del);
void fn_1_1CB30(M782BCAST *b, M784FUNCTOR *f, s32 key);
void fn_1_1CB98(M782BCAST *b, s32 *ev);
void *fn_1_1CC40(void **pp, s16 del);
SPRCACHE *fn_1_1CCE0(SPRCACHE *m, s16 del);
void fn_1_1CD64(void *alloc, void *p, s32 n);
void fn_1_1CD8C(void *alloc, void *p);
REGMAP *fn_1_1CD90(REGMAP *m, s16 del);
void fn_1_1CE0C(BCNODE **out, BCMAP *m, s32 *key);
void fn_1_1CEA4(BCNODE **out, BCMAP *m, s32 *key);
void fn_1_1CF3C(FNSET *s, FNNODE *n);
void *fn_1_1D39C(void *p);
void *fn_1_1D3A4(void *p);
void fn_1_1D3A8(BCNODE **out, BCMAP *m, BCPAIR *pair);
void fn_1_1D47C(M783TREE *m, u8 *cmp, u8 *cmp2);
REGNODE *fn_1_1D4BC(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, TREEPAIR *pair);
void fn_1_1D624(void *p);
void fn_1_1D628(void *p);
void *fn_1_1D62C(M783OBJ *thisP, s32 type);
void *fn_1_1D6B0(void *obj, s16 del);
void *fn_1_1D708(void *obj, s16 del);
void *fn_1_1D774(M783REG *thisP);
SPRCACHE *fn_1_1D800(SPRCACHE *m, s16 del);
void *fn_1_1D884(void *p, s16 del);
void fn_1_1DAB0(M782REG *reg, M782OBJ *obj);
void fn_1_1DB98(void *volatile obj);
void fn_1_1DBCC(M783REG *reg, TREEPAIR *pair);
void fn_1_1DD38(void);
void fn_1_1DEE8(s32 key, void (*fn)(void));
void fn_1_1DFF0(s32 key, void (*fn)(void));
LNODE *fn_1_1E0F8(s32 key);
s32 fn_1_1E184(s32 key);
void fn_1_1E278(s32 key, M784INTVEC *out);
REGMAP *fn_1_1E3A8(REGMAP *m, s16 del);
SPRCACHE *fn_1_1E424(SPRCACHE *m, s16 del);
REGMAP *fn_1_1E4A8(REGMAP *m, s16 del);
SPRNODE_781 *fn_1_1E524(SPRNODE_781 **out, SPRCACHE_781 *m, s32 *key);
TREEPAIR *fn_1_1E630(REGMAP *m, s32 *key);
u8 fn_1_1E758(REGMAP *m, s32 *key);
SPRNODE_781 *fn_1_1E89C(SPRNODE_781 **out, SPRCACHE_781 *m, s32 *key);
void fn_1_1E9A8(FNSET *s, FNNODE *n);
void *fn_1_1EE08(void *p);
void *fn_1_1EE10(void *p);
REGINS *fn_1_1EE14(REGINS *out, REGMAP *m, TREEPAIR *pair);
void fn_1_1EF68(M783TREE *m, u8 *cmp, u8 *cmp2);
void fn_1_1EFA8(FNSET *s, FNNODE *n);
void *fn_1_1F408(void *p);
void *fn_1_1F410(void *p);
REGINS *fn_1_1F414(REGINS *out, REGMAP *m, TREEPAIR *pair);
void fn_1_1F568(M783TREE *m, u8 *cmp, u8 *cmp2);
REGNODE *fn_1_1F5A8(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, TREEPAIR *pair);
REGNODE *fn_1_1F710(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, TREEPAIR *pair);
void fn_1_1F878(FNSET_716 *s, FNNODE_716 **it);
M784TIMER *fn_1_1F9B4(M784TIMER *thisP, s16 del);
void fn_1_1FA10(LNODE *head, void (*f)(void *));
void *fn_1_1FB00(void *obj, s16 del);
void fn_1_1FB58(void *p);
void fn_1_1FB5C(void *p);
void fn_1_1FB60(void *p);
void fn_1_1FB64(void *p);
void fn_1_1FB68(void *alloc, void *p, s32 n);
void fn_1_1FB90(void *alloc, void *p);
void fn_1_1FB94(void *alloc, void *p, s32 n);
void fn_1_1FBBC(void *alloc, void *p);
void *fn_1_1FBC0(M784HOOK *thisP);
void *fn_1_1FC14(M784HOOK *thisP, s16 del);
void fn_1_1FC88(HU3D_MODEL *model, void *mtx);
void fn_1_1FCCC(LNODE *n);
void *fn_1_1FCD8(LNODE *n, s16 del);
void fn_1_1FD3C(LNODE *n);
void fn_1_1FD60(LNODE *n, LNODE *pos);
void fn_1_1FD90(LNODE *n, LNODE *pos);
void fn_1_1FDC0(LNODE *a, LNODE *b);
void fn_1_1FE48(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1FF00(LSNCMP cmp, LSN *volatile head);
LSN *fn_1_205A8(LSN *a);
LSN *fn_1_205FC(LSNCMP cmp, LSN *a, LSN *b);
GAMESHELL *fn_1_206A8(GAMESHELL *thisP);
GAMESHELL *fn_1_2072C(GAMESHELL *thisP, s16 del);
void fn_1_20834(GAMESHELL *volatile shell, s32 objMax, s32 prio);
void fn_1_208B8(GAMESHELL *volatile shell);
void fn_1_20920(void);
void fn_1_20934(OMOBJ *obj);
void fn_1_209D8(GAMESHELL *shell);
void fn_1_20A44(OMOBJ *obj);
void fn_1_20B40(s32 player);
s32 fn_1_20BB4(s32 player);
void fn_1_20C28(void);
void fn_1_20C88(void);
u8 fn_1_20CE8(void);
void fn_1_20D64(void);
void fn_1_20F44(s32 volatile record);
void fn_1_20FC4(void);
void fn_1_20FF0(void);
void fn_1_2101C(void);
void fn_1_21040(void);
void fn_1_21044(void *thread);
void fn_1_210A4(void *thread);
M784TIMER *fn_1_21104(M784TIMER *thisP, s16 del);
void fn_1_21160(void);
void fn_1_211E0(void);
void fn_1_21418(Quaternion *q, Vec *a, Vec *b);
void fn_1_21774(M784MODELREC *thisP);
M784MODELREC *fn_1_217F0(M784MODELREC *thisP, void *data);
M784MODELREC *fn_1_2188C(M784MODELREC *thisP, s32 dataNum);
void fn_1_218D0(M784MODELREC *thisP, s32 dataNum);
void *fn_1_21970(M784MODELREC *thisP, void *fn);
s32 fn_1_21A0C(s32 n);
M784MODELREC *fn_1_21A78(M784MODELREC *thisP, s32 charNo, s32 kind);
M784MODELREC *fn_1_21B8C(M784MODELREC *thisP, M784MODELREC *volatile src);
M784MODELREC *fn_1_21C3C(M784MODELREC *thisP, M784MODELREC *src);
s16 fn_1_21CF0(M784MODELREC *thisP, s16 id);
void fn_1_21D38(M784MODELREC *thisP, s32 attr);
void fn_1_21D70(M784MODELREC *thisP, s32 attr);
u32 fn_1_21DA8(M784MODELREC *thisP);
void fn_1_21DDC(M784MODELREC *thisP, f32 *src);
void fn_1_21E58(M784MODELREC *thisP, Vec *v);
Vec *fn_1_21EA0(M784MODELREC *thisP, Vec *v);
void fn_1_21EE8(M784MODELREC *thisP, Vec *v);
Vec *fn_1_21F30(M784MODELREC *thisP, Vec *v);
void fn_1_21F78(M784MODELREC *thisP, f32 y);
f32 fn_1_21FC8(M784MODELREC *thisP);
void fn_1_22004(M784MODELREC *thisP, Vec *v);
void fn_1_2204C(M784MODELREC *thisP, f32 s);
void fn_1_22094(M784MODELREC *thisP, f32 lvl);
void fn_1_220CC(M784MODELREC *thisP, s16 layer);
void fn_1_22104(M784MODELREC *thisP, u16 bit);
u8 fn_1_2213C(M784MODELREC *thisP, u16 bit);
void fn_1_22188(M782MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color);
void fn_1_221F0(M782MODEL *m, u8 dynamicF);
void fn_1_22234(M784MODELREC *thisP, Vec *v);
void fn_1_22278(M784MODELREC *thisP, void *p);
Mtx *fn_1_22298(M784MODELREC *thisP);
void fn_1_222B8(M784MODELREC *thisP, Mtx src);
void fn_1_22320(M784MODELREC *thisP, char *objName, Mtx mtx);
M784NODE *fn_1_22364(M784MODELREC *thisP, const char *name);
void fn_1_223B0(M784MODELREC *thisP, M784VEC *out);
void fn_1_2245C(M784MODELREC *thisP, M784VEC *out, char *name);
M784INTVEC *fn_1_224F4(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_22588(M784INTVEC *thisP, s16 del);
void fn_1_22614(M784MODELREC *thisP, M784VEC *out, M784VEC *names);
void fn_1_22790(M784MODELREC *thisP);
void fn_1_227C0(M784MODELREC *thisP, char *objName);
void fn_1_22824(M784MODELREC *thisP, char *objName);
void fn_1_22888(M784MODELREC *thisP);
void fn_1_228B8(M784MODELREC *thisP);
void fn_1_228E8(M784MODELREC *thisP, char *objName);
void fn_1_22920(M784MODELREC *thisP);
void fn_1_22950(M784MODELREC *thisP, char *objName);
void fn_1_229B4(M784MODELREC *thisP, char *objName);
void fn_1_22A14(M784MODELREC *thisP, char *objName);
void fn_1_22A74(M784MODELREC *thisP, char *objName);
void fn_1_22B08(M784MODELREC *thisP, char *objName);
Vec *fn_1_22B9C(M784MODELREC *thisP, char *objName, Vec *out);
void fn_1_22BEC(M784MODELREC *thisP, f32 t);
void fn_1_22C24(M784MODELREC *thisP, f32 t);
void fn_1_22C5C(M784MODELREC *thisP, f32 t);
void fn_1_22C94(M784MODELREC *thisP, f32 start, f32 end);
f32 fn_1_22D0C(M784MODELREC *thisP);
f32 fn_1_22D90(M784MODELREC *thisP);
f32 fn_1_22DC4(M784MODELREC *thisP);
f32 fn_1_22DF8(M784MODELREC *thisP);
f32 fn_1_22E2C(M784MODELREC *thisP);
f32 fn_1_22E60(M784MODELREC *thisP);
void fn_1_22E94(M784MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_22F9C(M784MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_2303C(M784MODELREC *thisP);
s32 fn_1_230A4(M784MODELREC *thisP);
u8 fn_1_231CC(M784MODELREC *thisP);
void fn_1_23210(M784MODELREC *thisP);
void fn_1_23240(M784MODELREC *thisP);
void fn_1_23270(M784MODELREC *thisP, char *objName, u32 attr);
void fn_1_232B0(M784MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_232F0(M784MODELREC *thisP);
void fn_1_23320(M784MODELREC *thisP, char *objName, s16 dst);
void fn_1_23374(void);
void fn_1_23388(void);
void **fn_1_2339C(M784VEC *v, void **it);
M777MODEL2 *fn_1_2342C(M777MODEL2 *m, M777MODEL *src);
void *fn_1_23498(void *p, s16 del);
void *fn_1_234F8(void *obj, s16 del);
M777MODEL2 *fn_1_23550(M777MODEL2 *m, M777MODEL *src);
void *fn_1_235BC(M777MODEL2 *m, s16 del);
void fn_1_23648(M777MODEL2 *c, u32 key);
void fn_1_236E4(M777MODEL2 *c, u32 *keys, s32 n);
void fn_1_237A8(M777MODEL2 *c, u32 key, s32 attr);
void fn_1_2389C(M777MODEL2 *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_239B0(M777MODEL2 *c, u32 key);
void fn_1_23A28(M777MODEL2 *c, u32 key, u32 attr);
void fn_1_23AF8(M784CHAR *c, u32 key, u16 attr);
s32 fn_1_23B34(M777MODEL2 *c);
s32 fn_1_23B78(M784MOTENT *e, u32 key);
s16 fn_1_23B8C(M741MODEL2 *c, u32 key);
void fn_1_23D08(M784INTVEC *v, M784MOTENT *pos, u32 n, M784MOTENT *val);
M784VEC *fn_1_24340(M784VEC *v, s16 del);
void fn_1_243CC(M784VEC *vp);
void fn_1_24428(M784MT *r, u32 seed);
void fn_1_2449C(M784MT *r, u32 *key, u32 len);
u32 fn_1_24660(M784MT *r);
u32 fn_1_247EC(M784MT *r);
f32 fn_1_24984(M784MT *r);
f32 fn_1_24B48(M784MT *r);
f32 fn_1_24D0C(M784MT *r);
f64 fn_1_24EE0(M784MT *r);
f32 fn_1_25258(M784MT *r);
M741PARTICLE *fn_1_25428(M741PARTICLE *p, HU3D_PARTICLE_HOOK cb, ANIMDATA *anim, s32 maxCnt);
M741PARTICLE *fn_1_254C4(M741PARTICLE *thisP, s16 del);
void *fn_1_2553C(M741PARTICLE *p);
HU3D_PARTICLE_DATA *fn_1_25574(M741PARTICLE *p);
HU3D_PARTICLE_DATA *fn_1_255C4(M741PARTICLE *p);
void fn_1_25620(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_25684(M741PARTICLE *p, f32 v);
void fn_1_256C8(M741PARTICLE *p, f32 v);
M741EMITTER *fn_1_2570C(HU3D_PARTICLE *particle);
void *fn_1_25728(void *p, s32 slot, s32 arg);
void *fn_1_25790(void *p, s16 del);
void fn_1_257E8(M708SPRQ *thisP, s32 bmp);
s32 fn_1_257F0(void *p);
s32 fn_1_25858(void *p);
s16 fn_1_25874(void *p);
s32 fn_1_25890(void *p);
s16 fn_1_258BC(void *p);
void fn_1_258D8(s32 *self, s32 type, s32 time);
s32 fn_1_259A8(void);
M784INTVEC *fn_1_25B60(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_25BF4(M784INTVEC *thisP, s16 del);
s32 fn_1_25C80(void *p);
s32 fn_1_25D30(void *p);
s32 fn_1_25DE0(void *p);
f32 fn_1_25E90(void *p);
f32 fn_1_25F58(void *p);
f32 fn_1_26020(void *p);
f32 fn_1_260E8(void *p);
f32 fn_1_261B0(void *p);
f32 fn_1_26278(void *p);
s32 fn_1_26340(void *p);
s32 fn_1_263EC(void *p);
s32 fn_1_26498(void *p);
typedef struct M783Chr_s {
    /* 0x00 */ s32 slot;
    /* 0x04 */ u8 pad4[0x38];
    /* 0x3C */ s32 set;
    /* 0x40 */ u8 pad40[8];
    /* 0x48 */ u32 flags;
    /* 0x4C */ u8 pad4C[0xC];
    /* 0x58 */ f32 z;
    /* 0x5C */ u8 pad5C[0xD4 - 0x5C];
    /* 0xD4 */ struct M783Ai_s *ai;
} M749CHR;

s32 fn_1_26544(M749CHR *p);
s32 fn_1_265F0(M749CHR *p);
f32 fn_1_2669C(M784CHROBJ *o);
void fn_1_266EC(u8 v);
M784INTVEC *fn_1_266FC(M784INTVEC *thisP, s16 del);
void fn_1_26780(M784S16VEC *v, u32 n, u16 *valp);
void fn_1_2687C(M784S16VEC *v, u16 *pos, u32 n, u16 *val);
void fn_1_26C2C(u32 seed);
u32 fn_1_26C5C(void);
s32 fn_1_26C84(s32 n);
f32 fn_1_26CE0(void);
f32 fn_1_26D08(f32 scale);
f32 fn_1_26D40(f32 a, f32 b);
void fn_1_26D90(void);
/* unknown prototype: C_MTXLookAt <- m725DLL:C_MTXLookAt */
/* unknown prototype: CharModelAttrReset <- m784DLL:CharModelAttrReset */
/* unknown prototype: CharModelAttrSet <- m784DLL:CharModelAttrSet */
/* unknown prototype: CharModelCreate <- m725DLL:CharModelCreate */
/* unknown prototype: CharModelHeightGet <- m784DLL:CharModelHeightGet */
/* unknown prototype: CharModelKill <- m725DLL:CharModelKill */
/* unknown prototype: CharModelVoiceFlagSet <- m784DLL:CharModelVoiceFlagSet */
/* unknown prototype: CharModelVoicePanSet <- m725DLL:CharModelVoicePanSet */
/* unknown prototype: CharModelVoiceVolSet <- m725DLL:CharModelVoiceVolSet */
/* unknown prototype: CharMotionCreate <- m784DLL:CharMotionCreate */
/* unknown prototype: CharMotionDataClose <- m784DLL:CharMotionDataClose */
/* unknown prototype: CharMotionEndCheck <- m784DLL:CharMotionEndCheck */
/* unknown prototype: CharMotionKill <- m784DLL:CharMotionKill */
/* unknown prototype: CharMotionMaxTimeGet <- m784DLL:CharMotionMaxTimeGet */
/* unknown prototype: CharMotionSet <- m784DLL:CharMotionSet */
/* unknown prototype: CharMotionShiftIDGet <- m784DLL:CharMotionShiftIDGet */
/* unknown prototype: CharMotionShiftSet <- m784DLL:CharMotionShiftSet */
/* unknown prototype: CharMotionShiftTimeGet <- m784DLL:CharMotionShiftTimeGet */
/* unknown prototype: CharMotionTimeGet <- m784DLL:CharMotionTimeGet */
/* unknown prototype: CharMotionTimeSet <- m784DLL:CharMotionTimeSet */
/* unknown prototype: DCStoreRangeNoSync <- m741DLL:DCStoreRangeNoSync */
s16 GMesCreate(s16 mesNo, ...);
u8 GMesStatGet(s16 id);
/* unknown prototype: GwCommon <- m784DLL:GwCommon */
/* unknown prototype: GwPlayer <- m784DLL:GwPlayer */
/* unknown prototype: GwPlayerConf <- m732DLL:GwPlayerConf */
/* unknown prototype: GwSystem <- m784DLL:GwSystem */
/* unknown prototype: Hu3DCamera <- m725DLL:Hu3DCamera */
/* unknown prototype: Hu3DCameraPerspectiveGet <- m725DLL:Hu3DCameraPerspectiveGet */
/* unknown prototype: Hu3DCameraPerspectiveSet <- m725DLL:Hu3DCameraPerspectiveSet */
/* unknown prototype: Hu3DCameraPosGet <- m725DLL:Hu3DCameraPosGet */
/* unknown prototype: Hu3DCameraPosSetV <- m725DLL:Hu3DCameraPosSetV */
/* unknown prototype: Hu3DData <- m725DLL:Hu3DData */
/* unknown prototype: Hu3DGLightParamGet <- m725DLL:Hu3DGLightParamGet */
/* unknown prototype: Hu3DHookFuncCreate <- m725DLL:Hu3DHookFuncCreate */
/* unknown prototype: Hu3DJointMotion <- m777DLL:Hu3DJointMotion */
/* unknown prototype: Hu3DModelAttrGet <- m725DLL:Hu3DModelAttrGet */
/* unknown prototype: Hu3DModelAttrReset <- m725DLL:Hu3DModelAttrReset */
/* unknown prototype: Hu3DModelAttrSet <- m725DLL:Hu3DModelAttrSet */
/* unknown prototype: Hu3DModelCameraInfoSet <- m725DLL:Hu3DModelCameraInfoSet */
/* unknown prototype: Hu3DModelCameraSet <- m725DLL:Hu3DModelCameraSet */
/* unknown prototype: Hu3DModelCreate <- m725DLL:Hu3DModelCreate */
/* unknown prototype: Hu3DModelHookReset <- m725DLL:Hu3DModelHookReset */
/* unknown prototype: Hu3DModelHookSet <- m725DLL:Hu3DModelHookSet */
/* unknown prototype: Hu3DModelKill <- m784DLL:Hu3DModelKill */
/* unknown prototype: Hu3DModelLayerSet <- m725DLL:Hu3DModelLayerSet */
/* unknown prototype: Hu3DModelLightIdGet <- m725DLL:Hu3DModelLightIdGet */
/* unknown prototype: Hu3DModelLightInfoSet <- m725DLL:Hu3DModelLightInfoSet */
/* unknown prototype: Hu3DModelLink <- m725DLL:Hu3DModelLink */
/* unknown prototype: Hu3DModelMotionAttrGet <- m725DLL:Hu3DModelMotionAttrGet */
/* unknown prototype: Hu3DModelObjMtxGet <- m725DLL:Hu3DModelObjMtxGet */
/* unknown prototype: Hu3DModelObjPosGet <- m725DLL:Hu3DModelObjPosGet */
/* unknown prototype: Hu3DModelObjPtrGet <- m725DLL:Hu3DModelObjPtrGet */
/* unknown prototype: Hu3DModelPosGet <- m725DLL:Hu3DModelPosGet */
/* unknown prototype: Hu3DModelPosSet <- m725DLL:Hu3DModelPosSet */
/* unknown prototype: Hu3DModelRotGet <- m725DLL:Hu3DModelRotGet */
/* unknown prototype: Hu3DModelRotSet <- m725DLL:Hu3DModelRotSet */
/* unknown prototype: Hu3DModelScaleSet <- m725DLL:Hu3DModelScaleSet */
/* unknown prototype: Hu3DModelShadowMapObjSet <- m725DLL:Hu3DModelShadowMapObjSet */
/* unknown prototype: Hu3DModelShadowMapReset <- m725DLL:Hu3DModelShadowMapReset */
/* unknown prototype: Hu3DModelShadowMapSet <- m725DLL:Hu3DModelShadowMapSet */
/* unknown prototype: Hu3DModelShadowReset <- m725DLL:Hu3DModelShadowReset */
/* unknown prototype: Hu3DModelShadowSet <- m725DLL:Hu3DModelShadowSet */
/* unknown prototype: Hu3DModelTPLvlSet <- m725DLL:Hu3DModelTPLvlSet */
/* unknown prototype: Hu3DMotionAttrSet <- m784DLL:Hu3DMotionAttrSet */
/* unknown prototype: Hu3DMotionCalc <- m725DLL:Hu3DMotionCalc */
/* unknown prototype: Hu3DMotionClusterSpeedSet <- m725DLL:Hu3DMotionClusterSpeedSet */
/* unknown prototype: Hu3DMotionEndCheck <- m725DLL:Hu3DMotionEndCheck */
/* unknown prototype: Hu3DMotionIDGet <- m784DLL:Hu3DMotionIDGet */
/* unknown prototype: Hu3DMotionMaxTimeGet <- m725DLL:Hu3DMotionMaxTimeGet */
/* unknown prototype: Hu3DMotionNoMotSet <- m725DLL:Hu3DMotionNoMotSet */
/* unknown prototype: Hu3DMotionOverlayEndCheck <- m725DLL:Hu3DMotionOverlayEndCheck */
/* unknown prototype: Hu3DMotionOverlayMaxTimeGet <- m725DLL:Hu3DMotionOverlayMaxTimeGet */
/* unknown prototype: Hu3DMotionOverlayReset <- m725DLL:Hu3DMotionOverlayReset */
/* unknown prototype: Hu3DMotionOverlaySet <- m784DLL:Hu3DMotionOverlaySet */
/* unknown prototype: Hu3DMotionOverlaySpeedSet <- m777DLL:Hu3DMotionOverlaySpeedSet */
/* unknown prototype: Hu3DMotionOverlayTimeGet <- m725DLL:Hu3DMotionOverlayTimeGet */
/* unknown prototype: Hu3DMotionOverlayTimeSet <- m725DLL:Hu3DMotionOverlayTimeSet */
/* unknown prototype: Hu3DMotionSet <- m777DLL:Hu3DMotionSet */
/* unknown prototype: Hu3DMotionShapeIDGet <- m725DLL:Hu3DMotionShapeIDGet */
/* unknown prototype: Hu3DMotionShapeMaxTimeGet <- m725DLL:Hu3DMotionShapeMaxTimeGet */
/* unknown prototype: Hu3DMotionShapeSet <- m777DLL:Hu3DMotionShapeSet */
/* unknown prototype: Hu3DMotionShapeSpeedSet <- m725DLL:Hu3DMotionShapeSpeedSet */
/* unknown prototype: Hu3DMotionShapeTimeGet <- m725DLL:Hu3DMotionShapeTimeGet */
/* unknown prototype: Hu3DMotionShapeTimeSet <- m725DLL:Hu3DMotionShapeTimeSet */
/* unknown prototype: Hu3DMotionShiftIDGet <- m725DLL:Hu3DMotionShiftIDGet */
/* unknown prototype: Hu3DMotionShiftSet <- m777DLL:Hu3DMotionShiftSet */
/* unknown prototype: Hu3DMotionShiftSpeedSet <- m725DLL:Hu3DMotionShiftSpeedSet */
/* unknown prototype: Hu3DMotionShiftStartEndSet <- m725DLL:Hu3DMotionShiftStartEndSet */
/* unknown prototype: Hu3DMotionShiftTimeGet <- m725DLL:Hu3DMotionShiftTimeGet */
/* unknown prototype: Hu3DMotionSpeedSet <- m725DLL:Hu3DMotionSpeedSet */
/* unknown prototype: Hu3DMotionStartEndSet <- m725DLL:Hu3DMotionStartEndSet */
/* unknown prototype: Hu3DMotionTimeGet <- m725DLL:Hu3DMotionTimeGet */
/* unknown prototype: Hu3DMotionTimeSet <- m725DLL:Hu3DMotionTimeSet */
/* unknown prototype: Hu3DParticleBlendModeSet <- m741DLL:Hu3DParticleBlendModeSet */
/* unknown prototype: Hu3DParticleCreate <- m741DLL:Hu3DParticleCreate */
/* unknown prototype: Hu3DParticleHookSet <- m741DLL:Hu3DParticleHookSet */
/* unknown prototype: Hu3DParticleScaleSet <- m741DLL:Hu3DParticleScaleSet */
/* unknown prototype: Hu3DParticleTPLvlSet <- m741DLL:Hu3DParticleTPLvlSet */
/* unknown prototype: Hu3DShadowPosSet <- m725DLL:Hu3DShadowPosSet */
/* unknown prototype: HuAudFXPanning <- m725DLL:HuAudFXPanning */
/* unknown prototype: HuAudFXPitchSet <- m725DLL:HuAudFXPitchSet */
/* unknown prototype: HuAudFXPlay <- m725DLL:HuAudFXPlay */
/* unknown prototype: HuAudFXPlayDelayPan <- m725DLL:HuAudFXPlayDelayPan */
/* unknown prototype: HuAudFXPlayDelayVolPan <- m725DLL:HuAudFXPlayDelayVolPan */
/* unknown prototype: HuAudFXPlayPan <- m725DLL:HuAudFXPlayPan */
/* unknown prototype: HuAudFXPlayVolPan <- m725DLL:HuAudFXPlayVolPan */
/* unknown prototype: HuAudFXStop <- m725DLL:HuAudFXStop */
/* unknown prototype: HuAudFXVolSet <- m725DLL:HuAudFXVolSet */
/* unknown prototype: HuAudFadeOut <- m725DLL:HuAudFadeOut */
/* unknown prototype: HuAudJinglePlay <- m725DLL:HuAudJinglePlay */
/* unknown prototype: HuDataSelHeapReadNum <- m784DLL:HuDataSelHeapReadNum */
/* unknown prototype: HuMemDirectMallocNum <- m725DLL:HuMemDirectMallocNum */
/* unknown prototype: HuPadBtn <- m784DLL:HuPadBtn */
/* unknown prototype: HuPadBtnDown <- m784DLL:HuPadBtnDown */
/* unknown prototype: HuPadBtnRep <- m784DLL:HuPadBtnRep */
/* unknown prototype: HuPadDStk <- m784DLL:HuPadDStk */
/* unknown prototype: HuPadDStkDown <- m784DLL:HuPadDStkDown */
/* unknown prototype: HuPadDStkRep <- m784DLL:HuPadDStkRep */
/* unknown prototype: HuPadRumbleGet <- m784DLL:HuPadRumbleGet */
/* unknown prototype: HuPadStatGet <- m784DLL:HuPadStatGet */
/* unknown prototype: HuPadStkDirGet <- m784DLL:HuPadStkDirGet */
/* unknown prototype: HuPadStkXf <- m784DLL:HuPadStkXf */
/* unknown prototype: HuPadStkYf <- m784DLL:HuPadStkYf */
/* unknown prototype: HuPadSubStkDirGet <- m784DLL:HuPadSubStkDirGet */
/* unknown prototype: HuPadSubStkXf <- m784DLL:HuPadSubStkXf */
/* unknown prototype: HuPadSubStkYf <- m784DLL:HuPadSubStkYf */
/* unknown prototype: HuPadTrigLf <- m784DLL:HuPadTrigLf */
/* unknown prototype: HuPadTrigRf <- m784DLL:HuPadTrigRf */
/* unknown prototype: HuSprAnimLock <- m784DLL:HuSprAnimLock */
/* unknown prototype: HuSprAnimRead <- m784DLL:HuSprAnimRead */
/* unknown prototype: HuSprTexLoad <- m725DLL:HuSprTexLoad */
/* unknown prototype: MgActorObjectSetup <- m725DLL:MgActorObjectSetup */
/* unknown prototype: MgDataTbl <- m784DLL:MgDataTbl */
/* unknown prototype: PSMTXConcat <- m725DLL:PSMTXConcat */
/* unknown prototype: PSMTXCopy <- m725DLL:PSMTXCopy */
/* unknown prototype: PSMTXInverse <- m725DLL:PSMTXInverse */
/* unknown prototype: PSMTXMultVec <- m725DLL:PSMTXMultVec */
/* unknown prototype: PSMTXMultVecArraySR <- m725DLL:PSMTXMultVecArraySR */
/* unknown prototype: PSMTXMultVecSR <- m725DLL:PSMTXMultVecSR */
/* unknown prototype: PSMTXRotAxisRad <- m725DLL:PSMTXRotAxisRad */
/* unknown prototype: PSMTXRotRad <- m725DLL:PSMTXRotRad */
/* unknown prototype: PSMTXTranspose <- m725DLL:PSMTXTranspose */
/* unknown prototype: PSVECAdd <- m725DLL:PSVECAdd */
/* unknown prototype: PSVECCrossProduct <- m725DLL:PSVECCrossProduct */
/* unknown prototype: PSVECDotProduct <- m781DLL:PSVECDotProduct */
/* unknown prototype: PSVECMag <- m725DLL:PSVECMag */
/* unknown prototype: PSVECNormalize <- m781DLL:PSVECNormalize */
/* unknown prototype: PSVECScale <- m725DLL:PSVECScale */
/* unknown prototype: PSVECSubtract <- m725DLL:PSVECSubtract */
/* unknown prototype: WipeCheckEnd <- m725DLL:WipeCheckEnd */
/* unknown prototype: WipeColorSet <- m725DLL:WipeColorSet */
/* unknown prototype: WipeCreate <- m725DLL:WipeCreate */
/* unknown prototype: _CheckFlag <- m784DLL:_CheckFlag */
void __msl_assertion_failed(const char *cond, const char *file, s32 line);
/* unknown prototype: atan2 <- m732DLL:atan2 */
void fn_1_281FC(void);
s32 fn_1_2834C(void *thread, s32 arg);
s32 fn_1_283D0(void *thread, s32 arg);
MGTIMER **fn_1_28964(void *p, s32 del);
void fn_800F6464(void);
int fprintf(FILESTUB *file, const char *fmt, ...);
void *memcpy(void *dst, const void *src, u32 n);
void *memmove(void *dst, const void *src, u32 n);
/* unknown prototype: omAddObjEx <- m725DLL:omAddObjEx */
/* unknown prototype: omGameSysInit <- m725DLL:omGameSysInit */
/* unknown prototype: omInitObjMan <- m725DLL:omInitObjMan */
/* unknown prototype: omOvlReturnEx <- m725DLL:omOvlReturnEx */
/* unknown prototype: omSysExitReq <- m725DLL:omSysExitReq */
/* unknown prototype: omVibrate <- m784DLL:omVibrate */
int printf(const char *fmt, ...);
/* unknown prototype: strcmp <- m725DLL:strcmp */
/* unknown prototype: tan <- m725DLL:tan */
extern FILESTUB __files[];
extern s32 lbl_1_bss_18;
extern s32 lbl_1_bss_1C;
extern s32 lbl_1_bss_20;
extern GAMESHELL *lbl_1_bss_28;
extern s32 lbl_1_bss_38;
extern s32 lbl_1_bss_3C;
extern void *lbl_1_bss_4;
extern s32 lbl_1_bss_40;
extern const f32 lbl_1_bss_48;
extern const f32 lbl_1_bss_4C;
extern s32 lbl_1_bss_78;
extern s32 lbl_1_bss_7C;
extern void *lbl_1_bss_8;
extern s32 lbl_1_bss_80;
extern SPRCACHE *lbl_1_bss_98;
extern OPHEAP *lbl_1_bss_A0;
extern void *lbl_1_bss_A8;
extern s32 lbl_1_bss_B0;
extern s32 lbl_1_bss_B4;
extern s32 lbl_1_bss_B8;
extern u8 lbl_1_bss_BC;
extern u8 lbl_1_bss_BD;
extern u8 lbl_1_bss_C0;
extern u8 lbl_1_bss_C1;
extern M784MT lbl_1_bss_C8;
extern void *lbl_1_data_100;
extern char *lbl_1_data_10DC[];
extern void *lbl_1_data_110;
extern char lbl_1_data_13EC[];
extern u8 lbl_1_data_1414[0x1D];
extern u8 lbl_1_data_1431[0x1F];
extern u8 lbl_1_data_1450[0x38];
extern void *lbl_1_data_1488;
extern u8 lbl_1_data_1498;
extern u8 lbl_1_data_1499;
extern u8 lbl_1_data_149A;
extern u8 lbl_1_data_149B;
extern char lbl_1_data_149C[21];
extern char lbl_1_data_14B1[];
extern char lbl_1_data_14CB[];
extern u8 lbl_1_data_14E6[34];
extern u8 lbl_1_data_1508[0x10];
extern char lbl_1_data_1518[];
extern char lbl_1_data_1533[];
extern u8 lbl_1_data_1550[];
extern PTMF lbl_1_data_1560;
extern u8 lbl_1_data_156C;
extern u8 lbl_1_data_156D;
extern u8 lbl_1_data_156E;
extern u8 lbl_1_data_156F;
extern char lbl_1_data_158D[];
extern char lbl_1_data_15A7[];
extern void *lbl_1_data_15C8[];
extern GAMESHELLVTBL lbl_1_data_15D8;
extern u8 lbl_1_data_1640[0x1D];
extern u8 lbl_1_data_165D[0x1F];
extern u8 lbl_1_data_1678;
extern u16 lbl_1_data_167A;
extern char lbl_1_data_167C[];
extern char lbl_1_data_1691[];
extern char lbl_1_data_16AB[];
extern PTMF lbl_1_data_414;
extern void *lbl_1_data_43C;
extern void *lbl_1_data_550;
extern PTMF lbl_1_data_690;
extern void *lbl_1_data_6AC;
extern M784SNDVIEW lbl_1_data_6D0[16];
extern M784RANGE lbl_1_data_790;
extern char lbl_1_data_7A0[];
extern char lbl_1_data_7BB[];
extern char lbl_1_data_7D8[];
extern char lbl_1_data_7E4[];
extern char lbl_1_data_7EC[];
extern char lbl_1_data_800[21];
extern u8 lbl_1_data_815[59];
extern char lbl_1_data_84C[30];
extern PTMF lbl_1_data_B8;
extern PTMF lbl_1_data_C4;
extern void *lbl_1_data_D0[];
extern void *lbl_1_data_F0[];
extern s32 lbl_1_rodata_4E8;
extern s32 lbl_1_rodata_888;
extern f32 lbl_1_rodata_920;
extern f32 lbl_1_rodata_924;
extern f32 lbl_1_rodata_928;
extern f32 lbl_1_rodata_96C;
extern f32 lbl_1_rodata_970;
extern f32 lbl_1_rodata_980;
extern f32 lbl_1_rodata_984;
extern f32 lbl_1_rodata_988;
extern f32 lbl_1_rodata_98C;
extern f32 lbl_1_rodata_990;
extern f32 lbl_1_rodata_994;
extern f32 lbl_1_rodata_998;
extern f32 lbl_1_rodata_9E0;
extern f32 lbl_1_rodata_A20;
extern f64 lbl_1_rodata_A48;
extern f32 lbl_1_rodata_C70;
extern u32 lbl_1_rodata_CB0[2];
extern u32 lbl_1_rodata_D28[4];

/* ---- hand-written functions and data ---- */
/* ---- m749 game types ---- */
#define M749_ABS(x) (((x) < 0) ? -(x) : (x))
typedef struct M749Board_s M749BOARD;
/* Game field (bss_0): grid graph of cells, the four players and three items. */
struct M749Board_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ s32 winners[4];
    /* 0x20 */ s32 nWinners;
    /* 0x24 */ M749PLAYER *players[4];
    /* 0x34 */ s32 pend[4]; /* target cells, -1 = empty */
    /* 0x44 */ s32 pendCount;
    /* 0x48 */ s32 pendRand;
    /* 0x4C */ M749ITEM *items[3];
    /* 0x58 */ s32 cellU0;
    /* 0x5C */ s32 cellCount;
    /* 0x60 */ Vec *cells;
    /* 0x64 */ M784VEC segs;
    /* 0x70 */ u8 pad70[0x94 - 0x70];
    /* 0x94 */ s32 itemCell[3];
};
typedef struct M749Input_s M749INPUT;
typedef struct M749InputVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*read)(M749INPUT *thisP, s32 *out);
} M749INPUTVTBL;
/* Input source for one player; the base reads the pad, the COM subclass (M749COM) runs an AI. */
struct M749Input_s {
    /* 0x00 */ M749INPUTVTBL *vtbl;
    /* 0x04 */ s32 stk;
    /* 0x08 */ s32 down;
    /* 0x0C */ s32 held;
    /* 0x10 */ u8 pad10[8];
    /* 0x18 */ M749PLAYER *owner;
    /* 0x1C */ s32 padNo;
};
/* COM input: chases the nearest other player along the cell graph. */
struct M749Com_s {
    /* 0x00 */ M749INPUTVTBL *vtbl;
    /* 0x04 */ s32 stk;
    /* 0x08 */ s32 down;
    /* 0x0C */ s32 held;
    /* 0x10 */ u8 pad10[8];
    /* 0x18 */ M749PLAYER *owner;
    /* 0x1C */ s32 level;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ Vec target;
    /* 0x30 */ s32 count0;
    /* 0x34 */ f32 wait;
    /* 0x38 */ f32 timer;
    /* 0x3C */ s32 count;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ PTMF state;
    /* 0x50 */ M782BCAST events;
};
extern M749BOARD *lbl_1_bss_0;
extern const f32 lbl_1_rodata_10[4];
extern const f32 lbl_1_rodata_20[4];
extern const s32 lbl_1_rodata_34[4];
extern const f32 lbl_1_rodata_44[4];
extern const f32 lbl_1_rodata_54[4];
extern const f64 lbl_1_rodata_68;
extern const s32 lbl_1_rodata_70[][12];
extern const s32 lbl_1_data_60[4];
extern M784PTMF lbl_1_data_0;
extern M784PTMF lbl_1_data_C;
extern PTMF lbl_1_data_18;
extern PTMF lbl_1_data_24;
extern PTMF lbl_1_data_30;
extern PTMF lbl_1_data_3C;
extern PTMF lbl_1_data_48;
extern PTMF lbl_1_data_54;
extern PTMF lbl_1_data_70;
extern PTMF lbl_1_data_7C;
extern PTMF lbl_1_data_88;
extern PTMF lbl_1_data_94;
extern PTMF lbl_1_data_A0;
extern PTMF lbl_1_data_AC;
extern void *lbl_1_data_D0[];
extern void *lbl_1_data_E0[];
extern void *lbl_1_data_F0[];
void fn_1_0(M749INPUT *thisP);
M749INPUT *fn_1_58(M749INPUT *thisP, M749PLAYER *owner);
void fn_1_BC(M749INPUT *thisP, s32 *out);
M749COM *fn_1_120(M749COM *thisP, M749PLAYER *owner, s32 level);
void fn_1_490(M749COM *thisP, s32 *out);
void fn_1_668(M749COM *thisP);
void fn_1_7AC(M749COM *thisP, s32 *out);
void fn_1_898(M749COM *thisP, s32 *out);
void fn_1_A70(M749COM *thisP, s32 *out);
void fn_1_B94(M749COM *thisP);
void fn_1_C2C(M749COM *thisP);
/* Resource table: particle/anim data used by the effects. */
typedef struct M749Res_s {
    /* 0x00 */ ANIMDATA *anim[4];
} M749RES;
typedef struct M749Assets_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ u8 sub10[8];
    /* 0x18 */ M784MODELREC *ring[11];
    /* 0x44 */ M784MODELREC *mark[11];
    /* 0x70 */ M784MODELREC *blink;
    /* 0x74 */ f32 timer;
    /* 0x78 */ f32 wait;
    /* 0x7C */ M784INTVEC anims;
    /* 0x88 */ M784INTVEC list2;
} M749ASSETS;
/* Smoke puff emitter (0x28): wraps a Hu3D particle model whose particles fade in and out around pos. */
#pragma cplusplus on
typedef struct M749Smoke_s {
    M749Smoke_s(Vec *pos, u32 camMask);
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *part;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec vel;
    /* 0x24 */ u8 active;
    /* 0x25 */ u8 started;
} M749SMOKE;
#pragma cplusplus reset
/* Burst effect object (0x?): base object with a particle wrapper at 0x10. */
#pragma cplusplus on
typedef struct M749Burst_s {
    M749Burst_s(ANIMDATA *anim);
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M741PARTICLE part;
} M749BURST;
#pragma cplusplus reset
extern M749ASSETS *lbl_1_bss_14;
extern GXColor lbl_1_rodata_280;
extern void *lbl_1_data_180[];
extern void *lbl_1_data_190[];
extern PTMF lbl_1_data_124;
M749BURST *fn_1_1174(M749BURST *thisP, ANIMDATA *anim, Vec *pos);
M749BURST *fn_1_13C4(M749BURST *thisP, s16 del);
void fn_1_1434(M749BURST *thisP);
void fn_1_14AC(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
M749SMOKE *fn_1_17F8(M749SMOKE *thisP, s16 del);
void fn_1_1858(M749SMOKE *thisP, HU3D_PARTICLE_DATA *d);
void fn_1_1978(M749SMOKE *thisP, Mtx mtx);
void fn_1_1BC0(M749SMOKE *thisP, Vec *pos);
void fn_1_1C44(M749SMOKE *thisP, Vec *pos);
/* Flying orb (0x5C): a model that eases toward target points and leaves a smoke trail (M749SMOKE). */
typedef struct M749Orb_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M784MODELREC model;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ Vec tgtA;
    /* 0x38 */ Vec tgtB;
    /* 0x44 */ M749SMOKE *smoke;
    /* 0x48 */ u8 shrunk;
    /* 0x4C */ f32 scale;
    /* 0x50 */ PTMF state;
} M749ORB;
extern PTMF lbl_1_data_130;
extern PTMF lbl_1_data_13C;
extern PTMF lbl_1_data_148;
M749ORB *fn_1_1DB4(M749ORB *thisP, s32 dataNum, Vec *pos);
M749ORB *fn_1_2198(M749ORB *thisP, s16 del);
void fn_1_22A4(M749ORB *thisP);
void fn_1_2444(M749ORB *thisP);
void fn_1_265C(M749ORB *thisP);
/* Dust puff trail: spawns particles beside a moving point, perpendicular to its direction. */
#pragma cplusplus on
typedef struct M749Dust_s {
    M749Dust_s(ANIMDATA *anim);
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ Vec center;
    /* 0x1C */ s16 model;
    /* 0x20 */ ANIMDATA *anim;
    /* 0x24 */ HU3D_PARTICLE *part;
    /* 0x28 */ s32 timer;
} M749DUST;
#pragma cplusplus reset
extern void *lbl_1_data_160[];
extern f32 lbl_1_bss_10;
extern PTMF lbl_1_data_154;
extern void *lbl_1_data_170[];
void fn_1_2740(M749ORB *thisP, Vec *start, Vec *tgt);
void fn_1_2990(M749BURST *thisP, HU3D_PARTICLE_DATA *d);
M749BURST *fn_1_2B80(M749BURST *thisP, ANIMDATA *anim);
M749BURST *fn_1_2E70(M749BURST *thisP, s16 del);
void fn_1_2EE4(M749BURST *thisP, Vec *pos);
void fn_1_3138(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
void fn_1_3B44(M749DUST *thisP, Mtx mtx);
void fn_1_3304(M749DUST *thisP, s32 idx, HU3D_PARTICLE_DATA *d, Vec *center, Vec *dir);
M749DUST *fn_1_34EC(M749DUST *thisP, ANIMDATA *anim);
void fn_1_38F0(M749DUST *thisP, Vec *center, Vec *dir);
/* Stage resource holder (bss_14, embedded at +0x34 of the 0xCC world object): the loaded sprite animations and a
   blinking stage model. */
extern void *lbl_1_data_1C8[];
extern f32 lbl_1_data_120;
void fn_1_3C58(void);
M749ASSETS *fn_1_3CE4(M749ASSETS *thisP);
M749ASSETS *fn_1_413C(M749ASSETS *thisP, s16 del);
void fn_1_456C(M749ASSETS *thisP);
/* Per-player score display (bss_24, 0x40): four score boxes, four timers and the four scores. */
typedef struct M749Scores_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ void *box[4];
    /* 0x20 */ MGTIMER *timer[4];
    /* 0x30 */ s32 score[4];
} M749SCORES;
struct M749Pair_s {
    /* 0x0 */ s32 id;
    /* 0x4 */ s32 score;
};
/* World object (0xCC): base at 0, registry at +4, asset holder at +0x34. */
typedef struct M749World_s {
    /* 0x00 */ u8 base[4];
    /* 0x04 */ u8 reg[0x30];
    /* 0x34 */ M749ASSETS assets;
} M749WORLD;
/* Game object (0x378): shell, game thread at +0x30, the world and the minigame timer. */
struct M749Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ s32 flag;
    /* 0x36C */ M749WORLD *world;
    /* 0x370 */ void *timer;
    /* 0x374 */ u8 pad374[4];
};
extern M749SCORES *lbl_1_bss_24;
extern void *lbl_1_data_228[];
M749GAME *fn_1_5144(M749GAME *thisP);
M749GAME *fn_1_526C(M749GAME *thisP, s16 del);
void fn_1_5350(M749GAME *thisP, OMOBJMAN *objMan);
void fn_1_5450(M749GAME *thisP);
u8 fn_1_57A8(M749GAME *thisP);
void fn_1_57FC(M749GAME *thisP);
void fn_1_5A38(M749GAME *thisP);
s32 fn_1_F8F4(M749SCORES *s, s32 i);
void fn_1_6B58(M749BOARD *board, s32 id);
void fn_1_F790(M749SCORES *s);
/* Minigame timer wrapper (thread.c); void, so the calls leave no result register. */
void fn_1_289B8(void *t, s32 maxTime, s32 endTime, s32 recordTime);
void fn_1_28B60(void *t, s32 offType);
void fn_1_28C14(void *t);
void fn_1_280E4(void *box, f32 v);

extern void fn_1_28224(void *thread, u32 stackSize);
extern void *fn_1_288CC(void *p, s32 a);
/* Stage resource holder (bss_14, embedded at +0x34 of the 0xCC world object): the loaded sprite animations, the
   cell ring/marker models and a blinking stage model. */
extern const Vec lbl_1_rodata_340;
extern const Vec lbl_1_rodata_34C;
extern const GXColor lbl_1_rodata_358;
extern Vec lbl_1_data_1A4[3];
extern char lbl_1_data_1A0[];
extern const s32 lbl_1_rodata_38C[4];
extern const Vec lbl_1_rodata_3D0;
void fn_1_42E4(M749ASSETS *thisP);
void fn_1_465C(M749ASSETS *thisP);
void fn_1_4738(M749ASSETS *thisP);
void fn_1_4AC8(M749ASSETS *thisP, M782EVENT *ev);
void fn_1_4B80(M749ASSETS *volatile thisP, M782EVENT *ev);
/* Wall segment (0x18): two points. */
typedef struct M749Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M749SEG;
/* Wall object (collision segments, hooked as a model): base at 0, sub object at 0x10, segment vector at 0x18. */
typedef struct M749Walls_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ u8 sub10[8];
    /* 0x18 */ M784VEC segs;
} M749WALLS;
extern const M749SEG lbl_1_data_258[10];
extern void *lbl_1_data_348[];
extern void *lbl_1_data_358[];
extern void *lbl_1_data_37C[];
extern char lbl_1_data_39C[];
extern char lbl_1_data_3B9[];
M749WALLS *fn_1_6338(M749WALLS *thisP);
M749WALLS *fn_1_64E8(M749WALLS *thisP, s16 del);
M749BOARD *fn_1_6A8C(M749BOARD *thisP, s16 del);
u8 fn_1_6B78(M749BOARD *board, s32 id);
s32 fn_1_6BE4(M749BOARD *board);
void fn_1_6BC4(M749BOARD *board, s32 id);
void fn_1_6C64(M749BOARD *board);
void fn_1_6CC8(M749BOARD *board, s32 idx, M749ITEM *item);
s32 fn_1_6CD8(M749BOARD *board, Vec *pos);
u8 fn_1_6D5C(M749BOARD *board, s32 playerNo, s32 cell);
u8 fn_1_6DD4(M749BOARD *board, s32 playerNo, s32 cell);
void fn_1_7C60(M784VEC *v, M749SEG *pos, u32 n, M749SEG *volatile val);
typedef u8 (*M749CMP)(M749PAIR *, M749PAIR *);
extern s32 lbl_1_bss_2C;
extern s8 lbl_1_bss_30;
#define M749_SWAP(a, b) \
    do { \
        M749PAIR t = *(a); \
        (a)->id = (b)->id; \
        (a)->score = (b)->score; \
        (b)->id = t.id; \
        (b)->score = t.score; \
    } while (0)
void fn_1_5BF8(M749PAIR *first, M749PAIR *last, M749CMP cmp);
void fn_1_6078(M749PAIR *a, M749PAIR *b, M749PAIR *c, M749CMP cmp);
void fn_1_6218(M749PAIR *first, M749PAIR *last, M749CMP cmp);
/* The 11 cell centres. */
typedef struct M749Cells_s {
    /* 0x00 */ Vec v[11];
} M749CELLS;
extern const M749CELLS lbl_1_rodata_414;
extern const GXColor lbl_1_rodata_410;
M749BOARD *fn_1_6838(M749BOARD *thisP);
void fn_1_65B4(M749WALLS *thisP, Mtx mtx);
Vec fn_1_6E38(M749BOARD *b, s32 idx, Vec *pos);
Vec fn_1_700C(M749BOARD *b, Vec *pos);
Vec fn_1_7168(M749BOARD *b, Vec *pos, Vec *dir, u8 flag);
void fn_1_746C(M749BOARD *b, Vec *pos);
u8 fn_1_75B8(M749BOARD *b, Vec *pos);
u8 fn_1_7708(M749BOARD *b, s32 idx);
u8 fn_1_7934(M749BOARD *b, Vec *pos);
/* Camera data: M784CAMENT plus the flag byte at +0x4C (size 0x50). */
typedef struct M749CamData_s {
    /* 0x00 */ M784CAMENT e;
    /* 0x3C */ Vec unk3C;
    /* 0x48 */ s32 unk48;
    /* 0x4C */ u8 flag;
} M749CAMDATA;
/* The first three vectors of a camera entry (current position, up, current target), copied as one block. */
typedef struct M749CamView_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M749CAMVIEW;
/* Camera object (0xD0): eases between the saved view and event views. */
typedef struct M749Cam_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M784MODELREC model;
    /* 0x14 */ M749CAMDATA cam;
    /* 0x64 */ M749CAMDATA save;
    /* 0xB4 */ f32 f;
    /* 0xB8 */ f32 timer;
    /* 0xBC */ M782BCAST events;
    /* 0xC4 */ PTMF state;
} M749CAM;
extern void *lbl_1_data_42C[];
extern M784PTMF lbl_1_data_3D8;
extern M784PTMF lbl_1_data_3E4;
extern M784PTMF lbl_1_data_3F0;
extern PTMF lbl_1_data_3FC;
extern PTMF lbl_1_data_408;
extern PTMF lbl_1_data_420;
extern const Vec lbl_1_rodata_520;
extern const Vec lbl_1_rodata_52C;
extern const Vec lbl_1_rodata_538;
extern const Vec lbl_1_rodata_544;
extern const Vec lbl_1_rodata_550;
extern const Vec lbl_1_rodata_55C;
M749CAM *fn_1_8B40(M749CAM *thisP);
M749CAM *fn_1_93B0(M749CAM *s, s16 del);
void fn_1_8F9C(register M749CAM *thisP);
void fn_1_8FF0(M749CAM *thisP);
void fn_1_90A4(M749CAM *thisP, s32 *ev);
void fn_1_91E0(M749CAM *thisP, s32 *ev);
void fn_1_92D8(M749CAM *thisP, f32 t);
f32 fn_1_95AC(f32 a, f32 b, f32 t);
/* Registers a handler: copies the delegate through temporaries and adds it to the event map with
 * the given key. */
#define M749_REG(fn, reg, owner, data, key) \
    do { \
        M784PTMF a_; \
        M784PTMF b_; \
        M784PTMF c_; \
        M784BOUND bd_; \
        a_ = (data); \
        b_ = a_; \
        c_ = b_; \
        bd_.mfn = c_; \
        bd_.obj = (owner); \
        fn(reg, &bd_, key); \
    } while (0)
/* Pickup item on the board (0x98): a model with a hook model, sparkles and dust, driven by a state delegate. */
struct M749Item_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ u8 model[0x10];
    /* 0x20 */ s32 idx;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 motion;
    /* 0x40 */ s16 hookModel;
    /* 0x42 */ u8 pad42[0x50 - 0x42];
    /* 0x50 */ s32 unk50;
    /* 0x54 */ u8 unk54;
    /* 0x55 */ u8 pad55[0x58 - 0x55];
    /* 0x58 */ f32 stepTimer;
    /* 0x5C */ s32 step;
    /* 0x60 */ s32 kind;
    /* 0x64 */ s32 cell;
    /* 0x68 */ s32 unk68;
    /* 0x6C */ f32 unk6C;
    /* 0x70 */ s32 unk70;
    /* 0x74 */ f32 timer;
    /* 0x78 */ f32 wait;
    /* 0x7C */ M749BURST *sparkle;
    /* 0x80 */ M749DUST *dust;
    /* 0x84 */ PTMF state;
    /* 0x90 */ M782BCAST events;
};
extern M784PTMF lbl_1_data_450;
extern M784PTMF lbl_1_data_45C;
extern M784PTMF lbl_1_data_468;
extern M784PTMF lbl_1_data_474;
extern M784PTMF lbl_1_data_480;
extern M784PTMF lbl_1_data_48C;
extern PTMF lbl_1_data_498;
extern PTMF lbl_1_data_4B0;
extern void *lbl_1_data_540[];
extern char lbl_1_data_4A4[];
extern const u32 lbl_1_rodata_568[7];
M749ITEM *fn_1_9708(M749ITEM *thisP, s32 idx, s32 dataNum, Vec *pos, Vec *rot);
void fn_1_9D98(M749ITEM *thisP, u32 dataNum, u8 loop);
M749ITEM *fn_1_9E9C(M749ITEM *thisP, s16 del);
void fn_1_9F28(M749ITEM *thisP);
void fn_1_9FE8(M749ITEM *thisP);
void fn_1_A240(M749ITEM *thisP);
extern PTMF lbl_1_data_4EC;
extern PTMF lbl_1_data_504;
extern PTMF lbl_1_data_510;
extern PTMF lbl_1_data_51C;
extern PTMF lbl_1_data_528;
extern PTMF lbl_1_data_534;
void fn_1_AB2C(M749ITEM *thisP);
void fn_1_B0F0(M749ITEM *thisP);
void fn_1_B110(M749ITEM *thisP);
void fn_1_B224(M749ITEM *thisP);
void fn_1_B30C(M749ITEM *thisP);
void fn_1_B3DC(M749ITEM *thisP);
void fn_1_B4CC(M749ITEM *thisP);
void fn_1_B6D8(M749ITEM *thisP);
/* Player (0x9C): character model at +0x10, input source, position/rotation, events and a state delegate. */
struct M749Player_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M784CHROBJ chr;
    /* 0x28 */ M749INPUT *input;
    /* 0x2C */ s32 playerNo;
    /* 0x30 */ s32 charNo;
    /* 0x34 */ Vec pos;
    /* 0x40 */ Vec rot;
    /* 0x4C */ Vec vel;
    /* 0x58 */ u32 motionKey;
    /* 0x5C */ u8 unk5C;
    /* 0x5D */ u8 pad5D[3];
    /* 0x60 */ s32 unk60;
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 unk68;
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ u8 unk70;
    /* 0x71 */ u8 pad71[3];
    /* 0x74 */ s32 cell;
    /* 0x78 */ s32 mode;
    /* 0x7C */ s32 unk7C;
    /* 0x80 */ M784MODELREC *halo;
    /* 0x84 */ M749BURST *sparkle;
    /* 0x88 */ M782BCAST events;
    /* 0x90 */ PTMF state;
};
extern M784PTMF lbl_1_data_5A0;
extern M784PTMF lbl_1_data_5AC;
extern M784PTMF lbl_1_data_5B8;
extern M784PTMF lbl_1_data_5C4;
extern M784PTMF lbl_1_data_5D0;
extern PTMF lbl_1_data_5DC;
extern PTMF lbl_1_data_5E8;
extern void *lbl_1_data_69C[];
extern const u32 lbl_1_rodata_6E8[9];
extern const f32 lbl_1_rodata_70C[15];
M749PLAYER *fn_1_CF8C(M749PLAYER *thisP, s32 idx, Vec *pos);
M749PLAYER *fn_1_D6A4(M749PLAYER *thisP, s16 del);
void fn_1_D78C(register M749PLAYER *thisP);
void fn_1_D930(M749PLAYER *thisP, u32 key, u8 flagA, u8 flagB, f32 speed);
void fn_1_DA14(M749PLAYER *thisP, u8 a, u8 b);
void fn_1_DBD4(M749PLAYER *thisP);
void fn_1_F88C(M749SCORES *s, s32 idx, s32 value);
extern PTMF lbl_1_data_600;
extern PTMF lbl_1_data_624;
extern PTMF lbl_1_data_630;
extern PTMF lbl_1_data_63C;
extern PTMF lbl_1_data_648;
extern PTMF lbl_1_data_654;
extern PTMF lbl_1_data_660;
extern PTMF lbl_1_data_684;
extern void *lbl_1_data_6C0[];
void fn_1_CE4C(s16 model, u8 r, u8 g, u8 b);
void fn_1_CD48(M784VEC *v);
f32 fn_1_BFFC(Vec *v, Vec *out, f32 max);
void fn_1_F810(M749SCORES *s);
M749SCORES *fn_1_F6C8(M749SCORES *thisP, s16 del);
void fn_1_EA30(M749PLAYER *thisP);
void fn_1_E55C(M749PLAYER *thisP);
void fn_1_E22C(M749PLAYER *thisP);
void fn_1_E32C(M749PLAYER *thisP);
void fn_1_E450(M749PLAYER *thisP);
void fn_1_DE4C(M749PLAYER *thisP);
extern PTMF lbl_1_data_5F4;
extern PTMF lbl_1_data_66C;
extern PTMF lbl_1_data_678;
extern s32 lbl_1_bss_84;
extern s8 lbl_1_bss_88;
extern s32 lbl_1_bss_8C;
extern s8 lbl_1_bss_90;
void fn_1_E630(M749PLAYER *thisP);
void fn_1_E8DC(M749PLAYER *thisP);
void fn_1_EAE4(M749PLAYER *thisP);
void fn_1_DC58(M749PLAYER *thisP);
extern PTMF lbl_1_data_60C;
extern PTMF lbl_1_data_618;
void fn_1_DFCC(M749PLAYER *thisP);
void fn_1_EE2C(M749PLAYER *thisP);
/* Ring element (0x28): position, velocity and orientation of one floating piece. */
#pragma cplusplus on
typedef struct M749RingEl_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ Quaternion q;
} M749RINGEL;
#pragma cplusplus reset
extern PTMF lbl_1_data_4F8;
extern const Vec lbl_1_rodata_5FC;
extern void *lbl_1_data_560[];
extern char lbl_1_data_570[];
extern char lbl_1_data_585[];
void fn_1_C978(M784VEC *v, u32 n, s16 *val);
#pragma cplusplus on
extern "C" void fn_1_CAB8(M784VEC *v, u32 n, const M749RINGEL &val);
#pragma cplusplus reset
struct M749Rings_s *fn_1_BF50(struct M749Rings_s *thisP, s16 del);
void fn_1_AC40(M749ITEM *thisP);
extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
void *fn_1_278BC(void *thisP, s32 x, s32 y, s32 charNo);
void fn_1_27CEC(void *box, f32 x, f32 y);
void fn_1_280A4(void *box, s32 idx);
s32 fn_1_27C7C(void *box);
f32 fn_1_27B58(void *box);
f32 fn_1_27B50(void *box);
M749SCORES *fn_1_F36C(M749SCORES *thisP);
void fn_1_211E4(Vec *out, f32 *q, s32 axis);
void fn_1_ADF4(M749ITEM *thisP);
/* Goal ring (n models scattered on a ring around a point, each with a drift element). */
typedef struct M749Rings_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ Vec center;
    /* 0x1C */ f32 radius;
    /* 0x20 */ M784VEC models; /* M784MODELREC (2 bytes each) */
    /* 0x2C */ M784VEC els; /* M749RINGEL */
} M749RINGS;
extern M749RINGEL lbl_1_bss_50;
M749RINGS *fn_1_B908(M749RINGS *thisP, s32 n, f32 x, f32 z, f32 radius);
extern PTMF lbl_1_data_4BC;
extern PTMF lbl_1_data_4C8;
extern PTMF lbl_1_data_4D4;
extern PTMF lbl_1_data_4E0;
void fn_1_A300(M749ITEM *thisP);
void fn_1_C0E0(M749RINGS *thisP);
/* ---- end hand-written ---- */

GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_28;
}
f32 M784_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}
static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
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
static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}
static M784QENT *M784_QEntDtor(M784QENT *x)
{
    return x;
}
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}
static u16 *S16V_Begin(M784S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}
static REGNODE **RegRoot_708(REGMAP *m)
{
    return &m->root;
}
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile sv = self;

    return *a < *b;
}
static SPRNODE_781 **SprRoot_781(SPRCACHE_781 *m)
{
    return &m->root;
}
static u8 SprLess(u8 *self, s32 *a, s32 *b)
{
    u8 *s2 = self;
    u8 *volatile s = s2;

    return *a < *b;
}
static SPRNODE_781 *SprParentOf(SPRNODE_781 *n)
{
    return (SPRNODE_781 *)(n->parent & ~1);
}
static SPRNODE_781 *SprGrand(SPRNODE_781 *n)
{
    u32 *pp = &SprParentOf(n)->parent;

    return (SPRNODE_781 *)(*pp & ~1);
}
static u8 SprIsRed(SPRNODE_781 *n)
{
    return (n->parent & 1) != 0;
}
static u8 SprCmp2(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;
    u8 *volatile t = s;

    return *a < *b;
}
static EVNODE_781 **EvRoot(EVMAP_781 *m)
{
    return &m->root;
}
static FNNODE_781 **FnRoot_781(FNSET_781 *s)
{
    return &s->root;
}
static u8 FnLessR(u8 *self, M781FUNCTOR **a, M781FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
SPRNODE_781 *RbParV(SPRNODE_781 *n)
{
    return (SPRNODE_781 *)(n->parent & ~1u);
}
SPRNODE_781 *RbParRaw(SPRNODE_781 *n)
{
    u32 *p = &n->parent;

    return (SPRNODE_781 *)(*p & ~1u);
}
u8 RbRedRaw(SPRNODE_781 *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
void RbSetParRaw(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}
void RbSetColor(SPRNODE_781 *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}
SPRNODE_781 *RbMin(SPRNODE_781 *volatile n)
{
    while (n->left != 0) {
        n = n->left;
    }
    return n;
}
static FNNODE_716 **FnRoot_716(FNSET_716 *s)
{
    return &s->root;
}
static u8 FnLessR_716(u8 *self, FUNCTOR **a, FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
static u8 QEntGt(M784QENT *a, M784QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
static Vec *M783_VecDtor(Vec *x)
{
    return x;
}
static u32 VecAllocMax_783(void)
{
    u32 r = M783_VEC_MAX;

    return r;
}
static u32 VecMaxSize3(void)
{
    u32 r = VecAllocMax_783();

    return r;
}
static s32 M783_VecSize(M784VEC *v)
{
    return v->count;
}
static Vec *M783_VecAt(M784VEC *v, s32 i)
{
    Vec **pp = (Vec **)&v->data;
    return *pp + i;
}
static f32 *M783_FAt(M784VEC *v, s32 i)
{
    f32 **pp = (f32 **)&v->data;
    return *pp + i;
}
static f32 M783_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}
static f32 M783_Min2(f32 a, f32 b)
{
    return M783_Min1(a, b);
}
static f32 M783_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}
static f32 M783_Max2(f32 a, f32 b)
{
    return M783_Max1(a, b);
}
void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
static u8 MapLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}
static REGNODE **RRoot(REGMAP *m)
{
    return &m->root;
}
static u8 LEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
GAMESHELL *ShellGet_702(void)
{
    return lbl_1_bss_28;
}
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
GAMESHELL *ShellGet_784(void)
{
    return lbl_1_bss_28;
}
static s32 M784_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad(void *p)
{
    return (u8)M784_ChrIsCom(p) ? -1 : GwPlayerConf[CHROBJ->slot].padNo;
}
void **M782Vec_Begin(M784VEC *v)
{
    void **pd = (void **)&v->data;

    return (void **)*pd;
}
void **M782Vec_End(M784VEC *v)
{
    void **pd = (void **)&v->data;

    return (void **)*pd + v->count;
}
static BCNODE **BcRoot(BCMAP *m)
{
    return &m->root;
}
static u8 LEmpty_782(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

#pragma dont_inline reset

#pragma cplusplus on
/* C++ view of the item: the model record is a second base at +0x10, so a conversion to it is null checked. */
struct M749ItemHead {
    u8 pad[0x10];
};
struct M749ModelRec {
    s16 id;
};
struct M749ItemView : M749ItemHead, M749ModelRec { };

static inline s16 M749RecId(M749ModelRec *m)
{
    return (s16)(s32)m->id;
}

/* It still makes a getter a statement body, which is what gives the original's result temp plus
 * one copy at every call. */
#define M749_ASSERT(cond) ((void)0)

/* The board and score singletons. */
static inline M749BOARD *M749BoardGet(void)
{
    M749_ASSERT(lbl_1_bss_0 != NULL);
    return lbl_1_bss_0;
}

static inline M749SCORES *M749ScoresGet(void)
{
    M749_ASSERT(lbl_1_bss_24 != NULL);
    return lbl_1_bss_24;
}

static inline s32 M749BoardWinnerNum(M749BOARD *b)
{
    return b->nWinners;
}

/* Player by number: the checked getter, and the plain one the loops use. */
static inline M749PLAYER *M749BoardPlayer(M749BOARD *b, s32 no)
{
    M749_ASSERT(no < 4);
    return b->players[no];
}

static inline void M749BoardPlayerSet(M749BOARD *b, s32 no, M749PLAYER *pl)
{
    b->players[no] = pl;
}

static inline M749PLAYER *M749BoardPlayerAt(M749BOARD *b, s32 no)
{
    return b->players[no];
}

static inline s32 M749PlayerCell(M749PLAYER *pl)
{
    return pl->cell;
}

static inline s32 M749PlayerMode(M749PLAYER *pl)
{
    return pl->mode;
}


static inline f32 M749VecMag(const Vec &v)
{
    return PSVECMag(&v);
}

/* Heading of v in the XZ plane, in degrees. */
static inline f32 M749VecAngleY(const Vec &v)
{
    return 180.0 * atan2(v.x, v.z) / 3.141592653589793;
}

/* Turns the angle from toward to by rate (degrees, result in 0..360). */
static inline f32 M749AngleApproach(f32 to, f32 from, f32 rate)
{
    f32 diff;
    f32 r;

    diff = fmod(to - from, 360.0);
    if (diff < 0.0f) {
        diff += 360.0f;
    }
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    r = fmod(from + rate * diff, 360.0);
    if (r < 0.0f) {
        r += 360.0f;
    }
    return r;
}

/* Player number item no goes for. */
static inline s32 M749BoardItemTarget(M749BOARD *b, s32 no)
{
    return b->itemCell[no];
}

static inline void M749BoardItemTargetSet(M749BOARD *b, s32 no, s32 player)
{
    b->itemCell[no] = player;
}

/* The vector's buffer pointer, by reference (the original reads it through an accessor of a member object). */
static inline void *&M749VecBuf(M784VEC &v)
{
    return v.data;
}
#pragma cplusplus reset

#define M749_ITEM_MODEL_ID(item) M749RecId((M749ItemView *)(item))

#pragma cplusplus on
/* C++ view of the controller object: only its virtual destructor is used. */
class M749InputV {
public:
    virtual ~M749InputV();
};

/* The asset holder singleton and its animations (checked vector element access). */
static inline M749ASSETS *M749AssetsGet(void)
{
    M749_ASSERT(lbl_1_bss_14 != NULL);
    return lbl_1_bss_14;
}

static inline ANIMDATA *&M749AnimAt(M784INTVEC &v, s32 i)
{
    M749_ASSERT(i < v.count);
    return ((ANIMDATA **)M749VecBuf(*(M784VEC *)&v))[i];
}

static inline ANIMDATA *M749AssetsAnim(M749ASSETS *a, s32 i)
{
    return M749AnimAt(a->anims, i);
}

/* State delegate assignment: the member function pointer is taken by value. */
static inline void M749CbSet(PTMF &dst, PTMF cb)
{
    dst = cb;
}

/* Handler registration temporaries, shaped like bind1st(mem_fun(&Class::Handler), this): the member function
   wrapper is taken by value, the binder holds the wrapper and the object. */
struct M749MemFunT {
    M784PTMF f;
    M749MemFunT(M784PTMF p) : f(p) { }
};

static inline M749MemFunT M749MemFun(M784PTMF f)
{
    return M749MemFunT(f);
}

struct M749Binder1st {
    M749MemFunT op;
    void *value;
    M749Binder1st(const M749MemFunT &x, void *y) : op(x), value(y) { }
};

static inline M749Binder1st M749Bind1st(const M749MemFunT &op, void *x)
{
    return M749Binder1st(op, x);
}

/* Per-field vector copy (the vector class's assignment). */
static inline void M749VecAssign(Vec *dst, const Vec &src)
{
    dst->x = src.x;
    dst->y = src.y;
    dst->z = src.z;
}

/* The camera entry's eye and target, by reference (checked accessors). */
static inline Vec &M749CamEye(M749CAMDATA *cam)
{
    M749_ASSERT(cam != NULL);
    return cam->e.d;
}

static inline Vec &M749CamTarget(M749CAMDATA *cam)
{
    M749_ASSERT(cam != NULL);
    return cam->e.e;
}

/* Camera data assignment: the view part (position, up, target) as one block, then member by member. */
static inline void M749CamDataCopy(M749CAMDATA *dst, M749CAMDATA *src)
{
    *(M749CAMVIEW *)&dst->e = *(M749CAMVIEW *)&src->e;
    dst->e.d = src->e.d;
    dst->e.e = src->e.e;
    dst->unk3C = src->unk3C;
    dst->unk48 = src->unk48;
    dst->flag = src->flag;
}

static inline s16 M749ModelId(M784MODELREC *m)
{
    return (s16)(s32)m->model;
}

/* Board cell centre: element access of the cell vector, and the by-value getter. */
static inline Vec &M749CellAt(M749BOARD *b, s32 i)
{
    return ((Vec *)M749VecBuf(*(M784VEC *)&b->cellU0))[i];
}

static inline Vec M749BoardCell(M749BOARD *b, s32 i)
{
    return M749CellAt(b, i);
}

/* Vector assignments that yield the destination, as the vector class's operator= and set() do. */
static inline Vec &M749VecCopy(Vec &dst, const Vec &src)
{
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
    return dst;
}

static inline Vec &M749VecSet(Vec &dst, f32 x, f32 y, f32 z)
{
    dst.x = x;
    dst.y = y;
    dst.z = z;
    return dst;
}

/* Vector set whose components are passed as doubles (each is narrowed at its store). */
static inline Vec &M749VecSetD(Vec &dst, f64 x, f64 y, f64 z)
{
    dst.x = x;
    dst.y = y;
    dst.z = z;
    return dst;
}

/* Animation vector helpers: member pointer, end(), push_back (insert of one copy at the end). */
static inline M784INTVEC *M749IntVecPtr(M784INTVEC *v)
{
    return v;
}

static inline ANIMDATA **M749AnimBack(M784INTVEC &v)
{
    return (ANIMDATA **)M749VecBuf(*(M784VEC *)&v) + v.count;
}

static inline void M749AnimPush(M784INTVEC &v, ANIMDATA *const &x)
{
    fn_1_4C84(&v, (s32 *)M749AnimBack(v), 1, (s32 *)&x);
}

/* for_each over the animation vector with a function pointer wrapper (ptr_fun). */
static inline ANIMDATA **M749AnimBegin(M784INTVEC &v)
{
    M749_ASSERT(&v != NULL);
    return (ANIMDATA **)M749VecBuf(*(M784VEC *)&v);
}

static inline ANIMDATA **M749AnimEnd(M784INTVEC &v)
{
    M749_ASSERT(&v != NULL);
    return (ANIMDATA **)M749VecBuf(*(M784VEC *)&v) + v.count;
}

/* Releases a vector's buffer through the allocator's deallocate. */
static inline void M749Dealloc(void *p)
{
    fn_1_13F2C(p);
}

static inline void M749VecFree(M784VEC &v)
{
    M749Dealloc(M749VecBuf(v));
}

struct M749AnimFn {
    void (*fn)(ANIMDATA *);
    M749AnimFn(void (*f)(ANIMDATA *)) : fn(f) { }
    void operator()(ANIMDATA *anim) const { fn(anim); }
};

static inline M749AnimFn M749AnimForEach(ANIMDATA **first, ANIMDATA **last, M749AnimFn f)
{
    for (; first != last; ++first) {
        f(*first);
    }
    return f;
}

/* Player getters. */
static inline s32 M749PlayerNo(M749PLAYER *pl)
{
    return pl->playerNo;
}

static inline Vec M749PlayerPos(M749PLAYER *pl)
{
    return pl->pos;
}

/* push_back of a model pointer. */
static inline M784MODELREC **M749RecBack(M784INTVEC &v)
{
    return (M784MODELREC **)M749VecBuf(*(M784VEC *)&v) + v.count;
}

static inline void M749RecPush(M784INTVEC &v, M784MODELREC *const &x)
{
    fn_1_4C84(&v, (s32 *)M749RecBack(v), 1, (s32 *)&x);
}

/* Vector size and wall segment element access. */
static inline s32 M749VecCount(M784VEC &v)
{
    return v.count;
}

static inline M749SEG &M749SegAt(M784VEC &v, s32 i)
{
    return ((M749SEG *)M749VecBuf(v))[i];
}

/* Character number getter, and the object a holder slot points at (the holder's get()). */
static inline s32 M749PlayerCharNo(M749PLAYER *pl)
{
    return pl->charNo;
}

static inline void *M749SlotGet(void **slot)
{
    return *slot;
}

/* The game's timer wrapper. */
static inline void *M749GameTimer(M749GAME *game)
{
    return game->timer;
}

/* C++ view of the game object: the shell (thread owner) is a second base at +0x30. */
struct M749GameHead {
    u8 pad[0x30];
};
struct M749GameShell {
    u8 first;
};
struct M749GameView : M749GameHead, M749GameShell { };

static inline M749SEG *M749SegBack(M784VEC &v)
{
    return (M749SEG *)M749VecBuf(v) + v.count;
}

/* A vector member as a pointer (the member construction takes its address through a temp). */
static inline M784VEC *M749VecPtr(M784VEC *v)
{
    return v;
}

/* Empty vector construction. */
static inline void M749VecInit(M784VEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}

/* Registers a bound handler with a broadcaster register function (which takes the binder by reference). */
#define M749_BIND(fn, reg, owner, data, key)     fn((M782BCAST *)(reg), (M784BOUND *)&(const M749Binder1st &)M749Bind1st(M749MemFun(data), owner), key)
#pragma cplusplus reset

/* Clears the result and reads the input through the virtual read function. */
#pragma cplusplus on
namespace std {
namespace __fn_1_0 {
class Input {
public:
    virtual ~Input();
    virtual void read(s32 *out);
    /* 0x04 */ s32 stk;
    /* 0x08 */ s32 down;
    /* 0x0C */ s32 held;
};
extern "C" void fn_1_0(Input *self)
{
    self->stk = 0;
    self->down = 0;
    self->held = 0;
    self->read(&self->stk);
}
class __done;
}
}
#pragma cplusplus reset

M749INPUT *fn_1_58(M749INPUT *thisP, M749PLAYER *owner)
{
    thisP->vtbl = (M749INPUTVTBL *)lbl_1_data_F0;
    thisP->owner = owner;
    thisP->vtbl = (M749INPUTVTBL *)lbl_1_data_E0;
    {
        M749PLAYER *o = thisP->owner;
        s32 n = o->playerNo;
        s32 m = n;

        thisP->padNo = GwPlayerConf[m].padNo;
    }
    return thisP;
}

/* Pad read: direction (with repeat), buttons pressed this frame, buttons held. */
void fn_1_BC(M749INPUT *thisP, s32 *out)
{
    s32 pad = thisP->padNo;
    u32 dir = HuPadDStkRep[pad];

    out[0] = dir;
    out[1] = HuPadBtnDown[pad];
    out[2] = HuPadBtn[pad];
}

/* COM input ctor: registers the idle (key 2) and move (key 3) handlers, picks the first wait time. */
/* Four floats as one object, for the per-level tables that functions copy to the stack before indexing. */
typedef struct M749F32x4_s {
    f32 v[4];
} M749F32X4;

#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
M749COM *fn_1_120(M749COM *self, M749PLAYER *owner, s32 level)
{

    self->vtbl = (M749INPUTVTBL *)lbl_1_data_F0;
    self->owner = owner;
    self->vtbl = (M749INPUTVTBL *)lbl_1_data_D0;
    self->level = level;
    self->unk20 = 0;
    self->count0 = 1;
    self->unk40 = 0;
    fn_1_1C95C((LISTENER *)&self->events, 0);
    M749_BIND(fn_1_FB4, &self->events, self, lbl_1_data_0, 2);
    M749_BIND(fn_1_FB4, &self->events, self, lbl_1_data_C, 3);
    self->target.x = 0.0f;
    self->target.y = 0.0f;
    self->target.z = 0.0f;
    M749CbSet(self->state, lbl_1_data_18);
    M749F32X4 waitRand = *(const M749F32X4 *)lbl_1_rodata_10; /* per level: random part of the first wait */
    M749F32X4 waitBase = *(const M749F32X4 *)lbl_1_rodata_20; /* per level: fixed part */

    self->wait = waitBase.v[self->level] + fn_1_26D08(waitRand.v[self->level]);
    self->timer = 0.0f;
    self->count = (u8)fn_1_26C5C() + 1;
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

#pragma dont_inline on
/* fn_1_3C4 <- m716DLL:fn_1_654 (100%) */
/* Class with a registry at +0x3C (class table 0x6C). */
BASEOBJ *fn_1_3C4(BASEOBJ *self, s16 del)
{
    if (self != 0) {
        self->vtbl = lbl_1_data_D0;
        fn_1_1C9F0((struct Listener_s *)((u8 *)self + 0x50), -1);
        if (self != 0) {
            self->vtbl = lbl_1_data_F0;
        }
        if (del > 0) {
            fn_1_13F2C(self);
        }
    }
    return self;
}

/* fn_1_43C <- m716DLL:fn_1_6CC (100%) */
/* Runs the delegate stored at +0x30 if one is set. */
void fn_1_43C(register void *thisP, s32 a1)
{
    if (fn_1_13CE4((PTMF *)((u8 *)thisP + 0x44))) {
        asm {
            mr r3, thisP
            lwz r4, a1
            addi r12, thisP, 0x44
            bl __ptmf_scall
            nop
        }
    }
}

#pragma dont_inline reset
/* fn_1_48C <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_48C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_48C(void)
{
}

/* COM state "move": steers toward the target cell centre; on arrival picks the next state. */
void fn_1_490(M749COM *thisP, s32 *out)
{
    M749PLAYER *o = thisP->owner;
    Vec cur;
    Vec d;
    Vec p;
    Vec *pp;
    s32 bits;

    p = o->pos;
    pp = &p;
    cur = *pp;
    bits = 0;

    PSVECSubtract(&thisP->target, &cur, &d);
    if (d.x != 0.0f) {
        if (d.x < 0.0f) {
            bits |= 1;
        } else {
            bits |= 2;
        }
    }
    if (d.z != 0.0f) {
        if (d.z < 0.0f) {
            bits |= 8;
        } else {
            bits |= 4;
        }
    }
    *out = bits;
    if (thisP->target.x != cur.x || thisP->target.z != cur.z) {
        return;
    }
    if (thisP->count % lbl_1_rodata_34[thisP->level] != 0) {
        thisP->unk40 = 0;
        M784_SET_CB(thisP->state, lbl_1_data_24);
    } else {
        M784_SET_CB(thisP->state, lbl_1_data_30);
    }
    thisP->count++;
}

/* COM state "wait": after the wait time passes, rolls a new one and goes to the think state. */
void fn_1_668(M749COM *thisP)
{
    s32 lvl;

    thisP->timer += lbl_1_rodata_68;
    if (!(thisP->timer < thisP->wait)) {
        lvl = thisP->level;
        thisP->wait = lbl_1_rodata_54[lvl] + M749_ABS(fn_1_26D08(lbl_1_rodata_44[lvl]));
        thisP->timer = 0.0f;
        thisP->unk40 = 0;
        M784_SET_CB(thisP->state, lbl_1_data_3C);
    }
}

void fn_1_7AC(M749COM *thisP, s32 *out)
{
    out[2] |= 0x100;
    thisP->unk40++;
    if (thisP->unk40 < 4) {
        M749PLAYER *o = thisP->owner;
        s32 mode = o->mode;
        s32 m2 = mode;

        if (m2 == 1) {
            M784_SET_CB(thisP->state, lbl_1_data_48);
        }
    } else {
        fn_1_C2C(thisP);
        M784_SET_CB(thisP->state, lbl_1_data_54);
        return;
    }
}

void fn_1_898(M749COM *thisP, s32 *volatile out)
{
    s32 i;
    M749ITEM *it;
    M749BOARD *b3;
    s32 cell;
    M749PLAYER *o1;
    M749PLAYER *o2;
    u8 res;
    s32 c;
    M749BOARD *board;
    M749BOARD *b2;
    s32 c1;
    s32 c2;
    s32 p1;
    s32 p2;
    M749ITEM *volatile itv; // MATCH HACK
    volatile s32 cv;        // MATCH HACK
    volatile s32 kind;      // MATCH HACK

    out[2] |= 0x100;
    board = lbl_1_bss_0;
    b2 = board;
    b3 = b2;
    o1 = thisP->owner;
    c1 = o1->cell;
    c2 = c1;
    cell = c2;
    o2 = thisP->owner;
    p1 = o2->playerNo;
    p2 = p1;
    res = fn_1_6D5C(b3, p2, cell);
    if (res == 1) {
        fn_1_C2C(thisP);
        M784_SET_CB(thisP->state, lbl_1_data_70);
    } else {
        for (i = 0; i < 3; i++) {
            itv = b3->items[i];
            it = itv;
            cv = it->cell;
            c = cv;
            if (cell == c) {
                kind = it->kind;
                if (kind == 2) {
                    if (thisP->count0 % lbl_1_data_60[thisP->level] != 0) {
                        M784_SET_CB(thisP->state, lbl_1_data_7C);
                    } else {
                        M784_SET_CB(thisP->state, lbl_1_data_88);
                    }
                    thisP->count0++;
                }
            }
        }
    }
}

void fn_1_A70(M749COM *thisP, s32 *volatile out)
{
    M749PLAYER *o1;
    M749PLAYER *o2;
    M749PLAYER *o3;
    M749BOARD *b3;
    s32 cell;
    u8 res;
    M749BOARD *board;
    M749BOARD *b2;
    s32 c1;
    s32 c2;
    s32 p1;
    s32 p2;
    s32 m1;
    s32 m2;

    out[2] |= 0x100;
    board = lbl_1_bss_0;
    b2 = board;
    b3 = b2;
    o1 = thisP->owner;
    c1 = o1->cell;
    c2 = c1;
    cell = c2;
    o2 = thisP->owner;
    p1 = o2->playerNo;
    p2 = p1;
    res = fn_1_6D5C(b3, p2, cell);
    if (res == 1) {
        fn_1_C2C(thisP);
        M784_SET_CB(thisP->state, lbl_1_data_94);
    } else {
        o3 = thisP->owner;
        m1 = o3->mode;
        m2 = m1;
        if (m2 == 3) {
            M784_SET_CB(thisP->state, lbl_1_data_A0);
        }
    }
}

void fn_1_B94(M749COM *thisP)
{
    M749PLAYER *o = thisP->owner;
    s32 m1 = o->mode;
    s32 m2 = m1;
    M749PLAYER *o2;
    s32 m3;
    s32 m4;

    if (m2 != 2) {
        o2 = thisP->owner;
        m3 = o2->mode;
        m4 = m3;
        if (m4 != 3) {
            fn_1_C2C(thisP);
            M784_SET_CB(thisP->state, lbl_1_data_AC);
        }
    }
}

/* Picks the next target cell: prefers a neighbour cell holding another player, else a random neighbour. */
#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
void fn_1_C2C(M749COM *self)
{
    M749BOARD *board;
    Vec pos;
    Vec tgt;
    s32 cell;
    s32 n;
    s32 pick;
    s32 cand;
    s32 flip;
    u8 found;
    s32 i;
    s32 j;
    s32 k;

    board = M749BoardGet();
    cell = fn_1_6CD8(board, (Vec *)&(const Vec &)(pos = M749PlayerPos(self->owner)));
    n = lbl_1_rodata_70[cell][11];
    pick = -1;
    found = 0;
    cand = 0;
    flip = fn_1_26C5C() & 1;
    for (i = 0; i < n; i++) {
        j = i;
        if (flip != 0) {
            j = n - 1 - i;
        }
        cand = lbl_1_rodata_70[cell][j];
        for (k = 0; k < 4; k++) {
            M749PLAYER *p = M749BoardPlayerAt(board, k);

            if (k != M749PlayerNo(self->owner) && cand != M749PlayerCell(p)) {
                found = 1;
                break;
            }
        }
        if (found == 1) {
            pick = cand;
            break;
        }
    }
    if (pick == -1) {
        pick = lbl_1_rodata_70[cell][M749_ABS((s32)fn_1_26C5C() % n)];
    }
    tgt = M749BoardCell(board, pick);
    M749VecCopy(self->target, tgt);
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

/* fn_1_E44 <- m784DLL:fn_1_7700 (100%) */
/* COM first state: picks the first target cell, then waits. */
void fn_1_E44(M749COM *thisP)
{
    fn_1_C2C(thisP);
    M784_SET_CB(thisP->state, lbl_1_data_B8);
}

#pragma dont_inline off
/* fn_1_EAC <- m725DLL:fn_1_A894 (100%) */
void fn_1_EAC(M725PLAYER *thisP)
{
    M784_SET_CB(((M749COM *)thisP)->state, lbl_1_data_C4);
}

/* fn_1_EF0 <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_EF0(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_E0;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_F0;
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_F5C <- m725DLL:fn_1_233D8 (100%) */
/* Functor base dtor: restores the base vtable. */
void *fn_1_F5C(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_F0;
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_FB4 <- m782DLL:fn_1_89D0 (100%) */
/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_FB4(M782BCAST *b, M784BOUND *bound, s32 key)
{
    M784FUNCTOR *p = fn_1_13E2C(0x14);

    if (p != 0) {
        M784FUNCTOR *f = p;
        M784FUNCTOR *t;

        f->vtbl = &lbl_1_data_110;
        f->vtbl = &lbl_1_data_100;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_1CB30(b, p, key);
}

/* fn_1_1064 <- m725DLL:fn_1_233D8 (100%) */
/* Functor base dtor: restores the base vtable. */
void *fn_1_1064(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_110;
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_10BC <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_10BC(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = &lbl_1_data_100;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_110;
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_1128 <- m782DLL:fn_1_8AEC (100%) */
void fn_1_1128(register M784FUNCTOR *fp, register void *ap)
{
    register M784FUNCTOR *f = fp;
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

/* Burst ctor: 32 particles fly outward in the XZ plane around pos, then fade out (fn_1_14AC). */
M749BURST *fn_1_1174(M749BURST *thisP, ANIMDATA *anim, Vec *pos)
{
    HU3D_PARTICLE *p;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *end;

    fn_1_1D62C(&thisP->base, 5);
    thisP->base.vtbl = lbl_1_data_190;
    fn_1_25428(&thisP->part, fn_1_14AC, anim, 0x20);
    fn_1_21E58((M784MODELREC *)&thisP->part, pos);
    fn_1_22104((M784MODELREC *)&thisP->part, 1);
    fn_1_220CC((M784MODELREC *)&thisP->part, 2);
    fn_1_25684(&thisP->part, 0.0f);
    fn_1_256C8(&thisP->part, 0.0f);
    {
        s16 mdl = (s16)(s32)thisP->part.model;

        Hu3DParticleBlendModeSet(mdl, 0);
    }
    p = fn_1_2553C(&thisP->part);
    d = p->data;
    end = &p->data[p->maxCnt];
    while (d != end) {
        f32 ang = fn_1_26D40(-3.1415927f, 3.1415927f);

        d->vel.x = 7.0 * cos(ang);
        d->vel.y = 0.33333334f;
        d->vel.z = 7.0 * sin(ang);
        d->pos.x = 3.0f * d->vel.x;
        d->pos.y = 100.0f * fn_1_26D40(0.0f, 0.5f);
        d->pos.z = 2.5f * d->vel.z;
        d->color.r = lbl_1_rodata_280.r;
        d->color.g = lbl_1_rodata_280.g;
        d->color.b = lbl_1_rodata_280.b;
        d->color.a = lbl_1_rodata_280.a;
        d->time = 0;
        d->parManId = (fn_1_26C5C() & 3) + 2;
        d->scale = 75.0f;
        d++;
    }
    p->dataCnt = 1;
    return thisP;
}

M749BURST *fn_1_13C4(M749BURST *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_190;
        fn_1_254C4(&thisP->part, -1);
        fn_1_1D708(thisP, 0);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* Per frame: when every particle is gone the object deletes itself. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1434 {
/* C++ view of M749BURST: the object deletes itself through its virtual dtor. */
class Burst {
public:
    /* 0x00 */ LNODE node;
    virtual ~Burst();
    /* 0x0C */ s32 type;
    /* 0x10 */ M741PARTICLE part;
};
extern "C" void fn_1_1434(Burst *self)
{
    HU3D_PARTICLE *p = (HU3D_PARTICLE *)fn_1_2553C(&self->part);

    if (p->dataCnt == 0) {
        delete self;
    }
}
class __done;
}
}
#pragma cplusplus reset

/* Burst particle hook: moves each particle, fades alpha in (+8 up to 0x80) then out. */
void fn_1_14AC(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *end = &p->data[p->maxCnt];
    s32 live = 0;
    HU3D_PARTICLE_DATA *d;

    for (d = p->data; d != end; d++) {
        s32 a;

        if (d->time >= 2) {
            continue;
        }
        PSVECAdd(&d->vel, &d->pos, &d->pos);
        d->vel.x *= 0.9f;
        d->vel.z *= 0.9f;
        d->scale += 1.0 / 6.0;
        a = d->color.a;
        if (d->time == 0) {
            a += 8;
            if (a > 0x80) {
                a = 0x80;
                d->time++;
            }
        } else if (d->time == 1) {
            a -= d->parManId;
            if (a < 0) {
                a = 0;
                d->scale = 0.0f;
                d->time++;
            }
        }
        d->color.a = a;
        live++;
    }
    p->dataCnt = live;
}

#pragma dont_inline reset
/* fn_1_15EC <- m713dll:fn_1_EC80 (100%) */
void fn_1_15EC(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    M749SMOKE *self = p->work;

    fn_1_1978(self, mtx);
}

#pragma cplusplus on
M749Smoke_s::M749Smoke_s(Vec *pos, u32 camMask)
{
    s32 id;
    M749ASSETS *a;

    this->active = 0;
    this->started = 0;
    a = M749AssetsGet();
    this->anim = M749AssetsAnim(a, 1);
    id = Hu3DParticleCreate(this->anim, 0x40);
    this->part = (HU3D_PARTICLE *)Hu3DData[(s16)id].hookData; /* the id is a model id (s16) */
    this->part->work = this;
    Hu3DParticleHookSet(id, (HU3D_PARTICLE_HOOK)fn_1_15EC);
    Hu3DParticleColSet(id, 255, 255, 255);
    Hu3DParticleTPLvlSet(id, 0.0f);
    Hu3DParticleBlendModeSet(id, 1);
    Hu3DParticleHookSet(id, (HU3D_PARTICLE_HOOK)fn_1_15EC);
    Hu3DModelLayerSet(id, 2);
    Hu3DModelCameraSet(id, camMask);
    Hu3DModelPosSet(id, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(id, 0.0f, 0.0f, 0.0f);
    M749VecCopy(this->pos, *pos);
    M749VecSet(this->vel, 0.0f, 0.0f, 0.0f);
    this->model = id;
}
#pragma cplusplus reset

M749SMOKE *fn_1_17F8(M749SMOKE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->part->work = 0;
        Hu3DModelKill(thisP->model);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* Respawns one puff particle around the emitter position. */
void fn_1_1858(M749SMOKE *thisP, HU3D_PARTICLE_DATA *d)
{
    u32 c;

    d->time = 0;
    d->parManId = (fn_1_26C5C() & 15) + 4;
    d->pos.x = thisP->pos.x + fn_1_26D08(50.0f);
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z + fn_1_26D08(50.0f);
    d->scale = 100.0f * (0.2f + fn_1_26D08(0.2f));
    d->zRot = 0.017453292f * fn_1_26D08(360.0f);
    c = fn_1_26C5C();
    d->color.r = c;
    d->color.g = (c >> 8) & 0xFF;
    d->color.b = (c >> 16) & 0xFF;
    d->color.a = 0;
}

/* Per frame: respawns dead puffs while running, fades the others, hides the model once everything is gone. */
void fn_1_1978(M749SMOKE *thisP, Mtx mtx)
{
    HU3D_MODEL *m;
    HU3D_PARTICLE *part;
    HU3D_PARTICLE_DATA *d;
    u8 allDead;
    s32 i;

    if (thisP->active != 0) {
        m = &Hu3DData[thisP->model];
        part = thisP->part;
        allDead = 1;
        for (i = 0, d = part->data; i < part->maxCnt; i++, d++) {
            if (d->time == 0xFF) {
                if (thisP->started != 0) {
                    continue;
                }
                fn_1_1858(thisP, d);
            }
            if (d->time == 0) {
                d->color.a = d->color.a + d->parManId;
                if (d->color.a > 0xDC) {
                    d->color.a = 0xFF;
                    d->time++;
                }
            } else {
                d->color.a = d->color.a - d->parManId;
                if (d->color.a < 0x14) {
                    d->color.a = 0;
                    d->time = 0xFF;
                }
            }
            d->zRot += 0.017453292f;
            d->pos.y = d->pos.y - 1.6666666666666667;
            allDead = 0;
        }
        if (allDead == 1) {
            thisP->started = 1;
            Hu3DModelAttrSet(thisP->model, 1);
        }
    }
}

/* Starts the puffs at pos. */
void fn_1_1BC0(M749SMOKE *thisP, Vec *pos)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->active = 1;
    thisP->started = 0;
    Hu3DModelAttrReset(thisP->model, 1);
}

#pragma dont_inline on
/* fn_1_1C28 <- m725DLL:fn_1_1E8F4 (100%) */
/* fn_1_1C28 <- m783DLL:fn_1_17098 (100%) */
void fn_1_1C28(Vec *dst, Vec *src)
{
    ((Vec *)((u8 *)dst + 0x18))->x = src->x;
    ((Vec *)((u8 *)dst + 0x18))->y = src->y;
    ((Vec *)((u8 *)dst + 0x18))->z = src->z;
}

#pragma dont_inline off
/* Restarts the puffs at pos: every particle respawns. */
void fn_1_1C44(M749SMOKE *thisP, Vec *pos)
{
    HU3D_PARTICLE *part = thisP->part;
    HU3D_PARTICLE_DATA *d = part->data;
    s32 i;

    thisP->active = 1;
    thisP->started = 0;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    for (i = 0; i < part->maxCnt; i++, d++) {
        fn_1_1858(thisP, d);
    }
}
#pragma dont_inline reset

#pragma dont_inline reset
/* fn_1_1DA8 <- m725DLL:fn_1_F14 (100%) */
/* Marks the object for deletion on the next update. */
void fn_1_1DA8(M725SHOT *thisP)
{
    ((u8 *)thisP)[0x25] = 1;
}

/* Orb ctor: loads the model at pos, spawns the smoke trail and starts in the first (approach) state. */
#pragma cplusplus on
M749ORB *fn_1_1DB4(M749ORB *self, s32 dataNum, Vec *pos)
{
    fn_1_1D62C(&self->base, 6);
    fn_1_2188C(&self->model, dataNum);
    self->base.vtbl = lbl_1_data_180;
    self->pos = *pos;
    self->shrunk = 0;
    self->scale = 1.0f;
    self->tgtB.x = 0.0f;
    self->tgtB.y = 0.0f;
    self->tgtB.z = 0.0f;
    self->smoke = new M749SMOKE(&self->pos, 1);
    fn_1_220CC(&self->model, 7);
    fn_1_22104(&self->model, 1);
    fn_1_21D38(&self->model, 1);
    fn_1_22790(&self->model);
    self->rot.x = -90.0f;
    self->rot.y = 0.0f;
    self->rot.z = 0.0f;
    fn_1_21E58(&self->model, &self->pos);
    fn_1_21EE8(&self->model, &self->rot);
    self->tgtA.x = 0.0f;
    self->tgtA.y = 500.0f;
    self->tgtA.z = 400.0f;
    M749CbSet(self->state, lbl_1_data_124);
    return self;
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_2138 <- m725DLL:fn_1_12C (100%) */
/* fn_1_2138 <- m784DLL:fn_1_14644 (100%) */
M784MODELREC *fn_1_2138(M784MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_21CF0((M784MODELREC *)r, -1);
        }
        if (del > 0) {
            fn_1_13F2C(r);
        }
    }
    return r;
}

M749ORB *fn_1_2198(M749ORB *thisP, s16 del)
{
    if (thisP != 0) {
        M749SMOKE *smoke;

        thisP->base.vtbl = lbl_1_data_180;
        smoke = thisP->smoke;
        if (smoke != 0) {
            smoke->part->work = 0;
            Hu3DModelKill(smoke->model);
            fn_1_13F2C(smoke);
        }
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_21CF0(&thisP->model, -1);
            }
        }
        fn_1_1D708(thisP, 0);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_2250 <- m716DLL:fn_1_ABC0 (100%) */
/* Runs the window delegate stored at +0x50 if one is set. */
void fn_1_2250(register void *thisP)
{
    if (fn_1_13CE4((PTMF *)((u8 *)thisP + 0x50))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x50
            bl __ptmf_scall
            nop
        }
    }
}

#pragma dont_inline reset
/* fn_1_2298 <- m725DLL:fn_1_F14 (100%) */
/* Marks the object for deletion on the next update. */
void fn_1_2298(M725SHOT *thisP)
{
    *(u8 *)((u8 *)thisP + 0x48) = 1;
}

/* State 1: eases toward tgtA while spinning; close enough (< 50) -> next state. */
#pragma dont_inline off
void fn_1_22A4(M749ORB *thisP)
{
    Vec d;
    f32 dist2;
    f32 dist;

    thisP->pos.x = thisP->pos.x + 0.1f * (thisP->tgtA.x - thisP->pos.x);
    thisP->pos.y = thisP->pos.y + 0.1f * (thisP->tgtA.y - thisP->pos.y);
    thisP->pos.z = thisP->pos.z + 0.1f * (thisP->tgtA.z - thisP->pos.z);
    thisP->rot.y += 6.0;
    PSVECSubtract(&thisP->tgtA, &thisP->pos, &d);
    dist = PSVECMag(&d);
    dist2 = dist;
    fn_1_21E58(&thisP->model, &thisP->pos);
    fn_1_21EE8(&thisP->model, &thisP->rot);
    fn_1_1BC0(thisP->smoke, &thisP->pos);
    if (dist2 > 50.0f) {
        return;
    }
    M784_SET_CB(thisP->state, lbl_1_data_130);
}
#pragma dont_inline reset

/* State 2: eases toward tgtB; on arrival snaps there, tilts, stops the smoke and goes to the shrink state. */
#pragma dont_inline off
void fn_1_2444(M749ORB *thisP)
{
    Vec d;
    f32 dist2;
    f32 dist;
    u8 arrived;

    thisP->pos.x = thisP->pos.x + 0.1f * (thisP->tgtB.x - thisP->pos.x);
    thisP->pos.y = thisP->pos.y + 0.1f * (thisP->tgtB.y - thisP->pos.y);
    thisP->pos.z = thisP->pos.z + 0.1f * (thisP->tgtB.z - thisP->pos.z);
    thisP->rot.y += 6.0;
    PSVECSubtract(&thisP->tgtB, &thisP->pos, &d);
    dist = PSVECMag(&d);
    dist2 = dist;
    arrived = 0;
    if (dist2 < 10.0f) {
        thisP->pos.x = thisP->tgtB.x;
        thisP->pos.y = thisP->tgtB.y;
        thisP->pos.z = thisP->tgtB.z;
        thisP->rot.x = -45.0f;
        thisP->rot.y = 0.0f;
        arrived = 1;
    }
    fn_1_21E58(&thisP->model, &thisP->pos);
    fn_1_21EE8(&thisP->model, &thisP->rot);
    fn_1_1BC0(thisP->smoke, &thisP->pos);
    if (arrived != 0) {
        M749SMOKE *smoke = thisP->smoke;

        smoke->started = 1;
        thisP->scale = 1.0f;
        M784_SET_CB(thisP->state, lbl_1_data_13C);
    }
}
#pragma dont_inline reset

/* State 3: shrinks (scale decays by 1/12 per frame), hides the model when tiny, then goes idle. */
void fn_1_265C(M749ORB *thisP)
{
    thisP->scale = thisP->scale + -thisP->scale / 12.0f;
    if (thisP->scale < 0.3f) {
        thisP->shrunk = 1;
    }
    if (thisP->scale < 0.1f) {
        thisP->scale = 0.0f;
        fn_1_21D38(&thisP->model, 1);
        M784_SET_CB(thisP->state, lbl_1_data_148);
    }
    fn_1_2204C(&thisP->model, thisP->scale);
}

/* Restarts the orb: back at start, aiming at tgt, full size, smoke respawned. */
#pragma dont_inline off
void fn_1_2740(M749ORB *thisP, Vec *start, Vec *tgt)
{
    thisP->pos.x = start->x;
    thisP->pos.y = start->y;
    thisP->pos.z = start->z;
    thisP->tgtB.x = tgt->x;
    thisP->tgtB.y = tgt->y;
    thisP->tgtB.z = tgt->z;
    thisP->rot.x = -90.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    fn_1_21D70(&thisP->model, 1);
    fn_1_21E58(&thisP->model, &thisP->pos);
    fn_1_21EE8(&thisP->model, &thisP->rot);
    fn_1_1C44(thisP->smoke, &thisP->pos);
    thisP->shrunk = 0;
    thisP->scale = 1.0f;
    fn_1_2204C(&thisP->model, thisP->scale);
    M784_SET_CB(thisP->state, lbl_1_data_154);
}
#pragma dont_inline reset

/* Respawns one sparkle: random life, outward velocity in the XZ plane, random size and spin. */
void fn_1_2990(M749BURST *thisP, HU3D_PARTICLE_DATA *d)
{
    f32 ang;

    d->time = 0;
    d->parManId = (fn_1_26C5C() & 15) + 7;
    ang = fn_1_26D40(-3.1415927f, 3.1415927f);
    d->vel.x = 0.016666666666666666 * (100.0 * (3.0 * cos(ang)));
    d->vel.y = 0.016666666666666666 * (100.0f * (0.5f + fn_1_26D08(2.0f)));
    d->vel.z = 0.016666666666666666 * (100.0 * (3.0 * sin(ang)));
    d->pos.x = 4.0f * d->vel.x;
    d->pos.y = 100.0f * fn_1_26D08(0.5f);
    d->pos.z = 4.0f * d->vel.z;
    d->scale = 100.0f * (0.5f + fn_1_26D08(0.5f));
    d->zRot = 0.017453292f * fn_1_26D08(360.0f);
    d->color.a = 0;
}

/* Sparkle burst ctor: 32 yellow particles, hidden until fn_1_2EE4 starts them. */
#pragma dont_inline off
M749BURST *fn_1_2B80(M749BURST *thisP, ANIMDATA *anim)
{
    Vec v;
    HU3D_PARTICLE *p;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *end;

    fn_1_1D62C(&thisP->base, 5);
    thisP->base.vtbl = lbl_1_data_170;
    fn_1_25428(&thisP->part, fn_1_3138, anim, 0x20);
    {
        s16 mdl = (s16)thisP->part.model;

        Hu3DParticleColSet(mdl, 0xF0, 0xDC, 0x64);
    }
    {
        s16 mdl = (s16)thisP->part.model;

        Hu3DParticleBlendModeSet(mdl, 0);
    }
    fn_1_220CC((M784MODELREC *)&thisP->part, 3);
    fn_1_22104((M784MODELREC *)&thisP->part, 1);
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    fn_1_21E58((M784MODELREC *)&thisP->part, &v);
    p = fn_1_2553C(&thisP->part);
    d = p->data;
    end = p->data + p->maxCnt;
    for (; d != end; d++) {
        fn_1_2990(thisP, d);
    }
    fn_1_21D38((M784MODELREC *)&thisP->part, 1);
    return thisP;
}
#pragma dont_inline reset

M749BURST *fn_1_2E70(M749BURST *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_170;
        fn_1_254C4(&thisP->part, -1);
        fn_1_1D708(thisP, 0);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_2EE0 <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_2EE0 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_2EE0(void)
{
}

/* Starts the sparkles at pos. */
#pragma dont_inline off
void fn_1_2EE4(M749BURST *thisP, Vec *pos)
{
    HU3D_PARTICLE *p;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *end;

    fn_1_21D70((M784MODELREC *)&thisP->part, 1);
    fn_1_21E58((M784MODELREC *)&thisP->part, pos);
    p = fn_1_2553C(&thisP->part);
    d = p->data;
    end = p->data + p->maxCnt;
    for (; d != end; d++) {
        fn_1_2990(thisP, d);
    }
}
#pragma dont_inline reset

/* Sparkle hook: alpha rises by the life value then drops by 8; sparkles fall with the frame step and drift. */
void fn_1_3138(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *end;
    s32 a;
    f32 vy;

    d = p->data;
    end = p->data + p->maxCnt;
    for (; d != end; d++) {
        if (d->time != 2) {
            a = d->color.a;
            if (d->time == 0) {
                a += d->parManId;
                if (a > 0xFF) {
                    a = 0xFF;
                    d->time++;
                }
            } else if (d->time == 1) {
                a -= 8;
                if (a < 0) {
                    a = 0;
                    d->time++;
                }
            }
            d->color.a = a;
            d->scale += 0.16666666666666666;
            vy = d->vel.y;
            d->vel.y = d->vel.y + 0.5f * -lbl_1_bss_10;
            vy = 0.5f * (vy + d->vel.y);
            d->pos.y = d->pos.y + vy;
            d->vel.x *= 0.9f;
            d->vel.z *= 0.9f;
            d->pos.x = d->pos.x + d->vel.x;
            d->pos.z = d->pos.z + d->vel.z;
        }
    }
}

/* fn_1_32C0 <- m713dll:fn_1_EC80 (100%) */
void fn_1_32C0(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    M749DUST *self = p->work;

    fn_1_3B44(self, mtx);
}

/* Spawns one dust particle at center, offset sideways (alternating by idx) from dir. */
#pragma cplusplus on
void fn_1_3304(M749DUST *self, s32 idx, HU3D_PARTICLE_DATA *d, Vec *center, Vec *dir)
{
    Vec n;
    Vec side;

    d->time = 0;
    d->scale = 50.0f + 100.0f * fn_1_26D08(0.2f);
    M749VecCopy(d->vel, *dir);
    PSVECScale(&d->vel, &d->vel, 0.2f);
    PSVECNormalize(dir, &n);
    side.x = 100.0f * (0.2f * n.z);
    side.z = 100.0f * (0.2f * -n.x);
    side.y = 0.0f;
    if ((idx & 1) != 0) {
        PSVECScale(&side, &side, -1.0f);
    }
    M749VecSetD(d->pos, side.x + center->x, 0.5f * d->scale, side.z + center->z);
    d->zRot = 0.017453292f * fn_1_26D08(360.0f);
    d->color.a = 0;
}
#pragma cplusplus reset

/* Dust ctor: 16 hidden particles (time -1) that fn_1_38F0 respawns one at a time. */
#pragma dont_inline off
M749DUST *fn_1_34EC(M749DUST *thisP, ANIMDATA *anim)
{
    s32 id;
    HU3D_PARTICLE *p;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *end;
    s32 i;
    Vec dir;

    fn_1_1D62C(&thisP->base, 5);
    thisP->base.vtbl = lbl_1_data_160;
    thisP->anim = anim;
    thisP->timer = 0;
    thisP->center.x = 0.0f;
    thisP->center.y = 0.0f;
    thisP->center.z = 0.0f;
    id = Hu3DParticleCreate(thisP->anim, 0x10);
    thisP->part = Hu3DData[(s16)id].hookData; /* the id is a model id (s16) */
    thisP->part->work = thisP;
    Hu3DParticleHookSet(id, (HU3D_PARTICLE_HOOK)fn_1_32C0);
    Hu3DParticleColSet(id, 250, 230, 200);
    Hu3DParticleBlendModeSet(id, 0);
    Hu3DModelLayerSet(id, 3);
    Hu3DModelCameraSet(id, 1);
    Hu3DModelPosSet(id, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(id, 0.0f, 0.0f, 0.0f);
    thisP->model = id;
    p = thisP->part;
    d = p->data;
    end = p->data + p->maxCnt;
    for (i = 0; d != end; d++, i++) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        fn_1_3304(thisP, i, d, &thisP->center, &dir);
        d->scale = 0.0f;
        d->time = -1;
    }
    return thisP;
}
#pragma dont_inline reset

/* fn_1_3874 <- m784DLL:fn_1_27AC (100%) */
M784PARTICLE *fn_1_3874(M784PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_160;
        ((HU3D_PARTICLE *)*(void **)((u8 *)thisP + 0x24))->work = NULL;
        Hu3DModelKill(*(s16 *)((u8 *)thisP + 0x1C));
        fn_1_1D708(thisP, 0);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_38EC <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_38EC <- m784DLL:ThreadBaseNop (100%) */
void fn_1_38EC(void)
{
}

/* Every 8th call respawns one hidden dust particle beside center, away from dir. */
#pragma dont_inline off
#pragma cplusplus on
void fn_1_38F0(M749DUST *self, Vec *center, Vec *dir)
{
    HU3D_PARTICLE *p;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *end;
    s32 i;

    if (self->timer < 7) {
        self->timer++;
        return;
    }
    self->timer = 0;
    M749VecCopy(self->center, *center);
    p = self->part;
    d = p->data;
    end = p->data + p->maxCnt;
    for (i = 0; d != end; d++, i++) {
        if (d->time == -1) {
            fn_1_3304(self, i, d, center, dir);
            break;
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Smoke puff hook (called with the emitter): fades the puffs in (+0x20) and out (-6), growing and drifting them. */
void fn_1_3B44(M749DUST *thisP, Mtx mtx)
{
    HU3D_PARTICLE *p = thisP->part;
    HU3D_PARTICLE_DATA *d = p->data;
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;
    s32 a;

    for (; d != end; d++) {
        if (d->time != -1) {
            a = d->color.a;
            if (d->time == 0) {
                a += 0x20;
                if (a > 0xFF) {
                    a = 0xFF;
                    d->time++;
                }
            } else {
                a -= 6;
                if (a < 0) {
                    a = 0xFF;
                    d->scale = 0.0f;
                    d->time = -1;
                }
            }
            d->color.a = a;
            d->scale += 0.5000000317891439;
            d->pos.x = d->pos.x + d->vel.x;
            d->pos.y = 0.5f * d->scale;
            d->pos.z = d->pos.z + d->vel.z;
        }
    }
}

/* Static init: gravity per frame squared. */
void fn_1_3C58(void)
{
    lbl_1_bss_10 = 0.016666666666666666 * (0.016666666666666666 * lbl_1_data_120);
}

/* fn_1_3C98 <- m784DLL:fn_1_4594 (100%) */
/* Sprite load (+lock). */
ANIMDATA *fn_1_3C98(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

/* Resource holder ctor: loads the three sprite animations (7F000A-7F000C) and rolls the first blink wait. */
#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
M749ASSETS *fn_1_3CE4(M749ASSETS *self)
{
    M784INTVEC *v1;
    M784INTVEC *v2;

    lbl_1_bss_14 = self;
    fn_1_1D62C(&self->base, 0);
    fn_1_180F8(self->sub10);
    self->base.vtbl = lbl_1_data_1C8;
    *(void **)self->sub10 = lbl_1_data_1C8 + 4;
    v1 = M749IntVecPtr(&self->anims);
    v1->unk0 = 0;
    v1->count = 0;
    v1->data = 0;
    v2 = M749IntVecPtr(&self->list2);
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = 0;
    M749AnimPush(self->anims, fn_1_3C98(0x7F000A));
    M749AnimPush(self->anims, fn_1_3C98(0x7F000B));
    M749AnimPush(self->anims, fn_1_3C98(0x7F000C));
    fn_1_18200(self->sub10, 0);
    fn_1_18200(self->sub10, 2);
    self->wait = 3.0f + fn_1_26D08(3.0f);
    self->timer = 0.0f;
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

/* fn_1_3EFC <- m725DLL:fn_1_2CFA8 (100%) */
/* fn_1_3EFC <- m781DLL:fn_1_24E00 (100%) */
M784INTVEC *fn_1_3EFC(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13F2C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_3F90 <- m725DLL:fn_1_2D06C (100%) */
/* fn_1_3F90 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_3F90(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13F2C(d);
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_401C <- m725DLL:fn_1_2CFA8 (100%) */
/* fn_1_401C <- m781DLL:fn_1_24E00 (100%) */
M784INTVEC *fn_1_401C(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13F2C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_40B0 <- m725DLL:fn_1_2D06C (100%) */
/* fn_1_40B0 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_40B0(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13F2C(d);
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* Resource holder dtor: kills every loaded animation and frees the vectors. */
#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
M749ASSETS *fn_1_413C(M749ASSETS *self, s16 del)
{
    if (self != 0) {
        self->base.vtbl = lbl_1_data_1C8;
        *(void **)self->sub10 = lbl_1_data_1C8 + 4;
        M749AnimForEach(M749AnimBegin(self->anims), M749AnimEnd(self->anims), M749AnimFn(HuSprAnimKill));
        fn_1_50A8((M784VEC *)&self->list2);
        if (&self->list2 != 0) {
            if (&self->list2 != 0) {
                if (&self->list2 != 0) {
                    if (M749VecBuf(*(M784VEC *)&self->list2) != 0) {
                        M749VecFree(*(M784VEC *)&self->list2);
                    }
                }
            }
        }
        if (&self->anims != 0) {
            if (&self->anims != 0) {
                if (&self->anims != 0) {
                    if (M749VecBuf(*(M784VEC *)&self->anims) != 0) {
                        M749VecFree(*(M784VEC *)&self->anims);
                    }
                }
            }
        }
        fn_1_18114(self->sub10, 0);
        fn_1_1D708(self, 0);
        if (self != 0) {
            lbl_1_bss_14 = 0;
        }
        if (del > 0) {
            fn_1_13F2C(self);
        }
    }
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

/* Stage setup: background, the two stage models (the second one blinks), and the shadow light. */
#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
void fn_1_42E4(M749ASSETS *self)
{
    M784MODELREC *stage;
    M784MODELREC *blink;
    M784MODELREC *stage2;
    M784MODELREC *blink2;

    Hu3DBGColorSet(0, 0, 0);
    stage = (M784MODELREC *)fn_1_13E2C(2);
    if (stage != 0) {
        stage = fn_1_2188C(stage, 0x7F0000);
    }
    stage2 = stage;
    blink = (M784MODELREC *)fn_1_13E2C(2);
    if (blink != 0) {
        blink = fn_1_2188C(blink, 0x7F0010);
    }
    blink2 = blink;
    fn_1_221F0((M782MODEL *)stage2, 0);
    fn_1_220CC(stage2, 1);
    fn_1_22104(stage2, 1);
    fn_1_228E8(stage2, lbl_1_data_1A0);
    fn_1_22104(blink2, 1);
    fn_1_220CC(blink2, 1);
    self->blink = blink2;
    M749RecPush(self->list2, stage2);
    M749RecPush(self->list2, blink2);
    Vec light = lbl_1_rodata_340; /* (0, 3000, 1) */
    Vec target = lbl_1_rodata_34C; /* origin */
    Vec dir;
    Vec shadowPos;
    Vec up;
    GXColor col = lbl_1_rodata_358;

    PSVECSubtract(&target, &light, &dir);
    PSVECNormalize(&dir, &dir);
    Hu3DShadowMultiCreate(45.0f, 100.0f, 10000.0f, 1);
    PSVECScale(&dir, &shadowPos, -1500.0f);
    PSVECAdd(&shadowPos, &target, &shadowPos);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    Hu3DShadowMultiPosSet(&shadowPos, &up, &target, 1);
    Hu3DShadowMultiSizeSet(0xE0, 1);
    Hu3DShadowMultiColSet(0, 0, 0x40, 1);
    Hu3DShadowMultiTPLvlSet(0.45f, 1);
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

/* Per frame: when the wait is over, restarts the stage model's animation at a random speed. */
void fn_1_456C(M749ASSETS *thisP)
{
    f32 speed;

    thisP->timer += 0.016666666666666666;
    if (thisP->timer < thisP->wait) {
        return;
    }
    fn_1_22C5C(thisP->blink, 0.0f);
    speed = 0.2f + fn_1_26D08(0.5f);
    fn_1_22F9C(thisP->blink, speed, 1);
    thisP->wait = 2.0f * (1.0f / speed) + fn_1_26D08(1.0f);
    thisP->timer = 0.0f;
}

/* Creates the four player objects at their start cells (0, 1, 4, 9). */
void fn_1_465C(M749ASSETS *thisP)
{
    s32 start[4] = { 0, 1, 4, 9 };
    s32 i;
    void *p;
    Vec **cells;
    Vec *src;
    M749BOARD *board3;
    s32 cell;
    M749BOARD *board;
    M749BOARD *board2;
    Vec *pp;
    Vec pos;

    board = lbl_1_bss_0;
    board2 = board;
    board3 = board2;
    for (i = 0; i < 4; i++) {
        p = fn_1_13E2C(0x9C);
        if (p != 0) {
            cell = start[i];
            cells = &board3->cells;
            src = &(*cells)[cell];
            pos = *src;
            pp = &pos;
            p = fn_1_CF8C(p, i, pp);
        }
    }
}

/* Board setup: three items, the 11 cell markers (two models each) and three goal rings. */
#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
void fn_1_4738(M749ASSETS *self)
{
    s32 i2;
    s32 i1;
    M784MODELREC *m4;
    s32 i3;
    M784MODELREC *m2;
    M749ITEM *item;
    M784MODELREC *m1;
    M784MODELREC *m3;
    M749RINGS *rings;
    M749BOARD *board;
    Vec zero;

    for (i1 = 0; i1 < 3; i1++) {
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        item = (M749ITEM *)fn_1_13E2C(0x98);
        if (item != 0) {
            item = fn_1_9708(item, i1, 0x7F0001, &lbl_1_data_1A4[i1], &zero);
        }
        (void)item; // MATCH HACK
    }
    board = M749BoardGet();
    for (i2 = 0; i2 < 11; i2++) {
        m1 = (M784MODELREC *)fn_1_13E2C(2);
        if (m1 != 0) {
            m1 = fn_1_2188C(m1, 0x7F000D);
        }
        m2 = m1;
        fn_1_21E58(m2, (Vec *)&(const Vec &)M749BoardCell(board, i2));
        fn_1_220CC(m2, 2);
        fn_1_228B8(m2);
        self->ring[i2] = m2;
        m3 = (M784MODELREC *)fn_1_13E2C(2);
        if (m3 != 0) {
            m3 = fn_1_2188C(m3, 0x7F000E);
        }
        m4 = m3;
        fn_1_21E58(m4, (Vec *)&(const Vec &)M749BoardCell(board, i2));
        fn_1_220CC(m4, 2);
        fn_1_21D38(m4, 1);
        fn_1_228B8(m4);
        self->mark[i2] = m4;
    }
    Vec ring[3] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; /* ring centres (x, z) */

    ring[0].x = -600.0f;
    ring[0].z = 200.0f;
    ring[1].x = -200.0f;
    ring[1].z = 800.0f;
    ring[2].x = 200.0f;
    ring[2].z = 800.0f;
    for (i3 = 0; i3 < 3; i3++) {
        rings = (M749RINGS *)fn_1_13E2C(0x38);
        if (rings != 0) {
            rings = fn_1_B908(rings, 3, ring[i3].x, ring[i3].z, 200.0f);
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

/* fn_1_4A48 <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_4A48 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_4A48(void *thisP)
{
}

/* fn_1_4A4C <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_4A4C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_4A4C(void *thisP)
{
}

#pragma dont_inline on
/* fn_1_4A50 <- m782DLL:fn_1_199C (100%) */
/* World vfunc: dispatch by event type. */
void fn_1_4A50(M782WORLD *w, M782EVENT *ev)
{
    switch (ev->type) {
    case 0:
        fn_1_4AC8((struct M749Assets_s *)w, ev);
        break;
    case 1:
        break;
    case 2:
        fn_1_4B80((struct M749Assets_s *)w, ev);
        break;
    }
}

/* Event 4 (round over): hides the 11 rings and shows the 11 markers scaled flat. */
void fn_1_4AC8(M749ASSETS *thisP, M782EVENT *ev)
{
    Vec scale;
    s32 i;

    if (ev->unk4 == 4) {
        for (i = 0; i < 11; i++) {
            fn_1_21D38(thisP->ring[i], 1);
            scale = lbl_1_rodata_3D0;
            fn_1_22004(thisP->mark[i], &scale);
            fn_1_21D70(thisP->mark[i], 1);
        }
    }
}

/* Event 0: spawns a burst effect at the event position. */
/* MATCH HACK */
void fn_1_4B80(M749ASSETS *volatile thisP, M782EVENT *ev)
{
    void *burst;
    s32 **pd;
    ANIMDATA **first;
    s32 *id;
    ANIMDATA **begin;

    switch (ev->unk4) {
    case 0:
        id = ev->id;
        burst = fn_1_13E2C(0x1C);
        if (burst != 0) {
            pd = &thisP->anims.data;
            begin = (ANIMDATA **)*pd;
            first = begin;
            burst = fn_1_1174(burst, *first, (Vec *)id);
        }
        break;
    }
}

#pragma dont_inline off
/* fn_1_4C00 <- m725DLL:fn_1_B634 (100%) */
/* fn_1_4C00 <- m784DLL:fn_1_4B10 (100%) */
M784INTVEC *fn_1_4C00(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_13F2C(d);
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
#pragma dont_inline reset
/* fn_1_4C84 <- m784DLL:VecInsert (68%) */
/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void fn_1_4C84(M784INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M784INTVEC *volatile av;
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
        M784INTVEC *volatile vt = vec;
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
        M784INTVEC *volatile cv = vec;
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
        M784INTVEC *volatile ca = vec;
        M784INTVEC *volatile cb;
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
        M784INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = fn_1_13E2C(cap * 4);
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
        fn_1_13F2C(old);
    }
    vec->count = newCount;
    {
        M784INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

#pragma dont_inline off
/* fn_1_503C <- m725DLL:fn_1_2FF08 (100%) */
/* fn_1_503C <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_503C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_4A50
}


/* fn_1_5044 <- m725DLL:fn_1_2FF08 (100%) */
/* fn_1_5044 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_5044(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_413C
}


#pragma dont_inline on
/* fn_1_504C <- m725DLL:fn_1_31404 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_504C(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_50A8 <- m782DLL:fn_1_1AFC (99%) */
void fn_1_50A8(M784VEC *v)
{
    void **it;
    void **end;

    it = M782Vec_Begin(v);
    end = M782Vec_End(v);
    (void)v; // MATCH HACK

    while (it != end) {
        void *p = *it;

        it++;
        if (p != 0) {
            if (p != 0) {
                fn_1_21CF0(p, -1);
            }
            (void)p; // MATCH HACK
            (void)p;
            fn_1_13F2C(p);
        }
    }
    v->count = 0;
}

/* Game ctor: shell, game thread (0x10000 byte stack), the world object, the timer wrapper, random seed and views. */
#pragma inline_max_size(64) /* keeps the fn_1_3CE4 constructor (now inlinable) out of line */
M749GAME *fn_1_5144(M749GAME *thisP)
{
    M749WORLD *w1;
    void *t;
    M749WORLD *w;
    M749WORLD *w3;
    void *t1;
    M749WORLD *w2;

    fn_1_206A8(&thisP->shell);
    fn_1_28224(thisP->thread, 0x10000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_228;
    *(void **)thisP->thread = lbl_1_data_228 + 6;
    w = fn_1_13E2C(0xCC);
    if (w != 0) {
        w1 = w;
        fn_1_179CC(w1);
        fn_1_1D774((M783REG *)w1->reg);
        fn_1_3CE4(&w1->assets);
        w2 = w1;
        w = w2;
    }
    w3 = w;
    thisP->world = w3;
    t = fn_1_13E2C(4);
    if (t != 0) {
        t = fn_1_288CC(t, 0);
    }
    t1 = t;
    thisP->timer = t1;
    thisP->flag = _CheckFlag(0x30002);
    fn_1_26C2C(OSGetTick());
    fn_1_FE90(1, 0x30, 0x50, 1.2f);
    fn_1_FE60(0x68, 0x7F, 3000.0f, 1.0f);
    return thisP;
}
#pragma inline_max_size(512)

#pragma dont_inline on
M749GAME *fn_1_526C(M749GAME *thisP, s16 del)
{
    if (thisP != 0) {
        M749WORLD *w;

        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_228;
        *(void **)thisP->thread = lbl_1_data_228 + 6;
        if (&thisP->timer != 0) {
            fn_1_28964(thisP->timer, 1);
        }
        if (&thisP->world != 0) {
            w = thisP->world;
            if (w != 0) {
                fn_1_413C(&w->assets, -1);
                fn_1_1D884((M783REG *)w->reg, -1);
                fn_1_17AA0(w, -1);
                fn_1_13F2C(w);
            }
        }
        fn_1_282A0(thisP->thread, 0);
        fn_1_2072C(&thisP->shell, 0);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Game vtable 0xC: creates the camera, the board, the stage, the players and the score display. */
void fn_1_5350(M749GAME *thisP, OMOBJMAN *objMan)
{
    M749ASSETS *a;
    M749ASSETS *a2;
    M749ASSETS *a3;
    void *cam;
    void *board;
    void *ui;

    a = lbl_1_bss_14;
    a2 = a;
    a3 = a2;
    cam = fn_1_13E2C(0xD0);
    if (cam != 0) {
        cam = fn_1_8B40(cam);
    }
    board = fn_1_13E2C(0xA0);
    if (board != 0) {
        board = fn_1_6838(board);
    }
    fn_1_42E4(a3);
    fn_1_4738(a3);
    fn_1_465C(a3);
    fn_1_4A48(a3);
    fn_1_4A4C(a3);
    ui = fn_1_13E2C(0x40);
    if (ui != 0) {
        ui = fn_1_F36C(ui);
    }
}
#pragma dont_inline reset

#pragma dont_inline reset
/* fn_1_5418 <- m784DLL:Game_Update (100%) */
/* Game vtable 0x10: hand control to the game thread until it yields, then run the engine updates. */
void fn_1_5418(M784GAME *game)
{
    fn_1_2834C(game->thread, 0);
    fn_1_17BA4();
    fn_1_1DD38();
}

/* Game thread body: intro, countdown, 30 s play phase, finish, winners, result jingle, then waits for the shell to exit. */
#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
void fn_1_5450(M749GAME *self)
{
    s32 i1;
    s32 i2;
    u8 won;
    s32 i3;
    M749BOARD *board;
    s32 jingle;
    s32 bgm;
    M749SCORES *sc;
    M749SCORES *sc3;
    s32 n;

    fn_1_20FC4();
    fn_1_18518(0, 0, 0.0f);
    for (i1 = 0; (f64)i1 < fn_1_5BDC(3.0); i1++) {
        fn_1_283D0(self->thread, 0);
    }
    bgm = HuAudBGMPlay(0x3B);
    fn_1_20C28();
    fn_1_18518(0, 1, 0.0f);
    while (fn_1_20CE8() == 0) {
        fn_1_283D0(self->thread, 0);
    }
    fn_1_18518(0, 2, 0.0f);
    fn_1_289B8(M749GameTimer(self), fn_1_5BF0(30), 0, 0);
    fn_1_28B60(M749GameTimer(self), 1);
    sc = M749ScoresGet();
    fn_1_F790(sc);
    while (fn_1_57A8(self) == 0) {
        fn_1_283D0(self->thread, 0);
    }
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_28C14(M749GameTimer(self));
    fn_1_18518(0, 3, 0.0f);
    fn_1_20C88();
    for (i2 = 0; i2 < fn_1_5BF0(2); i2++) {
        fn_1_283D0(self->thread, 0);
    }
    while (fn_1_5AF0(self) == 0) {
        fn_1_283D0(self->thread, 0);
    }
    fn_1_57FC(self);
    fn_1_5A38(self);
    if (self->flag == 0) {
        fn_1_21044((M749GameShell *)(M749GameView *)self);
        fn_1_18518(0, 4, 0.0f);
        fn_1_210A4((M749GameShell *)(M749GameView *)self);
        sc3 = M749ScoresGet();
        board = M749BoardGet();
        n = M749BoardWinnerNum(board);
        won = 1;
        if (n == 4) {
            if (fn_1_F8F4(sc3, 0) > 0) {
                won = 1;
            } else {
                won = 0;
            }
        }
        if (won == 1) {
            jingle = 0x68;
        } else {
            jingle = 0x69;
        }
        HuAudJinglePlay(jingle);
        fn_1_18518(0, 5, 0.0f);
        for (i3 = 0; (f64)i3 < fn_1_5BDC(3.5); i3++) {
            fn_1_283D0(self->thread, 0);
        }
    }
    fn_1_2101C();
    while (1) {
        fn_1_283D0(self->thread, -1);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

/* True once the minigame timer has run out. */
u8 fn_1_57A8(M749GAME *thisP)
{
    void *t = thisP->timer;

    if ((u8)fn_1_28CAC(t)) {
        return 1;
    }
    return 0;
}

/* Result: the top scorers win; every player gets a place (0 = best) in GwPlayer mgCoinBonus unless it is a battle minigame. */
void fn_1_57FC(M749GAME *thisP)
{
    s32 i3;
    s32 i5;
    s32 i2;
    s32 i1;
    s32 i4;
    s32 max;
    M749SCORES *sc3;
    s32 rank;
    s32 s1;
    M749BOARD *board2;
    s32 s2;
    s32 id;
    M749SCORES *sc;
    M749SCORES *sc2;
    M749BOARD *board;
    M749BOARD *volatile boardv; // MATCH HACK
    M749PAIR pairs[4];

    max = 0;
    sc = lbl_1_bss_24;
    sc2 = sc;
    sc3 = sc2;
    board = lbl_1_bss_0;
    boardv = board;
    board2 = boardv;
    for (i1 = 0; i1 < 4; i1++) {
        s1 = fn_1_F8F4(sc3, i1);
        if (s1 >= max) {
            max = s1;
        }
    }
    for (i2 = 0; i2 < 4; i2++) {
        s2 = fn_1_F8F4(sc3, i2);
        if (max == s2) {
            fn_1_6B58(board2, i2);
        }
    }
    for (i3 = 0; i3 < 4; i3++) {
        pairs[i3].id = i3;
        pairs[i3].score = fn_1_F8F4(sc3, i3);
    }
    fn_1_5BF8(pairs, pairs + 4, (M749CMP)fn_1_5A18);
    if ((f32)pairs[0].score <= 0.0f) {
        for (i4 = 0; i4 < 4; i4++) {
            if (_CheckFlag(0x10010) == 0) {
                GwPlayer[i4].mgCoinBonus = 3;
            }
        }
    } else {
        rank = 0;
        for (i5 = 0; i5 < 4; i5++) {
            if (i5 > 0 && pairs[i5].score < pairs[i5 - 1].score) {
                rank++;
            }
            id = pairs[i5].id;
            if (_CheckFlag(0x10010) == 0) {
                GwPlayer[id].mgCoinBonus = rank;
            }
        }
    }
}

#pragma dont_inline on
/* fn_1_5A18 <- m725DLL:fn_1_30ED0 (100%) */
/* fn_1_5A18 <- m708DLL:fn_1_249E4 (100%) */
s32 fn_1_5A18(M749PAIR *a, M749PAIR *b)
{
    return a->score > b->score;
}

/* Battle minigames: stores each player's score in GwPlayer mgScore. */
void fn_1_5A38(M749GAME *thisP)
{
    s32 i;
    M749BOARD *board3;
    M749PLAYER *p2;
    M749SCORES *sc3;
    s32 pn;
    s32 s;
    M749SCORES *sc;
    M749SCORES *sc2;
    M749BOARD *board;
    M749BOARD *board2;
    M749PLAYER *p;
    s32 pn0;

    if (thisP->flag != 0) {
        sc = lbl_1_bss_24;
        sc2 = sc;
        sc3 = sc2;
        board = lbl_1_bss_0;
        board2 = board;
        board3 = board2;
        for (i = 0; i < 4; i++) {
            p = board3->players[i];
            p2 = p;
            s = fn_1_F8F4(sc3, i);
            pn0 = p2->playerNo;
            pn = pn0;
            GwPlayer[pn].mgScore = s;
        }
    }
}

#pragma dont_inline reset
/* fn_1_5AEC <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_5AEC <- m784DLL:ThreadBaseNop (100%) */
void fn_1_5AEC(void)
{
}

/* fn_1_5AF0 <- m754dll:fn_1_9B7C (100%) */
u8 fn_1_5AF0(M749GAME *thisP)
{
    return 1;
}

#pragma dont_inline on
/* fn_1_5AF8 <- m782DLL:fn_1_2240 (100%) */
void *fn_1_5AF8(void **p, s16 del)
{
    if (p != 0) {
        fn_1_28964(*p, 1);
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

#pragma dont_inline reset
/* fn_1_5B50 <- m784DLL:fn_1_5EB8 (100%) */
/* Holder pointer wrapper destructor: tears down the game data holder it points to. */
u8 **fn_1_5B50(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_413C((struct M749Assets_s *)((struct M725LifeBox_s *)((M784GAMEDATA *)(holder + 0x34))), -1);
            fn_1_1D884(holder + 4, -1);
            fn_1_17AA0(holder, -1);
            fn_1_13F2C(holder);
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_5BDC <- m725DLL:fn_1_247C (100%) */
/* fn_1_5BDC <- m784DLL:SecToFramesF (100%) */
f64 fn_1_5BDC(f64 sec)
{
    return 60.0 * sec;
}

/* fn_1_5BF0 <- m725DLL:fn_1_23F8 (100%) */
/* fn_1_5BF0 <- m784DLL:SecToFrames (100%) */
s32 fn_1_5BF0(s32 sec)
{
    return sec * 60;
}

/* std::sort for the 8 byte pairs: quicksort with a pseudo random pivot choice, selection sort for 20 or fewer. */
void fn_1_5BF8(M749PAIR *first, M749PAIR *last, M749CMP cmp)
{
    M749PAIR *i;
    M749PAIR *j;
    M749PAIR *pivot;
    s32 n;
    const s32 range = 5;

    while (1) {
        n = last - first;
        if (n <= 1) {
            return;
        }
        if (n <= 20) {
            fn_1_6218(first, last, cmp);
            return;
        }
        if (lbl_1_bss_30 == 0) {
            lbl_1_bss_2C = -4;
            lbl_1_bss_30 = 1;
        }
        i = first + (n / 4 + lbl_1_bss_2C % range);
        if (++lbl_1_bss_2C >= 5) {
            lbl_1_bss_2C = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_2C % range);
        if (++lbl_1_bss_2C >= 5) {
            lbl_1_bss_2C = -4;
        }
        pivot = last - 1;
        fn_1_6078(i, j, pivot, cmp);
        i = first;
        j = pivot;
        while (cmp(i, pivot) != 0) {
            i++;
        }
        do {
            j--;
        } while (i != j && cmp(j, pivot) == 0);
        if (i < j) {
            M749_SWAP(i, j);
            i++;
            while (1) {
                while (cmp(i, pivot) != 0) {
                    i++;
                }
                do {
                    j--;
                } while (cmp(j, pivot) == 0);
                if (i >= j) {
                    break;
                }
                M749_SWAP(i, j);
                i++;
            }
        }
        if (i == first) {
            M749_SWAP(i, pivot);
            i++;
            j = last;
            if (cmp(first, --j) == 0) {
                while (i != last && cmp(first, i) == 0) {
                    i++;
                }
                if (i < j) {
                    M749_SWAP(i, j);
                }
            }
            if (i < j) {
                while (1) {
                    while (cmp(first, i) == 0) {
                        i++;
                    }
                    while (cmp(first, --j) != 0) {
                    }
                    if (i >= j) {
                        break;
                    }
                    M749_SWAP(i, j);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            fn_1_5BF8(first, i, cmp);
            first = i;
        } else {
            fn_1_5BF8(i, last, cmp);
            last = i;
        }
    }
}

/* Orders three elements (a, b, c) with the comparator. */
#pragma cplusplus on
void fn_1_6078(M749PAIR *a, M749PAIR *b, M749PAIR *c, M749CMP cmp)
{
    bool ca = !cmp(c, a);
    bool cb = !cmp(b, c);

    if (ca != 0 && cb != 0) {
        return;
    }
    if (ca == 0 && cb == 0) {
        M749_SWAP(a, b);
        return;
    }
    if (cmp(b, a) != 0) {
        M749_SWAP(a, b);
    }
    if (ca != 0) {
        M749_SWAP(b, c);
    } else {
        M749_SWAP(a, c);
    }
}
#pragma cplusplus reset

/* Selection sort. */
void fn_1_6218(M749PAIR *first, M749PAIR *last, M749CMP cmp)
{
    M749PAIR *j;
    M749PAIR *min;
    M749PAIR *m;
    M749PAIR *end;
    M749PAIR *ret;
    M749PAIR t;

    if (first != last) {
        end = last - 1;
        for (; first < end; first++) {
            j = first;
            m = j;
            if (j != last) {
                for (j++; j != last; j++) {
                    if (cmp(j, m) != 0) {
                        m = j;
                    }
                }
            }
            ret = m;
            min = ret;
            if (min != first) {
                t = *min;
                min->id = first->id;
                min->score = first->score;
                first->id = t.id;
                first->score = t.score;
            }
        }
    }
}

#pragma dont_inline reset
/* fn_1_62F4 <- m781DLL:fn_1_2C38 (100%) */
/* Static initializer: 2 s and 3.5 s as frame counts. */
void fn_1_62F4(void)
{
    lbl_1_bss_18 = 120;
    lbl_1_bss_1C = 210;
    lbl_1_bss_20 = 210;
}

#pragma dont_inline on
/* fn_1_6328 <- m725DLL:fn_1_2498 (100%) */
/* fn_1_6328 <- m784DLL:fn_1_6018 (100%) */
asm void fn_1_6328(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_5450
}

/* fn_1_6330 <- m725DLL:fn_1_2498 (100%) */
/* fn_1_6330 <- m784DLL:fn_1_6018 (100%) */
asm void fn_1_6330(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_526C
}

/* Wall ctor: ten wall segments from the static table. */
#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
M749WALLS *fn_1_6338(M749WALLS *self)
{
    M749WALLS *w; /* the base class part */
    s32 i;

    w = self;
    fn_1_1D62C(&w->base, 1);
    fn_1_1FBC0((struct M784Hook_s *)w->sub10);
    w->base.vtbl = lbl_1_data_37C;
    *(void **)((u8 *)w + 0x14) = lbl_1_data_37C + 4;
    (void)w; // MATCH HACK
    self->base.vtbl = lbl_1_data_358;
    *(void **)((u8 *)self + 0x14) = lbl_1_data_358 + 4;
    M749VecInit(M749VecPtr(&self->segs));
    fn_1_220CC((M784MODELREC *)self->sub10, 2);
    for (i = 0; i < 10; i++) {
        fn_1_7C60(&self->segs, M749SegBack(self->segs), 1, (M749SEG *)&lbl_1_data_258[i]);
    }
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

#pragma dont_inline off
/* fn_1_6430 <- m725DLL:fn_1_2E710 (100%) */
/* fn_1_6430 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_6430(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_8878(p, 0);
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_6490 <- m725DLL:fn_1_2E770 (100%) */
/* fn_1_6490 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_6490(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_8878((struct M784Vec_s *)((M725ICONVEC *)obj), 0);
        if (del > 0) {
            fn_1_13F2C(obj);
        }
    }
    return obj;
}

M749WALLS *fn_1_64E8(M749WALLS *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_358;
        *(void **)((u8 *)thisP + 0x14) = lbl_1_data_358 + 4;
        if (&thisP->segs != 0) {
            if (&thisP->segs != 0) {
                fn_1_8878(&thisP->segs, 0);
            }
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_37C;
            *(void **)((u8 *)thisP + 0x14) = lbl_1_data_37C + 4;
            fn_1_1FC14((struct M784Hook_s *)thisP->sub10, 0);
            fn_1_1D708(thisP, 0);
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_65B0 <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_65B0 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_65B0(void)
{
}

/* Debug draw of the wall segments: red lines, no depth test. */
#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
void fn_1_65B4(M749WALLS *self, Mtx mtx)
{
    s32 n;
    s32 i;
    M749SEG seg;

    GXLoadPosMtxImm(mtx, 0);
    GXSetCullMode((GXCullMode)0);
    GXSetZMode(0, (GXCompare)7, 0);
    GXSetBlendMode((GXBlendMode)1, (GXBlendFactor)4, (GXBlendFactor)5, (GXLogicOp)5);
    GXSetNumChans(1);
    GXSetChanCtrl((GXChannelID)0, 0, (GXColorSrc)1, (GXColorSrc)1, 0, (GXDiffuseFn)0, (GXAttnFn)2);
    GXSetNumTexGens(0);
    GXSetTevColor(GX_TEVREG0, lbl_1_rodata_410);
    GXSetNumTevStages(1);
    GXSetTevOrder((GXTevStageID)0, (GXTexCoordID)0xFF, (GXTexMapID)0xFF, (GXChannelID)0);
    GXSetTevColorIn((GXTevStageID)0, (GXTevColorArg)15, (GXTevColorArg)15, (GXTevColorArg)15, (GXTevColorArg)2);
    GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, 1, (GXTevRegID)0);
    GXSetTevAlphaIn((GXTevStageID)0, (GXTevAlphaArg)7, (GXTevAlphaArg)7, (GXTevAlphaArg)7, (GXTevAlphaArg)6);
    GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0, (GXTevBias)0, (GXTevScale)0, 1, (GXTevRegID)0);
    GXClearVtxDesc();
    GXSetVtxDesc((GXAttr)9, (GXAttrType)1);
    GXSetVtxAttrFmt((GXVtxFmt)0, (GXAttr)9, (GXCompCnt)1, (GXCompType)4, 0);
    n = M749VecCount(self->segs);
    for (i = 0; i < n; i++) {
        seg = M749SegAt(self->segs, i);
        GXBegin((GXPrimitive)0xA8, (GXVtxFmt)0, 2);
        GXPosition3f32(seg.a.x, seg.a.y, seg.a.z);
        GXPosition3f32(seg.b.x, seg.b.y, seg.b.z);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

/* Board ctor: the 11 cell centres, the 10 wall segments, empty pending list. */
M749BOARD *fn_1_6838(M749BOARD *thisP)
{
    M784VEC *v1;
    M784VEC *v2;
    s32 i1;
    s32 i2;
    s32 i3;
    u8 *self;
    Vec **pd1;
    void **pd2;
    M784VEC *v1t;
    M784VEC *v2t;
    Vec *end1;
    M749SEG *end2;
    M749CELLS cells;

    fn_1_1D62C(&thisP->base, 7);
    self = (u8 *)&thisP->winners;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_0 = (M749BOARD *)self;
    thisP->base.vtbl = lbl_1_data_348;
    v1t = (M784VEC *)&thisP->cellU0;
    v1 = v1t;
    v1->unk0 = 0;
    v1->count = 0;
    v1->data = 0;
    v2t = &thisP->segs;
    v2 = v2t;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = 0;
    cells = lbl_1_rodata_414;
    for (i1 = 0; i1 < 11; i1++) {
        pd1 = &thisP->cells;
        end1 = *pd1 + thisP->cellCount;
        fn_1_82C8((M784VEC *)&thisP->cellU0, end1, 1, &cells.v[i1]);
    }
    for (i2 = 0; i2 < 10; i2++) {
        pd2 = &thisP->segs.data;
        end2 = (M749SEG *)*pd2 + thisP->segs.count;
        fn_1_7C60(&thisP->segs, end2, 1, (M749SEG *)&lbl_1_data_258[i2]);
    }
    for (i3 = 0; i3 < 3; i3++) {
        thisP->itemCell[i3] = -1;
    }
    fn_1_6C64(thisP);
    thisP->nWinners = 0;
    return thisP;
}

#pragma dont_inline off
/* fn_1_69D4 <- m725DLL:fn_1_2E710 (100%) */
/* fn_1_69D4 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_69D4(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_8904(p, 0);
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_6A34 <- m725DLL:fn_1_2E770 (100%) */
/* fn_1_6A34 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_6A34(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_8904((struct M784Vec_s *)((M725ICONVEC *)obj), 0);
        if (del > 0) {
            fn_1_13F2C(obj);
        }
    }
    return obj;
}

M749BOARD *fn_1_6A8C(M749BOARD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_348;
        if (&thisP->segs != 0) {
            if (&thisP->segs != 0) {
                fn_1_8878(&thisP->segs, 0);
            }
        }
        if (&thisP->cellU0 != 0) {
            if (&thisP->cellU0 != 0) {
                fn_1_8904((M784VEC *)&thisP->cellU0, 0);
            }
        }
        if (&thisP->winners != 0) {
            lbl_1_bss_0 = 0;
        }
        fn_1_1D708(thisP, 0);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_6B54 <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_6B54 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_6B54(void)
{
}

void fn_1_6B58(M749BOARD *board, s32 id)
{
    board->winners[board->nWinners] = id;
    board->nWinners++;
}

/* True if player id is already in the winner list. */
u8 fn_1_6B78(M749BOARD *board, s32 id)
{
    s32 i;

    for (i = 0; i < board->nWinners; i++) {
        if (board->winners[i] == id) {
            return 1;
        }
    }
    return 0;
}

void fn_1_6BC4(M749BOARD *board, s32 id)
{
    board->pend[board->pendCount] = id;
    board->pendCount++;
}

/* Picks one of the pending target cells with the stored random number (-1 if none). */
s32 fn_1_6BE4(M749BOARD *board)
{
    s32 r;

    if (board->pendCount == 0) {
        return -1;
    }
    if (board->pendRand % board->pendCount < 0) {
        r = -(board->pendRand % board->pendCount);
    } else {
        r = board->pendRand % board->pendCount;
    }
    return board->pend[r];
}

/* Clears the pending target list and rolls a new random number. */
void fn_1_6C64(M749BOARD *board)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        board->pend[i] = -1;
        board->pendCount = 0;
    }
    board->pendRand = fn_1_26C5C();
}

void fn_1_6CC8(M749BOARD *board, s32 idx, M749ITEM *item)
{
    board->items[idx] = item;
}

/* Cell index whose centre is at pos (11 = not found). */
s32 fn_1_6CD8(M749BOARD *board, Vec *pos)
{
    s32 i;

    for (i = 0; i < 11; i++) {
        Vec **pc = &board->cells;
        Vec *cp = *pc + i;
        Vec c = *cp;

        if (c.x == pos->x && c.z == pos->z) {
            break;
        }
    }
    return i;
}

/* True if another active player (mode != 0) stands on cell. */
u8 fn_1_6D5C(M749BOARD *board, s32 playerNo, s32 cell)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != playerNo) {
            M749PLAYER *p = board->players[i];
            s32 mode = p->mode;

            if (mode != 0) {
                s32 c = p->cell;

                if (cell == c) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* True if another player stands on cell. */
u8 fn_1_6DD4(M749BOARD *board, s32 playerNo, s32 cell)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != playerNo) {
            M749PLAYER *p = board->players[i];
            s32 c = p->cell;

            if (cell == c) {
                return 1;
            }
        }
    }
    return 0;
}

/* Position for player idx on its cell: players sharing a cell are lined up side by side. */
Vec fn_1_6E38(M749BOARD *b, s32 idx, Vec *pos)
{
    s32 k;
    s32 n;
    s32 i;
    M749PLAYER *p2;
    M749PLAYER *p1;
    s32 cell;
    s32 c1;
    s32 c2;
    s32 pc;
    f32 base;
    s32 list[4];
    Vec out;

    n = 0;
    p1 = b->players[idx];
    c1 = p1->cell;
    c2 = c1;
    cell = c2;
    out = *pos;
    out.z = 1.0f;
    for (i = 0; i < 4; i++) {
        p2 = b->players[i];
        pc = p2->cell;
        if (cell == pc) {
            list[n] = i;
            n++;
        }
    }
    base = 0.5f * -(32.0f * (f32)(n - 1));
    for (k = 0; k < n; k++) {
        if (idx == list[k]) {
            out.x = out.x + (base + 32.0f * (f32)k);
            out.z = 1.1f + 0.3f * (f32)k;
        }
    }
    return out;
}

/* First cell whose centre is within 1000 of pos (cell centre as the result). */
Vec fn_1_700C(M749BOARD *b, Vec *pos)
{
    s32 i;
    s32 k;
    s32 pick;
    M749PLAYER *pl;
    Vec **pd;
    Vec *cp;
    Vec **pd2;
    Vec *cp2;
    s32 pc;
    f32 best;
    f32 dist2;
    f32 dist;
    Vec p = *pos;
    Vec c;
    Vec d;
    s32 found; // MATCH HACK

    best = 1000.0f;
    found = -1;
    pick = -1;
    for (i = 0; i < 11; i++) {
        pd = &b->cells;
        cp = *pd + i;
        c = *cp;
        for (k = 0; k < 4; k++) {
            pl = b->players[k];
            pc = pl->cell;
            if (i == pc) {
                break;
            }
        }
        PSVECSubtract(pos, &c, &d);
        dist = PSVECMag(&d);
        dist2 = dist;
        if (dist2 > best) {
            continue;
        }
        best = dist2;
        pick = i;
        break;
    }
    pd2 = &b->cells;
    cp2 = *pd2 + pick;
    return *cp2;
}

/* Cell nearest to pos + dir (flag 1: not the current cell and not across the border edges); result keeps pos y. */
Vec fn_1_7168(M749BOARD *b, Vec *pos, Vec *dir, u8 flag)
{
    s32 cur;
    Vec *cp3;
    s32 i1;
    s32 i2;
    s32 pick;
    Vec **pd1;
    Vec *cp1;
    Vec **pd2;
    Vec *cp2;
    Vec **pd3;
    Vec *cp3t;
    f32 best;
    f32 dist2;
    f32 dist;
    Vec res = *pos;
    Vec probe;
    Vec c1;
    Vec c2;
    Vec d;

    best = 1000.0f;
    pick = -1;
    probe = *pos;
    probe.y = 0.0f;
    if (flag == 1) {
        PSVECAdd(&probe, dir, &probe);
    }
    cur = -1;
    for (i1 = 0; i1 < 11; i1++) {
        pd1 = &b->cells;
        cp1 = *pd1 + i1;
        c1 = *cp1;
        if (pos->x == c1.x && pos->z == c1.z) {
            cur = i1;
            break;
        }
    }
    for (i2 = 0; i2 < 11; i2++) {
        pd2 = &b->cells;
        cp2 = *pd2 + i2;
        c2 = *cp2;
        if (flag == 1) {
            if (c2.x == pos->x && c2.z == pos->z) {
                continue;
            }
            if (cur == 0 && dir->z < 0.0f) {
                continue;
            }
            if (cur == 1 && dir->x < 0.0f) {
                continue;
            }
            if (cur == 4 && dir->x > 0.0f) {
                continue;
            }
            if (cur == 8) {
                if (dir->x < 0.0f) {
                    continue;
                }
                if (dir->z > 0.0f) {
                    continue;
                }
            }
            if (cur == 10) {
                if (dir->x > 0.0f) {
                    continue;
                }
                if (dir->z > 0.0f) {
                    continue;
                }
            }
        }
        PSVECSubtract(&probe, &c2, &d);
        dist = PSVECMag(&d);
        dist2 = dist;
        if (dist2 > best) {
            continue;
        }
        best = dist2;
        pick = i2;
    }
    if (pick != -1) {
        pd3 = &b->cells;
        cp3t = *pd3 + pick;
        cp3 = cp3t;
        res.x = cp3->x;
        res.y = cp3->y;
        res.z = cp3->z;
        res.y = pos->y;
    }
    return res;
}

/* Hit check: any player within 90 of pos (at its chest height) gets hit. */
void fn_1_746C(M749BOARD *b, Vec *volatile pos)
{
    s32 i;
    M749PLAYER *p;
    Vec v2;
    Vec d;
    Vec v;
    f32 dist2;
    f32 dist;
    Vec *pv;

    for (i = 0; i < 4; i++) {
        p = b->players[i];
        v = p->pos;
        pv = &v;
        v2 = *pv;
        v2.y = v2.y + (fn_1_2669C((M784CHROBJ *)((u8 *)p + 0x10)) - 20.0f);
        PSVECSubtract(pos, &v2, &d);
        if (d.x != 0.0f || d.z != 0.0f) {
            dist = PSVECMag(&d);
            dist2 = dist;
            if (dist2 >= 90.00001f) {
                continue;
            }
            fn_1_DC58(p);
        }
    }
}

/* Pushes pos out of every cell marker (radius 80); true if it moved. */
u8 fn_1_75B8(M749BOARD *volatile b, Vec *pos)
{
    u8 moved;
    s32 i;
    Vec **pd;
    Vec *cp;
    f32 dist2;
    f32 dist;
    Vec c;
    Vec d;
    Vec e;

    moved = 0;
    for (i = 0; i < 11; i++) {
        pd = &b->cells;
        cp = *pd + i;
        c = *cp;
        PSVECSubtract(pos, &c, &d);
        if (0.0f != d.x || 0.0f != d.z) {
            dist = PSVECMag(&d);
            dist2 = dist;
            if (!(dist2 >= 80.0f)) {
                PSVECScale(&d, &d, (80.0f - dist2) / dist2);
                PSVECScale(&d, &e, 1.0f);
                PSVECAdd(&e, pos, pos);
                moved = 1;
            }
        }
    }
    return moved;
}

/* Pushes the three items apart (radius 100); true if any moved. */
u8 fn_1_7708(M749BOARD *b, s32 idx)
{
    s32 i;
    s32 j;
    M749ITEM *it3;
    M749ITEM *it4;
    u8 moved;
    M749ITEM *it1;
    M749ITEM *it2;
    Vec *pa;
    Vec *pb;
    f32 dist2;
    f32 dist;
    Vec a2;
    Vec bb2;
    Vec d;
    Vec e;
    Vec f;
    Vec a;
    Vec bb;

    moved = 0;
    for (i = 0; i < 3; i++) {
        it1 = b->items[i];
        a = it1->pos;
        pa = &a;
        a2 = *pa;
        for (j = 0; j < 3; j++) {
            if (i != j) {
                it2 = b->items[j];
                bb = it2->pos;
                pb = &bb;
                bb2 = *pb;
                PSVECSubtract(&a2, &bb2, &d);
                if (0.0f != d.x || 0.0f != d.z) {
                    dist = PSVECMag(&d);
                    dist2 = dist;
                    if (!(dist2 >= 100.0f)) {
                        PSVECScale(&d, &d, (100.0f - dist2) / dist2);
                        PSVECScale(&d, &e, 0.5f);
                        PSVECScale(&d, &f, -0.5f);
                        PSVECAdd(&e, &a2, &a2);
                        it3 = b->items[i];
                        it3->pos.x = a2.x;
                        it3->pos.y = a2.y;
                        it3->pos.z = a2.z;
                        PSVECAdd(&f, &bb2, &bb2);
                        it4 = b->items[j];
                        it4->pos.x = bb2.x;
                        it4->pos.y = bb2.y;
                        it4->pos.z = bb2.z;
                        moved = 1;
                    }
                }
            }
        }
    }
    return moved;
}

/* Pushes pos out of the wall segments (capsule radius 20); true if it moved. */
u8 fn_1_7934(M749BOARD *b, Vec *pos)
{
    s32 i;
    u8 hit = 0;
    void **v1;
    M749SEG *seg1;
    void **v2;
    M749SEG *seg2;
    Vec dir;
    Vec p;
    Vec a;
    Vec bv;
    Vec n;
    Vec ap;
    Vec perp;
    Vec proj;
    Vec push;
    f32 dd;
    double t;
    f32 dist;

    for (i = 0; i < 10; i++) {
        p = *pos;
        v1 = &b->segs.data;
        seg1 = (M749SEG *)*v1 + i;
        a = seg1->a;
        v2 = &b->segs.data;
        seg2 = (M749SEG *)*v2 + i;
        bv = seg2->b;
        PSVECSubtract(&bv, &a, &dir);
        PSVECNormalize(&dir, &n);
        PSVECScale(&n, &n, 20.0f);
        PSVECAdd(&bv, &n, &bv);
        PSVECScale(&n, &n, -1.0f);
        PSVECAdd(&a, &n, &a);
        PSVECSubtract(&p, &a, &ap);
        dd = PSVECDotProduct(&dir, &dir);
        t = PSVECDotProduct(&dir, &ap) / dd;
        if (!(t < 0.0) && !(t > 1.0)) {
            PSVECScale(&dir, &proj, t);
            PSVECSubtract(&proj, &ap, &perp);
            dist = PSVECMag(&perp);
            if (!(dist > 20.0f)) {
                PSVECScale(&perp, &perp, (dist - 20.0f) / dist);
                PSVECScale(&perp, &push, 1.0f);
                PSVECAdd(&push, &p, &push);
                pos->x = push.x;
                pos->y = push.y;
                pos->z = push.z;
                hit = 1;
            }
        }
    }
    return hit;
}

/* fn_1_7B84 <- m784DLL:fn_1_1210 (100%) */
/* Base of the marker class: only the vtable pointers and the sub object are torn down. */
M784MARK *fn_1_7B84(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_37C;
        thisP->vtbl14 = lbl_1_data_37C + 4;
        fn_1_1FC14((struct M784Hook_s *)thisP->sub10, 0);
        fn_1_1D708(thisP, 0);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_7C04 <- m725DLL:fn_1_31404 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_7C04(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_0 = NULL;
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* vector<M749SEG>::insert(pos, n, value). */
#pragma dont_inline on
/* vector<M749SEG>::insert(pos, n, value). */
/* MATCH HACK */
void fn_1_7C60(M784VEC *v, M749SEG *pos, u32 n, M749SEG *volatile val)
{
    struct {
        s32 unk0;
        s32 count;
        void *data;
    } tmp;
    M749SEG *volatile pp;
    u32 volatile newCount;
    M749SEG *volatile eb8;
    M749SEG *volatile b1;
    M749SEG *volatile b2;
    M749SEG *volatile b3;
    u32 volatile k;
    M784VEC *volatile owner;
    void *volatile thisp;
    void *volatile n9c;
    void *volatile n98;
    M749SEG *volatile b4;
    M749SEG *volatile b5;
    M749SEG *volatile b6;
    M749SEG *volatile it88;
    M749SEG *volatile it84;
    M749SEG *volatile it80;
    M749SEG *volatile b7c;
    void *volatile d78;
    M749SEG *volatile s;
    void *volatile s74;
    s32 volatile s70;
    M749SEG *volatile dd6c;
    s32 volatile s68;
    M784VEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M784VEC *volatile v54;
    u32 volatile cap50;
    M749SEG **volatile p4c;
    M749SEG *volatile p48;
    M749SEG *volatile a44;
    M749SEG *volatile a40;
    M749SEG *volatile a3c;
    M784VEC *volatile o38;
    M784VEC *volatile v34;
    M784VEC *volatile v30;
    u32 volatile c2c;
    s32 *volatile p28;
    M749SEG **volatile pd24;
    M749SEG *volatile t20;
    M749SEG **volatile pd1c;
    M749SEG *volatile t18;
    M749SEG *volatile a14;
    M749SEG *volatile a10;
    M749SEG *volatile a0c;
    u32 maxn;
    M749SEG *vl;
    M749SEG *src;
    M749SEG *end;
    M749SEG *dst;
    u32 cap;
    M749SEG *p;
    M749SEG *pf;
    s32 after;
    M749SEG *d;
    M749SEG *q;
    M749SEG *q2;

    if (n == 0) {
        return;
    }
    v64 = v;
    m60 = 0xAAAAAAA;
    m5c = m60;
    m58 = m5c;
    maxn = m58;
    if (n > maxn || (u32)v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_39C);
        fn_800F6464();
    }
    v54 = v;
    cap50 = v54->unk0;
    if ((u32)v->count + n <= cap50) {
        p4c = (M749SEG **)&v->data;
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
        n98 = fn_1_13E2C(cap * 0x18);
        if (n98 == 0) {
            fprintf(&__files[2], lbl_1_data_3B9);
            fn_800F6464();
        }
        n9c = n98;
        tmp.data = n9c;
        p28 = &tmp.unk0;
        *p28 = cap;
        dst = tmp.data;
        pd24 = (M749SEG **)&v->data;
        t20 = *pd24;
        src = t20;
        pd1c = (M749SEG **)&v->data;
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
        if ((M784VEC *)&tmp != v) {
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
        fn_1_8990((M784INTVEC *)&tmp);
        if (tmp.data != 0) {
            d78 = tmp.data;
            fn_1_13F2C(d78);
        }
    }
}

#pragma dont_inline off
/* fn_1_82C8 <- m783DLL:fn_1_4470 (54%) */
/* vector<Vec>::insert(pos, n, value). */
#pragma dont_inline on
/* vector<Vec>::insert(pos, n, value). */
/* MATCH HACK */
void fn_1_82C8(M784VEC *v, Vec *pos, u32 n, Vec *volatile val)
{
    struct {
        s32 unk0;
        s32 count;
        void *data;
    } tmp;
    s32 volatile after;
    Vec *volatile pp;
    u32 volatile newCount;
    Vec *volatile eb8;
    Vec *volatile b1;
    Vec *volatile b2;
    Vec *volatile b3;
    u32 volatile k;
    M784VEC *volatile owner;
    void *volatile thisp;
    void *volatile n9c;
    void *volatile n98;
    Vec *volatile b4;
    Vec *volatile b5;
    Vec *volatile b6;
    Vec *volatile it88;
    Vec *volatile it84;
    Vec *volatile it80;
    Vec *volatile b7c;
    void *volatile d78;
    void *volatile s74;
    s32 volatile s70;
    Vec *volatile dd6c;
    s32 volatile s68;
    M784VEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M784VEC *volatile v54;
    u32 volatile cap50;
    Vec **volatile p4c;
    Vec *volatile p48;
    Vec *volatile a44;
    Vec *volatile a40;
    Vec *volatile a3c;
    M784VEC *volatile o38;
    M784VEC *volatile v34;
    M784VEC *volatile v30;
    u32 volatile c2c;
    s32 *volatile p28;
    Vec **volatile pd24;
    Vec *volatile t20;
    Vec **volatile pd1c;
    Vec *volatile t18;
    Vec *volatile a14;
    Vec *volatile a10;
    Vec *volatile a0c;
    Vec *vl;
    Vec *src;
    Vec *end;
    Vec *dst;
    Vec *pf;
    u32 cap;
    Vec *p;
    Vec *d;
    Vec *s;
    Vec *q;
    Vec *q2;
    u32 maxn;

    if (n == 0) {
        return;
    }
    v64 = v;
    m60 = 0x15555555;
    m5c = m60;
    m58 = m5c;
    maxn = m58;
    if (n > maxn || (u32)v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_39C);
        fn_800F6464();
    }
    v54 = v;
    cap50 = v54->unk0;
    if ((u32)v->count + n <= cap50) {
        p4c = (Vec **)&v->data;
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
                it88 = s = it88 - 1;
                it84 = d = it84 - 1;
                d->x = s->x;
                d->y = s->y;
                d->z = s->z;
            }
        }
        k = n;
        pf = pos;
        while (k != 0) {
            pf->x = vl->x;
            pf->y = vl->y;
            pf->z = vl->z;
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
        n98 = fn_1_13E2C(cap * 12);
        if (n98 == 0) {
            fprintf(&__files[2], lbl_1_data_3B9);
            fn_800F6464();
        }
        n9c = n98;
        tmp.data = n9c;
        p28 = &tmp.unk0;
        *p28 = cap;
        dst = tmp.data;
        pd24 = (Vec **)&v->data;
        t20 = *pd24;
        src = t20;
        pd1c = (Vec **)&v->data;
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
        if ((M784VEC *)&tmp != v) {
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
        fn_1_89EC((M784INTVEC *)&tmp);
        if (tmp.data != 0) {
            d78 = tmp.data;
            fn_1_13F2C(d78);
        }
    }
}

#pragma dont_inline on
/* fn_1_8878 <- m725DLL:fn_1_23650 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_8878(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_8990((M784INTVEC *)v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_13F2C(d);
        }
        if (del > 0) {
            fn_1_13F2C(v);
        }
    }
    return v;
}

/* fn_1_8904 <- m725DLL:fn_1_23650 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_8904(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_89EC((M784INTVEC *)v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_13F2C(d);
        }
        if (del > 0) {
            fn_1_13F2C(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* fn_1_8990 <- m725DLL:fn_1_1E1F8 (95%) */
/* fn_1_8990 <- m783DLL:fn_1_4AAC (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_8990 {
extern "C" void fn_1_8990(__vector<__words<6> > *self)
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

/* fn_1_89EC <- m725DLL:fn_1_1E1F8 (95%) */
/* fn_1_89EC <- m783DLL:fn_1_4AAC (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_89EC {
extern "C" void fn_1_89EC(__vector<__vec3> *self)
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

/* fn_1_8A48 <- m725DLL:fn_1_2FF08 (100%) */
/* fn_1_8A48 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_8A48(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_7B84
}


/* fn_1_8A50 <- m725DLL:fn_1_2FF08 (100%) */
/* fn_1_8A50 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_8A50(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_65B4
}


/* fn_1_8A58 <- m725DLL:fn_1_2FF08 (100%) */
/* fn_1_8A58 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_8A58(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_64E8
}


#pragma dont_inline on
void ObjectSetup(void)
{
    M749GAME *game;
    M749GAME *game2;

    game = fn_1_13E2C(0x378);
    if (game != 0) {
        game = fn_1_5144(game);
    }
    game2 = game;
    fn_1_20834(&game2->shell, 1, 0x2000);
}
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_8AC0 <- m725DLL:fn_1_28400 (100%) */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_8AC0(void)
{
    lbl_1_bss_38 = fn_1_5BF0(2);
    lbl_1_bss_3C = (s32)fn_1_5BDC(3.5);
    lbl_1_bss_40 = (s32)fn_1_5BDC(3.5);
}

/* Camera ctor: takes the current Hu3D camera as the saved view and registers three event handlers (keys 0, 1, 4). */
#pragma inline_max_size(512)
#pragma dont_inline off
#pragma cplusplus on
M749CAM *fn_1_8B40(M749CAM *self)
{
    HU3D_CAMERA *src;
    M749CAMDATA *cam;

    fn_1_1D62C(&self->base, 7);
    self->base.vtbl = lbl_1_data_42C;
    fn_1_2188C(&self->model, 0x7F0000);
    self->timer = 0.0f;
    fn_1_1C95C((LISTENER *)&self->events, 0);
    Hu3DCameraCreate(1);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 0x280, 0x1E0);
    fn_1_21D38(&self->model, 1);
    Hu3DModelCameraInfoSet(M749ModelId(&self->model), 1);
    src = &Hu3DCamera[0];
    cam = &self->cam;
    cam->e.d.x = src->pos.x;
    cam->e.d.y = src->pos.y;
    cam->e.d.z = src->pos.z;
    M749VecAssign(&cam->e.a, M749CamEye(cam));
    cam->e.b.x = src->up.x;
    cam->e.b.y = src->up.y;
    cam->e.b.z = src->up.z;
    cam->e.e.x = src->target.x;
    cam->e.e.y = src->target.y;
    cam->e.e.z = src->target.z;
    M749VecAssign(&cam->e.c, M749CamTarget(cam));
    cam->flag = 0;
    fn_1_14A8C(&self->cam.e, 1);
    M749CamDataCopy(&self->save, &self->cam);
    self->f = 0.0f;
    M749_BIND(fn_1_9444, &self->events, self, lbl_1_data_3D8, 0);
    M749_BIND(fn_1_9444, &self->events, self, lbl_1_data_3E4, 1);
    M749_BIND(fn_1_9444, &self->events, self, lbl_1_data_3F0, 4);
    M749CbSet(self->state, lbl_1_data_3FC);
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

/* Camera state "reset": runs the pending state handler, then re-applies the camera entry. */
void fn_1_8F9C(register M749CAM *thisP)
{
    if (fn_1_13CE4((PTMF *)&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0xc4
            bl __ptmf_scall
            nop
        }
    }
    fn_1_14A8C(&thisP->cam.e, 1);
}

/* Camera state "hold": after 2.5 s eases back to the saved view. */
void fn_1_8FF0(M749CAM *thisP)
{
    M749CAMDATA *cam;

    thisP->timer += 0.016666666666666666;
    if (!(thisP->timer < 2.5f)) {
        cam = &thisP->cam;
        cam->e.d.x = thisP->save.e.a.x;
        cam->e.d.y = thisP->save.e.a.y;
        cam->e.d.z = thisP->save.e.a.z;
        cam->e.e.x = thisP->save.e.c.x;
        cam->e.e.y = thisP->save.e.c.y;
        cam->e.e.z = thisP->save.e.c.z;
        fn_1_92D8(thisP, 0.1f);
    }
}

#pragma dont_inline reset
/* fn_1_909C <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_909C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_909C(void)
{
}

/* fn_1_90A0 <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_90A0 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_90A0(void)
{
}

/* Event view: camera to (0, 300, 200) looking at (0, 50, -250). */
void fn_1_90A4(M749CAM *thisP, s32 *ev)
{
    Vec up = lbl_1_rodata_520;
    Vec pos = lbl_1_rodata_52C;
    Vec tgt = lbl_1_rodata_538;
    M749CAMDATA *cam;
    PTMF st;

    cam = &thisP->cam;
    cam->e.a.x = pos.x;
    cam->e.a.y = pos.y;
    cam->e.a.z = pos.z;
    cam->e.b.x = up.x;
    cam->e.b.y = up.y;
    cam->e.b.z = up.z;
    cam->e.c.x = tgt.x;
    cam->e.c.y = tgt.y;
    cam->e.c.z = tgt.z;
    st = lbl_1_data_408;
    thisP->state = st;
}

#pragma dont_inline off
/* fn_1_919C <- m725DLL:fn_1_A894 (100%) */
void fn_1_919C(M725PLAYER *thisP)
{
    M784_SET_CB(*(PTMF *)((u8 *)thisP + 0xC4), lbl_1_data_414);
}

void fn_1_91E0(M749CAM *thisP, s32 *ev)
{
    Vec up = lbl_1_rodata_544;
    Vec pos = lbl_1_rodata_550;
    Vec tgt = lbl_1_rodata_55C;
    M749CAMDATA *cam;
    PTMF st;

    cam = &thisP->cam;
    cam->e.a.x = pos.x;
    cam->e.a.y = pos.y;
    cam->e.a.z = pos.z;
    cam->e.b.x = up.x;
    cam->e.b.y = up.y;
    cam->e.b.z = up.z;
    cam->e.c.x = tgt.x;
    cam->e.c.y = tgt.y;
    cam->e.c.z = tgt.z;
    st = lbl_1_data_420;
    thisP->state = st;
}

/* Moves the camera position and target toward their goals by the factor t. */
void fn_1_92D8(M749CAM *thisP, f32 t)
{
    M784CAMENT *e = &thisP->cam.e;
    Vec *a = &e->a;
    Vec *c = &e->c;

    a->x += t * (e->d.x - a->x);
    a->y += t * (e->d.y - a->y);
    a->z += t * (e->d.z - a->z);
    c->x += t * (e->e.x - c->x);
    c->y += t * (e->e.y - c->y);
    c->z += t * (e->e.z - c->z);
}

#pragma dont_inline on
/* fn_1_93B0 <- m782DLL:fn_1_3F60 (100%) */
/* Camera dtor. */
M749CAM *fn_1_93B0(M749CAM *s, s16 del)
{
    if (s != 0) {
        s->base.vtbl = lbl_1_data_42C;
        fn_1_1C9F0((struct Listener_s *)&s->events, -1);
        if (&s->model != 0) {
            if (&s->model != 0) {
                fn_1_21CF0((struct M784ModelRec_s *)&s->model, -1);
            }
        }
        fn_1_1D708(s, 0);
        if (del > 0) {
            fn_1_13F2C(s);
        }
    }
    return s;
}

/* fn_1_9444 <- m782DLL:fn_1_89D0 (100%) */
/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_9444(M782BCAST *b, M784BOUND *bound, s32 key)
{
    M784FUNCTOR *p = fn_1_13E2C(0x14);

    if (p != 0) {
        M784FUNCTOR *f = p;
        M784FUNCTOR *t;

        f->vtbl = &lbl_1_data_110;
        f->vtbl = &lbl_1_data_43C;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_1CB30(b, p, key);
}

#pragma dont_inline off
/* fn_1_94F4 <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_94F4(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = &lbl_1_data_43C;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_110;
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_9560 <- m782DLL:fn_1_8AEC (100%) */
void fn_1_9560(register M784FUNCTOR *fp, register void *ap)
{
    register M784FUNCTOR *f = fp;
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

/* Angle interpolation (degrees): a + t * shortest signed difference to b, wrapped to 0..360. */
f32 fn_1_95AC(f32 a, f32 b, f32 t)
{
    f32 d;
    f32 r;

    d = fmod(b - a, 360.0);
    if (d < 0.0f) {
        d += 360.0f;
    }
    if (d > 180.0f) {
        d -= 360.0f;
    }
    r = fmod(a + t * d, 360.0);
    if (r < 0.0f) {
        r += 360.0f;
    }
    return r;
}

/* fn_1_96B0 <- m732DLL:fn_1_CCF8 (100%) */
/* Yaw angle in degrees of a direction vector (atan2(x, z)). */
f32 fn_1_96B0(Vec *v)
{
    return 180.0 * atan2(v->x, v->z) / 3.141592653589793;
}

/* Item ctor: model (data dataNum) at pos/rot, six event handlers (keys 0-5), hook model, sparkle and dust effects. */
#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
M749ITEM *fn_1_9708(M749ITEM *self, s32 idx, s32 dataNum, Vec *pos, Vec *rot)
{
    M749ASSETS *assets;
    M749BOARD *b;

    fn_1_1D62C(&self->base, 4);
    fn_1_2342C((M777MODEL2 *)self->model, (M777MODEL *)dataNum);
    self->base.vtbl = lbl_1_data_540;
    self->idx = idx;
    self->pos = *pos;
    self->rot = *rot;
    self->motion = -1;
    self->unk50 = -1;
    self->unk54 = 0;
    self->cell = -1;
    self->unk68 = 0;
    self->unk6C = 0.0f;
    self->unk70 = 0;
    fn_1_1C95C((LISTENER *)&self->events, 0);
    M749_BIND(fn_1_B7A0, &self->events, self, lbl_1_data_450, 0);
    M749_BIND(fn_1_B7A0, &self->events, self, lbl_1_data_45C, 1);
    M749_BIND(fn_1_B7A0, &self->events, self, lbl_1_data_468, 2);
    M749_BIND(fn_1_B7A0, &self->events, self, lbl_1_data_474, 3);
    M749_BIND(fn_1_B7A0, &self->events, self, lbl_1_data_480, 4);
    M749_BIND(fn_1_B7A0, &self->events, self, lbl_1_data_48C, 5);
    fn_1_22790((M784MODELREC *)self->model);
    fn_1_220CC((M784MODELREC *)self->model, 2);
    fn_1_21E58((M784MODELREC *)self->model, &self->pos);
    fn_1_21EE8((M784MODELREC *)self->model, &self->rot);
    fn_1_22104((M784MODELREC *)self->model, 1);
    fn_1_236E4((M777MODEL2 *)self->model, (u32 *)lbl_1_rodata_568, 7);
    fn_1_9D98(self, 0x7F0005, 1);
    self->hookModel = Hu3DModelCreate(HuDataSelHeapReadNum(0x7F0009, 0x10000000, 2));
    Hu3DModelHookSet(M749_ITEM_MODEL_ID(self), lbl_1_data_4A4, self->hookModel);
    Hu3DModelShadowSet(self->hookModel);
    M749CbSet(self->state, lbl_1_data_498);
    b = M749BoardGet();
    fn_1_6CC8(b, self->idx, self);
    assets = M749AssetsGet();
    self->sparkle = new M749BURST(M749AssetsAnim(assets, 0));
    self->dust = new M749DUST(M749AssetsAnim(assets, 2));
    self->kind = 0;
    self->timer = 0.0f;
    self->wait = 1.0f + fn_1_26D08(1.0f);
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

/* Model id of a model record. */
static inline s16 M749ModelRecId(s16 *sp)
{
    return (s16)(s32)*sp;
}


#pragma dont_inline off
/* Switches the item motion (once) and sets the blend speed (1.5 for motion 0x7F0008, else 1). */
#pragma cplusplus on
void fn_1_9D98(M749ITEM *self, u32 dataNum, u8 loop)
{
    if (self->motion != dataNum) {
        fn_1_2389C((M777MODEL2 *)self->model, dataNum, 8.0f, 0.0f, loop == 0 ? 0 : 0x40000001);
        if (dataNum == 0x7F0008) {
            Hu3DMotionShiftSpeedSet(M749_ITEM_MODEL_ID(self), 1.5f);
        } else {
            Hu3DMotionShiftSpeedSet(M749_ITEM_MODEL_ID(self), 1.0f);
        }
        self->motion = dataNum;
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

M749ITEM *fn_1_9E9C(M749ITEM *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_540;
        Hu3DModelHookReset(thisP->hookModel);
        Hu3DModelKill(thisP->hookModel);
        fn_1_1C9F0((LISTENER *)&thisP->events, -1);
        fn_1_235BC((M777MODEL2 *)thisP->model, 0);
        fn_1_1D708(thisP, 0);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* Per frame: runs the state delegate, places the model, and leaves a dust trail while it moves. */
#pragma cplusplus on
void fn_1_9F28(M749ITEM *self)
{
    Vec old = self->pos;
    Vec d;
    f32 dist;

    if (fn_1_13CE4((PTMF *)&self->state)) {
        (((M749Cls *)self)->*(*(M749PMF *)&self->state))();
    }
    fn_1_21E58((M784MODELREC *)self->model, &self->pos);
    fn_1_21EE8((M784MODELREC *)self->model, &self->rot);
    PSVECSubtract(&old, &self->pos, &d);
    dist = PSVECMag(&d);
    if (!(dist < 0.3333333333333333)) {
        fn_1_38F0(self->dust, &self->pos, &d);
    }
}
#pragma cplusplus reset

/* Item state "drop in": falls to z -400, plays the landing effect and motion 8, then settles into motion 5. */
#pragma dont_inline off
#pragma cplusplus on
void fn_1_9FE8(M749ITEM *self)
{
    switch (self->step) {
    case 0:
        self->pos.z += 0.75;
        if (self->pos.z < -400.0f) {
            break;
        }
        self->pos.z = -400.0f;
        fn_1_11494(1, 0x672, &self->pos, 10);
        fn_1_9D98(self, 0x7F0008, 0);
        self->step++;
    case 1:
        if (Hu3DMotionEndCheck(M749_ITEM_MODEL_ID(self)) == 0) {
            break;
        }
        self->stepTimer = 0.0f;
        self->step++;
    case 2:
        self->stepTimer += 0.016666666666666666;
        if (self->stepTimer < 0.2f) {
            break;
        }
        fn_1_9D98(self, 0x7F0005, 1);
        self->step++;
        break;
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline reset
/* fn_1_A23C <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_A23C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_A23C(void)
{
}

/* Item state "wait": rolls a new wait time and goes to the next state. */
void fn_1_A240(M749ITEM *thisP)
{
    thisP->timer += 0.016666666666666666;
    if (!(thisP->timer < thisP->wait)) {
        thisP->timer = 0.0f;
        thisP->wait = 1.0f + fn_1_26D08(1.0f);
        M784_SET_CB(thisP->state, lbl_1_data_4B0);
    }
}

/* Item state "chase": walks toward the targeted player (walk or run motion by distance), turns smoothly, gets pushed
   out of other items and markers; re-targets when stuck, or bites when close. */
#pragma dont_inline off
#pragma cplusplus on
void fn_1_A300(M749ITEM *self)
{
    M749BOARD *b;
    M749PLAYER *target;
    Vec t;
    Vec d;
    Vec dir;
    Vec tp;
    f32 dist2;
    f32 speed;
    f32 ang;
    s32 motion;
    u8 near;
    s32 k;
    M749PLAYER *pl;

    self->kind = 1;
    b = M749BoardGet();
    target = M749BoardPlayer(b, self->unk50);
    self->cell = M749PlayerCell(target);
    t = (const Vec &)(tp = target->pos); /* chained copy through the reference the assignment yields */
    t.y = self->pos.y;
    PSVECSubtract(&t, &self->pos, &d);
    PSVECNormalize(&d, &dir);
    dist2 = M749VecMag(d);
    speed = 8.333333f;
    motion = 0x7F0007;
    if (dist2 < 150.0f) {
        if (dist2 <= 100.0f) {
            motion = 0x7F0005;
        } else {
            motion = 0x7F0006;
        }
    }
    PSVECScale(&dir, &dir, speed);
    PSVECAdd(&self->pos, &dir, &self->pos);
    ang = M749VecAngleY(d);
    self->rot.y = M749AngleApproach(ang, self->rot.y, 0.2f);
    fn_1_9D98(self, motion, 1);
    if (fn_1_7708(b, self->idx) != 0) {
        self->unk70++;
    }
    if (fn_1_75B8(b, &self->pos) != 0) {
        self->unk70++;
    }
    if (self->unk70 > self->idx * 8 + 0x10) {
        fn_1_ADF4(self);
        if (((s32)fn_1_26C5C() & 3) == 0) {
            self->timer = 0.0f;
            self->wait = 1.0f + fn_1_26D08(1.0f);
            fn_1_9D98(self, 0x7F0005, 1);
            M784_SET_CB(self->state, lbl_1_data_4BC);
        }
        return;
    }
    if (dist2 > 200.0f) {
        return;
    }
    near = 0;
    for (k = 0; k < 4; k++) {
        pl = M749BoardPlayerAt(b, k);
        if (self->cell == M749PlayerCell(pl) && M749PlayerMode(pl) == 1) {
            near = 1;
        }
    }
    if (near == 0) {
        self->unk6C += 0.016666666666666666;
        if (self->unk6C > 0.5f) {
            fn_1_ADF4(self);
            if (((s32)fn_1_26C5C() & 3) == 0) {
                self->timer = 0.0f;
                self->wait = 1.0f + fn_1_26D08(1.0f);
                fn_1_9D98(self, 0x7F0005, 1);
                M784_SET_CB(self->state, lbl_1_data_4C8);
            }
        }
        return;
    }
    if (dist2 > 100.0f) {
        return;
    }
    self->unk54 = 0;
    fn_1_9D98(self, 0x7F0008, 0);
    if (((s32)fn_1_26C5C() & 7) != 0) {
        fn_1_11494(1, 0x672, &self->pos, 10);
        M784_SET_CB(self->state, lbl_1_data_4D4);
    } else {
        M784_SET_CB(self->state, lbl_1_data_4E0);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Item state: when the current motion has played 15 frames, loops motion 5 and moves on. */
#pragma dont_inline off
void fn_1_AB2C(M749ITEM *thisP)
{
    if (!(fn_1_22D0C((M784MODELREC *)thisP->model) < 15.0f)) {
        fn_1_9D98(thisP, 0x7F0005, 1);
        thisP->unk6C = 0.0f;
        M784_SET_CB(thisP->state, lbl_1_data_4EC);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Item state "hit": during the swing a hit check at the front of the item, sparkles at the key frame; when the motion ends picks a new cell. */
void fn_1_AC40(M749ITEM *thisP)
{
    Mtx m;
    Vec p;
    Vec v;
    Vec s;
    u8 *self;
    u8 *self2;
    M749BOARD *b3;
    M749BOARD *b;
    M749BOARD *b2;
    s16 idt;
    s16 id;

    thisP->kind = 2;
    b = lbl_1_bss_0;
    b2 = b;
    b3 = b2;
    p = thisP->pos;
    if (fn_1_22D0C((M784MODELREC *)thisP->model) > 23.0f) {
        PSMTXRotRad(m, 'y', 0.017453292f * thisP->rot.y);
        PSMTXMultVec(m, &lbl_1_rodata_5FC, &v);
        PSVECAdd(&v, &p, &p);
        fn_1_746C(b3, &p);
    }
    if (thisP->unk54 == 0 && fn_1_22D0C((M784MODELREC *)thisP->model) > 25.0f) {
        s = p;
        s.y = 0.0f;
        fn_1_2EE4(thisP->sparkle, &s);
        thisP->unk54 = 1;
    }
    self = (u8 *)thisP;
    if (self != 0) {
        self += 0x10;
    }
    self2 = self;
    idt = (s16)(s32)*(s16 *)self2; // MATCH HACK
    id = idt;
    if (Hu3DMotionEndCheck(id) != 0) {
        fn_1_ADF4(thisP);
        thisP->unk6C = 0.0f;
        M784_SET_CB(thisP->state, lbl_1_data_4F8);
    }
}
#pragma dont_inline reset

/* Picks the player this item goes for: players sorted by distance (item 0 nearest, item 1 farthest, item 2 rotating),
   skipping players already targeted by another item; only players in mode 1 qualify. */
#pragma cplusplus on
void fn_1_ADF4(M749ITEM *self)
{
    M749BOARD *b;
    f32 dist[4];
    s32 order[4];
    s32 used[4];
    Vec d;
    Vec pp2;
    Vec pp;
    f32 best;
    f32 dd;
    s32 pick;
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    s32 who;
    s32 bestIdx;
    M749PLAYER *pl;
    u8 taken;
    M749PLAYER *pl2;
    s32 j2;

    self->unk70 = 0;
    b = M749BoardGet();
    pick = -1;
    for (i = 0; i < 4; i++) {
        pl = M749BoardPlayerAt(b, i);
        pp2 = (const Vec &)(pp = pl->pos);
        PSVECSubtract(&pp2, &self->pos, &d);
        dd = PSVECMag(&d);
        dist[i] = dd;
        used[i] = 0;
    }
    for (k = 0; k < 4; k++) {
        bestIdx = 0;
        best = 9900.0f;
        for (j = 0; j < 4; j++) {
            if (used[j] != 1 && !(dist[j] > best)) {
                best = dist[j];
                bestIdx = j;
            }
        }
        order[k] = bestIdx;
        used[bestIdx] = 1;
    }
    for (m = 0; m < 4; m++) {
        who = order[m];
        switch (self->idx) {
        case 0:
            who = order[m];
            break;
        case 1:
            who = order[3 - m];
            break;
        case 2:
            who = (m + self->unk68) & 3;
            break;
        }
        taken = 0;
        pl2 = M749BoardPlayerAt(b, who);
        if (M749PlayerMode(pl2) != 3 && M749PlayerMode(pl2) == 1) {
            for (j2 = 0; j2 < 3; j2++) {
                s32 tgt = M749BoardItemTarget(b, j2);

                if (tgt == who) {
                    taken = 1;
                }
            }
            if (taken == 0) {
                pick = who;
                break;
            }
        }
    }
    if (pick == -1) {
        pick = M749_ABS((s32)(fn_1_26C5C() & 3));
    }
    self->unk50 = pick;
    M749BoardItemTargetSet(b, self->idx, pick);
    self->unk68++;
}
#pragma cplusplus reset

void fn_1_B0F0(M749ITEM *thisP)
{
    thisP->pos.x += -10.0;
}

#pragma dont_inline off
void fn_1_B110(M749ITEM *thisP)
{
    if (thisP->idx == 0) {
        thisP->kind = 0;
        thisP->step = 0;
        thisP->stepTimer = 0.0f;
        fn_1_9D98(thisP, 0x7F0006, 1);
        M784_SET_CB(thisP->state, lbl_1_data_504);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_B224(M749ITEM *thisP)
{
    fn_1_9D98(thisP, 0x7F0005, 1);
    M784_SET_CB(thisP->state, lbl_1_data_510);
}
#pragma dont_inline reset

/* Item state: item 0 picks a random cell index (1 or 2) and records it on the board; the others choose a cell. */
void fn_1_B30C(M749ITEM *thisP)
{
    M749BOARD *b3;
    s32 r;
    s32 i;
    M749BOARD *b;
    M749BOARD *b2;

    b = lbl_1_bss_0;
    b2 = b;
    b3 = b2;
    if (thisP->idx == 0) {
        r = (fn_1_26C5C() & 1) + 1;
        thisP->unk50 = r;
        i = thisP->idx;
        b3->itemCell[i] = r;
        thisP->unk68++;
    } else {
        fn_1_ADF4(thisP);
    }
    thisP->unk6C = 0.0f;
    M784_SET_CB(thisP->state, lbl_1_data_51C);
}

#pragma dont_inline off
void fn_1_B3DC(M749ITEM *thisP)
{
    thisP->kind = 0;
    fn_1_9D98(thisP, 0x7F0005, 1);
    M784_SET_CB(thisP->state, lbl_1_data_528);
}
#pragma dont_inline reset

/* Item state at the end of the round: item 0 stands at a slot by the number of winners (motion 7), the others hide. */
#pragma dont_inline off
#pragma cplusplus on
void fn_1_B4CC(M749ITEM *self)
{
    M749BOARD *b;
    M749SCORES *sc;
    s32 n;
    s32 slot;

    b = M749BoardGet();
    sc = M749ScoresGet();
    n = M749BoardWinnerNum(b);
    slot = 4 - n;
    if (n == 4) {
        if (fn_1_F8F4(sc, 0) > 0) {
            fn_1_21D38((M784MODELREC *)self->model, 1);
            return;
        }
        slot = 4;
    }
    self->kind = 0;
    if (self->idx == 0) {
        self->rot.y = -90.0f;
        self->pos.x = (f64)(600.0f + 100.0f * (2.0f * (f32)slot)); // MATCH HACK
        self->pos.y = 0.0f;
        self->pos.z = 0.0f;
        fn_1_9D98(self, 0x7F0007, 1);
        Hu3DMotionShiftSpeedSet(M749_ITEM_MODEL_ID(self), 1.5f);
    } else {
        fn_1_21D38((M784MODELREC *)self->model, 1);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_B6D8(M749ITEM *thisP)
{
    M749BOARD *b3;
    M749SCORES *sc3;
    s32 n;
    M749BOARD *b;
    M749BOARD *b2;
    M749SCORES *sc;
    M749SCORES *sc2;
    s32 nw;

    b = lbl_1_bss_0;
    b2 = b;
    b3 = b2;
    sc = lbl_1_bss_24;
    sc2 = sc;
    sc3 = sc2;
    nw = b3->nWinners;
    n = nw;
    if (n != 4 || fn_1_F8F4(sc3, 0) <= 0) {
        thisP->kind = 0;
        if (thisP->idx == 0) {
            M784_SET_CB(thisP->state, lbl_1_data_534);
        }
    }
}

#pragma dont_inline on
/* fn_1_B7A0 <- m782DLL:fn_1_89D0 (100%) */
/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_B7A0(M782BCAST *b, M784BOUND *bound, s32 key)
{
    M784FUNCTOR *p = fn_1_13E2C(0x14);

    if (p != 0) {
        M784FUNCTOR *f = p;
        M784FUNCTOR *t;

        f->vtbl = &lbl_1_data_110;
        f->vtbl = &lbl_1_data_550;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_1CB30(b, p, key);
}

#pragma dont_inline off
/* fn_1_B850 <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_B850(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = &lbl_1_data_550;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_110;
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_B8BC <- m782DLL:fn_1_8AEC (100%) */
void fn_1_B8BC(register M784FUNCTOR *fp, register void *ap)
{
    register M784FUNCTOR *f = fp;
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

/* Ring ctor: n models at random spots in the ring (the radius variable starts uninitialised in the original). */
#pragma cplusplus on
/* Element access of the two ring vectors (the vector keeps its buffer in a one-pointer member object). */
static inline M784MODELREC &M749RecAt(M784VEC &v, s32 i)
{
    return ((M784MODELREC *)M749VecBuf(v))[i];
}

static inline M749RINGEL &M749ElAt(M784VEC &v, s32 i)
{
    return ((M749RINGEL *)M749VecBuf(v))[i];
}

static inline void M749QuatIdentity(Quaternion *q)
{
    q->x = 0.0f;
    q->y = 0.0f;
    q->z = 0.0f;
    q->w = 1.0f;
}

#pragma dont_inline off
M749RINGS *fn_1_B908(M749RINGS *self, s32 n, f32 x, f32 z, f32 radius)
{
    M784VEC *v1;
    M784VEC *v2;
    M784VEC *models;
    M784VEC *els;
    M784MODELREC neg;
    Vec pos;
    f32 theta;
    f32 r;
    f64 a1;
    f64 a2;
    s32 i;

    fn_1_1D62C(&self->base, 9);
    self->base.vtbl = lbl_1_data_560;
    self->radius = radius;
    models = &self->models;
    v1 = models; /* the vector constructor's this */
    v1->unk0 = 0;
    v1->count = 0;
    v1->data = 0;
    neg.model = -1;
    fn_1_C978(v1, n, &neg.model);
    fn_1_21CF0(&neg, -1);
    els = &self->els;
    v2 = els;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = 0;
    fn_1_CAB8(v2, n, M749RINGEL());
    self->center.x = x;
    self->center.z = z;
    self->center.y = 0.0f;
    for (i = 0; i < n; i++) {
        a1 = fn_1_C964(1.0);
        a2 = fn_1_C964(1.0);
        theta = fn_1_26D40(-a2, a1);
        r = fn_1_26D40(0.1f * r, r);
        pos.x = r * cos(theta);
        pos.y = fn_1_26D40(lbl_1_bss_48, lbl_1_bss_4C);
        pos.z = r * sin(theta);
        PSVECAdd(&self->center, &pos, &pos);
        fn_1_218D0(&M749RecAt(self->models, i), 0x7F000F);
        fn_1_21D38(&M749RecAt(self->models, i), 0x40000001);
        fn_1_22BEC(&M749RecAt(self->models, i), fn_1_26D40(0.0f, 20.0f));
        M749VecAssign(&M749ElAt(self->els, i).pos, pos);
        M749ElAt(self->els, i).vel.x = 0.016666666666666666 * fn_1_26D40(-100.0f, 100.0f);
        M749ElAt(self->els, i).vel.y = 0.016666666666666666 * fn_1_26D40(-100.0f, 100.0f);
        M749ElAt(self->els, i).vel.z = 0.016666666666666666 * fn_1_26D40(-100.0f, 100.0f);
        M749QuatIdentity(&M749ElAt(self->els, i).q);
        fn_1_21E58(&M749RecAt(self->models, i), &pos);
        fn_1_220CC(&M749RecAt(self->models, i), 2);
        fn_1_2204C(&M749RecAt(self->models, i), 1.2f);
    }
    return self;
}
#pragma dont_inline reset
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_BDE0 <- m725DLL:fn_1_2E710 (100%) */
/* fn_1_BDE0 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_BDE0(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_CCBC(p, 0);
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_BE40 <- m725DLL:fn_1_2E770 (100%) */
/* fn_1_BE40 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_BE40(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_CCBC((struct M784Vec_s *)((M725ICONVEC *)obj), 0);
        if (del > 0) {
            fn_1_13F2C(obj);
        }
    }
    return obj;
}

/* fn_1_BE98 <- m725DLL:fn_1_2E710 (100%) */
/* fn_1_BE98 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_BE98(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_CC30(p, 0);
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_BEF8 <- m725DLL:fn_1_2E770 (100%) */
/* fn_1_BEF8 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_BEF8(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_CC30((struct M784Vec_s *)((M725ICONVEC *)obj), 0);
        if (del > 0) {
            fn_1_13F2C(obj);
        }
    }
    return obj;
}

/* Ring object dtor: its two vectors (models at 0x2C, elements at 0x20). */
M749RINGS *fn_1_BF50(M749RINGS *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_560;
        if (&thisP->els != 0) {
            if (&thisP->els != 0) {
                fn_1_CCBC(&thisP->els, 0);
            }
        }
        if (&thisP->models != 0) {
            if (&thisP->models != 0) {
                fn_1_CC30(&thisP->models, 0);
            }
        }
        fn_1_1D708(thisP, 0);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
static inline void M749VecScale(const Vec *src, Vec *dst, f32 scale)
{
    PSVECScale(src, dst, scale);
}

#pragma dont_inline off
/* Copies v to out, shortened to max if longer; returns the original length. */
f32 fn_1_BFFC(Vec *v, Vec *out, f32 max)
{
    f32 len2 = M749VecMag(*v);

    if (len2 < 0.000001f) {
        out->x = v->x;
        out->y = v->y;
        out->z = v->z;
        return len2;
    }
    if (len2 > max) {
        M749VecScale(v, out, max / len2);
    } else {
        out->x = v->x;
        out->y = v->y;
        out->z = v->z;
    }
    return len2;
}
#pragma dont_inline reset
#pragma cplusplus reset

/* Ring update: pieces are pulled back toward the ring when outside 0.8 of the radius, repel each other, are clamped
   in height and speed, and tumble (orientation from the velocity); each piece's model follows. */
#pragma cplusplus on
/* Two-term power law force at distance x (in units of scale): attraction a / x^n minus repulsion b / x^m. */
static inline f64 M749RingForce(f64 x, f64 scale, f64 b, f64 m, f64 a, f64 n)
{
    return -b / pow(x / scale, m) + a / pow(x / scale, n);
}

static inline f32 M749Clamp(f32 x, f32 lo, f32 hi)
{
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

/* A speed given per second, as a per frame step. */
static inline f32 M749PerFrame(f32 v)
{
    return v / 60.0f;
}

static inline void M749VecAddTo(const Vec &a, Vec &dst)
{
    PSVECAdd(&a, &dst, &dst);
}

static inline void M749QuatMul(const Quaternion &a, const Quaternion &b, Quaternion &out)
{
    PSQUATMultiply(&a, &b, &out);
}

static inline void M749QuatMtx(Mtx m, const Quaternion &q)
{
    PSMTXQuat(m, &q);
}

#pragma dont_inline off
void fn_1_C0E0(M749RINGS *self)
{
    Mtx m;
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    n = M749VecCount(self->els);
    for (i = 0; i < n; i++) {
        Vec &pos = M749ElAt(self->els, i).pos;
        Vec &vel = M749ElAt(self->els, i).vel;
        f32 radius = self->radius;
        f32 inner = 0.8f * self->radius;
        Vec d;
        f32 dist;

        PSVECSubtract(&pos, &self->center, &d);
        d.y = 0.0f;
        dist = M749VecMag(d);
        if (dist > inner) {
            f64 over = radius - dist;
            f64 f;

            if (over < 10.0) {
                over = 10.0;
            }
            f = M749RingForce(over, 100.0, 0.0, 0.0, 0.05, 2.0);
            PSVECScale(&d, &d, -f / dist);
            PSVECAdd(&d, &vel, &vel);
        }
    }
    for (j = 0; j < n; j++) {
        Vec &pos = M749ElAt(self->els, j).pos;
        Vec &vel = M749ElAt(self->els, j).vel;

        for (k = 0; k < n; k++) {
            if (j != k) {
                Vec &other = M749ElAt(self->els, k).pos;
                Vec d;
                f32 dist;
                f64 f;

                PSVECSubtract(&pos, &other, &d);
                dist = M749VecMag(d);
                PSVECScale(&d, &d, 1.0 / dist);
                f = M749RingForce(dist, 150.0, 1.8, 1.3, 1.8, 3.0);
                PSVECScale(&d, &d, f);
                PSVECAdd(&d, &vel, &vel);
            }
        }
    }
    for (l = 0; l < n; l++) {
        Vec step;
        Vec axis;
        Quaternion rot;

        {
            M749RINGEL &dst = M749ElAt(self->els, l);
            const M749RINGEL &src = M749ElAt(self->els, l);

            dst.pos.y = M749Clamp(src.pos.y, lbl_1_bss_48, lbl_1_bss_4C);
        }
        {
            M749RINGEL &dst = M749ElAt(self->els, l);
            const M749RINGEL &src = M749ElAt(self->els, l);

            dst.vel.y = M749Clamp(src.vel.y, -10.0f, 10.0f);
        }
        fn_1_BFFC(&M749ElAt(self->els, l).vel, &step, M749PerFrame(130.0f));
        M749VecAddTo(step, M749ElAt(self->els, l).pos);
        fn_1_211E4(&axis, (f32 *)&M749ElAt(self->els, l).q, -0x5A);
        fn_1_21418(&rot, &axis, &step);
        M749QuatMul(rot, M749ElAt(self->els, l).q, M749ElAt(self->els, l).q);
        fn_1_BFFC(&M749ElAt(self->els, l).vel, &M749ElAt(self->els, l).vel, M749PerFrame(1300.0f));
        fn_1_21E58(&M749RecAt(self->models, l), &M749ElAt(self->els, l).pos);
        M749QuatMtx(m, M749ElAt(self->els, l).q);
        fn_1_222B8(&M749RecAt(self->models, l), m);
    }
}
#pragma dont_inline reset
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_C90C <- m725DLL:fn_1_1EF20 (100%) */
/* fn_1_C90C <- m784DLL:fn_1_144A8 (100%) */
M784MODELREC *fn_1_C90C(M784MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_21CF0((M784MODELREC *)thisP, -1);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_C964 <- m725DLL:fn_1_247C (100%) */
/* fn_1_C964 <- m784DLL:SecToFramesF (100%) */
f64 fn_1_C964(f64 sec)
{
    return 3.141592653589793 * sec;
}

/* vector<model record>(n, value). */
#pragma cplusplus on
/* The vector keeps its allocator and capacity in its first member object and its buffer in the third. */
static inline void *M749VecAlloc(M784VEC *v)
{
    return &v->unk0;
}

static inline void *M749VecAllocRef(M784VEC *v)
{
    return M749VecAlloc(v);
}

static inline u32 &M749VecCap(M784VEC *v)
{
    return *(u32 *)&v->unk0;
}

static inline void M749VecLengthError(void)
{
    fprintf(&__files[2], lbl_1_data_570);
    fn_800F6464();
}

/* The model record as the vector's element type: its copy constructor copies the model id. */
struct M749ModelRecV {
    s16 model;
    M749ModelRecV(M749ModelRecV &o) { model = o.model; }
};

/* allocator<model record>: max_size and allocate. */
static inline u32 M749RecAllocMax(void *alloc)
{
    return 0x7FFFFFFF;
}

static inline M749ModelRecV *M749RecAllocate(void *alloc, u32 n)
{
    M749ModelRecV *p = (M749ModelRecV *)fn_1_13E2C(n * sizeof(M749ModelRecV));

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_585);
        fn_800F6464();
    }
    return p;
}

static inline s32 M749RecVecImpMaxSize(M784VEC *v)
{
    return M749RecAllocMax(M749VecAlloc(v));
}

static inline u32 M749RecVecMaxSize(M784VEC *v)
{
    return M749RecVecImpMaxSize(v);
}

static inline M749ModelRecV *M749RecVecBegin(M784VEC *v)
{
    return (M749ModelRecV *)M749VecBuf(*v);
}

static inline void M749RecConstruct(M749ModelRecV *p, M749ModelRecV &val)
{
    new (p) M749ModelRecV(val);
}

#pragma dont_inline off
void fn_1_C978(M784VEC *v, u32 n, s16 *val)
{
    if (n != 0) {
        M749ModelRecV *end;
        M749ModelRecV *it;

        if (n > M749RecVecMaxSize(v)) {
            M749VecLengthError();
        }
        M749VecBuf(*v) = M749RecAllocate(M749VecAllocRef(v), n);
        M749VecCap(v) = n;
        end = (M749ModelRecV *)M749VecBuf(*v) + n;
        for (it = M749RecVecBegin(v); it < end; it++, v->count++) {
            M749RecConstruct(&*it, *(M749ModelRecV *)val);
        }
    }
}
#pragma dont_inline reset
#pragma cplusplus reset

/* vector<M749RINGEL>(n, value). */
#pragma cplusplus on
/* allocator<M749RINGEL>: max_size and allocate. */
static inline u32 M749ElAllocMax(void *alloc)
{
    return 0x6666666;
}

static inline M749RINGEL *M749ElAllocate(void *alloc, u32 n)
{
    M749RINGEL *p = (M749RINGEL *)fn_1_13E2C(n * sizeof(M749RINGEL));

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_585);
        fn_800F6464();
    }
    return p;
}

static inline s32 M749ElVecImpMaxSize(M784VEC *v)
{
    return M749ElAllocMax(M749VecAlloc(v));
}

static inline u32 M749ElVecMaxSize(M784VEC *v)
{
    return M749ElVecImpMaxSize(v);
}

static inline M749RINGEL *M749ElVecBegin(M784VEC *v)
{
    return (M749RINGEL *)M749VecBuf(*v);
}

static inline void M749ElConstruct(M749RINGEL *p, const M749RINGEL &val)
{
    new (p) M749RINGEL(val);
}

#pragma dont_inline off
void fn_1_CAB8(M784VEC *v, u32 n, const M749RINGEL &val)
{
    if (n != 0) {
        M749RINGEL *end;
        M749RINGEL *it;

        if (n > M749ElVecMaxSize(v)) {
            M749VecLengthError();
        }
        M749VecBuf(*v) = M749ElAllocate(M749VecAllocRef(v), n);
        M749VecCap(v) = n;
        end = (M749RINGEL *)M749VecBuf(*v) + n;
        for (it = M749ElVecBegin(v); it < end; it++, v->count++) {
            M749ElConstruct(&*it, val);
        }
    }
}
#pragma dont_inline reset
#pragma cplusplus reset

/* fn_1_CC30 <- m725DLL:fn_1_23650 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_CC30(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_CD48(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_13F2C(d);
        }
        if (del > 0) {
            fn_1_13F2C(v);
        }
    }
    return v;
}

/* fn_1_CCBC <- m725DLL:fn_1_23650 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_CCBC(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_CDBC((M784INTVEC *)v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_13F2C(d);
        }
        if (del > 0) {
            fn_1_13F2C(v);
        }
    }
    return v;
}

/* Destroys every model of the list, last first, and empties it. */
#pragma cplusplus on
#pragma dont_inline off
void fn_1_CD48(M784VEC *v)
{
    M749ModelRecV *last;
    M749ModelRecV *p;
    M749ModelRecV *first;

    first = (M749ModelRecV *)M749VecBuf(*v);
    last = first + v->count;
    while (last > first) {
        p = --last;
        if (p != 0) {
            fn_1_21CF0((M784MODELREC *)p, -1); /* the element's destructor (not deleting) */
        }
    }
    v->count = 0;
}
#pragma dont_inline reset
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_CDBC <- m725DLL:fn_1_1E1F8 (95%) */
/* fn_1_CDBC <- m783DLL:fn_1_4AAC (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_CDBC {
extern "C" void fn_1_CDBC(__vector<__words<10> > *self)
{
    __words<10> *first = self->storage_ref();
    __words<10> *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
/* fn_1_CE18 <- m784DLL:fn_1_BC0C (100%) */
void fn_1_CE18(void)
{
    /* the height band is a pair of dynamically initialised constants: const for every reader, written once here */
    *(f32 *)&lbl_1_bss_48 = 200.0f;
    *(f32 *)&lbl_1_bss_4C = 280.0f;
}

/* Sets the colour of every mesh entry of a Hu3D model. */
void fn_1_CE4C(s16 model, u8 r, u8 g, u8 b)
{
    HU3D_MODEL *m;
    u8 *e;
    s32 i;
    s32 n;

    m = &Hu3DData[model];
    e = *(u8 **)(*(u8 **)((u8 *)m + 0xC4) + 0x10);
    n = *(s16 *)(*(u8 **)((u8 *)m + 0xC4) + 0x5C);
    (void)m; // MATCH HACK

    for (i = 0; i < n;) {
        e[0xE] = r;
        e[0xF] = g;
        e[0x10] = b;
        i++;
        e += 0x3C;
    }
}

#pragma dont_inline on
/* fn_1_CEC4 <- m732DLL:fn_1_0 (100%) */
void *fn_1_CEC4(M749PLAYER *owner, s32 idx)
{
    if (GwPlayerConf[idx].iscom != 0) {
        void *p = fn_1_13E2C(0x58);

        if (p != 0) {
            p = fn_1_120(p, owner, GwPlayerConf[idx].dif);
        }
        return p;
    } else {
        void *p = fn_1_13E2C(0x20);

        if (p != 0) {
            p = fn_1_58(p, owner);
        }
        return p;
    }
}

/* Player ctor: character model, input (COM or pad), five event handlers (keys 0, 2-5), halo model, sparkle effect. */
#pragma cplusplus on
#pragma inline_max_size(64) //CF8C
#pragma dont_inline off
M749PLAYER *fn_1_CF8C(M749PLAYER *self, s32 idx, Vec *pos)
{
    M749BOARD *b2;
    M749ASSETS *assets;
    M749INPUT *in2;
    M749INPUT *in;
    void *p;
    void *q;
    M784MODELREC *halo;
    M749BURST *sp;
    M784MODELREC *halo2;
    Vec hp;

    fn_1_1D62C(&self->base, 2);
    fn_1_25728(&self->chr, idx, 1);
    self->base.vtbl = lbl_1_data_69C;
    self->input = 0;
    self->playerNo = idx;
    self->charNo = GwPlayerConf[idx].charNo;
    self->motionKey = -1;
    self->unk5C = 0;
    self->unk60 = 0;
    self->unk70 = 0;
    fn_1_1C95C((LISTENER *)&self->events, 0);
    fn_1_1650C(&self->chr.ch, (u32 *)lbl_1_rodata_6E8, 9);
    fn_1_220CC((M784MODELREC *)&self->chr.ch, 2);
    fn_1_22888((M784MODELREC *)&self->chr.ch);
    CharEffectLayerSet(3);
    CharModelVoiceFlagSet(self->charNo, 0);
    CharModelStepSet(self->charNo, 2);
    M749_BIND(fn_1_F184, &self->events, self, lbl_1_data_5A0, 0);
    M749_BIND(fn_1_F184, &self->events, self, lbl_1_data_5AC, 2);
    M749_BIND(fn_1_F184, &self->events, self, lbl_1_data_5B8, 3);
    M749_BIND(fn_1_F184, &self->events, self, lbl_1_data_5C4, 4);
    M749_BIND(fn_1_F184, &self->events, self, lbl_1_data_5D0, 5);
    if (GwPlayerConf[idx].iscom != 0) {
        p = fn_1_13E2C(0x58);
        if (p != 0) {
            p = fn_1_120((M749COM *)p, self, GwPlayerConf[idx].dif);
        }
        in = (M749INPUT *)p;
    } else {
        q = fn_1_13E2C(0x20);
        if (q != 0) {
            q = fn_1_58((M749INPUT *)q, self);
        }
        in = (M749INPUT *)q;
    }
    in2 = in;
    if (self->input != in2) {
        delete (M749InputV *)self->input;
        self->input = in2;
    }
    fn_1_D930(self, 0xB00000, 0, 0, 8.0f);
    b2 = M749BoardGet();
    M749BoardPlayerSet(b2, self->playerNo, self);
    self->rot.x = 0.0f;
    self->rot.y = 0.0f;
    self->rot.z = 0.0f;
    self->vel.x = 0.0f;
    self->vel.y = 0.0f;
    self->vel.z = 0.0f;
    self->pos.x = pos->x;
    self->pos.y = pos->y;
    self->pos.z = pos->z;
    self->pos.y = lbl_1_rodata_70C[self->charNo];
    fn_1_21E58((M784MODELREC *)&self->chr.ch, &self->pos);
    fn_1_21EE8((M784MODELREC *)&self->chr.ch, &self->rot);
    halo = (M784MODELREC *)fn_1_13E2C(2);
    if (halo != 0) {
        halo = fn_1_2188C(halo, 0x7F0011 + self->playerNo);
    }
    halo2 = halo;
    fn_1_220CC(halo2, 3);
    hp = self->pos;
    hp.y = 0.0f;
    fn_1_21E58(halo2, &hp);
    fn_1_21EE8(halo2, &self->rot);
    fn_1_228B8(halo2);
    self->halo = halo2;
    assets = M749AssetsGet();
    sp = (M749BURST *)fn_1_13E2C(0x1C);
    if (sp != 0) {
        sp = fn_1_2B80(sp, M749AssetsAnim(assets, 0));
    }
    self->sparkle = sp;
    self->mode = 0;
    self->cell = fn_1_6CD8(b2, &self->pos);
    M749CbSet(self->state, lbl_1_data_5DC);
    return self;
}
#pragma dont_inline reset
#pragma inline_max_size(512) //CF8Cend
#pragma cplusplus reset

#pragma cplusplus on
/* C++ view of M749INPUT for the virtual delete. */
M749PLAYER *fn_1_D6A4(M749PLAYER *self, s16 del)
{
    if (self != 0) {
        M784MODELREC *halo;

        self->base.vtbl = lbl_1_data_69C;
        halo = self->halo;
        if (halo != 0) {
            if (halo != 0) {
                fn_1_21CF0(halo, -1);
            }
            fn_1_13F2C(halo);
        }
        fn_1_1C9F0((LISTENER *)&self->events, -1);
        if (&self->input != 0) {
            delete (M749InputV *)self->input;
        }
        fn_1_25790(&self->chr, 0);
        fn_1_1D708(self, 0);
        if (del > 0) {
            fn_1_13F2C(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Per frame: runs the state, places the model, projects the position to the screen and sets the halo and score box. */
#pragma cplusplus on
void fn_1_D78C(M749PLAYER *self)
{
    M749BOARD *b3;
    M749SCORES *sc3;
    M749BOARD *b;
    M749BOARD *b2;
    M749SCORES *sc;
    M749SCORES *sc2;
    double s2;
    double s;
    Vec screen;
    Vec p;
    Vec place;
    Vec q;
    Vec scale;
    Vec tmp;

    if (fn_1_13CE4((PTMF *)&self->state)) {
        (((M749Cls *)self)->*(*(M749PMF *)&self->state))();
    }
    fn_1_21E58((M784MODELREC *)&self->chr.ch, &self->pos);
    fn_1_21EE8((M784MODELREC *)&self->chr.ch, &self->rot);
    p = self->pos;
    p.y = 200.0f;
    p.x *= 0.95f;
    Hu3D3Dto2D(&p, 1, &screen);
    b = lbl_1_bss_0;
    b2 = b;
    b3 = b2;
    tmp = fn_1_6E38(b3, self->playerNo, &screen);
    place = tmp;
    q = self->pos;
    q.y = 0.0f;
    s = place.z;
    s2 = place.z;
    scale.x = s2;
    scale.y = 1.0f;
    scale.z = s;
    fn_1_21E58(self->halo, &q);
    fn_1_22004(self->halo, &scale);
    sc = lbl_1_bss_24;
    sc2 = sc;
    sc3 = sc2;
    fn_1_F88C(sc3, self->playerNo, self->unk60);
}
#pragma cplusplus reset

#pragma dont_inline off
/* Plays character motion key (once per change unless flagA); flagB = no loop. */
void fn_1_D930(M749PLAYER *thisP, u32 key, u8 flagA, u8 flagB, f32 speed)
{
    if (thisP->motionKey != key || flagA != 0) {
        fn_1_21D38((M784MODELREC *)&thisP->chr.ch, 0x40000002);
        if (flagA == 0) {
            fn_1_16694(&thisP->chr.ch, key, speed, 0.0f, !flagB ? 0x40000001 : 0);
        } else {
            fn_1_165C4(&thisP->chr.ch, key, !flagB ? 0x40000001 : 0);
        }
        thisP->motionKey = key;
    }
}

/* Pose change: a = win pose (motion 0xB0001F, announces the player), else b = 0 loops 0xB0001C facing right and
   switches to the sliding state, b = 1 plays motion 0xAA0031. */
void fn_1_DA14(M749PLAYER *thisP, u8 a, u8 b)
{
    thisP->unk7C = 0;
    if (a != 0) {
        fn_1_D930(thisP, 0xB0001F, FALSE, TRUE, 8.0f);
        fn_1_20B40(thisP->playerNo);
    } else if (b == 0) {
        thisP->rot.y = -90.0f;
        fn_1_D930(thisP, 0xB0001C, FALSE, FALSE, 8.0f);
        M784_SET_CB(thisP->state, lbl_1_data_5E8);
    } else {
        fn_1_D930(thisP, 0xAA0031, FALSE, TRUE, 8.0f);
    }
}
#pragma dont_inline reset

/* Player state "slide": drifts along x and cries every 4th frame. */
void fn_1_DBD4(M749PLAYER *thisP)
{
    thisP->pos.x += -10.0;
    thisP->unk7C++;
    if ((thisP->unk7C & 3) == 0) {
        CharModelCryCreate((s16)thisP->charNo, 30.0f, 0.8f);
    }
}

#pragma dont_inline off
/* Hit: if standing up (not already knocked) the player is knocked down: effect, rumble, sound, state "knocked". */
void fn_1_DC58(M749PLAYER *thisP)
{
    Vec p;
    Vec zero;
    s32 vol;
    s32 pan;

    if (thisP->unk70 != 1) {
        if (!(thisP->pos.y < lbl_1_rodata_70C[thisP->charNo] - 10.0f)) {
            thisP->mode = 3;
            p = thisP->pos;
            p.y = p.y + fn_1_2669C((M784CHROBJ *)&thisP->chr);
            zero.x = 0.0f;
            zero.y = 0.0f;
            zero.z = 0.0f;
            CharEffectHitCreate(1, &p, &zero);
            thisP->unk64 = 0.0f;
            omVibrate(thisP->playerNo, 20, 7, 3);
            fn_1_D930(thisP, 0xB00014, FALSE, FALSE, 8.0f);
            fn_1_1109C(1, 0x673, &thisP->pos);
            vol = fn_1_1049C(1, &thisP->pos);
            pan = (s16)fn_1_10318(1, &thisP->pos);
            CharFXPlayVolPan(thisP->charNo, 0x204, pan, vol);
            M784_SET_CB(thisP->state, lbl_1_data_5F4);
        }
    }
}
#pragma dont_inline reset

/* Player state "knocked": mode 3; after 1.5 s plays motion 0xB00000 and settles to the floor; after 2 s recovers. */
#pragma dont_inline off
void fn_1_DE4C(M749PLAYER *thisP)
{
    f32 target;

    thisP->mode = 3;
    thisP->unk70 = 1;
    thisP->unk64 += 0.016666666666666666;
    if (!(thisP->unk64 < 1.5f)) {
        fn_1_D930(thisP, 0xB00000, FALSE, FALSE, 8.0f);
        target = -(100.0f + fn_1_2669C((M784CHROBJ *)&thisP->chr));
        thisP->pos.y = thisP->pos.y + 0.13333333333333333 * (target - thisP->pos.y);
        if (!(thisP->unk64 < 2.0f)) {
            thisP->unk70 = 0;
            M784_SET_CB(thisP->state, lbl_1_data_600);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline reset
/* fn_1_DFBC <- m725DLL:fn_1_F14 (100%) */
/* Marks the object for deletion on the next update. */
void fn_1_DFBC(M725SHOT *thisP)
{
    ((M725PLAYER *)thisP)->out = 1;
}

/* fn_1_DFC8 <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_DFC8 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_DFC8(void)
{
}

/* Player state "stand": steers to the neighbouring cell in the pressed direction; A pressed on a cell starts the dive. */
void fn_1_DFCC(M749PLAYER *thisP)
{
    M749INPUT *in2;
    u32 held;
    M749BOARD *b3;
    u32 stk;
    u8 occupied;
    M749INPUT *in;
    M749BOARD *b;
    M749BOARD *b2;
    Vec dir;
    Vec res;
    f32 target;

    in = thisP->input;
    in2 = in;
    fn_1_0(in2);
    held = in2->held;
    stk = in2->stk;
    b = lbl_1_bss_0;
    b2 = b;
    b3 = b2;
    if ((held & 0x100) == 0 && stk != 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        if ((stk & 8) != 0) {
            dir.z = -150.0f;
        }
        if ((stk & 4) != 0) {
            dir.z = 150.0f;
        }
        if ((stk & 1) != 0) {
            dir.x = -150.0f;
        }
        if ((stk & 2) != 0) {
            dir.x = 150.0f;
        }
        res = fn_1_7168(b3, &thisP->pos, &dir, 1);
        thisP->pos.x = res.x;
        thisP->pos.y = res.y;
        thisP->pos.z = res.z;
    }
    thisP->mode = 0;
    thisP->cell = fn_1_6CD8(b3, &thisP->pos);
    occupied = fn_1_6DD4(b3, thisP->playerNo, thisP->cell);
    if ((held & 0x100) != 0) {
        if (occupied == 1) {
            fn_1_6BC4(b3, thisP->playerNo);
            M784_SET_CB(thisP->state, lbl_1_data_60C);
        } else {
            M784_SET_CB(thisP->state, lbl_1_data_618);
        }
    } else {
        target = -(100.0f + fn_1_2669C((M784CHROBJ *)&thisP->chr));
        thisP->pos.y = thisP->pos.y + 0.06666666666666667 * (target - thisP->pos.y);
    }
}

/* Player state "decide": takes the pending target if it is this player and nobody else stands on the cell. */
void fn_1_E22C(M749PLAYER *thisP)
{
    M749BOARD *b3;
    s32 pend;
    u8 occupied;
    M749BOARD *b;
    M749BOARD *b2;

    b = lbl_1_bss_0;
    b2 = b;
    b3 = b2;
    occupied = fn_1_6D5C(b3, thisP->playerNo, thisP->cell);
    pend = fn_1_6BE4(b3);
    if (pend != thisP->playerNo || pend == -1 || occupied == 1) {
        M784_SET_CB(thisP->state, lbl_1_data_624);
    } else {
        fn_1_6C64(b3);
        M784_SET_CB(thisP->state, lbl_1_data_630);
    }
}

/* Player state "enter cell": if free, sets mode 1, starts the sparkles and the sound. */
void fn_1_E32C(M749PLAYER *thisP)
{
    M749BOARD *b3;
    u8 occupied;
    M749BOARD *b;
    M749BOARD *b2;
    Vec v;

    b = lbl_1_bss_0;
    b2 = b;
    b3 = b2;
    occupied = fn_1_6D5C(b3, thisP->playerNo, thisP->cell);
    if (occupied == 1) {
        M784_SET_CB(thisP->state, lbl_1_data_63C);
    } else {
        v = thisP->pos;
        v.y = 0.0f;
        thisP->mode = 1;
        fn_1_2EE4(thisP->sparkle, &v);
        fn_1_1109C(1, 0x674, &thisP->pos);
        M784_SET_CB(thisP->state, lbl_1_data_648);
    }
}

/* Player state "hold": eases to the standing height; when the A button is released goes to mode 2. */
void fn_1_E450(M749PLAYER *thisP)
{
    M749INPUT *in2;
    u32 held;
    M749INPUT *in;
    f32 target;

    in = thisP->input;
    in2 = in;
    fn_1_0(in2);
    held = in2->held;
    target = lbl_1_rodata_70C[thisP->charNo];
    thisP->pos.y = thisP->pos.y + 0.13333333333333333 * (target - thisP->pos.y);
    thisP->unk60++;
    if ((held & 0x100) == 0) {
        thisP->mode = 2;
        fn_1_1109C(1, 0x675, &thisP->pos);
        M784_SET_CB(thisP->state, lbl_1_data_654);
    }
}

/* Player state "sink": the player sinks below the floor; when low enough goes to the next state. */
void fn_1_E55C(M749PLAYER *thisP)
{
    f32 target;

    target = -(100.0f + fn_1_2669C((M784CHROBJ *)&thisP->chr));
    thisP->pos.y = thisP->pos.y + 0.13333333333333333 * (target - thisP->pos.y);
    if (!(thisP->pos.y > 10.0f + -target)) {
        M784_SET_CB(thisP->state, lbl_1_data_660);
    }
}

/* Player state "intro": after 1.5 s warns (effect and sound), then sparkles, then sinks to the floor. */
#pragma dont_inline off
#pragma inline_max_size(100)
void fn_1_E630(M749PLAYER *thisP)
{
    Vec v;
    f32 target;

    switch (thisP->unk6C) {
    case 0:
        if (thisP->unk68 < 1.5f) {
            break;
        }
        thisP->unk68 = 0.0f;
        CharModelVoiceFlagSet(thisP->charNo, 1);
        CharEffectWarnCreate(thisP->charNo, fn_1_2669C((M784CHROBJ *)&thisP->chr) - 30.000002f);
        CharFXPlay(thisP->charNo, 0x204);
        fn_1_D930(thisP, 0xB00000, FALSE, FALSE, 8.0f);
        thisP->unk6C++;
    case 1:
        if (thisP->unk68 < 0.5f) {
            break;
        }
        fn_1_D930(thisP, 0xB00000, FALSE, FALSE, 8.0f);
        v = thisP->pos;
        v.y = 0.0f;
        fn_1_2EE4(thisP->sparkle, &v);
        thisP->unk6C++;
    case 2:
        target = -(100.0f + fn_1_2669C((M784CHROBJ *)&thisP->chr));
        thisP->pos.y = thisP->pos.y + 0.5333333333333333 * (target - thisP->pos.y);
        if (thisP->pos.y > 10.0f + -target) {
            break;
        }
        M784_SET_CB(thisP->state, lbl_1_data_66C);
        thisP->unk6C++;
        break;
    }
    thisP->unk68 += 0.016666666666666666;
}
#pragma dont_inline reset
#pragma inline_max_size(512) /* back to the default */

/* fn_1_E8D4 <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_E8D4 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_E8D4(void)
{
}

/* fn_1_E8D8 <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_E8D8 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_E8D8(void)
{
}

#pragma dont_inline off
/* Player state "reset" (player 0 only): back on the first cell, standing, motion 0xB00017. */
void fn_1_E8DC(M749PLAYER *thisP)
{
    Vec c;
    Vec **cells;
    Vec *cp;
    M749BOARD *b3;
    M749BOARD *b;
    M749BOARD *b2;

    if (thisP->playerNo == 0) {
        b = lbl_1_bss_0;
        b2 = b;
        b3 = b2;
        cells = &b3->cells;
        cp = *cells;
        c = *cp;
        thisP->pos.x = c.x;
        thisP->pos.y = c.y;
        thisP->pos.z = c.z;
        thisP->unk68 = 0.0f;
        thisP->unk6C = 0;
        thisP->pos.y = lbl_1_rodata_70C[thisP->charNo];
        fn_1_D930(thisP, 0xB00017, FALSE, FALSE, 8.0f);
        M784_SET_CB(thisP->state, lbl_1_data_678);
    }
}
#pragma dont_inline reset

void fn_1_EA30(M749PLAYER *thisP)
{
    CharModelVoiceFlagSet(thisP->charNo, 1);
    M784_SET_CB(thisP->state, lbl_1_data_684);
}

#pragma dont_inline off
/* fn_1_EAA0 <- m725DLL:fn_1_A894 (100%) */
void fn_1_EAA0(M725PLAYER *thisP)
{
    M784_SET_CB(*(PTMF *)((u8 *)thisP + 0x90), lbl_1_data_690);
}

/* Result placement: winners line up in front (x spread by the winner count), the others line up at the side. */
#pragma dont_inline off
#pragma inline_max_size(100)
void fn_1_EAE4(M749PLAYER *thisP)
{
    M749BOARD *b3;
    s32 n;
    M749SCORES *sc3;
    M749BOARD *b;
    M749BOARD *b2;
    M749SCORES *sc;
    M749SCORES *sc2;
    s32 nw;
    u8 win;
    f32 off;
    double x;
    double x2;

    if (lbl_1_bss_88 == 0) {
        lbl_1_bss_84 = 0;
        lbl_1_bss_88 = 1;
    }
    if (lbl_1_bss_90 == 0) {
        lbl_1_bss_8C = 0;
        lbl_1_bss_90 = 1;
    }
    b = lbl_1_bss_0;
    b2 = b;
    b3 = b2;
    sc = lbl_1_bss_24;
    sc2 = sc;
    sc3 = sc2;
    nw = b3->nWinners;
    n = nw;
    win = 0;
    if (n != 4) {
        win = fn_1_6B78(b3, thisP->playerNo);
    } else if (fn_1_F8F4(sc3, 0) > 0) {
        win = 1;
    } else {
        win = 0;
    }
    if (win == 1) {
        off = 0.5f * (100.0f * (1.5f * (f32)-(n - 1)));
        x = off + 100.0f * (1.5f * (f32)lbl_1_bss_8C);
        thisP->pos.x = x;
        thisP->pos.y = 0.0f;
        thisP->pos.z = 220.0f;
        lbl_1_bss_8C++;
    } else {
        CharModelVoiceFlagSet(thisP->charNo, 1);
        x2 = 600.0f + 100.0f * (2.0f * (f32)lbl_1_bss_84);
        thisP->pos.x = x2;
        thisP->pos.y = 0.0f;
        thisP->pos.z = 0.0f;
        lbl_1_bss_84++;
    }
    fn_1_D930(thisP, 0xB00000, TRUE, FALSE, 8.0f);
    fn_1_21D38(thisP->halo, 1);
    fn_1_22790((M784MODELREC *)&thisP->chr.ch);
}
#pragma inline_max_size(512) /* back to the default */
#pragma dont_inline reset

/* Result pose: winners (or everyone when all four tie with a score) get the win pose, the others the lose pose. */
#pragma dont_inline off
void fn_1_EE2C(M749PLAYER *thisP)
{
    M749BOARD *b3;
    s32 n;
    M749SCORES *sc3;
    u8 win;
    M749BOARD *b;
    M749BOARD *b2;
    s32 nw;
    M749SCORES *sc;
    M749SCORES *sc2;

    b = lbl_1_bss_0;
    b2 = b;
    b3 = b2;
    nw = b3->nWinners;
    n = nw;
    sc = lbl_1_bss_24;
    sc2 = sc;
    sc3 = sc2;
    if (n != 4) {
        win = fn_1_6B78(b3, thisP->playerNo);
        if (win == 1) {
            fn_1_DA14(thisP, 1, 0);
        } else {
            fn_1_DA14(thisP, 0, 0);
        }
    } else if (fn_1_F8F4(sc3, 0) > 0) {
        fn_1_DA14(thisP, 1, 0);
    } else {
        fn_1_DA14(thisP, 0, 0);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_F108 <- m725DLL:fn_1_B498 (99%) */
/* Controller holder dtor: virtual delete of the controller, then itself. */
#pragma cplusplus on
class M749CtrlV {
public:
    virtual ~M749CtrlV();
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma auto_inline off
#pragma cplusplus on
extern "C" CTRLHOLDER *fn_1_F108(register CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M749CtrlV *)self->ctrl;
        if (del > 0) {
            fn_1_13F2C(self);
        }
    }
    return self;
}
#pragma cplusplus off
#pragma auto_inline reset
#pragma dont_inline on

/* fn_1_F184 <- m782DLL:fn_1_89D0 (100%) */
/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_F184(M782BCAST *b, M784BOUND *bound, s32 key)
{
    M784FUNCTOR *p = fn_1_13E2C(0x14);

    if (p != 0) {
        M784FUNCTOR *f = p;
        M784FUNCTOR *t;

        f->vtbl = &lbl_1_data_110;
        f->vtbl = &lbl_1_data_6AC;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_1CB30(b, p, key);
}

#pragma dont_inline off
/* fn_1_F234 <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_F234(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = &lbl_1_data_6AC;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_110;
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_F2A0 <- m782DLL:fn_1_8AEC (100%) */
void fn_1_F2A0(register M784FUNCTOR *fp, register void *ap)
{
    register M784FUNCTOR *f = fp;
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

/* fn_1_F2EC <- m725DLL:fn_1_28400 (100%) */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_F2EC(void)
{
    lbl_1_bss_78 = fn_1_5BF0(2);
    lbl_1_bss_7C = (s32)fn_1_5BDC(3.5);
    lbl_1_bss_80 = (s32)fn_1_5BDC(3.5);
}

/* Score display ctor: one score box and one MgTimer per player at the four screen corners. */
#pragma inline_max_size(64)
#pragma dont_inline off
#pragma cplusplus on
M749SCORES *fn_1_F36C(M749SCORES *self)
{
    M749BOARD *b;
    M749BOARD *b2;
    M749BOARD *b3;
    M749PLAYER *pl;
    M749PLAYER *pl2;
    void **slot;
    u8 *base;
    void *p;
    void *p2;
    f32 x;
    f32 y;
    f32 half;
    f32 tx;
    s32 i;

    fn_1_1D62C((M783OBJ *)self, 0);
    base = (u8 *)&self->box;
    if (base != 0) {
        base -= 0x10;
    }
    lbl_1_bss_24 = (M749SCORES *)base;
    *(void ***)((u8 *)self + 8) = lbl_1_data_6C0;
    __construct_array(self->box, fn_1_F980, fn_1_F904, 4, 4);
    b = lbl_1_bss_0;
    b2 = b;
    b3 = b2;
    for (i = 0; i < 4; i++) {
        pl = b3->players[i];
        pl2 = pl;
        slot = &self->box[i];
        p = fn_1_13E2C(0x2C);
        if (p != 0) {
            p = fn_1_278BC(p, 0x58, 0x30, M749PlayerCharNo(pl2));
        }
        p2 = p;
        if (*slot != p2) {
            delete (M749InputV *)*slot;
            *slot = p2;
        }
        x = (i & 1) != 0 ? 576.0f : 0.0f;
        y = i / 2 != 0 ? 480.0f : 0.0f;
        fn_1_27CEC(M749SlotGet(slot), x, y);
        fn_1_280A4(M749SlotGet(slot), i);
        half = (f32)(fn_1_27C7C(M749SlotGet(slot)) - 0x58) / 2.0f;
        tx = 12.0f + (40.0f + (half + fn_1_27B58(M749SlotGet(slot))));
        self->timer[i] = MgTimerCreate(2);
        MgTimerParamSet(self->timer[i], 0, 0, 0);
        MgTimerPosSet(self->timer[i], tx, 8.0f + fn_1_27B50(M749SlotGet(slot)));
        MgTimerColorSet(self->timer[i], 255, 216, 21);
        MgScoreBoxDispSet(*(s16 *)((u8 *)self->timer[i] + 0x48), 0);
        *(s32 *)((u8 *)self->timer[i] + 0x1C) = 0;
        self->score[i] = 0;
    }
    fn_1_F810(self);
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_max_size(512)

M749SCORES *fn_1_F6C8(M749SCORES *thisP, s16 del)
{
    if (thisP != 0) {
        s32 i;

        *(void ***)((u8 *)thisP + 8) = lbl_1_data_6C0;
        for (i = 0; i < 4; i++) {
            MgTimerKill(thisP->timer[i]);
        }
        __destroy_arr(thisP->box, fn_1_F904, 4, 4);
        if ((u8 *)thisP + 0x10 != 0) {
            lbl_1_bss_24 = 0;
        }
        fn_1_1D708(thisP, 0);
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_F78C <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_F78C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_F78C(void)
{
}

/* Shows all four score boxes and switches the four timers on. */
void fn_1_F790(M749SCORES *s)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        void *box = s->box[i];

        fn_1_280E4(box, 1.0f);
        MgTimerModeOnSet(s->timer[i], 0);
    }
}

/* Hides all four score boxes and the timer records. */
void fn_1_F810(M749SCORES *s)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        void *box = s->box[i];

        fn_1_280E4(box, 0.0f);
        MgTimerRecordDispOff(s->timer[i]);
    }
}

void fn_1_F88C(M749SCORES *s, s32 idx, s32 value)
{
    MgTimerParamSet(s->timer[idx], value, 0, 0);
    s->score[idx] = value;
}

s32 fn_1_F8F4(M749SCORES *s, s32 i)
{
    return s->score[i];
}

#pragma dont_inline on
/* fn_1_F904 <- m725DLL:fn_1_B498 (99%) */
/* Controller holder dtor: virtual delete of the controller, then itself. */
#pragma dont_inline off
#pragma auto_inline off
#pragma cplusplus on
extern "C" CTRLHOLDER *fn_1_F904(register CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M749CtrlV *)self->ctrl;
        if (del > 0) {
            fn_1_13F2C(self);
        }
    }
    return self;
}
#pragma cplusplus off
#pragma auto_inline reset
#pragma dont_inline on

/* fn_1_F980 <- m725DLL:fn_1_234B0 (100%) */
/* fn_1_F980 <- m784DLL:fn_1_19C50 (100%) */
void fn_1_F980(void *alloc, void *elem)
{
    fn_1_F9AC(alloc, 0);
}

/* fn_1_F9AC <- m725DLL:fn_1_30CA4 (100%) */
/* Shown bitmap of the record's sprite data. */
void fn_1_F9AC(M708SPRQ *thisP, s32 bmp)
{
    thisP->id = bmp;
}

/* fn_1_F9B4 <- m725DLL:fn_1_31404 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_F9B4(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_24 = NULL;
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_FA10 <- m725DLL:fn_1_1746C (100%) */
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_FA10(u16 mask)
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

/* fn_1_FA74 <- m725DLL:fn_1_174D0 (100%) */
/* fn_1_FA74 <- m784DLL:fn_1_BCB4 (100%) */
M784SNDVIEW *fn_1_FA74(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_6D0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_6D0;
}

/* fn_1_FAD8 <- m725DLL:fn_1_17534 (100%) */
/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_FAD8(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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

/* fn_1_FC2C <- m725DLL:fn_1_17688 (100%) */
/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s16 fn_1_FC2C(f32 dist)
{
    M784RANGE *r = &lbl_1_data_790;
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
    v = (f32)r->lo + t * (f32)(r->hi - r->lo);
    return v;
}

/* fn_1_FD20 <- m725DLL:fn_1_1777C (100%) */
/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_FD20(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

/* fn_1_FE10 <- m725DLL:fn_1_1786C (100%) */
/* fn_1_FE10 <- m784DLL:fn_1_C050 (100%) */
s32 fn_1_FE10(s32 id)
{
    return HuAudFXPlay(id);
}

/* fn_1_FE38 <- m725DLL:fn_1_17894 (100%) */
/* fn_1_FE38 <- m784DLL:fn_1_C078 (100%) */
void fn_1_FE38(s32 id)
{
    HuAudFXStop(id);
}

/* fn_1_FE60 <- m725DLL:fn_1_178BC (100%) */
/* Sets the distance range table (data_710). */
void fn_1_FE60(s32 lo, s32 hi, f32 far, f32 near)
{
    M784RANGE *r = &lbl_1_data_790;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

#pragma dont_inline reset
/* fn_1_FE8C <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_FE8C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_FE8C(void)
{
}

#pragma dont_inline off
/* fn_1_FE90 <- m725DLL:fn_1_178EC (100%) */
/* Sets the view entries of every camera bit in mask. */
void fn_1_FE90(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M784SNDVIEW *v;
    s32 i;

    v = lbl_1_data_6D0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* fn_1_FEF0 <- m725DLL:fn_1_1794C (100%) */
/* View layouts by player count / split mode. */
void fn_1_FEF0(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_FE90(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_FE90(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_FE90(1, 0x30, 0x40, 0.59999996f);
        fn_1_FE90(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_FE90(5, 0x30, 0x40, 1.2f);
        fn_1_FE90(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_FE90(1, 0x30, 0x38, 0.29999998f);
        fn_1_FE90(2, 0x38, 0x40, 0.29999998f);
        fn_1_FE90(4, 0x40, 0x48, 0.29999998f);
        fn_1_FE90(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* fn_1_10318 <- m725DLL:fn_1_17D74 (100%) */
/* Volume of a sound for a position seen by the cameras in mask. */
s16 fn_1_10318(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_FA10(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_FC2C(PSVECMag(&d));
}

/* fn_1_1049C <- m725DLL:fn_1_17EF8 (100%) */
/* fn_1_1049C <- m784DLL:fn_1_C6DC (100%) */
s16 fn_1_1049C(u16 mask, Vec *pos)
{
    M784SNDVIEW *view = fn_1_FA74(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_FA10(mask), view);
    return fn_1_FD20(&out.x, (s32 *)view);
}

/* fn_1_10734 <- m725DLL:fn_1_18190 (97%) */
/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_10734(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_FA74(mask);
    dist = M784_Proj(pos, &out, fn_1_FA10(mask), view);
    *vol = fn_1_FC2C(dist);
    *pan = fn_1_FD20(&out.x, (s32 *)view);
}

/* fn_1_10B14 <- m725DLL:fn_1_18570 (92%) */
/* fn_1_10B14 <- m784DLL:fn_1_CD54 (92%) */
void fn_1_10B14(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_1049C(mask, pos));
}

/* fn_1_10DD4 <- m725DLL:fn_1_18830 (92%) */
/* fn_1_10DD4 <- m784DLL:fn_1_D014 (92%) */
void fn_1_10DD4(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_1049C(mask, pos), delay);
}

/* fn_1_1109C <- m725DLL:fn_1_18AF8 (94%) */
/* fn_1_1109C <- m784DLL:fn_1_D2DC (94%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1109C {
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
extern "C" CameraSoundParam lbl_1_data_6D0[16];
extern "C" SoundVolumeCurve lbl_1_data_790;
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
    CameraSoundParam *param = lbl_1_data_6D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_6D0;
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
    SoundVolumeCurve *param = &lbl_1_data_790;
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
extern "C" void fn_1_1109C(u16 mask, s32 id, const Vec *source)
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

/* fn_1_11494 <- m725DLL:fn_1_18EF0 (97%) */
/* fn_1_11494 <- m784DLL:fn_1_D6D4 (97%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_11494 {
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
extern "C" CameraSoundParam lbl_1_data_6D0[16];
extern "C" SoundVolumeCurve lbl_1_data_790;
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
    CameraSoundParam *param = lbl_1_data_6D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_6D0;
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
    SoundVolumeCurve *param = &lbl_1_data_790;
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
extern "C" void fn_1_11494(u16 mask, s32 id, const Vec *source, u16 delay)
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

/* fn_1_11894 <- m725DLL:fn_1_192F0 (92%) */
/* fn_1_11894 <- m784DLL:fn_1_DAD4 (92%) */
s16 fn_1_11894(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_1049C(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

/* fn_1_11B64 <- m725DLL:fn_1_195C0 (92%) */
/* fn_1_11B64 <- m784DLL:fn_1_CD54 (voice variant) */
void fn_1_11B64(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_1049C(mask, pos));
}

/* fn_1_11E24 <- m725DLL:fn_1_19880 (100%) */
/* fn_1_11E24 <- m784DLL:fn_1_E064 (100%) */
s32 fn_1_11E24(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_FA10(mask);
    Vec d;
    s16 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_FC2C(PSVECMag(&d));
    return HuAudFXVolSet(id, (s32)vol) == 0;
}

/* fn_1_11FC4 <- m725DLL:fn_1_19A20 (99%) */
/* fn_1_11FC4 <- m784DLL:fn_1_E204 (99%) */
void fn_1_11FC4(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_FA10(mask);
    Vec d;
    s16 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_FC2C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, (s32)vol);
}

/* fn_1_1215C <- m725DLL:fn_1_19BB8 (92%) */
/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1215C {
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
extern "C" CameraSoundParam lbl_1_data_6D0[16];
extern "C" SoundVolumeCurve lbl_1_data_790;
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
    CameraSoundParam *param = lbl_1_data_6D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_6D0;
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
    SoundVolumeCurve *param = &lbl_1_data_790;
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
extern "C" void fn_1_1215C(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_125A8 <- m725DLL:fn_1_1A004 (100%) */
/* fn_1_125A8 <- m784DLL:fn_1_E7E8 (100%) */
s32 fn_1_125A8(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

/* fn_1_125E0 <- m725DLL:fn_1_1A29C (98%) */
/* fn_1_125E0 <- m708DLL:fn_1_ACD0 (98%) */
void fn_1_125E0(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_98;

    if (m == 0) {
        u8 cmp[2];
        SPRCACHE *self;
        SPRCACHE *n;

        n = fn_1_13E2C(0x10);

        if (n != 0) {
            self = n;
            lbl_1_bss_98 = self;
            base = self;
            fn_1_1338C(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
/* fn_1_12660 <- m725DLL:fn_1_254B4 (100%) */
/* fn_1_12660 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_12660(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_12F20((FNSET *)m, (FNNODE *)*q);
            }
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

/* fn_1_126E4 <- m725DLL:fn_1_1A31C (100%) */
/* fn_1_126E4 <- m784DLL:fn_1_FD30 (100%) */
void fn_1_126E4(void)
{
    SPRCACHE *t = lbl_1_bss_98;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_12F20((FNSET *)m, (FNNODE *)*q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_98 = NULL;
        }
        fn_1_13F2C(m);
    }
}

/* fn_1_12780 <- m725DLL:fn_1_1A1DC (99%) */
/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_12780(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_98;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    (SPRNODE *)fn_1_12E14((SPRNODE_781 * *)(&it.n), (SPRCACHE_781 *)m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(TREEPAIR *)fn_1_12CEC((REGMAP *)((SPRCACHE *)((REGMAP *)m)), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
/* fn_1_12840 <- m725DLL:fn_1_1A29C (98%) */
/* fn_1_12840 <- m708DLL:fn_1_ACD0 (98%) */
void fn_1_12840(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_98;

    if (m == 0) {
        u8 cmp[2];
        SPRCACHE *self;
        SPRCACHE *n;

        n = fn_1_13E2C(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_98 = self;
            base = self;
            fn_1_1338C(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
/* fn_1_128C0 <- m725DLL:fn_1_1A31C (100%) */
/* fn_1_128C0 <- m784DLL:fn_1_FD30 (100%) */
void fn_1_128C0(void)
{
    SPRCACHE *t = lbl_1_bss_98;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_12F20((FNSET *)m, (FNNODE *)*q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_98 = NULL;
        }
        fn_1_13F2C(m);
    }
}

/* fn_1_1295C <- m725DLL:fn_1_1A3B8 (97%) */
/* fn_1_1295C <- m784DLL:fn_1_FDCC (97%) */
void fn_1_1295C(s32 *ids, s32 count)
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
        a = lbl_1_bss_98;
        b = a;
        m = b;
        m2 = m;
        fn_1_12E14((SPRNODE_781 **)&it.n, (SPRCACHE_781 *)m2, &k);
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
            vp = (ANIMDATA **)&fn_1_12CEC((REGMAP *)m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

/* fn_1_12A4C <- m725DLL:fn_1_1A4A8 (97%) */
/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_12A4C(s32 id)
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
        SPRCACHE *a = lbl_1_bss_98;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_12E14((SPRNODE_781 **)&it.n, (SPRCACHE_781 *)m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&fn_1_12CEC((REGMAP *)m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

/* fn_1_12B28 <- m725DLL:fn_1_1A584 (98%) */
/* fn_1_12B28 <- m784DLL:fn_1_FF98 (98%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_12B28 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_12E14(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_12CEC(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_12E14(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_12CEC(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_98;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_98;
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
extern "C" void fn_1_12B28(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_12C70 <- m725DLL:fn_1_25538 (100%) */
/* fn_1_12C70 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_12C70(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_12F20((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

/* fn_1_12CEC <- m725DLL:fn_1_1A748 (87%) */
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_12CEC {
extern "C" __int_map::node *fn_1_133CC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_12CEC(__int_map *self, const s32 &key)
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
        return fn_1_133CC(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_12E14 <- m725DLL:fn_1_1A870 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_12E14 {
extern "C" __iterator fn_1_12E14(__int_map *self, const s32 &key)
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
/* fn_1_12F20 <- m725DLL:fn_1_25A38 (98%) */
/* fn_1_12F20 <- m784DLL:fn_1_17944 (98%) */
void fn_1_12F20(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_12F20(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_12F20(s, (c)->right);      }      fn_1_13B90(fn_1_13388(s), &(c)->key);      fn_1_13B68(fn_1_13380((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_12F20(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_12F20(s, (c)->right);      }      fn_1_13B90(fn_1_13388(s), &(c)->key);      fn_1_13B68(fn_1_13380((void *)((FNSET *)s)), (c), 1);      }      fn_1_13388(s);      fn_1_13380((void *)((FNSET *)s));      fn_1_13F2C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_12F20(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_12F20(s, (c)->right);      }      fn_1_13B90(fn_1_13388(s), &(c)->key);      fn_1_13B68(fn_1_13380((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_12F20(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_12F20(s, (c)->right);      }      fn_1_13B90(fn_1_13388(s), &(c)->key);      fn_1_13B68(fn_1_13380((void *)((FNSET *)s)), (c), 1);      }      fn_1_13388(s);      fn_1_13380((void *)((FNSET *)s));      fn_1_13F2C(b);      }      fn_1_13B64(s);      fn_1_13B60(&s->root);      fn_1_13F2C(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_12F20(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_12F20(s, (c)->right);      }      fn_1_13B90(fn_1_13388(s), &(c)->key);      fn_1_13B68(fn_1_13380((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_12F20(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_12F20(s, (c)->right);      }      fn_1_13B90(fn_1_13388(s), &(c)->key);      fn_1_13B68(fn_1_13380((void *)((FNSET *)s)), (c), 1);      }      fn_1_13388(s);      fn_1_13380((void *)((FNSET *)s));      fn_1_13F2C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_12F20(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_12F20(s, (c)->right);      }      fn_1_13B90(fn_1_13388(s), &(c)->key);      fn_1_13B68(fn_1_13380((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_12F20(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_12F20(s, (c)->right);      }      fn_1_13B90(fn_1_13388(s), &(c)->key);      fn_1_13B68(fn_1_13380((void *)((FNSET *)s)), (c), 1);      }      fn_1_13388(s);      fn_1_13380((void *)((FNSET *)s));      fn_1_13F2C(b);      }      fn_1_13B64(s);      fn_1_13B60(&s->root);      fn_1_13F2C(a);
    }
    (void)n;
    fn_1_13F2C(n);
}

/* fn_1_13380 <- m725DLL:fn_1_25E98 (100%) */
/* fn_1_13380 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_13380(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_13388 <- m725DLL:fn_1_25EA0 (100%) */
/* fn_1_13388 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_13388(void *p)
{
    return p;
}

/* fn_1_1338C <- m725DLL:fn_1_1ADE8 (100%) */
/* fn_1_1338C <- m784DLL:fn_1_107FC (100%) */
void fn_1_1338C(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_133CC <- m725DLL:fn_1_1AE28 (99%) */
/* fn_1_133CC <- m708DLL:fn_1_18118 (99%) */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_133CC {
extern "C" char lbl_1_data_7BB[];
extern "C" void fn_1_13534(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_7A0[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_7BB> __map_lbl_1_data_7BB;
extern "C" __map_lbl_1_data_7BB::node *fn_1_133CC(__map_lbl_1_data_7BB *self, __map_lbl_1_data_7BB::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_7A0);
    }
    __map_lbl_1_data_7BB::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_13534(added, self->root());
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
/* fn_1_13534 <- m725DLL:fn_1_1AF90 (95%) */
/* fn_1_13534 <- m781DLL:fn_1_68F4 (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_13534 {
extern "C" void fn_1_13A3C(__node_base *p, __node_base *&root);
extern "C" void fn_1_13974(__node_base *p, __node_base *&root);
extern "C" void fn_1_13534(__node_base *p, __node_base *root)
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
                    fn_1_13A3C(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_13974(p->parent->parent, root);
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
                    fn_1_13974(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_13A3C(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_13974 <- m725DLL:fn_1_1B3D0 (100%) */
/* Right rotation: the left child moves up. */
void fn_1_13974(SPRNODE_781 *x, SPRNODE_781 **root)
{
    SPRNODE_781 *y = x->left;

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
        SPRNODE_781 *p1 = SPR_PARR(x);

        if (x == p1->left) {
            SPRNODE_781 *p2 = SPR_PARR(x);

            p2->left = y;
        } else {
            SPRNODE_781 *p3 = SPR_PARR(x);

            p3->right = y;
        }
    }
    y->right = x;
    x->parent = (u32)y | (x->parent & 1);
}

/* fn_1_13A3C <- m725DLL:fn_1_1B498 (100%) */
/* Left rotation: the right child moves up. */
void fn_1_13A3C(SPRNODE_781 *x, SPRNODE_781 **root)
{
    SPRNODE_781 *y = x->right;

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
        SPRNODE_781 *p1 = SPR_PARR(x);

        if (x == p1->left) {
            SPRNODE_781 *p2 = SPR_PARR(x);

            p2->left = y;
        } else {
            SPRNODE_781 *p3 = SPR_PARR(x);

            p3->right = y;
        }
    }
    y->left = x;
    x->parent = (u32)y | (x->parent & 1);
}

/* fn_1_13B04 <- m725DLL:fn_1_31404 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_13B04(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_98 = NULL;
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_13B60 <- m725DLL:fn_1_26BE8 (100%) */
/* fn_1_13B60 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_13B60(void *p)
{
}

/* fn_1_13B64 <- m725DLL:fn_1_26BEC (100%) */
/* fn_1_13B64 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_13B64(void *p)
{
}

/* fn_1_13B68 <- m725DLL:fn_1_26BF8 (100%) */
/* fn_1_13B68 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_13B68(void *alloc, void *p, s32 n)
{
    fn_1_13F2C(p);
}

/* fn_1_13B90 <- m725DLL:fn_1_26C20 (100%) */
/* fn_1_13B90 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_13B90(void *alloc, void *p)
{
}

/* fn_1_13B94 <- m725DLL:fn_1_1B5F0 (100%) */
/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_13B94(s32 size)
{
    void *p;

    switch (lbl_1_rodata_888) {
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

/* fn_1_13C18 <- m725DLL:fn_1_1B674 (100%) */
/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_13C18(void)
{
    if (lbl_1_bss_A0 == 0) {
        s32 size = lbl_1_rodata_4E8;
        void *mem;

        switch (lbl_1_rodata_888) {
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
            lbl_1_bss_A0 = fn_1_14088(m2, size);
        }
    }
}

/* fn_1_13CE4 <- m725DLL:fn_1_1B7C8 (100%) */
/* Test a ptmf for non-null. */
asm int fn_1_13CE4(PTMF *d)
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

/* fn_1_13D14 <- m725DLL:fn_1_1B7F8 (100%) */
/* Compare two ptmfs. */
asm int fn_1_13D14(void)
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

/* fn_1_13D50 <- m725DLL:fn_1_1B868 (100%) */
/* fn_1_13D50 <- m784DLL:fn_1_111F4 (100%) */
asm void fn_1_13D50(void)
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

/* fn_1_13D84 <- m725DLL:fn_1_1B868 (100%) */
/* fn_1_13D84 <- m784DLL:fn_1_111F4 (100%) */
asm void fn_1_13D84(void)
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

/* __ptmf_scall <- m725DLL:fn_1_1B89C (100%) */
/* Member call thunk. */
asm void __ptmf_scall(void)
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

/* fn_1_13DE0 <- m725DLL:fn_1_1B8C4 (100%) */
/* fn_1_13DE0 <- m784DLL:fn_1_11250 (100%) */
asm void fn_1_13DE0(void)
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

/* fn_1_13E08 <- m725DLL:fn_1_1B8EC (100%) */
/* Binds a ptmf to an object adjustment. */
PTMF *fn_1_13E08(s32 adj, PTMF *src, PTMF *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* fn_1_13E2C <- m725DLL:fn_1_1B910 (100%) */
/* ---- operator new / delete on the free-list heap ---- */

void *fn_1_13E2C(u32 size)
{
    void *p;

    if (lbl_1_bss_A0 == 0) {
        fn_1_13C18();
    }
    p = fn_1_14278(lbl_1_bss_A0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7D8, lbl_1_data_7E4, 0x20);
    return p;
}

/* fn_1_13EAC <- m725DLL:fn_1_1B990 (100%) */
/* fn_1_13EAC <- m781DLL:fn_1_11024 (100%) */
void *fn_1_13EAC(u32 size)
{
    void *ptr;

    if (lbl_1_bss_A0 == 0) {
        fn_1_13C18();
    }
    ptr = fn_1_14278(lbl_1_bss_A0, size);
    (ptr != 0) ? (void)0 : __msl_assertion_failed((char *)lbl_1_data_7D8, (char *)lbl_1_data_7E4, 0x20);
    return ptr;
}

/* fn_1_13F2C <- m725DLL:fn_1_1BA10 (100%) */
/* fn_1_13F2C <- m784DLL:OpDelete (100%) */
void fn_1_13F2C(void *ptr)
{
    lbl_1_bss_A0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7EC, lbl_1_data_7E4, 0x26);
    fn_1_140D8(lbl_1_bss_A0, ptr);
}

/* fn_1_13F90 <- m725DLL:fn_1_1BA74 (100%) */
/* operator delete[]: same body as fn_1_13F2C. */
void fn_1_13F90(void *ptr)
{
    lbl_1_bss_A0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7EC, lbl_1_data_7E4, 0x26);
    fn_1_140D8(lbl_1_bss_A0, ptr);
}

#pragma dont_inline off
/* fn_1_13FF4 <- m725DLL:fn_1_1BAD8 (100%) */
/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_13FF4(OPHEAP *h, HEAPBLK *blk, s32 size)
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
/* fn_1_14088 <- m725DLL:fn_1_1BB6C (100%) */
/* fn_1_14088 <- m783DLL:fn_1_14CE8 (100%) */
OPHEAP *fn_1_14088(void *volatile mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_14200(h, (u8 *)h + 0xC, size);
    return h;
}

/* fn_1_140D8 <- m725DLL:fn_1_1BBBC (100%) */
/* fn_1_140D8 <- m783DLL:fn_1_14D38 (100%) */
void fn_1_140D8(OPHEAP *h, void *p)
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
        fn_1_141BC(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_141BC(h, blk);
    }
}

/* fn_1_141BC <- m725DLL:fn_1_1BCA0 (100%) */
/* fn_1_141BC <- m783DLL:fn_1_14E1C (100%) */
void fn_1_141BC(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

/* fn_1_14200 <- m725DLL:fn_1_1BCE4 (100%) */
/* fn_1_14200 <- m783DLL:fn_1_14E60 (100%) */
void fn_1_14200(OPHEAP *h, void *base0, s32 size)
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

/* fn_1_14278 <- m725DLL:fn_1_1BD5C (100%) */
/* fn_1_14278 <- m781DLL:fn_1_113F0 (100%) */
void *fn_1_14278(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_13FF4(h, fn_1_142E0(h, n), n);
}

#pragma dont_inline off
/* fn_1_142E0 <- m725DLL:fn_1_1BDC4 (100%) */
/* First fit search of the free list. */
HEAPBLK *fn_1_142E0(OPHEAP *h, s32 size)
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

#pragma dont_inline on
/* fn_1_14338 <- m725DLL:fn_1_1BE1C (100%) */
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_14338(M784LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1471C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
/* fn_1_143FC <- m725DLL:fn_1_1BEE0 (100%) */
/* fn_1_143FC <- m784DLL:fn_1_1186C (100%) */
void fn_1_143FC(M784LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1471C(look, &x, &y, &z);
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
/* fn_1_14654 <- m725DLL:fn_1_1C138 (100%) */
/* Rolls the up vector around the view direction. */
void fn_1_14654(M784LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* fn_1_146C0 <- m725DLL:fn_1_1C1A4 (100%) */
/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_146C0(M784LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1471C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* fn_1_1471C <- m725DLL:fn_1_1C200 (100%) */
/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_1471C(M784LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* fn_1_147C4 <- m725DLL:fn_1_1C2A8 (100%) */
/* Camera to world matrix. */
void fn_1_147C4(M784LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* fn_1_14818 <- m725DLL:fn_1_1C2FC (100%) */
/* Moves the camera by v given in view space. */
void fn_1_14818(M784LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_14880(look, &d);
}

/* fn_1_14880 <- m725DLL:fn_1_1C364 (100%) */
/* Translates position and target by d. */
void fn_1_14880(M784LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* fn_1_148D4 <- m725DLL:fn_1_1C3B8 (100%) */
/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_148D4(void *p)
{
#define LK ((M784LOOK *)p)
    LK->up.x = lbl_1_rodata_920;
    LK->up.y = lbl_1_rodata_924;
    LK->up.z = lbl_1_rodata_920;
    LK->pos.x = lbl_1_rodata_920;
    LK->pos.y = lbl_1_rodata_920;
    LK->pos.z = lbl_1_rodata_928;
    LK->target.x = lbl_1_rodata_920;
    LK->target.y = lbl_1_rodata_920;
    LK->target.z = lbl_1_rodata_920;
#undef LK
}

/* fn_1_14968 <- m725DLL:fn_1_1C44C (100%) */
/* Moves the camera to pos, dragging the target along. */
void fn_1_14968(M784LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* fn_1_149D4 <- m725DLL:fn_1_1C4B8 (100%) */
/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_149D4(M784LOOK *look, Vec *a, Vec *b, f32 t)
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

/* fn_1_14A8C <- m725DLL:fn_1_1C570 (100%) */
/* fn_1_14A8C <- m784DLL:fn_1_11EFC (100%) */
void fn_1_14A8C(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

/* fn_1_14ACC <- m725DLL:fn_1_1C5B0 (100%) */
/* fn_1_14ACC <- m784DLL:fn_1_11F3C (100%) */
void fn_1_14ACC(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

/* fn_1_14B0C <- m725DLL:fn_1_1C5F0 (100%) */
/* fn_1_14B0C <- m784DLL:fn_1_11F7C (100%) */
void fn_1_14B0C(M784LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

#pragma dont_inline off
/* fn_1_14B44 <- m725DLL:fn_1_1C628 (100%) */
/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_14B44(M784LOOK *look, void *b, M784VEC *list)
{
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
    fn_1_15058((M784SOLVE *)&s, (M784LOOK *)look, (void *)b, (M784VEC *)list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_13F2C(d);
    }
    fn_1_8904((M784VEC *)&s.a, 0);
    return res;
}

#pragma dont_inline on
/* fn_1_14C10 <- m725DLL:fn_1_1C6F4 (100%) */
/* fn_1_14C10 <- m784DLL:fn_1_12080 (100%) */
M784SOLVE *fn_1_14C10(M784SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_13F2C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_8904(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_13F2C(s);
        }
    }
    return s;
}

#pragma dont_inline reset
/* fn_1_14CDC <- m725DLL:fn_1_2CFA8 (100%) */
/* fn_1_14CDC <- m781DLL:fn_1_24E00 (100%) */
M784INTVEC *fn_1_14CDC(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13F2C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_14D70 <- m725DLL:fn_1_2D06C (100%) */
/* fn_1_14D70 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_14D70(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13F2C(d);
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_14DFC <- m725DLL:fn_1_1C8E0 (99%) */
/* Single target version of fn_1_11FB4. */
struct M749Vec_s;
typedef struct M749Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M749VEC;
typedef struct M749Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M749VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M749VEC b; /* f32[] sphere radii */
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
} M749SOLVE;
f32 fn_1_14DFC(M784LOOK *look, void *b, void *target)
{
    M749SOLVE s;
    M749VEC list;
    M749VEC *lp = &list;
    M749VEC *lp2;
    M749SOLVE *sp;
    M749VEC *va;
    M749VEC *va2;
    M749VEC *vb;
    M749VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_15D38((M784VEC *)lp2, 1, (s32 *)&target);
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
    fn_1_15058((M784SOLVE *)(&s), look, b, (M784VEC *)(&list));
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        fn_1_13F2C(d);
    }
    fn_1_8904((M784VEC *)(&s.a), 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        fn_1_13F2C(d2);
    }
    return ret;
}

#pragma dont_inline reset
/* fn_1_14F38 <- m725DLL:fn_1_2CFA8 (100%) */
/* fn_1_14F38 <- m781DLL:fn_1_24E00 (100%) */
M784INTVEC *fn_1_14F38(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13F2C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_14FCC <- m725DLL:fn_1_2D06C (100%) */
/* fn_1_14FCC <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_14FCC(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13F2C(d);
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_15058 <- m725DLL:fn_1_1CA1C (100%) */
/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_15058(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr)
{
    if (fn_1_150E8(s, look, arr) > 0) {
        fn_1_152B0((M784SOLVE *)s, (M784VPORT *)b);
        fn_1_15450((M784SOLVE *)s);
        fn_1_15728(s);
        fn_1_157FC(s, b);
        fn_1_15B0C(s, look);
    }
}

/* fn_1_150E8 <- m725DLL:fn_1_1CAAC (78%) */
/* Collects the sphere centers and radii into the solver and moves them into view space. */
typedef struct M749Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M749SPHERE;
typedef struct M749IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M749INTVEC;
s32 fn_1_150E8(M784SOLVE *s, M784LOOK *look, M784VEC *arr)
{
    f32 r;
    M749SPHERE **volatile ptmp;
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
    M749SPHERE *sp;
    M749SPHERE ***pd;
    M749SPHERE **pp;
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
    fn_1_89EC((M784INTVEC *)(&s->a));
    s->b.count = 0;
    fn_1_15F64(&s->a, cnt);
    fn_1_15E30(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M749SPHERE ***)&arr->data;
        ptmp = (M749SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_96C) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_82C8(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_4C84((M784INTVEC *)((M749INTVEC *)&s->b), (s32 *)dstB, 1, (s32 *)&r);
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
/* fn_1_152B0 <- m725DLL:fn_1_1CC74 (94%) */
/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_152B0 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_970; /* one half */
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
extern "C" void fn_1_152B0(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_970);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_15450 <- m725DLL:fn_1_1CE14 (87%) */
/* Bounding box (in view space at the nearest depth) of all spheres. */
#pragma optimization_level 0
static void **M751_VecBegin(M784VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_15450(M784SOLVE *s)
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
        if (dz < lbl_1_rodata_96C) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M783_Min2(s->xmin, p->x - ex);
        s->xmax = M784_Max2(s->xmax, p->x + ex);
        s->ymax = M784_Max2(s->ymax, p->y + ey);
        s->ymin = M783_Min2(s->ymin, p->y - ey);
    }
}
#pragma optimization_level 0
#pragma optimization_level reset

/* fn_1_15728 <- m725DLL:fn_1_1D0EC (100%) */
/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_15728(M784SOLVE *s)
{
    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M784_Max2(s->sx, s->sy);
}

/* fn_1_157FC <- m725DLL:fn_1_1D1C0 (100%) */
/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_157FC(M784SOLVE *s, void *b)
{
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
/* fn_1_15B0C <- m725DLL:fn_1_1D4D0 (100%) */
/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_15B0C(M784SOLVE *s, M784LOOK *look)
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

#pragma dont_inline off
/* fn_1_15BD4 <- m725DLL:fn_1_1D598 (100%) */
/* fn_1_15BD4 <- m741DLL:fn_1_129E4 (100%) */
void fn_1_15BD4(M784VPORT *v)
{
    v->w = lbl_1_rodata_980;
    v->h = lbl_1_rodata_984;
    v->mLeft = lbl_1_rodata_988;
    v->mRight = lbl_1_rodata_988;
    v->mTop = lbl_1_rodata_98C;
    v->mBottom = lbl_1_rodata_98C;
    v->fov = lbl_1_rodata_990;
    v->biasX = lbl_1_rodata_970;
    v->biasY = lbl_1_rodata_970;
}

#pragma dont_inline on
/* fn_1_15C68 <- m725DLL:fn_1_1D62C (100%) */
/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_15C68(M784VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_994 * v->fov, near, far, v->w / v->h);
}

/* fn_1_15CE0 <- m725DLL:fn_1_1D6A4 (100%) */
/* Reads the camera fov into the layout, converted to radians. */
void fn_1_15CE0(M784VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_998 * v->fov;
}

/* fn_1_15D38 <- m725DLL:fn_1_1D7B4 (94%) */
/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15D38 {
extern "C" char lbl_1_data_815[];
extern "C" char lbl_1_data_800[];
extern "C" void fn_1_15D38(__vector<u32, lbl_1_data_815> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_800);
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
/* fn_1_15E30 <- m725DLL:fn_1_1D8AC (93%) */
/* vector<int>::reserve. */
#pragma cplusplus on
namespace std {
namespace __fn_1_15E30 {
extern "C" char lbl_1_data_815[];
extern "C" char lbl_1_data_84C[];
extern "C" void fn_1_15E30(__vector<u32, lbl_1_data_815> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_84C);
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
/* fn_1_15F64 <- m725DLL:fn_1_1DFD4 (56%) */
/* vector<Vec>::reserve(n). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15F64 {
extern "C" char lbl_1_data_815[];
extern "C" char lbl_1_data_84C[];
extern "C" void fn_1_15F64(__vector<__vec3, lbl_1_data_815> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_84C);
        }
        __vector<__vec3, lbl_1_data_815> temporary(self->allocator_ref());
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

/* fn_1_16188 <- m784DLL:fn_1_14500 (100%) */
/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */
M784CHAR *fn_1_16188(M784CHAR *c, s32 id, s32 arg)
{
    fn_1_21A78((M784MODELREC *)c, id, arg);
    c->id = id;
    {
        M784VEC *m1 = &c->motions;
        M784VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

#pragma dont_inline off
/* fn_1_16214 <- m725DLL:fn_1_2E710 (100%) */
/* fn_1_16214 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_16214(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_17258(p, 0);
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_16274 <- m725DLL:fn_1_2E770 (100%) */
/* fn_1_16274 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_16274(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_17258((struct M784Vec_s *)((M725ICONVEC *)obj), 0);
        if (del > 0) {
            fn_1_13F2C(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_162CC <- m782DLL:fn_1_11D5C (100%) */
/* Char motion wrapper, empty state: no model, no char, empty cache. */
void fn_1_162CC(M784CHAR *c)
{
    M784CHAR *t = c;
    M784VEC *m;
    M784VEC *m2;

    t->model = -1;
    c->id = -1;
    m2 = &c->motions;
    m = m2;
    m->unk0 = 0;
    m->count = 0;
    m->data = NULL;
}

/* fn_1_16324 <- m784DLL:fn_1_146FC (94%) */
/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_16324 {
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
template <class First, class Second, class Result> class binder1st {
public:
    pointer_to_binary_function<First, Second, Result> op;
    First value;
    binder1st(const pointer_to_binary_function<First, Second, Result> &operation, const First first)
        : op(operation), value(first) {}
};
template <class First, class Second, class Result, class T>
inline binder1st<First, Second, Result> bind1st(
    const pointer_to_binary_function<First, Second, Result> &operation, const T &first)
{
    return binder1st<First, Second, Result>(operation, first);
}
typedef binder1st<s16, u32, void> MotionCleanup;
extern "C" void fn_1_16BA8(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_17258(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_21CF0(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_16324(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_16BA8(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_17258(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_21CF0(self, -1);
            }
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

/* fn_1_16438 <- m784DLL:fn_1_14810 (100%) */
void fn_1_16438(M784CHAR *c, s16 del, s32 id)
{
    fn_1_21CF0((M784MODELREC *)c, del);
    c->id = id;
}

/* fn_1_1647C <- m784DLL:fn_1_14854 (100%) */
/* Creates the char motion for key and caches it. */
void fn_1_1647C(M784CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M784MOTENT *pos;
    M784MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M784MOTENT *)*pd + c->motions.count;
    fn_1_16C20((struct M784IntVec_s *)&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* fn_1_1650C <- m784DLL:fn_1_148E4 (98%) */
/* Same for a list of keys. */
void fn_1_1650C(M784CHAR *c, u32 *keys, s32 n)
{
    u32 *p;
    u32 *end = keys + n;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        M784MOTENT *pos;
        M784MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M784MOTENT *)*pd + c->motions.count;
        fn_1_16C20((struct M784IntVec_s *)&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}

/* fn_1_165C4 <- m784DLL:fn_1_1499C (100%) */
/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
void fn_1_165C4(M784CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_16A14(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_21D70((M784MODELREC *)c, resetBits);
        fn_1_21D38((M784MODELREC *)c, setBits);
    }
}

/* fn_1_16694 <- m784DLL:fn_1_14A6C (100%) */
/* Blends into the motion for key unless it is already current or being shifted to. */
void fn_1_16694(void *model, s32 anim, f32 a, f32 b, s32 flags)
{
#define c ((M784CHAR *)model)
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
    mot = fn_1_16A14(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

/* fn_1_16784 <- m784DLL:fn_1_14B5C (100%) */
void fn_1_16784(M784CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_16A14(c, key), attr);
}

/* fn_1_167C0 <- m784DLL:fn_1_14B98 (100%) */
void fn_1_167C0(M784CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* fn_1_167FC <- m784DLL:fn_1_14BD4 (100%) */
/* Current motion time, or the shift time minus one frame while blending. */
f32 fn_1_167FC(M784CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_9E0;
    }
    return CharMotionTimeGet((s16)c->id);
}

/* fn_1_16868 <- m784DLL:fn_1_14C40 (100%) */
f32 fn_1_16868(M784CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

/* fn_1_1689C <- m784DLL:fn_1_14C74 (100%) */
u8 fn_1_1689C(M784CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

/* fn_1_168E0 <- m784DLL:fn_1_14CB8 (100%) */
s32 fn_1_168E0(M784CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

/* fn_1_1691C <- m784DLL:fn_1_14CF4 (99%) */
void fn_1_1691C(M784CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M782MODEL *)c)->id;

    Hu3DMotionOverlaySet(model, fn_1_16A14(c, key));
}

/* fn_1_16970 <- m784DLL:fn_1_14D48 (100%) */
void fn_1_16970(M784CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

/* fn_1_169B8 <- m784DLL:fn_1_14D90 (100%) */
void fn_1_169B8(M784CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* fn_1_16A00 <- m784DLL:fn_1_14DD8 (100%) */
/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_16A00(M784MOTENT *e, u32 key)
{
    return e->key == key;
}

/* fn_1_16A14 <- m784DLL:fn_1_14DEC (92%) */
/* Motion id for a key; creates and caches the char motion on first use. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_16A14 {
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

extern "C" void fn_1_16C20(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_16A00(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_13EC[];
extern "C" const char *lbl_1_data_10DC[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_16C20(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_16A14(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_16A00), dataNum));
    if (record == last) {
        printf(lbl_1_data_13EC, lbl_1_data_10DC[u16(dataNum)]);
        createCharacterMotion(character, dataNum);
        return character->motions.back().second;
    }
    return s32(record->second);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_16BA8 <- m783DLL:fn_1_1813C (100%) */
/* for_each(first, last, f): calls f(id, motion) for every cached motion. */
void fn_1_16BA8(M784MOTENT *it, M784MOTENT *last, M784KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

#pragma dont_inline off
/* fn_1_16C20 <- m781DLL:fn_1_150A4 (67%) */
/* vector<M784MOTENT>::insert(pos, n, value) from the MSL headers. */
#define M784_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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

void fn_1_16C20(M784INTVEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val)
{
    M784MOTENT *val2;
    M784MOTENT *end;
    M784MOTENT *p;
    M784MOTENT *p1;
    M784MOTENT *q1;
    M784MOTENT *q2;
    M784MOTENT *pf;
    M784MOTENT *r19;
    M784MOTENT *r18;
    M784MOTENT *r17;
    M784MOTENT *q;
    M784INTVEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M784MOTENT *volatile pe;
    volatile u32 newCount;
    M784MOTENT *volatile oldEnd;
    volatile u32 kk;
    M784INTVEC *volatile vp;
    M784INTVEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M784MOTENT *volatile bs;
    M784MOTENT *volatile bd;


    M784MOTENT *volatile rl1;
    M784MOTENT *volatile rl2;
    M784MOTENT *volatile rl3;
    void *volatile dl;
    M784MOTENT *volatile t_c0;
    M784MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M784INTVEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M784INTVEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M784MOTENT *volatile t_90;
    M784MOTENT *volatile t_8c;
    M784MOTENT *volatile t_88;
    M784MOTENT *volatile t_84;
    M784MOTENT *volatile t_80;
    M784MOTENT *volatile t_7c;
    M784MOTENT *volatile t_78;
    M784MOTENT *volatile t_74;
    M784MOTENT *volatile t_70;
    M784MOTENT *volatile t_6c;
    M784MOTENT *volatile t_68;
    M784MOTENT *volatile t_64;
    M784MOTENT *volatile t_60;
    M784INTVEC *volatile t_5c;
    M784INTVEC *volatile t_58;
    M784INTVEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M784MOTENT *volatile t_44;
    void **volatile t_40;
    M784MOTENT *volatile t_3c;
    M784MOTENT *volatile t_38;
    M784MOTENT *volatile t_34;
    M784MOTENT *volatile t_30;
    M784MOTENT *volatile t_2c;
    M784MOTENT *volatile t_28;
    M784MOTENT *volatile t_24;
    M784MOTENT *volatile t_20;
    M784MOTENT *volatile t_1c;
    M784MOTENT *volatile t_18;
    M784MOTENT *volatile t_14;
    M784MOTENT *volatile t_10;
    M784MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], (char *)lbl_1_data_1414);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = (void **)&v->data;
        t_90 = (M784MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M784_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M784_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M784_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
        nb1 = fn_1_13E2C(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_1431);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = (s32 *)nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = (M784MOTENT *)tmp.data;
        t_48 = (void **)&v->data;
        t_44 = *t_48;
        q = t_44;
        t_40 = (void **)&v->data;
        t_3c = (M784MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M784_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M784_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M784_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
            v->data = (s32 *)sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_172E4((M784VEC *)&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            fn_1_13F2C(dl);
        }
    }
}

#pragma dont_inline on
/* fn_1_17258 <- m725DLL:fn_1_23650 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_17258(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_172E4(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_13F2C(d);
        }
        if (del > 0) {
            fn_1_13F2C(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* fn_1_172E4 <- m725DLL:fn_1_236DC (95%) */
/* fn_1_172E4 <- m784DLL:fn_1_19E7C (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_172E4 {
extern "C" void fn_1_172E4(__vector<__words<2> > *self)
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
/* fn_1_17340 <- m725DLL:fn_1_1F048 (99%) */
/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
M784EVHUB *fn_1_17340(M784EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M784EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_1945C(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1C374((M784PQ *)&p->queue, &t2, (M784PQ *)&vec);
    fn_1_1B8F0(&vec, 0);
    lbl_1_bss_A8 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_A20;
    return p;
}

#pragma dont_inline off
/* fn_1_173F8 <- m725DLL:fn_1_1F100 (100%) */
/* fn_1_173F8 <- m784DLL:fn_1_158A0 (100%) */
void *fn_1_173F8(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1B8F0(p, 0);
            }
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_17460 <- m725DLL:fn_1_2E710 (100%) */
/* fn_1_17460 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_17460(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_1B8F0(p, 0);
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_174C0 <- m725DLL:fn_1_2E770 (100%) */
/* fn_1_174C0 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_174C0(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_1B8F0((struct M784Vec_s *)((M725ICONVEC *)obj), 0);
        if (del > 0) {
            fn_1_13F2C(obj);
        }
    }
    return obj;
}

/* fn_1_17518 <- m725DLL:fn_1_254B4 (100%) */
/* fn_1_17518 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_17518(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_18B28((struct M784EvMap_s *)((FNSET *)m), (struct M784EvNode_s *)((FNNODE *)*q));
            }
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_1759C <- m725DLL:fn_1_1F2A4 (100%) */
/* World/event class dtor. */
u8 *fn_1_1759C(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_A8 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1B8F0((M784VEC *)(p + 0x10), 0);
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

                    fn_1_18B28((struct M784EvMap_s *)p, (struct M784EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_17668 <- m725DLL:fn_1_1F370 (96%) */
/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17668 {
extern "C" void fn_1_1949C(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_19B3C(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_19A38(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_198FC(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_19B3C(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_19A38(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_1949C(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_198FC(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_1B598(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_18964(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_19308(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_18964(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_19308(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_17668(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_1B598(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_17814 <- m725DLL:fn_1_1F51C (100%) */
/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_17814(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1949C(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_178A8 <- m725DLL:fn_1_1F5B0 (100%) */
/* fn_1_178A8 <- m784DLL:fn_1_15D50 (100%) */
EVPAIR *fn_1_178A8(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1949C(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_1793C <- m725DLL:fn_1_1F644 (99%) */
/* Remove a listener functor from every key's set. */
void fn_1_1793C(EVMAP *m, M784FUNCTOR *f)
{
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;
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
    e1 = e2;
    end = e1;
    while (it != end) {
        pr = &it->pair;
        s = &pr->set;
        fn_1_188C8(s, &f);
        fn_1_18A70(&it);
    }
}

/* fn_1_179CC <- m725DLL:fn_1_1F6D4 (100%) */
/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_179CC(void *self)
{
    M784EVHUB *hub;

    lbl_1_bss_8 = self;
    hub = fn_1_13E2C(sizeof(M784EVHUB));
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
        fn_1_1945C(h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1C374((M784PQ *)&h->queue, (u8 *)&t2, (M784PQ *)&vec);
        fn_1_1B8F0(&vec, 0);
        lbl_1_bss_A8 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_A20;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* fn_1_17AA0 <- m725DLL:fn_1_1F7A8 (100%) */
/* Hub holder dtor. */
void *fn_1_17AA0(void *self, s16 del)
{
    if (self != 0) {
        M784EVHUB *tmp = lbl_1_bss_A8;
        M784EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_A8 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1B8F0(&hub->queue, 0);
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

                        fn_1_18B28((struct M784EvMap_s *)hub, *q1);
                    }
                }
            }
            fn_1_13F2C(hub);
        }
        if (self != 0) {
            lbl_1_bss_8 = NULL;
        }
        if (del > 0) {
            fn_1_13F2C(self);
        }
    }
    return self;
}

/* fn_1_17BA4 <- m725DLL:fn_1_1F8AC (100%) */
/* Per-frame: advance the hub clock and fire every queued event that is due. */
void fn_1_17BA4(void)
{
    M784EVHUB *tmp = lbl_1_bss_A8;
    M784EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M784VEC *q;

        t = fn_1_1B6D0((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M784QENT *e1 = (M784QENT *)*dp;
            M784QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_17C74((EVHUB *)hub, (M784EVMSG *)(M784EVMSG *)e);
            fn_1_1C25C(q);
        }
    }
}

#pragma dont_inline off
/* fn_1_17C74 <- m725DLL:fn_1_1F97C (71%) */
/* fn_1_17C74 <- m781DLL:fn_1_161C8 (71%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_17C74 {
extern "C" void fn_1_18A70(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17E3C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1450[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_18A70(cursor.position);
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
extern "C" __iterator fn_1_18964(__channel_map *self, const s32 &key);
extern "C" void fn_1_17C74(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_18964(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17E3C), packet));
            return;
        }
    }
    printf(lbl_1_data_1450, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_17E3C <- m725DLL:fn_1_1FB44 (92%) */
/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M749FunctorV {
public:
    virtual ~M749FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" s32 fn_1_17E3C(M781FUNCTOR *volatile f, void *volatile arg)
{
    ((M749FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

/* fn_1_17E7C <- m725DLL:fn_1_1FB84 (73%) */
/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma cplusplus on
namespace std {
namespace __fn_1_17E7C {
extern "C" void fn_1_18A70(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17E3C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1450[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1C2E0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_A8;
extern "C" const f32 lbl_1_rodata_A20;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_18A70(cursor.position);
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
extern "C" __iterator fn_1_18964(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_18964(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17E3C), packet));
            return;
        }
    }
    printf(lbl_1_data_1450, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_A8; }
extern "C" void fn_1_17E7C(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_A20) {
            fn_1_1C2E0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_180F8 <- m725DLL:fn_1_1FE00 (100%) */
/* fn_1_180F8 <- m784DLL:fn_1_165A0 (100%) */
void fn_1_180F8(void *p)
{
    *(void **)p = &lbl_1_data_110;
    *(void **)p = &lbl_1_data_1488;
}

/* fn_1_18114 <- m725DLL:fn_1_1FE1C (99%) */
/* Listener base dtor: unregister from every key. */
void *fn_1_18114(void *p, s16 del)
{
    M784EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M784EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;
#define self ((M784FUNCTOR *)p)
    if (self != 0) {
        self->vtbl = &lbl_1_data_1488;
        tmp = lbl_1_bss_A8;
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

                fn_1_188C8(s, &fp);
                fn_1_18A70(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_110;
        }
        if (del > 0) {
            fn_1_13F2C(self);
        }
    }
    return p;
#undef self
}

/* fn_1_18200 <- m725DLL:fn_1_1FF08 (99%) */
/* Register functor f for event key on the hub. */
typedef struct M749EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M749VEC queue; /* heap of M749QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M749EVHUB;
void fn_1_18200(void *f, s32 key)
{
    M749EVHUB *hub;
    M749EVHUB *tmp = lbl_1_bss_A8;

    hub = tmp;
    fn_1_17668((EVMAP_716 *)(&hub->map), key, (FUNCTOR *)f);
}

#pragma dont_inline off
/* fn_1_18254 <- m725DLL:fn_1_1FF5C (71%) */
/* fn_1_18254 <- m781DLL:fn_1_167A8 (71%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_18254 {
extern "C" void fn_1_18A70(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17E3C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1450[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1C2E0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_A8;
extern "C" const f32 lbl_1_rodata_A20;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_18A70(cursor.position);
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
extern "C" __iterator fn_1_18964(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_18964(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17E3C), packet));
            return;
        }
    }
    printf(lbl_1_data_1450, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_A8; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_A20) {
            fn_1_1C2E0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_18254(s32 channel, u32 value, void *context, f32 delay)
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

/* fn_1_18518 <- m725DLL:fn_1_20220 (71%) */
/* fn_1_18518 <- m781DLL:fn_1_16A6C (71%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_18518 {
extern "C" void fn_1_18A70(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17E3C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1450[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1C2E0(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_A8;
extern "C" const f32 lbl_1_rodata_A20;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_18A70(cursor.position);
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
extern "C" __iterator fn_1_18964(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_18964(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17E3C), packet));
            return;
        }
    }
    printf(lbl_1_data_1450, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_A8; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_A20) {
            fn_1_1C2E0(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_18518(s32 channel, u32 value, f32 delay)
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

/* fn_1_187D0 <- m725DLL:fn_1_25538 (100%) */
/* fn_1_187D0 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_187D0(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_18B28((struct M784EvMap_s *)((FNSET *)m), (struct M784EvNode_s *)((FNNODE *)*q));
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

/* fn_1_1884C <- m725DLL:fn_1_25538 (100%) */
/* fn_1_1884C <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_1884C(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_1949C((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_188C8 <- m725DLL:fn_1_205D0 (100%) */
/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_188C8(FNSET *s, M784FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_19B7C((FNNODE_781 **)&tmp, (FNSET_781 *)s, (M781FUNCTOR **)key);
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

        fn_1_1A67C((FNSET_716 *)s, (FNNODE_716 **)px);
    }
    return 1;
}

#pragma dont_inline off
/* fn_1_18964 <- m725DLL:fn_1_2066C (82%) */
/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_18964 {
extern "C" __iterator fn_1_18964(__int_map *self, const s32 &key)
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

/* fn_1_18A70 <- m725DLL:fn_1_20778 (98%) */
#define IT ((SPRNODE_781 **)itp)
void fn_1_18A70(void *itp)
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
#undef IT

#pragma dont_inline on
/* fn_1_18B28 <- m725DLL:fn_1_20830 (89%) */
/* fn_1_18B28 <- m784DLL:fn_1_16FD0 (89%) */
#pragma dont_inline off
#pragma optimization_level 0
/* MATCH HACK */
void fn_1_18B28(EVMAP *m, EVNODE *n)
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
        if ((a)->left != 0) {          lb0 = (a)->left;          if ((lb0)->left != 0) {          lc0 = (lb0)->left;          if ((lc0)->left != 0) {          fn_1_18B28(m, (lc0)->left);      }      if ((lc0)->right != 0) {          fn_1_18B28(m, (lc0)->right);      }      fn_1_1B750(fn_1_19304(m), &(lc0)->pair);      fn_1_1B728(fn_1_192FC(m), (lc0), 1);      }      if ((lb0)->right != 0) {          lc1 = (lb0)->right;          if ((lc1)->left != 0) {          fn_1_18B28(m, (lc1)->left);      }      if ((lc1)->right != 0) {          fn_1_18B28(m, (lc1)->right);      }      fn_1_1B750(fn_1_19304(m), &(lc1)->pair);      fn_1_1B728(fn_1_192FC(m), (lc1), 1);      }      fn_1_19304(m);      fn_1_17814(&(lb0)->pair, -1);      fn_1_192FC(m);      fn_1_13F2C(lb0);      }      if ((a)->right != 0) {          lb1 = (a)->right;          if ((lb1)->left != 0) {          lc2 = (lb1)->left;          if ((lc2)->left != 0) {          fn_1_18B28(m, (lc2)->left);      }      if ((lc2)->right != 0) {          fn_1_18B28(m, (lc2)->right);      }      fn_1_1B750(fn_1_19304(m), &(lc2)->pair);      fn_1_1B728(fn_1_192FC(m), (lc2), 1);      }      if ((lb1)->right != 0) {          lc3 = (lb1)->right;          if ((lc3)->left != 0) {          fn_1_18B28(m, (lc3)->left);      }      if ((lc3)->right != 0) {          fn_1_18B28(m, (lc3)->right);      }      fn_1_1B750(fn_1_19304(m), &(lc3)->pair);      fn_1_1B728(fn_1_192FC(m), (lc3), 1);      }      fn_1_19304(m);      fn_1_17814(&(lb1)->pair, -1);      fn_1_192FC(m);      fn_1_13F2C(lb1);      }      fn_1_1B6F8(m);      if (&(a)->pair != 0) {          fn_1_1B5F0((void *)(&(a)->pair.set), -1);      }      fn_1_1B6F4(&m->root);      fn_1_13F2C(a);
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        if ((a)->left != 0) {          rb0 = (a)->left;          if ((rb0)->left != 0) {          rc0 = (rb0)->left;          if ((rc0)->left != 0) {          fn_1_18B28(m, (rc0)->left);      }      if ((rc0)->right != 0) {          fn_1_18B28(m, (rc0)->right);      }      fn_1_1B750(fn_1_19304(m), &(rc0)->pair);      fn_1_1B728(fn_1_192FC(m), (rc0), 1);      }      if ((rb0)->right != 0) {          rc1 = (rb0)->right;          if ((rc1)->left != 0) {          fn_1_18B28(m, (rc1)->left);      }      if ((rc1)->right != 0) {          fn_1_18B28(m, (rc1)->right);      }      fn_1_1B750(fn_1_19304(m), &(rc1)->pair);      fn_1_1B728(fn_1_192FC(m), (rc1), 1);      }      fn_1_19304(m);      fn_1_17814(&(rb0)->pair, -1);      fn_1_192FC(m);      fn_1_13F2C(rb0);      }      if ((a)->right != 0) {          rb1 = (a)->right;          if ((rb1)->left != 0) {          rc2 = (rb1)->left;          if ((rc2)->left != 0) {          fn_1_18B28(m, (rc2)->left);      }      if ((rc2)->right != 0) {          fn_1_18B28(m, (rc2)->right);      }      fn_1_1B750(fn_1_19304(m), &(rc2)->pair);      fn_1_1B728(fn_1_192FC(m), (rc2), 1);      }      if ((rb1)->right != 0) {          rc3 = (rb1)->right;          if ((rc3)->left != 0) {          fn_1_18B28(m, (rc3)->left);      }      if ((rc3)->right != 0) {          fn_1_18B28(m, (rc3)->right);      }      fn_1_1B750(fn_1_19304(m), &(rc3)->pair);      fn_1_1B728(fn_1_192FC(m), (rc3), 1);      }      fn_1_19304(m);      fn_1_17814(&(rb1)->pair, -1);      fn_1_192FC(m);      fn_1_13F2C(rb1);      }      fn_1_1B6F8(m);      if (&(a)->pair != 0) {          fn_1_1B5F0((void *)(&(a)->pair.set), -1);      }      fn_1_1B6F4(&m->root);      fn_1_13F2C(a);
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_1B6F0(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    if ((root)->left != 0) {          fb0 = (root)->left;          if ((fb0)->left != 0) {          fc0 = (fb0)->left;          if ((fc0)->left != 0) {          fn_1_1949C((&n->pair.set), (fc0)->left);      }      if ((fc0)->right != 0) {          fn_1_1949C((&n->pair.set), (fc0)->right);      }      fn_1_1B724(fn_1_192F8((&n->pair.set)), &(fc0)->key);      fn_1_1B6FC(fn_1_192F0((&n->pair.set)), (fc0), 1);      }      if ((fb0)->right != 0) {          fc1 = (fb0)->right;          if ((fc1)->left != 0) {          fn_1_1949C((&n->pair.set), (fc1)->left);      }      if ((fc1)->right != 0) {          fn_1_1949C((&n->pair.set), (fc1)->right);      }      fn_1_1B724(fn_1_192F8((&n->pair.set)), &(fc1)->key);      fn_1_1B6FC(fn_1_192F0((&n->pair.set)), (fc1), 1);      }      fn_1_192F8((&n->pair.set));      (void)(fb0);      fn_1_192F0((&n->pair.set));      fn_1_13F2C(fb0);      }      if ((root)->right != 0) {          fb1 = (root)->right;          if ((fb1)->left != 0) {          fc2 = (fb1)->left;          if ((fc2)->left != 0) {          fn_1_1949C((&n->pair.set), (fc2)->left);      }      if ((fc2)->right != 0) {          fn_1_1949C((&n->pair.set), (fc2)->right);      }      fn_1_1B724(fn_1_192F8((&n->pair.set)), &(fc2)->key);      fn_1_1B6FC(fn_1_192F0((&n->pair.set)), (fc2), 1);      }      if ((fb1)->right != 0) {          fc3 = (fb1)->right;          if ((fc3)->left != 0) {          fn_1_1949C((&n->pair.set), (fc3)->left);      }      if ((fc3)->right != 0) {          fn_1_1949C((&n->pair.set), (fc3)->right);      }      fn_1_1B724(fn_1_192F8((&n->pair.set)), &(fc3)->key);      fn_1_1B6FC(fn_1_192F0((&n->pair.set)), (fc3), 1);      }      fn_1_192F8((&n->pair.set));      (void)(fb1);      fn_1_192F0((&n->pair.set));      fn_1_13F2C(fb1);      }      fn_1_1B6EC((&n->pair.set));      (void)(root);      fn_1_1B6E8(&(&n->pair.set)->root);      fn_1_13F2C(root);
                }
            }
        }
    }
    fn_1_13F2C(n);
}
#pragma optimization_level reset
#pragma dont_inline reset

/* fn_1_192F0 <- m725DLL:fn_1_20FF8 (100%) */
/* fn_1_192F0 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_192F0(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_192F8 <- m725DLL:fn_1_21000 (100%) */
/* fn_1_192F8 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_192F8(void *p)
{
    return p;
}

/* fn_1_192FC <- m725DLL:fn_1_21004 (100%) */
/* fn_1_192FC <- m784DLL:fn_1_177A4 (100%) */
void *fn_1_192FC(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_19304 <- m725DLL:fn_1_2100C (100%) */
/* fn_1_19304 <- m784DLL:fn_1_177AC (100%) */
void *fn_1_19304(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_19308 <- m725DLL:fn_1_21010 (93%) */
/* fn_1_19308 <- m708DLL:fn_1_17984 (93%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_19308 {
extern "C" const bool lbl_1_data_149A;
extern "C" const bool lbl_1_data_149B;
extern "C" __int_map::node *fn_1_19C64(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_19308(__int_map *self, const __int_pair &value)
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
        p = fn_1_19C64(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_149A);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_149B);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_1945C <- m725DLL:fn_1_21164 (100%) */
/* fn_1_1945C <- m784DLL:fn_1_17904 (100%) */
void fn_1_1945C(void *pv, u8 *a, u8 *b)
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

/* fn_1_1949C <- m725DLL:fn_1_211A4 (98%) */
/* fn_1_1949C <- m784DLL:fn_1_17944 (98%) */
void fn_1_1949C(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1949C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1949C(s, (c)->right);      }      fn_1_1B724(fn_1_192F8(s), &(c)->key);      fn_1_1B6FC(fn_1_192F0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1949C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1949C(s, (c)->right);      }      fn_1_1B724(fn_1_192F8(s), &(c)->key);      fn_1_1B6FC(fn_1_192F0((void *)((FNSET *)s)), (c), 1);      }      fn_1_192F8(s);      fn_1_192F0((void *)((FNSET *)s));      fn_1_13F2C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1949C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1949C(s, (c)->right);      }      fn_1_1B724(fn_1_192F8(s), &(c)->key);      fn_1_1B6FC(fn_1_192F0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1949C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1949C(s, (c)->right);      }      fn_1_1B724(fn_1_192F8(s), &(c)->key);      fn_1_1B6FC(fn_1_192F0((void *)((FNSET *)s)), (c), 1);      }      fn_1_192F8(s);      fn_1_192F0((void *)((FNSET *)s));      fn_1_13F2C(b);      }      fn_1_1B6EC(s);      fn_1_1B6E8(&s->root);      fn_1_13F2C(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1949C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1949C(s, (c)->right);      }      fn_1_1B724(fn_1_192F8(s), &(c)->key);      fn_1_1B6FC(fn_1_192F0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1949C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1949C(s, (c)->right);      }      fn_1_1B724(fn_1_192F8(s), &(c)->key);      fn_1_1B6FC(fn_1_192F0((void *)((FNSET *)s)), (c), 1);      }      fn_1_192F8(s);      fn_1_192F0((void *)((FNSET *)s));      fn_1_13F2C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1949C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1949C(s, (c)->right);      }      fn_1_1B724(fn_1_192F8(s), &(c)->key);      fn_1_1B6FC(fn_1_192F0((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1949C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1949C(s, (c)->right);      }      fn_1_1B724(fn_1_192F8(s), &(c)->key);      fn_1_1B6FC(fn_1_192F0((void *)((FNSET *)s)), (c), 1);      }      fn_1_192F8(s);      fn_1_192F0((void *)((FNSET *)s));      fn_1_13F2C(b);      }      fn_1_1B6EC(s);      fn_1_1B6E8(&s->root);      fn_1_13F2C(a);
    }
    (void)n;
    fn_1_13F2C(n);
}

#pragma dont_inline off
/* fn_1_198FC <- m725DLL:fn_1_21604 (91%) */
/* set<FUNCTOR *>::insert(key) */
#pragma cplusplus on
namespace std {
namespace __fn_1_198FC {
extern "C" const bool lbl_1_data_1498;
extern "C" const bool lbl_1_data_1499;
extern "C" __ptr_set::node *fn_1_19DA4(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_198FC(__ptr_set *self, const u32 &value)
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
        p = fn_1_19DA4(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1498);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1499);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_19A38 <- m725DLL:fn_1_21740 (95%) */
/* Copy ctor of a std::set of functors: duplicates the tree (fn_1_19EF0). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19A38 {
extern "C" __ptr_set::node *fn_1_19EF0(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_19A38(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_19EF0(self, other.root());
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

/* fn_1_19B3C <- m725DLL:fn_1_21844 (100%) */
/* set<FUNCTOR *> header init. */
void fn_1_19B3C(FNSET_716 *s, u8 *a, u8 *b)
{
    s->size = 0;
    s->root = NULL;
    *(u8 *)&s->begin = *a;
    {
        FNNODE_716 *r = (FNNODE_716 *)&s->root;
        FNNODE_716 **bp = &s->begin;

        *bp = r;
    }
}

#pragma dont_inline off
/* fn_1_19B7C <- m725DLL:fn_1_21884 (90%) */
/* fn_1_19B7C <- m781DLL:fn_1_180D0 (90%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_19B7C {
extern "C" __iterator fn_1_19B7C(__ptr_set *self, const u32 &key)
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
/* fn_1_19C64 <- m725DLL:fn_1_2196C (89%) */
/* fn_1_19C64 <- m708DLL:fn_1_1344C (89%) */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19C64 {
extern "C" char lbl_1_data_14B1[];
extern "C" void fn_1_13534(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_14CB[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1B77C(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_14B1> __map_lbl_1_data_14B1;
extern "C" __map_lbl_1_data_14B1::node *fn_1_19C64(__map_lbl_1_data_14B1 *self, __map_lbl_1_data_14B1::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_14CB);
    }
    __map_lbl_1_data_14B1::node *added = self->node_alloc().allocate(1);
    fn_1_1B77C(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_13534(added, self->root());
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

/* fn_1_19DA4 <- m725DLL:fn_1_21AAC (87%) */
/* fn_1_19DA4 <- m716DLL:fn_1_17F88 (87%) */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19DA4 {
extern "C" char lbl_1_data_14B1[];
extern "C" void fn_1_13534(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_14CB[];
typedef __tree<u32, less<u32>, lbl_1_data_14B1> __set_lbl_1_data_14B1;
extern "C" __set_lbl_1_data_14B1::node *fn_1_19DA4(__set_lbl_1_data_14B1 *self, __set_lbl_1_data_14B1::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_14CB);
    }
    __set_lbl_1_data_14B1::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_13534(added, self->root());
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

/* fn_1_19EF0 <- m725DLL:fn_1_21BF8 (85%) */
/* fn_1_19EF0 <- m784DLL:fn_1_18398 (85%) */
FNNODE *fn_1_19EF0(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M784FUNCTOR **volatile vb0;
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
    M784FUNCTOR **volatile v80;
    M784FUNCTOR **volatile v7c;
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
    M784FUNCTOR **volatile v50;
    M784FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M784FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M784FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M784FUNCTOR **volatile v10;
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
    vbc = fn_1_13E2C(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_14B1);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_13E2C(0x10);
        if (v9c == 0) {
            fn_1_1C920(lbl_1_data_14B1);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1B88C(fn_1_192F0(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_19EF0(dst, ls1->left);
                fn_1_1A668(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_19EF0(dst, ls1->right);
                fn_1_1A668(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1B858(fn_1_192F8(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1A60C(c3a, fn_1_1A638(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1B88C(fn_1_192F0(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_19EF0(dst, ls2->left);
                fn_1_1A668(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_19EF0(dst, ls2->right);
                fn_1_1A668(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1B858(fn_1_192F8(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1A60C(c3b, fn_1_1A638(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_192F8(dst);
        if ((v80 = fn_1_1C918(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M784FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1A638(s2a);
        v2c = v78 = p2a;
        fn_1_1A5E0(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_13E2C(0x10);
        if (v6c == 0) {
            fn_1_1C920(lbl_1_data_14B1);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1B88C(fn_1_192F0(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_19EF0(dst, ls3->left);
                fn_1_1A668(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_19EF0(dst, ls3->right);
                fn_1_1A668(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1B858(fn_1_192F8(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1A60C(c3c, fn_1_1A638(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1B88C(fn_1_192F0(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_19EF0(dst, ls4->left);
                fn_1_1A668(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_19EF0(dst, ls4->right);
                fn_1_1A668(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1B858(fn_1_192F8(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1A60C(c3d, fn_1_1A638(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_192F8(dst);
        if ((v50 = fn_1_1C918(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M784FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1A638(s2b);
        v14 = v48 = p2b;
        fn_1_1A5E0(&v48->parent, v0a != 0);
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

/* fn_1_1A5E0 <- m725DLL:fn_1_222E8 (100%) */
/* fn_1_1A5E0 <- m784DLL:fn_1_18A88 (100%) */
void fn_1_1A5E0(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

/* fn_1_1A60C <- m725DLL:fn_1_22314 (100%) */
/* fn_1_1A60C <- m784DLL:fn_1_18AB4 (100%) */
void fn_1_1A60C(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

/* fn_1_1A638 <- m725DLL:fn_1_22340 (100%) */
/* fn_1_1A638 <- m784DLL:fn_1_18AE0 (100%) */
u8 fn_1_1A638(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

/* fn_1_1A668 <- m725DLL:fn_1_22370 (100%) */
/* fn_1_1A668 <- m784DLL:fn_1_18B10 (100%) */
void fn_1_1A668(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

/* fn_1_1A67C <- m725DLL:fn_1_22384 (96%) */
/* Set erase(iterator). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A67C {
extern "C" void fn_1_1A7B8(__node_base *removed, __node_base *root);
extern "C" void fn_1_1A67C(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1A7B8(victim, self->root());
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
/* fn_1_1A7B8 <- m725DLL:fn_1_224C0 (77%) */
/* fn_1_1A7B8 <- m781DLL:fn_1_18D0C (77%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A7B8 {
extern "C" void fn_1_1A7B8(__node_base *removed, __node_base *root)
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

#pragma dont_inline on
/* fn_1_1B598 <- m725DLL:fn_1_232A0 (100%) */
/* fn_1_1B598 <- m716DLL:fn_1_1977C (100%) */
EVPAIR_716 *fn_1_1B598(EVPAIR_716 *out, s32 key, FNSET_716 *set)
{
    EVPAIR_716 *self = out;
    FNSET_716 *dst;

    self->key = key;
    dst = &self->set;
    fn_1_19A38((FNSET_781 *)dst, (FNSET_781 *)set);
    return self;
}

#pragma dont_inline off
/* fn_1_1B5F0 <- m725DLL:fn_1_232F8 (100%) */
/* fn_1_1B5F0 <- m784DLL:fn_1_19A98 (100%) */
void *fn_1_1B5F0(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_1949C(S, *q);
            }
        }
        if (del > 0) {
            fn_1_13F2C(S);
        }
    }
    return S;
#undef S
}

#pragma dont_inline on
/* fn_1_1B674 <- m725DLL:fn_1_31404 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_1B674(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_8 = NULL;
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_1B6D0 <- m725DLL:fn_1_23430 (100%) */
/* fn_1_1B6D0 <- m784DLL:fn_1_19BD0 (100%) */
f32 fn_1_1B6D0(f32 x)
{
    return lbl_1_rodata_A48 * x;
}

/* fn_1_1B6E8 <- m725DLL:fn_1_23448 (100%) */
/* fn_1_1B6E8 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_1B6E8(void *p)
{
}

/* fn_1_1B6EC <- m725DLL:fn_1_2344C (100%) */
/* fn_1_1B6EC <- m784DLL:fn_1_19BEC (100%) */
void fn_1_1B6EC(void *p)
{
}

/* fn_1_1B6F0 <- m725DLL:fn_1_23450 (100%) */
/* fn_1_1B6F0 <- m784DLL:fn_1_19BF0 (100%) */
void *fn_1_1B6F0(void *p)
{
    return p;
}

/* fn_1_1B6F4 <- m725DLL:fn_1_23454 (100%) */
/* fn_1_1B6F4 <- m784DLL:fn_1_19BF4 (100%) */
void fn_1_1B6F4(void *p)
{
}

/* fn_1_1B6F8 <- m725DLL:fn_1_23458 (100%) */
/* fn_1_1B6F8 <- m784DLL:fn_1_19BF8 (100%) */
void fn_1_1B6F8(void *p)
{
}

/* fn_1_1B6FC <- m725DLL:fn_1_2345C (100%) */
/* fn_1_1B6FC <- m784DLL:fn_1_19BFC (100%) */
void fn_1_1B6FC(void *alloc, void *p, s32 n)
{
    fn_1_13F2C(p);
}

/* fn_1_1B724 <- m725DLL:fn_1_23484 (100%) */
/* fn_1_1B724 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_1B724(void *alloc, void *p)
{
}

/* fn_1_1B728 <- m725DLL:fn_1_23488 (100%) */
/* fn_1_1B728 <- m784DLL:fn_1_19C28 (100%) */
void fn_1_1B728(void *alloc, void *p, s32 n)
{
    fn_1_13F2C(p);
}

/* fn_1_1B750 <- m725DLL:fn_1_234B0 (100%) */
/* fn_1_1B750 <- m784DLL:fn_1_19C50 (100%) */
void fn_1_1B750(void *alloc, void *elem)
{
    fn_1_17814(elem, -1);
}

/* fn_1_1B77C <- m725DLL:fn_1_234DC (100%) */
/* fn_1_1B77C <- m708DLL:fn_1_14FBC (100%) */
void fn_1_1B77C(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = (EVPAIR *)fn_1_1B7D0((EVPAIR *)p, (EVPAIR *)srcv);
    }
}

/* fn_1_1B7D0 <- m725DLL:fn_1_23530 (100%) */
/* fn_1_1B7D0 <- m784DLL:fn_1_19CD0 (100%) */
EVPAIR *fn_1_1B7D0(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1B81C(&dst->set, &src->set);
    return dst;
}

/* fn_1_1B81C <- m725DLL:fn_1_2357C (100%) */
/* fn_1_1B81C <- m784DLL:fn_1_19D1C (100%) */
FNSET *fn_1_1B81C(FNSET *dst, FNSET *src)
{
    fn_1_19A38((FNSET_781 *)dst, (FNSET_781 *)src);
    return dst;
}

/* fn_1_1B858 <- m725DLL:fn_1_235B8 (100%) */
/* fn_1_1B858 <- m784DLL:fn_1_19D58 (100%) */
void fn_1_1B858(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

/* fn_1_1B88C <- m725DLL:fn_1_235EC (100%) */
/* fn_1_1B88C <- m784DLL:fn_1_19D8C (100%) */
void *fn_1_1B88C(void *alloc, u32 n, void *hint)
{
    void *p = fn_1_13E2C(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_14B1);
        fn_800F6464();
    }
    return p;
}

/* fn_1_1B8F0 <- m725DLL:fn_1_23650 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_1B8F0(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1B97C(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_13F2C(d);
        }
        if (del > 0) {
            fn_1_13F2C(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* fn_1_1B97C <- m725DLL:fn_1_236DC (95%) */
/* fn_1_1B97C <- m784DLL:fn_1_19E7C (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B97C {
extern "C" void fn_1_1B97C(__vector<__words<4> > *self)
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

/* fn_1_1B9D8 <- m725DLL:fn_1_23738 (92%) */
/* vector<M784QENT> range construction: allocate and copy [first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B9D8 {
extern "C" char lbl_1_data_149C[];
extern "C" char lbl_1_data_14B1[];
extern "C" void fn_1_1B9D8(__vector<EventEntry, lbl_1_data_14B1> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_149C);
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

/* fn_1_1BB58 <- m725DLL:fn_1_238B8 (90%) */
/* vector<M784QENT>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1BB58 {
extern "C" char lbl_1_data_14B1[];
extern "C" char lbl_1_data_14E6[];
extern "C" void fn_1_1BB58(__vector<EventEntry, lbl_1_data_14B1> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_14E6);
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
            __vector<EventEntry, lbl_1_data_14B1> temporary(self->allocator_ref());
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

#pragma dont_inline on
/* fn_1_1C25C <- m725DLL:fn_1_23FBC (95%) */
/* pop: pop_heap then drop the last element. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C25C {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1C580(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1C25C(__queue *self)
{
    fn_1_1C580(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_1C2E0 <- m725DLL:fn_1_24040 (100%) */
/* fn_1_1C2E0 <- m783DLL:fn_1_1D99C (100%) */
void fn_1_1C2E0(M784PQ *qv, M784QENT *volatile ent)
{
    M784QENT **pd = &qv->data;
    M784QENT *end = *pd + qv->count;
    u8 c;
    u8 *pc;
    M784QENT **pd2;
    M784QENT *last;
    M784QENT **pd3;
    M784QENT *first;

    fn_1_1BB58(qv, end, 1, ent);
    c = qv->cmp;
    pc = &c;
    pd2 = &qv->data;
    last = *pd2 + qv->count;
    pd3 = &qv->data;
    first = *pd3;
    fn_1_1C458(first, last, pc);
}

/* fn_1_1C374 <- m725DLL:fn_1_240D4 (95%) */
/* Event queue construction from another queue: copy the range, then make_heap. */
void *fn_1_1C374(M784PQ *v, u8 *volatile cmp, M784PQ *src)
{
    M784PQ *self2;
    M784QENT **pd;
    M784QENT **pd2;
    M784QENT **pd3;
    M784QENT **pd4;
    M784PQ *self;
    M784PQ *srcp;
    u8 *pc1;
    M784QENT *last;
    M784QENT *first;
    u8 *pc2;
    M784QENT *mlast;
    M784QENT *mfirst;
    M784PQ *volatile src2;
    u8 c2;
    u8 al1;
    u8 c1;

    self = v;
    self2 = self;
    srcp = src;
    src2 = srcp;
    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1;
    pc1 = &c1;
    pd = &src->data;
    last = *pd + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_1B9D8(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1C6A4(mfirst, mlast, pc2);
    return v;
}

#pragma dont_inline off
/* fn_1_1C458 <- m725DLL:fn_1_241B8 (99%) */
/* push_heap: sifts the last element up. */
void fn_1_1C458(M784QENT *first, M784QENT *last, u8 *cmp)
{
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
                parent--;
                parent /= 2;
                pp = first + parent;
            } while (QEntGt(pp, &tmp));
            QENT_COPY(cp, &tmp)
        }
    }
}

/* fn_1_1C580 <- m725DLL:fn_1_242E0 (100%) */
/* pop_heap. */
void fn_1_1C580(M784QENT *first, M784QENT *last, u8 *cmp)
{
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
            fn_1_1C82C(first, n, 0, &t2, pc);
        }
    }
}

/* fn_1_1C6A4 <- m725DLL:fn_1_24404 (94%) */
/* make_heap. */
static inline void M737HeapAdjust(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1C82C(first, len, hole, val, pc);
}
void fn_1_1C6A4(M784QENT *first, M784QENT *volatile last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M784QENT *pp;
    M784QENT *cr;
    M784QENT *cl;
    s32 ci;
    s32 child;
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

/* fn_1_1C82C <- m725DLL:fn_1_2458C (99%) */
/* adjust_heap (sift down), the comparator is unused. */
void fn_1_1C82C(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 *cmp)
{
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
            child++;
            child *= 2;
        } else {
            break;
        }
    }
    QENT_COPY(dst, val)
}

#pragma dont_inline on
/* fn_1_1C918 <- m725DLL:fn_1_24678 (100%) */
/* fn_1_1C918 <- m784DLL:fn_1_1AE18 (100%) */
void *fn_1_1C918(s32 size, void *p)
{
    return p;
}

/* fn_1_1C920 <- m725DLL:fn_1_24680 (100%) */
/* Print the message and abort (allocation failure). */
void fn_1_1C920(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

/* fn_1_1C95C <- m732DLL:fn_1_1D0F0 (100%) */
LISTENER *fn_1_1C95C(LISTENER *thisP, s32 key)
{
    fn_1_180F8(thisP);
    thisP->vtbl = lbl_1_data_1508;
    {
        void *p = fn_1_13E2C(0x10);
        void *mp;

        if (p != 0) {
            u8 c2;
            u8 c1;
            EVMAP_732 *self = p;
            EVMAP_732 *res;
            EVMAP_732 *base = self;

            fn_1_1D47C((struct M783Tree_s *)base, &c1, &c2);
            res = self;
            p = res;
        }
        mp = p;
        thisP->map = (SPRMAP *)mp;
    }
    fn_1_18200(thisP, key);
    return thisP;
}

/* fn_1_1C9F0 <- m732DLL:fn_1_1D184 (99%) */
/* Listener dtor: deletes every registered delegate, frees the map, then runs the base dtor. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C9F0 {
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
extern "C" void fn_1_18A70(const __node_base *&position);
extern "C" void *lbl_1_data_1508[];
extern "C" void fn_1_1CF3C(__callback_map *self, void *node);
extern "C" void fn_1_18114(Registry *self, s16 mode);
extern "C" Registry *fn_1_1C9F0(Registry *self, s16 mode)
{
    if (self) {
        self->vtable = lbl_1_data_1508;
        __callback_map &map = self->callbacks();
        __iterator position = map.begin();
        __iterator finish = map.end();
        for (; !(position == finish); fn_1_18A70(position.position)) {
            delete __callback_of(position).second;
        }
        if (&self->map) {
            __callback_map *old = self->map;
            if (old) {
                if (old) {
                    if (old) {
                        if (old->root()) {
                            fn_1_1CF3C(old, old->root());
                        }
                    }
                }
                STD_DELETE(old);
            }
        }
        fn_1_18114(self, 0);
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

/* fn_1_1CB30 <- m782DLL:fn_1_18690 (99%) */
/* Register functor f under key. */
void fn_1_1CB30(M782BCAST *b, M784FUNCTOR *f, s32 key)
{
    BCPAIR pair;
    BCMAP *mp;
    BCMAP *m;
    BCNODE *out;

    pair.key = key;
    pair.f = f;
    m = b->tree;
    mp = m;
    fn_1_1D3A8(&out, mp, &pair);
}

/* fn_1_1CB98 <- m782DLL:fn_1_186F8 (90%) */
/* Call every listener registered for the event's key. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1CB98 {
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
extern "C" void fn_1_18A70(const __node_base *&position);
extern "C" __iterator fn_1_1CE0C(__callback_map *self, const s32 &key);
extern "C" __iterator fn_1_1CEA4(__callback_map *self, const s32 &key);
extern "C" void fn_1_1CB98(Registry *self, const s32 *event)
{
    __callback_map &map = self->callbacks();
    __iterator position = fn_1_1CE0C(&map, event[1]);
    __iterator finish = fn_1_1CEA4(&map, event[1]);
    for (; !(position == finish); fn_1_18A70(position.position)) {
        __callback_of(position).second->call(event);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_1CC40 <- m782DLL:fn_1_187A0 (100%) */
/* Pointer holder dtor: free the map the holder points to. */
void *fn_1_1CC40(void **pp, s16 del)
{
    if (pp != 0) {
        SPRCACHE *m = *pp;

        if (m != 0) {
            if (m != 0) {
                if (m != 0) {
                    SPRNODE **p = SprRoot(m);

                    if (*p != 0) {
                        SPRNODE **q = SprRoot(m);

                        fn_1_1CF3C((FNSET *)m, (FNNODE *)(*q));
                    }
                }
            }
            fn_1_13F2C(m);
        }
        if (del > 0) {
            fn_1_13F2C(pp);
        }
    }
    return pp;
}

/* fn_1_1CCE0 <- m725DLL:fn_1_254B4 (100%) */
/* fn_1_1CCE0 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_1CCE0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1CF3C((FNSET *)m, (FNNODE *)*q);
            }
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_1CD64 <- m725DLL:fn_1_26BF8 (100%) */
/* fn_1_1CD64 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_1CD64(void *alloc, void *p, s32 n)
{
    fn_1_13F2C(p);
}

/* fn_1_1CD8C <- m725DLL:fn_1_26C20 (100%) */
/* fn_1_1CD8C <- m784DLL:fn_1_19C24 (100%) */
void fn_1_1CD8C(void *alloc, void *p)
{
}

#pragma dont_inline off
/* fn_1_1CD90 <- m725DLL:fn_1_25538 (100%) */
/* fn_1_1CD90 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_1CD90(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_1CF3C((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

/* fn_1_1CE0C <- m782DLL:fn_1_1896C (92%) */
/* lower_bound(key). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1CE0C {
extern "C" __iterator fn_1_1CE0C(__int_map *self, const s32 &key)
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

/* fn_1_1CEA4 <- m782DLL:fn_1_18A04 (92%) */
/* upper_bound(key). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1CEA4 {
extern "C" __iterator fn_1_1CEA4(__int_map *self, const s32 &key)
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
/* fn_1_1CF3C <- m725DLL:fn_1_25A38 (98%) */
/* fn_1_1CF3C <- m784DLL:fn_1_17944 (98%) */
void fn_1_1CF3C(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CF3C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CF3C(s, (c)->right);      }      fn_1_1CD8C(fn_1_1D3A4(s), &(c)->key);      fn_1_1CD64(fn_1_1D39C((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CF3C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CF3C(s, (c)->right);      }      fn_1_1CD8C(fn_1_1D3A4(s), &(c)->key);      fn_1_1CD64(fn_1_1D39C((void *)((FNSET *)s)), (c), 1);      }      fn_1_1D3A4(s);      fn_1_1D39C((void *)((FNSET *)s));      fn_1_13F2C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CF3C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CF3C(s, (c)->right);      }      fn_1_1CD8C(fn_1_1D3A4(s), &(c)->key);      fn_1_1CD64(fn_1_1D39C((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CF3C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CF3C(s, (c)->right);      }      fn_1_1CD8C(fn_1_1D3A4(s), &(c)->key);      fn_1_1CD64(fn_1_1D39C((void *)((FNSET *)s)), (c), 1);      }      fn_1_1D3A4(s);      fn_1_1D39C((void *)((FNSET *)s));      fn_1_13F2C(b);      }      fn_1_1D628(s);      fn_1_1D624(&s->root);      fn_1_13F2C(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CF3C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CF3C(s, (c)->right);      }      fn_1_1CD8C(fn_1_1D3A4(s), &(c)->key);      fn_1_1CD64(fn_1_1D39C((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CF3C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CF3C(s, (c)->right);      }      fn_1_1CD8C(fn_1_1D3A4(s), &(c)->key);      fn_1_1CD64(fn_1_1D39C((void *)((FNSET *)s)), (c), 1);      }      fn_1_1D3A4(s);      fn_1_1D39C((void *)((FNSET *)s));      fn_1_13F2C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CF3C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CF3C(s, (c)->right);      }      fn_1_1CD8C(fn_1_1D3A4(s), &(c)->key);      fn_1_1CD64(fn_1_1D39C((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CF3C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CF3C(s, (c)->right);      }      fn_1_1CD8C(fn_1_1D3A4(s), &(c)->key);      fn_1_1CD64(fn_1_1D39C((void *)((FNSET *)s)), (c), 1);      }      fn_1_1D3A4(s);      fn_1_1D39C((void *)((FNSET *)s));      fn_1_13F2C(b);      }      fn_1_1D628(s);      fn_1_1D624(&s->root);      fn_1_13F2C(a);
    }
    (void)n;
    fn_1_13F2C(n);
}

/* fn_1_1D39C <- m725DLL:fn_1_25E98 (100%) */
/* fn_1_1D39C <- m784DLL:fn_1_17798 (100%) */
void *fn_1_1D39C(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_1D3A4 <- m725DLL:fn_1_25EA0 (100%) */
/* fn_1_1D3A4 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_1D3A4(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_1D3A8 <- m782DLL:fn_1_18F08 (93%) */
/* Broadcaster map: insert a (key, functor) pair (duplicates allowed); *out = the new node. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D3A8 {
extern "C" __int_map::node *fn_1_1D4BC(__int_map *self, __node_base *parent, bool left, bool leftmost, const __int_pair &value);
extern "C" __iterator fn_1_1D3A8(__int_map *self, const __int_pair &value)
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
    return fn_1_1D4BC(self, parent, left, leftmost, value);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_1D47C <- m725DLL:fn_1_265F8 (100%) */
/* fn_1_1D47C <- m783DLL:fn_1_1FF54 (100%) */
void fn_1_1D47C(M783TREE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        M783TNODE *r = (M783TNODE *)&m->root;
        M783TNODE **bp = &m->begin;

        *bp = r;
    }
}

/* fn_1_1D4BC <- m725DLL:fn_1_267A0 (99%) */
/* fn_1_1D4BC <- m708DLL:fn_1_18118 (99%) */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D4BC {
extern "C" char lbl_1_data_1533[];
extern "C" void fn_1_13534(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1518[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1533> __map_lbl_1_data_1533;
extern "C" __map_lbl_1_data_1533::node *fn_1_1D4BC(__map_lbl_1_data_1533 *self, __map_lbl_1_data_1533::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1518);
    }
    __map_lbl_1_data_1533::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_13534(added, self->root());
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

/* fn_1_1D624 <- m725DLL:fn_1_26BE8 (100%) */
/* fn_1_1D624 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_1D624(void *p)
{
}

/* fn_1_1D628 <- m725DLL:fn_1_26BEC (100%) */
/* fn_1_1D628 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_1D628(void *p)
{
}

#pragma dont_inline off
/* fn_1_1D62C <- m725DLL:fn_1_246BC (100%) */
/* Engine object base ctor: links into the registry under `type`. */
void *fn_1_1D62C(M783OBJ *thisP, s32 type)
{
    M783OBJ *base = thisP;
    M741REG *tmp;
    M741REG *reg;

    fn_1_1FCCC((LNODE *)(LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_1550;
    thisP->type = *(volatile s32 *)&type;
    tmp = lbl_1_bss_4;
    reg = tmp;
    fn_1_1DAB0((M782REG *)reg, (M782OBJ *)thisP);
    return thisP;
}

/* fn_1_1D6B0 <- m725DLL:fn_1_2E770 (100%) */
/* fn_1_1D6B0 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_1D6B0(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_1FCD8((struct M784LNode_s *)((M725ICONVEC *)obj), 0);
        if (del > 0) {
            fn_1_13F2C(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_1D708 <- m725DLL:fn_1_28F8 (100%) */

/* fn_1_1D708 <- m783DLL:fn_1_1E0F4 (100%) */

void *fn_1_1D708(void *obj, s16 del)
{
#define thisP ((M783OBJ *)obj)
    if (thisP != 0) {
        thisP->vtbl = (void **)lbl_1_data_1550;
        if (thisP != 0) {
            fn_1_1FCD8((LNODE *)(LNODE *)thisP, 0);
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}
#undef thisP

/* fn_1_1D774 <- m725DLL:fn_1_24804 (100%) */
/* Registry ctor (singleton bss_2C): three empty maps, object type -> list head, pre hooks, post hooks. */
void *fn_1_1D774(M783REG *thisP)
{
    M783REG *self;
    M783TREE *pre;
    M783TREE *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_4 = (void *)thisP;
    self = thisP;
    fn_1_1EF68(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1F568(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1F568(post, &postCmp[0], &postCmp[1]);
    return thisP;
}

#pragma dont_inline off
/* fn_1_1D800 <- m725DLL:fn_1_254B4 (100%) */
/* fn_1_1D800 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_1D800(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1EFA8((FNSET *)m, (FNNODE *)*q);
            }
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

/* fn_1_1D884 <- m782DLL:fn_1_193E4 (95%) */
/* Registry dtor: delete every object of every key list, then the three maps. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D884 {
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
extern "C" void fn_1_18A70(const __node_base *&position);
extern "C" void fn_1_1FCD8(Node *self, s16 mode);
extern "C" void fn_1_1EFA8(__hook_map *self, void *node);
extern "C" void fn_1_1E9A8(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1D884(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_18A70(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1FCD8(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1EFA8(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1EFA8(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1E9A8(&self->groups.entries, self->groups.entries.root());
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

#pragma dont_inline on
/* fn_1_1DAB0 <- m725DLL:fn_1_24B40 (98%) */
/* Register an object in the list of its key (creating the list on first use). */
void fn_1_1DAB0(M782REG *reg, M782OBJ *obj)
{
    LNODE *nl;
    REGINS *pr;
    LNODE *s;
    TREEPAIR *pp;
    LNODE *list;
    s32 k2t;
    LNODE *s2;
    REGNODE *e1;
    s32 kt;
    REGNODE *e0;
    REGNODE *volatile it;
    REGNODE *tmp;
    s32 k;
    REGNODE *volatile end;

    kt = obj->key;
    k = kt;
    fn_1_1E524((SPRNODE_781 **)&tmp, (SPRCACHE_781 *)&reg->objs, (s32 *)&k);
    it = tmp;
    e0 = (REGNODE *)&reg->objs.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        s32 volatile k2;
        LNODE *volatile nl2;
        REGINS res;
        TREEPAIR pair;

        nl = fn_1_13E2C(8);
        if (nl != 0) {
            s = nl;
            fn_1_1FCCC(s);
            s2 = s;
            nl = s2;
        }
        nl2 = nl;
        k2t = obj->key;
        k2 = k2t;
        pair.key = k2;
        pair.val = nl2;
        fn_1_1EE14((REGINS *)&res, (REGMAP *)&reg->objs, (TREEPAIR *)&pair);
        pr = &res;
        it = pr->it;
    }
    pp = &it->pair;
    list = pp->val;
    (void)obj; /* MATCH HACK */
    fn_1_1FD90((LNODE *)obj, list);
}

/* fn_1_1DB98 <- m725DLL:fn_1_24C28 (91%) */
/* Registry list callback: calls slot 3 of the object's vtable. */
#pragma cplusplus on
class M749ObjV {
public:
    void *link[2];
    virtual ~M749ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_1DB98(void *volatile obj)
{
    ((M749ObjV *)obj)->update();
}
#pragma cplusplus off
#pragma dont_inline on

/* fn_1_1DBCC <- m725DLL:fn_1_24C5C (77%) */
/* Runs the pre hook of an object type, then the per-object callback over its list, then the post hook. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1DBCC {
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
extern "C" __iterator fn_1_1E89C(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1E630(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_1E89C(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1E630(this, key).second; }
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
extern "C" s32 fn_1_1E184(s32 category);
extern "C" void fn_1_1DB98(GameObject *object);
extern "C" void fn_1_1FA10(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_1DBCC(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1E184(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1FA10(entry.second, fn_1_1DB98);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_1DD38 <- m725DLL:fn_1_24DC8 (port) */
/* Per-frame tick of the engine objects: calls the type delegate (data_1560) for every registered
 * type. */
#pragma cplusplus on
void fn_1_1DD38(void)
{
    DELEGATE b3;
    DELEGATE b2;
    DELEGATE b;
    PTMF m3;
    PTMF m1;
    PTMF m2;
    TREENODE *volatile it;
    TREENODE *volatile it0;
    TREENODE *volatile end;
    TREENODE *volatile end0;
    ENGREG *volatile t1;
    ENGREG *volatile t2;
    PTMF *volatile pm3;
    DELEGATE *volatile pb0;
    DELEGATE *volatile pb1;
    TREENODE *volatile e0;
    TREENODE *volatile *volatile pe1;
    TREENODE *volatile *volatile pi1;
    TREEPAIR *volatile pp0;
    ENGREG *reg;
    DELEGATE *pb;
    DELEGATE *pb2;
    TREENODE *volatile *pe;
    TREENODE *volatile *pe2;
    TREENODE **pbeg;
    TREENODE *volatile *pi;
    TREENODE *volatile *pi2;
    ENGREG *ra;
    ENGREG *rb;
    TREEPAIR *pp;
    ENGREG *rc;
    void *o;
    TREENODE *e1;
    TREENODE *b0;

    t1 = (ENGREG *)lbl_1_bss_4;
    t2 = t1;
    reg = t2;
    m1 = lbl_1_data_1560;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rc = reg;
    b.pm = m3;
    pb0 = &b;
    pb = pb0;
    b.self = rc;
    pb1 = &b;
    pb2 = &b;
    b2 = *pb2;
    ra = reg;
    e0 = (TREENODE *)&ra->types.root;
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
        o = b2.self;
        (((M749Cls *)o)->*(*(M749PMFARG *)&b2.pm))(pp);
        fn_1_18A70((void *)&it);
    }
    b3.pm = b2.pm;
    b3.self = b2.self;
}
#pragma cplusplus reset

/* fn_1_1DEE8 <- m725DLL:fn_1_24F78 (86%) */
/* Set (or clear, with fn == 0) the pre callback of a key. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1DEE8 {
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
extern "C" __iterator fn_1_1E89C(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1E630(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1E758(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1F414(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1F414(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1E89C(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1E630(this, key).second; }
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
extern "C" void fn_1_1DEE8(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1E758(&manager->preUpdate, category);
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

/* fn_1_1DFF0 <- m725DLL:fn_1_25080 (86%) */
/* Same for the post callback. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1DFF0 {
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
extern "C" __iterator fn_1_1E89C(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1E630(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1E758(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1F414(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1F414(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1E89C(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1E630(this, key).second; }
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
extern "C" void fn_1_1DFF0(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1E758(&manager->postUpdate, category);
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

/* fn_1_1E0F8 <- m725DLL:fn_1_25188 (99%) */
/* The list head of a type, or NULL. */
LNODE *fn_1_1E0F8(s32 key)
{
    M784REG *reg;
    TREEPAIR *pp;
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;
    REGNODE *e2;
    M784REG *tmp;
    M784REG *tmp2;
    REGNODE *e1;

    tmp = lbl_1_bss_4;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_1E524((SPRNODE_781 **)&found, (SPRCACHE_781 *)&reg->types, (s32 *)&key);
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

/* fn_1_1E184 <- m725DLL:fn_1_25214 (92%) */
/* Number of live objects of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1E184 {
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
extern "C" __iterator fn_1_1E524(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1E524(&entries, key); }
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
extern "C" s32 fn_1_1E184(s32 category)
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

/* fn_1_1E278 <- m725DLL:fn_1_25308 (90%) */
/* Collect the objects registered under a key into a vector. */
void fn_1_1E278(s32 key, M784INTVEC *out)
{
    struct {
        LNODE *n;
    } cur;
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
    M782REG *tmp3;
    LNODE *q2;
    TREEPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M782REG *reg;
    M782REG *r23;
    REGNODE *e2;
    M782REG *tmp;
    M782REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_4;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1E524((SPRNODE_781 **)&found, (SPRCACHE_781 *)&reg->objs, &keyc);
    it = found;
    r23 = tmp3;
    e1 = (REGNODE *)&r23->objs.root;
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
            fn_1_4C84(out, pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}

#pragma dont_inline off
/* fn_1_1E3A8 <- m725DLL:fn_1_25538 (100%) */
/* fn_1_1E3A8 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_1E3A8(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_1EFA8((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

/* fn_1_1E424 <- m725DLL:fn_1_254B4 (100%) */
/* fn_1_1E424 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_1E424(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1E9A8((FNSET *)m, (FNNODE *)*q);
            }
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

/* fn_1_1E4A8 <- m725DLL:fn_1_25538 (100%) */
/* fn_1_1E4A8 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_1E4A8(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_1E9A8((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

/* fn_1_1E524 <- m725DLL:fn_1_255B4 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E524 {
extern "C" __iterator fn_1_1E524(__int_map *self, const s32 &key)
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

/* fn_1_1E630 <- m725DLL:fn_1_256C0 (87%) */
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E630 {
extern "C" __int_map::node *fn_1_1F710(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1E630(__int_map *self, const s32 &key)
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
        return fn_1_1F710(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_1E758 <- m725DLL:fn_1_257E8 (76%) */
/* map::erase(key): true if it was there. */
typedef struct M751RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

u8 fn_1_1E758(REGMAP *m, s32 *key)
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
    fn_1_1F878((FNSET_716 *)m, (FNNODE_716 * *)(&pit->n));
    return 1;
}

/* fn_1_1E89C <- m725DLL:fn_1_2592C (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E89C {
extern "C" __iterator fn_1_1E89C(__int_map *self, const s32 &key)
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
/* fn_1_1E9A8 <- m725DLL:fn_1_25A38 (98%) */
/* fn_1_1E9A8 <- m784DLL:fn_1_17944 (98%) */
void fn_1_1E9A8(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1E9A8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E9A8(s, (c)->right);      }      fn_1_1FB90(fn_1_1EE10(s), &(c)->key);      fn_1_1FB68(fn_1_1EE08((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1E9A8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E9A8(s, (c)->right);      }      fn_1_1FB90(fn_1_1EE10(s), &(c)->key);      fn_1_1FB68(fn_1_1EE08((void *)((FNSET *)s)), (c), 1);      }      fn_1_1EE10(s);      fn_1_1EE08((void *)((FNSET *)s));      fn_1_13F2C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1E9A8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E9A8(s, (c)->right);      }      fn_1_1FB90(fn_1_1EE10(s), &(c)->key);      fn_1_1FB68(fn_1_1EE08((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1E9A8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E9A8(s, (c)->right);      }      fn_1_1FB90(fn_1_1EE10(s), &(c)->key);      fn_1_1FB68(fn_1_1EE08((void *)((FNSET *)s)), (c), 1);      }      fn_1_1EE10(s);      fn_1_1EE08((void *)((FNSET *)s));      fn_1_13F2C(b);      }      fn_1_1FB5C(s);      fn_1_1FB58(&s->root);      fn_1_13F2C(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1E9A8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E9A8(s, (c)->right);      }      fn_1_1FB90(fn_1_1EE10(s), &(c)->key);      fn_1_1FB68(fn_1_1EE08((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1E9A8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E9A8(s, (c)->right);      }      fn_1_1FB90(fn_1_1EE10(s), &(c)->key);      fn_1_1FB68(fn_1_1EE08((void *)((FNSET *)s)), (c), 1);      }      fn_1_1EE10(s);      fn_1_1EE08((void *)((FNSET *)s));      fn_1_13F2C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1E9A8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E9A8(s, (c)->right);      }      fn_1_1FB90(fn_1_1EE10(s), &(c)->key);      fn_1_1FB68(fn_1_1EE08((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1E9A8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1E9A8(s, (c)->right);      }      fn_1_1FB90(fn_1_1EE10(s), &(c)->key);      fn_1_1FB68(fn_1_1EE08((void *)((FNSET *)s)), (c), 1);      }      fn_1_1EE10(s);      fn_1_1EE08((void *)((FNSET *)s));      fn_1_13F2C(b);      }      fn_1_1FB5C(s);      fn_1_1FB58(&s->root);      fn_1_13F2C(a);
    }
    (void)n;
    fn_1_13F2C(n);
}

/* fn_1_1EE08 <- m725DLL:fn_1_25E98 (100%) */
/* fn_1_1EE08 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_1EE08(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_1EE10 <- m725DLL:fn_1_25EA0 (100%) */
/* fn_1_1EE10 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_1EE10(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_1EE14 <- m725DLL:fn_1_25EA4 (93%) */
/* fn_1_1EE14 <- m708DLL:fn_1_17984 (93%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1EE14 {
extern "C" const bool lbl_1_data_156E;
extern "C" const bool lbl_1_data_156F;
extern "C" __int_map::node *fn_1_1F5A8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1EE14(__int_map *self, const __int_pair &value)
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
        p = fn_1_1F5A8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_156E);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_156F);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_1EF68 <- m725DLL:fn_1_25FF8 (100%) */
/* Tree constructors (map with an empty root; the begin pointer points at the header). */
void fn_1_1EF68(M783TREE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        M783TNODE *r = (M783TNODE *)&m->root;
        M783TNODE **bp = &m->begin;

        *bp = r;
    }
}

/* fn_1_1EFA8 <- m725DLL:fn_1_25A38 (98%) */
/* fn_1_1EFA8 <- m784DLL:fn_1_17944 (98%) */
void fn_1_1EFA8(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1EFA8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EFA8(s, (c)->right);      }      fn_1_1FBBC(fn_1_1F410(s), &(c)->key);      fn_1_1FB94(fn_1_1F408((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1EFA8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EFA8(s, (c)->right);      }      fn_1_1FBBC(fn_1_1F410(s), &(c)->key);      fn_1_1FB94(fn_1_1F408((void *)((FNSET *)s)), (c), 1);      }      fn_1_1F410(s);      fn_1_1F408((void *)((FNSET *)s));      fn_1_13F2C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1EFA8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EFA8(s, (c)->right);      }      fn_1_1FBBC(fn_1_1F410(s), &(c)->key);      fn_1_1FB94(fn_1_1F408((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1EFA8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EFA8(s, (c)->right);      }      fn_1_1FBBC(fn_1_1F410(s), &(c)->key);      fn_1_1FB94(fn_1_1F408((void *)((FNSET *)s)), (c), 1);      }      fn_1_1F410(s);      fn_1_1F408((void *)((FNSET *)s));      fn_1_13F2C(b);      }      fn_1_1FB64(s);      fn_1_1FB60(&s->root);      fn_1_13F2C(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1EFA8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EFA8(s, (c)->right);      }      fn_1_1FBBC(fn_1_1F410(s), &(c)->key);      fn_1_1FB94(fn_1_1F408((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1EFA8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EFA8(s, (c)->right);      }      fn_1_1FBBC(fn_1_1F410(s), &(c)->key);      fn_1_1FB94(fn_1_1F408((void *)((FNSET *)s)), (c), 1);      }      fn_1_1F410(s);      fn_1_1F408((void *)((FNSET *)s));      fn_1_13F2C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1EFA8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EFA8(s, (c)->right);      }      fn_1_1FBBC(fn_1_1F410(s), &(c)->key);      fn_1_1FB94(fn_1_1F408((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1EFA8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EFA8(s, (c)->right);      }      fn_1_1FBBC(fn_1_1F410(s), &(c)->key);      fn_1_1FB94(fn_1_1F408((void *)((FNSET *)s)), (c), 1);      }      fn_1_1F410(s);      fn_1_1F408((void *)((FNSET *)s));      fn_1_13F2C(b);      }      fn_1_1FB64(s);      fn_1_1FB60(&s->root);      fn_1_13F2C(a);
    }
    (void)n;
    fn_1_13F2C(n);
}

/* fn_1_1F408 <- m725DLL:fn_1_25E98 (100%) */
/* fn_1_1F408 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_1F408(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_1F410 <- m725DLL:fn_1_25EA0 (100%) */
/* fn_1_1F410 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_1F410(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_1F414 <- m725DLL:fn_1_264A4 (93%) */
/* fn_1_1F414 <- m708DLL:fn_1_17984 (93%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1F414 {
extern "C" const bool lbl_1_data_156C;
extern "C" const bool lbl_1_data_156D;
extern "C" __int_map::node *fn_1_1F710(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1F414(__int_map *self, const __int_pair &value)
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
        p = fn_1_1F710(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_156C);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_156D);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_1F568 <- m725DLL:fn_1_265F8 (100%) */
/* fn_1_1F568 <- m783DLL:fn_1_1FF54 (100%) */
void fn_1_1F568(M783TREE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        M783TNODE *r = (M783TNODE *)&m->root;
        M783TNODE **bp = &m->begin;

        *bp = r;
    }
}

/* fn_1_1F5A8 <- m725DLL:fn_1_26638 (99%) */
/* fn_1_1F5A8 <- m708DLL:fn_1_18118 (99%) */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1F5A8 {
extern "C" char lbl_1_data_158D[];
extern "C" void fn_1_13534(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_15A7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_158D> __map_lbl_1_data_158D;
extern "C" __map_lbl_1_data_158D::node *fn_1_1F5A8(__map_lbl_1_data_158D *self, __map_lbl_1_data_158D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_15A7);
    }
    __map_lbl_1_data_158D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_13534(added, self->root());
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

/* fn_1_1F710 <- m725DLL:fn_1_267A0 (99%) */
/* fn_1_1F710 <- m708DLL:fn_1_18118 (99%) */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1F710 {
extern "C" char lbl_1_data_158D[];
extern "C" void fn_1_13534(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_15A7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_158D> __map_lbl_1_data_158D;
extern "C" __map_lbl_1_data_158D::node *fn_1_1F710(__map_lbl_1_data_158D *self, __map_lbl_1_data_158D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_15A7);
    }
    __map_lbl_1_data_158D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_13534(added, self->root());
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

/* fn_1_1F878 <- m725DLL:fn_1_26908 (96%) */
/* Set erase(iterator). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1F878 {
extern "C" void fn_1_1A7B8(__node_base *removed, __node_base *root);
extern "C" void fn_1_1F878(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1A7B8(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* fn_1_1F9B4 <- m725DLL:fn_1_31404 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_1F9B4(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4 = NULL;
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_1FA10 <- m725DLL:fn_1_26AA0 (100%) */
/* for_each over a circular list that tolerates the callback unlinking/relinking nodes: the nodes are
 * moved to a temporary list and put back one by one before f is called on them. */
void fn_1_1FA10(LNODE *head, void (*f)(void *))
{
    if (!LEmpty(head)) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1FCCC(t);
        fn_1_1FDC0(head, &tmp);
        while (!LEmpty(&tmp)) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_1FD3C(n);
            fn_1_1FD90(n, head);
            f(n);
        }
        fn_1_1FCD8((LNODE *)&tmp, 0);
    }
}

/* fn_1_1FB00 <- m725DLL:fn_1_2E770 (100%) */
/* fn_1_1FB00 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_1FB00(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_1FCD8((struct M784LNode_s *)((M725ICONVEC *)obj), 0);
        if (del > 0) {
            fn_1_13F2C(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_1FB58 <- m725DLL:fn_1_26BE8 (100%) */
/* fn_1_1FB58 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_1FB58(void *p)
{
}

/* fn_1_1FB5C <- m725DLL:fn_1_26BEC (100%) */
/* fn_1_1FB5C <- m784DLL:fn_1_19BEC (100%) */
void fn_1_1FB5C(void *p)
{
}

/* fn_1_1FB60 <- m725DLL:fn_1_26BE8 (100%) */
/* fn_1_1FB60 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_1FB60(void *p)
{
}

/* fn_1_1FB64 <- m725DLL:fn_1_26BEC (100%) */
/* fn_1_1FB64 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_1FB64(void *p)
{
}

/* fn_1_1FB68 <- m725DLL:fn_1_26BF8 (100%) */
/* fn_1_1FB68 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_1FB68(void *alloc, void *p, s32 n)
{
    fn_1_13F2C(p);
}

/* fn_1_1FB90 <- m725DLL:fn_1_26C20 (100%) */
/* fn_1_1FB90 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_1FB90(void *alloc, void *p)
{
}

/* fn_1_1FB94 <- m725DLL:fn_1_26BF8 (100%) */
/* fn_1_1FB94 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_1FB94(void *alloc, void *p, s32 n)
{
    fn_1_13F2C(p);
}

/* fn_1_1FBBC <- m725DLL:fn_1_26C20 (100%) */
/* fn_1_1FBBC <- m784DLL:fn_1_19C24 (100%) */
void fn_1_1FBBC(void *alloc, void *p)
{
}

#pragma dont_inline off
/* fn_1_1FBC0 <- m784DLL:fn_1_1D3F0 (100%) */
void *fn_1_1FBC0(M784HOOK *thisP)
{

    fn_1_21970((M784MODELREC *)thisP, fn_1_1FC88);
    thisP->vtbl = lbl_1_data_15C8;
    fn_1_22278((M784MODELREC *)thisP, thisP);
    return thisP;
}

/* fn_1_1FC14 <- m784DLL:fn_1_1D444 (100%) */
void *fn_1_1FC14(M784HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_15C8;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_21CF0((M784MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_1FC88 <- m777DLL:fn_1_1ABA8 (93%) */
/* Draw hook: forwards to the owner stored in the model's hook data. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1FC88 {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_1FC88(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_1FCCC <- m725DLL:fn_1_26C50 (100%) */
/* List head ctor: empty circular list. */
void fn_1_1FCCC(LNODE *n)
{
    n->next = n;
    n->prev = n;
}

#pragma dont_inline off
/* fn_1_1FCD8 <- m725DLL:fn_1_26C5C (100%) */
/* Unlink (and optionally delete). */
void *fn_1_1FCD8(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            fn_1_13F2C(n);
        }
    }
    return n;
}

#pragma dont_inline on
/* fn_1_1FD3C <- m725DLL:fn_1_26CC0 (100%) */
/* Unlink and reset to a single node list. */
void fn_1_1FD3C(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

#pragma dont_inline off
/* fn_1_1FD60 <- m725DLL:fn_1_26CE4 (100%) */
/* Insert n after pos. */
void fn_1_1FD60(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

#pragma dont_inline on
/* fn_1_1FD90 <- m725DLL:fn_1_26D14 (100%) */
/* Insert n before pos. */
void fn_1_1FD90(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

#pragma dont_inline off
/* fn_1_1FDC0 <- m725DLL:fn_1_26D44 (100%) */
/* Move every node of a in front of b (list::splice). */
void fn_1_1FDC0(LNODE *a, LNODE *b)
{
    if (!LEmpty(a)) {
        LNODE *pos = b;
        LNODE *first = a->next;
        LNODE *last = a->prev;

        a->next = a;
        a->prev = a;
        first->prev = pos->prev;
        last->next = pos;
        pos->prev->next = first;
        pos->prev = last;
    }
}

/* fn_1_1FE48 <- m725DLL:fn_1_26DCC (100%) */
/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_1FE48(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1FF00(cmp, (LSN *)thisP->next);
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

/* fn_1_1FF00 <- m725DLL:fn_1_26E84 (88%) */
/* fn_1_1FF00 <- m784DLL:fn_1_1D730 (88%) */
LSN * fn_1_1FF00(LSNCMP cmp, LSN *head)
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
    second = fn_1_205A8(first);
    first = fn_1_1FF00(cmp, first);
    second = fn_1_1FF00(cmp, second);
    return fn_1_205FC(cmp, first, second);
}

#pragma dont_inline on
/* fn_1_205A8 <- m725DLL:fn_1_2752C (100%) */
/* fn_1_205A8 <- m784DLL:fn_1_1DDD8 (100%) */
LSN *fn_1_205A8(LSN *a)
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

/* fn_1_205FC <- m725DLL:fn_1_27580 (100%) */
/* fn_1_205FC <- m784DLL:fn_1_1DE2C (100%) */
LSN *fn_1_205FC(LSNCMP cmp, LSN *a, LSN *b)
{
    LSN head;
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

/* fn_1_206A8 <- m725DLL:fn_1_27948 (100%) */
/* fn_1_206A8 <- m784DLL:GameShell_ctor (100%) */
GAMESHELL *fn_1_206A8(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_28 = thisP;
    thisP->vtbl = &lbl_1_data_15D8;
    thisP->mode = 0;
    thisP->retHis = 1;
    fn_1_281FC();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_2072C <- m784DLL:GameShell_dtor (98%) */
GAMESHELL *fn_1_2072C(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_15D8;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = lbl_1_bss_28;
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
            lbl_1_bss_28 = NULL;
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_20834 <- m725DLL:fn_1_27AD4 (96%) */
/* fn_1_20834 <- m702DLL:GameShell_Start (96%) */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_20834 {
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
extern "C" void fn_1_20934(OMOBJ *object);
extern "C" void fn_1_20834(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, fn_1_20934);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_208B8 <- m725DLL:fn_1_27B58 (95%) */
/* Shell start for actor minigames: the object manager comes from MgActorObjectSetup. */
#pragma cplusplus on
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_208B8(GAMESHELL *volatile shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, fn_1_20934);
}
#pragma cplusplus off
#pragma dont_inline on

#pragma dont_inline off
/* fn_1_20920 <- m725DLL:fn_1_2A098 (100%) */
/* fn_1_20920 <- m784DLL:fn_1_20628 (100%) */
void fn_1_20920(void)
{
    lbl_1_bss_BD = 1;
}

/* fn_1_20934 <- m725DLL:fn_1_27BD4 (100%) */
/* fn_1_20934 <- m702DLL:GameShell_ObjFunc (100%) */
void fn_1_20934(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_20FF0();
        if (lbl_1_bss_BD == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_20A44;
    } else {
        GAMESHELL *shell = ShellGet_702();

        fn_1_209D8(shell);
    }
}

/* fn_1_209D8 <- m725DLL:fn_1_27C78 (99%) */
/* fn_1_209D8 <- m702DLL:GameShell_IsFinal (99%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_209D8 {
struct OMOBJMAN;
/* C++ view of GAMESHELL (port of m782 fn_1_1C42C). */
class MinigameCore {
public:
    virtual ~MinigameCore();
    virtual void setupObjects(OMOBJMAN *manager) = 0;
    virtual void updateGame();
    virtual void finishGame() = 0;
    /* 0x04 */ s32 winners[8];
    /* 0x24 */ s32 returnHistory;
    /* 0x28 */ s32 messageId;
    /* 0x2C */ s32 messageFrames;
};
extern "C" void fn_1_209D8(MinigameCore *self)
{
    s32 done;

    self->updateGame();
    done = 0;
    if (self->messageFrames > 0 && --self->messageFrames == 0) {
        done = 1;
    }
    (void)done; /* MATCH HACK */
}
extern "C" void fn_1_20A44(OMOBJ *obj)
{
    MinigameCore *core = (MinigameCore *)ShellGet_702();

    if (WipeCheckEnd()) {
        fn_1_209D8(core);
        return;
    }
    core->finishGame();
    delete core;
    CharModelKill(-1);
    omOvlReturnEx(lbl_1_bss_BC == 0 ? 1 : core->returnHistory, 1);
}
class __done;
}
}
#pragma cplusplus reset

/* fn_1_20A44 <- m725DLL:fn_1_27CE4 (99%) */
/* fn_1_20A44 <- m702DLL:GameShell_ExitObjFunc (99%) */

/* fn_1_20B40 <- m725DLL:fn_1_27DE0 (99%) */
/* Adds a player to the first free winner slot. */
void fn_1_20B40(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_28;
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

/* fn_1_20BB4 <- m725DLL:fn_1_27E54 (99%) */
/* True when the player is in the shell winner list. */
s32 fn_1_20BB4(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_28;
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

/* fn_1_20C28 <- m725DLL:fn_1_27EC8 (99%) */
/* fn_1_20C28 <- m783DLL:fn_1_21614 (99%) */
void fn_1_20C28(void)
{
    GAMESHELL *a = lbl_1_bss_28;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

/* fn_1_20C88 <- m725DLL:fn_1_27F28 (99%) */
/* fn_1_20C88 <- m783DLL:fn_1_21674 (99%) */
void fn_1_20C88(void)
{
    GAMESHELL *a = lbl_1_bss_28;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

/* fn_1_20CE8 <- m725DLL:fn_1_27F88 (89%) */
/* fn_1_20CE8 <- m783DLL:fn_1_216D4 (89%) */
u8 fn_1_20CE8(void)
{
    GAMESHELL *a = lbl_1_bss_28;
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

#pragma dont_inline on
/* fn_1_20D64 <- m725DLL:fn_1_28004 (92%) */
/* Show the result window: players are ranked by their GwPlayerConf group (lower first). */
#pragma dont_inline off
void fn_1_20D64(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = lbl_1_bss_28;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_B4;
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
#pragma dont_inline on

#pragma dont_inline off
/* fn_1_20F44 <- m725DLL:fn_1_281E4 (99%) */
/* Shows the record message (not in battle minigames). */
void fn_1_20F44(s32 volatile record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = lbl_1_bss_28;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

#pragma dont_inline on
/* fn_1_20FC4 <- m725DLL:fn_1_28264 (100%) */
/* fn_1_20FC4 <- m784DLL:WipeFadeIn (100%) */
void fn_1_20FC4(void)
{
    WipeCreate(1, 5, 60);
}

#pragma dont_inline off
/* fn_1_20FF0 <- m725DLL:fn_1_28290 (100%) */
/* fn_1_20FF0 <- m702DLL:WipeFadeOut (100%) */
void fn_1_20FF0(void)
{
    WipeCreate(2, 0, 60);
}

#pragma dont_inline on
/* fn_1_2101C <- m725DLL:fn_1_282BC (100%) */
/* fn_1_2101C <- m784DLL:GameShell_Finish (100%) */
void fn_1_2101C(void)
{
    lbl_1_bss_BC = 1;
    omSysExitReq = 1;
}

#pragma dont_inline reset
/* fn_1_21040 <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_21040 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_21040(void)
{
}

#pragma dont_inline on
/* fn_1_21044 <- m725DLL:fn_1_282E4 (100%) */
/* fn_1_21044 <- m784DLL:GameShell_FadeOutWait (100%) */
void fn_1_21044(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        fn_1_283D0(thread, 0);
    }
}

/* fn_1_210A4 <- m725DLL:fn_1_28344 (100%) */
/* fn_1_210A4 <- m784DLL:GameShell_FadeInWait (100%) */
void fn_1_210A4(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        fn_1_283D0(thread, 0);
    }
}

/* fn_1_21104 <- m725DLL:fn_1_31404 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_21104(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = NULL;
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_21160 <- m725DLL:fn_1_28400 (100%) */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_21160(void)
{
    lbl_1_bss_B0 = fn_1_5BF0(2);
    lbl_1_bss_B4 = (s32)fn_1_5BDC(3.5);
    lbl_1_bss_B8 = (s32)fn_1_5BDC(3.5);
}

#pragma dont_inline reset
/* fn_1_211E0 <- m725DLL:fn_1_2CF74 (100%) */
/* fn_1_211E0 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_211E0(void)
{
}

/* One axis (x, y or z, upper or lower case; negative = reversed) of the rotation matrix of the quaternion q (x y z w). */
void fn_1_211E4(Vec *out, f32 *q, s32 axis)
{
    f64 x = q[0];
    f64 y = q[1];
    f64 z = q[2];
    f64 w = q[3];
    f64 a;
    f64 b;
    f64 c;
    u32 neg = (u32)axis >> 31;
    s32 ax;

    if ((u8)neg != 0) { // MATCH HACK
        ax = -axis;
    } else {
        ax = axis;
    }
    switch (ax) {
    case 0x58:
    case 0x78:
        a = w * w + x * x - y * y - z * z;
        b = 2.0 * (x * y + w * z);
        c = 2.0 * (x * z - w * y);
        break;
    case 0x59:
    case 0x79:
        a = 2.0 * (x * y - w * z);
        b = y * y + (w * w - x * x) - z * z;
        c = 2.0 * (y * z + w * x);
        break;
    case 0x5A:
    case 0x7A:
        a = 2.0 * (x * z + w * y);
        b = 2.0 * (y * z - w * x);
        c = z * z + (w * w - x * x - y * y);
        break;
    default:
        return;
    }
    if ((u8)neg != 0) { // MATCH HACK
        a = -a;
        b = -b;
        c = -c;
    }
    out->x = a;
    out->y = b;
    out->z = c;
}

#pragma dont_inline off
/* fn_1_21418 <- m781DLL:fn_1_1E99C (95%) */
/* Quaternion rotating direction a onto direction b (half angle via sqrt(2 + 2 dot)). */
void fn_1_21418(Quaternion *q, Vec *a, Vec *b)
{
    Vec na;
    Vec nb;
    Vec cross;
    f32 d1;
    f32 d2;
    f64 s;

    PSVECNormalize(a, &na);
    PSVECNormalize(b, &nb);
    d1 = PSVECDotProduct(&na, &nb);
    d2 = d1;
    s = sqrt(2.0 + 2.0 * d2);
    q->w = s / 2.0;
    s = 1.0 / s;
    PSVECCrossProduct(&na, &nb, &cross);
    q->x = cross.x * s;
    q->y = cross.y * s;
    q->z = cross.z * s;
}

/* fn_1_21774 <- m725DLL:fn_1_28484 (100%) */
/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_21774(M784MODELREC *thisP)
{
    if (lbl_1_bss_C0 != 0) {
        fn_1_21D38(thisP, 0x4000);
    }
    if (lbl_1_bss_C1 != 0) {
        fn_1_21D38(thisP, 0x40000040);
        fn_1_21D38(thisP, 0x40000001);
    }
}

/* fn_1_217F0 <- m725DLL:fn_1_28500 (100%) */
/* fn_1_217F0 <- m784DLL:fn_1_1EA90 (100%) */
M784MODELREC *fn_1_217F0(M784MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_21774(thisP);
    return thisP;
}

/* fn_1_2188C <- m725DLL:fn_1_2859C (100%) */
/* fn_1_2188C <- m784DLL:fn_1_1EB2C (100%) */
M784MODELREC *fn_1_2188C(M784MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_218D0(thisP, dataNum);
    return thisP;
}

/* fn_1_218D0 <- m725DLL:fn_1_285E0 (100%) */
/* fn_1_218D0 <- m784DLL:fn_1_1EB70 (100%) */
void fn_1_218D0(M784MODELREC *thisP, s32 dataNum)
{
    fn_1_21CF0(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_21774(thisP);
}

/* fn_1_21970 <- m725DLL:fn_1_28680 (100%) */
/* fn_1_21970 <- m784DLL:fn_1_1EC10 (100%) */
void *fn_1_21970(M784MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_21774(thisP);
    return thisP;
}

/* fn_1_21A0C <- m725DLL:fn_1_2871C (100%) */
/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_21A0C(s32 n)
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

/* fn_1_21A78 <- m725DLL:fn_1_28788 (100%) */
/* fn_1_21A78 <- m784DLL:fn_1_1ED18 (100%) */
M784MODELREC *fn_1_21A78(M784MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_21A0C(kind));

    thisP->model = id;
    fn_1_21774(thisP);
    return thisP;
}

/* fn_1_21B8C <- m725DLL:fn_1_2889C (100%) */
/* Copy constructor: link to the source model. */
M784MODELREC *fn_1_21B8C(M784MODELREC *thisP, M784MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_21774(thisP);
    return thisP;
}

/* fn_1_21C3C <- m725DLL:fn_1_2894C (100%) */
/* fn_1_21C3C <- m784DLL:fn_1_1EEDC (100%) */
M784MODELREC *fn_1_21C3C(M784MODELREC *thisP, M784MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_21774(thisP);
    return thisP;
}

/* fn_1_21CF0 <- m725DLL:fn_1_28A00 (99%) */
/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_21CF0(M784MODELREC *thisP, s16 id)
{
    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

/* fn_1_21D38 <- m725DLL:fn_1_28A48 (100%) */
/* fn_1_21D38 <- m784DLL:fn_1_1EFD8 (100%) */
void fn_1_21D38(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

/* fn_1_21D70 <- m725DLL:fn_1_28A80 (100%) */
/* fn_1_21D70 <- m784DLL:fn_1_1F010 (100%) */
void fn_1_21D70(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

/* fn_1_21DA8 <- m725DLL:fn_1_28AB8 (100%) */
/* fn_1_21DA8 <- m784DLL:fn_1_17340 (100%) */
u32 fn_1_21DA8(M784MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* fn_1_21DDC <- m725DLL:fn_1_28AEC (100%) */
/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_21DDC(M784MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

/* fn_1_21E58 <- m725DLL:fn_1_28B68 (100%) */
/* fn_1_21E58 <- m784DLL:fn_1_1F0F8 (100%) */
void fn_1_21E58(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_21EA0 <- m725DLL:fn_1_28BB0 (100%) */
/* fn_1_21EA0 <- m784DLL:fn_1_1F140 (100%) */
Vec *fn_1_21EA0(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

/* fn_1_21EE8 <- m725DLL:fn_1_28BF8 (100%) */
/* fn_1_21EE8 <- m784DLL:fn_1_1F188 (100%) */
void fn_1_21EE8(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_21F30 <- m725DLL:fn_1_28C40 (100%) */
/* fn_1_21F30 <- m784DLL:fn_1_1F1D0 (100%) */
Vec *fn_1_21F30(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* fn_1_21F78 <- m725DLL:fn_1_28C88 (100%) */
/* Y rotation only. */
void fn_1_21F78(M784MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

/* fn_1_21FC8 <- m725DLL:fn_1_28CD8 (100%) */
/* fn_1_21FC8 <- m784DLL:fn_1_1F268 (100%) */
f32 fn_1_21FC8(M784MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

/* fn_1_22004 <- m725DLL:fn_1_28D14 (100%) */
/* fn_1_22004 <- m784DLL:fn_1_1759C (100%) */
void fn_1_22004(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_2204C <- m725DLL:fn_1_28D5C (100%) */
/* fn_1_2204C <- m784DLL:fn_1_1F2EC (100%) */
void fn_1_2204C(M784MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

/* fn_1_22094 <- m725DLL:fn_1_28DA4 (100%) */
/* fn_1_22094 <- m784DLL:fn_1_1F334 (100%) */
void fn_1_22094(M784MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

/* fn_1_220CC <- m725DLL:fn_1_28DDC (100%) */
/* fn_1_220CC <- m784DLL:fn_1_1F36C (100%) */
void fn_1_220CC(M784MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

/* fn_1_22104 <- m725DLL:fn_1_28E14 (100%) */
/* fn_1_22104 <- m784DLL:fn_1_1F3A4 (100%) */
void fn_1_22104(M784MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

/* fn_1_2213C <- m725DLL:fn_1_28E4C (100%) */
/* fn_1_2213C <- m784DLL:fn_1_1F3DC (100%) */
u8 fn_1_2213C(M784MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

#pragma dont_inline on
/* fn_1_22188 <- m725DLL:fn_1_28E98 (100%) */
/* Light params of the named light object of the model. */
void fn_1_22188(M782MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)m->id, name);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

/* fn_1_221F0 <- m725DLL:fn_1_28F00 (100%) */
/* fn_1_221F0 <- m782DLL:fn_1_1D6B4 (100%) */
void fn_1_221F0(M782MODEL *m, u8 dynamicF)
{
    Hu3DModelLightInfoSet(m->id, (u8)!dynamicF);
}

#pragma dont_inline off
/* fn_1_22234 <- m725DLL:fn_1_28F44 (100%) */
/* Ambient colour (R, B, G order as stored). */
void fn_1_22234(M784MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

/* fn_1_22278 <- m725DLL:fn_1_28F88 (100%) */
/* fn_1_22278 <- m784DLL:fn_1_1F518 (100%) */
void fn_1_22278(M784MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

/* fn_1_22298 <- m725DLL:fn_1_28FA8 (100%) */
/* fn_1_22298 <- m784DLL:fn_1_1F538 (100%) */
Mtx *fn_1_22298(M784MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

/* fn_1_222B8 <- m725DLL:fn_1_28FC8 (100%) */
/* fn_1_222B8 <- m784DLL:fn_1_1F558 (100%) */
void fn_1_222B8(M784MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

/* fn_1_22320 <- m725DLL:fn_1_29030 (100%) */
/* fn_1_22320 <- m784DLL:fn_1_1F5C0 (100%) */
void fn_1_22320(M784MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

/* fn_1_22364 <- m725DLL:fn_1_29074 (100%) */
/* fn_1_22364 <- m784DLL:fn_1_1F604 (100%) */
M784NODE *fn_1_22364(M784MODELREC *thisP, const char *name)
{
    M784NODE *obj = (M784NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* fn_1_223B0 <- m725DLL:fn_1_290C0 (100%) */
/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_223B0(M784MODELREC *thisP, M784VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            fn_1_4C84((M784INTVEC *)out, (s32 *)at, 1, (s32 *)(void **)obj);
        }
    }
}

/* fn_1_2245C <- m725DLL:fn_1_2916C (100%) */
/* fn_1_2245C <- m784DLL:fn_1_1F6FC (100%) */
void fn_1_2245C(M784MODELREC *thisP, M784VEC *out, char *name)
{
    M784VEC tmp;
    M784VEC *a = &tmp;
    M784VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_15D38((M784VEC *)b, 1, (s32 *)&name);
    fn_1_22614(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        fn_1_13F2C(d);
    }
}

#pragma dont_inline reset
/* fn_1_224F4 <- m725DLL:fn_1_2CFA8 (100%) */
/* fn_1_224F4 <- m781DLL:fn_1_24E00 (100%) */
M784INTVEC *fn_1_224F4(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13F2C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_22588 <- m725DLL:fn_1_2D06C (100%) */
/* fn_1_22588 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_22588(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13F2C(d);
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_22614 <- m725DLL:fn_1_29324 (94%) */
/* fn_1_22614 <- m784DLL:fn_1_1F8B4 (94%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_22614 {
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
extern "C" void fn_1_4C84(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_2339C(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { fn_1_4C84(this, end(), 1, value); }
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
        fn_1_4C84(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_2339C(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_22614(s16 *model, NameList *found, NameList *names)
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

/* fn_1_22790 <- m725DLL:fn_1_294A0 (100%) */
/* fn_1_22790 <- m784DLL:fn_1_1FA30 (100%) */
void fn_1_22790(M784MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

/* fn_1_227C0 <- m725DLL:fn_1_294D0 (100%) */
/* Object visibility bits live in the const data (+8) flags. */
void fn_1_227C0(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

/* fn_1_22824 <- m725DLL:fn_1_29660 (100%) */
/* fn_1_22824 <- m784DLL:fn_1_1FBF0 (100%) */
void fn_1_22824(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

/* fn_1_22888 <- m725DLL:fn_1_29598 (100%) */
/* fn_1_22888 <- m784DLL:fn_1_1FB28 (100%) */
void fn_1_22888(M784MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

/* fn_1_228B8 <- m725DLL:fn_1_295C8 (100%) */
/* fn_1_228B8 <- m784DLL:fn_1_1FB58 (100%) */
void fn_1_228B8(M784MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

/* fn_1_228E8 <- m725DLL:fn_1_295F8 (100%) */
/* fn_1_228E8 <- m784DLL:fn_1_1FB88 (100%) */
void fn_1_228E8(M784MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

/* fn_1_22920 <- m725DLL:fn_1_29630 (100%) */
/* fn_1_22920 <- m784DLL:fn_1_1FBC0 (100%) */
void fn_1_22920(M784MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

/* fn_1_22950 <- m725DLL:fn_1_29660 (100%) */
/* fn_1_22950 <- m784DLL:fn_1_1FBF0 (100%) */
void fn_1_22950(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* fn_1_229B4 <- m725DLL:fn_1_296C4 (100%) */
/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_229B4(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

/* fn_1_22A14 <- m725DLL:fn_1_29724 (100%) */
/* fn_1_22A14 <- m784DLL:fn_1_1FCB4 (100%) */
void fn_1_22A14(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

/* fn_1_22A74 <- m725DLL:fn_1_29784 (100%) */
/* fn_1_22A74 <- m784DLL:fn_1_1FD14 (100%) */
void fn_1_22A74(M784MODELREC *thisP, char *objName)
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

/* fn_1_22B08 <- m725DLL:fn_1_29818 (100%) */
/* fn_1_22B08 <- m784DLL:fn_1_1FDA8 (100%) */
void fn_1_22B08(M784MODELREC *thisP, char *objName)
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

/* fn_1_22B9C <- m725DLL:fn_1_298AC (100%) */
/* fn_1_22B9C <- m784DLL:fn_1_1FE3C (100%) */
Vec *fn_1_22B9C(M784MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

/* fn_1_22BEC <- m725DLL:fn_1_298FC (100%) */
/* fn_1_22BEC <- m784DLL:fn_1_1FE8C (100%) */
void fn_1_22BEC(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

/* fn_1_22C24 <- m725DLL:fn_1_29934 (100%) */
/* fn_1_22C24 <- m784DLL:fn_1_1FEC4 (100%) */
void fn_1_22C24(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

/* fn_1_22C5C <- m725DLL:fn_1_2996C (100%) */
/* fn_1_22C5C <- m784DLL:fn_1_1FEFC (100%) */
void fn_1_22C5C(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

/* fn_1_22C94 <- m725DLL:fn_1_299A4 (100%) */
/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_22C94(M784MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

/* fn_1_22D0C <- m725DLL:fn_1_29A1C (100%) */
/* fn_1_22D0C <- m784DLL:fn_1_1FFAC (100%) */
f32 fn_1_22D0C(M784MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

/* fn_1_22D90 <- m725DLL:fn_1_29AA0 (100%) */
/* fn_1_22D90 <- m784DLL:fn_1_20030 (100%) */
f32 fn_1_22D90(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

/* fn_1_22DC4 <- m725DLL:fn_1_29AD4 (100%) */
/* fn_1_22DC4 <- m784DLL:fn_1_20064 (100%) */
f32 fn_1_22DC4(M784MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

/* fn_1_22DF8 <- m725DLL:fn_1_29B08 (100%) */
/* fn_1_22DF8 <- m784DLL:fn_1_20098 (100%) */
f32 fn_1_22DF8(M784MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

/* fn_1_22E2C <- m725DLL:fn_1_29B3C (100%) */
/* fn_1_22E2C <- m784DLL:fn_1_200CC (100%) */
f32 fn_1_22E2C(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

/* fn_1_22E60 <- m725DLL:fn_1_29B70 (100%) */
/* fn_1_22E60 <- m784DLL:fn_1_20100 (100%) */
f32 fn_1_22E60(M784MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

/* fn_1_22E94 <- m725DLL:fn_1_29BA4 (100%) */
/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_22E94(M784MODELREC *thisP, f32 speed, u8 inFrames)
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

/* fn_1_22F9C <- m725DLL:fn_1_29CAC (100%) */
/* fn_1_22F9C <- m784DLL:fn_1_2023C (100%) */
void fn_1_22F9C(M784MODELREC *thisP, f32 speed, u8 inFrames)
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

/* fn_1_2303C <- m725DLL:fn_1_29D4C (100%) */
/* fn_1_2303C <- m784DLL:fn_1_202DC (100%) */
u8 fn_1_2303C(M784MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* fn_1_230A4 <- m725DLL:fn_1_29DB4 (100%) */
/* Shape motion finished? (1 when there is none) */
s32 fn_1_230A4(M784MODELREC *thisP)
{
    u32 attr;
    f32 mx;
    f32 t0;
    f32 t;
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

/* fn_1_231CC <- m725DLL:fn_1_29EDC (100%) */
/* fn_1_231CC <- m784DLL:fn_1_2046C (100%) */
u8 fn_1_231CC(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

/* fn_1_23210 <- m725DLL:fn_1_29F20 (100%) */
/* fn_1_23210 <- m784DLL:fn_1_204B0 (100%) */
void fn_1_23210(M784MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

/* fn_1_23240 <- m725DLL:fn_1_29F50 (100%) */
/* fn_1_23240 <- m784DLL:fn_1_204E0 (100%) */
void fn_1_23240(M784MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

/* fn_1_23270 <- m725DLL:fn_1_29F80 (100%) */
/* fn_1_23270 <- m784DLL:fn_1_20510 (100%) */
void fn_1_23270(M784MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

/* fn_1_232B0 <- m725DLL:fn_1_29FC0 (100%) */
/* fn_1_232B0 <- m784DLL:fn_1_20550 (100%) */
void fn_1_232B0(M784MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

/* fn_1_232F0 <- m725DLL:fn_1_2A000 (100%) */
/* fn_1_232F0 <- m784DLL:fn_1_20590 (100%) */
void fn_1_232F0(M784MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

/* fn_1_23320 <- m725DLL:fn_1_2A030 (100%) */
/* Moves model `dst` to the position of an object of this model. */
void fn_1_23320(M784MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

/* fn_1_23374 <- m725DLL:fn_1_2A098 (100%) */
/* fn_1_23374 <- m784DLL:fn_1_20628 (100%) */
void fn_1_23374(void)
{
    lbl_1_bss_C0 = 1;
}

/* fn_1_23388 <- m725DLL:fn_1_2A098 (100%) */
/* fn_1_23388 <- m784DLL:fn_1_20628 (100%) */
void fn_1_23388(void)
{
    lbl_1_bss_C1 = 1;
}

/* fn_1_2339C <- m725DLL:fn_1_2A0AC (100%) */
/* fn_1_2339C <- m784DLL:fn_1_2063C (100%) */
void **fn_1_2339C(M784VEC *v, void **it)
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
/* fn_1_2342C <- m777DLL:fn_1_1E87C (100%) */
/* Copy constructor: links to another model, empty cache. */
M777MODEL2 *fn_1_2342C(M777MODEL2 *m, M777MODEL *src)
{
    fn_1_2188C((struct M784ModelRec_s *)&m->m, (s32)src);
    {
        M777VECV *m1 = &m->motions;
        M777VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

#pragma dont_inline off
/* fn_1_23498 <- m725DLL:fn_1_2E710 (100%) */
/* fn_1_23498 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_23498(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_24340(p, 0);
        }
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_234F8 <- m725DLL:fn_1_2E770 (100%) */
/* fn_1_234F8 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_234F8(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_24340((struct M784Vec_s *)((M725ICONVEC *)obj), 0);
        if (del > 0) {
            fn_1_13F2C(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_23550 <- m777DLL:fn_1_1E87C (100%) */
/* Copy constructor: links to another model, empty cache. */
M777MODEL2 *fn_1_23550(M777MODEL2 *m, M777MODEL *src)
{
    fn_1_21C3C((struct M784ModelRec_s *)&m->m, (struct M784ModelRec_s *)src);
    {
        M777VECV *m1 = &m->motions;
        M777VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

/* fn_1_235BC <- m777DLL:fn_1_1E8E8 (100%) */
void *fn_1_235BC(M777MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_24340((struct M784Vec_s *)&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_21CF0((struct M784ModelRec_s *)&m->m, -1);
            }
        }
        if (del > 0) {
            fn_1_13F2C(m);
        }
    }
    return m;
}

/* fn_1_23648 <- m777DLL:fn_1_1E974 (99%) */
/* Loads the joint motion data for key and caches it. */
typedef struct M749MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M749MOTENT;
void fn_1_23648(M777MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M749MOTENT *pos;
    M749MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.id;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M749MOTENT *)*pd + c->motions.count;
    fn_1_23D08((M784INTVEC *)((M749VEC *)&c->motions), (M784MOTENT *)pos, 1, (M784MOTENT *)(&ent));
}

/* fn_1_236E4 <- m777DLL:fn_1_1EA10 (98%) */
/* Same for a list of keys. */
void fn_1_236E4(M777MODEL2 *c, u32 *keys, s32 n)
{
    u32 *p;
    u32 key;
    void **pd;
    u32 *end;
    s16 mot;
    void *d;
    u32 k2;
    s16 m2;
    s16 mid;
    M784MOTENT *pos;

    end = keys + n;
    for (p = keys; p != end; p++) {
        M784MOTENT ent;

        key = *p;
        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.id;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M784MOTENT *)*pd + c->motions.count;
        fn_1_23D08((struct M784IntVec_s *)&c->motions, pos, 1, &ent);
    }
}

/* fn_1_237A8 <- m777DLL:fn_1_1EAD4 (100%) */
/* Switches to the cached motion for key; attr bits 0x40000007 are set, the rest reset. */
void fn_1_237A8(M777MODEL2 *c, u32 key, s32 attr)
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

    e0 = (s16)(s32)c->m.id;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->m.id;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_23B8C((struct M741Model2_s *)c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->m.id;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->m.id;
        Hu3DMotionSpeedSet(e2, lbl_1_rodata_C70);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_21D70((struct M784ModelRec_s *)&c->m, resetBits);
        fn_1_21D38((struct M784ModelRec_s *)&c->m, setBits);
    }
}

/* fn_1_2389C <- m777DLL:fn_1_1EBC8 (99%) */
/* Blends into the cached motion for key unless it is already current or being shifted to. */
void fn_1_2389C(M777MODEL2 *c, u32 key, f32 a, f32 b, u32 flags)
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

    e0 = (s16)(s32)c->m.id;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->m.id;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    e2 = (s16)(s32)c->m.id;
    shift = Hu3DMotionShiftIDGet(e2);
    if (shift > 0) {
        sel = shift;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_23B8C((struct M741Model2_s *)c, key);
    if (mot != target) {
        fn_1_21D38((struct M784ModelRec_s *)&c->m, 0x40000002);
        e3 = (s16)(s32)c->m.id;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.id;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_C70);
    }
}

/* fn_1_239B0 <- m777DLL:fn_1_1ECDC (100%) */
void fn_1_239B0(M777MODEL2 *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_23B8C((struct M741Model2_s *)c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_C70);
}

/* fn_1_23A28 <- m777DLL:fn_1_1ED54 (100%) */
void fn_1_23A28(M777MODEL2 *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_23B8C((struct M741Model2_s *)c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_C70);
    fn_1_21D70((struct M784ModelRec_s *)&c->m, 0x400001C0);
    fn_1_21D38((struct M784ModelRec_s *)&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_22C5C((struct M784ModelRec_s *)&c->m, fn_1_22E60((struct M784ModelRec_s *)&c->m));
    }
}

/* fn_1_23AF8 <- m784DLL:fn_1_14B5C (100%) */
void fn_1_23AF8(M784CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_23B8C((struct M741Model2_s *)c, key), attr);
}

/* fn_1_23B34 <- m777DLL:fn_1_1EE60 (83%) */
/* True while no shift motion is playing (shift id < 0 is the sign bit test). */
s32 fn_1_23B34(M777MODEL2 *volatile c)
{
    s16 mdl = (s16)(s32)c->m.id;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}

#pragma dont_inline reset
/* fn_1_23B78 <- m741DLL:fn_1_214B8 (100%) */
s32 fn_1_23B78(M784MOTENT *e, u32 key)
{
    return e->key == key;
}

/* fn_1_23B8C <- m741DLL:fn_1_214CC (90%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_23B8C {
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

extern "C" void fn_1_23D08(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_23B78(const MotionRecord &record, u32 dataNum);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" s16 Hu3DJointMotion(s16 model, void *data);
struct MotionModel {
    s16 model;
    s16 modelId() { return s32(model); }
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_23D08(this, end(), 1, value); }
inline void createModelMotion(MotionModel *owner, u32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    s16 motionId = Hu3DJointMotion(owner->modelId(), data);
    owner->motions.push_back(make_pair(dataNum, s16(motionId)));
}
extern "C" s16 fn_1_23B8C(MotionModel *owner, u32 dataNum)
{
    MotionRecord *record = owner->motions.begin();
    MotionRecord *last = owner->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_23B78), dataNum));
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

#pragma dont_inline off
/* fn_1_23D08 <- m781DLL:fn_1_150A4 (67%) */
/* vector<M784MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_23D08(M784INTVEC *v, M784MOTENT *volatile pos, u32 n, M784MOTENT *val)
{
    M784MOTENT *val2;
    M784MOTENT *end;
    M784MOTENT *p;
    M784MOTENT *p1;
    M784MOTENT *q1;
    M784MOTENT *q2;
    M784MOTENT *pf;
    M784MOTENT *r19;
    M784MOTENT *r18;
    M784MOTENT *r17;
    M784MOTENT *q;
    M784INTVEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M784MOTENT *volatile pe;
    volatile u32 newCount;
    M784MOTENT *volatile oldEnd;
    volatile u32 kk;
    M784INTVEC *volatile vp;
    M784INTVEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M784MOTENT *volatile bs;
    M784MOTENT *volatile bd;


    M784MOTENT *volatile rl1;
    M784MOTENT *volatile rl2;
    M784MOTENT *volatile rl3;
    void *volatile dl;
    M784MOTENT *volatile t_c0;
    M784MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M784INTVEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M784INTVEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M784MOTENT *volatile t_90;
    M784MOTENT *volatile t_8c;
    M784MOTENT *volatile t_88;
    M784MOTENT *volatile t_84;
    M784MOTENT *volatile t_80;
    M784MOTENT *volatile t_7c;
    M784MOTENT *volatile t_78;
    M784MOTENT *volatile t_74;
    M784MOTENT *volatile t_70;
    M784MOTENT *volatile t_6c;
    M784MOTENT *volatile t_68;
    M784MOTENT *volatile t_64;
    M784MOTENT *volatile t_60;
    M784INTVEC *volatile t_5c;
    M784INTVEC *volatile t_58;
    M784INTVEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M784MOTENT *volatile t_44;
    void **volatile t_40;
    M784MOTENT *volatile t_3c;
    M784MOTENT *volatile t_38;
    M784MOTENT *volatile t_34;
    M784MOTENT *volatile t_30;
    M784MOTENT *volatile t_2c;
    M784MOTENT *volatile t_28;
    M784MOTENT *volatile t_24;
    M784MOTENT *volatile t_20;
    M784MOTENT *volatile t_1c;
    M784MOTENT *volatile t_18;
    M784MOTENT *volatile t_14;
    M784MOTENT *volatile t_10;
    M784MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], (char *)lbl_1_data_1640);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = (void **)&v->data;
        t_90 = (M784MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M784_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M784_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M784_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
        nb1 = fn_1_13E2C(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_165D);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = (s32 *)nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = (M784MOTENT *)tmp.data;
        t_48 = (void **)&v->data;
        t_44 = *t_48;
        q = t_44;
        t_40 = (void **)&v->data;
        t_3c = (M784MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M784_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M784_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M784_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
            v->data = (s32 *)sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_243CC((M784VEC *)&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            fn_1_13F2C(dl);
        }
    }
}

#pragma dont_inline on
/* fn_1_24340 <- m725DLL:fn_1_23650 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_24340(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_243CC(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_13F2C(d);
        }
        if (del > 0) {
            fn_1_13F2C(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* fn_1_243CC <- m725DLL:fn_1_236DC (95%) */
/* fn_1_243CC <- m784DLL:fn_1_19E7C (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_243CC {
extern "C" void fn_1_243CC(__vector<__words<2> > *self)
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
/* fn_1_24428 <- m725DLL:fn_1_2A13C (100%) */
/* init_genrand. */
void fn_1_24428(M784MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* fn_1_2449C <- m725DLL:fn_1_2A1B0 (100%) */
/* init_by_array. */
void fn_1_2449C(M784MT *r, u32 *key, u32 len)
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
/* fn_1_24660 <- m725DLL:fn_1_2A374 (100%) */
/* fn_1_24660 <- m784DLL:fn_1_20904 (100%) */
u32 fn_1_24660(M784MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_CB0[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_CB0[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_CB0[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* fn_1_247EC <- m725DLL:fn_1_2A500 (100%) */
/* genrand_int31: the tempered word >> 1. */
u32 fn_1_247EC(M784MT *r)
{
    return fn_1_24660(r) >> 1;
}

/* fn_1_24984 <- m725DLL:fn_1_2A698 (100%) */
/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_24984(M784MT *r)
{
    return fn_1_24660(r) * 2.3283064e-10f;
}

/* fn_1_24B48 <- m725DLL:fn_1_2A85C (100%) */
/* fn_1_24B48 <- m784DLL:fn_1_20DEC (100%) */
f32 fn_1_24B48(M784MT *r)
{
    return fn_1_24660(r) * 2.3283064e-10f;
}

/* fn_1_24D0C <- m725DLL:fn_1_2AA20 (100%) */
/* fn_1_24D0C <- m784DLL:fn_1_20FB0 (100%) */
f32 fn_1_24D0C(M784MT *r)
{
    return (0.5f + fn_1_24660(r)) * 2.3283064e-10f;
}

/* fn_1_24EE0 <- m725DLL:fn_1_2ABF4 (100%) */
/* fn_1_24EE0 <- m784DLL:fn_1_21184 (100%) */
f64 fn_1_24EE0(M784MT *r)
{
    u32 a = fn_1_24660(r) >> 5;
    u32 b = fn_1_24660(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

/* fn_1_25258 <- m725DLL:fn_1_2AF6C (100%) */
/* fn_1_25258 <- m784DLL:fn_1_214FC (100%) */
f32 fn_1_25258(M784MT *r)
{
    u32 v = fn_1_24660(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline reset
/* fn_1_25428 <- m741DLL:fn_1_22D68 (100%) */
#pragma cplusplus on
/* This engine function was built in a source file that saw Hu3DParticleCreate returning s16 (the game code above
   needs the int view), so it calls through a second declaration. */
namespace M741View {
extern "C" s16 Hu3DParticleCreate(ANIMDATA *anim, s16 maxCnt);
}
M741PARTICLE *fn_1_25428(M741PARTICLE *p, HU3D_PARTICLE_HOOK cb, ANIMDATA *anim, s32 maxCnt)
{
    s16 id = M741View::Hu3DParticleCreate(anim, (s16)maxCnt);
    s16 h1;
    s16 h2;
    HU3D_PARTICLE *pt;

    p->model = id;
    p->cb = cb;
    h1 = (s16)(s32)p->model;
    Hu3DParticleHookSet(h1, fn_1_25620);
    h2 = (s16)(s32)p->model;
    Hu3DParticleBlendModeSet(h2, 0);
    pt = (HU3D_PARTICLE *)fn_1_2553C(p);
    pt->work = p;
    return p;
}
#pragma cplusplus reset

/* fn_1_254C4 <- m741DLL:fn_1_22E04 (100%) */
/* Particle wrapper dtor: kills the particle model, then the base wrapper. */
typedef struct M749ModelRec_s {
    /* 0x00 */ s16 model;
} M749MODELREC;
M741PARTICLE *fn_1_254C4(M741PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        s16 id = (s16)(s32)thisP->model;

        Hu3DModelKill(id);
        if (thisP != 0) {
            fn_1_21CF0((M784MODELREC *)((M749MODELREC *)thisP), -1);
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_2553C <- m741DLL:fn_1_22E7C (100%) */
void *fn_1_2553C(M741PARTICLE *p)
{
    s16 id = (s16)(s32)p->model;

    return Hu3DData[(s16)id].hookData;
}

/* fn_1_25574 <- m741DLL:fn_1_22EB4 (98%) */
HU3D_PARTICLE_DATA *fn_1_25574(M741PARTICLE *p)
{
    s16 id = (s16)(s32)p->model;
    HU3D_PARTICLE *q = Hu3DData[(s16)id].hookData;
    HU3D_PARTICLE *r = q;

    return r->data;
}

/* fn_1_255C4 <- m741DLL:fn_1_22F04 (87%) */
HU3D_PARTICLE_DATA *fn_1_255C4(M741PARTICLE *p)
{
    s16 id = (s16)(s32)p->model;
    HU3D_PARTICLE *q = Hu3DData[(s16)id].hookData;
    HU3D_PARTICLE *r = q;

    return r->data + r->maxCnt;
}

#pragma dont_inline reset
/* fn_1_25620 <- m741DLL:fn_1_22F60 (100%) */
void fn_1_25620(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    M741PARTICLE *p = particleP->work;

    p->cb(modelP, particleP, mtx);
    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* fn_1_25684 <- m741DLL:fn_1_22FC4 (100%) */
void fn_1_25684(M741PARTICLE *p, f32 v)
{
    s16 m = (s16)(s32)(*(M741PARTICLE *volatile *)&p)->model;

    Hu3DParticleScaleSet(m, *(volatile f32 *)&v);
}

/* fn_1_256C8 <- m741DLL:fn_1_23008 (100%) */
void fn_1_256C8(M741PARTICLE *p, f32 v)
{
    s16 m = (s16)(s32)(*(M741PARTICLE *volatile *)&p)->model;

    Hu3DParticleTPLvlSet(m, *(volatile f32 *)&v);
}

#pragma dont_inline on
/* fn_1_2570C <- m741DLL:fn_1_2304C (100%) */
M741EMITTER *fn_1_2570C(HU3D_PARTICLE *particle)
{
    M741PARTICLE *w = particle->work;

    return w->owner;
}

/* fn_1_25728 <- m784DLL:fn_1_216CC (100%) */
void *fn_1_25728(void *p, s32 slot, s32 arg)
{
    fn_1_257E8((struct M708SprQ_s *)CHROBJ, slot);
    fn_1_16188(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

/* fn_1_25790 <- m784DLL:fn_1_21734 (100%) */
void *fn_1_25790(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_16324(&CHROBJ->ch, 0);
        if (del > 0) {
            fn_1_13F2C(p);
        }
    }
    return p;
}

/* fn_1_257E8 <- m725DLL:fn_1_30CA4 (100%) */
/* Shown bitmap of the record's sprite data. */
void fn_1_257E8(M708SPRQ *thisP, s32 bmp)
{
    thisP->id = bmp;
}

/* fn_1_257F0 <- m784DLL:fn_1_21794 (100%) */
s32 fn_1_257F0(void *p)
{
    s32 pad;

    if ((u8)fn_1_25890(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

/* fn_1_25858 <- m784DLL:fn_1_217FC (100%) */
s32 fn_1_25858(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}

/* fn_1_25874 <- m784DLL:fn_1_21818 (100%) */
s16 fn_1_25874(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}

/* fn_1_25890 <- m784DLL:fn_1_21834 (100%) */
s32 fn_1_25890(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

/* fn_1_258BC <- m784DLL:fn_1_21860 (100%) */
s16 fn_1_258BC(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}

/* fn_1_258D8 <- m784DLL:fn_1_2187C (98%) */
/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */
void fn_1_258D8(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_1678 != 0) {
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
                return;
            }
        }
    }
}

/* fn_1_259A8 <- m784DLL:fn_1_2194C (98%) */
/* True when every human player's pad is connected and has rumble. */
s32 fn_1_259A8(void)
{
    M784S16VEC v;
    M784S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s16 pad;
    s16 *pp2;
    s32 ok;
    s32 allOk;
    M784S16VEC *pv;
    u16 *old;
    u16 *old2;
    u16 *at;
    s32 t;
    s16 *pp;

    if ((s32)GwCommon.vibrateF == 0) {
        return 0;
    }
    pv = &v;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_26780(pv2, 4, &lbl_1_data_167A);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_2687C(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.count;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = v.data;
            fn_1_13F2C(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        pp = (s16 *)(v.data + j);
        pp2 = pp;
        pad = (s16)*pp2;
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_D28[(s16)pad]) != 0) {
            cnt++;
        }
    }
    allOk = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        fn_1_13F2C(old2);
    }
    return allOk;
}

#pragma dont_inline reset
/* fn_1_25B60 <- m725DLL:fn_1_2CFA8 (100%) */
/* fn_1_25B60 <- m781DLL:fn_1_24E00 (100%) */
M784INTVEC *fn_1_25B60(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13F2C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_25BF4 <- m725DLL:fn_1_2D06C (100%) */
/* fn_1_25BF4 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_25BF4(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13F2C(d);
            }
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_25C80 <- m784DLL:fn_1_21C24 (99%) */
s32 fn_1_25C80(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtn[pad];
}

/* fn_1_25D30 <- m784DLL:fn_1_21CD4 (99%) */
s32 fn_1_25D30(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtnDown[pad];
}

/* fn_1_25DE0 <- m784DLL:fn_1_21D84 (99%) */
s32 fn_1_25DE0(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtnRep[pad];
}

/* fn_1_25E90 <- m784DLL:fn_1_21E34 (100%) */
f32 fn_1_25E90(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0.0f : HuPadStkXf[pad];
}

/* fn_1_25F58 <- m784DLL:fn_1_21EFC (100%) */
f32 fn_1_25F58(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0.0f : HuPadStkYf[pad];
}

/* fn_1_26020 <- m784DLL:fn_1_21FC4 (100%) */
f32 fn_1_26020(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0.0f : HuPadSubStkXf[pad];
}

/* fn_1_260E8 <- m784DLL:fn_1_2208C (100%) */
f32 fn_1_260E8(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0.0f : HuPadSubStkYf[pad];
}

/* fn_1_261B0 <- m784DLL:fn_1_22154 (100%) */
f32 fn_1_261B0(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0.0f : HuPadTrigLf[pad];
}

/* fn_1_26278 <- m784DLL:fn_1_2221C (100%) */
f32 fn_1_26278(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0.0f : HuPadTrigRf[pad];
}

/* fn_1_26340 <- m784DLL:fn_1_222E4 (99%) */
s32 fn_1_26340(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStk[pad];
}

/* fn_1_263EC <- m784DLL:fn_1_22390 (99%) */
s32 fn_1_263EC(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStkRep[pad];
}

/* fn_1_26498 <- m784DLL:fn_1_2243C (99%) */
s32 fn_1_26498(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStkDown[pad];
}

/* fn_1_26544 <- m784DLL:fn_1_224E8 (99%) */
static s32 M783_ChrIsCom(M749CHR *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}
static s32 M783_ChrPad(M749CHR *p)
{
    return (u8)M783_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}
s32 fn_1_26544(M749CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

/* fn_1_265F0 <- m784DLL:fn_1_22594 (99%) */
s32 fn_1_265F0(M749CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}

#pragma dont_inline on
/* fn_1_2669C <- m784DLL:fn_1_22640 (100%) */
f32 fn_1_2669C(M784CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

/* fn_1_266EC <- m784DLL:fn_1_22690 (100%) */
void fn_1_266EC(u8 v)
{
    lbl_1_data_1678 = v;
}

#pragma dont_inline off
/* fn_1_266FC <- m725DLL:fn_1_B634 (100%) */
/* fn_1_266FC <- m784DLL:fn_1_4B10 (100%) */
M784INTVEC *fn_1_266FC(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_13F2C(d);
        }
        if (del > 0) {
            fn_1_13F2C(thisP);
        }
    }
    return thisP;
}

/* fn_1_26780 <- m777DLL:fn_1_217AC (96%) */
/* vector<s16>(n, value) constructor. */
#pragma cplusplus on
namespace std {
namespace __fn_1_26780 {
extern "C" char lbl_1_data_1691[];
extern "C" char lbl_1_data_167C[];
extern "C" void fn_1_26780(__vector<u16, lbl_1_data_1691> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_167C);
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = self->size_ = count;
        u16 *out;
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

/* fn_1_2687C <- m725DLL:fn_1_B788 (85%) */
/* vector<s16>::insert(pos, n, value). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2687C {
extern "C" char lbl_1_data_1691[];
extern "C" char lbl_1_data_16AB[];
extern "C" void fn_1_2687C(__vector<u16, lbl_1_data_1691> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_16AB);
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

#pragma dont_inline on
/* fn_1_26C2C <- m725DLL:fn_1_2B13C (100%) */
/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void fn_1_26C2C(u32 seed)
{
    fn_1_24428(&lbl_1_bss_C8, seed);
}

/* fn_1_26C5C <- m725DLL:fn_1_2B1F0 (100%) */
/* fn_1_26C5C <- m784DLL:fn_1_22C84 (100%) */
u32 fn_1_26C5C(void)
{
    return fn_1_247EC(&lbl_1_bss_C8);
}

/* fn_1_26C84 <- m725DLL:fn_1_2B194 (100%) */
/* Random integer in 0..n-1 (0 when n == 0). */
s32 fn_1_26C84(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_247EC(&lbl_1_bss_C8) % n;
    }
    return r;
}

/* fn_1_26CE0 <- m725DLL:fn_1_2B1F0 (100%) */
/* fn_1_26CE0 <- m784DLL:fn_1_22C84 (100%) */
f32 fn_1_26CE0(void)
{
    return fn_1_25258(&lbl_1_bss_C8);
}

/* fn_1_26D08 <- m725DLL:fn_1_2B218 (100%) */
/* fn_1_26D08 <- m784DLL:fn_1_22CAC (100%) */
f32 fn_1_26D08(f32 scale)
{
    return scale * fn_1_24EE0(&lbl_1_bss_C8);
}

/* fn_1_26D40 <- m725DLL:fn_1_2B250 (100%) */
/* Random float in [a, b). */
f32 fn_1_26D40(f32 a, f32 b)
{
    return a + (b - a) * fn_1_24984(&lbl_1_bss_C8);
}

/* fn_1_26D90 <- m725DLL:fn_1_2B2A0 (100%) */
/* fn_1_26D90 <- m784DLL:fn_1_22D34 (100%) */
void fn_1_26D90(void)
{
    fn_1_24428(&lbl_1_bss_C8, 5489);
}

