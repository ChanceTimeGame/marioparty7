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
#define STD_NEW fn_1_12BF4
#define STD_DELETE fn_1_12CF4
#include "REL/std_views.h"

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
struct M711Vec_s;
struct M711EvMap_s;
struct M711EvNode_s;
extern void ThreadBaseNop(void);
/* Timer wrapper object (bss_58): fn_1_B798 builds it with a 0x708 frame MgTimer. */
typedef struct M711Timer_s M711TIMER; /* defined after M711DELEGATE */
/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
typedef struct M711IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M711INTVEC;
/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M711Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M711GAME;
typedef struct M711Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M711DELEGATE;
/* Timer wrapper object (bss_58, size 0x2C). The broadcaster base is at +0, the engine base object at +4. */
struct M711Timer_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl0C;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ MGTIMER *timer;
    /* 0x18 */ u8 started; /* set once elapsed passes 270 (the MgTimer is then switched on) */
    /* 0x19 */ u8 unk19;
    /* 0x1C */ f32 elapsed; /* frames/60 since the state started (compared with 270) */
    /* 0x20 */ M711DELEGATE cb;
};
extern int printf(const char *fmt, ...);
struct M711Look_s;
struct M711Pose_s;
extern void *lbl_1_bss_C;   /* view singleton */
extern void *lbl_1_bss_24;  /* view singleton */
extern void *lbl_1_bss_14;  /* view singleton */
extern void *lbl_1_bss_20;  /* view singleton */
extern void *lbl_1_bss_10;  /* view singleton */
extern void *lbl_1_bss_1C;  /* view singleton */
extern void *lbl_1_bss_18;  /* view singleton */
extern void *lbl_1_bss_380; /* view singleton */
extern void *lbl_1_bss_3A4; /* view singleton */
extern void *lbl_1_bss_28;  /* view singleton */
typedef struct M711ModelRec_s {
    /* 0x00 */ s16 model;
} M711MODELREC;
/* Scale node of a cell model (fn_1_1F604 returns it): only the scale vector is touched. */
typedef struct M711Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M711NODE;
/* One cell of the model set grid (0x38 bytes): a model with a velocity, a position and a home position. */
typedef struct M711Cell_s {
    /* 0x00 */ M711MODELREC *mdl;
    /* 0x04 */ Vec vel;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec home;
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ M711NODE *node;
} M711CELL;
/* Model set singleton (bss_28, size 0x670): 3 sets of 4 models (rec = camera models) and a 4 x 6 grid with delegate. */
typedef struct M711ModelSet_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M711MODELREC *bg;
    /* 0x018 */ M711MODELREC *rec[4];
    /* 0x028 */ M711MODELREC *rec2[4];
    /* 0x038 */ M711MODELREC *marks[4][6];
    /* 0x098 */ u8 pad98[0xF8 - 0x98];
    /* 0x0F8 */ s32 arr[4][2];
    /* 0x118 */ s32 timer;
    /* 0x11C */ M711CELL cells[4][6];
    /* 0x65C */ u8 pad65C[4];
    /* 0x660 */ s32 sound;
    /* 0x664 */ M711DELEGATE cb;
} M711MODELSET;
/* Marker (size 0x78): a textured quad that follows one entity and fades in when it is close to a row. */
typedef struct M711Mark_s {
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
    /* 0x58 */ s32 row;  /* row (player) index */
    /* 0x5C */ s32 texIdx;
    /* 0x60 */ s32 mode;
    /* 0x64 */ f32 scale;
    /* 0x68 */ u8 unk68;
    /* 0x69 */ u8 pad69[3];
    /* 0x6C */ M711DELEGATE cb;
} M711MARK;
/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M711View_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ u8 pad14[0x1B4 - 0x14];
    /* 0x1B4 */ u8 sub1B4[0x1DC - 0x1B4];
    /* 0x1DC */ s32 timer;   /* frames until the slide-out starts */
    /* 0x1E0 */ s32 vals[4]; /* camera viewport widths that shrink to targets */
    /* 0x1F0 */ u8 pad1F0[0x1FC - 0x1F0];
    /* 0x1FC */ u8 movieActive;
    /* 0x1FD */ u8 pad1FD[3];
    /* 0x200 */ M711DELEGATE cb;
} M711VIEW;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */
/* One entry per camera bit: the range a sound pans over. */
typedef struct M711SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M711SNDVIEW;
/* Value range lo..hi, distance range near..far. */
typedef struct M711Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M711RANGE;
extern char lbl_1_data_648[];
extern char lbl_1_data_88F[];
extern char lbl_1_data_680[];
extern s32 lbl_1_rodata_8B0;
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);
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
typedef struct M711Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M711LOOK;
/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M711Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M711VEC;
typedef struct M711CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M711CAMENT;
/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_124C8. */
typedef struct M711Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M711VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M711VEC b; /* f32[] sphere radii */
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
} M711SOLVE;
/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M711Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M711VPORT;
/* Camera pose: position and orientation quaternion. */
typedef struct M711Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M711POSE;
/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M711CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M711CAMMOTION;
/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M711Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M711PTMF;
/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M711Bound_s {
    /* 0x0 */ M711PTMF mfn;
    /* 0xC */ void *obj;
} M711BOUND;
/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M711Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M711BOUND bound;
} M711FUNCTOR;
/* Listener set node (std::set<M711FUNCTOR *>, 0x10 bytes). */
typedef struct M711FnNode_s {
    /* 0x0 */ struct M711FnNode_s *left;
    /* 0x4 */ struct M711FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M711FUNCTOR *key;
} FNNODE;
/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M711FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;
/* map<s32, set>::value_type. */
typedef struct M711EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;
/* Event map node (0x1C bytes). */
typedef struct M711EvNode_s {
    /* 0x0 */ struct M711EvNode_s *left;
    /* 0x4 */ struct M711EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;
/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M711EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;
/* An event: key plus two payload words. */
typedef struct M711EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M711EVMSG;
/* A queued event: due time follows the message. */
typedef struct M711QEnt_s {
    /* 0x0 */ M711EVMSG msg;
    /* 0xC */ f32 time;
} M711QENT;
/* The event hub (0x28 bytes, singleton lbl_1_bss_E8). */
typedef struct M711EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M711VEC queue; /* heap of M711QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M711EVHUB;
/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M711FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;
typedef struct M711EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;
extern void *lbl_1_bss_3A4;
/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M711LNode_s {
    /* 0x0 */ struct M711LNode_s *next;
    /* 0x4 */ struct M711LNode_s *prev;
} LNODE;
/* Base of every engine object (see fn_1_1AE5C): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M711Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M711OBJ;
typedef struct M711RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;
/* std::map node (0x14 bytes). */
typedef struct M711RegNode_s {
    /* 0x0 */ struct M711RegNode_s *left;
    /* 0x4 */ struct M711RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;
/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M711RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;
/* Registry singleton (bss_14, built by fn_1_1AFA4): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M711Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M711REG;
typedef struct M711RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;
extern void fn_1_1DD84(LNODE *head, void (*fn)(void *obj));
/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M711Lsn_s {
    struct M711Lsn_s *next;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);
/* Mersenne twister state: 624 words and the index. */
typedef struct M711MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M711MT;
/* std::vector<s16> layout. */
typedef struct M711S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M711S16VEC;
extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);

/* Message passed to the per-class state handlers; the type is at +4. */
typedef struct M711Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M711MSG;
struct M711Player_s;
struct M711Ctrl_s;
/* Controller vtable (human 0x2C byte and AI 0x50 byte controllers share the layout). */
typedef struct M711CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M711Ctrl_s *(*dtor)(struct M711Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M711Ctrl_s *ctrl, M711MSG *msg);
    /* 0x10 */ void (*update)(struct M711Ctrl_s *ctrl, struct M711Player_s *player);
} M711CTRLVTBL;
typedef struct M711Ctrl_s M711CTRL;
typedef struct M711Player_s M711PLAYER;
/* Camera focus node (0x1C): linked into the list at bss_178; val/flags are bitfields. */
typedef struct M711Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M711Focus_s *next;
} M711FOCUS;
typedef struct M711Flags_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
} M711FLAGS;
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
typedef struct M711LNode_s M711LNODE;
typedef struct M711LNode_s LNODE_741;
struct M711Shot_s;
void fn_1_26AA0(M711LNODE *head, void (*f)(void *));
typedef struct M711Shot_s M711SHOT;
/* Second flying object kind (list lbl_1_bss_45C, size 0x4C): also carries a target slot. */
typedef struct M711Shot2_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 dead;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 frame;
    /* 0x40 */ s32 target;
    /* 0x44 */ s32 sound;
    /* 0x48 */ M711MODELREC model;
} M711SHOT2;
/* Listener object base (lbl_1_data_2C vtable): list node, vtable, phase bits. */
typedef struct M711Listener_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
} M711LISTENER;
void fn_1_2D3C(LNODE *list, void (*func)(M711SHOT2 *));
/* Particle effect instance: one Hu3D particle model kept in one of seven effect lists. */
typedef struct M711Fx_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model;
    /* 0x0C */ s32 time;
} M711FX; /* size 0x10 */
/* Effect resources: listener that owns the three particle textures and updates every effect list. */
typedef struct M711FxRes_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ ANIMDATA *anim[3];
} M711FXRES; /* size 0x1C */
/* Arena: the floor model plus four walls that rise from below at the start (each with a landing sound). */
typedef struct M711Field_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ M711MODELREC floor;
    /* 0x12 */ M711MODELREC wall[4];
    /* 0x1C */ Vec wallPos[4];
    /* 0x4C */ u8 wallUp[4];
} M711FIELD; /* size 0x50 */
/* Vehicle of the solo player (team 0): a tank; parts 1-4 are the two treads (two models each, animated by time).
   When knocked out (unk0) the parts fly apart with vel/spin. */
typedef struct M711Tank_s {
    /* 0x00 */ u8 unk0; /* knocked out */
    /* 0x01 */ u8 hidden;
    /* 0x02 */ M711MODELREC part[5];
    /* 0x0C */ struct {
        f32 time[2]; /* 0..1, wraps */
        f32 len[2];  /* motion length of the two models */
    } tread[2];
    /* 0x2C */ Vec pos[5];
    /* 0x68 */ Vec rot[5];
    /* 0xA4 */ Vec vel[5];
    /* 0xE0 */ Vec spin[5];
} M711TANK; /* size 0x11C */
/* Vehicle of a team player (team 1): a kart; part 0 is the body (per player), 1-6 the wheels. When knocked out
   (unk0) the parts fly apart with vel/spin. */
typedef struct M711Kart_s {
    /* 0x00 */ u8 unk0; /* knocked out */
    /* 0x01 */ u8 hidden;
    /* 0x02 */ M711MODELREC part[7];
    /* 0x10 */ Vec pos[7];
    /* 0x64 */ f32 steer;
    /* 0x68 */ Vec rot[7];
    /* 0xBC */ Vec vel[7];
    /* 0x110 */ Vec spin[7];
} M711KART; /* size 0x164 */
typedef struct M711It_s {
    s32 *p;
    s32 unk;
} M711IT;
typedef struct M711LNode_s_725u {
    /* 0x0 */ struct M711LNode_s_725u *next;
    /* 0x4 */ struct M711LNode_s_725u *prev;
} LNODE_725u;
typedef struct M711Obj_s_725u {
    /* 0x0 */ LNODE_725u node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M711OBJ_725u;
typedef struct M711GVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M711GVEC;
typedef struct M711Shadow_s {
    /* 0x00 */ M711OBJ_725u base;
    /* 0x10 */ M711VPORT cfg;
    /* 0x34 */ u16 camBit;
    /* 0x36 */ u8 enable : 1;
    u8 flags : 7;
    /* 0x38 */ Vec dir;
    /* 0x44 */ M711INTVEC slotA[16];
    /* 0x104 */ M711INTVEC slotB[16];
} M711SHADOW;
typedef struct M711ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M711SHBUF;
typedef struct IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} INTVEC;
#define VEC_MAX 0x3FFFFFFF
void __destroy_arr(
    void *ptr,
    void *dtor,
    u32 size,
    u32 count
);
/* Shadow .data (0x918..0x980): a 4 byte zero word, the vtable (deleting destructor, collect), three messages. */
static u8 lbl_1_data_918[4] = {0, 0, 0, 0};
M711SHADOW *fn_1_235B8(M711SHADOW *s, s16 del);
struct M711Shadow_s_m779;
void fn_1_23E7C(struct M711Shadow_s_m779 *s);
static void *lbl_1_data_91C[4] = {NULL, NULL, (void *)fn_1_235B8, (void *)fn_1_23E7C};
static char lbl_1_data_92C[] = "vector::insert length error\n";
static char lbl_1_data_949[] = "Memory allocation failure";
static char lbl_1_data_963[] = "vector::assign length error\n";
/* Shadow .rodata (0xCE0..0xD18): camera and projection constants. */
static const f32 lbl_1_rodata_CE0 = 0.0f;
static const f32 lbl_1_rodata_CE4 = 1.0f;
static const f64 lbl_1_rodata_CE8 = 3.141592653589793;
static const f32 lbl_1_rodata_CF0 = 0.5f;
static const f64 lbl_1_rodata_CF8 = 180.0;
static const f32 lbl_1_rodata_D00 = 0.4f;
static const f32 lbl_1_rodata_D04 = 8.0f;
static const f32 lbl_1_rodata_D08 = 0.1f;
static const f64 lbl_1_rodata_D10 = 255.0;
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;
/* OS thread plus the heap stack it runs on (thread.cpp). */
typedef struct M711OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M711OSTHREAD;
extern void *__construct_array(
    void *ptr,
    void *ctor,
    void *dtor,
    u32 count,
    u32 size
);
static u32 VecAllocMax_725u(void);
static u32 VecMaxSize2_725u(INTVEC *vec);
static u32 VecMaxSize_725u(INTVEC *vec);
static u32 VecCapacity_725u(INTVEC *vec);
static s32 VecDist3(s32 **first, s32 **last);
static s32 VecDist2(s32 **first, s32 **last);
static s32 VecDist(s32 **first, s32 **last);
static s32 *VecBegin(INTVEC *v);
static s32 *VecAlloc(INTVEC *v, u32 n);
/* A target marker: lives in the circular list lbl_1_bss_C, drawn by a model at +0x3C. */
typedef struct Tgt_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE cb; /* state callback: data_0 = idle, data_C = collected */
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 done; /* set when the model animation has finished */
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ s32 rnd; /* running phase counter, seeded from the random generator */
    /* 0x34 */ s32 kind;
    /* 0x38 */ s32 id;
    /* 0x3C */ M711MODELREC model;
} TGT;
typedef struct Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ u8 broadcaster[0x30];
    /* 0x398 */ u8 timer[8];
} GAME;
typedef struct Deb_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE cb; /* state callback: data_48 = fly, data_60 = done */
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 done; /* set when the debris has left the arena */
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot; /* only the yaw (+0x34) is used */
    /* 0x3C */ s32 count;
    /* 0x40 */ M711MODELREC model;
} DEB;
typedef struct World_s {
    /* 0x000 */ LNODE node; /* registered in the object list lbl_1_bss_3B4 */
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u32 flags;           /* bit n set while the event n is pending */
    /* 0x010 */ M711MODELREC cam;    /* arena model; its callback is fn_1_3AF4 */
    /* 0x014 */ s32 kind[40];        /* marker kind per slot, from lbl_1_rodata_E8 */
    /* 0x0B4 */ Vec pos[40];         /* marker positions */
    /* 0x294 */ M711MODELREC mdl[5]; /* marker models: 0 = kind 4 (bonus), 1..4 = kinds 0..3 */
} WORLD;
extern LNODE lbl_1_bss_3B4;
typedef struct Par_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model; /* Hu3D particle model id */
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ s32 count;
} PAR;
/* Sprite and particle resources loaded by fn_1_5DB0 (singleton lbl_1_bss_14). */
typedef struct Res_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ ANIMDATA *anim[2]; /* [0] = spark sheet, [1] = smoke sheet */
} RES;
extern u8 lbl_1_rodata_184[8][4];
/* One player view of the camera rig (size 0x44): eye, up, target, goal eye, goal target, flag. */
typedef struct CamView_s {
    /* 0x00 */ M711CAMENT e;
    /* 0x3C */ u8 pad3C[4];
    /* 0x40 */ u8 flag;
    /* 0x41 */ u8 pad41[3];
} CAMVIEW;
typedef struct Cam_s {
    /* 0x000 */ LNODE node;
    /* 0x008 */ void *vtbl;
    /* 0x00C */ int flags; /* bit n set while event n is pending */
    /* 0x010 */ f32 viewW; /* split point of the four viewports */
    /* 0x014 */ f32 viewH;
    /* 0x018 */ u8 pad18[4];
    /* 0x01C */ CAMVIEW view[4];
    /* 0x12C */ u8 sub12C[0x24];
    /* 0x150 */ s32 state;
    /* 0x154 */ M711DELEGATE cb;
    /* 0x160 */ u8 pad160[4];
    /* 0x164 */ s32 mode;
} CAM;
typedef struct Glow_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ M711MODELREC mdl0; /* lit model */
    /* 0x12 */ M711MODELREC mdl1; /* flash model */
    /* 0x14 */ u8 on;
} GLOW;
typedef struct Player_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE cb; /* state callback (data_168 = initial) */
    /* 0x14 */ s32 idx;         /* slot 0..3 */
    /* 0x18 */ s32 chr;         /* character number */
    /* 0x1C */ s32 pad;         /* controller port, -1 for COM */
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
    /* 0x64 */ Vec prev;  /* position of the previous frame */
    /* 0x70 */ Vec delta; /* pos - prev */
    /* 0x7C */ Vec unk7C;
    /* 0x88 */ M711MODELREC body;
    /* 0x8A */ M711MODELREC marker;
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
typedef struct Hud_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ u8 on;
    /* 0x11 */ u8 pad11;
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 unk13;
    /* 0x14 */ struct {
        u8 pad0[0xC];
        f32 val;
        u8 pad10[0x2C - 0x10];
    } panel[4];
} HUD;
/* One HUD panel: score box, score number and their layout. */
typedef struct HudPanel_s {
    /* 0x00 */ s16 box; /* MgScoreBox id */
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ MGSCORE *score;
    /* 0x08 */ u8 flag;
    /* 0x09 */ u8 pad9[3];
    /* 0x0C */ f32 val;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ s32 value;
    /* 0x18 */ f32 bx;
    /* 0x1C */ f32 by;
    /* 0x20 */ f32 sx;
    /* 0x24 */ f32 sy;
    /* 0x28 */ f32 width;
} HUDPANEL;
typedef struct M711GameVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M711Game_s *(*dtor)(struct M711Game_s *, s16);
    /* 0xC */ void (*init)(struct M711Game_s *, OMOBJMAN *);
    /* 0x10 */ void (*update)(struct M711Game_s *);
    /* 0x14 */ void (*fini)(struct M711Game_s *);
} M711GAMEVT;
typedef struct M711CTimer_s {
    /* 0x0 */ void *timer;
} M711CTIMER;
/* State object owned by the game (size 0x48). */
typedef struct M711State_s {
    /* 0x00 */ u8 base[4];
    /* 0x04 */ u8 container[0x30];
    /* 0x34 */ s32 preTimer; /* frames before the countdown timer is shown */
    /* 0x38 */ M711CTIMER timer;
    /* 0x3C */ void *helper; /* loader helper (fn_1_32AC) */
    /* 0x40 */ s32 busy;     /* camera moves in progress */
    /* 0x44 */ u8 over;      /* game-over event received */
} M711STATE;
typedef struct M711Thread_s {
    /* 0x000 */ void *vt;
    /* 0x004 */ u8 pad[0x334];
} M711THREAD2; /* size 0x338 */
typedef struct M711Main_s {
    /* 0x000 */ M711GAME base;
    /* 0x030 */ M711THREAD2 thread;
    /* 0x368 */ void *listener;
    /* 0x36C */ M711STATE *state;
} M711MAIN; /* size 0x370 */
typedef struct M711LookEx_s {
    /* 0x00 */ M711LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M711LOOKEX;
typedef struct M711LNode_s LNODE_781;
typedef struct M711TNode_s M711TNODE;
typedef struct M711TPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} M711TPAIR;
struct M711TNode_s {
    /* 0x00 */ M711TNODE *left;
    /* 0x04 */ M711TNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ M711TPAIR pair;
};
typedef struct M711Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ M711TNODE *root; /* doubles as the header node */
    /* 0x08 */ u8 cmp;
    /* 0x0C */ M711TNODE *begin;
} M711TREE;
/* Stage object (size 0x14): two model records holding the shot models. */
typedef struct M711Stage_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ M711MODELREC shotModel;
    /* 0x12 */ M711MODELREC shot2Model;
} M711STAGE;
/* Scene camera: intro camera motion, then a fixed view; also owns the shadow caster. */
typedef struct M711Camera_s {
    /* 0x00 */ M711LISTENER base;
    /* 0x10 */ M711LOOK look;
    /* 0x34 */ s32 time;
    /* 0x38 */ M711DELEGATE state;
    /* 0x44 */ s32 unk44;
    /* 0x48 */ s16 camModel;
    /* 0x4C */ M711LISTENER *shadow;
    /* 0x50 */ M711LOOKEX shadowLook;
} M711CAMERA; /* size 0x78 */
extern const M711POSE lbl_1_rodata_B0;
extern const Vec lbl_1_rodata_CC;
/* Item box on one of the seven spots: picked up by driving through it (then plays its open motion and is deleted). */
typedef struct M711Item_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M711DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ u32 kind; /* random */
    /* 0x34 */ s32 idx;
    /* 0x38 */ M711MODELREC model;
} M711ITEM; /* size 0x3C */
typedef struct M711LNode_s LNODE_784;
void (*M711Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *);
typedef struct M711Node_s_m777 {
    /* 0x0 */ struct M711Node_s_m777 *next;
    /* 0x4 */ struct M711Node_s_m777 *prev;
} M711NODE_m777;
typedef struct M711Model_s {
    /* 0x0 */ s16 id;
} M711MODEL;
/* Vector of pointers (begin pointer at +8, element count at +4). */
typedef struct M711Vec_s_m777 {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M711VEC_m777;
/* Screen capture effect (singleton bss_50, 0x138 bytes): a model wrapper at +0x10, a texture capture helper at +0x18, a
 * blur helper at +0x38, two buffers and four identity matrices. */
typedef struct M711Fx_s_m777 {
    /* 0x00 */ M711NODE_m777 node;
    /* 0x08 */ void *vt;
    /* 0x0C */ s32 type;
    /* 0x10 */ M711MODEL model;
    /* 0x14 */ void *vt2;
    /* 0x18 */ u8 cap[0x20];
    /* 0x38 */ u8 blur[0x20];
    /* 0x58 */ M711VEC_m777 bufA; /* texture buffer */
    /* 0x64 */ M711VEC_m777 bufB;
    /* 0x70 */ Mtx mtx[4];
    /* 0x130 */ f32 sizeA;
    /* 0x134 */ f32 sizeB;
} M711FX_m777; /* size 0x138 */
struct M711Vec_s_m779;
/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M711Game_s_m779 {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M711GAME_m779;
struct M711Look_s_m779;
struct M711Player_s_m779;
struct M711Ctrl_s_m779;
typedef struct M711Ctrl_s_m779 M711CTRL_m779;
typedef struct M711Player_s_m779 M711PLAYER_m779;
typedef struct M711Vec_s_m779 M711VEC_m779;
typedef struct M711Reg_s_m779 {
    /* 0x00 */ M711TREE types;
    /* 0x10 */ M711TREE pre;
    /* 0x20 */ M711TREE post;
} M711REG_m779;
struct M711Shot_s_m779;
typedef struct M711Timer_s_m779 {
    /* 0x0 */ MGTIMER *timer;
    /* 0x4 */ u8 unk4[4];
} M711TIMER_m779;
typedef struct M711Shot_s_m779 M711SHOT_m779;
extern s32 lbl_1_bss_298;
typedef struct M711Shadow_s_m779 {
    /* 0x00 */ M711OBJ_725u base;
    /* 0x10 */ M711VPORT cfg;
    /* 0x34 */ u16 camBit;
    /* 0x36 */ u8 enable : 1;
    u8 flags : 7;
    /* 0x38 */ Vec dir;
    /* 0x44 */ M711INTVEC slotA[16];
    /* 0x104 */ M711INTVEC slotB[16];
} M711SHADOW_m779;
/* @@DECLS-END */
M711GAME_m779 *fn_1_0(M711GAME_m779 *thisP);
extern void fn_1_68(M711GAME *game);
void fn_1_F4(); /* @@PROTO fn_1_F4 */
void fn_1_244(GAMEOBJ *thisP);
extern void fn_1_280(M711GAME *game);
void fn_1_3B8(s32 id);
u8 fn_1_4E4(GAME *game);
void *fn_1_520();
void fn_1_524(void);
f32 SecToFramesF32(f32 sec);
void fn_1_55C(void);
f64 SecToFramesF(f64 sec);
s32 SecToFrames();
void fn_1_608(); /* @@PROTO fn_1_608 */
M711MODELREC *fn_1_904(M711MODELREC *r, s16 del);
M711INTVEC *fn_1_964(M711INTVEC *thisP, s16 del);
M711INTVEC *fn_1_9F8(M711INTVEC *thisP, s16 del);
void fn_1_A84(); /* @@PROTO fn_1_A84 */
M711FIELD *fn_1_B1C(M711FIELD *thisP, s16 del);
void fn_1_C60(void);
void fn_1_C80(); /* @@PROTO fn_1_C80 */
void fn_1_CE0(M711FIELD *thisP, s32 phase);
void fn_1_D08(); /* @@PROTO fn_1_D08 */
void *fn_1_F3C(M711VEC *v, s16 del);
void fn_1_F94(); /* @@PROTO fn_1_F94 */
void fn_1_1020(void);
void fn_1_1034(void);
void fn_1_1128(void);
void fn_1_1158(register M711SHOT *thisP);
void fn_1_11A4(); /* @@PROTO fn_1_11A4 */
void fn_1_1204(M711PLAYER_m779 *thisP, s32 motIdx, u8 volatile loop);
void fn_1_12D4(); /* @@PROTO fn_1_12D4 */
void fn_1_1694(); /* @@PROTO fn_1_1694 */
void fn_1_1A68(); /* @@PROTO fn_1_1A68 */
void fn_1_1E58(); /* @@PROTO fn_1_1E58 */
void fn_1_222C(); /* @@PROTO fn_1_222C */
void fn_1_22E8(HU3D_MODEL *model, Mtx *volatile mtx);
void fn_1_2330(GXTexObj *obj, GXTexMapID id);
void fn_1_2360(); /* @@PROTO fn_1_2360 */
M711INTVEC *fn_1_25EC(M711INTVEC *thisP, s16 del);
s16 *fn_1_2670(M711S16VEC *thisP, u32 idx);
void fn_1_26E8(
    M711S16VEC *v,
    u16 *pos,
    u32 n,
    u16 *val
);
void fn_1_2A98(M711S16VEC *v, u32 n);
M711VIEW *fn_1_2BC0(M711VIEW *thisP, s16 del);
void *fn_1_2C1C(void *obj, s16 del);
void *fn_1_2C88(M711VEC *v, s16 del);
void *fn_1_2CE0();
void *fn_1_2CE4(M711VEC *v, s16 del);
void fn_1_2D3C(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_2D9C(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
void fn_1_2DFC();   /* @@PROTO fn_1_2DFC */
void ObjectSetup(); /* @@PROTO ObjectSetup */
void fn_1_2F14(void);
M711CAMERA *fn_1_2F94(M711CAMERA *thisP);
M711CAMERA *fn_1_30F0(M711CAMERA *thisP, s16 del);
void fn_1_31D8(); /* @@PROTO fn_1_31D8 */
void fn_1_3254(); /* @@PROTO fn_1_3254 */
void fn_1_32D0(); /* @@PROTO fn_1_32D0 */
void *fn_1_34F8();
void fn_1_34FC(M711CAMERA *thisP);
M711INTVEC *fn_1_3634(M711INTVEC *thisP, s16 del);
M711INTVEC *fn_1_36C8(M711INTVEC *thisP, s16 del);
void *fn_1_3754();
void fn_1_3758(); /* @@PROTO fn_1_3758 */
void fn_1_392C(M711CAMERA *thisP, s32 phase);
void fn_1_3AF8(M711CAMERA *thisP);
void fn_1_3C4C(); /* @@PROTO fn_1_3C4C */
void fn_1_3DA0(); /* @@PROTO fn_1_3DA0 */
void fn_1_3E38(); /* @@PROTO fn_1_3E38 */
void fn_1_3EB4(M711CAMERA *thisP);
void fn_1_3FD4(); /* @@PROTO fn_1_3FD4 */
M711VIEW *fn_1_400C(M711VIEW *thisP, s16 del);
M711INTVEC *fn_1_4068(M711INTVEC *thisP, s16 del);
void VecInsert(
    M711INTVEC *vec,
    s32 *pos,
    s32 n,
    s32 *val
);
void fn_1_44A4(void);
void *fn_1_44E0();
M711FXRES *fn_1_44E4(M711FXRES *thisP);
M711FXRES *fn_1_45C8(M711FXRES *thisP, s16 del);
ANIMDATA *fn_1_46A0(s32 idx);
void fn_1_46D8(M711LISTENER *thisP, s32 phase);
void fn_1_46F0(); /* @@PROTO fn_1_46F0 */
PAR *fn_1_471C(PAR *thisP, Vec *pos);
void *fn_1_47FC(M711VEC *v, s16 del);
M711FX *fn_1_4854(M711FX *thisP, s16 del);
void fn_1_48BC(void);
void fn_1_498C(void);
void fn_1_49BC(void *);
void fn_1_4A40(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
PAR *fn_1_4C48(PAR *thisP, Vec *pos);
void *fn_1_4D28(M711VEC *v, s16 del);
M711FX *fn_1_4D80(M711FX *thisP, s16 del);
void fn_1_4DE8(void);
void fn_1_4EB8(void);
void fn_1_4EE8(void *);
void fn_1_4F6C(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
void fn_1_51D4(); /* @@PROTO fn_1_51D4 */
void *fn_1_52CC(M711VEC *v, s16 del);
M711FX *fn_1_5324(M711FX *thisP, s16 del);
void fn_1_538C(void);
void fn_1_545C(void);
void fn_1_548C(void *);
void fn_1_5510(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
void fn_1_57CC(); /* @@PROTO fn_1_57CC */
void *fn_1_5894(M711VEC *v, s16 del);
void fn_1_58EC(); /* @@PROTO fn_1_58EC */
void fn_1_5970(); /* @@PROTO fn_1_5970 */
void fn_1_59B4(void);
void fn_1_5AA0(void);
void fn_1_5AD0(M711MARK *thisP);
void fn_1_5AF8(M711MARK *thisP);
void fn_1_5BB0(); /* @@PROTO fn_1_5BB0 */
M711VIEW *fn_1_5EA8(M711VIEW *thisP, s16 del);
void fn_1_5F04(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_5F64(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_5FC4(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_6024(LNODE *list, void (*fn)(void *obj));
void *fn_1_6114(M711VEC *v, s16 del);
void fn_1_616C(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
void fn_1_61CC(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
void fn_1_622C(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
void fn_1_628C(void);
void *fn_1_6368(M711VEC *v, s16 del);
void *fn_1_63C0(M711VEC *v, s16 del);
void *fn_1_6418(M711VEC *v, s16 del);
void fn_1_6470(); /* @@PROTO fn_1_6470 */
void fn_1_6520(); /* @@PROTO fn_1_6520 */
void fn_1_65CC(); /* @@PROTO fn_1_65CC */
WORLD *fn_1_68AC(WORLD *thisP, s16 del);
void fn_1_6A68(); /* @@PROTO fn_1_6A68 */
void fn_1_6B0C(); /* @@PROTO fn_1_6B0C */
void fn_1_6B84(M711STAGE *thisP, s32 phase);
M711VIEW *fn_1_6C14(M711VIEW *thisP, s16 del);
u8 fn_1_6C70();
void fn_1_6C80(); /* @@PROTO fn_1_6C80 */
void fn_1_6CF8(void);
void fn_1_6D9C(); /* @@PROTO fn_1_6D9C */
M711PLAYER *fn_1_7260(M711PLAYER *thisP, s16 del);
void fn_1_7340(); /* @@PROTO fn_1_7340 */
void fn_1_73BC(void);
s32 fn_1_7460(void);
void fn_1_7734(void);
void fn_1_7798(M711PLAYER *thisP);
void fn_1_78A0(); /* @@PROTO fn_1_78A0 */
void fn_1_78D0(); /* @@PROTO fn_1_78D0 */
u8 fn_1_7AE0(void);
void fn_1_7B88(); /* @@PROTO fn_1_7B88 */
void fn_1_7CF0(PLAYER *thisP);
void fn_1_7D34(M711PLAYER *volatile thisP);
void fn_1_7D64(PLAYER *thisP);
void fn_1_7DA8(M711PLAYER *volatile thisP);
void fn_1_7DD8(); /* @@PROTO fn_1_7DD8 */
void fn_1_7E68(M711MARK *thisP);
void fn_1_7E90(); /* @@PROTO fn_1_7E90 */
void fn_1_7F3C(M711PLAYER *thisP);
void fn_1_7FE8(M711PLAYER *thisP, s32 motIdx, u8 volatile loop);
void fn_1_809C(); /* @@PROTO fn_1_809C */
void fn_1_8158(); /* @@PROTO fn_1_8158 */
void fn_1_8354(); /* @@PROTO fn_1_8354 */
void fn_1_8A7C(); /* @@PROTO fn_1_8A7C */
void fn_1_9018(); /* @@PROTO fn_1_9018 */
void fn_1_905C(); /* @@PROTO fn_1_905C */
u8 fn_1_9140(
    PLAYER *self,
    Vec *a,
    Vec *b,
    Vec *outA,
    Vec *outB
);
void fn_1_952C(M711MARK *thisP);
void fn_1_9B38(Vec *pos);
void fn_1_9BC8(); /* @@PROTO fn_1_9BC8 */
void fn_1_9DE0(); /* @@PROTO fn_1_9DE0 */
void fn_1_9ED0(); /* @@PROTO fn_1_9ED0 */
void fn_1_A0D0(); /* @@PROTO fn_1_A0D0 */
void fn_1_A7EC(); /* @@PROTO fn_1_A7EC */
void fn_1_AA90(); /* @@PROTO fn_1_AA90 */
void fn_1_ABE8(); /* @@PROTO fn_1_ABE8 */
void *fn_1_ACB0(M711VEC *v, s16 del);
void fn_1_AD08(void);
void *fn_1_ADAC(M711VEC *v, s16 del);
void fn_1_AE04(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_AE64(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
HUD *fn_1_AEC4(HUD *thisP);
void fn_1_AF80(
    HUD *hud,
    int idx,
    u8 wide,
    f32 x,
    f32 y,
    f32 w,
    f32 h
);
void fn_1_B190(HUD *hud, int idx, int chr);
void fn_1_B4CC(); /* @@PROTO fn_1_B4CC */
void fn_1_B4DC(); /* @@PROTO fn_1_B4DC */
void fn_1_B4F0(HUD *hud, HUDPANEL *p);
void fn_1_B5A0(); /* @@PROTO fn_1_B5A0 */
void fn_1_B68C(); /* @@PROTO fn_1_B68C */
CAM *fn_1_B6C8(CAM *thisP, s16 del);
M711VIEW *fn_1_B764(M711VIEW *thisP, s16 del);
void fn_1_B7C0(); /* @@PROTO fn_1_B7C0 */
M711INTVEC *fn_1_B9D0(M711INTVEC *thisP, s16 del);
M711INTVEC *fn_1_BA64(M711INTVEC *thisP, s16 del);
PLAYER *fn_1_BAF0(PLAYER *thisP, s16 del);
void fn_1_BC0C(M711LISTENER *thisP, s32 phase);
void fn_1_BC24(Vec *position, f32 *farPlane);
void fn_1_BC94(M711FX *fx);
void fn_1_BF4C(); /* @@PROTO fn_1_BF4C */
void fn_1_BF84(); /* @@PROTO fn_1_BF84 */
void fn_1_C09C(M711FX *fx, GXTexMapID map, u32 id);
void fn_1_C0E8(); /* @@PROTO fn_1_C0E8 */
void fn_1_C148(
    s32 unused,
    GXIndTexStageID stage,
    GXTexMapID map,
    GXTexCoordID coord
);
void fn_1_C198(M711FX *fx, Mtx mtx);
void fn_1_C754(M711FX *fx);
M711INTVEC *fn_1_C7DC(M711INTVEC *thisP, s16 del);
void fn_1_C860(M711VEC *v, u32 n, void *valp);
M711VIEW *fn_1_C958(M711VIEW *thisP, s16 del);
GLOW *fn_1_C9B4(GLOW *thisP);
M711FIELD *fn_1_CAF0(M711FIELD *thisP, s16 del);
s32 fn_1_CC44(); /* @@PROTO fn_1_CC44 */
void fn_1_CC84(); /* @@PROTO fn_1_CC84 */
void fn_1_CE00(GLOW *thisP);
void fn_1_D26C(); /* @@PROTO fn_1_D26C */
void fn_1_D2DC(); /* @@PROTO fn_1_D2DC */
TGT *fn_1_D328(
    TGT *thisP,
    M711MODELREC *src,
    Vec *pos,
    s32 kind,
    s32 id
);
void *fn_1_D4AC(M711VEC *v, s16 del);
void fn_1_D504(); /* @@PROTO fn_1_D504 */
void fn_1_D588(); /* @@PROTO fn_1_D588 */
void fn_1_D674(void);
void fn_1_D6A4(register M711SHOT *thisP);
void fn_1_D6E4(); /* @@PROTO fn_1_D6E4 */
void fn_1_D7F0(); /* @@PROTO fn_1_D7F0 */
void fn_1_D954(); /* @@PROTO fn_1_D954 */
void fn_1_DB30(); /* @@PROTO fn_1_DB30 */
void fn_1_DBCC(); /* @@PROTO fn_1_DBCC */
void fn_1_E1F8(TGT *thisP);
void fn_1_E2A0(); /* @@PROTO fn_1_E2A0 */
void fn_1_E490(); /* @@PROTO fn_1_E490 */
void fn_1_E510(); /* @@PROTO fn_1_E510 */
void fn_1_E540(DEB *thisP);
M711VIEW *fn_1_E584(M711VIEW *thisP, s16 del);
void fn_1_E5E0(LNODE *list, void (*volatile func)(M711SHOT2 *));
void fn_1_E640(LNODE *it, LNODE *end, void (*volatile func)(M711SHOT *));
void fn_1_E6A0(void);
void *fn_1_E6F8(M711VEC *v, s16 del);
HU3D_CAMERA *fn_1_E750(u16 mask);
M711SNDVIEW *fn_1_E7B4(u16 mask);
f32 fn_1_E818(
    Vec *pos,
    Vec *out,
    HU3D_CAMERA *cam,
    M711SNDVIEW *view
);
s32 fn_1_E96C(f32 dist);
s16 fn_1_EA60(f32 *x, s32 *range);
s32 fn_1_EB50(s32 id);
void fn_1_EB78(s32 id);
void fn_1_EBA0(
    s32 lo,
    s32 hi,
    f32 far,
    f32 near
);
void *fn_1_EBCC();
void fn_1_EBD0(
    u16 mask,
    s32 lo,
    s32 hi,
    f32 aspect
);
void fn_1_EC30(s32 layout);
s32 fn_1_F058(u16 mask, Vec *pos);
s16 fn_1_F1DC(u16 mask, Vec *pos);
void fn_1_F474(
    u16 mask,
    Vec *pos,
    s32 *vol,
    s32 *pan
);
void fn_1_F854(u16 mask, s32 id, Vec *pos);
void fn_1_FB14(
    u16 mask,
    s32 id,
    Vec *pos,
    u16 delay
);
void fn_1_FDDC(u16 mask, s32 id, Vec *pos);
void fn_1_101D4(
    u16 mask,
    s32 id,
    Vec *pos,
    u16 delay
);
s16 fn_1_105D4(u16 mask, s32 id, Vec *pos);
void fn_1_108A4(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_10B64(u16 mask, s32 id, Vec *pos);
void fn_1_10D04(u16 mask, s32 charNo, Vec *pos);
void fn_1_10E9C(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_112E8(s32 id, s16 pitch);
void fn_1_11320(void);
SPRCACHE *fn_1_113A0(SPRCACHE *m, s16 del);
void fn_1_11424(void);
ANIMDATA *fn_1_114C0(s32 id);
void fn_1_11580(void);
void fn_1_11600(void);
void fn_1_1169C(s32 *ids, s32 count);
ANIMDATA *fn_1_1178C(s32 id);
void fn_1_11868(
    s32 id,
    s32 bmp,
    s32 texMap,
    s32 wrapS,
    s32 wrapT
);
SPRCACHE *fn_1_119B0(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_11A2C(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_11B54(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_11C60(SPRCACHE *m, SPRNODE *n);
void *fn_1_120C0();
void *fn_1_120C8();
void fn_1_120CC(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1210C(
    SPRCACHE *m,
    SPRNODE *parent,
    u8 left,
    u8 upd,
    SPRPAIR *pair
);
void fn_1_12274(SPRNODE *x, SPRNODE *root);
void fn_1_126B4(SPRNODE *x, SPRNODE **root);
void fn_1_1277C(SPRNODE *x, SPRNODE **root);
M711VIEW *fn_1_12844(M711VIEW *thisP, s16 del);
void fn_1_128A0();
void fn_1_128A4();
void fn_1_128A8(void *alloc, void *p, s32 n);
void fn_1_128D0();
void *fn_1_128D4(s32 size);
void fn_1_12958(void);
void fn_1_12A24(void *object, void *dtor, void **regmem);
void fn_1_12A4C(void);
u8 fn_1_12AAC(M711DELEGATE *m);
u8 fn_1_12ADC(M711DELEGATE *a, M711DELEGATE *b);
extern void __ptmf_scall(void);
M711DELEGATE *fn_1_12BD0(s32 adj, M711DELEGATE *src, M711DELEGATE *dst);
void *fn_1_12BF4(u32 size);
void *fn_1_12C74(u32 size);
void fn_1_12CF4(void *ptr);
void fn_1_12D58(void *ptr);
void *fn_1_12DBC(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_12E50(void *mem, s32 size);
void fn_1_12EA0(OPHEAP *h, void *p);
void fn_1_12F84(OPHEAP *h, HEAPBLK *blk);
void fn_1_12FC8(OPHEAP *h, void *base0, s32 size);
void *fn_1_13040(OPHEAP *h, u32 n);
HEAPBLK *fn_1_130A8(OPHEAP *h, s32 size);
void fn_1_13100(M711LOOK *look, f32 pitch, f32 yaw);
void fn_1_131C4(M711LOOK *look, f32 pitch);
void fn_1_1341C(M711LOOK *look, f32 roll);
void fn_1_13488(M711LOOK *look);
void fn_1_134E4(
    M711LOOK *look,
    Vec *x,
    Vec *y,
    Vec *z
);
void fn_1_1358C(M711LOOK *look, Mtx m);
void fn_1_135E0(M711LOOK *look, Vec *v);
void fn_1_13648(M711LOOK *look, Vec *d);
void fn_1_1369C(void *p);
void fn_1_13730(M711LOOK *look, Vec *pos);
void fn_1_1379C(
    M711LOOK *look,
    Vec *a,
    Vec *b,
    f32 t
);
void fn_1_13854(M711CAMENT *e, u16 bit);
void fn_1_13894(M711CAMENT *e, u16 bit);
void fn_1_138D4(M711LOOK *look);
f32 fn_1_1390C(M711LOOK *look, void *b, M711VEC *list);
M711SOLVE *fn_1_139D8(M711SOLVE *s, s16 del);
M711INTVEC *fn_1_13AA4(M711INTVEC *thisP, s16 del);
M711INTVEC *fn_1_13B38(M711INTVEC *thisP, s16 del);
f32 fn_1_13BC4(M711LOOK *look, void *b, void *target);
void fn_1_13D00(
    M711SOLVE *s,
    M711LOOK *look,
    void *b,
    M711VEC *arr
);
s32 fn_1_13D90(M711SOLVE *s, M711LOOK *look, M711VEC *arr);
void fn_1_13F58(M711SOLVE *s, void *b);
void fn_1_140F8(M711SOLVE *s);
void fn_1_143D0(M711SOLVE *s);
void fn_1_144A4(M711SOLVE *s, void *b);
void fn_1_147B4(M711SOLVE *s, M711LOOK *look);
void fn_1_1487C(M711VPORT *v);
void fn_1_14910(M711VPORT *v, u16 bit);
void fn_1_14988(M711VPORT *v, u16 bit);
void *fn_1_149E0(M711VEC *v, s16 del);
void *fn_1_14A40(M711VEC *v, s16 del);
void fn_1_14A98(M711VEC *v, u32 n, s32 *valp);
void fn_1_14B90(M711VEC *v, u32 n);
void fn_1_14CC4(
    M711VEC *v,
    Vec *pos,
    u32 n,
    Vec *val
);
void fn_1_152B8(M711VEC *v, u32 n);
void fn_1_154DC(M711VEC *v);
M711VEC *fn_1_15538(M711VEC *v, s16 del);
void fn_1_155DC(M711LOOK *look, M711POSE *pose);
void fn_1_1567C(M711LOOK *look, M711POSE *pose);
void fn_1_156E0(
    M711LOOK *out,
    M711POSE *a,
    M711POSE *b,
    f32 t
);
void fn_1_157F0(
    M711LOOK *out,
    M711LOOK *a,
    M711LOOK *b,
    f32 t
);
M711FOCUS *fn_1_15960(M711FOCUS *p, s32 v);
M711FOCUS *fn_1_159D8(M711FOCUS *p, M711FOCUS *src);
M711FOCUS *fn_1_15A1C(M711FOCUS *p, Vec *pos, s32 v);
M711FOCUS *fn_1_15AB0(M711FOCUS *p, Vec *pos, s32 v);
void fn_1_15B4C(M711FOCUS *dst, M711FOCUS *src);
void fn_1_15BB4(f32 *dst, f32 *src);
void fn_1_15BD8(f32 *dst, f32 *src);
void *fn_1_15BF4(void *p, s16 del);
void fn_1_15C48(M711VEC *list, s32 idx);
void fn_1_15D08(M711VEC *list, s32 idx);
void fn_1_15DC8(u8 *p);
void fn_1_15DE8(M711FOCUS *p);
void fn_1_15E24();
void fn_1_15E34(M711FLAGS *p);
void fn_1_15E48(M711FLAGS *p);
void fn_1_15E5C(M711FLAGS *p);
void fn_1_15E70(M711FLAGS *p);
M711CAMMOTION *fn_1_15E84(M711CAMMOTION *thisP, s32 dataNum, u16 bit);
M711CAMMOTION *fn_1_15F1C(M711CAMMOTION *thisP, s16 del);
void fn_1_15FAC(M711CAMMOTION *thisP, u16 bit);
void fn_1_16038(M711CAMMOTION *thisP, u16 bit);
void fn_1_16094(M711CAMMOTION *thisP);
s32 fn_1_160E8(M711CAMMOTION *thisP);
f32 fn_1_1611C(M711CAMMOTION *thisP);
void fn_1_16194(void *);
M711MODELREC *fn_1_16204(M711MODELREC *thisP, s16 del);
void *fn_1_1625C();
void *fn_1_16260();
void *fn_1_16264(void *p);
void *fn_1_162C8();
void fn_1_162CC(M711LOOK *dst, M711LOOK *src);
void *fn_1_1632C(u8 *p);
void *fn_1_163E4(void *p, s16 del);
void *fn_1_1644C(M711VEC *v, s16 del);
void *fn_1_164AC(M711VEC *v, s16 del);
SPRCACHE *fn_1_16504(SPRCACHE *m, s16 del);
u8 *fn_1_16588(u8 *p, s16 del);
void fn_1_16654(EVMAP *m, s32 key, M711FUNCTOR *f);
EVPAIR *fn_1_16800(EVPAIR *p, s16 del);
EVPAIR *fn_1_16894(EVPAIR *p, s16 del);
void fn_1_16928(EVMAP *m, M711FUNCTOR *f);
void *fn_1_169B8(void *self);
void *fn_1_16A8C(void *self, s16 del);
void EngineUpdateA(void);
void fn_1_16C60(M711EVHUB *hub, M711EVMSG *msg);
s32 fn_1_16E28(M711FUNCTOR *f, void *arg);
void fn_1_16E68(M711EVMSG *msg, f32 delay);
void fn_1_170E4(void *p);
void *fn_1_17100(void *p, s16 del);
void fn_1_171EC(void *f, s32 key);
void fn_1_17240(
    s32 a,
    s32 b,
    s32 *c,
    f32 delay
);
void SeqLog(s32 a, s32 b, f32 delay);
SPRCACHE *fn_1_177BC(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_17838(SPRCACHE *m, s16 del);
u8 fn_1_178B4(FNSET *s, M711FUNCTOR **key);
EVNODE **fn_1_17950(EVNODE **out, EVMAP *m, s32 *key);
void fn_1_17A5C(void *itp);
void fn_1_17B14(void *, void *);
void *fn_1_182DC();
void *fn_1_182E4();
void *fn_1_182E8();
void *fn_1_182F0();
EVINS *fn_1_182F4(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_18448(void *pv, u8 *a, u8 *b);
void fn_1_18488(void *, void *);
FNINS *fn_1_188E8(FNINS *out, FNSET *s, M711FUNCTOR **key);
FNSET *fn_1_18A24(FNSET *dst, FNSET *src);
void fn_1_18B28(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_18B68(FNNODE **out, FNSET *s, M711FUNCTOR **key);
EVNODE *fn_1_18C50(
    EVMAP *m,
    EVNODE *parent,
    u8 left,
    u8 upd,
    EVPAIR *pair
);
FNNODE *fn_1_18D90(
    FNSET *s,
    FNNODE *parent,
    u8 left,
    u8 upd,
    M711FUNCTOR **key
);
FNNODE *fn_1_18EDC(FNSET *dst, FNNODE *src);
void fn_1_195CC(u32 *p, u8 red);
void fn_1_195F8(FNNODE *n, u8 red);
u8 fn_1_19624(FNNODE *n);
void fn_1_19654(u32 *p, u32 v);
void fn_1_19668(FNSET *s, FNNODE **it);
void fn_1_197A4(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_1A584(EVPAIR *out, s32 key, FNSET *set);
void *fn_1_1A5DC(void *sv, s16 del);
M711VIEW *fn_1_1A660(M711VIEW *thisP, s16 del);
void *fn_1_1A6BC(void **thisP, s16 del);
f32 fn_1_1A714(f32 x);
void fn_1_1A72C();
void fn_1_1A730();
void *fn_1_1A734();
void fn_1_1A738();
void fn_1_1A73C();
void fn_1_1A740(void *alloc, void *p, s32 n);
void fn_1_1A768();
void fn_1_1A76C(void *alloc, void *p, s32 n);
void fn_1_1A794(void *alloc, void *elem);
void fn_1_1A7C0(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_1A814(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1A860(FNSET *dst, FNSET *src);
void fn_1_1A89C(void *alloc, s32 *dst, s32 *src);
void *fn_1_1A8D0(void *alloc, u32 n, void *hint);
M711VEC *fn_1_1A934(M711VEC *v, s16 del);
void fn_1_1A9C0(M711VEC *vp);
void fn_1_1AA1C(
    M711VEC *qv,
    M711QENT *first,
    M711QENT *last,
    u8 *a
);
void fn_1_1AB9C(
    M711VEC *v,
    M711QENT *pos,
    u32 n,
    M711QENT *val
);
void fn_1_1B2A0(M711VEC *qv);
void fn_1_1B324(M711VEC *qv, M711QENT *ent);
M711VEC *fn_1_1B3B8(void *, u8 *cmp, void *);
void fn_1_1B49C(M711QENT *first, M711QENT *last, u8 *cmp);
void fn_1_1B5C4(M711QENT *first, M711QENT *last, u8 *cmp);
void fn_1_1B6E8(M711QENT *first, M711QENT *last, u8 *cmp);
void fn_1_1B870(
    M711QENT *first,
    s32 len,
    s32 hole,
    M711QENT *val
);
void *fn_1_1B95C();
void fn_1_1B964(char *msg);
void *fn_1_1B9A0(void *obj, s32 type);
void *fn_1_1BA24(M711VEC *v, s16 del);
void *fn_1_1BA7C(void *obj, s16 del);
void *fn_1_1BAE8(void *obj);
SPRCACHE *fn_1_1BB74(SPRCACHE *m, s16 del);
void *fn_1_1BBF8(void *obj, s16 del);
void fn_1_1BE24(M711REG *reg, M711OBJ *obj);
void fn_1_1BF0C(void *obj);
void fn_1_1BF40(M711REG *reg, REGPAIR *pair);
void EngineUpdateB(void);
void fn_1_1C25C(s32 key, void (*fn)(void));
void fn_1_1C364(s32 key, void (*fn)(void));
LNODE *fn_1_1C46C(s32 key);
s32 fn_1_1C4F8(s32 key);
void fn_1_1C5EC(s32 key, M711INTVEC *out);
SPRCACHE *fn_1_1C71C(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1C798(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1C81C(SPRCACHE *m, s16 del);
void fn_1_1C898(REGNODE **out, REGMAP *m, s32 *key);
REGPAIR *fn_1_1C9A4(REGMAP *m, s32 *key);
u8 fn_1_1CACC(REGMAP *m, s32 *key);
void fn_1_1CC10(REGNODE **out, REGMAP *m, s32 *key);
void fn_1_1CD1C(void *, void *);
void *fn_1_1D17C();
void *fn_1_1D184();
REGINS *fn_1_1D188(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1D2DC(REGMAP *m, u8 *cmp, u8 *cmp2);
void fn_1_1D31C(void *, void *);
void *fn_1_1D77C();
void *fn_1_1D784();
REGINS *fn_1_1D788(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1D8DC(REGMAP *m, u8 *a, u8 *b);
SPRNODE *fn_1_1D91C(
    void *,
    void *,
    u8 left,
    u8 upd,
    void *
);
SPRNODE *fn_1_1DA84(
    void *,
    void *,
    u8 left,
    u8 upd,
    void *
);
void fn_1_1DBEC(REGMAP *m, REGNODE **it);
M711VIEW *fn_1_1DD28(M711VIEW *thisP, s16 del);
void fn_1_1DD84(LNODE *list, void (*fn)(void *obj));
void *fn_1_1DE74(M711VEC *v, s16 del);
void fn_1_1DECC();
void fn_1_1DED0();
void fn_1_1DED4();
void fn_1_1DED8();
void fn_1_1DEDC(void *alloc, void *p, s32 n);
void fn_1_1DF04();
void fn_1_1DF08(void *alloc, void *p, s32 n);
void fn_1_1DF30();
void fn_1_1DF34();
void *fn_1_1DF40(void *, s16 del);
void fn_1_1DFA4(LNODE *n);
void fn_1_1DFC8(LNODE *n, LNODE *pos);
void fn_1_1DFF8(LNODE *n, LNODE *pos);
void fn_1_1E028(LNODE *thisP, LNODE *other);
void fn_1_1E0B0(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1E168(LSNCMP cmp, LSN *volatile head);
LSN *fn_1_1E810(LSN *a);
LSN *fn_1_1E864(LSNCMP cmp, LSN *a, LSN *b);
void fn_1_1E910(s32 bit);
u8 fn_1_1E9A8(void);
void fn_1_1EA34(void);
void fn_1_1EAA4(void);
s32 fn_1_1EB6C();
void fn_1_1EB7C(void);
void *fn_1_1EBD4(M711VEC *v, s16 del);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio);
void GameShell_StartActor(GAMESHELL *shell);
void fn_1_1EEA4(void);
void GameShell_ObjFunc(OMOBJ *obj);
void GameShell_IsFinal(GAMESHELL *shell);
void GameShell_ExitObjFunc(OMOBJ *obj);
void GameShell_WinnerAdd(s32 player);
s32 GameShell_IsWinner(s32 player);
void GameShell_MesStart(void);
void GameShell_MesFinish(void);
u8 GameShell_MesDone(void);
void GameShell_ShowResult(void);
void GameShell_ShowRecord(s32 record);
void WipeFadeIn(void);
void WipeFadeOut(void);
void GameShell_Finish(void);
void *fn_1_1F5C4();
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
M711VIEW *fn_1_1F688(M711VIEW *thisP, s16 del);
void fn_1_1F6E4(void);
void *fn_1_1F764();
void fn_1_1F768(M711MODELREC *thisP);
M711MODELREC *fn_1_1F7E4(M711MODELREC *thisP, void *data);
M711MODELREC *fn_1_1F880(M711MODELREC *thisP, s32 dataNum);
void fn_1_1F8C4(M711MODELREC *thisP, s32 dataNum);
void *fn_1_1F964(M711MODELREC *thisP, void *fn);
s32 fn_1_1FA00(s32 n);
M711MODELREC *fn_1_1FA6C(M711MODELREC *thisP, s32 charNo, s32 kind);
M711MODELREC *fn_1_1FB80(M711MODELREC *thisP, M711MODELREC *volatile src);
M711MODELREC *fn_1_1FC30(M711MODELREC *thisP, M711MODELREC *src);
void fn_1_1FCE4(M711MODELREC *thisP, s16 id);
void fn_1_1FD2C(M711MODELREC *thisP, s32 attr);
void fn_1_1FD64(M711MODELREC *thisP, s32 attr);
u32 fn_1_1FD9C(M711MODELREC *thisP);
void fn_1_1FDD0(M711MODELREC *thisP, f32 *src);
void fn_1_1FE4C(M711MODELREC *thisP, Vec *v);
Vec *fn_1_1FE94(M711MODELREC *thisP, Vec *v);
void fn_1_1FEDC(M711MODELREC *thisP, Vec *v);
Vec *fn_1_1FF24(M711MODELREC *thisP, Vec *v);
void fn_1_1FF6C(M711MODELREC *thisP, f32 y);
f32 fn_1_1FFBC(M711MODELREC *thisP);
void fn_1_1FFF8(M711MODELREC *thisP, Vec *v);
void fn_1_20040(M711MODELREC *thisP, f32 s);
void fn_1_20088(M711MODELREC *thisP, f32 lvl);
void fn_1_200C0(void *, s16 layer);
void fn_1_200F8(M711MODELREC *thisP, u16 bit);
u8 fn_1_20130(M711MODELREC *thisP, u16 bit);
void fn_1_2017C(
    M711MODELREC *thisP,
    char *objName,
    Vec *pos,
    Vec *dir,
    GXColor *color
);
void fn_1_201E4(M711MODELREC *thisP, u8 dynamicF);
void fn_1_20228(M711MODELREC *thisP, Vec *v);
void fn_1_2026C(M711MODELREC *thisP, void *p);
Mtx *fn_1_2028C(M711MODELREC *thisP);
void fn_1_202AC(M711MODELREC *thisP, Mtx src);
void fn_1_20314(M711MODELREC *thisP, char *objName, Mtx mtx);
M711NODE *fn_1_20358(M711MODELREC *thisP, const char *name);
void fn_1_203A4(M711MODELREC *thisP, M711VEC *out);
void fn_1_20450(M711MODELREC *thisP, M711VEC *out, char *name);
M711INTVEC *fn_1_204E8(M711INTVEC *thisP, s16 del);
M711INTVEC *fn_1_2057C(M711INTVEC *thisP, s16 del);
void fn_1_20608(M711MODELREC *thisP, M711VEC *out, M711VEC *names);
void fn_1_20784(M711MODELREC *thisP);
void fn_1_207B4(M711MODELREC *thisP, char *objName);
void fn_1_20818(M711MODELREC *thisP, char *objName);
void fn_1_2087C(M711MODELREC *thisP);
void fn_1_208AC(M711MODELREC *thisP);
void fn_1_208DC(M711MODELREC *thisP, char *objName);
void fn_1_20914(M711MODELREC *thisP);
void fn_1_20944(M711MODELREC *thisP, char *objName);
void fn_1_209A8(M711MODELREC *thisP, char *objName);
void fn_1_20A08(M711MODELREC *thisP, char *objName);
void fn_1_20A68(M711MODELREC *thisP, char *objName);
void fn_1_20AFC(M711MODELREC *thisP, char *objName);
Vec *fn_1_20B90(M711MODELREC *thisP, char *objName, Vec *out);
void fn_1_20BE0(M711MODELREC *thisP, f32 t);
void fn_1_20C18(M711MODELREC *thisP, f32 t);
void fn_1_20C50(M711MODELREC *thisP, f32 t);
void fn_1_20C88(M711MODELREC *thisP, f32 start, f32 end);
f32 fn_1_20D00(M711MODELREC *thisP);
f32 fn_1_20D84(M711MODELREC *thisP);
f32 fn_1_20DB8(M711MODELREC *thisP);
f32 fn_1_20DEC(M711MODELREC *thisP);
f32 fn_1_20E20(M711MODELREC *thisP);
f32 fn_1_20E54(M711MODELREC *thisP);
void fn_1_20E88(M711MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_20F90(M711MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_21030(void *);
s32 fn_1_21098(M711MODELREC *thisP);
u8 fn_1_211C0(M711MODELREC *thisP);
void fn_1_21204(M711MODELREC *thisP);
void fn_1_21234(M711MODELREC *thisP);
void fn_1_21264(M711MODELREC *thisP, char *objName, u32 attr);
void fn_1_212A4(M711MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_212E4(M711MODELREC *thisP);
void fn_1_21314(M711MODELREC *thisP, char *objName, s16 dst);
void fn_1_21368(void);
void fn_1_2137C(void);
void **fn_1_21390(M711VEC *v, void **it);
void fn_1_21420(M711MT *r, u32 seed);
void fn_1_21494(M711MT *r, u32 *key, u32 len);
u32 fn_1_21658(M711MT *r);
u32 fn_1_217E4(M711MT *r);
f32 fn_1_2197C(M711MT *r);
f32 fn_1_21B40(M711MT *r);
f32 fn_1_21D04(M711MT *r);
f64 fn_1_21ED8(M711MT *r);
f32 fn_1_22250(M711MT *r);
void RandSeed(u32 seed);
s32 fn_1_22450(void);
s32 RandMod(s32 n);
f32 fn_1_224D4(void);
f32 fn_1_224FC(f32 scale);
f32 fn_1_22534(f32 a, f32 b);
void fn_1_22584(void);
Vec *fn_1_22FF4(const Vec *dir, Vec *up);
f32 fn_1_23090(
    Vec *out,
    Vec *dir,
    Vec *target,
    f32 extent,
    f32 fov
);
void fn_1_23134(
    s16 camBit,
    Vec *dir,
    Vec *target,
    f32 extent,
    f32 range,
    f32 fovDeg
);
M711SHADOW *fn_1_233A0(
    M711SHADOW *s,
    u16 camBit,
    Vec *dir,
    f32 fovDeg
);
M711SHADOW *fn_1_235B8(M711SHADOW *s, s16 del);
void fn_1_2364C(M711SHADOW *s);
void fn_1_23660(M711SHADOW *s);
void fn_1_23674(M711SHADOW *s, u8 lowRes);
void fn_1_236D0(M711SHADOW *s, u8 *rgba);
void fn_1_23760(
    M711SHADOW *s,
    u8 r,
    u8 g,
    u8 b,
    u8 a
);
void fn_1_237F4(M711SHADOW *s, f32 tpLvl);
void fn_1_23830(M711SHADOW *s, Vec *dir);
void fn_1_23864(M711SHADOW *s, M711INTVEC *src, u16 mask);
void fn_1_23A04(M711SHADOW *s, s32 val, u16 mask);
void fn_1_23AB4(M711SHADOW *s, s32 val, u16 mask);
void fn_1_23B6C(M711SHADOW *s, M711INTVEC *src, u16 mask);
void fn_1_23C18(M711SHADOW *s, s32 val, u16 mask);
void fn_1_23CDC(M711SHADOW *s, M711INTVEC *src, u16 mask);
void fn_1_23E7C(M711SHADOW_m779 *s);
void *fn_1_24258();
void fn_1_2425C(M711INTVEC *thisP);
M711INTVEC *fn_1_2428C(M711INTVEC *thisP, s16 del);
void fn_1_24320(M711INTVEC *thisP);
M711INTVEC *fn_1_24350(M711INTVEC *thisP, s16 del);
void fn_1_243DC(
    M711INTVEC *v,
    s32 *pos,
    M711IT *first,
    M711IT *last,
    u8 *tag
);
void fn_1_248D4(
    M711INTVEC *v,
    s32 *pos,
    M711IT *first,
    M711IT *last,
    u8 *tag
);
INTVEC *fn_1_24DCC(INTVEC *v, INTVEC *src);
void fn_1_24E48(
    INTVEC *v,
    s32 *first,
    s32 *last,
    u8 *tag
);

static u32 VecAllocMax_725u(void)
{
    return VEC_MAX;
}

static u32 VecMaxSize2_725u(INTVEC *vec)
{
    return VecAllocMax_725u();
}

static u32 VecMaxSize_725u(INTVEC *vec)
{
    return VecMaxSize2_725u(vec);
}

static u32 VecCapacity_725u(INTVEC *vec)
{
    return vec->unk0;
}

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

    return fn_1_12BF4(n * 4);
}

/* fn_1_23E78 <- m781DLL:fn_1_23B68 (100%) */
/* Picks an up vector that is not parallel to dir. */
Vec *fn_1_22FF4(const Vec *dir, Vec *up)
{
    if (lbl_1_rodata_CE0 == dir->x && lbl_1_rodata_CE0 == dir->z) {
        up->x = lbl_1_rodata_CE0;
        up->y = lbl_1_rodata_CE0;
        up->z = lbl_1_rodata_CE4;
    } else {
        up->x = lbl_1_rodata_CE0;
        up->y = lbl_1_rodata_CE4;
        up->z = lbl_1_rodata_CE0;
    }
    return up;
}

/* fn_1_23F14 <- m781DLL:fn_1_23C04 (100%) */
/* Distance along dir needed so a view of the given half extent subtends fov; writes the offset to out. */
f32 fn_1_23090(
    Vec *out,
    Vec *dir,
    Vec *target,
    f32 extent,
    f32 fov
)
{
    f32 dist;
    Vec *o1;
    Vec *o2;
    Vec *o3;

    dist = extent / tan(fov);
    PSVECScale(dir, out, dist);
    o1 = out;
    o2 = o1;
    o3 = o2;
    PSVECSubtract(target, o3, o3);
    return dist;
}

/* fn_1_23FB8 <- m781DLL:fn_1_23CA8 (92%) */
/* Builds a shadow camera looking at target from along dir. */
#pragma cplusplus on
namespace std {
namespace __fn_1_23134 {
struct Vec {
    f32 x, y, z;
};
extern "C" double tan(double x);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void PSVECScale(const Vec *in, Vec *out, f32 factor);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiPosSet(const Vec *position, const Vec *up, const Vec *target, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
inline Vec *selectShadowCameraUp(const Vec *direction, Vec *up)
{
    if (0.0f == direction->x && 0.0f == direction->z) {
        up->x = 0.0f;
        up->y = 0.0f;
        up->z = 1.0f;
    } else {
        up->x = 0.0f;
        up->y = 1.0f;
        up->z = 0.0f;
    }
    return up;
}
inline Vec &scaleVector(const Vec *source, Vec *result, const f32 &factor)
{
    PSVECScale(source, result, factor);
    return *result;
}
inline Vec &subtractFrom(const Vec *target, Vec &value)
{
    PSVECSubtract(target, &value, &value);
    return value;
}
inline f32 shadowCameraPosition(Vec *position, const Vec *direction, const Vec *target, f32 extent, f32 angle)
{
    f32 distance = extent / tan(angle);
    subtractFrom(target, scaleVector(direction, position, distance));
    return distance;
}
extern "C" void fn_1_23134(s32 camera, const Vec *direction, const Vec *target, f32 width, f32 depth, f32 fov)
{
    f32 angle = 3.141592653589793 * (fov / 2.0f) / 180.0;
    width *= 0.5f;
    depth *= 0.5f;
    Vec position;
    Vec normal;
    Vec up;
    PSVECNormalize(direction, &normal);
    selectShadowCameraUp(direction, &up);
    f32 distance = shadowCameraPosition(&position, &normal, target, width, angle);
    f32 nearPlane = distance - depth;
    f32 farPlane = distance + depth;
    Hu3DShadowMultiCreate(fov, nearPlane, farPlane, camera);
    Hu3DShadowMultiPosSet(&position, &up, target, camera);
    Hu3DShadowMultiSizeSet(480, camera);
    Hu3DShadowMultiTPLvlSet(0.4f, camera);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_24224 <- m741DLL:fn_1_254EC (95%) */
/* Shadow wrapper constructor. */
#pragma cplusplus on
namespace std {
namespace __fn_1_233A0 {
struct Vec {
    f32 x, y, z;
};
struct CategoryList {
    u32 capacity;
    u32 count;
    s32 *data;
    s32 *&storage_ref() { return data; }
    s32 *end() { return storage_ref() + count; }
    void clear() { count = 0; }
    void push_back(const s32 &value);
};
extern "C" void VecInsert(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { VecInsert(this, end(), 1, value); }
struct CameraPerspective {
    f32 width;
    f32 height;
    f32 marginLeft;
    f32 marginRight;
    f32 marginTop;
    f32 marginBottom;
    f32 fovRadians;
    f32 clip[2];
};
struct SceneShadow {
    void *link[2];
    void *vtable;
    s32 category;
    CameraPerspective perspective;
    u16 cameraMask;
    u8 collectCategories : 1;
    Vec direction;
    CategoryList categories[16];
    CategoryList spheres[16];
};
extern "C" void fn_1_1B9A0(SceneShadow *self, s32 category);
extern "C" void *lbl_1_data_91C[];
extern "C" const s32 lbl_1_data_918;
extern "C" void fn_1_1487C(CameraPerspective *self);
extern "C" void *fn_1_24320(CategoryList *self);
extern "C" void *fn_1_2428C(CategoryList *self, s16 mode);
extern "C" void *fn_1_2425C(CategoryList *self);
extern "C" void *fn_1_3634(CategoryList *self, s16 mode);
extern "C" void __construct_array(void *array, void *(*ctor)(CategoryList *), void *(*dtor)(CategoryList *, s16), u32 size, u32 count);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
extern "C" SceneShadow *fn_1_233A0(SceneShadow *self, s32 mask, const Vec *direction, f32 fov)
{
    fn_1_1B9A0(self, 1001);
    self->vtable = lbl_1_data_91C;
    fn_1_1487C(&self->perspective);
    self->cameraMask = (u16)mask;
    self->collectCategories = true;
    __construct_array(self->categories, fn_1_24320, fn_1_2428C, sizeof(CategoryList), 16);
    __construct_array(self->spheres, fn_1_2425C, fn_1_3634, sizeof(CategoryList), 16);
    CameraPerspective &camera = self->perspective;
    camera.marginLeft = camera.marginRight = camera.marginTop = camera.marginBottom = 8.0f;
    camera.fovRadians = 3.141592653589793 * fov / 180.0;
    PSVECNormalize(direction, &self->direction);
    Hu3DShadowMultiCreate(180.0 * (camera.fovRadians / 3.141592653589793), 0.1f, 1.0f, mask);
    Hu3DShadowMultiSizeSet(480, mask);
    Hu3DShadowMultiTPLvlSet(0.4f, mask);
    for (s32 index = 0; index < 16; ++index) {
        self->categories[index].clear();
        if (u16(mask) & (1U << index)) {
            self->categories[index].push_back(lbl_1_data_918);
        }
        self->spheres[index].clear();
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_2443C <- m781DLL:fn_1_2412C (100%) */
/* Shadow wrapper destructor. */
M711SHADOW *fn_1_235B8(M711SHADOW *s, s16 del)
{
    if (s != 0) {
        s->base.vtbl = (void **)lbl_1_data_91C;
        __destroy_arr(
            s->slotB,
            fn_1_3634,
            0xC,
            0x10
        );
        __destroy_arr(
            s->slotA,
            fn_1_2428C,
            0xC,
            0x10
        );
        fn_1_1BA7C(&s->base, 0);
        if (del > 0) {
            fn_1_12CF4(s);
        }
    }
    return s;
}

/* fn_1_244D0 <- m781DLL:fn_1_241C0 (100%) */
void fn_1_2364C(M711SHADOW *s)
{
    s->enable = 1;
}

/* fn_1_244E4 <- m781DLL:fn_1_241D4 (100%) */
void fn_1_23660(M711SHADOW *s)
{
    s->enable = 0;
}

/* fn_1_244F8 <- m781DLL:fn_1_241E8 (97%) */
/* Low resolution (0xF0) when lowRes is set, else 0x1E0. */
void fn_1_23674(M711SHADOW *s, u8 lowRes)
{
    Hu3DShadowMultiSizeSet(((lowRes) ? 0xF0 : 0x1E0), s->camBit);
}

/* fn_1_24554 <- m781DLL:fn_1_24244 (100%) */
/* rgba: shadow color in rgb, opacity in alpha. */
void fn_1_236D0(M711SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(
        rgba[0],
        rgba[1],
        rgba[2],
        s->camBit
    );
    Hu3DShadowMultiTPLvlSet(rgba[3] / lbl_1_rodata_D10, s->camBit);
}

/* fn_1_245E4 <- m781DLL:fn_1_242D4 (100%) */
void fn_1_23760(
    M711SHADOW *s,
    u8 r,
    u8 g,
    u8 b,
    u8 a
)
{
    Hu3DShadowMultiColSet(
        r,
        g,
        b,
        s->camBit
    );
    Hu3DShadowMultiTPLvlSet(a / lbl_1_rodata_D10, s->camBit);
}

/* fn_1_24678 <- m781DLL:fn_1_24368 (100%) */
void fn_1_237F4(M711SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

/* fn_1_246B4 <- m781DLL:fn_1_243A4 (100%) */
void fn_1_23830(M711SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}

/* The light lists are std::vector<s32> over the shared vector<u32> implementation: the iterators are reinterpreted
 * and a range insert reads its source through a __convert_iterator. The sphere lists (slotB) and the category lists
 * (slotA) are two instantiations, each with its own out-of-line insert (m781DLL twin). */
#pragma cplusplus on
namespace std {
namespace __shadow_lists {
typedef __convert_iterator<u32, s32 *> __source;
struct __false_value {};
struct __true_value {};
/* The u32 implementation: its iterators are plain u32 pointers. */
struct __int_storage {
    /* 0x0 */ u32 capacity_;
    /* 0x4 */ u32 size_;
    /* 0x8 */ u32 *data_;
    u32 *&storage_ref() { return data_; }
    u32 *begin() { return storage_ref(); }
    u32 *end() { return storage_ref() + size_; }
    u32 &operator[](u32 index) { return storage_ref()[index]; }
    __int_storage()
    {
        __int_storage *self = this;
        self->capacity_ = 0;
        self->size_ = 0;
        self->data_ = 0;
    }
};
struct __int_list : __int_storage {
    __int_list() {}
    ~__int_list()
    {
        if (storage_ref()) {
            allocator<u32>().deallocate(storage_ref(), capacity_);
        }
    }
    u32 size() const { return size_; }
    s32 *begin() { return reinterpret_cast<s32 *>(__int_storage::begin()); }
    s32 *end() { return reinterpret_cast<s32 *>(__int_storage::end()); }
    s32 &operator[](u32 index) { return reinterpret_cast<s32 &>(__int_storage::operator[](index)); }
    void clear() { size_ = 0; }
};
extern "C" void fn_1_243DC(__int_list *self, u32 *position, __source first, __source last, __forward_tag);
extern "C" void fn_1_248D4(__int_list *self, u32 *position, __source first, __source last, __forward_tag);
extern "C" void fn_1_15D08(__int_list *list, s32 id);
extern "C" f32 fn_1_1390C(M711LOOK *look, void *viewport, __int_list *list);
struct SphereList : __int_list {
    void __insert_range(s32 *position, s32 *first, s32 *last)
    {
        fn_1_243DC(this, reinterpret_cast<u32 *>(position), __source(first), __source(last), __forward_tag());
    }
    void __insert(s32 *position, s32 *first, s32 *last, __false_value, __true_value, __false_value)
    {
        __insert_range(position, first, last);
    }
    void insert(s32 *position, s32 *first, s32 *last)
    {
        __insert(position, first, last, __false_value(), __true_value(), __false_value());
    }
};
struct CategoryList : __int_list {
    void __insert_range(s32 *position, s32 *first, s32 *last)
    {
        fn_1_248D4(this, reinterpret_cast<u32 *>(position), __source(first), __source(last), __forward_tag());
    }
    void __insert(s32 *position, s32 *first, s32 *last, __false_value, __true_value, __false_value)
    {
        __insert_range(position, first, last);
    }
    void insert(s32 *position, s32 *first, s32 *last)
    {
        __insert(position, first, last, __false_value(), __true_value(), __false_value());
    }
};
struct SceneShadow {
    /* 0x00 */ M711OBJ_725u base;
    /* 0x10 */ M711VPORT cfg;
    /* 0x34 */ u16 cameraMask;
    /* 0x36 */ u8 collectCategories : 1;
    /* 0x38 */ Vec direction;
    /* 0x44 */ CategoryList categories[16];
    /* 0x104 */ SphereList spheres[16];
};

/* Appends the range [src.begin, src.end) to the sphere list (slotB) of every camera in mask. */
extern "C" void fn_1_23864(SceneShadow *self, __int_list *source, u16 mask)
{
    u16 active = self->cameraMask & mask;
    if (active != 0) {
        for (s32 camera = 0; camera < 16; ++camera) {
            if (active & (1U << camera)) {
                SphereList &list = self->spheres[camera];
                list.insert(list.end(), source->begin(), source->end());
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_24888 <- m781DLL:fn_1_24578 (100%) */
void fn_1_23A04(M711SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M711INTVEC *v = &s->slotB[i];
                s32 **pd;
                s32 *p;

                pd = &v->data;
                p = *pd + v->count;
                VecInsert(
                    (M711INTVEC *)v,
                    (s32 *)p,
                    1,
                    (s32 *)&val
                );
            }
        }
    }
}

/* fn_1_24938 <- m781DLL:fn_1_24628 (100%) */
void fn_1_23AB4(M711SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M711INTVEC *v = &s->slotA[i];
                s32 **pd;
                s32 *p;

                v->count = 0;
                pd = &v->data;
                p = *pd + v->count;
                VecInsert(
                    (M711INTVEC *)v,
                    (s32 *)p,
                    1,
                    (s32 *)&val
                );
            }
        }
    }
}

/* fn_1_249F0 <- m781DLL:fn_1_246E0 (100%) */
/* Replaces the slotA array of every camera in mask by a copy of src. */
void fn_1_23B6C(M711SHADOW *s, M711INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M711INTVEC *v = &s->slotA[i];

                v->count = 0;
                fn_1_24DCC((INTVEC *)v, (INTVEC *)src);
            }
        }
    }
}

/* fn_1_24A9C <- m781DLL:fn_1_2478C (96%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_23C18 {
struct Vec {
    f32 x, y, z;
};
struct CategoryList {
    u32 capacity;
    u32 count;
    s32 *data;
    s32 *&storage_ref() { return data; }
    s32 *end() { return storage_ref() + count; }
    void clear() { count = 0; }
    void push_back(const s32 &value);
};
extern "C" void VecInsert(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { VecInsert(this, end(), 1, value); }
struct CameraPerspective {
    f32 width;
    f32 height;
    f32 marginLeft;
    f32 marginRight;
    f32 marginTop;
    f32 marginBottom;
    f32 fovRadians;
    f32 clip[2];
};
struct SceneShadow {
    void *link[2];
    void *vtable;
    s32 category;
    CameraPerspective perspective;
    u16 cameraMask;
    u8 collectCategories : 1;
    Vec direction;
    CategoryList categories[16];
    CategoryList spheres[16];
};
extern "C" void fn_1_23C18(SceneShadow *self, s32 category, u16 mask)
{
    u16 active = self->cameraMask & mask;
    if (active != 0) {
        for (s32 camera = 0; camera < 16; ++camera) {
            if (active & (1U << camera)) {
                self->categories[camera].push_back(category);
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __shadow_lists {
/* Appends the range [src.begin, src.end) to the category list (slotA) of every camera in mask. */
extern "C" void fn_1_23CDC(SceneShadow *self, __int_list *source, u16 mask)
{
    u16 active = self->cameraMask & mask;
    if (active != 0) {
        for (s32 camera = 0; camera < 16; ++camera) {
            if (active & (1U << camera)) {
                CategoryList &list = self->categories[camera];
                list.insert(list.end(), source->begin(), source->end());
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __shadow_lists {
/* Per frame: for every camera bit, gathers the flagB focus nodes of the category list and the sphere list into one
 * list, lets fn_1_1390C solve the light position, writes the result into the shadow camera and empties the sphere
 * list. */
extern "C" void fn_1_23E7C(SceneShadow *self)
{
    if (self->cameraMask == 0) {
        return;
    }
    for (s32 camera = 0; camera < 16; ++camera) {
        if (self->cameraMask & (1U << camera)) {
            CategoryList &categories = self->categories[camera];
            SphereList &spheres = self->spheres[camera];
            SphereList list;
            if (self->collectCategories) {
                s32 count = categories.size();
                for (s32 j = 0; j < count; ++j) {
                    fn_1_15D08(&list, categories[j]);
                }
            }
            list.insert(list.end(), spheres.begin(), spheres.end());
            if (list.size() == 0) {
                continue;
            }
            M711LOOK look;
            look.pos.x = lbl_1_rodata_CE0;
            look.pos.y = lbl_1_rodata_CE0;
            look.pos.z = lbl_1_rodata_CE0;
            look.target.x = self->direction.x;
            look.target.y = self->direction.y;
            look.target.z = self->direction.z;
            if (lbl_1_rodata_CE0 == self->direction.x && lbl_1_rodata_CE0 == self->direction.z) {
                look.up.x = lbl_1_rodata_CE0;
                look.up.y = lbl_1_rodata_CE0;
                look.up.z = lbl_1_rodata_CE4;
            } else {
                look.up.x = lbl_1_rodata_CE0;
                look.up.y = lbl_1_rodata_CE4;
                look.up.z = lbl_1_rodata_CE0;
            }
            f32 fov = fn_1_1390C(&look, &self->cfg, &list);
            M711SHBUF *buf = &((M711SHBUF *)Hu3DShadowBuf)[camera];
            buf->fov = fov;
            buf->pos.x = look.pos.x;
            buf->pos.y = look.pos.y;
            buf->pos.z = look.pos.z;
            buf->target.x = look.target.x;
            buf->target.y = look.target.y;
            buf->target.z = look.target.z;
            buf->up.x = look.up.x;
            buf->up.y = look.up.y;
            buf->up.z = look.up.z;
            spheres.clear();
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
void *fn_1_24258(void *a)
{
    return a;
}
#pragma dont_inline reset

/* fn_1_250E0 <- m741DLL:fn_1_263A8 (100%) */
void fn_1_2425C(M711INTVEC *thisP)
{
    M711INTVEC *self = thisP;

    self->unk0 = 0;
    self->count = 0;
    self->data = NULL;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M711INTVEC *fn_1_2428C(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_12CF4(d);
                }
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* fn_1_251A4 <- m741DLL:fn_1_263A8 (100%) */
void fn_1_24320(M711INTVEC *thisP)
{
    M711INTVEC *self = thisP;

    self->unk0 = 0;
    self->count = 0;
    self->data = NULL;
}

M711INTVEC *fn_1_24350(M711INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_12CF4(d);
            }
        }
        if (del > 0) {
            fn_1_12CF4(thisP);
        }
    }
    return thisP;
}

/* fn_1_25260 <- m781DLL:fn_1_24F50 (42%) */
/* vector<s32>::insert(pos, first, last) with iterator objects (pointer first). */
#pragma cplusplus on
namespace std {
namespace __fn_1_243DC {
extern "C" char lbl_1_data_949[];
extern "C" char lbl_1_data_92C[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_243DC(__vector<u32, lbl_1_data_949> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_92C);
    }
    if (self->size_ + count <= self->capacity()) {
        u32 *finish = self->end();
        u32 tail = finish - position;
        if (tail != 0) {
            copy_backward(position, finish, finish + count);
        }
        copy(first, last, position);
        self->size_ += count;
    } else {
        u32 index = position - self->begin();
        u32 *old = self->storage_ref();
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
        if (old) {
            copy(old, old + index, self->storage_ref());
            copy(old + index, old + self->size_, self->storage_ref() + index + count);
            self->allocator_ref().deallocate(old, self->capacity_ref());
        }
        copy(first, last, self->storage_ref() + index);
        self->size_ = newSize;
        self->capacity_ref() = newCapacity;
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_25758 <- m781DLL:fn_1_24F50 (42%) */
/* vector<s32>::insert(pos, first, last) with iterator objects (pointer first). */
#pragma cplusplus on
namespace std {
namespace __fn_1_248D4 {
extern "C" char lbl_1_data_949[];
extern "C" char lbl_1_data_92C[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_248D4(__vector<u32, lbl_1_data_949> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_92C);
    }
    if (self->size_ + count <= self->capacity()) {
        u32 *finish = self->end();
        u32 tail = finish - position;
        if (tail != 0) {
            copy_backward(position, finish, finish + count);
        }
        copy(first, last, position);
        self->size_ += count;
    } else {
        u32 index = position - self->begin();
        u32 *old = self->storage_ref();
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
        if (old) {
            copy(old, old + index, self->storage_ref());
            copy(old + index, old + self->size_, self->storage_ref() + index + count);
            self->allocator_ref().deallocate(old, self->capacity_ref());
        }
        copy(first, last, self->storage_ref() + index);
        self->size_ = newSize;
        self->capacity_ref() = newCapacity;
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_25C50 <- m716DLL:fn_1_5898 (100%) */
/* vector<s32>::operator=(src). */
#pragma dont_inline on
INTVEC *fn_1_24DCC(INTVEC *v, INTVEC *src)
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
        fn_1_24E48(
            v,
            first,
            last,
            tp
        );
    }
    return v;
}
#pragma dont_inline reset

/* fn_1_25CCC <- m716DLL:fn_1_5980 (81%) */
/* vector<s32>::assign(first, last). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_24E48 {
extern "C" char lbl_1_data_949[];
extern "C" char lbl_1_data_963[];
extern "C" void fn_1_24E48(__vector<u32, lbl_1_data_949> *self, const u32 *first, const u32 *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_963);
        }
        self->size_ = 0;
        if (self->storage_ref()) {
            self->allocator_ref().deallocate(self->storage_ref(), self->capacity_ref());
            self->storage_ref() = 0;
            self->capacity_ref() = 0;
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = count;
    }
    copy(first, last, self->storage_ref());
    self->size_ = count;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
