#define M725DLL_IMPL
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
#include "game/memory.h"
#include "game/mic.h"
#include "game/misc.h"
#include "humath.h"
#define STD_DELETE fn_1_1BA10
#define STD_NEW fn_1_1B910
#include "REL/std_views.h"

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
typedef struct M784Timer_s M784TIMER;
typedef struct M784IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M784INTVEC;
typedef struct M784Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M784GAME;
typedef struct M784Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M784DELEGATE;
#define M784_SET_CB(dst, src) \
    do { \
        M784DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
typedef struct M784Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M784MSG;
struct M784Timer_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl0C;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ MGTIMER *timer;
    /* 0x18 */ u8 started; /* set once elapsed passes 270 (the MgTimer is then switched on) */
    /* 0x19 */ u8 unk19;
    /* 0x1C */ f32 elapsed; /* frames/60 since the state started (compared with 270) */
    /* 0x20 */ M784DELEGATE cb;
};
typedef struct M784ModelRec_s {
    /* 0x00 */ s16 model;
} M784MODELREC;
typedef struct M784Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M784NODE;
typedef struct M784CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M784Ctrl_s *(*dtor)(struct M784Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M784Ctrl_s *ctrl, M784MSG *msg);
    /* 0x10 */ void (*update)(struct M784Ctrl_s *ctrl, struct M784Player_s *player);
} M784CTRLVTBL;
typedef struct M784Ctrl_s {
    /* 0x00 */ M784CTRLVTBL *vtbl;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ u8 active;
    /* 0x09 */ u8 pad9[3];
    /* 0x0C */ u32 buttons; /* pad buttons pressed this frame */
    /* 0x10 */ f32 sx; /* stick */
    /* 0x14 */ f32 sy;
    /* 0x18 */ f32 sx2; /* sub stick */
    /* 0x1C */ f32 sy2;
    /* 0x20 */ s32 index; /* player index 0-7 */
    /* 0x24 */ s32 group; /* index % 4 */
    /* 0x28 */ s32 target; /* AI: row it walks to (human: 0) */
    /* 0x2C */ Vec tpos; /* AI: position of that row (x, y = 0) */
    /* 0x38 */ s32 level; /* AI: skill level 0-7 (index into the miss table) */
    /* 0x3C */ s32 rnd; /* AI: 0 or 1 (which of the two rows of its side to try first) */
    /* 0x40 */ s32 timer;
    /* 0x44 */ M784DELEGATE cb;
} M784CTRL;
typedef struct M784Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 inp[4];
    /* 0x14 */ M784MODELREC chr; /* character model handle: first field is the Hu3D id */
    /* 0x16 */ u8 pad16[0x28 - 0x16];
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M784CTRL *ctrl; /* AI (0x50) or human (0x2C) controller with a virtual destructor */
    /* 0x30 */ s16 charNo;
    /* 0x32 */ u8 pad32[2];
    /* 0x34 */ s32 index; /* 0-7: 4 / 8 select the second set */
    /* 0x38 */ s32 group; /* index % 4 */
    /* 0x3C */ s32 state;
    /* 0x40 */ u8 pad40[4];
    /* 0x44 */ f32 f44;
    /* 0x48 */ Vec pos;
    /* 0x54 */ Vec rot;
    /* 0x60 */ Vec hookPos;
    /* 0x6C */ M784MODELREC *mdl;
    /* 0x70 */ char *hookA;
    /* 0x74 */ char *hookB;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M784DELEGATE cb;
} M784PLAYER;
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
typedef struct M784Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M784POSE;
typedef struct M784CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M784CAMMOTION;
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
typedef struct M784LookEx_s {
    /* 0x00 */ M784LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M784LOOKEX;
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
typedef struct M784RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;
typedef struct M784RegNode_s {
    /* 0x0 */ struct M784RegNode_s *left;
    /* 0x4 */ struct M784RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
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
typedef struct M708RegIns_s {
    REGNODE_708 *it;
    u8 ok;
} REGINS;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
typedef struct M781SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M781SNDVIEW;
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
typedef struct M781IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M781INTVEC;
typedef struct M781LNode_s {
    /* 0x0 */ struct M781LNode_s *next;
    /* 0x4 */ struct M781LNode_s *prev;
} LNODE_781;
typedef struct M781Obj_s {
    /* 0x0 */ LNODE_781 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M781OBJ;
typedef struct M781Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M781Focus_s *next;
} M781FOCUS;
typedef struct M781Delegate_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M781DELEGATE;
typedef struct M781GVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M781GVEC;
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
typedef struct M781Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M781LOOK;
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
typedef struct M781Reg_s {
    /* 0x00 */ SPRCACHE_781 types;
    /* 0x10 */ SPRCACHE_781 pre;
    /* 0x20 */ SPRCACHE_781 post;
} M781REG;
#define SPR_PARR(n) ((SPRNODE_781 *)((n)->parent & ~1))
#define M781_VEC_MAX 0x3FFFFFFF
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
typedef struct Ptmf_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} PTMF;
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
typedef struct LNode_s {
    /* 0x0 */ struct LNode_s *next;
    /* 0x4 */ struct LNode_s *prev;
} LNODE_716;
typedef struct ModelRef_s {
    /* 0x0 */ s16 id;
} MODELREF;
typedef struct CamEnt_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ Vec c;
} CAMENT;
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
typedef struct EngObj_s {
    /* 0x0 */ LNODE_716 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} ENGOBJ;
typedef struct EngReg_s {
    /* 0x00 */ TREE types;
    /* 0x10 */ TREE pre;
    /* 0x20 */ TREE post;
} ENGREG;
typedef struct Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} LOOK;
typedef struct LookEx_s {
    /* 0x00 */ LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} LOOKEX;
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
typedef struct CamState_s {
    /* 0x00 */ LOOK look;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec target;
    /* 0x3C */ u8 pad3C[0x10];
    /* 0x4C */ u8 flag;
} CAMSTATE;
typedef struct CamObj_s {
    /* 0x00 */ ENGOBJ base;
    /* 0x10 */ MODELREF model;
    /* 0x14 */ CAMSTATE cam;
    /* 0x64 */ u8 pad64[0x50];
    /* 0xB4 */ LOOKEX look;
    /* 0xDC */ Vec vec;
} CAMOBJ;
typedef struct M783BitA_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ u32 value : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x14 */ u8 rest : 6;
} M783BITA;
typedef struct M783LNode_s {
    /* 0x0 */ struct M783LNode_s *next;
    /* 0x4 */ struct M783LNode_s *prev;
} LNODE_783;
typedef struct M783Obj_s {
    /* 0x0 */ LNODE_783 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M783OBJ;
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
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#define QENT_TMP(t, s) \
    (t).msg = (s)->msg; \
    (t).time = (s)->time;
typedef struct M783Ptmf_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M783PTMF;
typedef struct M783Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M783VEC;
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
#define M783_VEC_MAX 0x3FFFFFFF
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
typedef struct M783TIter_s {
    M783TNODE *n;
} M783TIT;
typedef struct M783ModelRec_s {
    /* 0x00 */ s16 model;
} M783MODELREC;
typedef struct M783CharMotVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M783CHARMOTVEC;
typedef struct M783CharModel_s {
    /* 0x00 */ M783MODELREC model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M783CHARMOTVEC motions;
} M783CHARMODEL;
typedef struct M783Point_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ u8 active;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ Vec prev;
    /* 0x20 */ Vec vel;
} M783POINT;
typedef struct M783Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M783WRAP;
typedef struct M783Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M783HOOK;
typedef struct M783Player_s {
    /* 0x00 */ s32 slot;
    /* 0x04 */ M783CHARMODEL ch;
    /* 0x18 */ M783OBJ base;
    /* 0x28 */ void *vtbl2;
    /* 0x2C */ M783PTMF state;
    /* 0x38 */ struct M783Player_s *partner;
    /* 0x3C */ s32 set;
    /* 0x40 */ s32 pad;
    /* 0x44 */ u16 unk44;
    /* 0x46 */ u8 flag46 : 1;
    /* 0x48 */ s32 flags;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ M783POINT pt;
    /* 0x7C */ f32 motion[6];
    /* 0x94 */ M783WRAP wrap;
    /* 0xA4 */ M783HOOK *chain; /* hanging chain between the pair (M783CHAIN) */
    /* 0xA8 */ M783HOOK *tie; /* model hook drawn at home */
    /* 0xAC */ M783BITNODE focus;
    /* 0xC8 */ Vec home;
    /* 0xD4 */ void *ctl;
} M783PLAYER;
typedef struct M783CleanNode_s {
    /* 0x0 */ struct M783CleanNode_s *next;
    /* 0x4 */ void (*dtor)(void *obj, s32 del);
    /* 0x8 */ void *obj;
} M783CLEANNODE;
#define QCONS(D, S) \
    { \
        M783QENT *volatile ta = (D); \
        M783QENT *volatile pa = ta; \
        if (pa != 0) { \
            M783QENT *cp = pa; \
            QENT_COPY(cp, (S)) \
            { \
                M783QENT *volatile tb = cp; \
                M783QENT *volatile tc = tb; \
                pa = tc; \
            } \
        } \
    }
#define QCONSV(D, S) \
    { \
        M783QENT *volatile ta = (D); \
        M783QENT *volatile pa = ta; \
        if (pa != 0) { \
            M783QENT *volatile cp = pa; \
            QENT_COPY(cp, (S)) \
            { \
                M783QENT *volatile tb = cp; \
                M783QENT *volatile tc = tb; \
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
typedef struct M782Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M782VEC;
typedef struct M782Model_s {
    /* 0x0 */ s16 id;
} M782MODEL;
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
typedef struct M782RIns_s {
    RNODE *it;
    u8 ok;
} RINS;
typedef struct M782LNode_s {
    /* 0x0 */ struct M782LNode_s *next;
    /* 0x4 */ struct M782LNode_s *prev;
} M782LNODE;
typedef struct M782ObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *(*dtor)(void *obj, s16 del);
    /* 0xC */ void (*vf3)(void *obj);
} M782OBJVTBL;
typedef struct M782Obj_s {
    /* 0x00 */ M782LNODE link;
    /* 0x08 */ M782OBJVTBL *vtbl;
    /* 0x0C */ s32 key;
} M782OBJ;
typedef struct M782Reg_s {
    /* 0x00 */ RMAP objs;
    /* 0x10 */ RMAP pre;
    /* 0x20 */ RMAP post;
} M782REG;
typedef struct M741LNode_s {
    /* 0x0 */ struct M741LNode_s *next;
    /* 0x4 */ struct M741LNode_s *prev;
} LNODE_741;
typedef struct M741Obj_s {
    /* 0x0 */ LNODE_741 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M741OBJ;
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
typedef struct M741Reg_s {
    /* 0x00 */ SPRCACHE_741 types;
    /* 0x10 */ SPRCACHE_741 pre;
    /* 0x20 */ SPRCACHE_741 post;
} M741REG;
typedef struct M741LstVtbl_s {
    void *rtti[2];
    void *dtor;
    void (*update3)();
    void (*update4)();
} M741LSTVTBL;
typedef struct M741Lst_s {
    LNODE_741 node;
    M741LSTVTBL *vtbl;
    s32 type;
} M741LST;
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

M784MODELREC *fn_1_12C(M784MODELREC *r, s16 del);
void *fn_1_18C(void *obj, s16 del);
struct M725Shot_s;
void fn_1_6B4(struct M725Shot_s *thisP);
void fn_1_6C0(void);
void *fn_1_9E8(void *obj, s16 del);
void fn_1_F14(struct M725Shot_s *thisP);
void fn_1_F20(void);
f32 fn_1_111C(f32 sec);
void *fn_1_1344(void *obj, s16 del);
void *fn_1_139C(void *obj, s16 del);
f32 fn_1_13F4(f64 a, f64 b);
f32 fn_1_14AC(f32 a, f32 b, f32 limit);
void fn_1_20B0(GAMEOBJ *thisP);
s32 fn_1_23F8(s32 sec);
f64 fn_1_247C(f64 sec);
void fn_1_2490(void);
void fn_1_2498(void);
void fn_1_2500(void);
void *fn_1_289C(void *thisP, s16 del);
void *fn_1_28F8(void *obj, s16 del);
void *fn_1_2964(void *obj, s16 del);
void fn_1_29BC(void);
M781INTVEC *fn_1_2E28(M781INTVEC *thisP, s16 del);
M784INTVEC *fn_1_2EBC(M784INTVEC *thisP, s16 del);
void fn_1_2F48(void);
void fn_1_2F4C(void);
void fn_1_3048(M784CTRL *thisP);
void *fn_1_345C(void *thisP, s16 del);
M784INTVEC *fn_1_34B8(M784INTVEC *thisP, s16 del);
void fn_1_353C(M781INTVEC *vec, s32 *pos, u32 n, s32 *val);
void fn_1_3930(void);
void *fn_1_3C50(void *obj, s16 del);
void *fn_1_4258(void *obj, s16 del);
void *fn_1_4850(void *obj, s16 del);
void *fn_1_4F60(void *obj, s16 del);
void *fn_1_5644(void *obj, s16 del);
void *fn_1_5C78(void *obj, s16 del);
void *fn_1_63D8(void *obj, s16 del);
void *fn_1_6A3C(void *thisP, s16 del);
void *fn_1_7138(void *obj, s16 del);
void *fn_1_7190(void *obj, s16 del);
void *fn_1_71E8(void *obj, s16 del);
void *fn_1_7240(void *obj, s16 del);
void *fn_1_7298(void *obj, s16 del);
void *fn_1_72F0(void *obj, s16 del);
void *fn_1_7348(void *obj, s16 del);
void *fn_1_79C4(void *thisP, s16 del);
void fn_1_9730(void);
void fn_1_97B8(void);
void fn_1_97BC(void);
void *fn_1_97C0(void *thisP, s16 del);
void fn_1_A84C(void);
CTRLHOLDER *fn_1_B498(register CTRLHOLDER *thisP, s16 del);
M784INTVEC *fn_1_B514(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_B5A8(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_B634(M784INTVEC *thisP, s16 del);
void *fn_1_B6B8(void *obj, s16 del);
s16 *fn_1_B710(M784S16VEC *thisP, u32 idx);
void fn_1_B788(M784S16VEC *v, u16 *pos, u32 n, u16 *val);
void *fn_1_BD04(void *obj, s16 del);
void fn_1_CC0C(void *player);
void fn_1_CC10(void *player);
void fn_1_CC14(void *player);
void fn_1_11820(void *player);
void fn_1_12748(void *player);
void fn_1_1274C(void *player);
void fn_1_12750(void *player);
void *fn_1_14F30(void *obj, s16 del);

void fn_1_15124(void);
void fn_1_15248(void);
void *fn_1_17414(void *obj, s16 del);
HU3D_CAMERA *fn_1_1746C(u16 mask);
M784SNDVIEW *fn_1_174D0(u16 mask);
f32 fn_1_17534(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view);
s32 fn_1_17688(f32 dist);
s16 fn_1_1777C(f32 *x, s32 *range);
s32 fn_1_1786C(s32 id);
void fn_1_17894(s32 id);
void fn_1_178BC(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_178E8(void);
void fn_1_178EC(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_1794C(s32 layout);
s32 fn_1_17D74(u16 mask, Vec *pos);
s16 fn_1_17EF8(u16 mask, Vec *pos);
void fn_1_18190(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_18570(u16 mask, s32 id, Vec *pos);
void fn_1_18830(u16 mask, s32 id, Vec *pos, u16 delay);
s32 fn_1_18AF8(u16 mask, s32 id, Vec *pos);
void fn_1_18EF0(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_192F0(u16 mask, s32 id, Vec *pos);
void fn_1_195C0(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_19880(u16 mask, s32 id, Vec *pos);
void fn_1_19A20(u16 mask, s32 charNo, Vec *pos);
void fn_1_19BB8(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_1A004(s32 id, s16 pitch);
void fn_1_1A03C(void);
SPRCACHE *fn_1_1A0BC(SPRCACHE *m, s16 del);
void fn_1_1A140(void);
ANIMDATA *fn_1_1A1DC(s32 id);
void fn_1_1A29C(void);
void fn_1_1A31C(void);
void fn_1_1A3B8(s32 *ids, s32 count);
ANIMDATA *fn_1_1A4A8(s32 id);
void fn_1_1A584(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
REGMAP *fn_1_1A6CC(REGMAP *m, s16 del);
SPRPAIR *fn_1_1A748(SPRCACHE *m, s32 *key);
void fn_1_1A870(SPRNODE_781 **out, SPRCACHE_781 *m, s32 *key);
void fn_1_1A97C(FNSET *s, FNNODE *n);
void *fn_1_1ADDC(void *p);
void *fn_1_1ADE4(void *p);
void fn_1_1ADE8(SPRCACHE *m, u8 *cmp, u8 *cmp2);
REGNODE_708 *fn_1_1AE28(REGMAP_708 *m, REGNODE_708 *parent, u8 left, u8 upd, REGPAIR_708 *pair);
void fn_1_1AF90(SPRNODE_781 *x, SPRNODE_781 *root);
void fn_1_1B3D0(SPRNODE_781 *x, SPRNODE_781 **root);
void fn_1_1B498(SPRNODE_781 *x, SPRNODE_781 **root);
void *fn_1_1B560(void *thisP, s16 del);
void fn_1_1B5BC(void *p);
void fn_1_1B5C0(void *p);
void fn_1_1B5C4(void *alloc, void *p, s32 n);
void fn_1_1B5EC(void *alloc, void *p);
void *fn_1_1B5F0(s32 size);
void fn_1_1B674(void);
void fn_1_1B740(void *object, void *dtor, void **regmem);
void fn_1_1B768(void);
int fn_1_1B7C8(M784DELEGATE *d);
int fn_1_1B7F8(void);
void fn_1_1B834(void);
void fn_1_1B868(void);
void __ptmf_scall(void);
void fn_1_1B8C4(void);
M784DELEGATE *fn_1_1B8EC(s32 adj, M784DELEGATE *src, M784DELEGATE *dst);
void *fn_1_1B910(u32 size);
void *fn_1_1B990(u32 size);
void fn_1_1BA10(void *ptr);
void fn_1_1BA74(void *ptr);
void *fn_1_1BAD8(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_1BB6C(void *volatile mem, s32 size);
void fn_1_1BBBC(OPHEAP *h, void *p);
void fn_1_1BCA0(OPHEAP *h, HEAPBLK *blk);
void fn_1_1BCE4(OPHEAP *h, void *base0, s32 size);
void *fn_1_1BD5C(OPHEAP *h, u32 n);
HEAPBLK *fn_1_1BDC4(OPHEAP *h, s32 size);
void fn_1_1BE1C(M784LOOK *look, f32 pitch, f32 yaw);
void fn_1_1BEE0(M784LOOK *look, f32 pitch);
void fn_1_1C138(M784LOOK *look, f32 roll);
void fn_1_1C1A4(M784LOOK *look);
void fn_1_1C200(M784LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_1C2A8(M784LOOK *look, Mtx m);
void fn_1_1C2FC(M784LOOK *look, Vec *v);
void fn_1_1C364(M784LOOK *look, Vec *d);
void fn_1_1C3B8(void *p);
void fn_1_1C44C(M784LOOK *look, Vec *pos);
void fn_1_1C4B8(M784LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_1C570(M784CAMENT *e, u16 bit);
void fn_1_1C5B0(M784CAMENT *e, u16 bit);
void fn_1_1C5F0(M784LOOK *look);
f32 fn_1_1C628(M781LOOK *look, void *b, M781GVEC *list);
M784SOLVE *fn_1_1C6F4(M784SOLVE *s, s16 del);
M784INTVEC *fn_1_1C7C0(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_1C854(M784INTVEC *thisP, s16 del);
f32 fn_1_1C8E0(M784LOOK *look, void *b, void *target);
void fn_1_1CA1C(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr);
s32 fn_1_1CAAC(M784SOLVE *s, M784LOOK *look, M784VEC *arr);
void fn_1_1CC74(M783SOLVE *s, M783VPORT *vp);
void fn_1_1CE14(M783SOLVE *s);
void fn_1_1D0EC(M784SOLVE *s);
void fn_1_1D1C0(M784SOLVE *s, void *b);
void fn_1_1D4D0(M784SOLVE *s, M784LOOK *look);
void fn_1_1D598(M741VPORT *v);
void fn_1_1D62C(M784VPORT *v, u16 bit);
void fn_1_1D6A4(M784VPORT *v, u16 bit);
void *fn_1_1D6FC(void *p, s16 del);
void *fn_1_1D75C(void *obj, s16 del);
void fn_1_1D7B4(M783VEC *v, u32 n, s32 *valp);
void fn_1_1D8AC(M783VEC *v, u32 n);
void fn_1_1D9E0(M784VEC *v, Vec *pos, u32 n, Vec *volatile val);
void fn_1_1DFD4(M784VEC *v, u32 n);
void fn_1_1E1F8(M783INTVEC *v);
M784VEC *fn_1_1E254(M784VEC *v, s16 del);
void fn_1_1E2F8(M784LOOK *look, M784POSE *pose);
void fn_1_1E398(M784LOOK *look, M784POSE *pose);
void fn_1_1E3FC(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t);
void fn_1_1E50C(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t);
M783BITNODE *fn_1_1E67C(M783BITNODE *n, s32 v);
M783BITNODE *fn_1_1E6F4(M783BITNODE *n, M783BITNODE *o);
M783BITNODE *fn_1_1E738(M783BITNODE *n, Vec *p, s32 v);
M783BITNODE *fn_1_1E7CC(M783BITNODE *n, Vec *p, s32 v);
void fn_1_1E868(M783BITNODE *n, M783BITNODE *o);
void fn_1_1E8D0(M783BITNODE *n, M783BITNODE *o);
void fn_1_1E8F4(Vec *dst, Vec *src);
void *fn_1_1E910(void *thisP, s16 del);
void fn_1_1E964(M783INTVEC *vec, s32 value);
void fn_1_1EA24(M781INTVEC *vec, s32 id);
void fn_1_1EAE4(M783BITNODE *n);
void fn_1_1EB04(M783BITNODE *p);
void fn_1_1EB40(M783BITA *obj, u32 val);
void fn_1_1EB50(M783BITA *obj);
void fn_1_1EB64(M783BITA *obj);
void fn_1_1EB78(M783BITA *obj);
void fn_1_1EB8C(M783BITA *obj);
M784CAMMOTION *fn_1_1EBA0(M784CAMMOTION *thisP, s32 dataNum, u16 bit);
M784CAMMOTION *fn_1_1EC38(M784CAMMOTION *thisP, s16 del);
void fn_1_1ECC8(M784CAMMOTION *thisP, u16 bit);
void fn_1_1ED54(M784CAMMOTION *thisP, u16 bit);
void fn_1_1EDB0(M784CAMMOTION *thisP);
s32 fn_1_1EE04(M784CAMMOTION *thisP);
f32 fn_1_1EE38(M784CAMMOTION *thisP);
void fn_1_1EEB0(M784CAMMOTION *thisP);
void fn_1_1EF10(void);
void fn_1_1EF18(void);
M784MODELREC *fn_1_1EF20(M784MODELREC *thisP, s16 del);
void fn_1_1EF78(void);
void fn_1_1EF7C(void);
void *fn_1_1EF80(void *p);
void fn_1_1EFE4(void *look, s32 a, s32 b);
void fn_1_1EFE8(M784LOOK *dst, M784LOOK *src);
struct M725EvHub_s;
void *fn_1_1F048(struct M725EvHub_s *p);
void *fn_1_1F100(void *p, s16 del);
void *fn_1_1F168(void *p, s16 del);
void *fn_1_1F1C8(void *obj, s16 del);
SPRCACHE *fn_1_1F220(SPRCACHE *m, s16 del);
u8 *fn_1_1F2A4(u8 *p, s16 del);
void fn_1_1F370(EVMAP_716 *m, s32 key, FUNCTOR *f);
EVPAIR *fn_1_1F51C(EVPAIR *p, s16 del);
EVPAIR *fn_1_1F5B0(EVPAIR *p, s16 del);
void fn_1_1F644(EVMAP *m, M784FUNCTOR *f);
void *fn_1_1F6D4(void *self);
void *fn_1_1F7A8(void *self, s16 del);
void fn_1_1F8AC(void);
void fn_1_1F97C(EVHUB *volatile hub, M781QMSG *msg);
s32 fn_1_1FB44(M781FUNCTOR *volatile f, void *volatile arg);
void fn_1_1FB84(M781QMSG *msg, f32 delay);
void fn_1_1FE00(void *p);
void *fn_1_1FE1C(void *p, s16 del);
void fn_1_1FF08(void *f, s32 key);
void fn_1_1FF5C(s32 a, s32 b, s32 *c, f32 delay);
void fn_1_20220(s32 a, s32 b, f32 delay);
REGMAP *fn_1_204D8(REGMAP *m, s16 del);
REGMAP *fn_1_20554(REGMAP *m, s16 del);
u8 fn_1_205D0(FNSET *s, M784FUNCTOR **key);
void fn_1_2066C(EVNODE_781 **out, EVMAP_781 *m, s32 *key);
void fn_1_20778(void *itp);
void fn_1_20830(EVMAP *m, EVNODE *n);
void *fn_1_20FF8(void *p);
void *fn_1_21000(void *p);
void *fn_1_21004(void *p);
void *fn_1_2100C(void *p);
REGINS *fn_1_21010(REGINS *out, REGMAP_708 *m, REGPAIR_708 *pair);
void fn_1_21164(void *pv, u8 *a, u8 *b);
void fn_1_211A4(FNSET *s, FNNODE *n);
FNINS *fn_1_21604(FNINS *out, FNSET_716 *s, FUNCTOR **key);
FNSET_781 *fn_1_21740(FNSET_781 *dst, FNSET_781 *src);
void fn_1_21844(FNSET_716 *s, u8 *a, u8 *b);
void fn_1_21884(FNNODE_781 **out, FNSET_781 *s, M781FUNCTOR **key);
EVNODE_708 *fn_1_2196C(EVMAP_708 *m, EVNODE_708 *parent, u8 left, u8 upd, EVPAIR_708 *pair);
FNNODE_716 *fn_1_21AAC(FNSET_716 *s, FNNODE_716 *parent, u8 left, u8 upd, FUNCTOR **key);
FNNODE *fn_1_21BF8(FNSET *dst, FNNODE *src);
void fn_1_222E8(u32 *p, u8 red);
void fn_1_22314(FNNODE *n, u8 red);
u8 fn_1_22340(FNNODE *n);
void fn_1_22370(u32 *p, u32 v);
void fn_1_22384(FNSET_716 *s, FNNODE_716 **it);
void fn_1_224C0(SPRNODE_781 *z, SPRNODE_781 *root);
EVPAIR_716 *fn_1_232A0(EVPAIR_716 *out, s32 key, FNSET_716 *set);
void *fn_1_232F8(void *sv, s16 del);
void *fn_1_2337C(void *thisP, s16 del);
void *fn_1_233D8(void **thisP, s16 del);
f32 fn_1_23430(f32 x);
void fn_1_23448(void *p);
void fn_1_2344C(void *p);
void *fn_1_23450(void *p);
void fn_1_23454(void *p);
void fn_1_23458(void *p);
void fn_1_2345C(void *alloc, void *p, s32 n);
void fn_1_23484(void *alloc, void *p);
void fn_1_23488(void *alloc, void *p, s32 n);
void fn_1_234B0(void *alloc, void *elem);
void fn_1_234DC(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_23530(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_2357C(FNSET *dst, FNSET *src);
void fn_1_235B8(void *alloc, s32 *dst, s32 *src);
void *fn_1_235EC(void *alloc, u32 n, void *hint);
M784VEC *fn_1_23650(M784VEC *v, s16 del);
void fn_1_236DC(M784VEC *vp);
void fn_1_23738(M783PQ *q, M783QENT *first, M783QENT *volatile last, u8 *a);
void fn_1_238B8(M784VEC *v, M783QENT *volatile pos, u32 n, M783QENT *val);
void fn_1_23FBC(M784VEC *qv);
void fn_1_24040(M783PQ *qv, M783QENT *volatile ent);
void *fn_1_240D4(M783PQ *v, u8 *volatile cmp, M783PQ *src);
void fn_1_241B8(M783QENT *first, M783QENT *last, u8 *cmp);
void fn_1_242E0(M783QENT *first, M783QENT *last, u8 *cmp);
void fn_1_24404(M783QENT *first, M783QENT *last, u8 *cmp);
void fn_1_2458C(M783QENT *first, s32 len, s32 hole, M783QENT *val, u8 *cmp);
void *fn_1_24678(s32 size, void *p);
void fn_1_24680(char *msg);
void *fn_1_246BC(M741OBJ *thisP, s32 type);
void *fn_1_24740(void *obj, s16 del);
void *fn_1_24798(M781OBJ *thisP, s16 del);
void *fn_1_24804(M783REG *thisP);
SPRCACHE *fn_1_24890(SPRCACHE *m, s16 del);
void *fn_1_24914(void *obj, s16 del);
/* Base of every engine object: list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M725Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M725OBJ;
void fn_1_24B40(M784REG *reg, M725OBJ *obj);
void fn_1_24C28(void *volatile obj);
void fn_1_24C5C(M784REG *reg, REGPAIR *pair);
void fn_1_24DC8(void);
void fn_1_24F78(s32 key, void (*fn)(void));
void fn_1_25080(s32 key, void (*fn)(void));
LNODE *fn_1_25188(s32 key);
s32 fn_1_25214(s32 key);
void fn_1_25308(s32 key, M781INTVEC *out);
REGMAP *fn_1_25438(REGMAP *m, s16 del);
SPRCACHE *fn_1_254B4(SPRCACHE *m, s16 del);
REGMAP *fn_1_25538(REGMAP *m, s16 del);
void fn_1_255B4(SPRNODE_781 **out, SPRCACHE_781 *m, s32 *key);
RPAIR *fn_1_256C0(RMAP *m, s32 *key);
typedef struct M725RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;
u8 fn_1_257E8(REGMAP *m, s32 *key);
void fn_1_2592C(SPRNODE_781 **out, SPRCACHE_781 *m, s32 *key);
void fn_1_25A38(FNSET *s, FNNODE *n);
void *fn_1_25E98(void *p);
void *fn_1_25EA0(void *p);
REGINS *fn_1_25EA4(REGINS *out, REGMAP_708 *m, REGPAIR_708 *pair);
void fn_1_25FF8(M783TREE *m, u8 *cmp, u8 *cmp2);
void fn_1_26038(FNSET *s, FNNODE *n);
void *fn_1_26498(void *p);
void *fn_1_264A0(void *p);
REGINS *fn_1_264A4(REGINS *out, REGMAP_708 *m, REGPAIR_708 *pair);
void fn_1_265F8(M783TREE *m, u8 *cmp, u8 *cmp2);
REGNODE_708 *fn_1_26638(REGMAP_708 *m, REGNODE_708 *parent, u8 left, u8 upd, REGPAIR_708 *pair);
REGNODE_708 *fn_1_267A0(REGMAP_708 *m, REGNODE_708 *parent, u8 left, u8 upd, REGPAIR_708 *pair);
void fn_1_26908(REGMAP *s, REGNODE **it);
void *fn_1_26A44(void *thisP, s16 del);
void fn_1_26AA0(M782LNODE *head, void (*f)(void *));
void *fn_1_26B90(void *obj, s16 del);
void fn_1_26BE8(void *p);
void fn_1_26BEC(void *p);
void fn_1_26BF0(void *p);
void fn_1_26BF4(void *p);
void fn_1_26BF8(void *alloc, void *p, s32 n);
void fn_1_26C20(void *alloc, void *p);
void fn_1_26C24(void *alloc, void *p, s32 n);
void fn_1_26C4C(void *alloc, void *p);
void fn_1_26C50(M782LNODE *n);
void *fn_1_26C5C(LNODE *n, s16 del);
void fn_1_26CC0(M782LNODE *n);
void fn_1_26CE4(LNODE *n, LNODE *pos);
void fn_1_26D14(M782LNODE *n, M782LNODE *pos);
void fn_1_26D44(M782LNODE *a, M782LNODE *b);
void fn_1_26DCC(LNODE *thisP, LSNCMP cmp);
/* The list sort's node types as the C++ original has them: the links alone, and the node derived from them. */
#pragma cplusplus on
struct M725Links_s {
    struct M725LsnNode_s *next;
};
struct M725LsnNode_s : M725Links_s { };
#pragma cplusplus reset
typedef struct M725Links_s M725LINKS;
M725LINKS *fn_1_26E84(LSNCMP cmp, M725LINKS *head);
LSN *fn_1_2752C(LSN *a);
LSN *fn_1_27580(LSNCMP cmp, LSN *a, LSN *b);
void fn_1_2762C(s32 bit);
void fn_1_27750(void);
s32 fn_1_27888(void);
void *fn_1_278F0(void *obj, s16 del);
GAMESHELL *fn_1_27948(GAMESHELL *thisP);
GAMESHELL *fn_1_279CC(GAMESHELL *thisP, s16 del);
void fn_1_27AD4(GAMESHELL *volatile shell, s32 objMax, s32 prio);
void fn_1_27B58(GAMESHELL *volatile shell);
void fn_1_27BC0(void);
void fn_1_27BD4(OMOBJ *obj);
void fn_1_27C78(GAMESHELL *shell);
void fn_1_27CE4(OMOBJ *obj);
void fn_1_27DE0(s32 player);
s32 fn_1_27E54(s32 player);
void fn_1_27EC8(void);
void fn_1_27F28(void);
u8 fn_1_27F88(void);
void fn_1_28004(void);
void fn_1_281E4(s32 volatile record);
void fn_1_28264(void);
void fn_1_28290(void);
void fn_1_282BC(void);
void fn_1_282E0(void);
void fn_1_282E4(void *thread);
void fn_1_28344(void *thread);
void *fn_1_283A4(void *thisP, s16 del);
void fn_1_28400(void);
void fn_1_28480(void);
void fn_1_28484(M784MODELREC *thisP);
M784MODELREC *fn_1_28500(M784MODELREC *thisP, void *data);
M784MODELREC *fn_1_2859C(M784MODELREC *thisP, s32 dataNum);
void fn_1_285E0(M784MODELREC *thisP, s32 dataNum);
void *fn_1_28680(M784MODELREC *thisP, void *fn);
s32 fn_1_2871C(s32 n);
M784MODELREC *fn_1_28788(M784MODELREC *thisP, s32 charNo, s32 kind);
M784MODELREC *fn_1_2889C(M784MODELREC *thisP, M784MODELREC *volatile src);
M784MODELREC *fn_1_2894C(M784MODELREC *thisP, M784MODELREC *src);
s16 fn_1_28A00(M784MODELREC *thisP, s16 id);
void fn_1_28A48(M784MODELREC *thisP, s32 attr);
void fn_1_28A80(M784MODELREC *thisP, s32 attr);
u32 fn_1_28AB8(M784MODELREC *thisP);
void fn_1_28AEC(M784MODELREC *thisP, f32 *src);
void fn_1_28B68(M784MODELREC *thisP, Vec *v);
Vec *fn_1_28BB0(M784MODELREC *thisP, Vec *v);
void fn_1_28BF8(M784MODELREC *thisP, Vec *v);
Vec *fn_1_28C40(M784MODELREC *thisP, Vec *v);
void fn_1_28C88(M784MODELREC *thisP, f32 y);
f32 fn_1_28CD8(M784MODELREC *thisP);
void fn_1_28D14(M784MODELREC *thisP, Vec *v);
void fn_1_28D5C(M784MODELREC *thisP, f32 s);
void fn_1_28DA4(M784MODELREC *thisP, f32 lvl);
void fn_1_28DDC(M784MODELREC *thisP, s16 layer);
void fn_1_28E14(M784MODELREC *thisP, u16 bit);
u8 fn_1_28E4C(M784MODELREC *thisP, u16 bit);
void fn_1_28E98(M782MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color);
void fn_1_28F00(M782MODEL *m, u8 dynamicF);
void fn_1_28F44(M784MODELREC *thisP, Vec *v);
void fn_1_28F88(M784MODELREC *thisP, void *p);
Mtx *fn_1_28FA8(M784MODELREC *thisP);
void fn_1_28FC8(M784MODELREC *thisP, Mtx src);
void fn_1_29030(M784MODELREC *thisP, char *objName, Mtx mtx);
M784NODE *fn_1_29074(M784MODELREC *thisP, const char *name);
void fn_1_290C0(M784MODELREC *thisP, M784VEC *out);
void fn_1_2916C(M784MODELREC *thisP, M784VEC *out, char *name);
M784INTVEC *fn_1_29204(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_29298(M784INTVEC *thisP, s16 del);
void fn_1_29324(M784MODELREC *thisP, M784VEC *out, M784VEC *names);
void fn_1_294A0(M784MODELREC *thisP);
void fn_1_294D0(M784MODELREC *thisP, char *objName);
void fn_1_29534(M784MODELREC *thisP, char *objName);
void fn_1_29598(M784MODELREC *thisP);
void fn_1_295C8(M784MODELREC *thisP);
void fn_1_295F8(M784MODELREC *thisP, char *objName);
void fn_1_29630(M784MODELREC *thisP);
void fn_1_29660(M784MODELREC *thisP, char *objName);
void fn_1_296C4(M784MODELREC *thisP, char *objName);
void fn_1_29724(M784MODELREC *thisP, char *objName);
void fn_1_29784(M784MODELREC *thisP, char *objName);
void fn_1_29818(M784MODELREC *thisP, char *objName);
Vec *fn_1_298AC(M784MODELREC *thisP, char *objName, Vec *out);
void fn_1_298FC(M784MODELREC *thisP, f32 t);
void fn_1_29934(M784MODELREC *thisP, f32 t);
void fn_1_2996C(M784MODELREC *thisP, f32 t);
void fn_1_299A4(M784MODELREC *thisP, f32 start, f32 end);
f32 fn_1_29A1C(M784MODELREC *thisP);
f32 fn_1_29AA0(M784MODELREC *thisP);
f32 fn_1_29AD4(M784MODELREC *thisP);
f32 fn_1_29B08(M784MODELREC *thisP);
f32 fn_1_29B3C(M784MODELREC *thisP);
f32 fn_1_29B70(M784MODELREC *thisP);
void fn_1_29BA4(M784MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_29CAC(M784MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_29D4C(M784MODELREC *thisP);
s32 fn_1_29DB4(M784MODELREC *thisP);
u8 fn_1_29EDC(M784MODELREC *thisP);
void fn_1_29F20(M784MODELREC *thisP);
void fn_1_29F50(M784MODELREC *thisP);
void fn_1_29F80(M784MODELREC *thisP, char *objName, u32 attr);
void fn_1_29FC0(M784MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_2A000(M784MODELREC *thisP);
void fn_1_2A030(M784MODELREC *thisP, char *objName, s16 dst);
void fn_1_2A084(void);
void fn_1_2A098(void);
void **fn_1_2A0AC(M784VEC *v, void **it);
void fn_1_2A13C(M784MT *r, u32 seed);
void fn_1_2A1B0(M784MT *r, u32 *key, u32 len);
u32 fn_1_2A374(M784MT *r);
u32 fn_1_2A500(M784MT *r);
f32 fn_1_2A698(M784MT *r);
f32 fn_1_2A85C(M784MT *r);
f32 fn_1_2AA20(M784MT *r);
f64 fn_1_2ABF4(M784MT *r);
f32 fn_1_2AF6C(M784MT *r);
void fn_1_2B13C(u32 seed);
u32 fn_1_2B16C(void);
s32 fn_1_2B194(s32 n);
f32 fn_1_2B1F0(void);
f32 fn_1_2B218(f32 scale);
f32 fn_1_2B250(f32 a, f32 b);
void fn_1_2B2A0(void);
s16 GMesCreate(s16 mesNo, ...);
u8 GMesStatGet(s16 id);
void __msl_assertion_failed(const char *cond, const char *file, s32 line);
void fn_1_2FFB4(void);
s32 fn_1_30104(struct CThread_s *thread, s32 arg);
s32 fn_1_30188(void *thread, s32 arg);
void fn_800F6464(void);
int fprintf(FILESTUB *file, const char *fmt, ...);
void *memcpy(void *dst, const void *src, u32 n);
void *memmove(void *dst, const void *src, u32 n);
int printf(const char *fmt, ...);
extern FILESTUB __files[];
extern SPRCACHE *lbl_1_bss_1C8;
extern OPHEAP *lbl_1_bss_1D0;
extern void *lbl_1_bss_1D8;
extern struct M783BitNode_s *lbl_1_bss_1E0;
extern void *lbl_1_bss_1E8;
extern void *lbl_1_bss_1EC;
extern s32 lbl_1_bss_1FC[2];
extern s32 lbl_1_bss_204;
extern s32 lbl_1_bss_208;
extern s32 lbl_1_bss_20C;
extern s32 lbl_1_bss_210;
extern u8 lbl_1_bss_214;
extern u8 lbl_1_bss_215;
extern u8 lbl_1_bss_218;
extern u8 lbl_1_bss_219;
extern M784MT lbl_1_bss_220;
extern void *lbl_1_bss_54;
extern u32 lbl_1_rodata_C00[2];
extern GAMESHELL *lbl_1_bss_58;
extern s32 lbl_1_bss_60;
extern s32 lbl_1_bss_64;
extern s32 lbl_1_bss_68;
extern u8 lbl_1_data_119[0x1A];
extern M784DELEGATE lbl_1_data_1A0;
extern M784DELEGATE lbl_1_data_1AC;
extern char lbl_1_data_1EE[];
extern char lbl_1_data_20B[];
extern M784SNDVIEW lbl_1_data_480[16];
extern M784RANGE lbl_1_data_540;
extern char lbl_1_data_550[];
extern char lbl_1_data_56B[];
extern char lbl_1_data_588[];
extern char lbl_1_data_594[];
extern char lbl_1_data_59C[];
extern char lbl_1_data_5B0[21];
extern u8 lbl_1_data_5C5[59];
extern char lbl_1_data_5DF[];
extern char lbl_1_data_5FC[30];
extern char lbl_1_data_658[];
extern u8 lbl_1_data_678[0x38];
extern void *lbl_1_data_6B0;
extern u8 lbl_1_data_6C0;
extern u8 lbl_1_data_6D0;
extern u8 lbl_1_data_6D1;
extern u8 lbl_1_data_6D2;
extern u8 lbl_1_data_6D3;
extern char lbl_1_data_6D4[21];
extern char lbl_1_data_6E9[];
extern char lbl_1_data_703[];
extern u8 lbl_1_data_71E[34];
extern u8 lbl_1_data_740[];
extern PTMF lbl_1_data_750;
extern u8 lbl_1_data_75C;
extern u8 lbl_1_data_75D;
extern u8 lbl_1_data_75E;
extern u8 lbl_1_data_75F;
extern char lbl_1_data_77D[];
extern char lbl_1_data_797[];
extern GAMESHELLVTBL lbl_1_data_7B8;
extern u8 lbl_1_data_8C[16];
extern M784DELEGATE lbl_1_data_B8;
extern u8 lbl_1_data_FC[0x1D];
extern f64 lbl_1_rodata_38;
extern f64 lbl_1_rodata_40;
extern s32 lbl_1_rodata_890;
extern s32 lbl_1_rodata_898;
extern f32 lbl_1_rodata_5E0;
extern f32 lbl_1_rodata_930;
extern f32 lbl_1_rodata_934;
extern f32 lbl_1_rodata_938;
extern f32 lbl_1_rodata_97C;
extern f32 lbl_1_rodata_980;
extern f32 lbl_1_rodata_990;
extern f32 lbl_1_rodata_994;
extern f32 lbl_1_rodata_998;
extern f32 lbl_1_rodata_99C;
extern f32 lbl_1_rodata_9A0;
extern f32 lbl_1_rodata_9A4;
extern f32 lbl_1_rodata_9A8;
extern f32 lbl_1_rodata_9EC;
extern f32 lbl_1_rodata_9F0;
extern f32 lbl_1_rodata_9F8;
extern f32 lbl_1_rodata_9FC;
extern f32 lbl_1_rodata_A70;
extern f64 lbl_1_rodata_A98;

/* ---- hand-written functions and data ---- */
extern void *lbl_1_bss_1F0[3];
u8 fn_1_276C4(void);
void fn_1_277C0(void);
void fn_1_27898(void);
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
extern void *fn_1_2FFDC(void *thread, u32 stackSize);
extern void *fn_1_30058(void *thread, s16 del);
extern M725TIMER *fn_1_324F0(M725TIMER *t, s32 kind);
extern void *fn_1_32588(M725TIMER *t, s16 del);
extern void fn_1_325DC(M725TIMER *t, s32 maxTime, s32 endTime, s32 recordTime);
extern void fn_1_32654(M725TIMER *t, f32 x, f32 y);
extern void fn_1_32784(M725TIMER *t, s32 offType);
extern void fn_1_32838(M725TIMER *t);
extern u8 fn_1_328D0(M725TIMER *t);
extern void fn_1_2F0DC(void);
extern u8 lbl_1_data_48[];
M725GAME *fn_1_1DE4(M725GAME *thisP);
M725GAME *fn_1_1E58(M725GAME *thisP, s16 del);
void fn_1_1EF0(M725GAME *thisP, OMOBJMAN *objMan);
void fn_1_20EC(M725GAME *thisP);
void fn_1_2290(M725GAME *thisP);
u8 fn_1_2378(M725GAME *volatile thisP);
void fn_1_23D4(M725GAME *thisP);
/* Flying object launched by the stage (list lbl_1_bss_C, size 0x48). */
typedef struct M725Shot_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784DELEGATE state;
    /* 0x14 */ u8 active; /* cleared when it hits or is collected */
    /* 0x15 */ u8 dead; /* deleted on the next update */
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 frame;
    /* 0x40 */ s32 sound;
    /* 0x44 */ M784MODELREC model;
} M725SHOT;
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
extern LNODE lbl_1_bss_C;
extern LNODE lbl_1_bss_24;
extern s8 lbl_1_bss_14;
extern s8 lbl_1_bss_2C;
extern Vec lbl_1_data_C;
extern Vec lbl_1_data_30;
extern M784DELEGATE lbl_1_data_0;
extern M784DELEGATE lbl_1_data_18;
extern M784DELEGATE lbl_1_data_24;
extern M784DELEGATE lbl_1_data_3C;
extern u8 lbl_1_data_78[];
extern void *lbl_1_bss_44;
M725SHOT *fn_1_0(M725SHOT *thisP, M784MODELREC *volatile src, Vec *pos, f32 volatile rotY);
M725SHOT *fn_1_1E4(M725SHOT *thisP, s16 del);
void fn_1_270(void);
void fn_1_364(void);
void fn_1_394(M725SHOT *thisP);
void fn_1_434(M725SHOT *thisP);
void fn_1_474(M725SHOT *thisP);
void fn_1_668(M725SHOT *thisP);
u8 fn_1_6C4(Vec *volatile pos);
void fn_1_7E4(void);
M725SHOT2 *fn_1_8B0(M725SHOT2 *thisP, M784MODELREC *volatile src, Vec *pos, f32 volatile rotY, s32 volatile target);
M725SHOT2 *fn_1_A40(M725SHOT2 *thisP, s16 del);
void fn_1_ACC(void);
void fn_1_BC0(void);
void fn_1_BF0(M725SHOT2 *thisP);
void fn_1_C90(M725SHOT2 *thisP);
void fn_1_CD0(M725SHOT2 *thisP);
void fn_1_EC8(M725SHOT2 *thisP);
u8 fn_1_F24(Vec *volatile pos, f32 volatile radius);
void fn_1_1050(void);
void fn_1_1130(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_1190(LNODE *list, void (*func)(M725SHOT *));
void fn_1_11F0(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *));
void fn_1_1250(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT2 *));
M725STAGE *fn_1_2580(M725STAGE *thisP);
M725STAGE *fn_1_2658(M725STAGE *thisP, s16 del);
void fn_1_2744(M725STAGE *thisP);
void fn_1_2768(M725STAGE *volatile stage, Vec *volatile pos, f32 volatile rotY);
void fn_1_27C8(M725STAGE *volatile stage, Vec *volatile pos, f32 volatile rotY, s32 volatile target);
void fn_1_2830(M725STAGE *thisP, s32 phase);
/* Dot product evaluated in double precision, z term first (engine vector math). */
#define M725_DOT(a, b) ((f64)(a)->z * (f64)(b)->z + ((f64)(a)->x * (f64)(b)->x + (f64)(a)->y * (f64)(b)->y))
extern void *lbl_1_bss_0[3];
extern void *lbl_1_bss_18[3];
void fn_1_12B0(void);
f64 fn_1_1610(Vec *a, Vec *b);
f64 fn_1_1640(Vec *a, Vec *b, Vec *p, Vec *out);
f64 fn_1_1980(Vec *a, Vec *volatile b, Vec *p, Vec *out);
/* Particle effect instance: one Hu3D particle model kept in one of seven effect lists. */
typedef struct M725Fx_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model;
    /* 0x0C */ s32 time;
} M725FX; /* size 0x10 */
/* Effect resources: listener that owns the three particle textures and updates every effect list. */
typedef struct M725FxRes_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ ANIMDATA *anim[3];
} M725FXRES; /* size 0x1C */
#define M725_DEG2RAD(d) (M_PI * (d) / 180.0)
#define M725_RAD2DEG(r) (180.0 * ((r) / M_PI))
extern M725FXRES *lbl_1_bss_30;
extern u32 lbl_1_rodata_138[3];
extern GXColor lbl_1_rodata_148[8];
extern GXColor lbl_1_rodata_1A4[8];
extern GXColor lbl_1_rodata_1E8[8];
extern Vec lbl_1_data_138;
extern s8 lbl_1_bss_C8;
extern f32 lbl_1_bss_C4;
extern s8 lbl_1_bss_E0;
extern void *lbl_1_data_144[];
extern void *lbl_1_bss_B0[3];
extern void *lbl_1_bss_CC[3];
extern void *lbl_1_bss_E4[3];
extern void *lbl_1_bss_F8[3];
extern void *lbl_1_bss_10C[3];
extern void *lbl_1_bss_120[3];
extern void *lbl_1_bss_134[3];
void *__construct_array(void *block, void *ctor, void *dtor, u32 size, u32 n);
void fn_1_38F4(void);
M725FXRES *fn_1_3934(M725FXRES *thisP);
M725FXRES *fn_1_3A18(M725FXRES *thisP, s16 del);
ANIMDATA *fn_1_3AFC(s32 idx);
void fn_1_3B34(M725LISTENER *thisP, s32 phase);
void fn_1_3B4C(M725FXRES *thisP);
extern LNODE lbl_1_bss_BC;
M725FX *fn_1_3B84(M725FX *thisP, Vec *volatile pos);
M725FX *fn_1_3CA8(M725FX *thisP, s16 del);
void fn_1_3D10(void);
void fn_1_3DE0(void);
void fn_1_3E10(M725FX *thisP);
void fn_1_3E94(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);
void fn_1_6A98(LNODE *list, void (*volatile func)(M725FX *));
void fn_1_6F78(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *));
extern LNODE lbl_1_bss_D8;
M725FX *fn_1_4160(M725FX *thisP, Vec *volatile pos);
M725FX *fn_1_42B0(M725FX *thisP, s16 del);
void fn_1_4318(void);
void fn_1_43E8(void);
void fn_1_4418(M725FX *thisP);
void fn_1_449C(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);
void fn_1_6AF8(LNODE *list, void (*volatile func)(M725FX *));
void fn_1_6F18(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *));
extern LNODE lbl_1_bss_F0;
M725FX *fn_1_4770(M725FX *thisP, Vec *volatile pos);
M725FX *fn_1_48A8(M725FX *thisP, s16 del);
void fn_1_4910(void);
void fn_1_49E0(void);
void fn_1_4A10(M725FX *thisP);
void fn_1_4A94(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);
void fn_1_6B58(LNODE *list, void (*volatile func)(M725FX *));
void fn_1_6EB8(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *));
extern LNODE lbl_1_bss_104;
M725FX *fn_1_4DA8(M725FX *thisP, Vec *volatile pos);
M725FX *fn_1_4FB8(M725FX *thisP, s16 del);
void fn_1_5020(void);
void fn_1_50F0(void);
void fn_1_5120(M725FX *thisP);
void fn_1_51A4(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);
void fn_1_6BB8(LNODE *list, void (*volatile func)(M725FX *));
void fn_1_6E58(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *));
extern LNODE lbl_1_bss_118;
M725FX *fn_1_548C(M725FX *thisP, Vec *volatile pos);
M725FX *fn_1_569C(M725FX *thisP, s16 del);
void fn_1_5704(void);
void fn_1_57D4(void);
void fn_1_5804(M725FX *thisP);
void fn_1_5888(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);
void fn_1_6C18(LNODE *list, void (*volatile func)(M725FX *));
void fn_1_6DF8(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *));
extern LNODE lbl_1_bss_12C;
M725FX *fn_1_5B80(M725FX *thisP, Vec *volatile pos);
M725FX *fn_1_5CD0(M725FX *thisP, s16 del);
void fn_1_5D38(void);
void fn_1_5E08(void);
void fn_1_5E38(M725FX *thisP);
void fn_1_5EBC(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);
void fn_1_6C78(LNODE *list, void (*volatile func)(M725FX *));
void fn_1_6D98(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *));
extern LNODE lbl_1_bss_140;
M725FX *fn_1_62E0(M725FX *thisP, Vec *volatile pos);
M725FX *fn_1_6430(M725FX *thisP, s16 del);
void fn_1_6498(void);
void fn_1_6568(void);
void fn_1_6598(M725FX *thisP);
void fn_1_661C(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);
void fn_1_6CD8(LNODE *list, void (*volatile func)(M725FX *));
void fn_1_6D38(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *));
/* Shadow focus point: a position and radius the shadow camera must cover. */
typedef struct M725Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
} M725FOCUS; /* size 0x10 */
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
} M725CAMERA; /* size 0x78 */
/* Virtual destructor call (vtable slot 2). */
#pragma cplusplus on
/* C++ view used only for the virtual deleting dtor call: vptr at 0x8 (after the list link), slot 0 at vtable + 8. */
struct M725V8 {
    /* 0x00 */ s32 link[2];
    virtual M725V8 *Dtor(s16 del);
};
/* GAMESHELL: vptr at 0x0 (slot order of its vtable). */
struct GameShellV {
    virtual GameShellV *Dtor(s16 del);
    virtual void Setup(OMOBJMAN *objMan);
    virtual void Update(void);
    virtual void OnExit(void);
};
/* Object with the vptr at 0x8 and one hook after the dtor (vtable + 0xC). */
struct M725V8Run {
    /* 0x00 */ s32 link[2];
    virtual M725V8Run *Dtor(s16 del);
    virtual void Run(void);
};
/* Same vptr position, with the list-member update hooks (vtable + 0xC, + 0x10). */
struct M725VLst {
    /* 0x00 */ s32 link[2];
    virtual M725VLst *Dtor(s16 del);
    virtual void Update3(s32 bit);
    virtual void Update4(void);
};
/* Real member function pointer views of a delegate (PTMF), for calls from C++ regions (emit __ptmf_scall). */
struct M725Cls;
typedef void (M725Cls::*M725PMF)(void);
typedef void (M725Cls::*M725PMFARG)(void *);
#pragma cplusplus reset
/* Virtual deleting dtor call; the caller must be compiled with `#pragma cplusplus on`. */
#define M725_VDTOR(o, del) ((M725LISTENER *)((M725V8 *)(o))->Dtor(del))
extern s32 lbl_1_bss_38;
extern s32 lbl_1_bss_3C;
extern s32 lbl_1_bss_40;
extern M725CAMERA *lbl_1_bss_50;
extern M725FOCUS lbl_1_bss_70[4];
extern const M784POSE lbl_1_rodata_B0;
extern const Vec lbl_1_rodata_CC;
extern M784DELEGATE lbl_1_data_A0;
extern M784DELEGATE lbl_1_data_AC;
extern M784DELEGATE lbl_1_data_C4;
extern M784DELEGATE lbl_1_data_D0;
extern M784DELEGATE lbl_1_data_DC;
extern void *lbl_1_data_E8[];
void *fn_1_2C0BC(void *s, u16 camBit, Vec *dir, f32 fovDeg);
void fn_1_2C580(void *s, M781INTVEC *src, u16 mask);
void fn_1_2400(void);
M725CAMERA *fn_1_29C0(M725CAMERA *thisP);
M725CAMERA *fn_1_2B04(M725CAMERA *thisP, s16 del);
void fn_1_2BD0(M725CAMERA *thisP);
void fn_1_2C90(M725CAMERA *thisP);
void fn_1_2F50(M725CAMERA *thisP);
void fn_1_308C(M725CAMERA *thisP, s32 phase);
void fn_1_31FC(register M725CAMERA *thisP);
void fn_1_33B0(M725CAMERA *thisP);
void fn_1_3424(M725CAMERA *thisP);
/* Arena: the floor model plus four walls that rise from below at the start (each with a landing sound). */
typedef struct M725Field_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC floor;
    /* 0x12 */ M784MODELREC wall[4];
    /* 0x1C */ Vec wallPos[4];
    /* 0x4C */ u8 wallUp[4];
} M725FIELD; /* size 0x50 */
extern M725FIELD *lbl_1_bss_4C;
extern f32 lbl_1_bss_148;
extern u8 lbl_1_bss_14C;
extern s32 lbl_1_bss_150;
extern void *lbl_1_data_158[];
M725FIELD *fn_1_73A0(M725FIELD *thisP);
M725FIELD *fn_1_76D0(M725FIELD *thisP, s16 del);
void fn_1_7820(M725FIELD *thisP);
void fn_1_799C(M725FIELD *thisP, s32 phase);
void fn_1_7A20(void);
void fn_1_7A6C(Vec *volatile out);
/* Item field: seven item spots scattered over the arena (relaxed apart), the shared item model and a draw hook. */
typedef struct M725Items_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC hook;
    /* 0x14 */ Vec pts[7];
    /* 0x68 */ M784MODELREC model;
} M725ITEMS; /* size 0x6C */
extern M725ITEMS *lbl_1_bss_48;
extern f64 lbl_1_bss_158;
extern s8 lbl_1_bss_160;
extern f64 lbl_1_bss_168;
extern s8 lbl_1_bss_170;
extern void *lbl_1_data_170[];
M725ITEMS *fn_1_7B1C(M725ITEMS *thisP);
M725ITEMS *fn_1_7CEC(M725ITEMS *thisP, s16 del);
void fn_1_7DD4(Vec *p);
void fn_1_82A0(M725ITEMS *thisP, Vec *a, Vec *b, Vec *outA, Vec *outB);
void fn_1_8724(M725ITEMS *thisP);
void fn_1_9750(M725ITEMS *thisP, s32 phase);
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
} M725TANK; /* size 0x11C */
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
} M725KART; /* size 0x164 */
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
} M725PLAYER; /* size 0xE0 */
extern const u32 lbl_1_rodata_360[2];
extern const Vec lbl_1_rodata_398[4];
extern LNODE lbl_1_bss_190;
extern f32 lbl_1_bss_198;
extern s32 lbl_1_bss_178;
extern s32 lbl_1_bss_17C;
extern s32 lbl_1_bss_180;
extern void *lbl_1_bss_184[3];
extern s32 lbl_1_data_248[4][16];
extern M784DELEGATE lbl_1_data_188;
extern M784DELEGATE lbl_1_data_194;
extern M784DELEGATE lbl_1_data_1A0;
extern M784DELEGATE lbl_1_data_1AC;
extern M784DELEGATE lbl_1_data_1B8;
extern M784DELEGATE lbl_1_data_1C4;
void *fn_1_2E7C8(void *box, s32 max, s32 charNo, const u32 *ids);
s32 fn_1_2EB90(void *box, s32 n);
void fn_1_2EF1C(void *box, f32 x, f32 y);
void fn_1_2E5A4(void *box, s32 color);
void *fn_1_12B4C(M725TANK *tank);
void *fn_1_CFF4(M725KART *kart, s32 playerNo);
void fn_1_13178(M725TANK *tank);
void fn_1_D98C(M725KART *kart);
void fn_1_13278(M725TANK *t, Vec *pos, f32 rotY);
void fn_1_14BFC(M725TANK *tank, s32 blink);
void fn_1_1444C(M725TANK *tank);
void fn_1_DAB4(M725KART *kart, Vec *pos, f32 rotY);
void fn_1_FBB8(M725KART *kart, s32 blink);
void fn_1_F224(M725KART *kart);
u8 fn_1_102A8(M725PLAYER *thisP, s32 team);
u8 fn_1_104B8(M725PLAYER *thisP, Vec *dir);
void fn_1_12754(M725PLAYER *thisP);
void fn_1_12858(M725PLAYER *thisP, Vec *dir);
void fn_1_CC18(M725PLAYER *thisP);
void fn_1_CD38(M725PLAYER *thisP, Vec *dir);
void fn_1_109D4(M725PLAYER *thisP);
void fn_1_BB38(M784S16VEC *v, u32 n);
void fn_1_BD5C(LNODE *list, void (*volatile func)(M725PLAYER *));
void fn_1_BDBC(LNODE *it, LNODE *volatile end, void (*volatile func)(M725PLAYER *));
LNODE *fn_1_981C(void);
LNODE *fn_1_9840(void);
void fn_1_984C(void);
void fn_1_98F0(Vec *out, s32 volatile team, s32 teamIdx);
void fn_1_9A28(M725PLAYER *thisP);
void fn_1_9AC0(M725PLAYER *thisP);
M725PLAYER *fn_1_9B04(M725PLAYER *thisP, s32 playerNo, s32 team, s32 volatile teamIdx);
M725PLAYER *fn_1_A02C(M725PLAYER *thisP, s16 del);
s16 fn_1_A320(M725PLAYER *thisP, s32 volatile dataNum);
void fn_1_A39C(void);
s32 fn_1_A448(void);
u8 fn_1_A56C(void);
void fn_1_A608(void);
void fn_1_A66C(M725PLAYER *thisP);
void fn_1_A734(Vec *out);
u8 fn_1_A7C4(void);
void fn_1_A850(M725PLAYER *thisP);
void fn_1_A894(M725PLAYER *thisP);
void fn_1_A8D8(M725PLAYER *thisP);
void fn_1_A930(M725PLAYER *thisP);
void fn_1_A988(register M725PLAYER *thisP);
void fn_1_A9E0(M725PLAYER *volatile thisP);
void fn_1_AA08(M725PLAYER *thisP);
void fn_1_AA50(M725PLAYER *thisP);
void fn_1_ABB4(M725PLAYER *thisP);
void fn_1_ADC8(M725PLAYER *thisP);
void fn_1_AE80(M725PLAYER *thisP, s32 motIdx, u8 volatile loop);
void fn_1_AF34(M725PLAYER *thisP, s32 motIdx, u8 loop);
void fn_1_AFBC(M725PLAYER *thisP);
void fn_1_B1A4(M725PLAYER *thisP);
void fn_1_B34C(M725PLAYER *thisP);
void fn_1_B468(M725PLAYER *volatile thisP);
void fn_1_BC60(void);
void fn_1_BE1C(M725PLAYER *thisP);
void fn_1_BE54(M725PLAYER *thisP);
u8 fn_1_C004(M725PLAYER *thisP, Vec *out);
extern const u32 lbl_1_rodata_4EC[4];
void fn_1_D444(f32 *angle, f32 turns);
f32 fn_1_12ED0(f32 t, f32 dt);
void fn_1_D4C4(M725KART *kart, f32 left, f32 right, f32 volatile steer);
void fn_1_12F20(M725TANK *tank, f32 left, f32 right);
void fn_1_D908(M725KART *kart);
void fn_1_1310C(M725TANK *tank);
void fn_1_DA48(M725KART *kart);
void fn_1_1320C(M725TANK *tank);
/* Item box on one of the seven spots: picked up by driving through it (then plays its open motion and is deleted). */
typedef struct M725Item_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ u32 kind; /* random */
    /* 0x34 */ s32 idx;
    /* 0x38 */ M784MODELREC model;
} M725ITEM; /* size 0x3C */
extern LNODE lbl_1_bss_1BC;
extern void *lbl_1_bss_1B0[3];
extern M784DELEGATE lbl_1_data_468;
extern M784DELEGATE lbl_1_data_474;
void *fn_1_14DF8(M725ITEM *thisP, M784MODELREC *volatile src, Vec *pos, s32 volatile idx);
void fn_1_14F88(void);
void fn_1_15074(void);
void fn_1_150A4(register M725ITEM *thisP);
void fn_1_150E4(M725ITEM *thisP);
void fn_1_15128(M725ITEM *thisP);
void fn_1_151C4(M725ITEM *thisP);
void fn_1_1524C(void);
void fn_1_172FC(LNODE *list, void (*volatile func)(M725ITEM *));
void fn_1_1735C(LNODE *it, LNODE *volatile end, void (*volatile func)(M725ITEM *));
void fn_1_173BC(void);
void fn_1_DF44(Vec *pos, Vec *center, Vec *vel, Vec *spin);
void fn_1_F0C8(Vec *rot, Vec *add);
void fn_1_135D0(Vec *pos, Vec *center, Vec *vel, Vec *spin);
void fn_1_142F0(Vec *rot, Vec *add);
/* Vehicle of the solo player (team 0): a tank; parts 1-4 are the two treads (two models each, animated by time).
   When knocked out (unk0) the parts fly apart with vel/spin. */
/* Vehicle of a team player (team 1): a kart; part 0 is the body (per player), 1-6 the wheels. When knocked out
   (unk0) the parts fly apart with vel/spin. */
/* Vehicle of the solo player (team 0): a tank; parts 1-4 are the two treads (two models each, animated by time).
   When knocked out (unk0) the parts fly apart with vel/spin. */
/* Vehicle of a team player (team 1): a kart; part 0 is the body (per player), 1-6 the wheels. When knocked out
   (unk0) the parts fly apart with vel/spin. */
/* rot += add with each angle wrapped back into -180..180 (fn_1_F0C8 written out). */
#define M725_ADD_ANGLES(rot, add) \
    do { \
        PSVECAdd((rot), (add), (rot)); \
        if ((rot)->x > 180.0f) { \
            (rot)->x -= 360.0f; \
        } \
        if ((rot)->y > 180.0f) { \
            (rot)->y -= 360.0f; \
        } \
        if ((rot)->z > 180.0f) { \
            (rot)->z -= 360.0f; \
        } \
        if ((rot)->x < -180.0f) { \
            (rot)->x += 360.0f; \
        } \
        if ((rot)->y < -180.0f) { \
            (rot)->y += 360.0f; \
        } \
        if ((rot)->z < -180.0f) { \
            (rot)->z += 360.0f; \
        } \
    } while (0)
/* Vehicle of the solo player (team 0): a tank; parts 1-4 are the two treads (two models each, animated by time).
   When knocked out (unk0) the parts fly apart with vel/spin. */
/* Vehicle of a team player (team 1): a kart; part 0 is the body (per player), 1-6 the wheels. When knocked out
   (unk0) the parts fly apart with vel/spin. */
void fn_1_E198(M725KART *kart);
void fn_1_13824(M725TANK *tank);
extern M784DELEGATE lbl_1_data_358;
s32 fn_1_2EDEC(void *box);
u8 fn_1_FD54(M725PLAYER *thisP, Vec *dir);
u8 fn_1_FEA0(M725PLAYER *thisP, Vec *target);
u8 fn_1_FFE0(M725PLAYER *thisP, Vec *target);
void fn_1_10120(M725PLAYER *thisP);
u8 fn_1_11B6C(M725PLAYER *thisP, Vec *dir);
u8 fn_1_C0A4(M725PLAYER *thisP, Vec *dir);
extern const Vec lbl_1_rodata_638[2][3];
u8 fn_1_10634(M725PLAYER *thisP, f64 minDist, Vec *a, Vec *b, Vec *outA, Vec *outB);
void fn_1_16B88(Vec *pos, Vec *pts, f32 radius);
extern s32 lbl_1_bss_1A0;
extern s32 lbl_1_bss_1A4;
extern s32 lbl_1_bss_1A8;
u8 fn_1_10F80(Vec *pos, s32 volatile shooter);
u8 fn_1_113C0(Vec *pos);
void fn_1_117D0(void);
extern s32 lbl_1_data_368[4][16];
void fn_1_1182C(M725PLAYER *thisP);
u8 fn_1_119C4(M725PLAYER *thisP, Vec *out);
extern const Vec lbl_1_rodata_71C;
extern const f32 lbl_1_rodata_484[4];
extern const f32 lbl_1_rodata_728[4];
void fn_1_15328(Vec *pos, Vec *center, Vec *corners);
void fn_1_15630(Vec *pos, Vec *a, Vec *b, Vec *center);
void fn_1_15964(Vec *pos, Vec *center, Vec *corners);
void fn_1_163B4(Vec *pos, Vec *corners);
void fn_1_16884(Vec *pos, Vec *center, Vec *pts, f32 radius);
u8 fn_1_17030(Vec *pos, u8 volatile open);
/* ---- end hand-written ---- */

#pragma dont_inline off
/* list.empty(): the head points to itself. */
static u8 M725_ListEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
#pragma dont_inline reset

static inline void M725_VecInit(Vec *v, f64 x, f64 y, f64 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* Next node of a list walk. */
static inline LNODE *M725_ListNext(LNODE *n)
{
    return n->next;
}

static inline void M725_VecSet(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}


GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_58;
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
static Vec *M784_VecDtor(Vec *x)
{
    return x;
}
static void M784_BlendLook(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_9EC - t);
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
static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}
static M784QENT *M784_QEntDtor(M784QENT *x)
{
    return x;
}
static M783QENT *M783_QEntDtor(M783QENT *x)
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
static REGNODE_708 **RegRoot_708(REGMAP_708 *m)
{
    return &m->root;
}
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile sv = self;

    return *a < *b;
}
#pragma dont_inline off
static s32 M781_AngToFix(f64 a)
{
    return (s32)(lbl_1_rodata_38 * a);
}
static s32 M781_FixDiff(s32 a, s32 b)
{
    return ((a - b - 0x8000) & 0xFFFF) - 0x8000;
}
static f32 M781_FixToAng(s32 w)
{
    return lbl_1_rodata_40 * w;
}
#pragma dont_inline reset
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
f32 M781_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M781SNDVIEW *view)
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
static u8 QEntGt(M783QENT *a, M783QENT *b)
{
    s32 r = a->time > b->time;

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
static Vec *M783_VecAt(M783VEC *v, s32 i)
{
    Vec **pp = (Vec **)&v->data;
    return *pp + i;
}
static f32 *M783_FAt(M783VEC *v, s32 i)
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
static RNODE **RRoot(RMAP *m)
{
    return &m->root;
}
static u8 LEmpty(M782LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
GAMESHELL *ShellGet_702(void)
{
    return lbl_1_bss_58;
}

/* Shot constructor: copies the stage's model, plays the launch sound and starts in state lbl_1_data_0. */
M725SHOT *fn_1_0(M725SHOT *thisP, M784MODELREC *volatile src, Vec *pos, f32 volatile rotY)
{
    LNODE *node = &thisP->node;

    fn_1_26C50((M782LNODE *)node);
    thisP->active = 1;
    thisP->dead = 0;
    thisP->pos = *pos;
    fn_1_2889C(&thisP->model, src);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_C);
    fn_1_28DDC(&thisP->model, 2);
    fn_1_28A48(&thisP->model, 0x4000);
    fn_1_28A80(&thisP->model, 1);
    thisP->rot.x = thisP->rot.z = 0.0f;
    thisP->rot.y = rotY;
    fn_1_434(thisP);
    M784_SET_CB(thisP->state, lbl_1_data_0);
    thisP->sound = fn_1_18AF8(1, 0x5B5, pos);
    return thisP;
}

#pragma dont_inline off
/* fn_1_12C <- m784DLL:fn_1_14644 (100%) */
M784MODELREC *fn_1_12C(M784MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_28A00((M784MODELREC *)r, -1);
        }
        if (del > 0) {
            fn_1_1BA10(r);
        }
    }
    return r;
}

/* fn_1_18C <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_18C(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

M725SHOT *fn_1_1E4(M725SHOT *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_17894(thisP->sound);
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_28A00(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_26C5C(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Deletes every shot, last first. */
void fn_1_270(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_C)) {
        LNODE *tmp = lbl_1_bss_C.prev;
        LNODE *tmp2 = tmp;
        M725SHOT *o = (M725SHOT *)tmp2;

        if (o != 0) {
            fn_1_17894(o->sound);
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_28A00(&o->model, -1);
                }
            }
            if (o != 0) {
                fn_1_26C5C(&o->node, 0);
            }
            fn_1_1BA10(o);
        }
    }
}

void fn_1_364(void)
{
    fn_1_1190(&lbl_1_bss_C, fn_1_394);
}

/* Shot update: runs the state, then syncs the model or deletes the shot once it is dead. */
void fn_1_394(register M725SHOT *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x8
        bl __ptmf_scall
        nop
    }
    if (thisP->dead == 0) {
        fn_1_434(thisP);
    } else if (thisP != 0) {
        fn_1_17894(thisP->sound);
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_28A00(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_26C5C(&thisP->node, 0);
        }
        fn_1_1BA10(thisP);
    }
}

void fn_1_434(M725SHOT *thisP)
{
    fn_1_28BF8(&thisP->model, &thisP->rot);
    fn_1_28B68(&thisP->model, &thisP->pos);
}

/* Flying state: moves 3000 units per second along the heading, leaves a trail and dies when it hits
   (fn_1_113C0), leaves the field (squared distance from the center over 1500^2) or lands (fn_1_17030). */
void fn_1_474(M725SHOT *thisP)
{
    Mtx m;
    void *trail;
    void *burst;
    u8 hit;

    if (lbl_1_bss_14 == 0) {
        lbl_1_data_C.z = 3000.0f / fn_1_111C(1.0f);
        lbl_1_bss_14 = 1;
    }
    thisP->frame++;
    PSMTXRotRad(m, 0x79, 0.017453292f * thisP->rot.y);
    PSMTXMultVec(m, &lbl_1_data_C, &thisP->vel);
    thisP->pos.x = thisP->pos.x + thisP->vel.x;
    thisP->pos.z = thisP->pos.z + thisP->vel.z;
    fn_1_28BF8(&thisP->model, &thisP->rot);
    fn_1_28B68(&thisP->model, &thisP->pos);
    fn_1_192F0(1, thisP->sound, &thisP->pos);
    fn_1_19880(1, thisP->sound, &thisP->pos);
    trail = fn_1_1B910(0x10);
    if (trail != 0) {
        trail = fn_1_548C(trail, &thisP->pos);
    }
    hit = fn_1_113C0(&thisP->pos);
    if (2250000.0f < thisP->pos.x * thisP->pos.x + thisP->pos.z * thisP->pos.z) {
        hit = 1;
    }
    if (fn_1_17030(&thisP->pos, 1) != 0) {
        hit = 1;
    }
    if (hit != 0) {
        fn_1_18AF8(1, 0x5BB, &thisP->pos);
        burst = fn_1_1B910(0x10);
        if (burst != 0) {
            burst = fn_1_3B84(burst, &thisP->pos);
        }
        thisP->dead = 1;
    }
}

/* Stops the shot: inactive, idle state. */
void fn_1_668(M725SHOT *thisP)
{
    thisP->active = 0;
    M784_SET_CB(thisP->state, lbl_1_data_18);
}

#pragma dont_inline reset
/* Marks the object for deletion on the next update. */
void fn_1_6B4(M725SHOT *thisP)
{
    thisP->dead = 1;
}

/* fn_1_6C0 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_6C0(void)
{
}

/* Deactivates every active shot within 60 units of pos (with a burst effect); returns whether one was hit. */
u8 fn_1_6C4(Vec *volatile pos)
{
    LNODE *end;
    LNODE *tmp = lbl_1_bss_C.next;
    LNODE *tmp2 = tmp;
    M725SHOT *it = (M725SHOT *)tmp2;
    u8 hit;

    end = &lbl_1_bss_C;
    hit = 0;

    while ((LNODE *)it != end) {
        if (it->active != 0) {
            Vec d;
            f32 dist2;
            f32 dist;

            PSVECSubtract(pos, &it->pos, &d);
            dist = PSVECMag(&d);
            dist2 = dist;
            if (dist2 < 60.0) {
                void *burst;

                it->active = 0;
                M784_SET_CB(it->state, lbl_1_data_18);
                hit = 1;
                burst = fn_1_1B910(0x10);
                if (burst != 0) {
                    burst = fn_1_3B84(burst, &it->pos);
                }
            }
        }
        {
            LNODE *next = it->node.next;

            it = (M725SHOT *)next;
        }
    }
    return hit;
}

/* Deactivates every active shot (with a burst effect). */
void fn_1_7E4(void)
{
    LNODE *end;
    LNODE *tmp = lbl_1_bss_C.next;
    LNODE *tmp2 = tmp;
    M725SHOT *it = (M725SHOT *)tmp2;

    end = &lbl_1_bss_C;

    while ((LNODE *)it != end) {
        if (it->active != 0) {
            void *burst;

            it->active = 0;
            M784_SET_CB(it->state, lbl_1_data_18);
            burst = fn_1_1B910(0x10);
            if (burst != 0) {
                burst = fn_1_3B84(burst, &it->pos);
            }
        }
        {
            LNODE *next = it->node.next;

            it = (M725SHOT *)next;
        }
    }
}

M725SHOT2 *fn_1_8B0(M725SHOT2 *thisP, M784MODELREC *volatile src, Vec *pos, f32 volatile rotY, s32 volatile target)
{
    LNODE *node = &thisP->node;

    fn_1_26C50((M782LNODE *)node);
    thisP->active = 1;
    thisP->dead = 0;
    thisP->pos = *pos;
    thisP->target = target;
    fn_1_2889C(&thisP->model, src);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_24);
    fn_1_28DDC(&thisP->model, 2);
    fn_1_28A48(&thisP->model, 0x4000);
    fn_1_28A80(&thisP->model, 1);
    thisP->rot.x = thisP->rot.z = 0.0f;
    thisP->rot.y = rotY;
    fn_1_C90(thisP);
    M784_SET_CB(thisP->state, lbl_1_data_24);
    thisP->sound = fn_1_18AF8(1, 0x5B9, pos);
    return thisP;
}

#pragma dont_inline off
/* fn_1_9E8 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_9E8(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

M725SHOT2 *fn_1_A40(M725SHOT2 *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_17894(thisP->sound);
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_28A00(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_26C5C(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

void fn_1_ACC(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_24)) {
        LNODE *tmp = lbl_1_bss_24.prev;
        LNODE *tmp2 = tmp;
        M725SHOT2 *o = (M725SHOT2 *)tmp2;

        if (o != 0) {
            fn_1_17894(o->sound);
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_28A00(&o->model, -1);
                }
            }
            if (o != 0) {
                fn_1_26C5C(&o->node, 0);
            }
            fn_1_1BA10(o);
        }
    }
}

void fn_1_BC0(void)
{
    fn_1_1130(&lbl_1_bss_24, fn_1_BF0);
}

void fn_1_BF0(register M725SHOT2 *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x8
        bl __ptmf_scall
        nop
    }
    if (thisP->dead == 0) {
        fn_1_C90(thisP);
    } else if (thisP != 0) {
        fn_1_17894(thisP->sound);
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_28A00(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_26C5C(&thisP->node, 0);
        }
        fn_1_1BA10(thisP);
    }
}

void fn_1_C90(M725SHOT2 *thisP)
{
    fn_1_28BF8(&thisP->model, &thisP->rot);
    fn_1_28B68(&thisP->model, &thisP->pos);
}

/* Flying state of the second kind: like fn_1_474, but the hit test is fn_1_10F80 against the target slot. */
void fn_1_CD0(M725SHOT2 *thisP)
{
    Mtx m;
    void *trail;
    void *burst;
    u8 hit;

    if (lbl_1_bss_2C == 0) {
        lbl_1_data_30.z = 3000.0f / fn_1_111C(1.0f);
        lbl_1_bss_2C = 1;
    }
    thisP->frame++;
    PSMTXRotRad(m, 0x79, 0.017453292f * thisP->rot.y);
    PSMTXMultVec(m, &lbl_1_data_30, &thisP->vel);
    thisP->pos.x = thisP->pos.x + thisP->vel.x;
    thisP->pos.z = thisP->pos.z + thisP->vel.z;
    fn_1_28BF8(&thisP->model, &thisP->rot);
    fn_1_28B68(&thisP->model, &thisP->pos);
    fn_1_192F0(1, thisP->sound, &thisP->pos);
    fn_1_19880(1, thisP->sound, &thisP->pos);
    trail = fn_1_1B910(0x10);
    if (trail != 0) {
        trail = fn_1_4DA8(trail, &thisP->pos);
    }
    hit = fn_1_10F80(&thisP->pos, thisP->target);
    if (2250000.0f < thisP->pos.x * thisP->pos.x + thisP->pos.z * thisP->pos.z) {
        hit = 1;
    }
    if (fn_1_17030(&thisP->pos, 0) != 0) {
        hit = 1;
    }
    if (hit != 0) {
        fn_1_18AF8(1, 0x5BB, &thisP->pos);
        burst = fn_1_1B910(0x10);
        if (burst != 0) {
            burst = fn_1_3B84(burst, &thisP->pos);
        }
        thisP->dead = 1;
    }
}

void fn_1_EC8(M725SHOT2 *thisP)
{
    thisP->active = 0;
    M784_SET_CB(thisP->state, lbl_1_data_3C);
}

#pragma dont_inline reset
/* Marks the object for deletion on the next update. */
void fn_1_F14(M725SHOT *thisP)
{
    thisP->dead = 1;
}

/* fn_1_F20 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_F20(void)
{
}

/* Deactivates every active shot of the second kind within `radius` of pos; returns whether one was hit. */
u8 fn_1_F24(Vec *volatile pos, f32 volatile radius)
{
    LNODE *end;
    LNODE *tmp = lbl_1_bss_24.next;
    LNODE *tmp2 = tmp;
    M725SHOT2 *it = (M725SHOT2 *)tmp2;
    u8 hit;

    end = &lbl_1_bss_24;
    hit = 0;

    while ((LNODE *)it != end) {
        if (it->active != 0) {
            Vec d;
            f32 dist2;
            f32 dist;

            PSVECSubtract(pos, &it->pos, &d);
            dist = PSVECMag(&d);
            dist2 = dist;
            if (dist2 < radius) {
                void *burst;

                it->active = 0;
                M784_SET_CB(it->state, lbl_1_data_3C);
                hit = 1;
                burst = fn_1_1B910(0x10);
                if (burst != 0) {
                    burst = fn_1_3B84(burst, &it->pos);
                }
            }
        }
        {
            LNODE *next = it->node.next;

            it = (M725SHOT2 *)next;
        }
    }
    return hit;
}

void fn_1_1050(void)
{
    LNODE *end;
    LNODE *tmp = lbl_1_bss_24.next;
    LNODE *tmp2 = tmp;
    M725SHOT2 *it = (M725SHOT2 *)tmp2;

    end = &lbl_1_bss_24;

    while ((LNODE *)it != end) {
        if (it->active != 0) {
            void *burst;

            it->active = 0;
            M784_SET_CB(it->state, lbl_1_data_3C);
            burst = fn_1_1B910(0x10);
            if (burst != 0) {
                burst = fn_1_3B84(burst, &it->pos);
            }
        }
        {
            LNODE *next = it->node.next;

            it = (M725SHOT2 *)next;
        }
    }
}

#pragma dont_inline on
/* fn_1_111C <- m708DLL:SecToFramesF32 (100%) */
f32 fn_1_111C(f32 sec)
{
    return 60.0f * sec;
}

void fn_1_1130(LNODE *list, void (*volatile func)(M725SHOT2 *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_1250(tmp2, end, func);
}

void fn_1_1190(LNODE *list, void (*volatile func)(M725SHOT *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_11F0(tmp2, end, func);
}

void fn_1_11F0(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_1250(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT2 *))
{
    while (it != end) {
        LNODE *next;

        func((M725SHOT2 *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the two shot lists, destroyed at exit. */
void fn_1_12B0(void)
{
    LNODE *l1 = &lbl_1_bss_C;
    LNODE *l1b;
    LNODE *l2;
    LNODE *l2b;

    fn_1_26C50((M782LNODE *)l1);
    l1b = l1;
    fn_1_1B740(l1b, fn_1_139C, lbl_1_bss_0);
    l2 = &lbl_1_bss_24;
    fn_1_26C50((M782LNODE *)l2);
    l2b = l2;
    fn_1_1B740(l2b, fn_1_1344, lbl_1_bss_18);
}

#pragma dont_inline off
/* fn_1_1344 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_1344(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* fn_1_139C <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_139C(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
#pragma dont_inline off
/* fn_1_13F4 <- m781DLL:fn_1_360C (100%) */
/* Shortest signed angle difference a - b in radians (angles go through 16 bit units). */
f32 fn_1_13F4(f64 a, f64 b)
{
    s32 ia = M781_AngToFix(a);
    s32 ib = M781_AngToFix(b);
    s32 d = M781_FixDiff(ia, ib);

    return M781_FixToAng(d);
}

/* fn_1_14AC <- m781DLL:fn_1_36C4 (100%) */
/* Angle difference a - b clamped to +-limit. */
f32 fn_1_14AC(f32 a, f32 b, f32 limit)
{
    f32 d = fn_1_13F4(a, b);
    f32 r;

    if (d < -limit) {
        r = -limit;
    } else if (d > limit) {
        r = limit;
    } else {
        r = d;
    }
    return r;
}
#pragma dont_inline reset

f64 fn_1_1610(Vec *a, Vec *b)
{
    return M725_DOT(a, b);
}

static inline Vec *M725_VecSub(Vec *out, Vec *a, Vec *b)
{
    PSVECSubtract(a, b, out);
    return out;
}

static inline Vec *M725_VecScale(Vec *v, f32 k)
{
    PSVECScale(v, v, k);
    return v;
}

static inline Vec *M725_VecAdd(Vec *out, Vec *a, Vec *b)
{
    PSVECAdd(a, b, out);
    return out;
}

#pragma dont_inline off
/* Projects p onto the line a-b: out = a + t * (b - a), returns t. */
f64 fn_1_1640(Vec *a, Vec *b, Vec *p, Vec *out)
{
    Vec d;
    f64 len2b;
    f64 len2;
    f64 da;
    f64 dp;
    f64 t;

    M725_VecSub(&d, b, a);
    len2 = M725_DOT(&d, &d);
    len2b = len2;
    da = M725_DOT(a, &d);
    dp = M725_DOT(p, &d);
    t = (dp - da) / len2b;
    M725_VecScale(&d, t);
    M725_VecAdd(out, a, &d);
    return t;
}

#pragma cplusplus on
static inline Vec &VSub(Vec *a, Vec *b, Vec *out)
{
    PSVECSubtract(a, b, out);
    return *out;
}

static inline Vec &VScale(Vec *in, Vec *out, f32 s)
{
    PSVECScale(in, out, s);
    return *out;
}

static inline Vec &VAdd(Vec *a, Vec *b, Vec *out)
{
    PSVECAdd(a, b, out);
    return *out;
}

static inline f64 VDot(Vec *a, Vec *b)
{
    return M725_DOT(a, b);
}

static inline f64 SegProj(Vec *a, Vec *b, Vec *p, Vec *out)
{
    Vec d;
    f64 len2;
    f64 t;

    VSub(b, a, &d);
    len2 = VDot(&d, &d);
    t = (VDot(p, &d) - VDot(a, &d)) / len2;
    VScale(&d, &d, t);
    VAdd(a, &d, out);
    return t;
}

/* True when the projection of p falls on the segment a-b. */
extern "C" bool fn_1_1790(Vec *a, Vec *volatile b, Vec *p, Vec *out)
{
    f64 t = SegProj(a, b, p, out);

    return t >= 0.0 && t <= 1.0;
}

/* Distance from p to the segment a-b, or -1 when the projection falls outside it (out = projected point). */
extern "C" f64 fn_1_1980(Vec *a, Vec *volatile b, Vec *p, Vec *out)
{
    bool onSeg = fn_1_1790(a, b, p, out);

    if (onSeg) {
        f32 dx = p->x - out->x;
        f32 dy = p->y - out->y;
        f32 dz = p->z - out->z;

        return sqrt((f64)dz * (f64)dz + ((f64)dx * (f64)dx + (f64)dy * (f64)dy));
    }
    return -1.0;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Game constructor: shell, game thread (0x8000 byte stack), event registry and the minigame timer. */
M725GAME *fn_1_1DE4(M725GAME *thisP)
{
    fn_1_27948(&thisP->shell);
    fn_1_2FFDC(thisP->thread, 0x8000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_48;
    *(void **)thisP->thread = lbl_1_data_48 + 0x18;
    fn_1_24804(&thisP->events);
    fn_1_324F0(&thisP->timer, 0);
    return thisP;
}

M725GAME *fn_1_1E58(M725GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_48;
        *(void **)thisP->thread = lbl_1_data_48 + 0x18;
        fn_1_32588(&thisP->timer, -1);
        fn_1_24914((M782REG *)&thisP->events, -1);
        fn_1_30058(thisP->thread, 0);
        fn_1_279CC(&thisP->shell, 0);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Game vtable 0xC: create the stage objects, then one player object per slot. The first slot of group 0 is the
   lone player (team 0); the others form team 1 in slot order (a fourth team member becomes team 0 too). */
void fn_1_1EF0(M725GAME *thisP, OMOBJMAN *objMan)
{
    void *stage;
    void *obj1;
    void *obj2;
    void *obj3;
    void *obj4;
    void *p1;
    void *p2;
    void *p3;
    s32 grp;
    s32 teamIdx;
    u8 found;
    s32 i;

    fn_1_2A084();
    fn_1_2B13C(OSGetTick());
    stage = fn_1_1B910(0x50);
    if (stage != 0) {
        stage = fn_1_73A0(stage);
    }
    obj1 = fn_1_1B910(0x78);
    if (obj1 != 0) {
        obj1 = fn_1_29C0(obj1);
    }
    obj2 = fn_1_1B910(0x6C);
    if (obj2 != 0) {
        obj2 = fn_1_7B1C(obj2);
    }
    obj3 = fn_1_1B910(0x14);
    if (obj3 != 0) {
        obj3 = fn_1_2580(obj3);
    }
    obj4 = fn_1_1B910(0x1C);
    if (obj4 != 0) {
        obj4 = fn_1_3934(obj4);
    }
    teamIdx = 0;
    found = 0;
    for (i = 0; i < 4; i++) {
        grp = GwPlayerConf[i].grp;
        if (grp == 0 && found == 0) {
            p1 = fn_1_1B910(0xE0);
            if (p1 != 0) {
                p1 = fn_1_9B04(p1, i, 0, 0);
            }
            found = 1;
        } else {
            if (teamIdx == 3) {
                p2 = fn_1_1B910(0xE0);
                if (p2 != 0) {
                    p2 = fn_1_9B04(p2, i, 0, 0);
                }
                (void)0; // MATCH HACK
            } else {
                p3 = fn_1_1B910(0xE0);
                if (p3 != 0) {
                    p3 = fn_1_9B04(p3, i, 1, teamIdx);
                }
            }
            teamIdx++;
        }
    }
    CharEffectLayerSet(3);
}

#pragma dont_inline on
/* fn_1_20B0 <- m716DLL:fn_1_1DDC (100%) */
/* Game update (vtable data_120 +0x10): runs the script thread, the event hub and the engine objects. */
void fn_1_20B0(GAMEOBJ *thisP)
{
    fn_1_30104((struct CThread_s *)&thisP->thrVtbl, 0);
    fn_1_27750();
    fn_1_A39C();
    fn_1_24DC8();
}

/* Game thread body. Phases are broadcast to the listener objects with fn_1_2762C and the thread waits until
   every object has finished the phase: 0 intro, 1 start message, 2 play (a 30 s countdown that is only switched on after 270 s, so a round lasts
   at most 5 minutes), 3/4 end. */
void fn_1_20EC(M725GAME *thisP)
{
    s32 bgm;
    u8 timerOn;
    s32 wait;

    fn_1_178EC(1, 0x30, 0x50, 1.2f);
    fn_1_178BC(0x68, 0x7F, 5400.0f, 3400.0f);
    fn_1_2762C(0);
    fn_1_28264();
    while (fn_1_276C4() == 0) {
        fn_1_30188(thisP->thread, 0);
    }
    bgm = HuAudBGMPlay(0x3D);
    fn_1_2762C(1);
    fn_1_27EC8();
    while (fn_1_27F88() == 0) {
        fn_1_30188(thisP->thread, 0);
    }
    fn_1_2762C(2);
    fn_1_325DC(&thisP->timer, fn_1_23F8(30), 0, 0);
    fn_1_32654(&thisP->timer, 524.0f, 62.0f);
    fn_1_2F0DC();
    timerOn = 0;
    wait = fn_1_23F8(270);
    while (fn_1_2378(thisP) == 0) {
        if (timerOn == 0 && --wait < 0) {
            timerOn = 1;
            fn_1_32784(&thisP->timer, 1);
        }
        fn_1_30188(thisP->thread, 0);
    }
    if (timerOn != 0) {
        fn_1_32838(&thisP->timer);
    }
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_2290(thisP);
    fn_1_282BC();
    while (1) {
        fn_1_30188(thisP->thread, -1);
    }
}

/* End sequence: finish message, fade out, result scene (fn_1_A448/fn_1_A608), fade in, jingle (0x6A when
   fn_1_A7C4 reports a draw, else 0x68), result display, then wait for it. */
void fn_1_2290(M725GAME *thisP)
{
    u8 *t1;
    u8 *t2;
    u8 draw;
    s32 jingle;

    fn_1_2762C(3);
    fn_1_27F28();
    while (fn_1_27F88() == 0) {
        fn_1_30188(thisP->thread, 0);
    }
    t1 = (u8 *)thisP;
    if (t1 != 0) {
        t1 += 0x30;
    }
    fn_1_282E4(t1);
    fn_1_A448();
    fn_1_A608();
    fn_1_2762C(4);
    t2 = (u8 *)thisP;
    if (t2 != 0) {
        t2 += 0x30;
    }
    fn_1_28344(t2);
    draw = fn_1_A7C4();
    if (draw != 0) {
        jingle = 0x6A;
    } else {
        jingle = 0x68;
    }
    HuAudJinglePlay(jingle);
    fn_1_28004();
    while (fn_1_27F88() == 0) {
        fn_1_30188(thisP->thread, 0);
    }
}

/* The play phase ends when the timer runs out or fn_1_A56C reports the round is decided. */
u8 fn_1_2378(M725GAME *volatile thisP)
{
    u8 done = 1;

    if (fn_1_328D0(&thisP->timer) == 0 && fn_1_A56C() == 0) {
        done = 0;
    }
    return done;
}

#pragma dont_inline reset
/* Game vtable 0x14 (exit): release the round data, then delete every listener object. */
void fn_1_23D4(M725GAME *thisP)
{
    fn_1_984C();
    fn_1_277C0();
}

#pragma dont_inline on
/* fn_1_23F8 <- m784DLL:SecToFrames (100%) */
s32 fn_1_23F8(s32 sec)
{
    return sec * 60;
}

/* Static initializer: timing constants. */
void fn_1_2400(void)
{
    lbl_1_bss_38 = 120;
    lbl_1_bss_3C = (s32)fn_1_247C(3.5);
    lbl_1_bss_40 = (s32)fn_1_247C(3.5);
}

/* fn_1_247C <- m784DLL:SecToFramesF (100%) */
f64 fn_1_247C(f64 sec)
{
    return 60.0 * sec;
}

#pragma dont_inline reset
/* fn_1_2490 <- m784DLL:fn_1_6018 (100%) */
asm void fn_1_2490(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_20EC
}

/* fn_1_2498 <- m784DLL:fn_1_6018 (100%) */
asm void fn_1_2498(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_1E58
}

void ObjectSetup(void)
{
    M725GAME *game = fn_1_1B910(sizeof(M725GAME));
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_1DE4(game);
    }
    shell = &game->shell;
    fn_1_27AD4(shell, 1, 0x2000);
}

/* fn_1_2500 <- m784DLL:fn_1_6FA8 (100%) */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_2500(void)
{
    lbl_1_bss_60 = fn_1_23F8(2);
    lbl_1_bss_64 = (s32)fn_1_247C(3.5);
    lbl_1_bss_68 = (s32)fn_1_247C(3.5);
}

/* Stage constructor: listener base, singleton pointer lbl_1_bss_44, the two shot model records. */
M725STAGE *fn_1_2580(M725STAGE *thisP)
{
    M725LISTENER *base = &thisP->base;
    M725LISTENER *b2 = base;
    u8 *self;

    fn_1_26C50((M782LNODE *)b2);
    base->vtbl = lbl_1_data_8C;
    base->phase = 0;
    fn_1_26D14((M782LNODE *)base, (M782LNODE *)lbl_1_bss_1FC);
    self = (u8 *)&thisP->shotModel;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_44 = self;
    thisP->base.vtbl = lbl_1_data_78;
    fn_1_2859C(&thisP->shotModel, 0x670014);
    fn_1_2859C(&thisP->shot2Model, 0x670015);
    fn_1_28A48(&thisP->shotModel, 1);
    fn_1_28A48(&thisP->shot2Model, 1);
    return thisP;
}

M725STAGE *fn_1_2658(M725STAGE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_78;
        fn_1_270();
        fn_1_ACC();
        if (&thisP->shot2Model != 0) {
            if (&thisP->shot2Model != 0) {
                fn_1_28A00(&thisP->shot2Model, -1);
            }
        }
        if (&thisP->shotModel != 0) {
            if (&thisP->shotModel != 0) {
                fn_1_28A00(&thisP->shotModel, -1);
            }
        }
        if (&thisP->shotModel != 0) {
            lbl_1_bss_44 = 0;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_8C;
            if (thisP != 0) {
                fn_1_26C5C(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Listener update (vtable +0x10): moves both shot lists. */
void fn_1_2744(M725STAGE *thisP)
{
    fn_1_364();
    fn_1_BC0();
}

/* Launches a shot from the stage's shot model. */
void fn_1_2768(M725STAGE *volatile stage, Vec *volatile pos, f32 volatile rotY)
{
    M725SHOT *shot = fn_1_1B910(sizeof(M725SHOT));

    if (shot != 0) {
        shot = fn_1_0(shot, &stage->shotModel, pos, rotY);
    }
}

void fn_1_27C8(M725STAGE *volatile stage, Vec *volatile pos, f32 volatile rotY, s32 volatile target)
{
    M725SHOT2 *shot = fn_1_1B910(sizeof(M725SHOT2));

    if (shot != 0) {
        shot = fn_1_8B0(shot, &stage->shot2Model, pos, rotY, target);
    }
}

/* Listener phase handler (vtable +0xC): finishes the phase at once; phase 3 (end) stops every shot. */
void fn_1_2830(M725STAGE *thisP, s32 phase)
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
            fn_1_7E4();
            fn_1_1050();
            break;
        case 4:
            break;
    }
}

/* fn_1_289C <- m784DLL:fn_1_BBB0 (100%) */
/* Singleton base dtor: clears lbl_1_bss_44. */
void *fn_1_289C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_44 = NULL;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_28F8 <- m783DLL:fn_1_1E0F4 (100%) */

void *fn_1_28F8(void *obj, s16 del)
{
#define thisP ((M783OBJ *)obj)
    if (thisP != 0) {
        thisP->vtbl = (void **)lbl_1_data_8C;
        if (thisP != 0) {
            fn_1_26C5C((LNODE *)(LNODE_783 *)thisP, 0);
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}
#undef thisP

#pragma dont_inline off
/* fn_1_2964 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_2964(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
/* fn_1_29BC <- m784DLL:ThreadBaseNop (100%) */
void fn_1_29BC(void)
{
}

/* Camera ctor: registers the listener, sets up camera 1 and the shadow caster. */
M725CAMERA *fn_1_29C0(M725CAMERA *thisP)
{
    M725LISTENER *base = &thisP->base;
    M725LISTENER *b2 = base;
    u8 *self;
    void *shadow;

    fn_1_26C50((M782LNODE *)b2);
    base->vtbl = lbl_1_data_8C;
    base->phase = 0;
    fn_1_26D14((M782LNODE *)base, (M782LNODE *)lbl_1_bss_1FC);
    self = (u8 *)&thisP->look;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_50 = (M725CAMERA *)self;
    thisP->base.vtbl = lbl_1_data_E8;
    thisP->time = 0;
    thisP->state = lbl_1_data_A0;
    thisP->unk44 = 0;
    thisP->camModel = -1;
    fn_1_1EF80(&thisP->shadowLook);
    Hu3DCameraCreate(1);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_1E2F8(&thisP->shadowLook.look, (M784POSE *)&lbl_1_rodata_B0);
    shadow = fn_1_1B910(0x1C4);
    if (shadow != 0) {
        shadow = fn_1_2C0BC(shadow, 1, (Vec *)&lbl_1_rodata_CC, 5.0f);
    }
    thisP->shadow = shadow;
    Hu3DShadowTPLvlSet(0.2f);
    return thisP;
}

#pragma cplusplus on
M725CAMERA *fn_1_2B04(M725CAMERA *self, s16 del)
{
    if (self != 0) {
        M725LISTENER *shadow;

        self->base.vtbl = lbl_1_data_E8;
        shadow = self->shadow;
        if (shadow != 0) {
            shadow = M725_VDTOR(shadow, 1);
        }
        if (&self->look != 0) {
            lbl_1_bss_50 = 0;
        }
        if (self != 0) {
            self->base.vtbl = lbl_1_data_8C;
            if (self != 0) {
                fn_1_26C5C(&self->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_1BA10(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Intro state: when the camera motion ends, keeps its final view and goes idle (phase 0 done). */
void fn_1_2BD0(M725CAMERA *thisP)
{
    if (Hu3DMotionEndCheck(thisP->camModel)) {
        fn_1_3424(thisP);
        fn_1_1C5B0((M784CAMENT *)&thisP->look, 1);
        thisP->look.up.x = 0.0f;
        thisP->look.up.y = 1.0f;
        thisP->look.up.z = 0.0f;
        M784_SET_CB(thisP->state, lbl_1_data_AC);
        thisP->base.phase &= ~1;
    }
}

static inline void M725_IntVecClear(M781INTVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}

/* Empty vector (the original constructor goes through a base-class constructor). */
static inline void M725_IntVecInit(M781INTVEC *v)
{
    M781INTVEC *self = v;

    M725_IntVecClear(self);
}

static inline s32 *M725_IntVecEnd(M781INTVEC *v)
{
    return v->data + v->count;
}

/* push_back */
static inline void M725_IntVecPush(M781INTVEC *v, s32 *val)
{
    fn_1_353C(v, M725_IntVecEnd(v), 1, val);
}

/* Frees the storage. */
static inline void M725_IntVecFree(M781INTVEC *v)
{
    if (v->data != 0) {
        s32 *data = v->data;

        fn_1_1BA10(data);
    }
}

/* Sets a focus point's position. */
static inline void M725_FocusSetPos(M725FOCUS *focus, Vec *pos)
{
    M725FOCUS *self = focus;

    M725_VecSet(&self->pos, pos);
}

static inline void M725_FocusSetRadius(M725FOCUS *focus, f32 radius)
{
    focus->radius = radius;
}

#pragma dont_inline off
/* Unused variant of the camera update: refits the shadow to the four corner focus points. */
void fn_1_2C90(M725CAMERA *thisP)
{
    M741VPORT vp;
    M781INTVEC list;
    M725FOCUS *f;
    s32 i;

    fn_1_1D598(&vp);
    fn_1_1D6A4((M784VPORT *)&vp, 1);
    M725_IntVecInit(&list);
    {
        struct { Vec v[4]; } pts = { { { 1500.0f, 0.0f, 0.0f }, { -1500.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1500.0f }, { 0.0f, 0.0f, 1500.0f } } };

        for (i = 0; i < 4; i++) {
            f = &lbl_1_bss_70[i];
            M725_FocusSetPos(f, &pts.v[i]);
            M725_FocusSetRadius(f, 300.0f);
            M725_IntVecPush(&list, (s32 *)&f);
        }
    }
    fn_1_2C580(thisP->shadow, &list, 1);
    M725_IntVecFree(&list);
}
#pragma dont_inline reset

/* fn_1_2E28 <- m781DLL:fn_1_C28 (100%) */
M781INTVEC *fn_1_2E28(M781INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1BA10(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_2EBC <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_2EBC(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1BA10(d);
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_2F48 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_2F48(void)
{
}

/* fn_1_2F4C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_2F4C(void)
{
}

/* Pan state: moves the camera 10% of the way to the overview each frame. */
void fn_1_2F50(M725CAMERA *thisP)
{
    static const Vec pos = { 0.0f, 600.0f, 1700.0f };
    static const Vec target = { 0.0f, 300.0f, 0.0f };
    M784POSE from;
    M784POSE to;
    M784LOOK goal;

    goal.pos.x = pos.x;
    goal.pos.y = pos.y;
    goal.pos.z = pos.z;
    goal.target.x = target.x;
    goal.target.y = target.y;
    goal.target.z = target.z;
    goal.up.x = 0.0f;
    goal.up.y = 1.0f;
    goal.up.z = 0.0f;
    fn_1_1E398(&thisP->look, &from);
    fn_1_1E398(&goal, &to);
    fn_1_1E3FC(&thisP->look, &from, &to, 0.1f);
    fn_1_1C570((M784CAMENT *)&thisP->look, 1);
}

/* fn_1_3048 <- m784DLL:fn_1_AD80 (100%) */
void fn_1_3048(M784CTRL *thisP)
{
    M784_SET_CB(*(M784DELEGATE *)&thisP->level, lbl_1_data_B8);
}

/* Phase handler: 0 plays the intro camera motion, 2 holds, 4 pans to the overview. */
void fn_1_308C(M725CAMERA *thisP, s32 phase)
{
    switch (phase) {
        case 0:
            fn_1_33B0(thisP);
            M784_SET_CB(thisP->state, lbl_1_data_C4);
            break;
        case 1:
            thisP->base.phase &= ~(1L << phase);
            break;
        case 2:
            M784_SET_CB(thisP->state, lbl_1_data_D0);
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

/* Per frame: refits the shadow to the four corner focus points, runs the state, updates the shadow view. */
#pragma cplusplus on
#pragma dont_inline off
void fn_1_31FC(M725CAMERA *cam)
{
    fn_1_2C90(cam);
    if (fn_1_1B7C8(&cam->state)) {
        (((M725Cls *)cam)->*(*(M725PMF *)&cam->state))();
    }
    fn_1_1EFE4(&cam->shadowLook, 0, 1);
}
#pragma dont_inline reset
#pragma cplusplus reset

/* Starts the intro camera motion on camera 1. */
void fn_1_33B0(M725CAMERA *thisP)
{
    s16 mot;

    mot = Hu3DMotionCreate(HuDataSelHeapReadNum(0x670003, 0x10000000, 2));

    thisP->camModel = Hu3DModelCameraCreate(mot, 1);
    Hu3DModelLayerSet(thisP->camModel, 0);
    Hu3DCameraMotionStart(thisP->camModel, 1);
}

void fn_1_3424(M725CAMERA *thisP)
{
    Hu3DModelKill(thisP->camModel);
    thisP->camModel = -1;
}

/* fn_1_345C <- m784DLL:fn_1_BBB0 (100%) */
/* Camera singleton base dtor: clears lbl_1_bss_50. */
void *fn_1_345C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_50 = NULL;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_34B8 <- m784DLL:fn_1_4B10 (100%) */
M784INTVEC *fn_1_34B8(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1BA10(d);
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_353C <- m781DLL:VecInsert (68%) */
/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void fn_1_353C(M781INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    ap = fn_1_1B910(cap * 4);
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
        fn_1_1BA10(old);
    }
    vec->count = newCount;
    {
        M781INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

/* Static initializer: constructs the four camera focus entries. */
void fn_1_38F4(void)
{
    __construct_array(lbl_1_bss_70, fn_1_3930, NULL, 0x10, 4);
}

/* fn_1_3930 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_3930(void)
{
}

/* Effect resources ctor: registers the listener, publishes the singleton and loads the particle textures. */
M725FXRES *fn_1_3934(M725FXRES *thisP)
{
    s32 i;
    M725LISTENER *base = &thisP->base;
    M725LISTENER *b2 = base;
    u8 *self;

    fn_1_26C50((M782LNODE *)b2);
    base->vtbl = lbl_1_data_8C;
    base->phase = 0;
    fn_1_26D14((M782LNODE *)base, (M782LNODE *)lbl_1_bss_1FC);
    self = (u8 *)thisP->anim;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_30 = (M725FXRES *)self;
    thisP->base.vtbl = lbl_1_data_144;
    for (i = 0; i < 3; i++) {
        thisP->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_138[i], 0x10000000, 2));
        HuSprAnimLock(thisP->anim[i]);
    }
    return thisP;
}

M725FXRES *fn_1_3A18(M725FXRES *thisP, s16 del)
{
    s32 i;

    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_144;
        fn_1_3D10();
        fn_1_5020();
        fn_1_5704();
        fn_1_5D38();
        fn_1_6498();
        fn_1_4318();
        fn_1_4910();
        for (i = 0; i < 3; i++) {
            HuSprAnimKill(thisP->anim[i]);
        }
        if (thisP->anim != 0) {
            lbl_1_bss_30 = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_8C;
            if (thisP != 0) {
                fn_1_26C5C(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
ANIMDATA *fn_1_3AFC(s32 idx)
{
    M725FXRES *tmp = lbl_1_bss_30;
    M725FXRES *res = tmp;

    return res->anim[idx];
}

/* Listener: marks the phase as finished. */
void fn_1_3B34(M725LISTENER *thisP, s32 phase)
{
    thisP->phase &= ~(1L << phase);
}

/* Per frame: updates every effect list (deleting finished effects). */
void fn_1_3B4C(M725FXRES *thisP)
{
    fn_1_3DE0();
    fn_1_50F0();
    fn_1_57D4();
    fn_1_5E08();
    fn_1_6568();
    fn_1_43E8();
    fn_1_49E0();
}

/* Spawns a burst particle effect at pos. */
M725FX *fn_1_3B84(M725FX *thisP, Vec *volatile pos)
{
    ANIMDATA *anim2;
    LNODE *node = &thisP->node;
    M725FXRES *tmp;
    M725FXRES *res;
    ANIMDATA *anim;

    fn_1_26C50((M782LNODE *)node);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_BC);
    tmp = lbl_1_bss_30;
    res = tmp;
    anim = res->anim[2];
    anim2 = anim;
    thisP->model = Hu3DParticleCreate(anim2, 30);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 3);
    Hu3DParticleHookSet(thisP->model, fn_1_3E94);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

/* fn_1_3C50 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_3C50(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

M725FX *fn_1_3CA8(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        fn_1_3C50(thisP, 0);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Deletes every burst effect, last first. */
void fn_1_3D10(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_BC)) {
        LNODE *tmp = lbl_1_bss_BC.prev;
        LNODE *tmp2 = tmp;
        M725FX *fx = (M725FX *)tmp2;

        fn_1_3CA8(fx, 1);
    }
}

void fn_1_3DE0(void)
{
    fn_1_6A98(&lbl_1_bss_BC, fn_1_3E10);
}

/* Deletes the effect once its particle hook has flagged it finished. */
void fn_1_3E10(M725FX *thisP)
{
    HU3D_PARTICLE *part = Hu3DData[thisP->model].hookData;

    if (part->dataCnt < 0) {
        fn_1_3CA8(thisP, 1);
    }
}

/* Burst: random velocities up to 1000 units per second, random color, fades out over time. */
void fn_1_3E94(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    u8 *c;
    HU3D_PARTICLE_DATA *end = &part->data[part->maxCnt];

    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            if (lbl_1_bss_C8 == 0) {
                lbl_1_bss_C4 = 1000.0f / fn_1_111C(1.0f);
                lbl_1_bss_C8 = 1;
            }
            p->vel.x = lbl_1_bss_C4 * fn_1_2B250(-1.0f, 1.0f);
            p->vel.y = lbl_1_bss_C4 * fn_1_2B250(-1.0f, 1.0f);
            p->vel.z = lbl_1_bss_C4 * fn_1_2B250(-1.0f, 1.0f);
            p->pos.x = p->pos.y = p->pos.z = 0.0f;
            c = (u8 *)&lbl_1_rodata_148[fn_1_2B16C() & 7];
            p->color.r = c[0];
            p->color.g = c[1];
            p->color.b = c[2];
            p->color.a = c[3];
            p->zRot = M725_DEG2RAD(360.0f * fn_1_2B1F0());
            p->scale = 20.0f + 100.0f * fn_1_2B1F0();
        }
    }
    for (q = part->data; q != end; q++) {
        s32 a;

        PSVECAdd(&q->vel, &q->pos, &q->pos);
        a = q->color.a;
        a -= part->emitCnt;
        if (a < 0) {
            a = 0;
            q->scale = 0.0f;
            part->dataCnt = -1;
        }
        q->color.a = a;
        q->zRot = M725_DEG2RAD(5.0 + M725_RAD2DEG(q->zRot));
    }
    part->emitCnt++;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Spawns a spark particle effect at pos. */
M725FX *fn_1_4160(M725FX *thisP, Vec *volatile pos)
{
    ANIMDATA *anim2;
    LNODE *node = &thisP->node;
    M725FXRES *tmp;
    M725FXRES *res;
    ANIMDATA *anim;

    fn_1_26C50((M782LNODE *)node);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_D8);
    tmp = lbl_1_bss_30;
    res = tmp;
    anim = res->anim[1];
    anim2 = anim;
    thisP->model = Hu3DParticleCreate(anim2, 10);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 3);
    Hu3DParticleScaleSet(thisP->model, 20.0f + 30.0f * fn_1_2B1F0());
    Hu3DParticleHookSet(thisP->model, fn_1_449C);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

/* fn_1_4258 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_4258(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

M725FX *fn_1_42B0(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        fn_1_4258(thisP, 0);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Deletes every spark effect, last first. */
void fn_1_4318(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_D8)) {
        LNODE *tmp = lbl_1_bss_D8.prev;
        LNODE *tmp2 = tmp;
        M725FX *fx = (M725FX *)tmp2;

        fn_1_42B0(fx, 1);
    }
}

void fn_1_43E8(void)
{
    fn_1_6AF8(&lbl_1_bss_D8, fn_1_4418);
}

/* Deletes the effect once its particle hook has flagged it finished. */
void fn_1_4418(M725FX *thisP)
{
    HU3D_PARTICLE *part = Hu3DData[thisP->model].hookData;

    if (part->dataCnt < 0) {
        fn_1_42B0(thisP, 1);
    }
}

/* Spark: 300 units per second in a random direction, random yellow tone, fades out over time. */
void fn_1_449C(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    u8 *c;
    HU3D_PARTICLE_DATA *end = &part->data[part->maxCnt];
    Vec v;
    Mtx rot;
    Mtx rotY;

    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            if (lbl_1_bss_E0 == 0) {
                lbl_1_data_138.z = 300.0 / fn_1_247C(1.0);
                lbl_1_bss_E0 = 1;
            }
            PSMTXRotRad(rot, 'X', 0.017453292f * (180.0f * fn_1_2B1F0() - 90.0f));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_2B1F0() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &lbl_1_data_138, &v);
            p->vel.x = v.x;
            p->vel.y = v.y;
            p->vel.z = v.z;
            p->pos.x = p->pos.y = p->pos.z = 0.0f;
            c = (u8 *)&lbl_1_rodata_1A4[fn_1_2B16C() & 7];
            p->color.r = c[0];
            p->color.g = c[1];
            p->color.b = c[2];
            p->color.a = c[3];
            p->zRot = M725_DEG2RAD(360.0f * fn_1_2B1F0());
        }
    }
    for (q = part->data; q != end; q++) {
        s32 a;

        PSVECAdd(&q->vel, &q->pos, &q->pos);
        a = q->color.a;
        a -= part->emitCnt;
        if (a < 0) {
            a = 0;
            q->scale = 0.0f;
            part->dataCnt = -1;
        }
        q->color.a = a;
        q->zRot = M725_DEG2RAD(5.0 + M725_RAD2DEG(q->zRot));
    }
    part->emitCnt++;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Spawns a flash particle effect at pos. */
M725FX *fn_1_4770(M725FX *thisP, Vec *volatile pos)
{
    ANIMDATA *anim2;
    LNODE *node = &thisP->node;
    M725FXRES *tmp;
    M725FXRES *res;
    ANIMDATA *anim;

    fn_1_26C50((M782LNODE *)node);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_F0);
    tmp = lbl_1_bss_30;
    res = tmp;
    anim = res->anim[1];
    anim2 = anim;
    thisP->model = Hu3DParticleCreate(anim2, 30);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 3);
    Hu3DParticleScaleSet(thisP->model, 150.0f);
    Hu3DParticleHookSet(thisP->model, fn_1_4A94);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

/* fn_1_4850 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_4850(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

M725FX *fn_1_48A8(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        fn_1_4850(thisP, 0);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Deletes every flash effect, last first. */
void fn_1_4910(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_F0)) {
        LNODE *tmp = lbl_1_bss_F0.prev;
        LNODE *tmp2 = tmp;
        M725FX *fx = (M725FX *)tmp2;

        fn_1_48A8(fx, 1);
    }
}

void fn_1_49E0(void)
{
    fn_1_6B58(&lbl_1_bss_F0, fn_1_4A10);
}

/* Deletes the effect once its particle hook has flagged it finished. */
void fn_1_4A10(M725FX *thisP)
{
    HU3D_PARTICLE *part = Hu3DData[thisP->model].hookData;

    if (part->dataCnt < 0) {
        fn_1_48A8(thisP, 1);
    }
}

/* Flash: 300-700 units per second in a random direction, orange tones, shrinks 700 units per second. */
void fn_1_4A94(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    u8 *c;
    HU3D_PARTICLE_DATA *end = &part->data[part->maxCnt];
    Vec dir;
    Vec v;
    Mtx rot;
    Mtx rotY;

    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            dir.x = dir.y = 0.0f;
            dir.z = (400.0 * fn_1_2B1F0() + 300.0) / fn_1_111C(1.0f);
            PSMTXRotRad(rot, 'X', 0.017453292f * (180.0f * fn_1_2B1F0() - 90.0f));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_2B1F0() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &dir, &v);
            p->vel.x = v.x;
            p->vel.y = v.y;
            p->vel.z = v.z;
            p->pos.x = p->pos.y = p->pos.z = 0.0f;
            p->scale = 300.0f;
            c = (u8 *)&lbl_1_rodata_1E8[fn_1_2B16C() & 7];
            p->color.r = c[0];
            p->color.g = c[1];
            p->color.b = c[2];
            p->color.a = c[3];
            p->zRot = M725_DEG2RAD(360.0f * fn_1_2B1F0());
        }
    }
    for (q = part->data; q != end; q++) {
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        if ((q->scale -= 700.0 / fn_1_111C(1.0f)) < 0.0f) {
            q->scale = 0.0f;
            part->dataCnt = -1;
        }
        q->zRot = M725_DEG2RAD(5.0 + M725_RAD2DEG(q->zRot));
    }
    part->emitCnt++;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Spawns a flame particle effect at pos. */
M725FX *fn_1_4DA8(M725FX *thisP, Vec *pos)
{
    ANIMDATA *anim2;
    LNODE *node = &thisP->node;
    M725FXRES *tmp;
    M725FXRES *res;
    ANIMDATA *anim;
    Vec p;

    fn_1_26C50((M782LNODE *)node);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_104);
    tmp = lbl_1_bss_30;
    res = tmp;
    anim = res->anim[1];
    anim2 = anim;
    thisP->model = Hu3DParticleCreate(anim2, 1);
    p = *pos;
    p.x += 25.0f * fn_1_2B250(-1.0f, 1.0f);
    p.y += 25.0f * fn_1_2B250(-1.0f, 1.0f);
    p.z += 25.0f * fn_1_2B250(-1.0f, 1.0f);
    Hu3DModelPosSetV(thisP->model, &p);
    Hu3DModelLayerSet(thisP->model, 3);
    Hu3DParticleScaleSet(thisP->model, 100.0f + 50.0f * fn_1_2B1F0());
    Hu3DParticleHookSet(thisP->model, fn_1_51A4);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

/* fn_1_4F60 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_4F60(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

M725FX *fn_1_4FB8(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        fn_1_4F60(thisP, 0);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Deletes every flame effect, last first. */
void fn_1_5020(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_104)) {
        LNODE *tmp = lbl_1_bss_104.prev;
        LNODE *tmp2 = tmp;
        M725FX *fx = (M725FX *)tmp2;

        fn_1_4FB8(fx, 1);
    }
}

void fn_1_50F0(void)
{
    fn_1_6BB8(&lbl_1_bss_104, fn_1_5120);
}

/* Deletes the effect once its particle hook has flagged it finished. */
void fn_1_5120(M725FX *thisP)
{
    HU3D_PARTICLE *part = Hu3DData[thisP->model].hookData;

    if (part->dataCnt < 0) {
        fn_1_4FB8(thisP, 1);
    }
}

/* Flame: fixed offset 20 units in a random direction, red turning yellow then white, shrinks 5 per frame. */
void fn_1_51A4(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    static const Vec dir = { 0.0f, 0.0f, 20.0f };
    static u8 color[4] = { 255, 0, 0, 192 }; // MATCH HACK
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    HU3D_PARTICLE_DATA *end = &part->data[part->maxCnt];
    s32 g;
    s32 b;
    Vec v;
    Mtx rot;
    Mtx rotY;

    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            PSMTXRotRad(rot, 'X', 0.017453292f * (180.0f * fn_1_2B1F0() - 90.0f));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_2B1F0() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &dir, &v);
            p->vel.x = 0.0f;
            p->vel.y = 0.0f;
            p->vel.z = 0.0f;
            p->pos.x = v.x;
            p->pos.y = v.y;
            p->pos.z = v.z;
            p->color.r = color[0];
            p->color.g = color[1];
            p->color.b = color[2];
            p->color.a = color[3];
            p->zRot = M725_DEG2RAD(360.0f * fn_1_2B1F0());
        }
    }
    for (q = part->data; q != end; q++) {
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        g = q->color.g;
        g += 0x40;
        if (g > 255) {
            g = 255;
        }
        q->color.g = g;
        if (g == 255) {
            b = q->color.b;
            b += 0x40;
            if (b > 255) {
                b = 255;
            }
            q->color.b = b;
        }
        q->zRot = M725_DEG2RAD(5.0 + M725_RAD2DEG(q->zRot));
        if ((q->scale -= 5.0f) < 0.0f) {
            q->scale = 0.0f;
            part->dataCnt = -1;
        }
    }
    part->emitCnt++;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Spawns a trail particle effect at pos. */
M725FX *fn_1_548C(M725FX *thisP, Vec *pos)
{
    ANIMDATA *anim2;
    LNODE *node = &thisP->node;
    M725FXRES *tmp;
    M725FXRES *res;
    ANIMDATA *anim;
    Vec p;

    fn_1_26C50((M782LNODE *)node);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_118);
    tmp = lbl_1_bss_30;
    res = tmp;
    anim = res->anim[1];
    anim2 = anim;
    thisP->model = Hu3DParticleCreate(anim2, 1);
    p = *pos;
    p.x += 40.0f * fn_1_2B250(-1.0f, 1.0f);
    p.y += 40.0f * fn_1_2B250(-1.0f, 1.0f);
    p.z += 40.0f * fn_1_2B250(-1.0f, 1.0f);
    Hu3DModelPosSetV(thisP->model, &p);
    Hu3DModelLayerSet(thisP->model, 3);
    Hu3DParticleScaleSet(thisP->model, 60.0f + 150.0f * fn_1_2B1F0());
    Hu3DParticleHookSet(thisP->model, fn_1_5888);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

/* fn_1_5644 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_5644(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

M725FX *fn_1_569C(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        fn_1_5644(thisP, 0);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Deletes every trail effect, last first. */
void fn_1_5704(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_118)) {
        LNODE *tmp = lbl_1_bss_118.prev;
        LNODE *tmp2 = tmp;
        M725FX *fx = (M725FX *)tmp2;

        fn_1_569C(fx, 1);
    }
}

void fn_1_57D4(void)
{
    fn_1_6C18(&lbl_1_bss_118, fn_1_5804);
}

/* Deletes the effect once its particle hook has flagged it finished. */
void fn_1_5804(M725FX *thisP)
{
    HU3D_PARTICLE *part = Hu3DData[thisP->model].hookData;

    if (part->dataCnt < 0) {
        fn_1_569C(thisP, 1);
    }
}

/* Trail: like the flame but brightens more slowly. */
void fn_1_5888(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    static const Vec dir = { 0.0f, 0.0f, 20.0f };
    static u8 color[4] = { 255, 0, 0, 192 }; // MATCH HACK
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    HU3D_PARTICLE_DATA *end;
    s32 g;
    s32 b;
    Vec v;
    Mtx rot;
    Mtx rotY;

    end = &part->data[part->maxCnt];
    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            PSMTXRotRad(rot, 'X', 0.017453292f * (180.0f * fn_1_2B1F0() - 90.0f));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_2B1F0() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &dir, &v);
            p->vel.x = 0.0f;
            p->vel.y = 0.0f;
            p->vel.z = 0.0f;
            p->pos.x = v.x;
            p->pos.y = v.y;
            p->pos.z = v.z;
            p->color.r = color[0];
            p->color.g = color[1];
            p->color.b = color[2];
            p->color.a = color[3];
            p->zRot = M725_DEG2RAD(360.0f * fn_1_2B1F0());
        }
    }
    for (q = part->data; q != end; q++) {
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        g = q->color.g;
        g += 0x20;
        if (g > 255) {
            g = 255;
        }
        q->color.g = g;
        if (g == 255) {
            b = q->color.b;
        b += 0x20;
            if (b > 255) {
                b = 255;
            }
            q->color.b = b;
        }
        q->zRot = M725_DEG2RAD(5.0 + M725_RAD2DEG(q->zRot));
        if ((q->scale -= 5.0f) < 0.0f) {
            q->scale = 0.0f;
            part->dataCnt = -1;
        }
    }
    part->emitCnt++;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Spawns a smoke particle effect at pos. */
M725FX *fn_1_5B80(M725FX *thisP, Vec *volatile pos)
{
    ANIMDATA *anim2;
    LNODE *node = &thisP->node;
    M725FXRES *tmp;
    M725FXRES *res;
    ANIMDATA *anim;

    fn_1_26C50((M782LNODE *)node);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_12C);
    tmp = lbl_1_bss_30;
    res = tmp;
    anim = res->anim[0];
    anim2 = anim;
    thisP->model = Hu3DParticleCreate(anim2, 1);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 3);
    Hu3DParticleScaleSet(thisP->model, 50.0f + 150.0f * fn_1_2B1F0());
    Hu3DParticleHookSet(thisP->model, fn_1_5EBC);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

/* fn_1_5C78 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_5C78(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

M725FX *fn_1_5CD0(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        fn_1_5C78(thisP, 0);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Deletes every smoke effect, last first. */
void fn_1_5D38(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_12C)) {
        LNODE *tmp = lbl_1_bss_12C.prev;
        LNODE *tmp2 = tmp;
        M725FX *fx = (M725FX *)tmp2;

        fn_1_5CD0(fx, 1);
    }
}

void fn_1_5E08(void)
{
    fn_1_6C78(&lbl_1_bss_12C, fn_1_5E38);
}

/* Deletes the effect once its particle hook has flagged it finished. */
void fn_1_5E38(M725FX *thisP)
{
    HU3D_PARTICLE *part = Hu3DData[thisP->model].hookData;

    if (part->dataCnt < 0) {
        fn_1_5CD0(thisP, 1);
    }
}

/* Smoke: random start offset up to 300, random drift up to 1000 units per second, yellow fading to dark, grows. */
void fn_1_5EBC(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    static u8 color[4] = { 255, 255, 0, 192 }; // MATCH HACK
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    HU3D_PARTICLE_DATA *end = &part->data[part->maxCnt];
    s32 r;
    s32 g;
    s32 a;
    Vec dir;
    Vec v;
    Mtx rot;
    Mtx rotY;

    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            dir.x = 0.0f;
            dir.y = 0.0f;
            dir.z = 300.0 * fn_1_2B1F0();
            PSMTXRotRad(rot, 'X', 0.017453292f * (180.0f * fn_1_2B1F0() - 90.0f));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_2B1F0() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &dir, &v);
            p->pos.x = v.x;
            p->pos.y = v.y;
            p->pos.z = v.z;
            dir.x = 0.0f;
            dir.y = 0.0f;
            dir.z = 1000.0 * fn_1_2B1F0() / fn_1_111C(1.0f);
            PSMTXRotRad(rot, 'X', 0.017453292f * (180.0f * fn_1_2B1F0() - 90.0f));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_2B1F0() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &dir, &v);
            p->vel.x = v.x;
            p->vel.y = v.y;
            p->vel.z = v.z;
            p->color.r = color[0];
            p->color.g = color[1];
            p->color.b = color[2];
            p->color.a = color[3];
            p->zRot = M725_DEG2RAD(360.0f * fn_1_2B1F0());
        }
    }
    for (q = part->data; q != end; q++) {
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        r = q->color.r;
        g = q->color.g;
        a = q->color.a;
        g -= 0x20;
        if (g < 0) {
            g = 0;
        }
        if (g == 0) {
            r -= 0x20;
            if (r < 0) {
                r = 0;
            }
        }
        if (r == 0) {
            a -= 0x20;
            if (a < 0) {
                a = 0;
            }
        }
        if (a == 0) {
            q->scale = 0.0f;
            part->dataCnt = -1;
        }
        q->color.r = r;
        q->color.g = g;
        q->color.a = a;
        q->zRot = M725_DEG2RAD(5.0 + M725_RAD2DEG(q->zRot));
        q->scale += 10.0f;
    }
    part->emitCnt++;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Spawns a dust particle effect at pos. */
M725FX *fn_1_62E0(M725FX *thisP, Vec *volatile pos)
{
    ANIMDATA *anim2;
    LNODE *node = &thisP->node;
    M725FXRES *tmp;
    M725FXRES *res;
    ANIMDATA *anim;

    fn_1_26C50((M782LNODE *)node);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_140);
    tmp = lbl_1_bss_30;
    res = tmp;
    anim = res->anim[0];
    anim2 = anim;
    thisP->model = Hu3DParticleCreate(anim2, 1);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 3);
    Hu3DParticleScaleSet(thisP->model, 30.0f + 50.0f * fn_1_2B1F0());
    Hu3DParticleHookSet(thisP->model, fn_1_661C);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->time = 0;
    return thisP;
}

/* fn_1_63D8 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_63D8(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

M725FX *fn_1_6430(M725FX *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        fn_1_63D8(thisP, 0);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Deletes every dust effect, last first. */
void fn_1_6498(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_140)) {
        LNODE *tmp = lbl_1_bss_140.prev;
        LNODE *tmp2 = tmp;
        M725FX *fx = (M725FX *)tmp2;

        fn_1_6430(fx, 1);
    }
}

void fn_1_6568(void)
{
    fn_1_6CD8(&lbl_1_bss_140, fn_1_6598);
}

/* Deletes the effect once its particle hook has flagged it finished. */
void fn_1_6598(M725FX *thisP)
{
    HU3D_PARTICLE *part = Hu3DData[thisP->model].hookData;

    if (part->dataCnt < 0) {
        fn_1_6430(thisP, 1);
    }
}

/* Dust: rises from a ring of radius 100, darkens to grey and fades out while growing. */
void fn_1_661C(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    static const Vec dir = { 0.0f, 0.0f, 100.0f };
    static u8 color[4] = { 0, 0, 0, 128 }; // MATCH HACK
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    HU3D_PARTICLE_DATA *end = &part->data[part->maxCnt];
    s32 c;
    s32 a;
    Vec v;
    Mtx rot;
    Mtx rotY;

    if (part->count == 0) {
        for (p = part->data; p != end; p++) {
            PSMTXRotRad(rot, 'X', 0.017453292f * (180.0f * fn_1_2B1F0() - 90.0f));
            PSMTXRotRad(rotY, 'Y', 0.017453292f * (360.0f * fn_1_2B1F0() - 180.0f));
            PSMTXConcat(rotY, rot, rot);
            PSMTXMultVec(rot, &dir, &v);
            v.y = 100.0f + v.y / 2.0f;
            p->pos.x = v.x;
            p->pos.y = v.y;
            p->pos.z = v.z;
            p->vel.x = 100.0f * (fn_1_2B1F0() - 0.5f) / fn_1_247C(1.0);
            p->vel.z = 100.0f * (fn_1_2B1F0() - 0.5f) / fn_1_247C(1.0);
            p->vel.y = 100.0f * (0.5f + 1.5f * fn_1_2B1F0()) / fn_1_247C(1.0);
            p->color.r = color[0];
            p->color.g = color[1];
            p->color.b = color[2];
            p->color.a = color[3];
            p->zRot = M725_DEG2RAD(360.0f * fn_1_2B1F0());
        }
    }
    for (q = part->data; q != end; q++) {
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        c = q->color.r;
        c += 8;
        if (c > 255) {
            c = 255;
        }
        q->color.r = q->color.g = q->color.b = c;
        a = q->color.a;
        a = a - part->emitCnt / 10.0;
        if (a < 0) {
            a = 0;
            q->scale = 0.0f;
            part->dataCnt = -1;
        }
        q->color.a = a;
        q->zRot = M725_DEG2RAD(5.0 + M725_RAD2DEG(q->zRot));
        q->scale += 5.0f;
    }
    part->emitCnt++;
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

#pragma dont_inline reset
/* fn_1_6A3C <- m784DLL:fn_1_BBB0 (100%) */
/* Effect resource singleton base dtor: clears lbl_1_bss_30. */
void *fn_1_6A3C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_30 = NULL;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

void fn_1_6A98(LNODE *list, void (*volatile func)(M725FX *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_6F78(tmp2, end, func);
}

void fn_1_6AF8(LNODE *list, void (*volatile func)(M725FX *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_6F18(tmp2, end, func);
}

void fn_1_6B58(LNODE *list, void (*volatile func)(M725FX *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_6EB8(tmp2, end, func);
}

void fn_1_6BB8(LNODE *list, void (*volatile func)(M725FX *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_6E58(tmp2, end, func);
}

void fn_1_6C18(LNODE *list, void (*volatile func)(M725FX *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_6DF8(tmp2, end, func);
}

void fn_1_6C78(LNODE *list, void (*volatile func)(M725FX *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_6D98(tmp2, end, func);
}

void fn_1_6CD8(LNODE *list, void (*volatile func)(M725FX *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_6D38(tmp2, end, func);
}

void fn_1_6D38(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *))
{
    while (it != end) {
        LNODE *next;

        func((M725FX *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_6D98(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *))
{
    while (it != end) {
        LNODE *next;

        func((M725FX *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_6DF8(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *))
{
    while (it != end) {
        LNODE *next;

        func((M725FX *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_6E58(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *))
{
    while (it != end) {
        LNODE *next;

        func((M725FX *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_6EB8(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *))
{
    while (it != end) {
        LNODE *next;

        func((M725FX *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_6F18(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *))
{
    while (it != end) {
        LNODE *next;

        func((M725FX *)it);
        next = it->next;
        it = next;
    }
}

void fn_1_6F78(LNODE *it, LNODE *volatile end, void (*volatile func)(M725FX *))
{
    while (it != end) {
        LNODE *next;

        func((M725FX *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the seven effect lists, destroyed at exit. */
void fn_1_6FD8(void)
{
    LNODE *l1;
    LNODE *l2;
    LNODE *l3;
    LNODE *l4;
    LNODE *l5;
    LNODE *l6;
    LNODE *l7;
    LNODE *b1;
    LNODE *b2;
    LNODE *b3;
    LNODE *b4;
    LNODE *b5;
    LNODE *b6;
    LNODE *b7;

    l1 = &lbl_1_bss_BC;
    fn_1_26C50((M782LNODE *)l1);
    b1 = l1;
    fn_1_1B740(b1, fn_1_7348, lbl_1_bss_B0);
    l2 = &lbl_1_bss_D8;
    fn_1_26C50((M782LNODE *)l2);
    b2 = l2;
    fn_1_1B740(b2, fn_1_72F0, lbl_1_bss_CC);
    l3 = &lbl_1_bss_F0;
    fn_1_26C50((M782LNODE *)l3);
    b3 = l3;
    fn_1_1B740(b3, fn_1_7298, lbl_1_bss_E4);
    l4 = &lbl_1_bss_104;
    fn_1_26C50((M782LNODE *)l4);
    b4 = l4;
    fn_1_1B740(b4, fn_1_7240, lbl_1_bss_F8);
    l5 = &lbl_1_bss_118;
    fn_1_26C50((M782LNODE *)l5);
    b5 = l5;
    fn_1_1B740(b5, fn_1_71E8, lbl_1_bss_10C);
    l6 = &lbl_1_bss_12C;
    fn_1_26C50((M782LNODE *)l6);
    b6 = l6;
    fn_1_1B740(b6, fn_1_7190, lbl_1_bss_120);
    l7 = &lbl_1_bss_140;
    fn_1_26C50((M782LNODE *)l7);
    b7 = l7;
    fn_1_1B740(b7, fn_1_7138, lbl_1_bss_134);
}

#pragma dont_inline off
/* fn_1_7138 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_7138(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* fn_1_7190 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_7190(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* fn_1_71E8 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_71E8(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* fn_1_7240 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_7240(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* fn_1_7298 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_7298(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* fn_1_72F0 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_72F0(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* fn_1_7348 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_7348(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* Arena ctor: loads the floor and the walls; walls start below the floor, staggered by half a second. */
M725FIELD *fn_1_73A0(M725FIELD *thisP)
{
    M725LISTENER *base = &thisP->base;
    M725LISTENER *b2 = base;
    u8 *self;
    f32 y;
    s32 i;

    fn_1_26C50((M782LNODE *)b2);
    base->vtbl = lbl_1_data_8C;
    base->phase = 0;
    fn_1_26D14((M782LNODE *)base, (M782LNODE *)lbl_1_bss_1FC);
    self = (u8 *)&thisP->floor;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_4C = (M725FIELD *)self;
    thisP->base.vtbl = lbl_1_data_158;
    fn_1_2859C(&thisP->floor, 0x670000);
    fn_1_2859C(&thisP->wall[0], 0x670001);
    fn_1_2859C(&thisP->wall[1], 0x670002);
    fn_1_2859C(&thisP->wall[2], 0x670002);
    fn_1_2859C(&thisP->wall[3], 0x670002);
    fn_1_28DDC(&thisP->floor, 1);
    fn_1_28A48(&thisP->floor, 0x40000001);
    fn_1_28A48(&thisP->floor, 0x40000040);
    fn_1_28F00((M782MODEL *)&thisP->floor, 0);
    y = -lbl_1_bss_148 * fn_1_111C(2.5f);
    for (i = 0; i < 4; i++) {
        if (i == 0) {
            thisP->wallPos[i].x = -625.0f;
            thisP->wallPos[i].y = y;
            thisP->wallPos[i].z = 0.0f;
        } else {
            thisP->wallPos[i].x = 640.0f;
            thisP->wallPos[i].y = y;
            thisP->wallPos[i].z = (i - 1) * 632 - 632;
        }
        y += lbl_1_bss_148 * fn_1_111C(0.5f);
    }
    fn_1_28DDC(&thisP->wall[0], 1);
    fn_1_28A48(&thisP->wall[0], 0x40000001);
    fn_1_28A48(&thisP->wall[0], 0x40000040);
    fn_1_295C8(&thisP->wall[0]);
    fn_1_28DDC(&thisP->wall[1], 1);
    fn_1_28A48(&thisP->wall[1], 0x40000001);
    fn_1_28A48(&thisP->wall[1], 0x40000040);
    fn_1_295C8(&thisP->wall[1]);
    fn_1_28DDC(&thisP->wall[2], 1);
    fn_1_28A48(&thisP->wall[2], 0x40000001);
    fn_1_28A48(&thisP->wall[2], 0x40000040);
    fn_1_295C8(&thisP->wall[2]);
    fn_1_28DDC(&thisP->wall[3], 1);
    fn_1_28A48(&thisP->wall[3], 0x40000001);
    fn_1_28A48(&thisP->wall[3], 0x40000040);
    fn_1_295C8(&thisP->wall[3]);
    thisP->wallUp[0] = thisP->wallUp[1] = thisP->wallUp[2] = thisP->wallUp[3] = 0;
    lbl_1_bss_14C = 1;
    lbl_1_bss_150 = fn_1_1786C(0x5B0);
    return thisP;
}

M725FIELD *fn_1_76D0(M725FIELD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_158;
        if (&thisP->wall[3] != 0) {
            if (&thisP->wall[3] != 0) {
                fn_1_28A00(&thisP->wall[3], -1);
            }
        }
        if (&thisP->wall[2] != 0) {
            if (&thisP->wall[2] != 0) {
                fn_1_28A00(&thisP->wall[2], -1);
            }
        }
        if (&thisP->wall[1] != 0) {
            if (&thisP->wall[1] != 0) {
                fn_1_28A00(&thisP->wall[1], -1);
            }
        }
        if (&thisP->wall[0] != 0) {
            if (&thisP->wall[0] != 0) {
                fn_1_28A00(&thisP->wall[0], -1);
            }
        }
        if (&thisP->floor != 0) {
            if (&thisP->floor != 0) {
                fn_1_28A00(&thisP->floor, -1);
            }
        }
        if (&thisP->floor != 0) {
            lbl_1_bss_4C = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_8C;
            if (thisP != 0) {
                fn_1_26C5C(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Per frame: raises the walls; each plays a sound when it reaches the floor, the rising loop stops when all are up. */
void fn_1_7820(M725FIELD *thisP)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        thisP->wallPos[i].y += lbl_1_bss_148;
        if (thisP->wallPos[i].y > 0.0f) {
            thisP->wallPos[i].y = 0.0f;
            if (thisP->wallUp[i] == 0) {
                thisP->wallUp[i] = 1;
                if (i == 0) {
                    fn_1_1786C(0x5B1);
                } else {
                    fn_1_1786C(0x5B2);
                }
            }
        }
    }
    if (lbl_1_bss_14C != 0) {
        s32 n = 0;
        s32 j;

        for (j = 0; j < 4; j++) {
            if (thisP->wallUp[j] == 1) {
                n++;
            }
        }
        if (n == 4) {
            lbl_1_bss_14C = 1;
            fn_1_17894(lbl_1_bss_150);
        }
    }
    fn_1_28B68(&thisP->wall[0], &thisP->wallPos[0]);
    fn_1_28B68(&thisP->wall[1], &thisP->wallPos[1]);
    fn_1_28B68(&thisP->wall[2], &thisP->wallPos[2]);
    fn_1_28B68(&thisP->wall[3], &thisP->wallPos[3]);
}

/* Phase handler: every phase finishes at once. */
void fn_1_799C(M725FIELD *thisP, s32 phase)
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

#pragma dont_inline reset
/* fn_1_79C4 <- m784DLL:fn_1_BBB0 (100%) */
/* Singleton base dtor: clears lbl_1_bss_4C. */
void *fn_1_79C4(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4C = NULL;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Static initializer: wall rising speed, 500 units per second. */
void fn_1_7A20(void)
{
    lbl_1_bss_148 = 500.0 / fn_1_247C(1.0);
}

#pragma dont_inline off
/* Random point on the floor: up to 1000 units from the center in a random direction. */
void fn_1_7A6C(Vec *volatile out)
{
    Vec v;
    Mtx m;

    v.x = v.y = 0.0f;
    v.z = 100.0 * (10.0 * fn_1_2B1F0());
    PSMTXRotRad(m, 'y', 0.017453292f * (360.0f * fn_1_2B1F0() - 180.0f));
    PSMTXMultVec(m, &v, out);
}

/* Item field ctor: scatters the seven spots, relaxes them apart and spawns one item on each. */
M725ITEMS *fn_1_7B1C(M725ITEMS *thisP)
{
    M725LISTENER *base = &thisP->base;
    M725LISTENER *b2 = base;
    s32 i;
    s32 j;
    u8 *self;

    fn_1_26C50((M782LNODE *)b2);
    base->vtbl = lbl_1_data_8C;
    base->phase = 0;
    fn_1_26D14((M782LNODE *)base, (M782LNODE *)lbl_1_bss_1FC);
    self = (u8 *)&thisP->hook;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_48 = (M725ITEMS *)self;
    fn_1_28680(&thisP->hook, fn_1_97B8);
    thisP->base.vtbl = lbl_1_data_170;
    fn_1_2859C(&thisP->model, 0x670004);
    fn_1_28F88(&thisP->hook, thisP);
    fn_1_28DDC(&thisP->hook, 2);
    for (i = 0; i < 7; i++) {
        fn_1_7A6C(&thisP->pts[i]);
    }
    fn_1_8724(thisP);
    for (j = 0; j < 7; j++) {
        void *item = fn_1_1B910(0x3C);

        if (item != 0) {
            item = fn_1_14DF8(item, &thisP->model, &thisP->pts[j], j);
        }
    }
    fn_1_28A48(&thisP->model, 1);
    return thisP;
}

M725ITEMS *fn_1_7CEC(M725ITEMS *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_170;
        fn_1_14F88();
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_28A00(&thisP->model, -1);
            }
        }
        if (&thisP->hook != 0) {
            if (&thisP->hook != 0) {
                fn_1_28A00(&thisP->hook, -1);
            }
        }
        if (&thisP->hook != 0) {
            lbl_1_bss_48 = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_8C;
            if (thisP != 0) {
                fn_1_26C5C(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Pushes a spot out of a square block to the nearest side on both axes. */
static inline void M725_PushOutSquare(Vec *p, Vec *c, f32 half)
{
    if (p->x > c->x - half && p->x < c->x + half && p->z > c->z - half && p->z < c->z + half) {
        if (p->x > c->x) {
            p->x = c->x + half;
        }
        if (p->x < c->x) {
            p->x = c->x - half;
        }
        if (p->z > c->z) {
            p->z = c->z + half;
        }
        if (p->z < c->z) {
            p->z = c->z - half;
        }
    }
}

/* Pushes a spot out of a block: always to the low x side, and to the nearest z side. */
static inline void M725_PushOutWall(Vec *p, Vec *c, f32 halfX, f32 halfZ)
{
    if (p->x > c->x - halfX && p->x < c->x + halfX && p->z > c->z - halfZ && p->z < c->z + halfZ) {
        p->x = c->x - halfX;
        if (p->z > c->z) {
            p->z = c->z + halfZ;
        }
        if (p->z < c->z) {
            p->z = c->z - halfZ;
        }
    }
}

/* Keeps a spot out of the two wall blocks (pushed to the nearest side) and within 1100 units of the center. */
void fn_1_7DD4(Vec *p)
{
    {
        Vec c = { -625.0f, 0.0f, 0.0f };

        M725_PushOutSquare(p, &c, 400.0f);
    }
    {
        Vec c = { 625.0f, 0.0f, 0.0f };

        M725_PushOutWall(p, &c, 350.0f, 1000.0f);
    }
    {
        f64 x;
        f64 z;
        f64 dist;

        x = p->x;
        z = p->z;
        dist = sqrt(x * x + z * z);
        if (lbl_1_bss_160 == 0) {
            lbl_1_bss_158 = 1100.0;
            lbl_1_bss_160 = 1;
        }
        if (dist > lbl_1_bss_158) {
            p->x = lbl_1_bss_158 * (x / dist);
            p->z = lbl_1_bss_158 * (z / dist);
        }
    }
}

/* Push between two spots closer than 500: each moves half the overlap away from the other (random direction
   when they coincide); zero when they are far enough apart. */
void fn_1_82A0(M725ITEMS *thisP, Vec *a, Vec *b, Vec *outA, Vec *outB)
{
    f64 dx;
    f64 dz;
    f64 dist;

    if (lbl_1_bss_170 == 0) {
        lbl_1_bss_168 = 500.0;
        lbl_1_bss_170 = 1;
    }
    dx = b->x - a->x;
    dz = b->z - a->z;
    dist = sqrt(dx * dx + dz * dz);
    if (dist > lbl_1_bss_168) {
        outA->x = 0.0f;
        outA->y = 0.0f;
        outA->z = 0.0f;
        outB->x = 0.0f;
        outB->y = 0.0f;
        outB->z = 0.0f;
    } else if (dist < 1.0) {
        f32 ang = 360.0f * fn_1_2B1F0() - 180.0f;
        f32 c = lbl_1_bss_168 * cos(M_PI * ang / 180.0);
        f32 s = lbl_1_bss_168 * sin(M_PI * ang / 180.0);

        outA->x = c;
        outA->z = s;
        outB->x = -c;
        outB->z = -s;
    } else {
        f64 k = 0.5 * lbl_1_bss_168 / dist;

        outA->x = k * (a->x - b->x);
        outA->z = k * (a->z - b->z);
        outB->x = k * (b->x - a->x);
        outB->z = k * (b->z - a->z);
    }
}

/* Moves a spot on the floor plane. */
static inline void M725_AddXZ(Vec *p, Vec *d)
{
    p->x += d->x;
    p->z += d->z;
}

/* Relaxes the seven spots: ten passes of pairwise pushes, each followed by the wall/radius limits. */
void fn_1_8724(M725ITEMS *thisP)
{
    Vec dA;
    Vec dB;
    s32 n;
    s32 i;
    s32 j;

    for (n = 0; n < 10; n++) {
        for (i = 0; i < 7; i++) {
            for (j = 0; j < 7; j++) {
                fn_1_82A0(thisP, &thisP->pts[i], &thisP->pts[j], &dA, &dB);
                M725_AddXZ(&thisP->pts[i], &dA);
                M725_AddXZ(&thisP->pts[j], &dB);
                fn_1_7DD4(&thisP->pts[j]);
                fn_1_7DD4(&thisP->pts[i]);
            }
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_9730 <- m783DLL:fn_1_75B0 (100%) */
void fn_1_9730(void)
{
    fn_1_15074();
}

/* Phase handler: phase 3 (end) removes every item. */
void fn_1_9750(M725ITEMS *thisP, s32 phase)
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
            fn_1_1524C();
            break;
        case 4:
            break;
    }
}

#pragma dont_inline reset
/* fn_1_97B8 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_97B8(void)
{
}

/* fn_1_97BC <- m784DLL:ThreadBaseNop (100%) */
void fn_1_97BC(void)
{
}

/* fn_1_97C0 <- m784DLL:fn_1_BBB0 (100%) */
/* Singleton base dtor: clears lbl_1_bss_48. */
void *fn_1_97C0(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_48 = NULL;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* First player of the player list. */
LNODE *fn_1_981C(void)
{
    LNODE *first = lbl_1_bss_190.next;

    return first;
}

/* End of the player list. */
LNODE *fn_1_9840(void)
{
    return &lbl_1_bss_190;
}

#pragma dont_inline off
/* Deletes every player, last first. */
void fn_1_984C(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_190)) {
        LNODE *tmp = lbl_1_bss_190.prev;
        LNODE *cur = tmp;

        fn_1_A02C((M725PLAYER *)cur, 1);
    }
}

/* Start position: the solo player behind the left wall block, the team players on the right; each starts below
   the floor and rises (the later ones start deeper). */
void fn_1_98F0(Vec *out, s32 volatile team, s32 teamIdx)
{
    if (team == 0) {
        out->x = -625.0f;
        out->y = -lbl_1_bss_198 * fn_1_247C(2.5);
        out->z = 0.0f;
    } else {
        out->x = 640.0f;
        out->y = -lbl_1_bss_198 * fn_1_247C(2.0 - 0.5 * teamIdx);
        out->z = teamIdx * 632 - 632;
    }
}

/* The player's life box. */
static inline void *M725_ScoreBox(M725PLAYER *p)
{
    return p->scoreBox;
}

/* Engine sound: starts the loop, or moves it with the player. */
void fn_1_9A28(M725PLAYER *thisP)
{
    if (thisP->soundOn == 0) {
        thisP->soundOn = 1;
        if (thisP->team == 0) {
            thisP->sound = fn_1_18AF8(1, 0x5B3, &thisP->pos);
        } else {
            thisP->sound = fn_1_18AF8(1, 0x5B7, &thisP->pos);
        }
    } else {
        fn_1_192F0(1, thisP->sound, &thisP->pos);
        fn_1_19880(1, thisP->sound, &thisP->pos);
    }
}

/* Engine sound: stops the loop. */
void fn_1_9AC0(M725PLAYER *thisP)
{
    if (thisP->soundOn != 0) {
        thisP->soundOn = 0;
        fn_1_17894(thisP->sound);
    }
}

/* Player ctor: character model and motions, vehicle, life score box; starts in the rise-in state. */
#pragma cplusplus on
M725PLAYER *fn_1_9B04(M725PLAYER *self, s32 playerNo, s32 team, s32 volatile teamIdx)
{
    LNODE *node = &self->node;
    M784S16VEC *mv;
    M784S16VEC *mv2;
    void *box;
    M725TANK *tank;
    M725KART *kart;
    void *sbox;

    fn_1_26C50((M782LNODE *)node);
    self->unk8 = 0;
    self->win = 0;
    self->atEdge = 0;
    self->sound = 0;
    self->out = 0;
    self->playerNo = playerNo;
    self->team = team;
    self->teamIdx = teamIdx;
    fn_1_28788(&self->model, GwPlayerConf[playerNo].charNo, 1);
    self->frame = 0;
    self->unk88 = 0;
    self->blink = 0;
    self->hidden = 0;
    self->aiTimer = 0;
    self->vibSmall = 0;
    self->vibBig = 0;
    self->unkC8 = 0;
    self->shotWait = 0;
    mv = &self->motions;
    mv2 = mv;
    mv2->unk0 = 0;
    mv2->count = 0;
    mv2->data = 0;
    box = fn_1_1B910(0x50);
    if (box != 0) {
        box = fn_1_2E7C8(box, team == 0 ? 10 : 3, GwPlayerConf[playerNo].charNo, (const u32 *)lbl_1_rodata_360);
    }
    sbox = box;
    self->scoreBox = (M725LISTENER *)sbox;
    fn_1_26D14((M782LNODE *)self, (M782LNODE *)&lbl_1_bss_190);
    self->charNo = GwPlayerConf[self->playerNo].charNo;
    self->dif = GwPlayerConf[self->playerNo].dif;
    self->pad = GwPlayerConf[self->playerNo].iscom != 0 ? -1 : GwPlayerConf[self->playerNo].padNo;
    self->motNo = -1;
    self->motions.count = 0;
    fn_1_BB38(&self->motions, 7);
    fn_1_A320(self, 0xB00000);
    fn_1_A320(self, 0xB00006);
    fn_1_A320(self, 0xAA0031);
    fn_1_A320(self, 0xB00013);
    fn_1_A320(self, 0xAA009B);
    fn_1_A320(self, 0xAA009C);
    fn_1_A320(self, 0xAA009D);
    CharMotionDataClose(self->charNo);
    fn_1_98F0(&self->pos, self->team, self->teamIdx);
    fn_1_28DDC(&self->model, 2);
    fn_1_28E14(&self->model, 1);
    fn_1_28B68(&self->model, &self->pos);
    self->rotY = self->unk14 = 0.0f;
    self->unk74 = 0.0f;
    if (self->team == 0) {
        self->kart = 0;
        tank = (M725TANK *)fn_1_1B910(0x11C);
        if (tank != 0) {
            tank = (M725TANK *)fn_1_12B4C(tank);
        }
        self->tank = tank;
        fn_1_11820(self);
    } else {
        self->tank = 0;
        kart = (M725KART *)fn_1_1B910(0x164);
        if (kart != 0) {
            kart = (M725KART *)fn_1_CFF4(kart, self->playerNo);
        }
        self->kart = kart;
        fn_1_BE1C(self);
    }
    fn_1_2EB90(M725_ScoreBox(self), team == 0 ? 10 : 3);
    {
        s32 slot = (self->team != 0) * (self->teamIdx + 1);

        fn_1_2EF1C(M725_ScoreBox(self), lbl_1_rodata_398[slot].x, lbl_1_rodata_398[slot].y);
    }
    fn_1_2E5A4((u8 *)M725_ScoreBox(self) + 0x10, playerNo);
    M784_SET_CB(self->state, lbl_1_data_188);
    return self;
}
#pragma cplusplus reset

#pragma cplusplus on
M725PLAYER *fn_1_A02C(M725PLAYER *self, s16 del)
{
    if (self != 0) {
        if (self->tank != 0) {
            M725TANK *t = self->tank;

            if (t != 0) {
                if (&t->part[4] != 0) {
                    if (&t->part[4] != 0) {
                        fn_1_28A00(&t->part[4], -1);
                    }
                }
                if (&t->part[3] != 0) {
                    if (&t->part[3] != 0) {
                        fn_1_28A00(&t->part[3], -1);
                    }
                }
                if (&t->part[2] != 0) {
                    if (&t->part[2] != 0) {
                        fn_1_28A00(&t->part[2], -1);
                    }
                }
                if (&t->part[1] != 0) {
                    if (&t->part[1] != 0) {
                        fn_1_28A00(&t->part[1], -1);
                    }
                }
                if (&t->part[0] != 0) {
                    if (&t->part[0] != 0) {
                        fn_1_28A00(&t->part[0], -1);
                    }
                }
                fn_1_1BA10(t);
            }
        }
        if (self->kart != 0) {
            M725KART *k = self->kart;

            if (k != 0) {
                if (&k->part[6] != 0) {
                    if (&k->part[6] != 0) {
                        fn_1_28A00(&k->part[6], -1);
                    }
                }
                if (&k->part[5] != 0) {
                    if (&k->part[5] != 0) {
                        fn_1_28A00(&k->part[5], -1);
                    }
                }
                if (&k->part[4] != 0) {
                    if (&k->part[4] != 0) {
                        fn_1_28A00(&k->part[4], -1);
                    }
                }
                if (&k->part[3] != 0) {
                    if (&k->part[3] != 0) {
                        fn_1_28A00(&k->part[3], -1);
                    }
                }
                if (&k->part[2] != 0) {
                    if (&k->part[2] != 0) {
                        fn_1_28A00(&k->part[2], -1);
                    }
                }
                if (&k->part[1] != 0) {
                    if (&k->part[1] != 0) {
                        fn_1_28A00(&k->part[1], -1);
                    }
                }
                if (&k->part[0] != 0) {
                    if (&k->part[0] != 0) {
                        fn_1_28A00(&k->part[0], -1);
                    }
                }
                fn_1_1BA10(k);
            }
        }
        if (&self->scoreBox != 0) {
            M725LISTENER *b = self->scoreBox;

            if (b != 0) {
                b = M725_VDTOR(b, 1);
            }
        }
        if (&self->motions != 0) {
            if (&self->motions != 0) {
                if (&self->motions != 0) {
                    u16 **dp = &self->motions.data;

                    if (*dp != 0) {
                        u16 **dp2 = &self->motions.data;
                        u16 *d = *dp2;

                        fn_1_1BA10(d);
                    }
                }
            }
        }
        if (&self->model != 0) {
            if (&self->model != 0) {
                fn_1_28A00(&self->model, -1);
            }
        }
        if (self != 0) {
            fn_1_26C5C(&self->node, 0);
        }
        if (del > 0) {
            fn_1_1BA10(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Loads a character motion and appends it to the player's motion table. */
s16 fn_1_A320(M725PLAYER *thisP, s32 volatile dataNum)
{
    s16 mot = CharMotionCreate(thisP->charNo, dataNum);
    u16 **dp = &thisP->motions.data;
    u16 *at = *dp + thisP->motions.count;

    fn_1_B788(&thisP->motions, at, 1, (u16 *)&mot);
    return mot;
}

/* Per frame: runs every player (state, AI/input, vehicle), then rotates the list so the update order changes. */
void fn_1_A39C(void)
{
    LNODE *first;
    LNODE *f2;
    LNODE *f3;

    fn_1_BD5C(&lbl_1_bss_190, fn_1_A988);
    fn_1_BD5C(&lbl_1_bss_190, (void (*)(M725PLAYER *))fn_1_A9E0);
    fn_1_BD5C(&lbl_1_bss_190, fn_1_AA08);
    first = lbl_1_bss_190.next;
    f2 = first;
    f3 = f2;
    if (f3 != &lbl_1_bss_190) {
        fn_1_26CC0((M782LNODE *)f3);
        fn_1_26D14((M782LNODE *)f3, (M782LNODE *)&lbl_1_bss_190);
    }
}

/* Result: the side that still has lives wins (the solo player, or all three team players); both or neither
   alive is a draw. Winners get win = 1 and are reported with fn_1_27DE0. Returns 0 for a draw. */
s32 fn_1_A448(void)
{
    M725PLAYER *team[3];
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    M725PLAYER *p;
    s32 soloLife;
    s32 teamLife;
    s32 n;
    M725PLAYER *solo;
    s32 i;

    tmp = lbl_1_bss_190.next;
    tmp2 = tmp;
    p = (M725PLAYER *)tmp2;
    end = &lbl_1_bss_190;
    soloLife = 0;
    teamLife = 0;
    n = 0;
    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->team == 0) {
            soloLife = p->life;
            solo = p;
        } else {
            teamLife += p->life;
            team[n] = p;
            n++;
        }
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
    if (soloLife > 0 && teamLife > 0) {
        return 0;
    }
    if (soloLife == 0 && teamLife == 0) {
        return 0;
    }
    if (soloLife > 0) {
        solo->win = 1;
        fn_1_27DE0(solo->playerNo);
    } else {
        for (i = 0; i < 3; i++) {
            team[i]->win = 1;
            fn_1_27DE0(team[i]->playerNo);
        }
    }
    return 1;
}

/* Game over check: the solo player or the whole team is out of lives. */
u8 fn_1_A56C(void)
{
    M725PLAYER *p;
    s32 teamLife;
    s32 soloLife;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_190.next;
    f2 = first;
    p = (M725PLAYER *)f2;
    end = &lbl_1_bss_190;
    soloLife = 0;
    teamLife = 0;

    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->team == 0) {
            soloLife = p->life;
        } else {
            teamLife += p->life;
        }
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
    if (soloLife == 0 || teamLife == 0) {
        return 1;
    }
    return 0;
}

/* Game over: parks every player. */
void fn_1_A608(void)
{
    M725PLAYER *p;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_190.next;
    f2 = first;
    p = (M725PLAYER *)f2;
    end = &lbl_1_bss_190;

    while ((LNODE *)p != end) {
        LNODE *next;

        fn_1_A66C(p);
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
}

/* Parks a player for the result: shown, idle motion, engine off, vehicle reset, idle state. */
void fn_1_A66C(M725PLAYER *thisP)
{
    fn_1_28A80(&thisP->model, 1);
    fn_1_294A0(&thisP->model);
    fn_1_AF34(thisP, 0, 0);
    thisP->out = 1;
    fn_1_9AC0(thisP);
    if (thisP->team == 0) {
        fn_1_13178(thisP->tank);
    } else {
        fn_1_D98C(thisP->kart);
    }
    M784_SET_CB(thisP->state, lbl_1_data_194);
}

/* Copies every player's position into out[]. */
void fn_1_A734(Vec *out)
{
    M725PLAYER *p;
    s32 i;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_190.next;
    f2 = first;
    p = (M725PLAYER *)f2;
    end = &lbl_1_bss_190;
    i = 0;

    while ((LNODE *)p != end) {
        LNODE *next;

        out[i].x = p->pos.x;
        out[i].y = p->pos.y;
        out[i].z = p->pos.z;
        next = p->node.next;
        p = (M725PLAYER *)next;
        i++;
    }
}

/* Result poses: winners cheer, the others are sad. Returns 1 when nobody won (draw). */
u8 fn_1_A7C4(void)
{
    u8 draw;
    M725PLAYER *p;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_190.next;
    f2 = first;
    p = (M725PLAYER *)f2;
    end = &lbl_1_bss_190;
    draw = 1;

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

/* fn_1_A84C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_A84C(void)
{
}

void fn_1_A850(M725PLAYER *thisP)
{
    M784_SET_CB(thisP->state, lbl_1_data_1A0);
}

void fn_1_A894(M725PLAYER *thisP)
{
    M784_SET_CB(thisP->state, lbl_1_data_1AC);
}

/* Win state: win motion. */
void fn_1_A8D8(M725PLAYER *thisP)
{
    if (thisP->team == 0) {
        fn_1_1274C(thisP);
    } else {
        fn_1_CC10(thisP);
    }
    fn_1_AE80(thisP, 1, 1);
}

/* Lose state: lose motion. */
void fn_1_A930(M725PLAYER *thisP)
{
    if (thisP->team == 0) {
        fn_1_12750(thisP);
    } else {
        fn_1_CC14(thisP);
    }
    fn_1_AE80(thisP, 2, 1);
}

/* Per frame: runs the state, the hit rumble while playing, and counts frames. */
#pragma cplusplus on
void fn_1_A988(M725PLAYER *player)
{
    (((M725Cls *)player)->*(*(M725PMF *)&player->state))();
    if (fn_1_27888() == 2) {
        fn_1_ADC8(player);
    }
    player->frame++;
}
#pragma cplusplus reset

#pragma dont_inline off
void fn_1_A9E0(M725PLAYER *volatile thisP)
{
    fn_1_109D4(thisP);
}

void fn_1_AA08(M725PLAYER *thisP)
{
    if (thisP->out != 0) {
        fn_1_AA50(thisP);
    } else {
        fn_1_ABB4(thisP);
    }
}

/* Out player: parked in a row at the back, facing the camera. */
#pragma cplusplus on
void fn_1_AA50(M725PLAYER *self)
{
    s32 slot = (self->team != 0) * (self->teamIdx + 1);
    Vec pos;

    pos.x = 350.0f * slot - 525.0;
    pos.y = 0.0f;
    pos.z = -200.0f;
    if (self->team == 0) {
        fn_1_13278(self->tank, &pos, 0.0f);
        fn_1_14BFC(self->tank, 0);
    } else {
        fn_1_DAB4(self->kart, &pos, 0.0f);
        fn_1_FBB8(self->kart, 0);
    }
    {
        Vec rot = { 0.0f, 0.0f, 0.0f };

        pos.z += 300.0f;
        fn_1_28BF8(&self->model, &rot);
        fn_1_28B68(&self->model, &pos);
    }
}
#pragma cplusplus reset

/* Playing player: places the vehicle and seats the character on it (blinking while invincible). */
void fn_1_ABB4(M725PLAYER *thisP)
{
    if (thisP->hidden != 0) {
        if (thisP->team == 0) {
            fn_1_1444C(thisP->tank);
            fn_1_14BFC(thisP->tank, 0);
        } else {
            fn_1_F224(thisP->kart);
            fn_1_FBB8(thisP->kart, 0);
        }
        fn_1_28A80(&thisP->model, 1);
    } else {
        Mtx m;

        fn_1_102A8(thisP, thisP->team);
        {
            Vec rot = { 0.0f, 0.0f, 0.0f };

            rot.y = thisP->rotY;
            if (thisP->team == 0) {
                fn_1_13278(thisP->tank, &thisP->pos, thisP->rotY);
                fn_1_14BFC(thisP->tank, thisP->blink);
            } else {
                fn_1_DAB4(thisP->kart, &thisP->pos, thisP->rotY);
                fn_1_FBB8(thisP->kart, thisP->blink);
            }
            PSMTXRotRad(m, 'y', 0.017453292f * thisP->rotY);
            {
                Vec seat[2] = { { 0.0f, 80.0f, 0.0f }, { 0.0f, 50.0f, -30.0f } };
                Vec *s = &seat[(u8)(thisP->team != 0)];

                PSMTXMultVec(m, s, &thisP->drawPos);
            }
            thisP->drawPos.x += thisP->pos.x;
            thisP->drawPos.y += thisP->pos.y;
            thisP->drawPos.z += thisP->pos.z;
            thisP->rot.x = rot.x;
            thisP->rot.y = rot.y;
            thisP->rot.z = rot.z;
        }
        if (thisP->blink & 1) {
            fn_1_28A48(&thisP->model, 1);
        } else {
            fn_1_28A80(&thisP->model, 1);
        }
    }
    fn_1_28BF8(&thisP->model, &thisP->rot);
    fn_1_28B68(&thisP->model, &thisP->drawPos);
}

/* Rumble for human players: a short buzz per small hit, a long one per big hit. */
void fn_1_ADC8(M725PLAYER *thisP)
{
    s32 kind = 0;

    if (thisP->vibSmall > 0) {
        thisP->vibSmall--;
        kind = 1;
    }
    if (thisP->vibBig > 0) {
        thisP->vibBig--;
        kind = 2;
    }
    if (thisP->pad >= 0) {
        if (kind == 1) {
            omVibrate(thisP->playerNo, 20, 7, 3);
        }
        if (kind == 2) {
            omVibrate(thisP->playerNo, 20, 20, 0);
        }
    }
}

/* Blends to motion motIdx (looping unless loop is 0... the engine flag is set when loop == 0). */
void fn_1_AE80(M725PLAYER *thisP, s32 motIdx, u8 volatile loop)
{
    s16 *m = (s16 *)fn_1_B710(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        fn_1_28A80(&thisP->model, 0x40000002);
        CharMotionShiftSet(thisP->charNo, mot, 0.0f, 8.0f, loop == 0 ? 0x40000001 : 0);
        thisP->motNo = motIdx;
    }
}

/* Sets motion motIdx at once. */
void fn_1_AF34(M725PLAYER *thisP, s32 motIdx, u8 loop)
{
    s16 *m = (s16 *)fn_1_B710(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        fn_1_28A80(&thisP->model, 0x40000002);
        CharMotionSet(thisP->charNo, mot);
        thisP->motNo = motIdx;
    }
}

/* Rise-in state: rises to the floor; when the game starts switches to the drive motion and the play state. */
void fn_1_AFBC(M725PLAYER *thisP)
{
    if (fn_1_27888() == 2) {
        M784_SET_CB(thisP->state, lbl_1_data_1B8);
        fn_1_AF34(thisP, 5, 0);
        thisP->motLen = CharMotionMaxTimeGet(thisP->charNo);
        thisP->motPos = thisP->motLen / 2.0;
        thisP->lean = 0.0f;
        CharMotionStartEndSet(thisP->charNo, thisP->motPos, thisP->motPos);
        CharMotionTimeSet(thisP->charNo, thisP->motPos);
    } else {
        thisP->pos.y += lbl_1_bss_198;
        if (thisP->pos.y > 0.0f) {
            thisP->pos.y = 0.0f;
        }
        if (thisP->team == 0) {
            fn_1_12748(thisP);
        } else {
            fn_1_CC0C(thisP);
        }
        fn_1_AE80(thisP, 4, 0);
    }
}

/* Play state: drives (fn_1_104B8 returns whether to shoot), counts down the timers, aims and fires, and leans the
   character with the steering (motion time 0.5 +- lean / 5). */
void fn_1_B1A4(M725PLAYER *thisP)
{
    Vec dir;
    u8 fire = fn_1_104B8(thisP, &dir);

    if (--thisP->unkC8 < 0) {
        thisP->unkC8 = 0;
    }
    if (--thisP->blink < 0) {
        thisP->blink = 0;
    }
    thisP->shotWait--;
    if (thisP->shotWait < 0) {
        thisP->shotWait = 0;
        if (thisP->team == 0) {
            fn_1_12858(thisP, &dir);
            if (fire) {
                fn_1_12754(thisP);
            }
        } else {
            fn_1_CD38(thisP, &dir);
            if (fire) {
                fn_1_CC18(thisP);
            }
        }
    }
    thisP->atEdge = fn_1_102A8(thisP, thisP->team);
    thisP->motPos = thisP->lean / 5.0f;
    if (thisP->motPos < -0.5f) {
        thisP->motPos = -0.5f;
    }
    if (thisP->motPos > 0.5f) {
        thisP->motPos = 0.5f;
    }
    thisP->motPos = (0.5 + thisP->motPos) * thisP->motLen;
    CharMotionStartEndSet(thisP->charNo, thisP->motPos, thisP->motPos);
    CharMotionTimeSet(thisP->charNo, thisP->motPos);
}

/* Knocked-out state: flies up 5000 units in 1.5 seconds, then hides. */
void fn_1_B34C(M725PLAYER *thisP)
{
    thisP->drawPos.y += 5000.0f / fn_1_111C(1.5f);
    if (thisP->drawPos.y > 5000.0f) {
        M784_SET_CB(thisP->state, lbl_1_data_1C4);
    }
    fn_1_AE80(thisP, 3, 0);
}

#pragma dont_inline on
void fn_1_B468(M725PLAYER *volatile thisP)
{
    fn_1_28A48(&thisP->model, 1);
}

/* fn_1_B498 <- m716DLL:fn_1_A75C (99%) */
/* Controller holder dtor: virtual delete of the controller, then itself. */
#pragma cplusplus on
CTRLHOLDER *fn_1_B498(CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        CTRLOBJ *c = self->ctrl;

        if (c != 0) {
            c = (CTRLOBJ *)((M725V8 *)c)->Dtor(1);
        }
        if (del > 0) {
            fn_1_1BA10(self);
        }
    }
    return self;
}
#pragma cplusplus reset

#pragma dont_inline reset
/* fn_1_B514 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_B514(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1BA10(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_B5A8 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_B5A8(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1BA10(d);
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_B634 <- m784DLL:fn_1_4B10 (100%) */
M784INTVEC *fn_1_B634(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1BA10(d);
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_B6B8 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_B6B8(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
/* vector<s16>::at(idx) (motion table of a player). */
s16 *fn_1_B710(M784S16VEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    {
        s16 **dp = (s16 **)&thisP->data;

        return *dp + idx;
    }
}

#pragma dont_inline off
/* fn_1_B788 <- m784DLL:fn_1_22820 (85%) */
/* vector<s16>::insert(pos, n, value). */
void fn_1_B788(M784S16VEC *vec, u16 *pos, u32 n, u16 *volatile val)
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
        fprintf(&__files[2], lbl_1_data_1EE);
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
    ap = fn_1_1B910(cap * 2);
    if (ap == 0) {
        fprintf(&__files[2], lbl_1_data_20B);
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
        fn_1_1BA10(old);
    }
    vec->count = newCount;
    {
        M784S16VEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

/* vector<s16>::reserve(n) for the motion table. */
void fn_1_BB38(M784S16VEC *v, u32 n)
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
        nbuf = fn_1_1B910(n * sizeof(u16));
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
            fn_1_1BA10(old);
        }
        v3 = v;
        v3->unk0 = n;
        (void)v1; /* MATCH HACK */
    }
}

/* Static initializer: player timing constants, the player list and the rise speed. */
void fn_1_BC60(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_178 = fn_1_23F8(2);
    lbl_1_bss_17C = 210;
    lbl_1_bss_180 = 210;
    l = &lbl_1_bss_190;
    fn_1_26C50((M782LNODE *)l);
    l2 = l;
    fn_1_1B740(l2, fn_1_BD04, lbl_1_bss_184);
    lbl_1_bss_198 = 8.333333f;
}

/* fn_1_BD04 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_BD04(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

void fn_1_BD5C(LNODE *list, void (*volatile func)(M725PLAYER *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_BDBC(tmp2, end, func);
}

void fn_1_BDBC(LNODE *it, LNODE *volatile end, void (*volatile func)(M725PLAYER *))
{
    while (it != end) {
        LNODE *next;

        func((M725PLAYER *)it);
        next = it->next;
        it = next;
    }
}

/* Team player init: three lives and a first AI decision. */
void fn_1_BE1C(M725PLAYER *thisP)
{
    thisP->life = 3;
    fn_1_BE54(thisP);
}

#pragma dont_inline off
/* COM decision: picks a behaviour from the difficulty table (3 = chase); otherwise a random target point
   500-1200 units away and a hold time. */
void fn_1_BE54(M725PLAYER *thisP)
{
    s32 unused = fn_1_2B16C();

    thisP->aiMode = lbl_1_data_248[thisP->dif][fn_1_2B16C() & 15];
    if (thisP->aiMode != 3) {
        Vec v = { 0.0f, 0.0f, 0.0f };
        Mtx m;

        v.z = 500.0f + 100.0f * (7.0f * fn_1_2B1F0());
        PSMTXRotRad(m, 'y', 0.017453292f * (360.0f * fn_1_2B1F0() - 180.0f));
        PSMTXMultVec(m, &v, &thisP->aiTarget);
    }
    if (thisP->aiMode != 3) {
        thisP->aiTimer = fn_1_247C(0.5) + fn_1_2B1F0() * fn_1_111C(1.0f);
    } else {
        thisP->aiTimer = fn_1_247C(0.2) + fn_1_2B1F0() * fn_1_111C(0.5f);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma dont_inline off
/* Position of the solo player when it is on the field; returns 0 when it is not. */
u8 fn_1_C004(M725PLAYER *thisP, Vec *out)
{
    M725PLAYER *p = (M725PLAYER *)fn_1_981C();
    LNODE *end = fn_1_9840();

    while ((LNODE *)p != end) {
        if (p->team == 0 && p->hidden == 0) {
            M725_VecSet(out, &p->pos);
            return 1;
        }
        p = (M725PLAYER *)M725_ListNext(&p->node);
    }
    return 0;
}

/* Kart COM (returns whether to fire). Re-decides when the hold time runs out, targets the tank and fires now and
   then (1 in 64 frames on the easiest level, else 1 in 16):
   modes 0/1: fire (only when facing the tank above level 2) and re-decide; 2/3: drive at the tank, re-deciding
   after firing at it. Then drives toward the target point (re-deciding on arrival at the top level) and stops
   while aimed exactly at the tank. Speed 0.7-1.0 by level. */
#pragma cplusplus on
extern "C" {
u8 fn_1_C0A4(M725PLAYER *self, Vec *dir)
{
    u8 fire;
    Vec target;
    bool shoot;
    u8 arrived;
    f32 speed;

    if (--self->aiTimer < 0) {
        fn_1_BE54(self);
    }
    fire = 0;
    fn_1_C004(self, &target);
    shoot = 0;
    if (self->dif == 0) {
        shoot = (fn_1_2B16C() & 63) == 0;
    } else {
        shoot = (fn_1_2B16C() & 15) == 0;
    }
    switch (self->aiMode) {
        case 0:
        case 1:
            if (shoot) {
                if (self->dif > 2) {
                    if (fn_1_FEA0(self, &target)) {
                        fire = 1;
                        fn_1_BE54(self);
                    }
                } else {
                    fire = 1;
                    fn_1_BE54(self);
                }
            }
            break;
        case 2:
            M725_VecSet(&self->aiTarget, &target);
            if (shoot && fn_1_FEA0(self, &target)) {
                fire = 1;
                fn_1_BE54(self);
            }
            break;
        case 3:
            M725_VecSet(&self->aiTarget, &target);
            if (shoot && fn_1_FEA0(self, &target)) {
                fire = 1;
                fn_1_BE54(self);
            }
            break;
    }
    arrived = fn_1_FD54(self, dir);
    if (arrived && self->dif == 3) {
        fn_1_BE54(self);
    }
    if (fn_1_FFE0(self, &target) && self->aiMode > 0) {
        dir->x = 0.0f;
        dir->y = 0.0f;
        dir->z = 0.0f;
    }
    speed = lbl_1_rodata_484[self->dif];
    PSVECScale(dir, dir, speed);
    return fire;
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline reset
/* fn_1_CC0C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_CC0C(void *player)
{
}

/* fn_1_CC10 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_CC10(void *player)
{
}

/* fn_1_CC14 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_CC14(void *player)
{
}

/* Team player shot: when the reload is over, fires a shell from the gun muzzle aimed with the kart's heading, kicks
   the gun back and shows a muzzle flash. */
void fn_1_CC18(M725PLAYER *thisP)
{
    if (thisP->unkC8 == 0) {
        static const Vec muzzle = { 0.0f, 92.5f, 206.0f };
        Vec pos;
        Mtx m;

        thisP->shotWait = fn_1_247C(0.25);
        thisP->unkC8 = fn_1_247C(0.5);
        PSMTXRotRad(m, 'y', 0.017453292f * thisP->rotY);
        PSMTXMultVec(m, &muzzle, &pos);
        PSVECAdd(&thisP->pos, &pos, &pos);
        {
            M725STAGE *stage = lbl_1_bss_44;
            M725STAGE *stage2 = stage;

            fn_1_27C8(stage2, &pos, thisP->rotY, thisP->playerNo);
        }
        fn_1_DA48(thisP->kart);
        {
            M725FX *fx = fn_1_1B910(sizeof(M725FX));

            if (fx != 0) {
                fx = fn_1_4160(fx, &pos);
            }
        }
    }
}

/* Team player driving: turns toward the stick direction (at most 5 degrees a frame), moves forward by the part of
   the stick along the heading (half speed while airborne) and spins the wheels. Stops the engine sound when the
   stick is idle. */
void fn_1_CD38(M725PLAYER *thisP, Vec *dir)
{
    thisP->unk74 = PSVECMag(dir);
    if (thisP->atEdge != 0) {
        thisP->unk74 *= 0.5f;
    }
    if (thisP->unk74 < 0.01f) {
        fn_1_9AC0(thisP);
    } else {
        f32 turn;
        f32 ang;
        Vec fwd;
        Vec step;
        f32 dot;
        f32 speed;
        f32 left;
        f32 right;
        f64 s;
        f64 c;

        fn_1_9A28(thisP);
        thisP->unk14 = 180.0 * (atan2(dir->x, dir->z) / 3.141592653589793);
        turn = fn_1_14AC(thisP->unk14, thisP->rotY, 5.0f);
        thisP->rotY += turn;
        thisP->lean += (turn - thisP->lean) / fn_1_111C(0.1f);
        ang = (3.141592653589793 * thisP->rotY) / 180.0;
        c = cos(ang);
        s = sin(ang);
        fwd.x = s;
        fwd.y = 0.0f;
        fwd.z = c;
        dot = PSVECDotProduct(&fwd, dir);
        speed = 15.0f;
        speed *= 1.6666666666666667 * dot;
        PSVECScale(&fwd, &step, speed * thisP->unk74);
        PSVECAdd(&step, &thisP->pos, &thisP->pos);
        left = (speed * thisP->unk74) / 408.2;
        right = (speed * thisP->unk74) / 408.2;
        turn = 400.0f * (turn / fn_1_111C(1.0f));
        fn_1_D4C4(thisP->kart, left, right, turn * dot);
    }
}

/* Kart ctor: body model for the player, six wheels, everything at the origin. */
void *fn_1_CFF4(M725KART *k, s32 volatile playerNo)
{
    k->unk0 = 0;
    k->hidden = 0;
    fn_1_2859C(&k->part[0], lbl_1_rodata_4EC[playerNo]);
    fn_1_2859C(&k->part[1], 0x67000E);
    fn_1_2859C(&k->part[2], 0x67000F);
    fn_1_2859C(&k->part[3], 0x670010);
    fn_1_2859C(&k->part[4], 0x670011);
    fn_1_2859C(&k->part[5], 0x670012);
    fn_1_2859C(&k->part[6], 0x670013);
    k->steer = 0.0f;
    fn_1_28DDC(&k->part[0], 2);
    fn_1_28E14(&k->part[0], 1);
    fn_1_294A0(&k->part[0]);
    fn_1_28DDC(&k->part[1], 2);
    fn_1_28E14(&k->part[1], 1);
    fn_1_294A0(&k->part[1]);
    fn_1_28DDC(&k->part[2], 2);
    fn_1_28E14(&k->part[2], 1);
    fn_1_294A0(&k->part[2]);
    fn_1_28DDC(&k->part[3], 2);
    fn_1_28E14(&k->part[3], 1);
    fn_1_294A0(&k->part[3]);
    fn_1_28DDC(&k->part[4], 2);
    fn_1_28E14(&k->part[4], 1);
    fn_1_294A0(&k->part[4]);
    fn_1_28DDC(&k->part[5], 2);
    fn_1_28E14(&k->part[5], 1);
    fn_1_294A0(&k->part[5]);
    fn_1_28DDC(&k->part[6], 2);
    fn_1_28E14(&k->part[6], 1);
    fn_1_294A0(&k->part[6]);
    k->pos[0].x = 0.0f;
    k->pos[0].y = 0.0f;
    k->pos[0].z = 0.0f;
    k->pos[1].x = 0.0f;
    k->pos[1].y = 0.0f;
    k->pos[1].z = 0.0f;
    k->pos[2].x = 0.0f;
    k->pos[2].y = 0.0f;
    k->pos[2].z = 0.0f;
    k->pos[3].x = 0.0f;
    k->pos[3].y = 0.0f;
    k->pos[3].z = 0.0f;
    k->pos[4].x = 0.0f;
    k->pos[4].y = 0.0f;
    k->pos[4].z = 0.0f;
    k->pos[5].x = 0.0f;
    k->pos[5].y = 0.0f;
    k->pos[5].z = 0.0f;
    k->pos[6].x = 0.0f;
    k->pos[6].y = 0.0f;
    k->pos[6].z = 0.0f;
    k->rot[0].x = 0.0f;
    k->rot[0].y = 0.0f;
    k->rot[0].z = 0.0f;
    k->rot[1].x = 0.0f;
    k->rot[1].y = 0.0f;
    k->rot[1].z = 0.0f;
    k->rot[2].x = 0.0f;
    k->rot[2].y = 0.0f;
    k->rot[2].z = 0.0f;
    k->rot[3].x = 0.0f;
    k->rot[3].y = 0.0f;
    k->rot[3].z = 0.0f;
    k->rot[4].x = 0.0f;
    k->rot[4].y = 0.0f;
    k->rot[4].z = 0.0f;
    k->rot[5].x = 0.0f;
    k->rot[5].y = 0.0f;
    k->rot[5].z = 0.0f;
    k->rot[6].x = 0.0f;
    k->rot[6].y = 0.0f;
    k->rot[6].z = 0.0f;
    return k;
}

#pragma dont_inline off
#pragma dont_inline off
/* angle += turns full turns, kept in -180..180. */
void fn_1_D444(f32 *angle, f32 turns)
{
    turns *= 360.0f;
    *angle += turns;
    if (*angle > 180.0f) {
        *angle -= 360.0f;
    }
    if (*angle < -180.0f) {
        *angle += 360.0f;
    }
}

/* Rolls the wheels (left/right speeds) and eases the steering towards steer over 0.2 seconds. */
void fn_1_D4C4(M725KART *kart, f32 left, f32 right, f32 volatile steer)
{
    fn_1_D444(&kart->rot[1].x, (f32)(1.7333333333333334 * left));
    fn_1_D444(&kart->rot[2].x, (f32)(1.7333333333333334 * right));
    fn_1_D444(&kart->rot[3].x, (f32)(1.7333333333333334 * left));
    fn_1_D444(&kart->rot[4].x, (f32)(1.7333333333333334 * right));
    fn_1_D444(&kart->rot[5].x, (f32)(1.7333333333333334 * left));
    fn_1_D444(&kart->rot[6].x, (f32)(1.7333333333333334 * right));
    kart->steer = kart->steer + (steer - kart->steer) / fn_1_247C(0.2);
}
#pragma dont_inline reset
#pragma dont_inline reset

/* Hides the kart. */
void fn_1_D908(M725KART *kart)
{
    kart->hidden = 1;
    fn_1_28A48(&kart->part[0], 1);
    fn_1_28A48(&kart->part[1], 1);
    fn_1_28A48(&kart->part[2], 1);
    fn_1_28A48(&kart->part[3], 1);
    fn_1_28A48(&kart->part[4], 1);
    fn_1_28A48(&kart->part[5], 1);
    fn_1_28A48(&kart->part[6], 1);
}

/* Shows the kart again and resets its parts. */
void fn_1_D98C(M725KART *kart)
{
    kart->hidden = 0;
    fn_1_28A80(&kart->part[0], 1);
    fn_1_28A80(&kart->part[1], 1);
    fn_1_28A80(&kart->part[2], 1);
    fn_1_28A80(&kart->part[3], 1);
    fn_1_28A80(&kart->part[4], 1);
    fn_1_28A80(&kart->part[5], 1);
    fn_1_28A80(&kart->part[6], 1);
    fn_1_294A0(&kart->part[0]);
    fn_1_294A0(&kart->part[1]);
    fn_1_294A0(&kart->part[2]);
    fn_1_294A0(&kart->part[3]);
    fn_1_294A0(&kart->part[4]);
    fn_1_294A0(&kart->part[5]);
    fn_1_294A0(&kart->part[6]);
}

/* Body hit animation: plays the body motion once from the start. */
void fn_1_DA48(M725KART *kart)
{
    fn_1_28A80(&kart->part[0], 0x40000001);
    fn_1_28A80(&kart->part[0], 0x40000040);
    fn_1_28A80(&kart->part[0], 0x40000002);
    fn_1_298FC(&kart->part[0], 0.0f);
}

/* Places the kart: body at pos facing rotY, the six wheels at their offsets (wider track when unk0 == 1), front
   four wheels steered. A damaged kart (unk0) smokes now and then and its parts sit askew. */
void fn_1_DAB4(M725KART *k, Vec *pos, f32 rotY)
{
    struct { Vec v[2][6]; } ofs = { {
        { { 85.0f, 37.5f, 105.0f }, { -85.0f, 37.5f, 105.0f }, { 85.0f, 37.5f, 25.0f }, { -85.0f, 37.5f, 25.0f },
          { 85.0f, 37.5f, -55.0f }, { -85.0f, 37.5f, -55.0f } },
        { { 95.0f, 37.5f, 105.0f }, { -95.0f, 37.5f, 105.0f }, { 95.0f, 37.5f, 25.0f }, { -95.0f, 37.5f, 25.0f },
          { 95.0f, 37.5f, -55.0f }, { -95.0f, 37.5f, -55.0f } },
    } };
    Mtx m;
    Vec *src0;
    Vec *src1;
    Vec *src2;
    Vec *src3;
    Vec *src4;
    Vec *src5;

    PSMTXRotRad(m, 'y', 0.017453292f * rotY);
    k->pos[0].x = pos->x;
    k->pos[0].y = pos->y;
    k->pos[0].z = pos->z;
    src0 = &ofs.v[(u8)(k->unk0 == (u8)1)][0];
    PSMTXMultVec(m, src0, &k->pos[1]);
    src1 = &ofs.v[(u8)(k->unk0 == (u8)1)][1];
    PSMTXMultVec(m, src1, &k->pos[2]);
    src2 = &ofs.v[(u8)(k->unk0 == (u8)1)][2];
    PSMTXMultVec(m, src2, &k->pos[3]);
    src3 = &ofs.v[(u8)(k->unk0 == (u8)1)][3];
    PSMTXMultVec(m, src3, &k->pos[4]);
    src4 = &ofs.v[(u8)(k->unk0 == (u8)1)][4];
    PSMTXMultVec(m, src4, &k->pos[5]);
    src5 = &ofs.v[(u8)(k->unk0 == (u8)1)][5];
    PSMTXMultVec(m, src5, &k->pos[6]);
    PSVECAdd(&k->pos[0], &k->pos[1], &k->pos[1]);
    PSVECAdd(&k->pos[0], &k->pos[2], &k->pos[2]);
    PSVECAdd(&k->pos[0], &k->pos[3], &k->pos[3]);
    PSVECAdd(&k->pos[0], &k->pos[4], &k->pos[4]);
    PSVECAdd(&k->pos[0], &k->pos[5], &k->pos[5]);
    PSVECAdd(&k->pos[0], &k->pos[6], &k->pos[6]);
    k->rot[0].x = 0.0f;
    k->rot[0].y = 0.0f;
    k->rot[0].z = 0.0f;
    k->rot[1].x = 0.0f;
    k->rot[1].y = 0.0f;
    k->rot[1].z = 0.0f;
    k->rot[2].x = 0.0f;
    k->rot[2].y = 0.0f;
    k->rot[2].z = 0.0f;
    k->rot[3].x = 0.0f;
    k->rot[3].y = 0.0f;
    k->rot[3].z = 0.0f;
    k->rot[4].x = 0.0f;
    k->rot[4].y = 0.0f;
    k->rot[4].z = 0.0f;
    k->rot[5].x = 0.0f;
    k->rot[5].y = 0.0f;
    k->rot[5].z = 0.0f;
    k->rot[6].x = 0.0f;
    k->rot[6].y = 0.0f;
    k->rot[6].z = 0.0f;
    k->rot[0].y = k->rot[5].y = k->rot[6].y = rotY;
    k->rot[1].y = k->steer + rotY;
    k->rot[2].y = k->steer + rotY;
    k->rot[3].y = k->steer + rotY;
    k->rot[4].y = k->steer + rotY;
    if (k->unk0 != 0) {
        if ((s32)(fn_1_2B16C() & 15) == 0) { /* signed compare: this source file saw the random helper as int */
            M725FX *fx = fn_1_1B910(sizeof(M725FX));

            if (fx != 0) {
                fx = fn_1_62E0(fx, &k->pos[0]);
            }
        }
        k->rot[0].z = 10.0f;
        k->rot[1].z = k->rot[3].z = k->rot[5].z = 15.0f;
        k->rot[2].z = k->rot[4].z = k->rot[6].z = -15.0f;
    }
}

#pragma dont_inline off
/* Kart part blown off: flies away from center (three times the offset plus a random -300..0 spread, a random
   upward kick, then 4000 units a second up), spinning at random -250..250 degrees a second. vel and spin are per
   frame. */
void fn_1_DF44(Vec *pos, Vec *center, Vec *vel, Vec *spin)
{
    f32 sv;
    f32 ss;

    PSVECSubtract(pos, center, vel);
    PSVECScale(vel, vel, 3.0f);
    vel->x += 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    vel->z += 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    vel->y = 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    spin->x = 500.0 * fn_1_2B1F0() - 250.0;
    spin->y = 500.0 * fn_1_2B1F0() - 250.0;
    spin->z = 500.0 * fn_1_2B1F0() - 250.0;
    sv = 1.0 / fn_1_111C(1.0f);
    PSVECScale(vel, vel, sv);
    ss = 1.0 / fn_1_111C(1.0f);
    PSVECScale(spin, spin, ss);
    vel->y += 4000.0f / fn_1_111C(1.5f);
}

/* MATCH HACK */
static void M725_KartBlowOff(Vec *pos, Vec *center, Vec *vel, Vec *spin)
{
    f32 ss;
    f32 sv;

    PSVECSubtract(pos, center, vel);
    PSVECScale(vel, vel, 3.0f);
    vel->x += 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    vel->z += 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    vel->y = 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    spin->x = 500.0 * fn_1_2B1F0() - 250.0;
    spin->y = 500.0 * fn_1_2B1F0() - 250.0;
    spin->z = 500.0 * fn_1_2B1F0() - 250.0;
    sv = 1.0 / fn_1_111C(1.0f);
    PSVECScale(vel, vel, sv);
    ss = 1.0 / fn_1_111C(1.0f);
    PSVECScale(spin, spin, ss);
    vel->y += 4000.0f / fn_1_111C(1.5f);
}

/* Knocks the kart out: blows every part away from the body and stops the part motions. */
void fn_1_E198(M725KART *k)
{
    fn_1_29598(&k->part[0]);
    fn_1_29598(&k->part[1]);
    fn_1_29598(&k->part[2]);
    fn_1_29598(&k->part[3]);
    fn_1_29598(&k->part[4]);
    fn_1_29598(&k->part[5]);
    fn_1_29598(&k->part[6]);
    M725_KartBlowOff(&k->pos[0], &k->pos[0], &k->vel[0], &k->spin[0]);
    M725_KartBlowOff(&k->pos[1], &k->pos[0], &k->vel[1], &k->spin[1]);
    M725_KartBlowOff(&k->pos[2], &k->pos[0], &k->vel[2], &k->spin[2]);
    M725_KartBlowOff(&k->pos[3], &k->pos[0], &k->vel[3], &k->spin[3]);
    M725_KartBlowOff(&k->pos[4], &k->pos[0], &k->vel[4], &k->spin[4]);
    M725_KartBlowOff(&k->pos[5], &k->pos[0], &k->vel[5], &k->spin[5]);
    M725_KartBlowOff(&k->pos[6], &k->pos[0], &k->vel[6], &k->spin[6]);
    printf("Car::%f %f %f\n", k->vel[0].x, k->vel[0].y, k->vel[0].z);
}
#pragma dont_inline reset

/* rot += add, each angle wrapped back into -180..180. */
void fn_1_F0C8(Vec *rot, Vec *add)
{
    PSVECAdd(rot, add, rot);
    if (rot->x > 180.0f) {
        rot->x -= 360.0f;
    }
    if (rot->y > 180.0f) {
        rot->y -= 360.0f;
    }
    if (rot->z > 180.0f) {
        rot->z -= 360.0f;
    }
    if (rot->x < -180.0f) {
        rot->x += 360.0f;
    }
    if (rot->y < -180.0f) {
        rot->y += 360.0f;
    }
    if (rot->z < -180.0f) {
        rot->z += 360.0f;
    }
}

/* Knocked-out kart: the parts fly and spin until they are 5000 units up, then the kart hides. Leaves a trail of
   smoke behind. */
void fn_1_F224(M725KART *k)
{
    if (k->pos[0].y > 5000.0f) {
        k->unk0 = 1;
        k->hidden = 1;
        fn_1_28A48(&k->part[0], 1);
        fn_1_28A48(&k->part[1], 1);
        fn_1_28A48(&k->part[2], 1);
        fn_1_28A48(&k->part[3], 1);
        fn_1_28A48(&k->part[4], 1);
        fn_1_28A48(&k->part[5], 1);
        fn_1_28A48(&k->part[6], 1);
    } else {
        PSVECAdd(&k->pos[0], &k->vel[0], &k->pos[0]);
        PSVECAdd(&k->pos[1], &k->vel[1], &k->pos[1]);
        PSVECAdd(&k->pos[2], &k->vel[2], &k->pos[2]);
        PSVECAdd(&k->pos[3], &k->vel[3], &k->pos[3]);
        PSVECAdd(&k->pos[4], &k->vel[4], &k->pos[4]);
        PSVECAdd(&k->pos[5], &k->vel[5], &k->pos[5]);
        PSVECAdd(&k->pos[6], &k->vel[6], &k->pos[6]);
        M725_ADD_ANGLES(&k->rot[0], &k->spin[0]);
        M725_ADD_ANGLES(&k->rot[1], &k->spin[1]);
        M725_ADD_ANGLES(&k->rot[2], &k->spin[2]);
        M725_ADD_ANGLES(&k->rot[3], &k->spin[3]);
        M725_ADD_ANGLES(&k->rot[4], &k->spin[4]);
        M725_ADD_ANGLES(&k->rot[5], &k->spin[5]);
        M725_ADD_ANGLES(&k->rot[6], &k->spin[6]);
        {
            M725FX *fx = fn_1_1B910(sizeof(M725FX));

            if (fx != 0) {
                fx = fn_1_5B80(fx, &k->pos[0]);
            }
        }
    }
}

/* Places the kart models (hidden on odd blink frames or while hidden). */
void fn_1_FBB8(M725KART *kart, s32 volatile blink)
{
    if ((blink & 1) || kart->hidden != 0) {
        fn_1_28A48(&kart->part[0], 1);
        fn_1_28A48(&kart->part[1], 1);
        fn_1_28A48(&kart->part[2], 1);
        fn_1_28A48(&kart->part[3], 1);
        fn_1_28A48(&kart->part[4], 1);
        fn_1_28A48(&kart->part[5], 1);
        fn_1_28A48(&kart->part[6], 1);
    } else {
        fn_1_28A80(&kart->part[0], 1);
        fn_1_28A80(&kart->part[1], 1);
        fn_1_28A80(&kart->part[2], 1);
        fn_1_28A80(&kart->part[3], 1);
        fn_1_28A80(&kart->part[4], 1);
        fn_1_28A80(&kart->part[5], 1);
        fn_1_28A80(&kart->part[6], 1);
    }
    fn_1_28BF8(&kart->part[0], &kart->rot[0]);
    fn_1_28B68(&kart->part[0], &kart->pos[0]);
    fn_1_28BF8(&kart->part[1], &kart->rot[1]);
    fn_1_28B68(&kart->part[1], &kart->pos[1]);
    fn_1_28BF8(&kart->part[2], &kart->rot[2]);
    fn_1_28B68(&kart->part[2], &kart->pos[2]);
    fn_1_28BF8(&kart->part[3], &kart->rot[3]);
    fn_1_28B68(&kart->part[3], &kart->pos[3]);
    fn_1_28BF8(&kart->part[4], &kart->rot[4]);
    fn_1_28B68(&kart->part[4], &kart->pos[4]);
    fn_1_28BF8(&kart->part[5], &kart->rot[5]);
    fn_1_28B68(&kart->part[5], &kart->pos[5]);
    fn_1_28BF8(&kart->part[6], &kart->rot[6]);
    fn_1_28B68(&kart->part[6], &kart->pos[6]);
}

#pragma dont_inline off
/* COM: flat direction toward the AI target point. Returns 1 (and a zero dir) once within 25 units of it. */
u8 fn_1_FD54(M725PLAYER *thisP, Vec *dir)
{
    dir->x = thisP->aiTarget.x - thisP->pos.x;
    dir->z = thisP->aiTarget.z - thisP->pos.z;
    dir->y = 0.0f;
    if (fabs(dir->x) < 25.0 && fabs(dir->z) < 25.0) {
        dir->x = 0.0f;
        dir->y = 0.0f;
        dir->z = 0.0f;
        return 1;
    }
    PSVECNormalize(dir, dir);
    return 0;
}
#pragma dont_inline reset

/* Whether target lies within about 41 degrees of the player's heading. */
u8 fn_1_FEA0(M725PLAYER *thisP, Vec *target)
{
    f32 ang = (3.141592653589793 * thisP->rotY) / 180.0;
    f32 dot;
    f64 s;
    f64 c;
    Vec fwd;
    Vec to;

    c = cos(ang);
    s = sin(ang);
    fwd.x = s;
    fwd.y = 0.0f;
    fwd.z = c;
    to.x = target->x - thisP->pos.x;
    to.z = target->z - thisP->pos.z;
    to.y = 0.0f;
    PSVECNormalize(&to, &to);
    dot = PSVECDotProduct(&fwd, &to);
    if (dot < 0.75f) {
        return 0;
    }
    return 1;
}

/* Whether target lies within about 8 degrees of the player's heading (aimed). */
u8 fn_1_FFE0(M725PLAYER *thisP, Vec *target)
{
    f32 ang = (3.141592653589793 * thisP->rotY) / 180.0;
    f32 dot;
    f64 s;
    f64 c;
    Vec fwd;
    Vec to;

    c = cos(ang);
    s = sin(ang);
    fwd.x = s;
    fwd.y = 0.0f;
    fwd.z = c;
    to.x = target->x - thisP->pos.x;
    to.z = target->z - thisP->pos.z;
    to.y = 0.0f;
    PSVECNormalize(&to, &to);
    dot = PSVECDotProduct(&fwd, &to);
    if (dot < 0.99f) {
        return 0;
    }
    return 1;
}

#pragma dont_inline off
/* Hit: half a second of blinking and one life less. On the last life the player is knocked out (vehicle blown
   apart, character flies off) with a long rumble; otherwise a hit sound and a short rumble. */
void fn_1_10120(M725PLAYER *thisP)
{
    /* Defined in other source files of the original. */
    extern f64 fn_1_247C(f64 sec);
    extern void fn_1_9AC0(M725PLAYER *thisP);
    extern s32 fn_1_18AF8(u16 mask, s32 id, Vec *pos);
    extern void fn_1_E198(M725KART *kart);

    thisP->blink = fn_1_247C(0.5);
    thisP->life--;
    {
        void *box = thisP->scoreBox;

        fn_1_2EDEC(box);
    }
    if (thisP->life <= 0) {
        thisP->life = 0;
        thisP->unk88 = 1;
        thisP->blink = 0;
        thisP->hidden = 1;
        fn_1_9AC0(thisP);
        if (thisP->team == 0) {
            fn_1_18AF8(1, 0x5B6, &thisP->pos);
            fn_1_13824(thisP->tank);
        } else {
            fn_1_18AF8(1, 0x5BA, &thisP->pos);
            fn_1_E198(thisP->kart);
        }
        M784_SET_CB(thisP->state, lbl_1_data_358);
        thisP->vibBig = fn_1_247C(0.25);
    } else {
        if (thisP->team == 0) {
            fn_1_18AF8(1, 0x5B4, &thisP->pos);
        } else {
            fn_1_18AF8(1, 0x5B8, &thisP->pos);
        }
        thisP->vibSmall = fn_1_247C(0.25);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Keeps the player inside the arena circle (radius 1250 for the tank, 1320 for a kart). Returns 1 when it was
   pushed back. */
u8 fn_1_102A8(M725PLAYER *thisP, s32 team)
{
    f64 r = 1320.0;
    f64 x;
    f64 z;
    f64 sq;
    f64 d;

    if (team == 0) {
        r = 1250.0;
    }
    x = thisP->pos.x;
    z = thisP->pos.z;
    sq = x * x + z * z;
    if (sq > r * r) {
        d = sqrt(sq);
        thisP->pos.x = r * x / d;
        thisP->pos.z = r * z / d;
        return 1;
    }
    return 0;
}
#pragma dont_inline reset

/* Input while playing: the stick direction (x, -y) and A to fire for a human, the AI for a COM. Nothing before the
   game starts. Returns whether to fire. */
u8 fn_1_104B8(M725PLAYER *thisP, Vec *dir)
{
    u8 fire;
    f64 x;
    f64 y;

    dir->x = 0.0f;
    dir->y = 0.0f;
    dir->z = 0.0f;
    fire = 0;
    if (fn_1_27888() != 2) {
        return fire;
    }
    x = lbl_1_rodata_5E0;
    y = lbl_1_rodata_5E0;
    if (thisP->pad < 0) {
        if (thisP->team == 0) {
            fire = fn_1_11B6C(thisP, dir);
        } else {
            fire = fn_1_C0A4(thisP, dir);
        }
    } else {
        x = HuPadStkXf[thisP->pad];
        y = HuPadStkYf[thisP->pad];
        dir->x = x;
        dir->y = 0.0f;
        dir->z = -y;
        if (HuPadBtnDown[thisP->pad] & PAD_BUTTON_A) {
            fire = 1;
        }
    }
    return fire;
}

#pragma dont_inline off
/* Push between two players closer than minDist: each is moved half the overlap away from the other (outA/outB, xz
   only). Returns 0 with zero pushes when they are far enough apart or exactly on top of each other. */
u8 fn_1_10634(M725PLAYER *thisP, f64 minDist, Vec *a, Vec *b, Vec *outA, Vec *outB)
{
    f64 md = minDist;
    f64 dx = b->x - a->x;
    f64 dz = b->z - a->z;
    f64 dist = sqrt(dx * dx + dz * dz);

    if (dist >= md || 0.0 == dist) {
        outA->x = 0.0f;
        outA->y = 0.0f;
        outA->z = 0.0f;
        outB->x = 0.0f;
        outB->y = 0.0f;
        outB->z = 0.0f;
        return 0;
    } else {
        f64 mx = (b->x + a->x) / 2.0;
        f64 mz = (b->z + a->z) / 2.0;
        f64 kx = dx * md / dist;
        f64 kz = dz * md / dist;

        kx *= 0.5;
        kz *= 0.5;
        outA->x = mx - kx - a->x;
        outA->z = mz - kz - a->z;
        outB->x = mx + kx - b->x;
        outB->z = mz + kz - b->z;
        return 1;
    }
}

/* Collisions of a playing player: pushes apart from every other playing player (170 + 220 apart when the tank is
   involved, 340 between karts; the tank only gives way a fifth as much), then checks its three body circles against
   the item boxes. */
void fn_1_109D4(M725PLAYER *thisP)
{
    if (thisP->hidden == 0) {
        M725PLAYER *p = (M725PLAYER *)fn_1_981C();
        LNODE *end = fn_1_9840();
        u8 unused = 0;
        Mtx m;
        Vec pts[4]; /* the original frame holds four; only three are used */
        s32 i;
        f32 r;

        while ((LNODE *)p != end) {
            if (thisP != p && p->hidden == 0) {
                f64 minDist = 170.0;
                Vec pushA;
                Vec pushB;
                u8 hit;

                if (thisP->team == 0 || p->team == 0) {
                    minDist += 220.00000000000003;
                } else {
                    minDist *= 2.0;
                }
                hit = fn_1_10634(thisP, minDist, &thisP->pos, &p->pos, &pushA, &pushB);
                if (thisP->team == 0) {
                    PSVECScale(&pushA, &pushA, 0.2f);
                    PSVECScale(&pushB, &pushB, 1.8f);
                } else if (p->team == 0) {
                    PSVECScale(&pushA, &pushA, 1.8f);
                    PSVECScale(&pushB, &pushB, 0.2f);
                }
                thisP->pos.x += pushA.x;
                thisP->pos.z += pushA.z;
                p->pos.x += pushB.x;
                p->pos.z += pushB.z;
            }
            p = (M725PLAYER *)M725_ListNext(&p->node);
        }
        PSMTXRotRad(m, 'y', 0.017453292f * thisP->rotY);
        for (i = 0; i < 3; i++) {
            const Vec *src = &lbl_1_rodata_638[(u8)(thisP->team != 0)][i];

            PSMTXMultVec(m, src, &pts[i]);
        }
        r = thisP->team == 0 ? 165.0f : 116.0f;
        fn_1_16B88(&thisP->pos, pts, r);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Hit test of a kart shell at pos (fired by player shooter): the tank is hit within 155 units (an explosion, and
   damage unless it is blinking); another kart within 116 units stops the shell without damage. Returns whether the
   shell hit something. */
u8 fn_1_10F80(Vec *pos, s32 volatile shooter)
{
    extern M725FX *fn_1_4770(M725FX *fx, Vec *pos); /* another source file of the original */
    M725PLAYER *p = (M725PLAYER *)fn_1_981C();
    LNODE *end = fn_1_9840();
    u8 hit = 0;

    while ((LNODE *)p != end) {
        if (p->unk88 == 0) {
            f64 dx = p->pos.x - pos->x;
            f64 dz = p->pos.z - pos->z;
            f64 dist = sqrt(dx * dx + dz * dz);

            if (p->team == 0) {
                if (dist < 155.0) {
                    hit = 1;
                    if (p->blink == 0) {
                        M725FX *fx = fn_1_1B910(sizeof(M725FX));

                        if (fx != 0) {
                            fx = fn_1_4770(fx, pos);
                        }
                        (void)fx; // MATCH HACK
                        fn_1_10120(p);
                    }
                }
            } else if (shooter != p->playerNo && dist < 116.0) {
                hit = 1;
            }
        }
        p = (M725PLAYER *)M725_ListNext(&p->node);
    }
    return hit;
}

/* Hit test of a tank shell at pos: every kart within 116 units is hit (an explosion, and damage unless it is
   blinking). Returns whether the shell hit something. */
u8 fn_1_113C0(Vec *pos)
{
    extern M725FX *fn_1_4770(M725FX *fx, Vec *pos); /* another source file of the original */
    M725PLAYER *p = (M725PLAYER *)fn_1_981C();
    LNODE *end = fn_1_9840();
    u8 hit = 0;

    while ((LNODE *)p != end) {
        if (p->unk88 == 0 && p->team != 0) {
            f64 dx = p->pos.x - pos->x;
            f64 dz = p->pos.z - pos->z;
            f64 dist = sqrt(dx * dx + dz * dz);

            if (dist < 116.0) {
                hit = 1;
                if (p->blink == 0) {
                    M725FX *fx = fn_1_1B910(sizeof(M725FX));

                    if (fx != 0) {
                        fx = fn_1_4770(fx, pos);
                    }
                    (void)fx; // MATCH HACK
                    fn_1_10120(p);
                }
            }
        }
        p = (M725PLAYER *)M725_ListNext(&p->node);
    }
    return hit;
}
#pragma dont_inline reset

/* Static initializer: timing constants (unused copies). */
void fn_1_117D0(void)
{
    lbl_1_bss_1A0 = fn_1_23F8(2);
    lbl_1_bss_1A4 = 210;
    lbl_1_bss_1A8 = 210;
}

/* Solo player init: ten lives. */
void fn_1_11820(void *player)
{
    ((M725PLAYER *)player)->life = 10;
}

#pragma dont_inline off
/* Tank COM decision: picks a behaviour from the difficulty table; for modes 0 and 1 also a random target point up
   to 1300 units away and a short hold time, otherwise a hold time of 1-3 seconds. */
void fn_1_1182C(M725PLAYER *thisP)
{
    thisP->aiMode = lbl_1_data_368[thisP->dif][fn_1_2B16C() & 15];
    if (thisP->aiMode < 2) {
        Vec v = { 0.0f, 0.0f, 0.0f };
        Mtx m;

        v.z = 100.0f * (13.0f * fn_1_2B1F0());
        PSMTXRotRad(m, 'y', 0.017453292f * (360.0f * fn_1_2B1F0() - 180.0f));
        PSMTXMultVec(m, &v, &thisP->aiTarget);
    }
    if (thisP->aiMode < 2) {
        thisP->aiTimer = fn_1_247C(0.2) + fn_1_2B1F0() * fn_1_111C(0.5f);
    } else {
        thisP->aiTimer = fn_1_247C(1.0) + fn_1_2B1F0() * fn_1_111C(2.0f);
    }
}

/* Tank COM: the playing kart closest to straight ahead. Returns 0 when there is none. */
u8 fn_1_119C4(M725PLAYER *thisP, Vec *out)
{
    M725PLAYER *p = (M725PLAYER *)fn_1_981C();
    LNODE *end = fn_1_9840();
    f32 best = -1.0f;
    u8 found = 0;

    while ((LNODE *)p != end) {
        if (p->team != 0 && p->hidden == 0) {
            f32 ang = (3.141592653589793 * thisP->rotY) / 180.0;
            Vec fwd;
            Vec to;
            f32 dot;

            M725_VecInit(&fwd, sin(ang), 0.0f, cos(ang));
            to.x = p->pos.x - thisP->pos.x;
            to.z = p->pos.z - thisP->pos.z;
            to.y = 0.0f;
            PSVECNormalize(&to, &to);
            dot = PSVECDotProduct(&fwd, &to);
            if (dot > best) {
                best = dot;
                M725_VecSet(out, &p->pos);
                found = 1;
            }
        }
        p = (M725PLAYER *)M725_ListNext(&p->node);
    }
    return found;
}

/* Tank COM (returns whether to fire). Re-decides when the hold time runs out, looks for the kart most straight
   ahead and fires now and then (1 in 32 frames on the easiest level, else 1 in 8):
   mode 1: fires (only when facing it above level 2) and re-decides; 2: drives at the kart and re-decides after
   firing at it; 3: drives at the kart, firing when facing it; 4: turns until aimed exactly at the kart, circling
   it 120 degrees off while not, firing when facing it; 0: drives to the random target point. Speed 0.7-1.0 by
   level. */
#pragma cplusplus on
extern "C" {
u8 fn_1_11B6C(M725PLAYER *self, Vec *dir)
{
    u8 fire;
    Vec target;
    u8 move;
    bool shoot;
    f32 ang;
    f32 speed;
    extern u8 fn_1_FD54(M725PLAYER *self, Vec *dir);
    extern f32 fn_1_13F4(f64 a, f64 b);

    if (--self->aiTimer < 0) {
        fn_1_1182C(self);
    }
    fire = 0;
    fn_1_119C4(self, &target);
    move = 1;
    shoot = 0;
    if (self->dif == 0) {
        shoot = (fn_1_2B16C() & 31) == 0;
    } else {
        shoot = (fn_1_2B16C() & 7) == 0;
    }
    switch (self->aiMode) {
        case 0:
            break;
        case 1:
            if (shoot) {
                if (self->dif > 2) {
                    if (fn_1_FEA0(self, &target)) {
                        fire = 1;
                        fn_1_1182C(self);
                    }
                } else {
                    fire = 1;
                    fn_1_1182C(self);
                }
            }
            break;
        case 2:
            M725_VecSet(&self->aiTarget, &target);
            if (shoot && fn_1_FEA0(self, &target)) {
                fire = 1;
                fn_1_1182C(self);
            }
            break;
        case 3:
            M725_VecSet(&self->aiTarget, &target);
            if (shoot && fn_1_FEA0(self, &target)) {
                fire = 1;
            }
            break;
        case 4:
            M725_VecSet(&self->aiTarget, &target);
            if (shoot && fn_1_FEA0(self, &target)) {
                fire = 1;
            }
            if (!fn_1_FFE0(self, &target)) {
                u8 unused = fn_1_FD54(self, dir);
                f32 a;
                Mtx m;

                ang = 180.0 * (atan2(dir->x, dir->z) / 3.141592653589793);
                a = fn_1_13F4(ang, self->rotY);
                if (a < 0.0f) {
                    a = self->rotY - 120.0f;
                    if (a < -180.0f) {
                        a += 360.0f;
                    }
                } else {
                    a = 120.0f + self->rotY;
                    if (a > 180.0f) {
                        a -= 360.0f;
                    }
                }
                PSMTXRotRad(m, 'Y', 0.017453292f * a);
                PSMTXMultVec(m, &lbl_1_rodata_71C, dir);
            }
            move = 0;
            break;
    }
    if (move) {
        u8 arrived = fn_1_FD54(self, dir);

        if (arrived && self->dif == 3) {
            fn_1_1182C(self);
        }
    }
    speed = lbl_1_rodata_728[self->dif];
    PSVECScale(dir, dir, speed);
    return fire;
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_12748 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_12748(void *player)
{
}

/* fn_1_1274C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_1274C(void *player)
{
}

/* fn_1_12750 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_12750(void *player)
{
}

/* Tank shot: when the reload is over, fires a shell from the barrel, recoils the barrel and shows a muzzle
   flash. */
void fn_1_12754(M725PLAYER *thisP)
{
    if (thisP->unkC8 == 0) {
        static const Vec muzzle = { 0.0f, 120.0f, 260.0f };
        Vec pos;
        Mtx m;

        thisP->shotWait = 0;
        thisP->unkC8 = fn_1_247C(0.3);
        PSMTXRotRad(m, 'y', 0.017453292f * thisP->rotY);
        PSMTXMultVec(m, &muzzle, &pos);
        PSVECAdd(&thisP->pos, &pos, &pos);
        {
            M725STAGE *stage = lbl_1_bss_44;
            M725STAGE *stage2 = stage;

            fn_1_2768(stage2, &pos, thisP->rotY);
        }
        fn_1_1320C(thisP->tank);
        {
            M725FX *fx = fn_1_1B910(sizeof(M725FX));

            if (fx != 0) {
                fx = fn_1_4160(fx, &pos);
            }
        }
    }
}

/* Tank driving: turns toward the stick direction (at most 5 degrees a frame) and drives forward only (never
   backward) by the part of the stick along the heading, half speed at the arena edge; the treads run with the
   turn and the speed. With the stick idle the engine sound stops and the lean settles. */
void fn_1_12858(M725PLAYER *thisP, Vec *dir)
{
    thisP->unk74 = PSVECMag(dir);
    if (thisP->atEdge != 0) {
        thisP->unk74 *= 0.5f;
    }
    if (thisP->unk74 < 0.01f) {
        fn_1_9AC0(thisP);
        thisP->lean += -thisP->lean / fn_1_111C(0.1f);
    } else {
        f32 turn;
        f32 ang;
        f64 s;
        f64 c;
        Vec fwd;
        Vec step;
        f32 dot;
        f32 speed;
        f32 right;
        f32 left;

        fn_1_9A28(thisP);
        thisP->unk14 = 180.0 * (atan2(dir->x, dir->z) / 3.141592653589793);
        turn = fn_1_14AC(thisP->unk14, thisP->rotY, 5.0f);
        thisP->rotY += turn;
        thisP->lean += (turn - thisP->lean) / fn_1_111C(0.1f);
        ang = (3.141592653589793 * thisP->rotY) / 180.0;
        c = cos(ang);
        s = sin(ang);
        fwd.x = s;
        fwd.y = 0.0f;
        fwd.z = c;
        dot = PSVECDotProduct(&fwd, dir);
        speed = 0.0f;
        if (dot > 0.0f) {
            speed = 7.0f;
            speed *= 1.6666666666666667 * dot;
            PSVECScale(&fwd, &step, speed *= thisP->unk74);
            PSVECAdd(&step, &thisP->pos, &thisP->pos);
        }
        right = turn / 200.0f;
        left = -turn / 200.0f;
        right += speed / 500.0f;
        left += speed / 500.0f;
        fn_1_12F20(thisP->tank, left, right);
    }
}

/* Tank ctor: hull, four tread models (stopped motions) and the turret. */
void *fn_1_12B4C(M725TANK *t)
{
    t->unk0 = 0;
    t->hidden = 0;
    fn_1_2859C(&t->part[0], 0x670005);
    fn_1_2859C(&t->part[1], 0x67000A);
    fn_1_2859C(&t->part[2], 0x67000B);
    fn_1_2859C(&t->part[3], 0x67000C);
    fn_1_2859C(&t->part[4], 0x67000D);
    t->tread[0].time[0] = 0.0f;
    t->tread[0].time[1] = 0.0f;
    t->tread[1].time[0] = 0.0f;
    t->tread[1].time[1] = 0.0f;
    fn_1_28DDC(&t->part[0], 2);
    fn_1_28E14(&t->part[0], 1);
    fn_1_294A0(&t->part[0]);
    fn_1_28DDC(&t->part[1], 2);
    fn_1_28E14(&t->part[1], 1);
    fn_1_28A48(&t->part[1], 0x40000001);
    fn_1_28A48(&t->part[1], 0x40000040);
    fn_1_28A80(&t->part[1], 0x40000002);
    fn_1_294A0(&t->part[1]);
    fn_1_28DDC(&t->part[2], 2);
    fn_1_28E14(&t->part[2], 1);
    fn_1_294A0(&t->part[2]);
    fn_1_28A48(&t->part[2], 0x40000001);
    fn_1_28A48(&t->part[2], 0x40000040);
    fn_1_28A80(&t->part[2], 0x40000002);
    fn_1_28DDC(&t->part[3], 2);
    fn_1_28E14(&t->part[3], 1);
    fn_1_28A48(&t->part[3], 0x40000001);
    fn_1_28A48(&t->part[3], 0x40000040);
    fn_1_28A80(&t->part[3], 0x40000002);
    fn_1_294A0(&t->part[3]);
    fn_1_28DDC(&t->part[4], 2);
    fn_1_28E14(&t->part[4], 1);
    fn_1_294A0(&t->part[4]);
    fn_1_28A48(&t->part[4], 0x40000001);
    fn_1_28A48(&t->part[4], 0x40000040);
    fn_1_28A80(&t->part[4], 0x40000002);
    fn_1_294A0(&t->part[4]);
    t->tread[0].len[0] = fn_1_29B08(&t->part[1]);
    t->tread[0].len[1] = fn_1_29B08(&t->part[2]);
    t->tread[1].len[0] = fn_1_29B08(&t->part[3]);
    t->tread[1].len[1] = fn_1_29B08(&t->part[4]);
    t->pos[0].x = 0.0f;
    t->pos[0].y = 0.0f;
    t->pos[0].z = 0.0f;
    t->pos[1].x = 0.0f;
    t->pos[1].y = 0.0f;
    t->pos[1].z = 0.0f;
    t->pos[2].x = 0.0f;
    t->pos[2].y = 0.0f;
    t->pos[2].z = 0.0f;
    t->rot[0].x = 0.0f;
    t->rot[0].y = 0.0f;
    t->rot[0].z = 0.0f;
    t->rot[1].x = 0.0f;
    t->rot[1].y = 0.0f;
    t->rot[1].z = 0.0f;
    t->rot[2].x = 0.0f;
    t->rot[2].y = 0.0f;
    t->rot[2].z = 0.0f;
    return t;
}

#pragma dont_inline off
#pragma dont_inline off
/* t + dt wrapped into 0..1. */
f32 fn_1_12ED0(f32 t, f32 dt)
{
    t += dt;
    if (t > 1.0f) {
        t -= 1.0f;
    }
    if (t < 0.0f) {
        t += 1.0f;
    }
    return t;
}

/* Advances the tread animations (left/right speed). */
void fn_1_12F20(M725TANK *tank, f32 left, f32 right)
{
    tank->tread[0].time[0] = fn_1_12ED0(tank->tread[0].time[0], left);
    tank->tread[0].time[1] = fn_1_12ED0(tank->tread[0].time[1], right);
    tank->tread[1].time[0] = fn_1_12ED0(tank->tread[1].time[0], left);
    tank->tread[1].time[1] = fn_1_12ED0(tank->tread[1].time[1], right);
}
#pragma dont_inline reset
#pragma dont_inline reset

/* Hides the tank. */
void fn_1_1310C(M725TANK *tank)
{
    tank->hidden = 1;
    fn_1_28A48(&tank->part[0], 1);
    fn_1_28A48(&tank->part[1], 1);
    fn_1_28A48(&tank->part[2], 1);
    fn_1_28A48(&tank->part[3], 1);
    fn_1_28A48(&tank->part[4], 1);
}

/* Shows the tank again and resets its parts. */
void fn_1_13178(M725TANK *tank)
{
    tank->hidden = 0;
    fn_1_28A80(&tank->part[0], 1);
    fn_1_28A80(&tank->part[1], 1);
    fn_1_28A80(&tank->part[2], 1);
    fn_1_28A80(&tank->part[3], 1);
    fn_1_28A80(&tank->part[4], 1);
    fn_1_294A0(&tank->part[0]);
    fn_1_294A0(&tank->part[1]);
    fn_1_294A0(&tank->part[2]);
    fn_1_294A0(&tank->part[3]);
    fn_1_294A0(&tank->part[4]);
}

/* Hull hit animation: plays the hull motion once from the start. */
void fn_1_1320C(M725TANK *tank)
{
    fn_1_28A80(&tank->part[0], 0x40000001);
    fn_1_28A80(&tank->part[0], 0x40000040);
    fn_1_28A80(&tank->part[0], 0x40000002);
    fn_1_298FC(&tank->part[0], 0.0f);
}

/* Places the tank: every part at pos facing rotY. A damaged tank (unk0) smokes now and then and its treads come
   loose. */
/* Vector assignment that yields the destination, so assignments chain. */
static inline Vec *M725_VecAssign(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    return dst;
}

#pragma dont_inline off
void fn_1_13278(M725TANK *t, Vec *pos, f32 rotY)
{
    extern M725FX *fn_1_62E0(M725FX *fx, Vec *pos); /* another source file of the original */

    M725_VecAssign(&t->pos[0], M725_VecAssign(&t->pos[1], M725_VecAssign(&t->pos[2], M725_VecAssign(&t->pos[3], M725_VecAssign(&t->pos[4], pos)))));
    t->rot[0].x = 0.0f;
    t->rot[0].y = 0.0f;
    t->rot[0].z = 0.0f;
    t->rot[1].x = 0.0f;
    t->rot[1].y = 0.0f;
    t->rot[1].z = 0.0f;
    t->rot[2].x = 0.0f;
    t->rot[2].y = 0.0f;
    t->rot[2].z = 0.0f;
    t->rot[3].x = 0.0f;
    t->rot[3].y = 0.0f;
    t->rot[3].z = 0.0f;
    t->rot[4].x = 0.0f;
    t->rot[4].y = 0.0f;
    t->rot[4].z = 0.0f;
    t->rot[0].y = t->rot[1].y = t->rot[2].y = t->rot[3].y = t->rot[4].y = rotY;
    if (t->unk0 != 0) {
        if ((s32)(fn_1_2B16C() & 3) == 0) { /* signed compare, as in fn_1_DAB4 */
            M725FX *fx = fn_1_1B910(sizeof(M725FX));

            if (fx != 0) {
                fx = fn_1_62E0(fx, &t->pos[0]);
            }
        }
        t->pos[1].x += 40.0;
        t->pos[2].x -= 40.0;
        t->pos[1].y -= 15.0;
        t->pos[2].y -= 30.0;
        t->pos[3].x += 40.0;
        t->pos[4].x -= 40.0;
        t->pos[3].y -= 15.0;
        t->pos[4].y -= 30.0;
        t->rot[0].z = -10.0f;
        t->rot[1].z = 8.0f;
        t->rot[2].z = -20.0f;
        t->rot[3].z = 8.0f;
        t->rot[4].z = -20.0f;
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Tank part blown off: same as fn_1_DF44. */
void fn_1_135D0(Vec *pos, Vec *center, Vec *vel, Vec *spin)
{
    f32 sv;
    f32 ss;

    PSVECSubtract(pos, center, vel);
    PSVECScale(vel, vel, 3.0f);
    vel->x += 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    vel->z += 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    vel->y = 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    spin->x = 500.0 * fn_1_2B1F0() - 250.0;
    spin->y = 500.0 * fn_1_2B1F0() - 250.0;
    spin->z = 500.0 * fn_1_2B1F0() - 250.0;
    sv = 1.0 / fn_1_111C(1.0f);
    PSVECScale(vel, vel, sv);
    ss = 1.0 / fn_1_111C(1.0f);
    PSVECScale(spin, spin, ss);
    vel->y += 4000.0f / fn_1_111C(1.5f);
}

/* MATCH HACK */
static void M725_TankBlowOff(Vec *pos, Vec *center, Vec *vel, Vec *spin)
{
    f32 ss;
    f32 sv;

    PSVECSubtract(pos, center, vel);
    PSVECScale(vel, vel, 3.0f);
    vel->x += 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    vel->z += 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    vel->y = 100.0f * (3.0f * fn_1_2B1F0()) - 300.0f;
    spin->x = 500.0 * fn_1_2B1F0() - 250.0;
    spin->y = 500.0 * fn_1_2B1F0() - 250.0;
    spin->z = 500.0 * fn_1_2B1F0() - 250.0;
    sv = 1.0 / fn_1_111C(1.0f);
    PSVECScale(vel, vel, sv);
    ss = 1.0 / fn_1_111C(1.0f);
    PSVECScale(spin, spin, ss);
    vel->y += 4000.0f / fn_1_111C(1.5f);
}

/* Knocks the tank out: blows every part away from the body and stops the part motions. */
void fn_1_13824(M725TANK *t)
{
    M725_TankBlowOff(&t->pos[0], &t->pos[0], &t->vel[0], &t->spin[0]);
    M725_TankBlowOff(&t->pos[1], &t->pos[0], &t->vel[1], &t->spin[1]);
    M725_TankBlowOff(&t->pos[2], &t->pos[0], &t->vel[2], &t->spin[2]);
    M725_TankBlowOff(&t->pos[3], &t->pos[0], &t->vel[3], &t->spin[3]);
    M725_TankBlowOff(&t->pos[4], &t->pos[0], &t->vel[4], &t->spin[4]);
    fn_1_29598(&t->part[0]);
    fn_1_29598(&t->part[1]);
    fn_1_29598(&t->part[2]);
    fn_1_29598(&t->part[3]);
    fn_1_29598(&t->part[4]);
}
#pragma dont_inline reset

/* Same as fn_1_F0C8. */
void fn_1_142F0(Vec *rot, Vec *add)
{
    PSVECAdd(rot, add, rot);
    if (rot->x > 180.0f) {
        rot->x -= 360.0f;
    }
    if (rot->y > 180.0f) {
        rot->y -= 360.0f;
    }
    if (rot->z > 180.0f) {
        rot->z -= 360.0f;
    }
    if (rot->x < -180.0f) {
        rot->x += 360.0f;
    }
    if (rot->y < -180.0f) {
        rot->y += 360.0f;
    }
    if (rot->z < -180.0f) {
        rot->z += 360.0f;
    }
}

/* Knocked-out tank: the parts fly and spin until they are 5000 units up, then the tank hides. Leaves a trail of
   smoke behind. */
void fn_1_1444C(M725TANK *t)
{
    if (t->pos[0].y > 5000.0f) {
        t->unk0 = 1;
        t->hidden = 1;
        fn_1_28A48(&t->part[0], 1);
        fn_1_28A48(&t->part[1], 1);
        fn_1_28A48(&t->part[2], 1);
        fn_1_28A48(&t->part[3], 1);
        fn_1_28A48(&t->part[4], 1);
    } else {
        PSVECAdd(&t->pos[0], &t->vel[0], &t->pos[0]);
        PSVECAdd(&t->pos[1], &t->vel[1], &t->pos[1]);
        PSVECAdd(&t->pos[2], &t->vel[2], &t->pos[2]);
        PSVECAdd(&t->pos[3], &t->vel[3], &t->pos[3]);
        PSVECAdd(&t->pos[4], &t->vel[4], &t->pos[4]);
        M725_ADD_ANGLES(&t->rot[0], &t->spin[0]);
        M725_ADD_ANGLES(&t->rot[1], &t->spin[1]);
        M725_ADD_ANGLES(&t->rot[2], &t->spin[2]);
        M725_ADD_ANGLES(&t->rot[3], &t->spin[3]);
        M725_ADD_ANGLES(&t->rot[4], &t->spin[4]);
        {
            M725FX *fx0 = fn_1_1B910(sizeof(M725FX));

            if (fx0 != 0) {
                fx0 = fn_1_5B80(fx0, &t->pos[0]);
            }
        }
        {
            M725FX *fx1 = fn_1_1B910(sizeof(M725FX));

            if (fx1 != 0) {
                fx1 = fn_1_5B80(fx1, &t->pos[0]);
            }
        }
        {
            M725FX *fx2 = fn_1_1B910(sizeof(M725FX));

            if (fx2 != 0) {
                fx2 = fn_1_5B80(fx2, &t->pos[1]);
            }
        }
        {
            M725FX *fx3 = fn_1_1B910(sizeof(M725FX));

            if (fx3 != 0) {
                fx3 = fn_1_5B80(fx3, &t->pos[2]);
            }
        }
        {
            M725FX *fx4 = fn_1_1B910(sizeof(M725FX));

            if (fx4 != 0) {
                fx4 = fn_1_5B80(fx4, &t->pos[3]);
            }
        }
        {
            M725FX *fx5 = fn_1_1B910(sizeof(M725FX));

            if (fx5 != 0) {
                fx5 = fn_1_5B80(fx5, &t->pos[4]);
            }
        }
    }
}

/* Places the tank models and poses the treads (hidden on odd blink frames or while hidden). */
void fn_1_14BFC(M725TANK *tank, s32 volatile blink)
{
    f32 a;
    f32 b;

    if ((blink & 1) || tank->hidden != 0) {
        fn_1_28A48(&tank->part[0], 1);
        fn_1_28A48(&tank->part[1], 1);
        fn_1_28A48(&tank->part[2], 1);
        fn_1_28A48(&tank->part[3], 1);
        fn_1_28A48(&tank->part[4], 1);
    } else {
        fn_1_28A80(&tank->part[0], 1);
        fn_1_28A80(&tank->part[1], 1);
        fn_1_28A80(&tank->part[2], 1);
        fn_1_28A80(&tank->part[3], 1);
        fn_1_28A80(&tank->part[4], 1);
    }
    fn_1_28BF8(&tank->part[0], &tank->rot[0]);
    fn_1_28B68(&tank->part[0], &tank->pos[0]);
    fn_1_28BF8(&tank->part[1], &tank->rot[1]);
    fn_1_28B68(&tank->part[1], &tank->pos[1]);
    fn_1_28BF8(&tank->part[2], &tank->rot[2]);
    fn_1_28B68(&tank->part[2], &tank->pos[2]);
    fn_1_28BF8(&tank->part[3], &tank->rot[3]);
    fn_1_28B68(&tank->part[3], &tank->pos[3]);
    fn_1_28BF8(&tank->part[4], &tank->rot[4]);
    fn_1_28B68(&tank->part[4], &tank->pos[4]);
    a = tank->tread[0].time[0] * tank->tread[0].len[0];
    b = tank->tread[0].time[1] * tank->tread[0].len[1];
    fn_1_299A4(&tank->part[1], a, a);
    fn_1_298FC(&tank->part[1], a);
    fn_1_299A4(&tank->part[2], b, b);
    fn_1_298FC(&tank->part[2], b);
    a = tank->tread[1].time[0] * tank->tread[1].len[0];
    b = tank->tread[1].time[1] * tank->tread[1].len[1];
    fn_1_299A4(&tank->part[3], a, a);
    fn_1_298FC(&tank->part[3], a);
    fn_1_299A4(&tank->part[4], b, b);
    fn_1_298FC(&tank->part[4], b);
}

/* Item ctor: copy of the shared item model at pos, idle. */
void *fn_1_14DF8(M725ITEM *thisP, M784MODELREC *volatile src, Vec *pos, s32 volatile idx)
{
    LNODE *node = &thisP->node;

    fn_1_26C50((M782LNODE *)node);
    thisP->active = 1;
    thisP->pos = *pos;
    thisP->idx = idx;
    fn_1_2889C(&thisP->model, src);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_1BC);
    fn_1_28DDC(&thisP->model, 1);
    fn_1_28A48(&thisP->model, 0x4000);
    fn_1_28A48(&thisP->model, 0x40000002);
    fn_1_28A80(&thisP->model, 1);
    fn_1_28B68(&thisP->model, &thisP->pos);
    fn_1_294A0(&thisP->model);
    thisP->rot.x = thisP->rot.y = thisP->rot.z = 0.0f;
    thisP->kind = fn_1_2B16C();
    M784_SET_CB(thisP->state, lbl_1_data_468);
    return thisP;
}

#pragma dont_inline off
/* fn_1_14F30 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_14F30(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* Deletes every item, last first. */
void fn_1_14F88(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_1BC)) {
        LNODE *tmp = lbl_1_bss_1BC.prev;
        LNODE *tmp2 = tmp;
        M725ITEM *o = (M725ITEM *)tmp2;

        if (o != 0) {
            if (&o->model != 0) {
                if (&o->model != 0) {
                    fn_1_28A00(&o->model, -1);
                }
            }
            if (o != 0) {
                fn_1_26C5C(&o->node, 0);
            }
            fn_1_1BA10(o);
        }
    }
}

void fn_1_15074(void)
{
    fn_1_172FC(&lbl_1_bss_1BC, fn_1_150A4);
}

#pragma dont_inline on
/* Item update: runs the state, then syncs the model. */
void fn_1_150A4(register M725ITEM *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x8
        bl __ptmf_scall
        nop
    }
    fn_1_150E4(thisP);
}

void fn_1_150E4(M725ITEM *thisP)
{
    fn_1_28BF8(&thisP->model, &thisP->rot);
    fn_1_28B68(&thisP->model, &thisP->pos);
}

#pragma dont_inline reset
/* fn_1_15124 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_15124(void)
{
}

#pragma dont_inline off
/* Opens the item: plays its motion once and waits for the end. */
void fn_1_15128(M725ITEM *thisP)
{
    thisP->active = 0;
    fn_1_28A80(&thisP->model, 0x40000002);
    fn_1_28A80(&thisP->model, 0x40000001);
    fn_1_298FC(&thisP->model, 0.0f);
    M784_SET_CB(thisP->state, lbl_1_data_474);
}

/* Opening state: deletes the item when the motion ends. */
void fn_1_151C4(M725ITEM *thisP)
{
    if (fn_1_29D4C(&thisP->model)) {
        if (thisP != 0) {
            if (&thisP->model != 0) {
                if (&thisP->model != 0) {
                    fn_1_28A00(&thisP->model, -1);
                }
            }
            if (thisP != 0) {
                fn_1_26C5C(&thisP->node, 0);
            }
            fn_1_1BA10(thisP);
        }
    }
}

/* fn_1_15248 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_15248(void)
{
}

/* Game end: opens every item still standing. */
void fn_1_1524C(void)
{
    LNODE *end;
    LNODE *tmp = lbl_1_bss_1BC.next;
    LNODE *tmp2 = tmp;
    M725ITEM *it = (M725ITEM *)tmp2;

    end = &lbl_1_bss_1BC;

    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->active != 0) {
            fn_1_15128(it);
        }
        next = it->node.next;
        it = (M725ITEM *)next;
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Box (four corners relative to pos) against an item of radius 60 at center: pushes pos so that no corner is
   inside it (xz only). */
void fn_1_15328(Vec *pos, Vec *center, Vec *corners)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        f64 px = pos->x + corners[i].x;
        f64 pz = pos->z + corners[i].z;
        f64 dx = px - center->x;
        f64 dz = pz - center->z;
        f64 dist = sqrt(dx * dx + dz * dz);

        if (dist < 60.0 && dist > 0.0) {
            f64 nx = center->x + 60.0 * dx / dist;
            f64 nz = center->z + 60.0 * dz / dist;

            pos->x += nx - px;
            pos->z += nz - pz;
        }
    }
}

/* Box edge pos+a..pos+b against an item of radius 60 at center: pushes pos so that the nearest point of the edge
   is 60 away. */
void fn_1_15630(Vec *pos, Vec *a, Vec *b, Vec *center)
{
    Vec pa;
    Vec pb;
    Vec near;
    f64 t;
    extern f64 fn_1_1980(Vec *a, Vec *b, Vec *p, Vec *out); /* another source file of the original */

    PSVECAdd(pos, a, &pa);
    PSVECAdd(pos, b, &pb);
    t = fn_1_1980(&pa, &pb, center, &near);
    if (t < 0.0 || t > 60.0) {
        return;
    } else {
        f64 dx = near.x - center->x;
        f64 dz = near.z - center->z;
        f64 dist = sqrt(dx * dx + dz * dz);
        f64 nx = center->x + 60.0 * dx / dist;
        f64 nz = center->z + 60.0 * dz / dist;

        pos->x += nx - near.x;
        pos->z += nz - near.z;
    }
}

/* The four edges of the box against an item at center. */
void fn_1_15964(Vec *pos, Vec *center, Vec *corners)
{
    fn_1_15630(pos, &corners[0], &corners[1], center);
    fn_1_15630(pos, &corners[1], &corners[2], center);
    fn_1_15630(pos, &corners[2], &corners[3], center);
    fn_1_15630(pos, &corners[3], &corners[0], center);
}

/* Distance between two points on the floor plane. */
static inline f64 M725_DistXZ(Vec *a, Vec *b)
{
    f64 dx = a->x - b->x;
    f64 dz = a->z - b->z;

    return sqrt(dx * dx + dz * dz);
}

/* Box (four corners relative to pos) against every standing item within 400 units: corners, then edges. Unused. */
void fn_1_163B4(Vec *pos, Vec *corners)
{
    LNODE *end;
    LNODE *tmp = lbl_1_bss_1BC.next;
    LNODE *tmp2 = tmp;
    M725ITEM *it = (M725ITEM *)tmp2;

    end = &lbl_1_bss_1BC;

    while ((LNODE *)it != end) {
        if (it->active != 0) {
            if (M725_DistXZ(pos, &it->pos) < 400.0) {
                fn_1_15328(pos, &it->pos, corners);
                fn_1_15964(pos, &it->pos, corners);
            }
        }
        {
            LNODE *next = it->node.next;

            it = (M725ITEM *)next;
        }
    }
}

/* Three circles of the given radius (centers relative to pos) against an item of radius 60 at center: pushes pos
   out (xz only). */
void fn_1_16884(Vec *pos, Vec *center, Vec *pts, f32 radius)
{
    f64 r = 60.0 + radius;
    s32 i;

    for (i = 0; i < 3; i++) {
        f64 px = pos->x + pts[i].x;
        f64 pz = pos->z + pts[i].z;
        f64 dx = px - center->x;
        f64 dz = pz - center->z;
        f64 dist = sqrt(dx * dx + dz * dz);

        if (dist < r && dist > 0.0) {
            f64 nx = center->x + r * dx / dist;
            f64 nz = center->z + r * dz / dist;

            pos->x += nx - px;
            pos->z += nz - pz;
        }
    }
}

/* A vehicle's three body circles against every standing item within 400 units. */
void fn_1_16B88(Vec *pos, Vec *pts, f32 radius)
{
    LNODE *end;
    LNODE *tmp = lbl_1_bss_1BC.next;
    LNODE *tmp2 = tmp;
    M725ITEM *it = (M725ITEM *)tmp2;

    end = &lbl_1_bss_1BC;

    while ((LNODE *)it != end) {
        if (it->active != 0) {
            if (M725_DistXZ(pos, &it->pos) < 400.0) {
                fn_1_16884(pos, &it->pos, pts, radius);
            }
        }
        {
            LNODE *next = it->node.next;

            it = (M725ITEM *)next;
        }
    }
}

/* Shell at pos against the items: returns 1 when it is within 60 units of a standing item, which opens (with a
   sound) when open is set. */
u8 fn_1_17030(Vec *pos, u8 volatile open)
{
    LNODE *end;
    LNODE *tmp = lbl_1_bss_1BC.next;
    LNODE *tmp2 = tmp;
    M725ITEM *it = (M725ITEM *)tmp2;

    end = &lbl_1_bss_1BC;

    while ((LNODE *)it != end) {
        if (it->active != 0) {
            f64 dz;
            f64 dx = pos->x - it->pos.x;
            f64 sq;
            f64 dist;

            dz = pos->z - it->pos.z;
            sq = dx * dx + dz * dz;
            dist = sqrt(sq);

            if (dist < 60.0) {
                if (open) {
                    fn_1_18AF8(1, 0x5BC, &it->pos);
                    fn_1_15128(it);
                }
                return 1;
            }
        }
        {
            LNODE *next = it->node.next;

            it = (M725ITEM *)next;
        }
    }
    return 0;
}
#pragma dont_inline reset

void fn_1_172FC(LNODE *list, void (*volatile func)(M725ITEM *))
{
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_1735C(tmp2, end, func);
}

void fn_1_1735C(LNODE *it, LNODE *volatile end, void (*volatile func)(M725ITEM *))
{
    while (it != end) {
        LNODE *next;

        func((M725ITEM *)it);
        next = it->next;
        it = next;
    }
}

/* Static initializer: the item list, destroyed at exit. */
void fn_1_173BC(void)
{
    LNODE *l = &lbl_1_bss_1BC;
    LNODE *l2;

    fn_1_26C50((M782LNODE *)l);
    l2 = l;
    fn_1_1B740(l2, fn_1_17414, lbl_1_bss_1B0);
}

#pragma dont_inline off
/* fn_1_17414 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_17414(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* fn_1_1746C <- m784DLL:fn_1_BC50 (100%) */
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_1746C(u16 mask)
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

/* fn_1_174D0 <- m784DLL:fn_1_BCB4 (100%) */
M784SNDVIEW *fn_1_174D0(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_480;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_480;
}

/* fn_1_17534 <- m784DLL:fn_1_BD18 (100%) */
/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_17534(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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

/* fn_1_17688 <- m784DLL:fn_1_BE6C (100%) */
/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_17688(f32 dist)
{
    M784RANGE *r = &lbl_1_data_540;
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

/* MATCH HACK */
static s16 M725_SndVol(f32 dist)
{
    M784RANGE *r = &lbl_1_data_540;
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

/* fn_1_1777C <- m784DLL:fn_1_BF60 (100%) */
/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_1777C(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

/* fn_1_1786C <- m784DLL:fn_1_C050 (100%) */
s32 fn_1_1786C(s32 id)
{
    return HuAudFXPlay(id);
}

/* fn_1_17894 <- m784DLL:fn_1_C078 (100%) */
void fn_1_17894(s32 id)
{
    HuAudFXStop(id);
}

/* fn_1_178BC <- m784DLL:fn_1_C0A0 (100%) */
/* Sets the distance range table (data_710). */
void fn_1_178BC(s32 lo, s32 hi, f32 far, f32 near)
{
    M784RANGE *r = &lbl_1_data_540;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

#pragma dont_inline reset
/* fn_1_178E8 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_178E8(void)
{
}

#pragma dont_inline off
/* fn_1_178EC <- m784DLL:fn_1_C0D0 (100%) */
/* Sets the view entries of every camera bit in mask. */
void fn_1_178EC(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M784SNDVIEW *v;
    s32 i;

    v = lbl_1_data_480;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* fn_1_1794C <- m784DLL:fn_1_C130 (100%) */
/* View layouts by player count / split mode. */
void fn_1_1794C(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_178EC(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_178EC(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_178EC(1, 0x30, 0x40, 0.59999996f);
        fn_1_178EC(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_178EC(5, 0x30, 0x40, 1.2f);
        fn_1_178EC(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_178EC(1, 0x30, 0x38, 0.29999998f);
        fn_1_178EC(2, 0x38, 0x40, 0.29999998f);
        fn_1_178EC(4, 0x40, 0x48, 0.29999998f);
        fn_1_178EC(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* fn_1_17D74 <- m784DLL:fn_1_C558 (100%) */
/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_17D74(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_1746C(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_17688(PSVECMag(&d));
}

/* fn_1_17EF8 <- m784DLL:fn_1_C6DC (100%) */
s16 fn_1_17EF8(u16 mask, Vec *pos)
{
    M784SNDVIEW *view = fn_1_174D0(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_1746C(mask), view);
    return fn_1_1777C(&out.x, (s32 *)view);
}

/* fn_1_18190 <- m784DLL:fn_1_C974 (97%) */
/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_18190(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_174D0(mask);
    dist = M784_Proj(pos, &out, fn_1_1746C(mask), view);
    *vol = (s16)fn_1_17688(dist);
    *pan = fn_1_1777C(&out.x, (s32 *)view);
}

/* MATCH HACK */
static void M725_SndVolPan(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_174D0(mask);
    dist = M784_Proj(pos, &out, fn_1_1746C(mask), view);
    *vol = M725_SndVol(dist);
    *pan = fn_1_1777C(&out.x, (s32 *)view);
}

/* fn_1_18570 <- m784DLL:fn_1_CD54 (92%) */
void fn_1_18570(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_17EF8(mask, pos));
}

/* fn_1_18830 <- m784DLL:fn_1_D014 (92%) */
void fn_1_18830(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_17EF8(mask, pos), delay);
}

/* fn_1_18AF8 <- m784DLL:fn_1_D2DC (94%) */
s32 fn_1_18AF8(u16 mask, s32 id, Vec *pos)
{
    s32 vol;
    s32 pan;

    M725_SndVolPan(mask, pos, &vol, &pan);
    return HuAudFXPlayVolPan(id, vol, pan);
}

/* fn_1_18EF0 <- m784DLL:fn_1_D6D4 (97%) */
void fn_1_18EF0(u16 mask, s32 id, Vec *pos, u16 delay)
{
    s32 vol;
    s32 pan;

    M725_SndVolPan(mask, pos, &vol, &pan);
    HuAudFXPlayDelayVolPan(id, vol, pan, delay);
}

/* fn_1_192F0 <- m784DLL:fn_1_DAD4 (92%) */
s16 fn_1_192F0(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_17EF8(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

/* fn_1_195C0 <- m784DLL:fn_1_CD54 (voice variant) */
void fn_1_195C0(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_17EF8(mask, pos));
}

/* fn_1_19880 <- m784DLL:fn_1_E064 (100%) */
s32 fn_1_19880(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_1746C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_17688(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

/* fn_1_19A20 <- m784DLL:fn_1_E204 (99%) */
void fn_1_19A20(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_1746C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_17688(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* MATCH HACK */
static void M725_VoiceVolSet(s32 charNo, s16 vol)
{
    CharModelVoiceVolSet(charNo, vol);
}

static void M725_VoiceVol(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_1746C(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    M725_VoiceVolSet(charNo, M725_SndVol(PSVECMag(&d)));
}

/* fn_1_19BB8 <- m784DLL:fn_1_E39C (92%) */
/* Pan and volume of a character voice at a position. */
void fn_1_19BB8(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_17EF8(mask, pos));
    M725_VoiceVol(mask, charNo, pos);
}

#pragma dont_inline on
/* fn_1_1A004 <- m784DLL:fn_1_E7E8 (100%) */
s32 fn_1_1A004(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

/* fn_1_1A03C <- m784DLL:fn_1_FCB0 (98%) */
void fn_1_1A03C(void)
{
    SPRCACHE *s;
    SPRCACHE *w;
    SPRCACHE *u;
    SPRCACHE *n;
    SPRCACHE *t = lbl_1_bss_1C8;
    u8 cmp[2];

    if (t == 0) {
        n = fn_1_1B910(0x10);

        if (n != 0) {
            s = n;
            lbl_1_bss_1C8 = s;
            u = s;
            fn_1_1ADE8(u, &cmp[0], &cmp[1]);
            w = s;
            n = w;
        }
    }
}

#pragma dont_inline off
/* fn_1_1A0BC <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_1A0BC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1A97C((FNSET *)m, (FNNODE *)*q);
            }
        }
        if (del > 0) {
            fn_1_1BA10(m);
        }
    }
    return m;
}

/* fn_1_1A140 <- m784DLL:fn_1_FD30 (100%) */
void fn_1_1A140(void)
{
    SPRCACHE *t = lbl_1_bss_1C8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_1A97C((FNSET *)m, (FNNODE *)*q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_1C8 = NULL;
        }
        fn_1_1BA10(m);
    }
}

/* fn_1_1A1DC <- m784DLL:fn_1_FBF0 (99%) */
/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_1A1DC(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_1C8;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_1A870((SPRNODE_781 **)&it.n, (SPRCACHE_781 *)m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = &fn_1_1A748(m, &id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
/* fn_1_1A29C <- m708DLL:fn_1_ACD0 (98%) */
void fn_1_1A29C(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_1C8;
    u8 cmp[2];

    if (m == 0) {
        n = fn_1_1B910(0x10);

        if (n != 0) {
            self = n;
            lbl_1_bss_1C8 = self;
            base = self;
            fn_1_1ADE8(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
/* fn_1_1A31C <- m784DLL:fn_1_FD30 (100%) */
void fn_1_1A31C(void)
{
    SPRCACHE *t = lbl_1_bss_1C8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_1A97C((FNSET *)m, (FNNODE *)*q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_1C8 = NULL;
        }
        fn_1_1BA10(m);
    }
}

/* fn_1_1A3B8 <- m784DLL:fn_1_FDCC (97%) */
void fn_1_1A3B8(s32 *ids, s32 count)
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
        a = lbl_1_bss_1C8;
        b = a;
        m = b;
        m2 = m;
        fn_1_1A870((SPRNODE_781 **)&it.n, (SPRCACHE_781 *)m2, &k);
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
            vp = &fn_1_1A748(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

/* fn_1_1A4A8 <- m708DLL:fn_1_AEDC (97%) */
/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_1A4A8(s32 id)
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
        SPRCACHE *a = lbl_1_bss_1C8;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_1A870((SPRNODE_781 **)&it.n, (SPRCACHE_781 *)m2, &k);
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
            ANIMDATA **vp = &fn_1_1A748(m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

/* fn_1_1A584 <- m784DLL:fn_1_FF98 (98%) */
void fn_1_1A584(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT)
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
    a = lbl_1_bss_1C8;
    b = a;
    m = b;
    m2 = m;
    fn_1_1A870((SPRNODE_781 **)&it.n, (SPRCACHE_781 *)m2, &k);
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
        vp = &fn_1_1A748(m3, &k)->val;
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

/* fn_1_1A6CC <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_1A6CC(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_1A97C((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            fn_1_1BA10(m);
        }
    }
    return m;
}

static SPRPAIR *SprPairInit(SPRPAIR *p, s32 *k, ANIMDATA **v)
{
    p->key = *k;
    p->val = *v;
    return p;
}

static RPAIR *RPairInit(RPAIR *p, s32 *k, void **v)
{
    p->key = *k;
    p->val = *v;
    return p;
}

/* fn_1_1A748 <- m782DLL:fn_1_1A190 (89%) */
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
SPRPAIR *fn_1_1A748(SPRCACHE *m, s32 *key)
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
        return (SPRPAIR *)&fn_1_1AE28((REGMAP_708 *)m, (REGNODE_708 *)parent, left, upd,
                                    (REGPAIR_708 *)SprPairInit(&pair, key, (ANIMDATA **)&nv))->pair;
    }
    return &pred->pair;
}

/* fn_1_1A870 <- m781DLL:fn_1_104D4 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A870 {
extern "C" __iterator fn_1_1A870(__int_map *self, const s32 &key)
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
/* fn_1_1A97C <- m784DLL:fn_1_17944 (98%) */
void fn_1_1A97C(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1A97C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A97C(s, (c)->right);      }      fn_1_1B5EC(fn_1_1ADE4(s), &(c)->key);      fn_1_1B5C4(fn_1_1ADDC((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1A97C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A97C(s, (c)->right);      }      fn_1_1B5EC(fn_1_1ADE4(s), &(c)->key);      fn_1_1B5C4(fn_1_1ADDC((void *)((FNSET *)s)), (c), 1);      }      fn_1_1ADE4(s);      fn_1_1ADDC((void *)((FNSET *)s));      fn_1_1BA10(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1A97C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A97C(s, (c)->right);      }      fn_1_1B5EC(fn_1_1ADE4(s), &(c)->key);      fn_1_1B5C4(fn_1_1ADDC((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1A97C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A97C(s, (c)->right);      }      fn_1_1B5EC(fn_1_1ADE4(s), &(c)->key);      fn_1_1B5C4(fn_1_1ADDC((void *)((FNSET *)s)), (c), 1);      }      fn_1_1ADE4(s);      fn_1_1ADDC((void *)((FNSET *)s));      fn_1_1BA10(b);      }      fn_1_1B5C0(s);      fn_1_1B5BC(&s->root);      fn_1_1BA10(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1A97C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A97C(s, (c)->right);      }      fn_1_1B5EC(fn_1_1ADE4(s), &(c)->key);      fn_1_1B5C4(fn_1_1ADDC((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1A97C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A97C(s, (c)->right);      }      fn_1_1B5EC(fn_1_1ADE4(s), &(c)->key);      fn_1_1B5C4(fn_1_1ADDC((void *)((FNSET *)s)), (c), 1);      }      fn_1_1ADE4(s);      fn_1_1ADDC((void *)((FNSET *)s));      fn_1_1BA10(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1A97C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A97C(s, (c)->right);      }      fn_1_1B5EC(fn_1_1ADE4(s), &(c)->key);      fn_1_1B5C4(fn_1_1ADDC((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1A97C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A97C(s, (c)->right);      }      fn_1_1B5EC(fn_1_1ADE4(s), &(c)->key);      fn_1_1B5C4(fn_1_1ADDC((void *)((FNSET *)s)), (c), 1);      }      fn_1_1ADE4(s);      fn_1_1ADDC((void *)((FNSET *)s));      fn_1_1BA10(b);      }      fn_1_1B5C0(s);      fn_1_1B5BC(&s->root);      fn_1_1BA10(a);
    }
    (void)n;
    fn_1_1BA10(n);
}

/* fn_1_1ADDC <- m784DLL:fn_1_17798 (100%) */
void *fn_1_1ADDC(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_1ADE4 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_1ADE4(void *p)
{
    return p;
}

/* fn_1_1ADE8 <- m784DLL:fn_1_107FC (100%) */
void fn_1_1ADE8(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_1AE28 <- m708DLL:fn_1_18118 (99%) */
REGNODE_708 *fn_1_1AE28(REGMAP_708 *m, REGNODE_708 *parent, volatile u8 left, volatile u8 upd, REGPAIR_708 *pair)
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
        fprintf(&__files[2], lbl_1_data_550);
        fn_800F6464();
    }
    {
        REGNODE_708 **ra = &m->root;
        REGNODE_708 **volatile rv = ra;
    }
    n = fn_1_1B910(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_56B);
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

        fn_1_1AF90((SPRNODE_781 *)(SPRNODE *)n3, (SPRNODE_781 *)(SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE_708 **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

#pragma dont_inline off
/* parent() through the packed word, and is_red() with its result local: the forms the insert
 * fixup uses (same helpers as m751DLL fn_1_192A4). */
static SPRNODE_781 *SprWordPtr(u32 *p)
{
    return (SPRNODE_781 *)(*p & ~1);
}

static SPRNODE_781 *SprParent2(u32 *p)
{
    return SprWordPtr(p);
}

/* set_red(): the parameter is read twice, so its temp ranks with the named node locals. */
static void SprSetRed(SPRNODE_781 *n)
{
    n->parent = n->parent | 1;
}

static void SprSetBlack(SPRNODE_781 *n)
{
    n->parent = n->parent & ~1;
}

/* is_red() on a node variable. */
static u8 SprIsRedNode(SPRNODE_781 *n)
{
    return (u8)(SprIsRed(n) & 0xFF);
}

/* is_red() of an expression (the loop test). */
static u8 SprIsRedOf(SPRNODE_781 *n)
{
    return SprIsRedNode(n);
}

/* fn_1_1AF90 <- m781DLL:fn_1_68F4 (95%) */
void fn_1_1AF90(SPRNODE_781 *x, SPRNODE_781 *root)
{
    x->parent |= 1;
    while (x != root && SprIsRedOf(SprParentOf(x)) == 1) {
        if (SprParentOf(x) == SprParent2(&SprParentOf(x)->parent)->left) {
            SPRNODE_781 *u = SprParent2(&SprParentOf(x)->parent)->right;

            if (u != 0 && SprIsRedNode(u) == 1) {
                SprSetBlack(SprParentOf(x));
                u->parent &= ~1;
                x = SprParent2(&SprParentOf(x)->parent);
                x->parent |= 1;
            } else {
                if (x == SprParentOf(x)->right) {
                    x = SprParentOf(x);
                    fn_1_1B498(x, &root);
                }
                SprSetBlack(SprParentOf(x));
                SprSetRed(SprParent2(&SprParentOf(x)->parent));
                fn_1_1B3D0(SprParent2(&SprParentOf(x)->parent), &root);
            }
        } else {
            SPRNODE_781 *u = SprParent2(&SprParentOf(x)->parent)->left;

            if (u != 0 && SprIsRedNode(u) == 1) {
                SprSetBlack(SprParentOf(x));
                u->parent &= ~1;
                x = SprParent2(&SprParentOf(x)->parent);
                x->parent |= 1;
            } else {
                if (x == SprParentOf(x)->left) {
                    x = SprParentOf(x);
                    fn_1_1B3D0(x, &root);
                }
                SprSetBlack(SprParentOf(x));
                SprSetRed(SprParent2(&SprParentOf(x)->parent));
                fn_1_1B498(SprParent2(&SprParentOf(x)->parent), &root);
            }
        }
    }
    {
        SPRNODE_781 *r = root;

        r->parent &= ~1;
    }
}

#pragma dont_inline on
/* fn_1_1B3D0 <- m781DLL:fn_1_6D34 (100%) */
/* Right rotation: the left child moves up. */
void fn_1_1B3D0(SPRNODE_781 *x, SPRNODE_781 **root)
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

/* fn_1_1B498 <- m781DLL:fn_1_6DFC (100%) */
/* Left rotation: the right child moves up. */
void fn_1_1B498(SPRNODE_781 *x, SPRNODE_781 **root)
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

#pragma dont_inline reset
/* fn_1_1B560 <- m784DLL:fn_1_BBB0 (100%) */
/* Singleton base dtor: clears lbl_1_bss_1C8. */
void *fn_1_1B560(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C8 = NULL;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_1B5BC <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_1B5BC(void *p)
{
}

/* fn_1_1B5C0 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_1B5C0(void *p)
{
}

/* fn_1_1B5C4 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_1B5C4(void *alloc, void *p, s32 n)
{
    fn_1_1BA10(p);
}

/* fn_1_1B5EC <- m784DLL:fn_1_19C24 (100%) */
void fn_1_1B5EC(void *alloc, void *p)
{
}

/* fn_1_1B5F0 <- m784DLL:fn_1_11004 (100%) */
/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_1B5F0(s32 size)
{
    void *p;

    switch (lbl_1_rodata_898) {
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

/* fn_1_1B674 <- m784DLL:fn_1_11088 (100%) */
/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_1B674(void)
{
    if (lbl_1_bss_1D0 == 0) {
        s32 size = lbl_1_rodata_890;
        void *mem;

        switch (lbl_1_rodata_898) {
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

            lbl_1_bss_1D0 = fn_1_1BB6C(m2, size);
        }
    }
}

#pragma dont_inline off
/* fn_1_1B740 <- m783DLL:fn_1_148BC (100%) */
/* Registers an object and its destructor in the cleanup list (bss_170), newest first. */
void fn_1_1B740(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_1D8;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_1D8 = regmem;
}

/* fn_1_1B768 <- m783DLL:fn_1_148E4 (100%) */
/* Runs and unlinks every registered cleanup (newest first). */
void fn_1_1B768(void)
{
    M783CLEANNODE *n;

    while ((n = (M783CLEANNODE *)lbl_1_bss_1D8) != 0) {
        lbl_1_bss_1D8 = n->next;
        n->dtor(n->obj, -1);
    }
}

#pragma dont_inline reset
/* fn_1_1B7C8 <- m750dll:fn_1_FC4C (100%) */
/* Test a ptmf for non-null. */
asm int fn_1_1B7C8(M784DELEGATE *d)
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

/* fn_1_1B7F8 <- m750dll:fn_1_FC7C (100%) */
/* Compare two ptmfs. */
asm int fn_1_1B7F8(void)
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
/* fn_1_1B834 <- m784DLL:fn_1_111F4 (100%) */
asm void fn_1_1B834(void)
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

/* fn_1_1B868 <- m784DLL:fn_1_111F4 (100%) */
asm void fn_1_1B868(void)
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

/* __ptmf_scall (__ptmf_scall) <- m783DLL:fn_1_14A18 (100%) */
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

/* fn_1_1B8C4 <- m784DLL:fn_1_11250 (100%) */
asm void fn_1_1B8C4(void)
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

/* fn_1_1B8EC <- m784DLL:fn_1_11278 (100%) */
/* Binds a ptmf to an object adjustment. */
M784DELEGATE *fn_1_1B8EC(s32 adj, M784DELEGATE *src, M784DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* fn_1_1B910 <- m784DLL:OpNew (100%) */
/* ---- operator new / delete on the free-list heap ---- */

void *fn_1_1B910(u32 size)
{
    void *p;

    if (lbl_1_bss_1D0 == 0) {
        fn_1_1B674();
    }
    p = fn_1_1BD5C(lbl_1_bss_1D0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_588, lbl_1_data_594, 0x20);
    return p;
}

/* fn_1_1B990 <- m781DLL:fn_1_11024 (100%) */
void *fn_1_1B990(u32 size)
{
    void *ptr;

    if (lbl_1_bss_1D0 == 0) {
        fn_1_1B674();
    }
    ptr = fn_1_1BD5C(lbl_1_bss_1D0, size);
    (ptr != 0) ? (void)0 : __msl_assertion_failed((char *)lbl_1_data_588, (char *)lbl_1_data_594, 0x20);
    return ptr;
}

/* fn_1_1BA10 <- m784DLL:OpDelete (100%) */
void fn_1_1BA10(void *ptr)
{
    lbl_1_bss_1D0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_59C, lbl_1_data_594, 0x26);
    fn_1_1BBBC(lbl_1_bss_1D0, ptr);
}

/* fn_1_1BA74 <- m783DLL:fn_1_14BF0 (100%) */
/* operator delete[]: same body as fn_1_1BA10. */
void fn_1_1BA74(void *ptr)
{
    lbl_1_bss_1D0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_59C, lbl_1_data_594, 0x26);
    fn_1_1BBBC(lbl_1_bss_1D0, ptr);
}

#pragma dont_inline off
/* fn_1_1BAD8 <- m781DLL:fn_1_1116C (100%) */
/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_1BAD8(OPHEAP *h, HEAPBLK *blk, s32 size)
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
/* fn_1_1BB6C <- m783DLL:fn_1_14CE8 (100%) */
OPHEAP *fn_1_1BB6C(void *volatile mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_1BCE4(h, (u8 *)h + 0xC, size);
    return h;
}

/* fn_1_1BBBC <- m783DLL:fn_1_14D38 (100%) */
void fn_1_1BBBC(OPHEAP *h, void *p)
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
        fn_1_1BCA0(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_1BCA0(h, blk);
    }
}

/* fn_1_1BCA0 <- m783DLL:fn_1_14E1C (100%) */
void fn_1_1BCA0(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

/* fn_1_1BCE4 <- m783DLL:fn_1_14E60 (100%) */
void fn_1_1BCE4(OPHEAP *h, void *base0, s32 size)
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

/* fn_1_1BD5C <- m781DLL:fn_1_113F0 (100%) */
void *fn_1_1BD5C(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_1BAD8(h, fn_1_1BDC4(h, n), n);
}

#pragma dont_inline off
/* fn_1_1BDC4 <- m781DLL:fn_1_11458 (100%) */
/* First fit search of the free list. */
HEAPBLK *fn_1_1BDC4(OPHEAP *h, s32 size)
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
/* fn_1_1BE1C <- m784DLL:fn_1_117A8 (100%) */
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_1BE1C(M784LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1C200(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
/* fn_1_1BEE0 <- m784DLL:fn_1_1186C (100%) */
void fn_1_1BEE0(M784LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1C200(look, &x, &y, &z);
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
/* fn_1_1C138 <- m784DLL:fn_1_11AC4 (100%) */
/* Rolls the up vector around the view direction. */
void fn_1_1C138(M784LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* fn_1_1C1A4 <- m784DLL:fn_1_11B30 (100%) */
/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_1C1A4(M784LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1C200(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* fn_1_1C200 <- m784DLL:fn_1_11B8C (100%) */
/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_1C200(M784LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* fn_1_1C2A8 <- m784DLL:fn_1_11C34 (100%) */
/* Camera to world matrix. */
void fn_1_1C2A8(M784LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* fn_1_1C2FC <- m784DLL:fn_1_11C88 (100%) */
/* Moves the camera by v given in view space. */
void fn_1_1C2FC(M784LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_1C364(look, &d);
}

/* fn_1_1C364 <- m784DLL:fn_1_11CF0 (100%) */
/* Translates position and target by d. */
void fn_1_1C364(M784LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* fn_1_1C3B8 <- m784DLL:fn_1_11D44 (100%) */
/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_1C3B8(void *p)
{
#define LK ((M784LOOK *)p)
    LK->up.x = lbl_1_rodata_930;
    LK->up.y = lbl_1_rodata_934;
    LK->up.z = lbl_1_rodata_930;
    LK->pos.x = lbl_1_rodata_930;
    LK->pos.y = lbl_1_rodata_930;
    LK->pos.z = lbl_1_rodata_938;
    LK->target.x = lbl_1_rodata_930;
    LK->target.y = lbl_1_rodata_930;
    LK->target.z = lbl_1_rodata_930;
#undef LK
}

/* fn_1_1C44C <- m784DLL:fn_1_11DD8 (100%) */
/* Moves the camera to pos, dragging the target along. */
void fn_1_1C44C(M784LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* fn_1_1C4B8 <- m784DLL:fn_1_11E44 (100%) */
/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_1C4B8(M784LOOK *look, Vec *a, Vec *b, f32 t)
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

/* fn_1_1C570 <- m784DLL:fn_1_11EFC (100%) */
void fn_1_1C570(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

/* fn_1_1C5B0 <- m784DLL:fn_1_11F3C (100%) */
void fn_1_1C5B0(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

/* fn_1_1C5F0 <- m784DLL:fn_1_11F7C (100%) */
void fn_1_1C5F0(M784LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

#pragma dont_inline off
/* fn_1_1C628 <- m781DLL:fn_1_11CBC (100%) */
/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_1C628(M781LOOK *look, void *b, M781GVEC *list)
{
    M781SOLVE s;
    M781SOLVE *sp = &s;
    M781GVEC *va = &sp->a;
    M781GVEC *va2 = va;
    M781GVEC *vb;
    M781GVEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_1CA1C((M784SOLVE *)&s, (M784LOOK *)look, (void *)b, (M784VEC *)list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_1BA10(d);
    }
    fn_1_1E254((M784VEC *)&s.a, 0);
    return res;
}

#pragma dont_inline on
/* fn_1_1C6F4 <- m784DLL:fn_1_12080 (100%) */
M784SOLVE *fn_1_1C6F4(M784SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1BA10(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_1E254(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1BA10(s);
        }
    }
    return s;
}

#pragma dont_inline reset
/* fn_1_1C7C0 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_1C7C0(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1BA10(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_1C854 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_1C854(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1BA10(d);
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_1C8E0 <- m784DLL:fn_1_1226C (99%) */
/* Single target version of fn_1_11FB4. */
struct M725Vec_s;
typedef struct M725Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M725VEC;
typedef struct M725Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M725VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M725VEC b; /* f32[] sphere radii */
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
} M725SOLVE;
f32 fn_1_1C8E0(M784LOOK *look, void *b, void *target)
{
    M725SOLVE s;
    M725VEC list;
    M725VEC *lp = &list;
    M725VEC *lp2;
    M725SOLVE *sp;
    M725VEC *va;
    M725VEC *va2;
    M725VEC *vb;
    M725VEC *vb2;
    void *d2;
    void *d;
    f32 ret;
    f32 res2;
    f32 res;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_1D7B4((M783VEC *)lp2, 1, (s32 *)&target);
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
    fn_1_1CA1C((M784SOLVE *)(&s), look, b, (M784VEC *)(&list));
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;
        fn_1_1BA10(d);
    }
    fn_1_1E254((M784VEC *)(&s.a), 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;
        fn_1_1BA10(d2);
    }
    return ret;
}

/* fn_1_1CA1C <- m784DLL:fn_1_124C8 (100%) */
/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_1CA1C(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr)
{
    if (fn_1_1CAAC(s, look, arr) > 0) {
        fn_1_1CC74((M783SOLVE *)s, (M783VPORT *)b);
        fn_1_1CE14((M783SOLVE *)s);
        fn_1_1D0EC(s);
        fn_1_1D1C0(s, b);
        fn_1_1D4D0(s, look);
    }
}

/* fn_1_1CAAC <- m784DLL:fn_1_12558 (78%) */
/* Collects the sphere centers and radii into the solver and moves them into view space. */
typedef struct M725Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M725SPHERE;
typedef struct M725IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M725INTVEC;
s32 fn_1_1CAAC(M784SOLVE *s, M784LOOK *look, M784VEC *arr)
{
    f32 r;
    M725SPHERE **volatile ptmp;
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
    M725SPHERE *sp;
    M725SPHERE ***pd;
    M725SPHERE **pp;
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
    fn_1_1E1F8((M783INTVEC *)(&s->a));
    s->b.count = 0;
    fn_1_1DFD4(&s->a, cnt);
    fn_1_1D8AC((M783VEC *)(&s->b), cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M725SPHERE ***)&arr->data;
        ptmp = (M725SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_97C) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_1D9E0(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_353C((M781INTVEC *)((M725INTVEC *)&s->b), (s32 *)dstB, 1, (s32 *)&r);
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
/* vector::begin() storage accessor. */
static void **M783_VecBegin(M783VEC *v)
{
    return &v->data;
}

/* The reference returned by vector<f32>::operator[] when it is used inside an expression. */
static f32 *M783_F32Ref(f32 *p)
{
    return p;
}

/* vector::size(). */
static s32 M783_VecSize(M783VEC *v)
{
    return v->count;
}

/* vector<Vec>::operator[] and vector<f32>::operator[]. */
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

/* fn_1_1CC74 <- m783DLL:fn_1_15DF0 (94%) */
/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
void fn_1_1CC74(M783SOLVE *s, M783VPORT *vp)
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

/* fn_1_1CE14 <- m783DLL:fn_1_15F90 (87%) */
/* Bounding box (in view space at the nearest depth) of all spheres. */
void fn_1_1CE14(M783SOLVE *s)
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
        if (dz < lbl_1_rodata_97C) {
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

/* fn_1_1D0EC <- m784DLL:fn_1_12B98 (100%) */
/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_1D0EC(M784SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M784_Max2(s->sx, s->sy);
}

/* fn_1_1D1C0 <- m784DLL:fn_1_12C6C (100%) */
/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_1D1C0(M784SOLVE *s, void *b)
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
/* fn_1_1D4D0 <- m784DLL:fn_1_12F7C (100%) */
/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_1D4D0(M784SOLVE *s, M784LOOK *look)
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

#pragma dont_inline reset
/* fn_1_1D598 <- m741DLL:fn_1_129E4 (100%) */
void fn_1_1D598(M741VPORT *v)
{
    v->w = lbl_1_rodata_990;
    v->h = lbl_1_rodata_994;
    v->mLeft = lbl_1_rodata_998;
    v->mRight = lbl_1_rodata_998;
    v->mTop = lbl_1_rodata_99C;
    v->mBottom = lbl_1_rodata_99C;
    v->fov = lbl_1_rodata_9A0;
    v->biasX = lbl_1_rodata_980;
    v->biasY = lbl_1_rodata_980;
}

#pragma dont_inline on
/* fn_1_1D62C <- m784DLL:fn_1_130D8 (100%) */
/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_1D62C(M784VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_9A4 * v->fov, near, far, v->w / v->h);
}

/* fn_1_1D6A4 <- m784DLL:fn_1_13150 (100%) */
/* Reads the camera fov into the layout, converted to radians. */
void fn_1_1D6A4(M784VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_9A8 * v->fov;
}

#pragma dont_inline off
/* fn_1_1D6FC <- m784DLL:fn_1_15908 (100%) */
void *fn_1_1D6FC(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_1E254(p, 0);
        }
        if (del > 0) {
            fn_1_1BA10(p);
        }
    }
    return p;
}

/* fn_1_1D75C <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_1D75C(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_1E254((M784VEC *)(LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_1D7B4 <- m783DLL:fn_1_9370 (94%) */
/* vector<T*>(n, value): n copies of *valp. */
void fn_1_1D7B4(M783VEC *v, u32 n, s32 *valp)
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
            fprintf(&__files[2], lbl_1_data_5B0);
            fn_800F6464();
        }
        pd = &v->data;
        al0 = v;
        al = al0;
        p = fn_1_1B910(n * 4);
        if (p == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_5C5);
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

#pragma dont_inline off
/* fn_1_1D8AC <- m783DLL:fn_1_3E90 (93%) */
/* vector<int>::reserve. */
void fn_1_1D8AC(M783VEC *v, u32 n)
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
            fprintf(&__files[2], lbl_1_data_5FC);
            fn_800F6464();
        }
        pd = &v->data;
        old = *pd;
        pd2 = &v->data;
        al0 = v;
        al = al0;
        nbuf = fn_1_1B910(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_5C5);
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
            fn_1_1BA10(old);
        }
        v3 = v;
        v3->unk0 = n;
        (void)v1; /* MATCH HACK */
    }
}

#pragma dont_inline on
/* fn_1_1D9E0 <- m784DLL:fn_1_1348C (51%) */
/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
void fn_1_1D9E0(M784VEC *v, Vec *pos, u32 n, Vec *volatile val) // MATCH HACK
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
        fprintf(&__files[2], "vector::insert length error\n");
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
        n98 = fn_1_1B910(cap * 12);
        if (n98 == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_5C5);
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
        /* the temporary's destructor */
        b7c = tmp.data;
        it80 = b7c + tmp.count;
        while (it80 > b7c) {
            dd6c = --it80;
            (void)dd6c; /* the no-op element destructor reads its `this` */
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            d78 = tmp.data;
            fn_1_1BA10(d78);
        }
    }
}

/* fn_1_1DFD4 <- m784DLL:fn_1_13A80 (56%) */
/* vector<Vec>::reserve(n). */
void fn_1_1DFD4(M784VEC *v, u32 n)
{
    M784VEC tmp;
    M784VEC *volatile al;
    M784VEC *volatile ptmp;
    Vec *volatile dv;
    void *volatile sd;
    s32 volatile sc;
    s32 volatile su;
    u32 volatile cap;
    M784VEC *volatile v1;
    u32 volatile max0;
    u32 volatile max1;
    u32 volatile max2;
    M784VEC *volatile al0;
    Vec *volatile s0;
    Vec *volatile e0;
    Vec *volatile d0;
    Vec *src;
    Vec *dst;
    Vec *p;
    Vec *nbuf;
    Vec *base;
    Vec *pe;
    M784VEC *v2;
    M784VEC *pt;
    void **pd;
    void **pd2;
    Vec *end;
    Vec *nb2;
    void *del;

    v2 = v;
    cap = v2->unk0;
    if (n > cap) {
        v1 = v;
        max0 = 0x15555555;
        max1 = max0;
        max2 = max1;
        if (n > max2) {
            fprintf(&__files[2], lbl_1_data_5FC);
            fn_800F6464();
        }
        al0 = v;
        al = al0;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        ptmp = &tmp;
        nbuf = fn_1_1B910(n * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_5C5);
            fn_800F6464();
        }
        nb2 = nbuf;
        tmp.data = nb2;
        pt = &tmp;
        pt->unk0 = n;
        dst = tmp.data;
        pd = &v->data;
        s0 = *pd;
        src = s0;
        pd2 = &v->data;
        e0 = (Vec *)*pd2 + v->count;
        end = e0;
        while (src < end) {
            d0 = dst;
            (dv = d0) != 0 ? (void)(*dv = *src) : (void)0;
            src++;
            dst++;
            tmp.count++;
        }
        if (&tmp != v) {
            su = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = su;
            sd = tmp.data;
            tmp.data = v->data;
            v->data = sd;
            sc = tmp.count;
            tmp.count = v->count;
            v->count = sc;
        }
        base = tmp.data;
        p = base + tmp.count;
        while (p > base) {
            pe = --p;
            (void)pe; /* MATCH HACK */
            (void)pe; /* MATCH HACK */
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            del = tmp.data;
            fn_1_1BA10(del);
        }
    }
}

#pragma dont_inline off
/* fn_1_1E1F8 <- m783DLL:fn_1_4AAC (95%) */
void fn_1_1E1F8(M783INTVEC *v)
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

/* fn_1_1E254 <- m784DLL:fn_1_13D00 (97%) */
/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_1E254(M784VEC *v, s16 del)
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

                fn_1_1BA10(d);
            }
        }
        if (del > 0) {
            fn_1_1BA10(v);
        }
    }
    return v;
}

#pragma dont_inline on
/* fn_1_1E2F8 <- m784DLL:fn_1_13DA4 (100%) */
/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
void fn_1_1E2F8(M784LOOK *look, M784POSE *pose)
{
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
/* fn_1_1E398 <- m784DLL:fn_1_13E44 (100%) */
/* Pose of a look. */
void fn_1_1E398(M784LOOK *look, M784POSE *pose)
{
    Mtx m;

    fn_1_1C2A8(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* fn_1_1E3FC <- m784DLL:fn_1_13EA8 (100%) */
/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */
void fn_1_1E3FC(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_9EC - t);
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

/* fn_1_1E50C <- m784DLL:fn_1_13FB8 (100%) */
/* Blends two looks. */
void fn_1_1E50C(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t)
{
    M784POSE pa;
    M784POSE pb;

    fn_1_1E398(a, &pa);
    fn_1_1E398(b, &pb);
    M784_BlendLook(out, &pa, &pb, t);
}

#pragma dont_inline on
/* fn_1_1E67C <- m783DLL:fn_1_16E20 (100%) */
/* Bit node ctor: value, both flags set, linked into the list, weight from rodata. */
M783BITNODE *fn_1_1E67C(M783BITNODE *n, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    fn_1_1EAE4(n);
    n->radius = lbl_1_rodata_9F0;
    return n;
}

#pragma dont_inline off
/* fn_1_1E6F4 <- m783DLL:fn_1_16E98 (100%) */
M783BITNODE *fn_1_1E6F4(M783BITNODE *n, M783BITNODE *o)
{
    fn_1_1E868(n, o);
    fn_1_1EAE4(n);
    return n;
}

/* fn_1_1E738 <- m783DLL:fn_1_16EDC (100%) */
/* Bit node ctor from a position and radius (4 floats). */
M783BITNODE *fn_1_1E738(M783BITNODE *n, Vec *p, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    n->pos.x = p->x;
    n->pos.y = p->y;
    n->pos.z = p->z;
    n->radius = ((f32 *)p)[3];
    fn_1_1EAE4(n);
    return n;
}

/* fn_1_1E7CC <- m783DLL:fn_1_16F70 (100%) */
/* Bit node ctor from a position (default radius). */
M783BITNODE *fn_1_1E7CC(M783BITNODE *n, Vec *p, s32 v)
{
    n->value = v;
    n->flagA = 1;
    n->flagB = 1;
    n->pos.x = p->x;
    n->pos.y = p->y;
    n->pos.z = p->z;
    fn_1_1EAE4(n);
    n->radius = lbl_1_rodata_9F0;
    return n;
}

#pragma dont_inline on
/* fn_1_1E868 <- m783DLL:fn_1_1700C (100%) */
/* Bit node copy: position, radius, value and flags of another node. */
void fn_1_1E868(M783BITNODE *n, M783BITNODE *o)
{
    n->pos.x = o->pos.x;
    n->pos.y = o->pos.y;
    n->pos.z = o->pos.z;
    n->radius = o->radius;
    n->value = o->value;
    n->flagA = (u8)o->flagA;
    n->flagB = (u8)o->flagB;
}

#pragma dont_inline off
/* fn_1_1E8D0 <- m783DLL:fn_1_17074 (100%) */
/* Copies position and radius. */
void fn_1_1E8D0(M783BITNODE *n, M783BITNODE *o)
{
    n->pos.x = o->pos.x;
    n->pos.y = o->pos.y;
    n->pos.z = o->pos.z;
    n->radius = o->radius;
}

#pragma dont_inline on
/* fn_1_1E8F4 <- m783DLL:fn_1_17098 (100%) */
void fn_1_1E8F4(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* fn_1_1E910 <- m783DLL:fn_1_4F7C (100%) */
/* Point dtor: unregisters from the registry. */
void *fn_1_1E910(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EB04(thisP);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_1E964 <- m783DLL:fn_1_171C8 (100%) */
/* Appends every flagged node of the list (bss_178) with the given value to a vector of node pointers. */
void fn_1_1E964(M783INTVEC *vec, s32 value)
{
    M783BITNODE *cur = lbl_1_bss_1E0;

    while (cur != 0) {
        if (cur->flagA && cur->value == value) {
            s32 **pd = &vec->data;
            s32 *end = *pd + vec->count;

            fn_1_353C((M781INTVEC *)vec, (s32 *)end, 1, (s32 *)&cur);
        }
        cur = cur->next;
    }
}

#pragma dont_inline on
/* fn_1_1EA24 <- m781DLL:fn_1_140B8 (100%) */
/* Same as fn_1_13FF8 for the nodes with flagB set. */
void fn_1_1EA24(M781INTVEC *vec, s32 id)
{
    M781FOCUS *n;
    s32 **pd;
    s32 *end;

    n = (M781FOCUS *)lbl_1_bss_1E0;
    while (n != 0) {
        if (n->flagB && n->val == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            fn_1_353C(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}

/* fn_1_1EAE4 <- m783DLL:fn_1_17288 (100%) */
/* Links a bit node at the head of the list (bss_178). */
void fn_1_1EAE4(M783BITNODE *n)
{
    n->next = lbl_1_bss_1E0;
    lbl_1_bss_1E0 = n;
}

/* fn_1_1EB04 <- m783DLL:fn_1_172A8 (100%) */
/* Unlinks a bit node from the list at bss_178. */
void fn_1_1EB04(M783BITNODE *p)
{
    M783BITNODE **link = &lbl_1_bss_1E0;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}

#pragma dont_inline reset
/* fn_1_1EB40 <- m783DLL:fn_1_172E4 (100%) */
void fn_1_1EB40(M783BITA *obj, u32 val)
{
    obj->value = val;
}

/* fn_1_1EB50 <- m783DLL:fn_1_1731C (100%) */
void fn_1_1EB50(M783BITA *obj)
{
    obj->flagA = 0;
}

/* fn_1_1EB64 <- m783DLL:fn_1_17330 (100%) */
void fn_1_1EB64(M783BITA *obj)
{
    obj->flagA = 1;
}

/* fn_1_1EB78 <- m783DLL:fn_1_1731C (100%) */
void fn_1_1EB78(M783BITA *obj)
{
    obj->flagB = 0;
}

/* fn_1_1EB8C <- m783DLL:fn_1_17330 (100%) */
void fn_1_1EB8C(M783BITA *obj)
{
    obj->flagB = 1;
}

#pragma dont_inline on
/* fn_1_1EBA0 <- m784DLL:fn_1_14128 (100%) */
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M784CAMMOTION *fn_1_1EBA0(M784CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_246BC((void *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_658;
    thisP->vtbl = lbl_1_data_658 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1ECC8(thisP, bit);
    fn_1_28A48((M784MODELREC *)thisP, 0x40000002);
    return thisP;
}

/* fn_1_1EC38 <- m784DLL:fn_1_141C0 (100%) */
M784CAMMOTION *fn_1_1EC38(M784CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_658;
        thisP->vtbl = lbl_1_data_658 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_24798((void *)thisP->base, 0);
        if (thisP != 0) {
            fn_1_28A00((M784MODELREC *)thisP, -1);
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_1ECC8 <- m784DLL:fn_1_14250 (100%) */
void fn_1_1ECC8(M784CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_28A00((M784MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_28DDC((M784MODELREC *)thisP, 0);
    fn_1_29BA4((M784MODELREC *)thisP, lbl_1_rodata_9F8, 1);
}

/* fn_1_1ED54 <- m784DLL:fn_1_142DC (99%) */
void fn_1_1ED54(M784CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_1EE04(thisP)) {
        s16 m = (s16)(s32)((M784MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

/* fn_1_1EDB0 <- m784DLL:fn_1_14338 (99%) */
void fn_1_1EDB0(M784CAMMOTION *thisP)
{
    if ((u8)fn_1_1EE04(thisP)) {
        s16 m = (s16)(s32)((M784MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}

/* fn_1_1EE04 <- m784DLL:fn_1_1438C (100%) */
s32 fn_1_1EE04(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

/* fn_1_1EE38 <- m784DLL:fn_1_143C0 (100%) */
/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_1EE38(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_9FC;
    }
    return fn_1_29A1C((M784MODELREC *)thisP) / fn_1_29B08((M784MODELREC *)thisP);
}

/* fn_1_1EEB0 <- m784DLL:fn_1_14438 (100%) */
/* Releases the model once the motion is done. */
void fn_1_1EEB0(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_29D4C((M784MODELREC *)thisP)) {
        fn_1_28A00((M784MODELREC *)thisP, -1);
    }
}

#pragma dont_inline reset
/* fn_1_1EF10 <- m784DLL:fn_1_BC48 (100%) */
asm void fn_1_1EF10(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1EEB0
}

/* fn_1_1EF18 <- m784DLL:fn_1_BC48 (100%) */
asm void fn_1_1EF18(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1EC38
}

#pragma dont_inline on
/* fn_1_1EF20 <- m784DLL:fn_1_144A8 (100%) */
M784MODELREC *fn_1_1EF20(M784MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_28A00((M784MODELREC *)thisP, -1);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_1EF78 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_1EF78(void)
{
}

/* fn_1_1EF7C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_1EF7C(void)
{
}

#pragma dont_inline on
/* fn_1_1EF80 <- m784DLL:fn_1_15720 (100%) */
/* Look holder ctor: flags 0/0/1 and the default look. */
void *fn_1_1EF80(void *p)
{
#define P ((M784LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_1C3B8(p);
    return p;
#undef P
}

#pragma dont_inline reset
/* fn_1_1EFE4 <- m784DLL:ThreadBaseNop (100%) */
/* Shadow look update hook: does nothing in this game. */
void fn_1_1EFE4(void *look, s32 a, s32 b)
{
}

#pragma dont_inline on
/* fn_1_1EFE8 <- m784DLL:fn_1_15788 (100%) */
/* Look copy. */
void fn_1_1EFE8(M784LOOK *dst, M784LOOK *src)
{
    M784LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/* fn_1_1F048 <- m784DLL:fn_1_157E8 (99%) */
/* The event hub (0x28 bytes, singleton bss_1E8). */
typedef struct M725EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M725VEC queue; /* heap of M725QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M725EVHUB;

/* World/event class ctor: base, two temporaries, registers itself in bss_1E8, clears +0x20/+0x24. */
void *fn_1_1F048(M725EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M725EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_21164(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_240D4((M783PQ *)&p->queue, (u8 *)&t2, (M783PQ *)&vec);
    fn_1_23650(&vec, 0);
    lbl_1_bss_1E8 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_A70;
    return p;
}

#pragma dont_inline off
/* fn_1_1F100 <- m784DLL:fn_1_158A0 (100%) */
void *fn_1_1F100(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_23650(p, 0);
            }
        }
        if (del > 0) {
            fn_1_1BA10(p);
        }
    }
    return p;
}

/* fn_1_1F168 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_1F168(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_23650(p, 0);
        }
        if (del > 0) {
            fn_1_1BA10(p);
        }
    }
    return p;
}

/* fn_1_1F1C8 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_1F1C8(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_23650((M784VEC *)(LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* fn_1_1F220 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_1F220(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_20830((EVMAP *)m, (EVNODE *)*q);
            }
        }
        if (del > 0) {
            fn_1_1BA10(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_1F2A4 <- m784DLL:fn_1_15A44 (100%) */
/* World/event class dtor. */
u8 *fn_1_1F2A4(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_1E8 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_23650((M784VEC *)(p + 0x10), 0);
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

                    fn_1_20830((struct M784EvMap_s *)p, (struct M784EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1BA10(p);
        }
    }
    return p;
}

/* fn_1_1F370 <- m716DLL:fn_1_1584C (96%) */
/* Add functor f to the set for key, creating the set first when the key is new. */
void fn_1_1F370(EVMAP_716 *m, s32 key, FUNCTOR *f)
{
    FNSET_716 s;
    EVPAIR_716 p;
    EVPAIR_716 q;
    EVINS res;
    FNINS r3;
    FNINS r;
    FNINS r2;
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
    EVINS *pres2;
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
    EVINS *pres;

    fn_1_2066C((EVNODE_781 **)&tmp, (EVMAP_781 *)m, &key);
    it = tmp;
    e0 = (EVNODE_716 *)&m->root;
    e1 = e0;
    end = e1;
    if (it == end) {
        ps = &s;
        fn_1_21844(ps, &ca, &cb);
        fn_1_232A0(&p, key, &s);
        pq = &q;
        pq->key = p.key;
        pqs = &pq->set;
        fn_1_21740((FNSET_781 *)pqs, (FNSET_781 *)&p.set);
        fn_1_21010((REGINS *)&res, (REGMAP_708 *)m, (REGPAIR_708 *)&q);
        pres = &res;
        pres2 = pres;
        it = pres2->it;
        rp0 = &q.set.root;
        rpa = rp0;
        if (*rpa != 0) {
            rq0 = &q.set.root;
            rqa = rq0;
            fn_1_211A4((FNSET *)(TREE *)&q.set, (FNNODE *)(TREENODE *)*rqa);
        }
        rp1 = &p.set.root;
        rpb = rp1;
        if (*rpb != 0) {
            rq1 = &p.set.root;
            rqb = rq1;
            fn_1_211A4((FNSET *)(TREE *)&p.set, (FNNODE *)(TREENODE *)*rqb);
        }
        rp2 = &s.root;
        rpc = rp2;
        if (*rpc != 0) {
            rq2 = &s.root;
            rqc = rq2;
            fn_1_211A4((FNSET *)(TREE *)&s, (FNNODE *)(TREENODE *)*rqc);
        }
    }
    pr0 = &it->pair;
    vs = &pr0->set;
    fn_1_21604(&r, vs, &f);
    r2.it = r.it;
    r2.ok = r.ok;
    t30 = r2.it;
    r3.it = t30;
    r3.ok = (u8)(r2.ok & 0xFF);
}

/* fn_1_1F51C <- m784DLL:fn_1_15CBC (100%) */
/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_1F51C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_211A4(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1BA10(p);
        }
    }
    return p;
}

/* fn_1_1F5B0 <- m784DLL:fn_1_15D50 (100%) */
EVPAIR *fn_1_1F5B0(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_211A4(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1BA10(p);
        }
    }
    return p;
}

/* fn_1_1F644 <- m784DLL:fn_1_15DE4 (99%) */
/* Remove a listener functor from every key's set. */
void fn_1_1F644(EVMAP *m, M784FUNCTOR *f)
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
        fn_1_205D0(s, &f);
        fn_1_20778(&it);
    }
}

/* fn_1_1F6D4 <- m784DLL:fn_1_15E74 (100%) */
/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_1F6D4(void *self)
{
    M784EVHUB *hub;

    lbl_1_bss_1EC = self;
    hub = fn_1_1B910(sizeof(M784EVHUB));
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
        fn_1_21164(h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_240D4((M783PQ *)&h->queue, (u8 *)&t2, (M783PQ *)&vec);
        fn_1_23650(&vec, 0);
        lbl_1_bss_1E8 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_A70;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* fn_1_1F7A8 <- m784DLL:fn_1_15F48 (100%) */
/* Hub holder dtor. */
void *fn_1_1F7A8(void *self, s16 del)
{
    if (self != 0) {
        M784EVHUB *tmp = lbl_1_bss_1E8;
        M784EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_1E8 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_23650(&hub->queue, 0);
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

                        fn_1_20830((struct M784EvMap_s *)hub, *q1);
                    }
                }
            }
            fn_1_1BA10(hub);
        }
        if (self != 0) {
            lbl_1_bss_1EC = NULL;
        }
        if (del > 0) {
            fn_1_1BA10(self);
        }
    }
    return self;
}

/* fn_1_1F8AC <- m784DLL:EngineUpdateA (100%) */
/* Per-frame: advance the hub clock and fire every queued event that is due. */
void fn_1_1F8AC(void)
{
    M784EVHUB *tmp = lbl_1_bss_1E8;
    M784EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M784VEC *q;

        t = fn_1_23430((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M784QENT *e1 = (M784QENT *)*dp;
            M784QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1F97C((EVHUB *)hub, (M781QMSG *)(M784EVMSG *)e);
            fn_1_23FBC(q);
        }
    }
}

#pragma dont_inline off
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
/* find(key) then for_each(set.begin(), set.end(), bind2nd(call, mp)); returns from the function when it fired. */
#define M725_EV_POST_FIRE(hubx, mp) \
        fn_1_2066C((EVNODE_781 **)&tmp, (EVMAP_781 *) &(hubx)->map, &(mp)->key); \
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
                fnt = (s32 (*)(void *, void *))fn_1_1FB44; \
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
                    fn_1_20778((FNNODE_781 **)&i); \
                } \
                ret.fn = g.fn; \
                ret.arg = g.arg; \
                return; \
            } \
        }

/* fn_1_1F97C <- m781DLL:fn_1_161C8 (71%) */
void fn_1_1F97C(EVHUB *volatile hub, M781QMSG *msg)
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

    fn_1_2066C((EVNODE_781 **)&tmp, (EVMAP_781 *) &hub->map, &msg->key);
    it = tmp;
    e0 = (EVNODE_781 *)&hub->map.root;
    e1 = e0;
    end = e1;
    if (it != end) {
        pp = &it->pair;
        set = &pp->set;
        set2 = set;
        if (set2->size != 0) {
            fnt = (s32 (*)(void *, void *))fn_1_1FB44;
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
                fn_1_20778((FNNODE_781 **)&i);
            }
            ret.fn = g.fn;
            ret.arg = g.arg;
            return;
        }
    }
    printf((char *)lbl_1_data_678, msg->key);
}

#pragma cplusplus on
/* C++ view of a functor, used only for the virtual call (vtable + 8 is the deleting dtor). */
struct M725VFunctor {
    virtual M725VFunctor *Dtor(s16 del);
    virtual void Call(void *arg);
};

/* fn_1_1FB44 <- m781DLL:fn_1_16390 (92%) */
/* Calls the functor's vfunc 3. */
s32 fn_1_1FB44(M781FUNCTOR *volatile f, void *volatile arg)
{
    ((M725VFunctor *)f)->Call(arg);
    return 0;
}
#pragma cplusplus reset

/* fn_1_1FB84 <- m781DLL:fn_1_163D0 (73%) */
/* Post an event: delayed when delay > 0, else fired immediately. */
void fn_1_1FB84(M781QMSG *msg, f32 delay)
{
    M781QENT ent;
    M725_EV_POST_STACK_A
    EVHUB *volatile hubt;
    M781QENT *volatile qp;
    M725_EV_POST_STACK_B
    EVHUB *hub;
    M725_EV_POST_REGS

    hubt = lbl_1_bss_1E8;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_A70) {
            f32 t = hub->time + delay;

            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_24040((M783PQ *)&hub->queue, (M783QENT *)qp);
        } else {
            M725_EV_POST_FIRE(hub, msg)
            printf((char *)lbl_1_data_678, msg->key);
        }
    }
}

#pragma dont_inline on
/* fn_1_1FE00 <- m784DLL:fn_1_165A0 (100%) */
void fn_1_1FE00(void *p)
{
    *(void **)p = &lbl_1_data_6C0;
    *(void **)p = &lbl_1_data_6B0;
}

/* fn_1_1FE1C <- m784DLL:fn_1_165BC (99%) */
/* Listener base dtor: unregister from every key. */
void *fn_1_1FE1C(void *p, s16 del)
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

        self->vtbl = (void *)&lbl_1_data_6B0;
        tmp = lbl_1_bss_1E8;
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
                fn_1_205D0(s, &fp);
                fn_1_20778(&it);
            }
        }
        if (self != 0) {
            self->vtbl = (void *)&lbl_1_data_6C0;
        }
        if (del > 0) {
            fn_1_1BA10(self);
        }
    }
    return p;
#undef self
}

/* fn_1_1FF08 <- m784DLL:fn_1_166A8 (99%) */
/* Register functor f for event key on the hub. */
void fn_1_1FF08(void *f, s32 key)
{
    M725EVHUB *hub;
    M725EVHUB *tmp = lbl_1_bss_1E8;

    hub = tmp;
    fn_1_1F370((EVMAP_716 *)(&hub->map), key, (FUNCTOR *)f);
}

#pragma dont_inline off
/* fn_1_1FF5C <- m781DLL:fn_1_167A8 (71%) */
void fn_1_1FF5C(s32 a, s32 b, s32 *c, f32 delay)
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
    hubt = lbl_1_bss_1E8;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_A70) {
            f32 t = hub->time + delay;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_24040((M783PQ *)&hub->queue, (M783QENT *)qp);
        } else {
            hub2 = hub;
            M725_EV_POST_FIRE(hub2, &msg)
            printf((char *)lbl_1_data_678, msg.key);
        }
    }
}

/* fn_1_20220 <- m781DLL:fn_1_16A6C (71%) */
void fn_1_20220(s32 a, s32 b, f32 delay)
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
    hubt = lbl_1_bss_1E8;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_A70) {
            f32 t = hub->time + delay;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_24040((M783PQ *)&hub->queue, (M783QENT *)qp);
        } else {
            hub2 = hub;
            M725_EV_POST_FIRE(hub2, &msg)
            printf((char *)lbl_1_data_678, msg.key);
        }
    }
}

/* fn_1_204D8 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_204D8(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_20830((EVMAP *)m, (EVNODE *)*q);
        }
        if (del > 0) {
            fn_1_1BA10(m);
        }
    }
    return m;
}

/* fn_1_20554 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_20554(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_211A4((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            fn_1_1BA10(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_205D0 <- m784DLL:fn_1_16D70 (100%) */
/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_205D0(FNSET *s, M784FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_21884((FNNODE_781 **)&tmp, (FNSET_781 *)s, (M781FUNCTOR **)key);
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

        fn_1_22384((FNSET_716 *)s, (FNNODE_716 **)px);
    }
    return 1;
}

#pragma dont_inline off
/* fn_1_2066C <- m781DLL:fn_1_16EB8 (82%) */
/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2066C {
extern "C" __iterator fn_1_2066C(__int_map *self, const s32 &key)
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

/* fn_1_20778 <- m781DLL:fn_1_16FC4 (98%) */
#define IT ((SPRNODE_781 **)itp)
void fn_1_20778(void *itp)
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
#define M725_FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_211A4(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_211A4(s, (c)->right); \
    } \
    fn_1_23484(fn_1_21000(s), &(c)->key); \
    fn_1_2345C(fn_1_20FF8(s), (c), 1);

#define M725_EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_20830(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_20830(m, (c)->right); \
    } \
    fn_1_234B0(fn_1_2100C(m), &(c)->pair); \
    fn_1_23488(fn_1_21004(m), (c), 1);

#define M725_EV_ERASE_B(b, c1, c2) \
    if ((b)->left != 0) { \
        c1 = (b)->left; \
        M725_EV_ERASE3(c1) \
    } \
    if ((b)->right != 0) { \
        c2 = (b)->right; \
        M725_EV_ERASE3(c2) \
    } \
    fn_1_2100C(m); \
    fn_1_1F51C(&(b)->pair, -1); \
    fn_1_21004(m); \
    fn_1_1BA10(b);

#define M725_EV_ERASE_A(a, b1, c11, c12, b2, c21, c22) \
    if ((a)->left != 0) { \
        b1 = (a)->left; \
        M725_EV_ERASE_B(b1, c11, c12) \
    } \
    if ((a)->right != 0) { \
        b2 = (a)->right; \
        M725_EV_ERASE_B(b2, c21, c22) \
    } \
    fn_1_23458(m); \
    if (&(a)->pair != 0) { \
        fn_1_232F8(&(a)->pair.set, -1); \
    } \
    fn_1_23454(&m->root); \
    fn_1_1BA10(a);

#define M725_FN_ERASE_B(b, c1, c2) \
    if ((b)->left != 0) { \
        c1 = (b)->left; \
        M725_FN_ERASE3(c1) \
    } \
    if ((b)->right != 0) { \
        c2 = (b)->right; \
        M725_FN_ERASE3(c2) \
    } \
    fn_1_21000(s); \
    fn_1_20FF8(s); \
    fn_1_1BA10(b);

#define M725_FN_ERASE_A(a, b1, c11, c12, b2, c21, c22) \
    if ((a)->left != 0) { \
        b1 = (a)->left; \
        M725_FN_ERASE_B(b1, c11, c12) \
    } \
    if ((a)->right != 0) { \
        b2 = (a)->right; \
        M725_FN_ERASE_B(b2, c21, c22) \
    } \
    fn_1_2344C(s); \
    fn_1_23448(&s->root); \
    fn_1_1BA10(a);

/* fn_1_20830 <- m784DLL:fn_1_16FD0 (89%) */
void fn_1_20830(EVMAP *m, EVNODE *n)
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
                    rr0 = (FNNODE **)fn_1_23450(&s->root);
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
    fn_1_1BA10(n);
}


/* fn_1_20FF8 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_20FF8(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_21000 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_21000(void *p)
{
    return p;
}

/* fn_1_21004 <- m784DLL:fn_1_177A4 (100%) */
void *fn_1_21004(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_2100C <- m784DLL:fn_1_177AC (100%) */
void *fn_1_2100C(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_21010 <- m708DLL:fn_1_17984 (93%) */
REGINS *fn_1_21010(REGINS *out, REGMAP_708 *m, REGPAIR_708 *pair)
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
        cur = (REGNODE_708 *)fn_1_2196C((EVMAP_708 *)m, (EVNODE_708 *)parent, left, upd, (EVPAIR_708 *)pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_6D2 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_6D3 & 0xFF); /* MATCH HACK */
    return out;
}

#pragma dont_inline on
/* fn_1_21164 <- m784DLL:fn_1_17904 (100%) */
void fn_1_21164(void *pv, u8 *a, u8 *b)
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

/* fn_1_211A4 <- m784DLL:fn_1_17944 (98%) */
void fn_1_211A4(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_211A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_211A4(s, (c)->right);      }      fn_1_23484(fn_1_21000(s), &(c)->key);      fn_1_2345C(fn_1_20FF8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_211A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_211A4(s, (c)->right);      }      fn_1_23484(fn_1_21000(s), &(c)->key);      fn_1_2345C(fn_1_20FF8((void *)((FNSET *)s)), (c), 1);      }      fn_1_21000(s);      fn_1_20FF8((void *)((FNSET *)s));      fn_1_1BA10(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_211A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_211A4(s, (c)->right);      }      fn_1_23484(fn_1_21000(s), &(c)->key);      fn_1_2345C(fn_1_20FF8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_211A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_211A4(s, (c)->right);      }      fn_1_23484(fn_1_21000(s), &(c)->key);      fn_1_2345C(fn_1_20FF8((void *)((FNSET *)s)), (c), 1);      }      fn_1_21000(s);      fn_1_20FF8((void *)((FNSET *)s));      fn_1_1BA10(b);      }      fn_1_2344C(s);      fn_1_23448(&s->root);      fn_1_1BA10(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_211A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_211A4(s, (c)->right);      }      fn_1_23484(fn_1_21000(s), &(c)->key);      fn_1_2345C(fn_1_20FF8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_211A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_211A4(s, (c)->right);      }      fn_1_23484(fn_1_21000(s), &(c)->key);      fn_1_2345C(fn_1_20FF8((void *)((FNSET *)s)), (c), 1);      }      fn_1_21000(s);      fn_1_20FF8((void *)((FNSET *)s));      fn_1_1BA10(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_211A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_211A4(s, (c)->right);      }      fn_1_23484(fn_1_21000(s), &(c)->key);      fn_1_2345C(fn_1_20FF8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_211A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_211A4(s, (c)->right);      }      fn_1_23484(fn_1_21000(s), &(c)->key);      fn_1_2345C(fn_1_20FF8((void *)((FNSET *)s)), (c), 1);      }      fn_1_21000(s);      fn_1_20FF8((void *)((FNSET *)s));      fn_1_1BA10(b);      }      fn_1_2344C(s);      fn_1_23448(&s->root);      fn_1_1BA10(a);
    }
    (void)n;
    fn_1_1BA10(n);
}

#pragma dont_inline off
/* fn_1_21604 <- m716DLL:fn_1_17AE0 (91%) */
/* set<FUNCTOR *>::insert(key) */
FNINS *fn_1_21604(FNINS *out, FNSET_716 *s, FUNCTOR **key)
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
        cur = fn_1_21AAC(s, parent, left, upd, key);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_6D0 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_6D1 & 0xFF); /* MATCH HACK */
    return out;
}

#pragma dont_inline on
/* fn_1_21740 <- m781DLL:fn_1_17F8C (95%) */
/* Copy ctor of a std::set of functors: duplicates the tree (fn_1_21BF8). */
FNSET_781 *fn_1_21740(FNSET_781 *dst, FNSET_781 *src)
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
        *rp = (FNNODE_781 *)fn_1_21BF8((FNSET *)dst, (FNNODE *)sroot);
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

/* fn_1_21844 <- m716DLL:fn_1_17D20 (100%) */
/* set<FUNCTOR *> header init. */
void fn_1_21844(FNSET_716 *s, u8 *a, u8 *b)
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
/* fn_1_21884 <- m751DLL:fn_1_1FCC4 */
#pragma cplusplus on
namespace std {
namespace __fn_1_21884 {
extern "C" __iterator fn_1_21884(__ptr_set *self, const u32 &key)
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
/* fn_1_2196C <- m708DLL:fn_1_1344C (89%) */
EVNODE_708 *fn_1_2196C(EVMAP_708 *m, EVNODE_708 *parent, volatile u8 left, volatile u8 upd, EVPAIR_708 *volatile pair) /* MATCH HACK */
{
    EVNODE_708 *nn;
    EVNODE_708 *nn2;
    EVNODE_708 *nn3;
    s32 maxn = -1;
    EVMAP_708 *ms = m;
    u32 sz = ms->size;

    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_703);
        fn_800F6464();
    }
    {
        EVNODE_708 **ra = &m->root;
        EVNODE_708 **volatile rp0 = ra; // MATCH HACK
    }
    nn = fn_1_1B910(0x1C);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_6E9);
        fn_800F6464();
    }
    nn2 = nn;
    nn3 = nn2;
    {
        EVMAP_708 *ma = m;

        fn_1_234DC(ma, &nn3->pair, pair);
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

        fn_1_1AF90((SPRNODE_781 *)nn3, (SPRNODE_781 *)*rp);
    }
    if (upd != 0) {
        EVNODE_708 **bp = &m->begin;

        *bp = nn3;
    }
    return nn3;
}

/* fn_1_21AAC <- m716DLL:fn_1_17F88 (87%) */
FNNODE_716 *fn_1_21AAC(FNSET_716 *s, FNNODE_716 *parent, u8 left, u8 upd, FUNCTOR **key)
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
        fprintf(&__files[2], lbl_1_data_703);
        fn_800F6464();
    }
    t0 = (FNNODE_716 **)&s->root;
    tv = t0;
    nn = fn_1_1B910(0x10);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_6E9);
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
    fn_1_1AF90((SPRNODE_781 *)(SPRNODE *)nn2, (SPRNODE_781 *)(SPRNODE *)*rp);
    if (upd != 0) {
        bp = &s->begin;
        *bp = nn2;
    }
    return nn2;
}

/* fn_1_21BF8 <- m784DLL:fn_1_18398 (85%) */
FNNODE *fn_1_21BF8(FNSET *dst, FNNODE *src)
{
    /* MATCH HACK */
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
    vbc = fn_1_1B910(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_6E9);
        fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_1B910(0x10);
        if (v9c == 0) {
            fn_1_24680(lbl_1_data_6E9);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_235EC(fn_1_20FF8(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_21BF8(dst, ls1->left);
                fn_1_22370(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_21BF8(dst, ls1->right);
                fn_1_22370(&c3a->right->parent, (u32)c3a);
            }
            fn_1_235B8(fn_1_21000(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_22314(c3a, fn_1_22340(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_235EC(fn_1_20FF8(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_21BF8(dst, ls2->left);
                fn_1_22370(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_21BF8(dst, ls2->right);
                fn_1_22370(&c3b->right->parent, (u32)c3b);
            }
            fn_1_235B8(fn_1_21000(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_22314(c3b, fn_1_22340(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_21000(dst);
        if ((v80 = fn_1_24678(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M784FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_22340(s2a);
        v2c = v78 = p2a;
        fn_1_222E8(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_1B910(0x10);
        if (v6c == 0) {
            fn_1_24680(lbl_1_data_6E9);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_235EC(fn_1_20FF8(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_21BF8(dst, ls3->left);
                fn_1_22370(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_21BF8(dst, ls3->right);
                fn_1_22370(&c3c->right->parent, (u32)c3c);
            }
            fn_1_235B8(fn_1_21000(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_22314(c3c, fn_1_22340(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_235EC(fn_1_20FF8(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_21BF8(dst, ls4->left);
                fn_1_22370(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_21BF8(dst, ls4->right);
                fn_1_22370(&c3d->right->parent, (u32)c3d);
            }
            fn_1_235B8(fn_1_21000(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_22314(c3d, fn_1_22340(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_21000(dst);
        if ((v50 = fn_1_24678(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M784FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_22340(s2b);
        v14 = v48 = p2b;
        fn_1_222E8(&v48->parent, v0a != 0);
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

/* fn_1_222E8 <- m784DLL:fn_1_18A88 (100%) */
void fn_1_222E8(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

/* fn_1_22314 <- m784DLL:fn_1_18AB4 (100%) */
void fn_1_22314(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

/* fn_1_22340 <- m784DLL:fn_1_18AE0 (100%) */
u8 fn_1_22340(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

/* fn_1_22370 <- m784DLL:fn_1_18B10 (100%) */
void fn_1_22370(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

/* fn_1_22384 <- m716DLL:fn_1_18860 (96%) */
/* Set erase(iterator). */
void fn_1_22384(FNSET_716 *s, FNNODE_716 **it)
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
    fn_1_224C0((SPRNODE_781 *)node, (SPRNODE_781 *)*r);
    fn_1_1BA10((void *)node);
    (void)node; /* MATCH HACK */
    sp = &s->size;
    (*sp)--;
}

#pragma dont_inline off
/* fn_1_224C0 <- m781DLL:fn_1_18D0C (77%) */
#pragma cplusplus on
void fn_1_224C0(SPRNODE_781 *z, SPRNODE_781 *root)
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
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_232A0 <- m716DLL:fn_1_1977C (100%) */
EVPAIR_716 *fn_1_232A0(EVPAIR_716 *out, s32 key, FNSET_716 *set)
{
    EVPAIR_716 *self = out;
    FNSET_716 *dst;

    self->key = key;
    dst = &self->set;
    fn_1_21740((FNSET_781 *)dst, (FNSET_781 *)set);
    return self;
}

#pragma dont_inline off
/* fn_1_232F8 <- m784DLL:fn_1_19A98 (100%) */
void *fn_1_232F8(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_211A4(S, *q);
            }
        }
        if (del > 0) {
            fn_1_1BA10(S);
        }
    }
    return S;
#undef S
}

#pragma dont_inline reset
/* fn_1_2337C <- m784DLL:fn_1_BBB0 (100%) */
/* Singleton base dtor: clears lbl_1_bss_1EC. */
void *fn_1_2337C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1EC = NULL;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_233D8 <- m784DLL:fn_1_19B78 (100%) */
/* Functor base dtor: restores the base vtable. */
void *fn_1_233D8(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_6C0;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_23430 <- m784DLL:fn_1_19BD0 (100%) */
f32 fn_1_23430(f32 x)
{
    return lbl_1_rodata_A98 * x;
}

/* fn_1_23448 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_23448(void *p)
{
}

/* fn_1_2344C <- m784DLL:fn_1_19BEC (100%) */
void fn_1_2344C(void *p)
{
}

/* fn_1_23450 <- m784DLL:fn_1_19BF0 (100%) */
void *fn_1_23450(void *p)
{
    return p;
}

/* fn_1_23454 <- m784DLL:fn_1_19BF4 (100%) */
void fn_1_23454(void *p)
{
}

/* fn_1_23458 <- m784DLL:fn_1_19BF8 (100%) */
void fn_1_23458(void *p)
{
}

/* fn_1_2345C <- m784DLL:fn_1_19BFC (100%) */
void fn_1_2345C(void *alloc, void *p, s32 n)
{
    fn_1_1BA10(p);
}

/* fn_1_23484 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_23484(void *alloc, void *p)
{
}

/* fn_1_23488 <- m784DLL:fn_1_19C28 (100%) */
void fn_1_23488(void *alloc, void *p, s32 n)
{
    fn_1_1BA10(p);
}

/* fn_1_234B0 <- m784DLL:fn_1_19C50 (100%) */
void fn_1_234B0(void *alloc, void *elem)
{
    fn_1_1F51C(elem, -1);
}

/* fn_1_234DC <- m708DLL:fn_1_14FBC (100%) */
void fn_1_234DC(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR_708 *p = dst;

    if (p != 0) {
        p = (EVPAIR_708 *)fn_1_23530((EVPAIR *)p, (EVPAIR *)srcv);
    }
}

/* fn_1_23530 <- m784DLL:fn_1_19CD0 (100%) */
EVPAIR *fn_1_23530(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_2357C(&dst->set, &src->set);
    return dst;
}

/* fn_1_2357C <- m784DLL:fn_1_19D1C (100%) */
FNSET *fn_1_2357C(FNSET *dst, FNSET *src)
{
    fn_1_21740((FNSET_781 *)dst, (FNSET_781 *)src);
    return dst;
}

/* fn_1_235B8 <- m784DLL:fn_1_19D58 (100%) */
void fn_1_235B8(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

/* fn_1_235EC <- m784DLL:fn_1_19D8C (100%) */
void *fn_1_235EC(void *alloc, u32 n, void *hint)
{
    void *p = fn_1_1B910(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_6E9);
        fn_800F6464();
    }
    return p;
}

/* fn_1_23650 <- m784DLL:fn_1_19DF0 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_23650(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_236DC(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            fn_1_1BA10(d);
        }
        if (del > 0) {
            fn_1_1BA10(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* fn_1_236DC <- m784DLL:fn_1_19E7C (95%) */
void fn_1_236DC(M784VEC *vp)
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

/* fn_1_23738 <- m783DLL:fn_1_1D094 (92%) */
/* vector<M783QENT> range construction: allocate and copy [first, last). */
void fn_1_23738(M783PQ *q, M783QENT *first, M783QENT *volatile last, u8 *a)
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
        fprintf(&__files[2], lbl_1_data_6D4);
        fn_800F6464();
    }
    if (n != 0) {
        pd = &q->data;
        qa = q;
        qb = qa;
        buf = fn_1_1B910(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_6E9);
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

/* Construct (p) from (s): a pointer travels through a chain of temporaries before the copy (placement new + return). */
#define QCONS751(a1, a2, a3, a4, d, p, s)     a1 = (p);     a2 = a1;     if (a2 != 0) {         d = a2;         d->msg = (s)->msg;         d->time = (s)->time;         a3 = d;         a4 = a3;         a2 = a4;     }

/* fn_1_238B8 <- m783DLL:fn_1_1D214 (90%) */
/* vector<M783QENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_238B8(M784VEC *v, M783QENT *volatile pos, u32 n, M783QENT *val)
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
        fprintf(&__files[2], (char *)lbl_1_data_71E);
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
        nbuf = fn_1_1B910(cap << 4);
        if (nbuf == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_6E9);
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
            fn_1_1BA10(dd);
        }
    }
}

#pragma dont_inline on
/* fn_1_23FBC <- m784DLL:fn_1_1A75C (95%) */
/* pop: pop_heap then drop the last element. */
void fn_1_23FBC(M784VEC *qv)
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
    fn_1_242E0(first, last, pc);
    pd3 = &q->data;
    e = *pd3 + --q->count;
    e = e; // MATCH HACK
#undef q
}

/* fn_1_24040 <- m783DLL:fn_1_1D99C (100%) */
void fn_1_24040(M783PQ *qv, M783QENT *volatile ent)
{
    M783QENT **pd = &qv->data;
    M783QENT *end = *pd + qv->count;
    u8 c;
    u8 *pc;
    M783QENT **pd2;
    M783QENT *last;
    M783QENT **pd3;
    M783QENT *first;

    fn_1_238B8((M784VEC *)qv, end, 1, ent);
    c = qv->cmp;
    pc = &c;
    pd2 = &qv->data;
    last = *pd2 + qv->count;
    pd3 = &qv->data;
    first = *pd3;
    fn_1_241B8(first, last, pc);
}

/* fn_1_240D4 <- m783DLL:fn_1_1DA30 (95%) */
/* Event queue construction from another queue: copy the range, then make_heap. */
void *fn_1_240D4(M783PQ *v, u8 *volatile cmp, M783PQ *src)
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
    fn_1_23738(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_24404(mfirst, mlast, pc2);
    return v;
}

#pragma dont_inline off
/* fn_1_241B8 <- m783DLL:fn_1_1DB14 (99%) */
/* push_heap: sifts the last element up. */
void fn_1_241B8(M783QENT *first, M783QENT *last, u8 *cmp)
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
        if (QEntGt(pp, cp)) {
            M783QENT tmp;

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

/* fn_1_242E0 <- m783DLL:fn_1_1DC3C (100%) */
/* pop_heap. */
void fn_1_242E0(M783QENT *first, M783QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M783QENT t2;
    M783QENT t1;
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
            fn_1_2458C(first, n, 0, &t2, pc);
        }
    }
}

/* make_heap's adjust_heap call with the comparator copied to a local. */
static inline void M783HeapAdjust(M783QENT *first, s32 len, s32 hole, M783QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_2458C(first, len, hole, val, pc);
}

/* fn_1_24404 <- m783DLL:fn_1_1DD60 (94%) */
/* make_heap. */
void fn_1_24404(M783QENT *first, M783QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M783QENT *pp;
    M783QENT *cr;
    M783QENT *cl;
    s32 ci;
    s32 child;
    M783QENT *cp;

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
                M783QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M783HeapAdjust(first, n, child, &tmp, *cmp);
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

/* fn_1_2458C <- m783DLL:fn_1_1DEE8 (99%) */
/* adjust_heap (sift down), the comparator is unused. */
void fn_1_2458C(M783QENT *first, s32 len, s32 hole, M783QENT *val, u8 *cmp)
{
    M783QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M783QENT *cp;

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
/* fn_1_24678 <- m784DLL:fn_1_1AE18 (100%) */
void *fn_1_24678(s32 size, void *p)
{
    return p;
}

/* fn_1_24680 <- m784DLL:fn_1_1AE20 (100%) */
/* Print the message and abort (allocation failure). */
void fn_1_24680(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

#pragma dont_inline reset
/* fn_1_246BC <- m741DLL:fn_1_1B060 (100%) */
/* Engine object base ctor: links into the registry under `type`. */
void *fn_1_246BC(M741OBJ *thisP, s32 type)
{
    M741OBJ *base = thisP;
    M741REG *tmp;
    M741REG *reg;

    fn_1_26C50((M782LNODE *)(LNODE_741 *)base);
    thisP->vtbl = (void **)lbl_1_data_740;
    thisP->type = *(volatile s32 *)&type;
    tmp = lbl_1_bss_54;
    reg = tmp;
    fn_1_24B40((M784REG *)reg, (M725OBJ *)thisP);
    return thisP;
}

#pragma dont_inline off
/* fn_1_24740 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_24740(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* fn_1_24798 <- m781DLL:fn_1_1AFCC (100%) */
/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_24798(M781OBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (void **)lbl_1_data_740;
        if (thisP != 0) {
            fn_1_26C5C((LNODE *)&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_24804 <- m783DLL:fn_1_1E160 (100%) */
/* Registry ctor (singleton bss_2C): three empty maps, object type -> list head, pre hooks, post hooks. */
void *fn_1_24804(M783REG *thisP)
{
    M783REG *self;
    M783TREE *pre;
    M783TREE *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_54 = (void *)thisP;
    self = thisP;
    fn_1_25FF8(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_265F8(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_265F8(post, &postCmp[0], &postCmp[1]);
    return thisP;
}

#pragma dont_inline off
/* fn_1_24890 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_24890(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_26038((FNSET *)m, (FNNODE *)*q);
            }
        }
        if (del > 0) {
            fn_1_1BA10(m);
        }
    }
    return m;
}

/* LnEmpty for fn_1_24914. */
static u8 M725_RegListEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    (void)r; /* MATCH HACK */
    return r;
}

/* fn_1_24914 <- m751DLL:fn_1_239CC (100%) */
/* Registry dtor: delete every object of every key list, then the three maps. */
#pragma inline_max_size(100) /* keeps fn_1_20778 out of line (the original calls it) */
#pragma cplusplus on
void *fn_1_24914(void *obj, s16 volatile del)
{
#define reg ((M782REG *)obj)
    RNODE *it;
    RNODE *volatile end;
    RNODE *volatile b0;
    RNODE *volatile e2;
    RNODE *volatile e1;
    RNODE *volatile e0;
    M782OBJ *volatile t1;
    M782OBJ *volatile t2;
    RNODE **volatile p1;
    RNODE **volatile q1;
    RNODE **volatile p2;
    RNODE **volatile q2;
    RNODE **volatile p3;
    RNODE **volatile q3;
    LNODE *head;
    LNODE *h2;
    M782OBJ *o;
    RNODE **pbeg;
    RPAIR *pp;
    RPAIR *pp2;
    RNODE **p1r;
    RNODE **q1r;
    RNODE **p2r;
    RNODE **q2r;
    RNODE **p3r;
    RNODE **q3r;
    RNODE *bv;

    if (reg != 0) {
        pbeg = &reg->objs.begin;
        bv = *pbeg;
        b0 = bv;
        it = b0;
        e0 = (RNODE *)&reg->objs.root;
        e1 = e0;
        e2 = e1;
        end = e2;
        while (it != end) {
            pp = &it->pair;
            head = (LNODE *)pp->val;
            while (!M725_RegListEmpty(head)) {
                t1 = (M782OBJ *)head->prev;
                t2 = t1;
                o = t2;
                if (o != 0) {
                    o = (M782OBJ *)((M725V8 *)o)->Dtor(1);
                }
            }
            pp2 = &it->pair;
            (void)pbeg; /* MATCH HACK */
            (void)pp; /* MATCH HACK */
            h2 = (LNODE *)pp2->val;
            if (h2 != 0) {
                fn_1_26C5C(h2, 0);
                fn_1_1BA10(h2);
            }
            fn_1_20778(&it);
        }
        if (&reg->post != 0) {
            if (&reg->post != 0) {
                p1 = &reg->post.root;
                p1r = p1;
                if (*p1r != 0) {
                    q1 = &reg->post.root;
                    q1r = q1;
                    fn_1_26038((FNSET *)&reg->post, (FNNODE *)*q1r);
                }
            }
        }
        if (&reg->pre != 0) {
            if (&reg->pre != 0) {
                p2 = &reg->pre.root;
                p2r = p2;
                if (*p2r != 0) {
                    q2 = &reg->pre.root;
                    q2r = q2;
                    fn_1_26038((FNSET *)&reg->pre, (FNNODE *)*q2r);
                }
            }
        }
        if (reg != 0) {
            if (reg != 0) {
                p3 = &reg->objs.root;
                p3r = p3;
                if (*p3r != 0) {
                    q3 = &reg->objs.root;
                    q3r = q3;
                    fn_1_25A38((FNSET *)&reg->objs, (FNNODE *)*q3r);
                }
            }
        }
        if (reg != 0) {
            lbl_1_bss_54 = NULL;
        }
        if (del > 0) {
            fn_1_1BA10(reg);
        }
    }
    return reg;
#undef reg
}
#pragma cplusplus reset
#pragma inline_max_size(512) /* back to the default */

#pragma dont_inline on
/* fn_1_24B40 <- m782DLL:fn_1_19610 (98%) */
/* Register an object in the list of its key (creating the list on first use). */
void fn_1_24B40(M784REG *reg, M725OBJ *obj)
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
    fn_1_255B4((SPRNODE_781 **)&found.n, (SPRCACHE_781 *)&reg->types, (s32 *)&key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = fn_1_1B910(8);
        if (head != 0) {
            h2 = head;
            fn_1_26C50((M782LNODE *)h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_25EA4((REGINS *)&ins, (REGMAP_708 *)&reg->types, (REGPAIR_708 *)&pair);
        pi = &ins;
        it.n = (REGNODE *)pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; /* MATCH HACK */
    fn_1_26D14((M782LNODE *)(LNODE *)obj, (M782LNODE *)lst);
}

/* fn_1_24C28 <- m783DLL:fn_1_1E584 (91%) */
/* Registry list callback: calls slot 3 of the object's vtable. */
#pragma cplusplus on
void fn_1_24C28(void *volatile obj)
{
    ((M725V8Run *)obj)->Run();
}
#pragma cplusplus reset

/* fn_1_24C5C <- m783DLL:fn_1_1E5B8 (77%) */
/* Runs the pre hook of an object type, then the per-object callback over its list, then the post hook. */
#pragma cplusplus on
void fn_1_24C5C(M784REG *reg, REGPAIR *pair)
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
    if (fn_1_25214(key) != 0) {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_2592C((SPRNODE_781 **)&tmp, (SPRCACHE_781 *)&reg->pre, (s32 *)&key);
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
        ne = (u8)!eq2;
        if (ne != 0) {
            pv = (void **)&fn_1_256C0((RMAP *)&reg->pre, (s32 *)&key)->val;
            ((void (*)(void))*pv)();
        }
        fn_1_26AA0((M782LNODE *)(LNODE *)pair->val, fn_1_24C28);
        f0 = (REGNODE *)&reg->post.root;
        f1 = f0;
        end2 = f1;
        pf = &end2;
        fn_1_2592C((SPRNODE_781 **)&tmp2, (SPRCACHE_781 *)&reg->post, (s32 *)&key);
        it2 = tmp2;
        pj = &it2;
        pj2 = &it2;
        (void)pf;  /* MATCH HACK */
        (void)pj;  /* MATCH HACK */
        (void)pf;  /* MATCH HACK */
        (void)pj;  /* MATCH HACK */
        (void)pj2; /* MATCH HACK */
        eqb = it2 == end2;
        eqb2 = eqb;
        neb = (u8)!eqb2;
        if (neb != 0) {
            pw = (void **)&fn_1_256C0((RMAP *)&reg->post, (s32 *)&key)->val;
            ((void (*)(void))*pw)();
        }
    }
}
#pragma cplusplus reset

/* fn_1_24DC8 <- m751DLL:EngineUpdateB (100%) */
/* Per-frame tick of the engine objects: calls the type delegate (data_750) for every registered
 * type. */
#pragma cplusplus on
void fn_1_24DC8(void)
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

    t1 = (ENGREG *)lbl_1_bss_54;
    t2 = t1;
    reg = t2;
    m1 = lbl_1_data_750;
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
        (((M725Cls *)o)->*(*(M725PMFARG *)&b2.pm))(pp);
        fn_1_20778((void *)&it);
    }
    b3.pm = b2.pm;
    b3.self = b2.self;
}
#pragma cplusplus reset

/* fn_1_24F78 <- m782DLL:fn_1_19A48 (86%) */
/* Set (or clear, with fn == 0) the pre callback of a key. */
void fn_1_24F78(s32 key, void (*fn)(void))
{
    REGINS res;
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

    r1 = lbl_1_bss_54;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_257E8((REGMAP *)&reg->pre, (s32 *)&key);
    } else {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_2592C((SPRNODE_781 **)&tmp, (SPRCACHE_781 *)&reg->pre, (s32 *)&key);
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
            fn_1_264A4((REGINS *)&res, (REGMAP_708 *)&reg->pre, (REGPAIR_708 *)&p2);
        } else {
            pv = (void **)&fn_1_256C0((RMAP *)&reg->pre, (s32 *)&key)->val;
            *pv = fn;
        }
    }
}

/* fn_1_25080 <- m782DLL:fn_1_19B50 (86%) */
/* Same for the post callback. */
void fn_1_25080(s32 key, void (*fn)(void))
{
    REGINS res;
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

    r1 = lbl_1_bss_54;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_257E8((REGMAP *)&reg->post, (s32 *)&key);
    } else {
        e0 = (REGNODE *)&reg->post.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_2592C((SPRNODE_781 **)&tmp, (SPRCACHE_781 *)&reg->post, (s32 *)&key);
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
            fn_1_264A4((REGINS *)&res, (REGMAP_708 *)&reg->post, (REGPAIR_708 *)&p2);
        } else {
            pv = (void **)&fn_1_256C0((RMAP *)&reg->post, (s32 *)&key)->val;
            *pv = fn;
        }
    }
}

/* fn_1_25188 <- m784DLL:fn_1_1B928 (99%) */
/* The list head of a type, or NULL. */
LNODE *fn_1_25188(s32 key)
{
    M782REG *reg;
    RPAIR *pr;
    RNODE *e1;
    M782REG *a;
    M782REG *b;
    RNODE *e0;
    RNODE *volatile it;
    RNODE *tmp;
    RNODE *volatile end;

    a = lbl_1_bss_54;
    b = a;
    reg = b;
    fn_1_255B4((SPRNODE_781 * *)(&tmp), (SPRCACHE_781 *)((struct M782RMap_s *)reg), &key);
    it = tmp;
    e0 = (RNODE *)&reg->objs.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        return NULL;
    }
    pr = &it->pair;
    return pr->val;
}

/* fn_1_25214 <- m781DLL:fn_1_1BA48 (92%) */
/* Number of live objects of a type. */
s32 fn_1_25214(s32 key)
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
    tmp = lbl_1_bss_54;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_255B4((SPRNODE_781 **)&found, (SPRCACHE_781 *)&reg->types, (s32 *)&keyc);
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

/* fn_1_25308 <- m782DLL:fn_1_19DD8 (90%) */
/* Collect the objects registered under a key into a vector. */
void fn_1_25308(s32 key, M781INTVEC *out)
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
    tmp = lbl_1_bss_54;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_255B4((SPRNODE_781 **)&found, (SPRCACHE_781 *)&reg->types, (s32 *)&keyc);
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
            fn_1_353C((M781INTVEC *)out, (s32 *)pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}

#pragma dont_inline off
/* fn_1_25438 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_25438(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_26038((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            fn_1_1BA10(m);
        }
    }
    return m;
}

/* fn_1_254B4 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_254B4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_25A38((FNSET *)m, (FNNODE *)*q);
            }
        }
        if (del > 0) {
            fn_1_1BA10(m);
        }
    }
    return m;
}

/* fn_1_25538 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_25538(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_25A38((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            fn_1_1BA10(m);
        }
    }
    return m;
}

/* fn_1_255B4 <- m781DLL:fn_1_104D4 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_255B4 {
extern "C" __iterator fn_1_255B4(__int_map *self, const s32 &key)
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

/* fn_1_256C0 <- m782DLL:fn_1_1A190 (89%) */
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
RPAIR *fn_1_256C0(RMAP *m, s32 *key)
{
    RNODE *pred = NULL;
    RNODE **ra = &m->root;
    RNODE *parent = (RNODE *)ra;
    u8 left;
    u8 upd;
    RNODE **cr = &m->root;
    RNODE **cr2 = cr;
    RNODE *cur = *cr2;
    void *volatile nv; /* MATCH HACK */
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;
    RPAIR pair;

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
        return (RPAIR *)&fn_1_267A0((REGMAP_708 *)m, (REGNODE_708 *)parent, left, upd,
                                    (REGPAIR_708 *)RPairInit(&pair, key, (void **)&nv))->pair;
    }
    return &pred->pair;
}

/* fn_1_257E8 <- m782DLL:fn_1_1A2B8 (76%) */
/* map::erase(key): true if it was there. */
u8 fn_1_257E8(REGMAP *m, s32 *key)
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
    fn_1_26908((REGMAP *)m, (REGNODE **)&pit->n);
    return 1;
}

/* fn_1_2592C <- m781DLL:fn_1_104D4 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2592C {
extern "C" __iterator fn_1_2592C(__int_map *self, const s32 &key)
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
/* fn_1_25A38 <- m784DLL:fn_1_17944 (98%) */
void fn_1_25A38(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_25A38(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25A38(s, (c)->right);      }      fn_1_26C20(fn_1_25EA0(s), &(c)->key);      fn_1_26BF8(fn_1_25E98((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_25A38(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25A38(s, (c)->right);      }      fn_1_26C20(fn_1_25EA0(s), &(c)->key);      fn_1_26BF8(fn_1_25E98((void *)((FNSET *)s)), (c), 1);      }      fn_1_25EA0(s);      fn_1_25E98((void *)((FNSET *)s));      fn_1_1BA10(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_25A38(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25A38(s, (c)->right);      }      fn_1_26C20(fn_1_25EA0(s), &(c)->key);      fn_1_26BF8(fn_1_25E98((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_25A38(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25A38(s, (c)->right);      }      fn_1_26C20(fn_1_25EA0(s), &(c)->key);      fn_1_26BF8(fn_1_25E98((void *)((FNSET *)s)), (c), 1);      }      fn_1_25EA0(s);      fn_1_25E98((void *)((FNSET *)s));      fn_1_1BA10(b);      }      fn_1_26BEC(s);      fn_1_26BE8(&s->root);      fn_1_1BA10(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_25A38(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25A38(s, (c)->right);      }      fn_1_26C20(fn_1_25EA0(s), &(c)->key);      fn_1_26BF8(fn_1_25E98((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_25A38(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25A38(s, (c)->right);      }      fn_1_26C20(fn_1_25EA0(s), &(c)->key);      fn_1_26BF8(fn_1_25E98((void *)((FNSET *)s)), (c), 1);      }      fn_1_25EA0(s);      fn_1_25E98((void *)((FNSET *)s));      fn_1_1BA10(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_25A38(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25A38(s, (c)->right);      }      fn_1_26C20(fn_1_25EA0(s), &(c)->key);      fn_1_26BF8(fn_1_25E98((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_25A38(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_25A38(s, (c)->right);      }      fn_1_26C20(fn_1_25EA0(s), &(c)->key);      fn_1_26BF8(fn_1_25E98((void *)((FNSET *)s)), (c), 1);      }      fn_1_25EA0(s);      fn_1_25E98((void *)((FNSET *)s));      fn_1_1BA10(b);      }      fn_1_26BEC(s);      fn_1_26BE8(&s->root);      fn_1_1BA10(a);
    }
    (void)n;
    fn_1_1BA10(n);
}

/* fn_1_25E98 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_25E98(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_25EA0 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_25EA0(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_25EA4 <- m708DLL:fn_1_17984 (93%) */
REGINS *fn_1_25EA4(REGINS *out, REGMAP_708 *m, REGPAIR_708 *pair)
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
        cur = fn_1_26638(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_75E & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_75F & 0xFF); /* MATCH HACK */
    return out;
}

#pragma dont_inline on
/* fn_1_25FF8 <- m783DLL:fn_1_1F954 (100%) */
/* Tree constructors (map with an empty root; the begin pointer points at the header). */
void fn_1_25FF8(M783TREE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_26038 <- m784DLL:fn_1_17944 (98%) */
void fn_1_26038(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_26038(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_26038(s, (c)->right);      }      fn_1_26C4C(fn_1_264A0(s), &(c)->key);      fn_1_26C24(fn_1_26498((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_26038(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_26038(s, (c)->right);      }      fn_1_26C4C(fn_1_264A0(s), &(c)->key);      fn_1_26C24(fn_1_26498((void *)((FNSET *)s)), (c), 1);      }      fn_1_264A0(s);      fn_1_26498((void *)((FNSET *)s));      fn_1_1BA10(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_26038(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_26038(s, (c)->right);      }      fn_1_26C4C(fn_1_264A0(s), &(c)->key);      fn_1_26C24(fn_1_26498((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_26038(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_26038(s, (c)->right);      }      fn_1_26C4C(fn_1_264A0(s), &(c)->key);      fn_1_26C24(fn_1_26498((void *)((FNSET *)s)), (c), 1);      }      fn_1_264A0(s);      fn_1_26498((void *)((FNSET *)s));      fn_1_1BA10(b);      }      fn_1_26BF4(s);      fn_1_26BF0(&s->root);      fn_1_1BA10(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_26038(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_26038(s, (c)->right);      }      fn_1_26C4C(fn_1_264A0(s), &(c)->key);      fn_1_26C24(fn_1_26498((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_26038(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_26038(s, (c)->right);      }      fn_1_26C4C(fn_1_264A0(s), &(c)->key);      fn_1_26C24(fn_1_26498((void *)((FNSET *)s)), (c), 1);      }      fn_1_264A0(s);      fn_1_26498((void *)((FNSET *)s));      fn_1_1BA10(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_26038(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_26038(s, (c)->right);      }      fn_1_26C4C(fn_1_264A0(s), &(c)->key);      fn_1_26C24(fn_1_26498((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_26038(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_26038(s, (c)->right);      }      fn_1_26C4C(fn_1_264A0(s), &(c)->key);      fn_1_26C24(fn_1_26498((void *)((FNSET *)s)), (c), 1);      }      fn_1_264A0(s);      fn_1_26498((void *)((FNSET *)s));      fn_1_1BA10(b);      }      fn_1_26BF4(s);      fn_1_26BF0(&s->root);      fn_1_1BA10(a);
    }
    (void)n;
    fn_1_1BA10(n);
}

/* fn_1_26498 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_26498(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_264A0 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_264A0(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_264A4 <- m708DLL:fn_1_17984 (93%) */
REGINS *fn_1_264A4(REGINS *out, REGMAP_708 *m, REGPAIR_708 *pair)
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
        cur = fn_1_267A0(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_75C & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_75D & 0xFF); /* MATCH HACK */
    return out;
}

#pragma dont_inline on
/* fn_1_265F8 <- m783DLL:fn_1_1FF54 (100%) */
void fn_1_265F8(M783TREE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_26638 <- m708DLL:fn_1_18118 (99%) */
REGNODE_708 *fn_1_26638(REGMAP_708 *m, REGNODE_708 *parent, volatile u8 left, volatile u8 upd, REGPAIR_708 *pair)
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
        fprintf(&__files[2], lbl_1_data_797);
        fn_800F6464();
    }
    {
        REGNODE_708 **ra = &m->root;
        REGNODE_708 **volatile rv = ra;
    }
    n = fn_1_1B910(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_77D);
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

        fn_1_1AF90((SPRNODE_781 *)(SPRNODE *)n3, (SPRNODE_781 *)(SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE_708 **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* fn_1_267A0 <- m708DLL:fn_1_18118 (99%) */
REGNODE_708 *fn_1_267A0(REGMAP_708 *m, REGNODE_708 *parent, volatile u8 left, volatile u8 upd, REGPAIR_708 *pair)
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
        fprintf(&__files[2], lbl_1_data_797);
        fn_800F6464();
    }
    {
        REGNODE_708 **ra = &m->root;
        REGNODE_708 **volatile rv = ra;
    }
    n = fn_1_1B910(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_77D);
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

        fn_1_1AF90((SPRNODE_781 *)(SPRNODE *)n3, (SPRNODE_781 *)(SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE_708 **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* fn_1_26908 <- m716DLL:fn_1_18860 (96%) */
/* Set erase(iterator). */
void fn_1_26908(REGMAP *s, REGNODE **it)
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
    fn_1_224C0((SPRNODE_781 *)node, (SPRNODE_781 *)*r);
    fn_1_1BA10((void *)node);
    (void)node; /* MATCH HACK */
    sp = (u32 *)&s->size;
    (*sp)--;
}

#pragma dont_inline reset
/* fn_1_26A44 <- m784DLL:fn_1_BBB0 (100%) */
/* Singleton base dtor: clears lbl_1_bss_54. */
void *fn_1_26A44(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_54 = NULL;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_26AA0 <- m782DLL:fn_1_1B570 (100%) */
/* for_each over a circular list that tolerates the callback unlinking/relinking nodes: the nodes are
 * moved to a temporary list and put back one by one before f is called on them. */
void fn_1_26AA0(M782LNODE *head, void (*f)(void *))
{
    if (!LEmpty(head)) {
        M782LNODE tmp;
        M782LNODE *t = &tmp;

        fn_1_26C50(t);
        fn_1_26D44(head, &tmp);
        while (!LEmpty(&tmp)) {
            M782LNODE *a = tmp.next;
            M782LNODE *b = a;
            M782LNODE *n = b;

            fn_1_26CC0(n);
            fn_1_26D14(n, head);
            f(n);
        }
        fn_1_26C5C((LNODE *)&tmp, 0);
    }
}

/* fn_1_26B90 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_26B90(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_26BE8 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_26BE8(void *p)
{
}

/* fn_1_26BEC <- m784DLL:fn_1_19BEC (100%) */
void fn_1_26BEC(void *p)
{
}

/* fn_1_26BF0 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_26BF0(void *p)
{
}

/* fn_1_26BF4 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_26BF4(void *p)
{
}

/* fn_1_26BF8 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_26BF8(void *alloc, void *p, s32 n)
{
    fn_1_1BA10(p);
}

/* fn_1_26C20 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_26C20(void *alloc, void *p)
{
}

/* fn_1_26C24 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_26C24(void *alloc, void *p, s32 n)
{
    fn_1_1BA10(p);
}

/* fn_1_26C4C <- m784DLL:fn_1_19C24 (100%) */
void fn_1_26C4C(void *alloc, void *p)
{
}

/* fn_1_26C50 <- m782DLL:fn_1_1B720 (100%) */
/* List head ctor: empty circular list. */
void fn_1_26C50(M782LNODE *n)
{
    n->next = n;
    n->prev = n;
}

#pragma dont_inline off
/* fn_1_26C5C <- m784DLL:fn_1_1D508 (100%) */
/* Unlink (and optionally delete). */
void *fn_1_26C5C(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            fn_1_1BA10(n);
        }
    }
    return n;
}

#pragma dont_inline on
/* fn_1_26CC0 <- m782DLL:fn_1_1B790 (100%) */
/* Unlink and reset to a single node list. */
void fn_1_26CC0(M782LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

#pragma dont_inline off
/* fn_1_26CE4 <- m784DLL:fn_1_1D590 (100%) */
/* Insert n after pos. */
void fn_1_26CE4(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

#pragma dont_inline on
/* fn_1_26D14 <- m782DLL:fn_1_1B7E4 (100%) */
/* Insert n before pos. */
void fn_1_26D14(M782LNODE *n, M782LNODE *pos)
{
    M782LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

#pragma dont_inline off
/* fn_1_26D44 <- m782DLL:fn_1_1B814 (100%) */
/* Move every node of a in front of b (list::splice). */
void fn_1_26D44(M782LNODE *a, M782LNODE *b)
{
    if (!LEmpty(a)) {
        M782LNODE *pos = b;
        M782LNODE *first = a->next;
        M782LNODE *last = a->prev;

        a->next = a;
        a->prev = a;
        first->prev = pos->prev;
        last->next = pos;
        pos->prev->next = first;
        pos->prev = last;
    }
}

/* fn_1_26DCC <- m784DLL:fn_1_1D678 (100%) */
/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_26DCC(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = (LSN *)fn_1_26E84(cmp, (M725LINKS *)thisP->next);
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

/* fn_1_26E84 <- m784DLL:fn_1_1D730 (88%) */
#pragma cplusplus on
/* Sorts a 0-terminated chain by splitting it in two, sorting each half and merging them (MP6 sortChain). */
M725LINKS *fn_1_26E84(LSNCMP cmp, M725LINKS *head)
{
    if (head == 0)
        return 0;
    if (static_cast<M725LsnNode_s *>(head)->next == 0)
        return head;
    M725LINKS *first = head;
    M725LINKS *second = (M725LINKS *)fn_1_2752C((LSN *)first);
    first = fn_1_26E84(cmp, first);
    second = fn_1_26E84(cmp, second);
    return (M725LINKS *)fn_1_27580(cmp, (LSN *)static_cast<M725LsnNode_s *>(first), (LSN *)static_cast<M725LsnNode_s *>(second));
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_2752C <- m784DLL:fn_1_1DDD8 (100%) */
LSN *fn_1_2752C(LSN *a)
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

/* fn_1_27580 <- m784DLL:fn_1_1DE2C (100%) */
LSN *fn_1_27580(LSNCMP cmp, LSN *a, LSN *b)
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

#pragma dont_inline reset
/* fn_1_2762C <- m741DLL:fn_1_1DFD0 (99%) */
/* Tells every listener object which camera bit is active and calls its vtable +0xC with it. */
#pragma cplusplus on
void fn_1_2762C(s32 bit)
{
    M741LST *it;
    M741LST *end;
    LNODE_741 *first;
    LNODE_741 *f2;

    first = (LNODE_741 *)lbl_1_bss_1FC[0];
    f2 = first;
    it = (M741LST *)f2;
    end = (M741LST *)lbl_1_bss_1FC;
    lbl_1_bss_204 = bit;

    while (it != end) {
        M741LST *next;

        it->type |= 1 << bit;
        ((M725VLst *)it)->Update3(bit);
        next = (M741LST *)it->node.next;
        it = next;
    }
}
#pragma cplusplus reset

/* True when no listener object still has the current phase bit set (every object finished the phase). */
u8 fn_1_276C4(void)
{
    M741LST *it;
    M741LST *end;
    s32 bit;
    LNODE_741 *first;
    LNODE_741 *f2;

    first = (LNODE_741 *)lbl_1_bss_1FC[0];
    f2 = first;
    it = (M741LST *)f2;
    end = (M741LST *)lbl_1_bss_1FC;

    while (it != end) {
        M741LST *next;

        bit = lbl_1_bss_204;
        if ((it->type & (1 << bit)) != 0) {
            return 0;
        }
        next = (M741LST *)it->node.next;
        it = next;
    }
    return 1;
}

/* fn_1_27750 <- m741DLL:fn_1_1E0F4 (98%) */
/* Per-frame update of every listener object (vtable +0x10). */
#pragma cplusplus on
void fn_1_27750(void)
{
    M741LST *end;
    M741LST *it;
    LNODE_741 *first;
    LNODE_741 *f2;

    first = (LNODE_741 *)lbl_1_bss_1FC[0];
    f2 = first;
    it = (M741LST *)f2;
    end = (M741LST *)lbl_1_bss_1FC;

    while (it != end) {
        M741LST *next;

        ((M725VLst *)it)->Update4();
        next = (M741LST *)it->node.next;
        it = next;
    }
}
#pragma cplusplus reset

/* Deletes every listener object, last first, until the list is empty. */
#pragma cplusplus on
void fn_1_277C0(void)
{
    while (!M725_ListEmpty((LNODE *)lbl_1_bss_1FC)) {
        LNODE_741 *tmp = (LNODE_741 *)lbl_1_bss_1FC[1];
        LNODE_741 *tmp2 = tmp;
        M741LST *o = (M741LST *)tmp2;

        if (o != 0) {
            o = (M741LST *)((M725VLst *)o)->Dtor(1);
        }
    }
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_27888 <- m784DLL:fn_1_F724 (100%) */
s32 fn_1_27888(void)
{
    return lbl_1_bss_204;
}

/* Static initializer: empty listener list, destroyed at exit by fn_1_278F0. */
void fn_1_27898(void)
{
    LNODE *l;
    LNODE *l2;

    l = (LNODE *)lbl_1_bss_1FC;
    fn_1_26C50((M782LNODE *)l);
    l2 = l;
    fn_1_1B740(l2, fn_1_278F0, (void **)&lbl_1_bss_1F0);
}

/* fn_1_278F0 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_278F0(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_26C5C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
/* fn_1_27948 <- m784DLL:GameShell_ctor (100%) */
GAMESHELL *fn_1_27948(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_58 = thisP;
    thisP->vtbl = &lbl_1_data_7B8;
    thisP->mode = 0;
    thisP->retHis = 1;
    fn_1_2FFB4();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

/* fn_1_279CC <- m784DLL:GameShell_dtor (98%) */
GAMESHELL *fn_1_279CC(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_7B8;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = lbl_1_bss_58;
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
            lbl_1_bss_58 = NULL;
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_27AD4 <- m702DLL:GameShell_Start (96%) */
#pragma cplusplus on
void fn_1_27AD4(GAMESHELL *volatile shell, s32 objMax, s32 prio)
{
    OMOBJMAN *objMan = omInitObjMan((s16)objMax, prio);

    omGameSysInit(objMan);
    ((GameShellV *)shell)->Setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, fn_1_27BD4);
}
#pragma cplusplus reset

/* fn_1_27B58 <- m783DLL:fn_1_212A4 (95%) */
/* Shell start for actor minigames: the object manager comes from MgActorObjectSetup. */
#pragma cplusplus on
void fn_1_27B58(GAMESHELL *volatile shell)
{
    OMOBJMAN *objMan = MgActorObjectSetup();

    ((GameShellV *)shell)->Setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, fn_1_27BD4);
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_27BC0 <- m784DLL:fn_1_20628 (100%) */
void fn_1_27BC0(void)
{
    lbl_1_bss_215 = 1;
}

/* fn_1_27BD4 <- m702DLL:GameShell_ObjFunc (100%) */
void fn_1_27BD4(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_28290();
        if (lbl_1_bss_215 == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_27CE4;
    } else {
        GAMESHELL *shell = ShellGet_702();

        fn_1_27C78(shell);
    }
}

/* fn_1_27C78 <- m702DLL:GameShell_IsFinal (99%) */
#pragma cplusplus on
void fn_1_27C78(GAMESHELL *shell)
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
#pragma cplusplus reset

/* fn_1_27CE4 <- m702DLL:GameShell_ExitObjFunc (99%) */
#pragma cplusplus on
void fn_1_27CE4(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet_702();
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        fn_1_27C78(shell);
        return;
    }
    ((GameShellV *)shell)->OnExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((GameShellV *)del)->Dtor(1);
    }
    CharModelKill(-1);
    if (lbl_1_bss_214 == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma cplusplus reset

/* fn_1_27DE0 <- m783DLL:fn_1_2152C (99%) */
/* Adds a player to the first free winner slot. */
void fn_1_27DE0(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_58;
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

/* fn_1_27E54 <- m783DLL:fn_1_215A0 (99%) */
/* True when the player is in the shell winner list. */
s32 fn_1_27E54(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_58;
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

/* fn_1_27EC8 <- m783DLL:fn_1_21614 (99%) */
void fn_1_27EC8(void)
{
    GAMESHELL *a = lbl_1_bss_58;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

/* fn_1_27F28 <- m783DLL:fn_1_21674 (99%) */
void fn_1_27F28(void)
{
    GAMESHELL *a = lbl_1_bss_58;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

/* fn_1_27F88 <- m783DLL:fn_1_216D4 (89%) */
#pragma cplusplus on
u8 fn_1_27F88(void)
{
    GAMESHELL *tmp = lbl_1_bss_58;
    GAMESHELL *s = tmp;
    GAMESHELL *shell = s;
    u8 done = 0;

    if (!GMesStatGet(-1)) {
        bool idle = shell->mode <= 0;

        if (idle) {
            done = 1;
        }
    }
    return done;
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_28004 <- m782DLL:fn_1_1C7B8 (92%) */
/* Show the result window: players are ranked by their GwPlayerConf group (lower first). */
void fn_1_28004(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = lbl_1_bss_58;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_20C;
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

#pragma dont_inline off
/* fn_1_281E4 <- m783DLL:fn_1_21930 (99%) */
/* Shows the record message (not in battle minigames). */
void fn_1_281E4(s32 volatile record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = lbl_1_bss_58;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

#pragma dont_inline reset
/* fn_1_28264 <- m784DLL:WipeFadeIn (100%) */
void fn_1_28264(void)
{
    WipeCreate(1, 5, 60);
}

#pragma dont_inline off
/* fn_1_28290 <- m702DLL:WipeFadeOut (100%) */
void fn_1_28290(void)
{
    WipeCreate(2, 0, 60);
}

#pragma dont_inline reset
/* fn_1_282BC <- m784DLL:GameShell_Finish (100%) */
void fn_1_282BC(void)
{
    lbl_1_bss_214 = 1;
    omSysExitReq = 1;
}

/* fn_1_282E0 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_282E0(void)
{
}

/* fn_1_282E4 <- m784DLL:GameShell_FadeOutWait (100%) */
void fn_1_282E4(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        fn_1_30188(thread, 0);
    }
}

/* fn_1_28344 <- m784DLL:GameShell_FadeInWait (100%) */
void fn_1_28344(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        fn_1_30188(thread, 0);
    }
}

/* fn_1_283A4 <- m784DLL:fn_1_BBB0 (100%) */
/* Singleton base dtor: clears lbl_1_bss_58. */
void *fn_1_283A4(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_58 = NULL;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_28400 <- m784DLL:fn_1_6FA8 (100%) */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_28400(void)
{
    lbl_1_bss_208 = fn_1_23F8(2);
    lbl_1_bss_20C = (s32)fn_1_247C(3.5);
    lbl_1_bss_210 = (s32)fn_1_247C(3.5);
}

/* fn_1_28480 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_28480(void)
{
}

#pragma dont_inline off
/* fn_1_28484 <- m784DLL:fn_1_1EA14 (100%) */
/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_28484(M784MODELREC *thisP)
{
    if (lbl_1_bss_218 != 0) {
        fn_1_28A48(thisP, 0x4000);
    }
    if (lbl_1_bss_219 != 0) {
        fn_1_28A48(thisP, 0x40000040);
        fn_1_28A48(thisP, 0x40000001);
    }
}

/* fn_1_28500 <- m784DLL:fn_1_1EA90 (100%) */
M784MODELREC *fn_1_28500(M784MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_28484(thisP);
    return thisP;
}

/* fn_1_2859C <- m784DLL:fn_1_1EB2C (100%) */
M784MODELREC *fn_1_2859C(M784MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_285E0(thisP, dataNum);
    return thisP;
}

/* fn_1_285E0 <- m784DLL:fn_1_1EB70 (100%) */
void fn_1_285E0(M784MODELREC *thisP, s32 dataNum)
{
    fn_1_28A00(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_28484(thisP);
}

/* fn_1_28680 <- m784DLL:fn_1_1EC10 (100%) */
void *fn_1_28680(M784MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_28484(thisP);
    return thisP;
}

/* fn_1_2871C <- m784DLL:fn_1_1ECAC (100%) */
/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_2871C(s32 n)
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

/* fn_1_28788 <- m784DLL:fn_1_1ED18 (100%) */
M784MODELREC *fn_1_28788(M784MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_2871C(kind));

    thisP->model = id;
    fn_1_28484(thisP);
    return thisP;
}

/* fn_1_2889C <- m784DLL:fn_1_1EE2C (100%) */
/* Copy constructor: link to the source model. */
M784MODELREC *fn_1_2889C(M784MODELREC *thisP, M784MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_28484(thisP);
    return thisP;
}

/* fn_1_2894C <- m784DLL:fn_1_1EEDC (100%) */
M784MODELREC *fn_1_2894C(M784MODELREC *thisP, M784MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_28484(thisP);
    return thisP;
}

/* fn_1_28A00 <- m784DLL:fn_1_1EF90 (99%) */
/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_28A00(M784MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

/* fn_1_28A48 <- m784DLL:fn_1_1EFD8 (100%) */
void fn_1_28A48(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

/* fn_1_28A80 <- m784DLL:fn_1_1F010 (100%) */
void fn_1_28A80(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

/* fn_1_28AB8 <- m784DLL:fn_1_1F048 (100%) */
u32 fn_1_28AB8(M784MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* fn_1_28AEC <- m784DLL:fn_1_1F07C (100%) */
/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_28AEC(M784MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

/* fn_1_28B68 <- m784DLL:fn_1_1F0F8 (100%) */
void fn_1_28B68(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_28BB0 <- m784DLL:fn_1_1F140 (100%) */
Vec *fn_1_28BB0(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

/* fn_1_28BF8 <- m784DLL:fn_1_1F188 (100%) */
void fn_1_28BF8(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_28C40 <- m784DLL:fn_1_1F1D0 (100%) */
Vec *fn_1_28C40(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* fn_1_28C88 <- m784DLL:fn_1_1F218 (100%) */
/* Y rotation only. */
void fn_1_28C88(M784MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

/* fn_1_28CD8 <- m784DLL:fn_1_1F268 (100%) */
f32 fn_1_28CD8(M784MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

/* fn_1_28D14 <- m784DLL:fn_1_1F2A4 (100%) */
void fn_1_28D14(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_28D5C <- m784DLL:fn_1_1F2EC (100%) */
void fn_1_28D5C(M784MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

/* fn_1_28DA4 <- m784DLL:fn_1_1F334 (100%) */
void fn_1_28DA4(M784MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

/* fn_1_28DDC <- m784DLL:fn_1_1F36C (100%) */
void fn_1_28DDC(M784MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

/* fn_1_28E14 <- m784DLL:fn_1_1F3A4 (100%) */
void fn_1_28E14(M784MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

/* fn_1_28E4C <- m784DLL:fn_1_1F3DC (100%) */
u8 fn_1_28E4C(M784MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

#pragma dont_inline on
/* fn_1_28E98 <- m782DLL:fn_1_1D64C (100%) */
/* Light params of the named light object of the model. */
void fn_1_28E98(M782MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)m->id, name);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

/* fn_1_28F00 <- m782DLL:fn_1_1D6B4 (100%) */
void fn_1_28F00(M782MODEL *m, u8 dynamicF)
{
    Hu3DModelLightInfoSet(m->id, (u8)!dynamicF);
}

#pragma dont_inline off
/* fn_1_28F44 <- m784DLL:fn_1_1F4D4 (100%) */
/* Ambient colour (R, B, G order as stored). */
void fn_1_28F44(M784MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

/* fn_1_28F88 <- m784DLL:fn_1_1F518 (100%) */
void fn_1_28F88(M784MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

/* fn_1_28FA8 <- m784DLL:fn_1_1F538 (100%) */
Mtx *fn_1_28FA8(M784MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

/* fn_1_28FC8 <- m784DLL:fn_1_1F558 (100%) */
void fn_1_28FC8(M784MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

/* fn_1_29030 <- m784DLL:fn_1_1F5C0 (100%) */
void fn_1_29030(M784MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

/* fn_1_29074 <- m784DLL:fn_1_1F604 (100%) */
M784NODE *fn_1_29074(M784MODELREC *thisP, const char *name)
{
    M784NODE *obj = (M784NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* fn_1_290C0 <- m784DLL:fn_1_1F650 (100%) */
/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_290C0(M784MODELREC *thisP, M784VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            fn_1_353C((M781INTVEC *)out, (s32 *)at, 1, (s32 *)(void **)obj);
        }
    }
}

/* fn_1_2916C <- m784DLL:fn_1_1F6FC (100%) */
void fn_1_2916C(M784MODELREC *thisP, M784VEC *out, char *name)
{
    M784VEC tmp;
    M784VEC *a = &tmp;
    M784VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_1D7B4((M783VEC *)b, 1, (s32 *)&name);
    fn_1_29324(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        fn_1_1BA10(d);
    }
}

#pragma dont_inline reset
/* fn_1_29204 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_29204(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1BA10(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_29298 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_29298(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1BA10(d);
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_29324 <- m784DLL:fn_1_1F8B4 (94%) */
void fn_1_29324(M784MODELREC *thisP, M784VEC *out, M784VEC *names)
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
            fn_1_353C((M781INTVEC *)out, (s32 *)at, 1, (s32 *)o2);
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
                    er = (char **)fn_1_2A0AC(out, (void **)it);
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

/* fn_1_294A0 <- m784DLL:fn_1_1FA30 (100%) */
void fn_1_294A0(M784MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

/* fn_1_294D0 <- m784DLL:fn_1_1FA60 (100%) */
/* Object visibility bits live in the const data (+8) flags. */
void fn_1_294D0(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

/* fn_1_29534 <- m784DLL:fn_1_1FBF0 (100%) */
void fn_1_29534(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

/* fn_1_29598 <- m784DLL:fn_1_1FB28 (100%) */
void fn_1_29598(M784MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

/* fn_1_295C8 <- m784DLL:fn_1_1FB58 (100%) */
void fn_1_295C8(M784MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

/* fn_1_295F8 <- m784DLL:fn_1_1FB88 (100%) */
void fn_1_295F8(M784MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

/* fn_1_29630 <- m784DLL:fn_1_1FBC0 (100%) */
void fn_1_29630(M784MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

/* fn_1_29660 <- m784DLL:fn_1_1FBF0 (100%) */
void fn_1_29660(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* fn_1_296C4 <- m784DLL:fn_1_1FC54 (100%) */
/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_296C4(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

/* fn_1_29724 <- m784DLL:fn_1_1FCB4 (100%) */
void fn_1_29724(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

/* fn_1_29784 <- m784DLL:fn_1_1FD14 (100%) */
void fn_1_29784(M784MODELREC *thisP, char *objName)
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

/* fn_1_29818 <- m784DLL:fn_1_1FDA8 (100%) */
void fn_1_29818(M784MODELREC *thisP, char *objName)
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

/* fn_1_298AC <- m784DLL:fn_1_1FE3C (100%) */
Vec *fn_1_298AC(M784MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

/* fn_1_298FC <- m784DLL:fn_1_1FE8C (100%) */
void fn_1_298FC(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

/* fn_1_29934 <- m784DLL:fn_1_1FEC4 (100%) */
void fn_1_29934(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

/* fn_1_2996C <- m784DLL:fn_1_1FEFC (100%) */
void fn_1_2996C(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

/* fn_1_299A4 <- m784DLL:fn_1_1FF34 (100%) */
/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_299A4(M784MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

/* fn_1_29A1C <- m784DLL:fn_1_1FFAC (100%) */
f32 fn_1_29A1C(M784MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

/* fn_1_29AA0 <- m784DLL:fn_1_20030 (100%) */
f32 fn_1_29AA0(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

/* fn_1_29AD4 <- m784DLL:fn_1_20064 (100%) */
f32 fn_1_29AD4(M784MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

/* fn_1_29B08 <- m784DLL:fn_1_20098 (100%) */
f32 fn_1_29B08(M784MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

/* fn_1_29B3C <- m784DLL:fn_1_200CC (100%) */
f32 fn_1_29B3C(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

/* fn_1_29B70 <- m784DLL:fn_1_20100 (100%) */
f32 fn_1_29B70(M784MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

/* fn_1_29BA4 <- m784DLL:fn_1_20134 (100%) */
/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_29BA4(M784MODELREC *thisP, f32 speed, u8 inFrames)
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

/* fn_1_29CAC <- m784DLL:fn_1_2023C (100%) */
void fn_1_29CAC(M784MODELREC *thisP, f32 speed, u8 inFrames)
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

/* fn_1_29D4C <- m784DLL:fn_1_202DC (100%) */
u8 fn_1_29D4C(M784MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* fn_1_29DB4 <- m784DLL:fn_1_20344 (100%) */
/* Shape motion finished? (1 when there is none) */
s32 fn_1_29DB4(M784MODELREC *thisP)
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

/* fn_1_29EDC <- m784DLL:fn_1_2046C (100%) */
u8 fn_1_29EDC(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

/* fn_1_29F20 <- m784DLL:fn_1_204B0 (100%) */
void fn_1_29F20(M784MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

/* fn_1_29F50 <- m784DLL:fn_1_204E0 (100%) */
void fn_1_29F50(M784MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

/* fn_1_29F80 <- m784DLL:fn_1_20510 (100%) */
void fn_1_29F80(M784MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

/* fn_1_29FC0 <- m784DLL:fn_1_20550 (100%) */
void fn_1_29FC0(M784MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

/* fn_1_2A000 <- m784DLL:fn_1_20590 (100%) */
void fn_1_2A000(M784MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

/* fn_1_2A030 <- m784DLL:fn_1_205C0 (100%) */
/* Moves model `dst` to the position of an object of this model. */
void fn_1_2A030(M784MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

/* fn_1_2A084 <- m784DLL:fn_1_20628 (100%) */
void fn_1_2A084(void)
{
    lbl_1_bss_218 = 1;
}

/* fn_1_2A098 <- m784DLL:fn_1_20628 (100%) */
void fn_1_2A098(void)
{
    lbl_1_bss_219 = 1;
}

/* fn_1_2A0AC <- m784DLL:fn_1_2063C (100%) */
void **fn_1_2A0AC(M784VEC *v, void **it)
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
/* fn_1_2A13C <- m784DLL:fn_1_206CC (100%) */
/* init_genrand. */
void fn_1_2A13C(M784MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* fn_1_2A1B0 <- m784DLL:fn_1_20740 (100%) */
/* init_by_array. */
void fn_1_2A1B0(M784MT *r, u32 *key, u32 len)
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
/* fn_1_2A374 <- m784DLL:fn_1_20904 (100%) */
u32 fn_1_2A374(M784MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C00[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C00[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_C00[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* fn_1_2A500 <- m784DLL:fn_1_20A90 (100%) */
/* genrand_int31: the tempered word >> 1. */
u32 fn_1_2A500(M784MT *r)
{
    return fn_1_2A374(r) >> 1;
}

/* fn_1_2A698 <- m784DLL:fn_1_20C28 (100%) */
/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_2A698(M784MT *r)
{
    return fn_1_2A374(r) * 2.3283064e-10f;
}

/* fn_1_2A85C <- m784DLL:fn_1_20DEC (100%) */
f32 fn_1_2A85C(M784MT *r)
{
    return fn_1_2A374(r) * 2.3283064e-10f;
}

/* fn_1_2AA20 <- m784DLL:fn_1_20FB0 (100%) */
f32 fn_1_2AA20(M784MT *r)
{
    return (0.5f + fn_1_2A374(r)) * 2.3283064e-10f;
}

/* fn_1_2ABF4 <- m784DLL:fn_1_21184 (100%) */
f64 fn_1_2ABF4(M784MT *r)
{
    u32 a = fn_1_2A374(r) >> 5;
    u32 b = fn_1_2A374(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

/* fn_1_2AF6C <- m784DLL:fn_1_214FC (100%) */
f32 fn_1_2AF6C(M784MT *r)
{
    u32 v = fn_1_2A374(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
/* fn_1_2B13C <- m784DLL:RandSeed (100%) */
/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void fn_1_2B13C(u32 seed)
{
    fn_1_2A13C(&lbl_1_bss_220, seed);
}

/* fn_1_2B16C <- m784DLL:fn_1_22C84 (100%) */
u32 fn_1_2B16C(void)
{
    return fn_1_2A500(&lbl_1_bss_220);
}

/* fn_1_2B194 <- m784DLL:RandMod (100%) */
/* Random integer in 0..n-1 (0 when n == 0). */
s32 fn_1_2B194(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_2A500(&lbl_1_bss_220) % n;
    }
    return r;
}

/* fn_1_2B1F0 <- m784DLL:fn_1_22C84 (100%) */
f32 fn_1_2B1F0(void)
{
    return fn_1_2AF6C(&lbl_1_bss_220);
}

/* fn_1_2B218 <- m784DLL:fn_1_22CAC (100%) */
f32 fn_1_2B218(f32 scale)
{
    return scale * fn_1_2ABF4(&lbl_1_bss_220);
}

/* fn_1_2B250 <- m784DLL:fn_1_22CE4 (100%) */
/* Random float in [a, b). */
f32 fn_1_2B250(f32 a, f32 b)
{
    return a + (b - a) * fn_1_2A698(&lbl_1_bss_220);
}

/* fn_1_2B2A0 <- m784DLL:fn_1_22D34 (100%) */
void fn_1_2B2A0(void)
{
    fn_1_2A13C(&lbl_1_bss_220, 5489);
}
