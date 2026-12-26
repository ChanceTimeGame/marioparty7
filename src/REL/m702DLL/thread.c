#define MATH_CPLUSPLUS_INLINE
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
#include "REL/std_views.h"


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
typedef struct M702IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M702INTVEC;
typedef struct M702Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M702DELEGATE;
typedef struct M702Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M702MSG;
typedef struct M702Row_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 active; /* the sequencer clears this on a pick */
    /* 0x14 */ s32 timer;
    /* 0x18 */ u32 button; /* pad button that hits this row */
    /* 0x1C */ s32 rowId;
    /* 0x20 */ u8 unk20[4];
} M702ROW; /* size 0x24 */
typedef struct M702ModelRec_s {
    /* 0x00 */ s16 model;
} M702MODELREC;
typedef struct M702Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M702NODE;
typedef struct M702Mark_s {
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
    /* 0x6C */ M702DELEGATE cb;
} M702MARK;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
typedef struct M702CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M702Ctrl_s *(*dtor)(struct M702Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M702Ctrl_s *ctrl, M702MSG *msg);
    /* 0x10 */ void (*update)(struct M702Ctrl_s *ctrl, struct M702Player_s *player);
} M702CTRLVTBL;
typedef struct M702Ctrl_s {
    /* 0x00 */ M702CTRLVTBL *vtbl;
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
    /* 0x44 */ M702DELEGATE cb;
} M702CTRL;
typedef struct M702Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 inp[4];
    /* 0x14 */ M702MODELREC chr; /* character model handle: first field is the Hu3D id */
    /* 0x16 */ u8 pad16[0x28 - 0x16];
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M702CTRL *ctrl; /* AI (0x50) or human (0x2C) controller with a virtual destructor */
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
    /* 0x6C */ M702MODELREC *mdl;
    /* 0x70 */ char *hookA;
    /* 0x74 */ char *hookB;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M702DELEGATE cb;
} M702PLAYER;
typedef struct M702CtrlHolder_s {
    M702CTRL *ctrl;
} M702CTRLHOLDER;
typedef struct M702SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M702SNDVIEW;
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
typedef struct M702Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M702LOOK;
typedef struct M702Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M702VEC;
typedef struct M702CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M702CAMENT;
typedef struct M702Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M702VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M702VEC b; /* f32[] sphere radii */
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
} M702SOLVE;
typedef struct M702Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M702VPORT;
typedef struct M702Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M702POSE;
typedef struct M702CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M702CAMMOTION;
typedef struct M702Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M702VEC motions;
} M702CHAR;
typedef struct M702Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M702PTMF;
typedef struct M702Bound_s {
    /* 0x0 */ M702PTMF mfn;
    /* 0xC */ void *obj;
} M702BOUND;
typedef struct M702Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M702BOUND bound;
} M702FUNCTOR;
typedef struct M702MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M702MOTENT;
typedef struct M702KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M702KILLFN;
typedef struct M702FnNode_s {
    /* 0x0 */ struct M702FnNode_s *left;
    /* 0x4 */ struct M702FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M702FUNCTOR *key;
} FNNODE;
typedef struct M702FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;
typedef struct M702EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;
typedef struct M702EvNode_s {
    /* 0x0 */ struct M702EvNode_s *left;
    /* 0x4 */ struct M702EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;
typedef struct M702EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;
typedef struct M702EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M702EVMSG;
typedef struct M702QEnt_s {
    /* 0x0 */ M702EVMSG msg;
    /* 0xC */ f32 time;
} M702QENT;
typedef struct M702EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M702VEC queue; /* heap of M702QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M702EVHUB;
typedef struct M702FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;
typedef struct M702EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;
typedef struct M702LNode_s {
    /* 0x0 */ struct M702LNode_s *next;
    /* 0x4 */ struct M702LNode_s *prev;
} LNODE;
typedef struct M702Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M702OBJ;
typedef struct M702RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;
typedef struct M702RegNode_s {
    /* 0x0 */ struct M702RegNode_s *left;
    /* 0x4 */ struct M702RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;
typedef struct M702RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;
typedef struct M702Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M702REG;
typedef struct M702Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M702HOOK;
typedef struct M702Lsn_s {
    struct M702Lsn_s *next;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);
typedef struct M702MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M702MT;
typedef struct M702CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M702CHAR ch;
} M702CHROBJ;
typedef struct M702S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M702S16VEC;
typedef void (*VoidFunc)(void);
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;
/* OS thread plus the heap stack it runs on (thread.cpp). */
typedef struct M702OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M702OSTHREAD;
extern void printf(const char *fmt, ...);
THREADOBJ *fn_1_21CFC(THREADOBJ *obj, s16 del);
void *lbl_1_data_13B0[4] = { 0, 0, fn_1_21CFC, 0 };
char lbl_1_data_13C0[] = "thread.cpp";
char lbl_1_data_13CB[] = "OSCreateThread() failed.";
char lbl_1_data_13E4[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_1421[] = "stack overflow\n";
u8 lbl_1_bss_B00;
#define STACK_MAGIC 0xDEADBABE
extern void OSInitSemaphore(void *sem, s32 count);
/* Derived game object (size 0x370): shell base, thread sub-object at +0x30, state holder at +0x368. */
typedef struct M702GameObj_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* thread wrapper: vtable at +0x30, OSThread at +0x38 */
    /* 0x368 */ void *state; /* 0x38 byte holder: MgTimer id at +0x30, vector at +0x34 */
    /* 0x36C */ u8 pad36C[4];
} M702GAMEOBJ;


extern FILESTUB __files[];


s32 fn_1_0(); /* void *a0 */
s32 fn_1_1C8(); /* void *a0, s32 a1 */
void fn_1_244(s32 a0, f32 f1);
void fn_1_2A0(void *a0, f32 f1);
s32 fn_1_444(); /* void *a0 */
void fn_1_464(void *a0, f32 f1);
GAMESHELL *fn_1_51C(GAMESHELL *thisP, s16 del);
f32 fn_1_578(); /* void *a0 */
f32 fn_1_658(s32 a0, s32 a1, f32 f1);
void fn_1_69C(void *a0, s32 a1, f32 f2, f32 f1);
f32 SecToFramesF32(f32 sec);
s32 fn_1_6E4(void);
s32 SecToFrames(s32 sec);
s32 fn_1_764(); /* s32 a0, s32 a1 */
s32 fn_1_7D0(void *a0, f32 f1);
s32 fn_1_84C(); /* s32 a0, void *a1 */
s32 fn_1_8DC(); /* s32 a0, s32 a1 */
void fn_1_948(); /* void *a0 */
s32 fn_1_A20(); /* s32 a0 */
void fn_1_A68(); /* void *a0 */
M702INTVEC *fn_1_C30(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_CC4(M702INTVEC *thisP, s16 del);
void fn_1_D50(); /* void *a0 */
void fn_1_FB8(void *a0, f32 f1);
void *fn_1_1190(void **thisP, s16 del);
void fn_1_11E8(void);
M702INTVEC *fn_1_11EC(M702INTVEC *thisP, s16 del);
void fn_1_1270(M702VEC *v, u32 n, s32 *valp);
void VecInsert(M702INTVEC *vec, s32 *pos, s32 n, s32 *val);
void fn_1_1720(void);
s32 fn_1_17F8(); /* void *a0 */
void fn_1_1958(); /* s32 a0, s32 a1, s32 a2 */
s32 fn_1_19F4(); /* void *a0 */
s32 fn_1_1AE0(); /* s32 a0, s32 a1 */
s32 fn_1_1B78(); /* s32 a0, s32 a1 */
s32 fn_1_1C08(); /* void *a0, s32 a1 */
void fn_1_1D24(); /* void *a0, s32 a1 */
void fn_1_1F68(); /* void *a0 */
void fn_1_2150(); /* void *a0, s32 a1 */
void fn_1_2270(void);
void fn_1_23E4(void);
s32 fn_1_2410(); /* s32 a0, s32 a1 */
void fn_1_2498(); /* void *a0, s32 a1, s32 a2, s32 a3 */
void fn_1_2574(); /* void *a0, s32 a1, s32 a2 */
s32 fn_1_25FC(); /* void *a0, s32 a1, s32 a2, s32 a3 */
void fn_1_27B8(); /* void *a0 */
void fn_1_27EC(void);
M702MARK *fn_1_2864(M702MARK *thisP, s16 del);
GAMESHELL *fn_1_28E4(GAMESHELL *thisP, s16 del);
f32 fn_1_2940(f32 f1);
asm void fn_1_2980(void);
asm void fn_1_2988(void);
asm void fn_1_2990(void);
s32 fn_1_2998(); /* s32 a0, s32 a1 */
void fn_1_2A30(s32 v);
s32 fn_1_2A40(); /* void *a0, s32 a1 */
void fn_1_2AA4(void);
void fn_1_2AE8(void);
void fn_1_2B2C(void);
void fn_1_2B4C(void);
void fn_1_2B90(void);
GAMESHELL *fn_1_2BD4(GAMESHELL *thisP, s16 del);
M702GAMEOBJ *Game_ctor(M702GAMEOBJ *thisP);
s32 Game_dtor(); /* s32 a0, s32 a1 */
void Game_Setup(); /* s32 a0 */
void Game_Update(); /* s32 a0 */
void Game_Run(); /* void *a0 */
s32 Game_EndCheck(); /* s32 a0 */
void Game_OnExit(void);
s32 fn_1_30F4(); /* s32 a0, s32 a1 */
void fn_1_3180(void);
f64 fn_1_3254(f64 sec);
asm void Game_RunThunk(void);
asm void Game_dtorThunk(void);
void ObjectSetup(void);
void fn_1_32D8(void);
void *fn_1_3358(); /* void *a0 */
s32 fn_1_35EC(); /* void *a0, s32 a1 */
void fn_1_3680(void);
s32 fn_1_3684(); /* s32 a0, s32 a1 */
void fn_1_3700(); /* s32 a0 */
void fn_1_372C(M702CHROBJ *o, s32 slot);
GAMESHELL *fn_1_3734(GAMESHELL *thisP, s16 del);
void fn_1_3790(void);
void fn_1_37EC(void);
void fn_1_38CC(void);
void fn_1_391C(void);
void fn_1_3A30(void);
void fn_1_3A80(void);
void fn_1_3AD0(void *a0, f32 f1);
s32 fn_1_3BC8(); /* s32 a0 */
s32 fn_1_3C00(void);
void fn_1_3CC0(); /* void *a0 */
s32 fn_1_3DD0(void);
s32 fn_1_3DE0(void *a0, void *a1, s32 a2, f32 f1);
s32 fn_1_40D0(); /* void *a0, s32 a1 */
void fn_1_418C(); /* s32 a0 */
s32 fn_1_41CC(void);
M702INTVEC *fn_1_428C(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_4320(M702INTVEC *thisP, s16 del);
void fn_1_43AC(); /* s32 a0, s32 a1 */
void fn_1_445C(); /* void *a0, s32 a1 */
void fn_1_4684(void);
void fn_1_4688(); /* void *a0 */
void fn_1_475C(void *a0, f32 f1);
void fn_1_4994(void *a0, f32 f1);
void fn_1_4BD4(); /* void *a0 */
void fn_1_4CF8(); /* void *a0 */
void fn_1_4D40(); /* s32 a0 */
void fn_1_4DC4(void *a0, f32 f1);
void fn_1_4F0C(); /* void *a0, void *a1 */
void fn_1_5088(void *a0, f32 f1);
void fn_1_51D4(void *a0, f32 f1, f32 f2);
void fn_1_5520(void *a0, f32 f1);
void fn_1_594C(); /* void *a0 */
void fn_1_5A4C(); /* void *a0 */
void fn_1_5C14(); /* void *a0 */
void fn_1_5CA4(); /* void *a0 */
s32 fn_1_5FC8(); /* s32 a0 */
void fn_1_6020(); /* void *a0 */
void fn_1_6104(); /* void *a0 */
void fn_1_61E8(); /* s32 a0 */
M702CTRLHOLDER *fn_1_628C(M702CTRLHOLDER *thisP, s16 del);
s32 fn_1_6308(); /* void *a0, void *a1, s32 a2, s32 a3 */
void fn_1_69B0(M702VEC *vp);
s32 fn_1_6A0C(); /* s32 a0, s32 a1 */
s32 fn_1_6AB0(void);
f64 fn_1_6F2C(f64 sec);
s32 fn_1_6F40(f32 f1);
void fn_1_6F74(); /* s32 a0 */
M702INTVEC *fn_1_6FCC(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_7060(M702INTVEC *thisP, s16 del);
asm void fn_1_70EC(void);
asm void fn_1_70F4(void);
void fn_1_70FC(); /* s32 a0, s32 a1 */
s32 fn_1_71A4(); /* void *a0, s32 a1 */
void fn_1_7260(void *a0, s32 a1, f32 f1);
void fn_1_7350(); /* void *a0, void *a1 */
void fn_1_758C(); /* void *a0, s32 a1, s32 a2 */
void fn_1_7648(); /* void *a0, s32 a1, s32 a2, s32 a3, s32 a4 */
void fn_1_79E8(); /* void *a0 */
s32 fn_1_7FAC(); /* s32 a0, s32 a1 */
M702INTVEC *fn_1_8048(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_80DC(M702INTVEC *thisP, s16 del);
void fn_1_8168(); /* s32 a0 */
void fn_1_8410(); /* void *a0 */
void fn_1_8818(); /* s32 a0 */
s32 fn_1_8B5C(); /* void *a0, void *a1 */
void *fn_1_8B74(M702VEC *v, s16 del);
void *fn_1_8BD4(M702VEC *v, s16 del);
s32 fn_1_8C2C(); /* void *a0, void *a1 */
void fn_1_8C44(); /* void *a0, s32 a1 */
s32 fn_1_91C0(void);
void fn_1_9320(); /* s32 a1, s32 a2 */
void fn_1_940C(); /* void *a0, s32 a1, void *a2 */
s32 fn_1_96F8(); /* void *a0 */
s32 fn_1_98A0(); /* s32 a0, s32 a1 */
void fn_1_99A0(); /* void *a0 */
s32 fn_1_9A14(); /* s32 a0, s32 a1 */
s32 fn_1_9A74(); /* s32 a0 */
void fn_1_9B78(); /* s32 a0 */
void fn_1_9C64(void);
s32 fn_1_9EFC(void);
s32 fn_1_9F38(void);
s32 fn_1_9FA8(void);
s32 fn_1_A200(); /* s32 a0, s32 a1 */
M702INTVEC *fn_1_A3F0(M702INTVEC *thisP, s16 del);
void fn_1_A474(); /* s32 a0, s32 a1, s32 a2 */
void fn_1_A56C(M702VEC *v, u32 n);
s32 fn_1_A6A0(void);
asm void fn_1_A73C(void);
asm void fn_1_A744(void);
asm void fn_1_A74C(void);
asm void fn_1_A754(void);
s32 fn_1_A75C(); /* s32 a0, s32 a1 */
M702INTVEC *fn_1_A830(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_A8C4(M702INTVEC *thisP, s16 del);
void fn_1_A950(); /* void *a0, s32 a1, s32 a2 */
void fn_1_AD30(); /* s32 a0, s32 a1, s32 a2, s32 a3 */
void fn_1_AE50(); /* s32 a0, s32 a1, s32 a2 */
HU3D_CAMERA *fn_1_AF0C(u16 mask);
M702SNDVIEW *fn_1_AF70(u16 mask);
f32 fn_1_AFD4(Vec *pos, Vec *out, HU3D_CAMERA *cam, M702SNDVIEW *view);
s32 fn_1_B128(f32 dist);
s16 fn_1_B21C(f32 *x, s32 *range);
s32 fn_1_B30C(s32 id);
void fn_1_B334(s32 id);
void fn_1_B35C(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_B388(void);
void fn_1_B38C(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_B3EC(s32 layout);
s32 fn_1_B814(u16 mask, Vec *pos);
s16 fn_1_B998(u16 mask, Vec *pos);
void fn_1_BC30(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_C010(u16 mask, s32 id, Vec *pos);
void fn_1_C2D0(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_C598(u16 mask, s32 id, Vec *pos);
void fn_1_C990(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_CD90(u16 mask, s32 id, Vec *pos);
void fn_1_D060(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_D320(u16 mask, s32 id, Vec *pos);
void fn_1_D4C0(u16 mask, s32 charNo, Vec *pos);
void fn_1_D658(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_DAA4(s32 id, s16 pitch);
void fn_1_DADC(void);
SPRCACHE *fn_1_DB5C(SPRCACHE *m, s16 del);
void fn_1_DBE0(void);
ANIMDATA *fn_1_DC7C(s32 id);
void fn_1_DD3C(void);
void fn_1_DDBC(void);
void fn_1_DE58(s32 *ids, s32 count);
ANIMDATA *fn_1_DF48(s32 id);
void fn_1_E024(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_E16C(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_E1E8(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_E310(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_E41C(SPRCACHE *m, SPRNODE *n);
void *fn_1_E87C(SPRCACHE *m);
void fn_1_E884(void);
void fn_1_E888(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_E8C8(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_EA30(SPRNODE *x, SPRNODE *root);
void fn_1_EE70(SPRNODE *x, SPRNODE **root);
void fn_1_EF38(SPRNODE *x, SPRNODE **root);
GAMESHELL *fn_1_F000(GAMESHELL *thisP, s16 del);
void fn_1_F05C(void);
void fn_1_F060(void);
void fn_1_F064(void *alloc, void *p, s32 n);
void fn_1_F08C(void);
void *fn_1_F090(s32 size);
void fn_1_F114(void);
void fn_1_F1E0(); /* s32 a0, s32 a1, void *a2 */
s32 fn_1_F208(void);
u8 fn_1_F268(M702DELEGATE *m);
u8 fn_1_F298(M702DELEGATE *a, M702DELEGATE *b);
asm void fn_1_F2D4(void);
asm void fn_1_F308(void);
asm void __ptmf_scall(void);
asm void fn_1_F364(void);
M702DELEGATE *fn_1_F38C(s32 adj, M702DELEGATE *src, M702DELEGATE *dst);
void *OpNew(u32 size);
void *fn_1_F430(u32 size);
void OpDelete(void *ptr);
void fn_1_F514(void *ptr);
void *fn_1_F578(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_F60C(void *mem, s32 size);
void fn_1_F65C(OPHEAP *h, void *p);
void fn_1_F740(OPHEAP *h, HEAPBLK *blk);
void fn_1_F784(OPHEAP *h, void *base0, s32 size);
void *fn_1_F7FC(OPHEAP *h, u32 n);
HEAPBLK *fn_1_F864(OPHEAP *h, s32 size);
void fn_1_F8BC(M702LOOK *look, f32 pitch, f32 yaw);
void fn_1_F980(M702LOOK *look, f32 pitch);
void fn_1_FBD8(M702LOOK *look, f32 roll);
void fn_1_FC44(M702LOOK *look);
void fn_1_FCA0(M702LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_FD48(M702LOOK *look, Mtx m);
void fn_1_FD9C(M702LOOK *look, Vec *v);
void fn_1_FE04(M702LOOK *look, Vec *d);
void fn_1_FE58(void *p);
void fn_1_FEEC(M702LOOK *look, Vec *pos);
void fn_1_FF58(M702LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_10010(M702CAMENT *e, u16 bit);
void fn_1_10050(M702CAMENT *e, u16 bit);
void fn_1_10090(M702LOOK *look);
f32 fn_1_100C8(M702LOOK *look, void *b, M702VEC *list);
M702SOLVE *fn_1_10194(M702SOLVE *s, s16 del);
M702INTVEC *fn_1_10260(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_102F4(M702INTVEC *thisP, s16 del);
f32 fn_1_10380(M702LOOK *look, void *b, void *target);
M702INTVEC *fn_1_104BC(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_10550(M702INTVEC *thisP, s16 del);
void fn_1_105DC(M702SOLVE *s, M702LOOK *look, void *b, M702VEC *arr);
s32 fn_1_1066C(M702SOLVE *s, M702LOOK *look, M702VEC *arr);
void fn_1_10834(M702SOLVE *s, void *b);
void fn_1_109D4(M702SOLVE *s);
void fn_1_10CAC(M702SOLVE *s);
void fn_1_10D80(M702SOLVE *s, void *b);
void fn_1_11090(M702SOLVE *s, M702LOOK *look);
void fn_1_11158(M702VPORT *v);
void fn_1_111EC(M702VPORT *v, u16 bit);
void fn_1_11264(M702VPORT *v, u16 bit);
void *fn_1_112BC(M702VEC *v, s16 del);
void *fn_1_1131C(M702VEC *v, s16 del);
void fn_1_11374(M702VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_11968(M702VEC *v, u32 n);
void fn_1_11B8C(M702VEC *v);
M702VEC *fn_1_11BE8(M702VEC *v, s16 del);
void fn_1_11C8C(M702LOOK *look, M702POSE *pose);
void fn_1_11D2C(M702LOOK *look, M702POSE *pose);
void fn_1_11D90(M702LOOK *out, M702POSE *a, M702POSE *b, f32 t);
void fn_1_11EA0(M702LOOK *out, M702LOOK *a, M702LOOK *b, f32 t);
M702CAMMOTION *fn_1_12010(M702CAMMOTION *thisP, s32 dataNum, u16 bit);
M702CAMMOTION *fn_1_120A8(M702CAMMOTION *thisP, s16 del);
void fn_1_12138(M702CAMMOTION *thisP, u16 bit);
void fn_1_121C4(M702CAMMOTION *thisP, u16 bit);
void fn_1_12220(M702CAMMOTION *thisP);
s32 fn_1_12274(M702CAMMOTION *thisP);
f32 fn_1_122A8(M702CAMMOTION *thisP);
void fn_1_12320(M702CAMMOTION *thisP);
asm void fn_1_12380(void);
asm void fn_1_12388(void);
M702MODELREC *fn_1_12390(M702MODELREC *thisP, s16 del);
M702CHAR *fn_1_123E8(M702CHAR *c, s32 id, s32 arg);
void *fn_1_12474(M702VEC *v, s16 del);
void *fn_1_124D4(M702VEC *v, s16 del);
M702MODELREC *fn_1_1252C(M702MODELREC *r, s16 del);
M702CHAR *fn_1_1258C(M702CHAR *c);
M702CHAR *fn_1_125E4(M702CHAR *c, s16 del);
void fn_1_126F8(M702CHAR *c, s16 del, s32 id);
void fn_1_1273C(M702CHAR *c, u32 key);
void fn_1_127CC(void *model, void *keys, s32 n);
void fn_1_12884(M702CHAR *c, u32 key, u32 attr);
void fn_1_12954(void *model, s32 anim, f32 a, f32 b, s32 flags);
void fn_1_12A44(M702CHAR *c, u32 key, u16 attr);
void fn_1_12A80(M702CHAR *c, f32 time);
f32 fn_1_12ABC(M702CHAR *c);
f32 fn_1_12B28(M702CHAR *c);
u8 fn_1_12B5C(M702CHAR *c);
s32 fn_1_12BA0(M702CHAR *c);
void fn_1_12BDC(M702CHAR *c, u32 key);
void fn_1_12C30(M702CHAR *c);
void fn_1_12C78(M702CHAR *c);
u32 fn_1_12CC0(M702MOTENT *e, u32 key);
s16 fn_1_12CD4(M702CHAR *c, u32 key);
void fn_1_12E68(M702MOTENT *it, M702MOTENT *last, M702KILLFN *f);
void fn_1_12EE0(M702VEC *v, void *posp, u32 n, void *valp);
M702VEC *fn_1_13518(M702VEC *v, s16 del);
void fn_1_135A4(M702VEC *v);
void fn_1_13600(void);
void fn_1_13604(void);
void *fn_1_13608(void *p);
void fn_1_1366C(void);
void fn_1_13670(M702LOOK *dst, M702LOOK *src);
void *fn_1_136D0(u8 *p);
void *fn_1_13788(void *p, s16 del);
void *fn_1_137F0(M702VEC *v, s16 del);
void *fn_1_13850(M702VEC *v, s16 del);
SPRCACHE *fn_1_138A8(SPRCACHE *m, s16 del);
u8 *fn_1_1392C(u8 *p, s16 del);
void fn_1_139F8(EVMAP *m, s32 key, M702FUNCTOR *f);
EVPAIR *fn_1_13BA4(EVPAIR *p, s16 del);
EVPAIR *fn_1_13C38(EVPAIR *p, s16 del);
void fn_1_13CCC(EVMAP *m, M702FUNCTOR *f);
void *fn_1_13D5C(void *self);
void *fn_1_13E30(void *self, s16 del);
void EngineUpdateA(void);
void fn_1_14004(M702EVHUB *hub, M702EVMSG *msg);
s32 fn_1_141CC(M702FUNCTOR *f, void *arg);
void fn_1_1420C(M702EVMSG *msg, f32 delay);
void fn_1_14488(void *p);
void *fn_1_144A4(void *p, s16 del);
void fn_1_14590(void *f, s32 key);
void fn_1_145E4(s32 a, s32 b, s32 *c, f32 delay);
void SeqLog(s32 a, s32 b, f32 delay);
SPRCACHE *fn_1_14B60(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_14BDC(SPRCACHE *m, s16 del);
u8 fn_1_14C58(FNSET *s, M702FUNCTOR **key);
SPRNODE *fn_1_14CF4(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_14E00(void *itp);
void fn_1_14EB8(EVMAP *m, EVNODE *n);
void *fn_1_15680(SPRCACHE *m);
void *fn_1_15688(void);
void *fn_1_1568C(SPRCACHE *m);
void *fn_1_15694(void);
EVINS *fn_1_15698(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_157EC(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_1582C(SPRCACHE *m, SPRNODE *n);
FNINS *fn_1_15C8C(FNINS *out, FNSET *s, M702FUNCTOR **key);
FNSET *fn_1_15DC8(FNSET *dst, FNSET *src);
void fn_1_15ECC(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_15F0C(FNNODE **out, FNSET *s, M702FUNCTOR **key);
EVNODE *fn_1_15FF4(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_16134(FNSET *s, FNNODE *parent, u8 left, u8 upd, M702FUNCTOR **key);
FNNODE *fn_1_16280(FNSET *dst, FNNODE *src);
void fn_1_16970(u32 *p, u8 red);
void fn_1_1699C(FNNODE *n, u8 red);
u8 fn_1_169C8(FNNODE *n);
void fn_1_169F8(u32 *p, u32 v);
void fn_1_16A0C(FNSET *s, FNNODE **it);
void fn_1_16B48(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_17928(EVPAIR *out, s32 key, FNSET *set);
SPRCACHE *fn_1_17980(SPRCACHE *m, s16 del);
GAMESHELL *fn_1_17A04(GAMESHELL *thisP, s16 del);
void *fn_1_17A60(void **thisP, s16 del);
f32 fn_1_17AB8(f32 x);
void fn_1_17AD0(void);
void fn_1_17AD4(void);
void *fn_1_17AD8(void);
void fn_1_17ADC(void);
void fn_1_17AE0(void);
void fn_1_17AE4(void *alloc, void *p, s32 n);
void fn_1_17B0C(void);
void fn_1_17B10(void *alloc, void *p, s32 n);
void fn_1_17B38(void *alloc, void *elem);
void fn_1_17B64(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_17BB8(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_17C04(FNSET *dst, FNSET *src);
void fn_1_17C40(void *alloc, s32 *dst, s32 *src);
void *fn_1_17C74(void *alloc, u32 n, void *hint);
M702VEC *fn_1_17CD8(M702VEC *v, s16 del);
void fn_1_17D64(M702VEC *vp);
void fn_1_17DC0(M702VEC *qv, M702QENT *first, M702QENT *last, u8 *a);
void fn_1_17F40(M702VEC *v, M702QENT *pos, u32 n, M702QENT *val);
void fn_1_18644(M702VEC *qv);
void fn_1_186C8(M702VEC *qv, M702QENT *ent);
M702VEC *fn_1_1875C(M702VEC *v, u8 *cmp, M702VEC *src);
void fn_1_18840(M702QENT *first, M702QENT *last, u8 *cmp);
void fn_1_18968(M702QENT *first, M702QENT *last, u8 *cmp);
void fn_1_18A8C(M702QENT *first, M702QENT *last, u8 *cmp);
void fn_1_18C14(M702QENT *first, s32 len, s32 hole, M702QENT *val);
void *fn_1_18D00(s32 size, void *p);
void fn_1_18D08(char *msg);
void *fn_1_18D44(void *obj, s32 type);
void *fn_1_18DC8(M702VEC *v, s16 del);
void *fn_1_18E20(void *obj, s16 del);
void *fn_1_18E8C(void *obj);
SPRCACHE *fn_1_18F18(SPRCACHE *m, s16 del);
void *fn_1_18F9C(void *obj, s16 del);
void fn_1_191C8(M702REG *reg, M702OBJ *obj);
void fn_1_192B0(void *obj);
void fn_1_192E4(M702REG *reg, REGPAIR *pair);
void EngineUpdateB(void);
void fn_1_19600(s32 key, void (*fn)(void));
void fn_1_19708(s32 key, void (*fn)(void));
LNODE *fn_1_19810(s32 key);
s32 fn_1_1989C(s32 key);
void fn_1_19990(s32 key, M702INTVEC *out);
SPRCACHE *fn_1_19AC0(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_19B3C(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_19BC0(SPRCACHE *m, s16 del);
SPRNODE *fn_1_19C3C(SPRNODE **out, SPRCACHE *m, s32 *key);
SPRPAIR *fn_1_19D48(SPRCACHE *m, s32 *key);
u8 fn_1_19E70(REGMAP *m, s32 *key);
SPRNODE *fn_1_19FB4(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1A0C0(SPRCACHE *m, SPRNODE *n);
void *fn_1_1A520(SPRCACHE *m);
void *fn_1_1A528(void);
EVINS *fn_1_1A52C(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_1A680(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_1A6C0(SPRCACHE *m, SPRNODE *n);
void *fn_1_1AB20(SPRCACHE *m);
void *fn_1_1AB28(void);
EVINS *fn_1_1AB2C(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_1AC80(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1ACC0(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
SPRNODE *fn_1_1AE28(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_1AF90(REGMAP *m, REGNODE **it);
GAMESHELL *fn_1_1B0CC(GAMESHELL *thisP, s16 del);
void fn_1_1B128(LNODE *list, void (*fn)(void *obj));
void *fn_1_1B218(M702VEC *v, s16 del);
void fn_1_1B270(void);
void fn_1_1B274(void);
void fn_1_1B278(void);
void fn_1_1B27C(void);
void fn_1_1B280(void *alloc, void *p, s32 n);
void fn_1_1B2A8(void);
void fn_1_1B2AC(void *alloc, void *p, s32 n);
void fn_1_1B2D4(void);
void *fn_1_1B2D8(M702HOOK *thisP);
void *fn_1_1B32C(M702HOOK *thisP, s16 del);
void fn_1_1B3A0(HU3D_MODEL *model, Mtx *mtx);
void fn_1_1B3E4(LNODE *n);
void *fn_1_1B3F0(LNODE *n, s16 del);
void fn_1_1B454(LNODE *n);
void fn_1_1B478(LNODE *n, LNODE *pos);
void fn_1_1B4A8(LNODE *n, LNODE *pos);
void fn_1_1B4D8(LNODE *thisP, LNODE *other);
void fn_1_1B560(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1B618(LSNCMP cmp, LSN *volatile head);
LSN *fn_1_1BCC0(LSN *a);
LSN *fn_1_1BD14(LSNCMP cmp, LSN *a, LSN *b);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *shell, s32 objMax, s32 prio);
void GameShell_StartActor(GAMESHELL *shell);
void fn_1_1C038(void);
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
void fn_1_1C758(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
GAMESHELL *fn_1_1C81C(GAMESHELL *thisP, s16 del);
void fn_1_1C878(void);
void fn_1_1C8F8(void);
void fn_1_1C8FC(M702MODELREC *thisP);
M702MODELREC *fn_1_1C978(M702MODELREC *thisP, void *data);
M702MODELREC *fn_1_1CA14(M702MODELREC *thisP, s32 dataNum);
void fn_1_1CA58(M702MODELREC *thisP, s32 dataNum);
void *fn_1_1CAF8(M702MODELREC *thisP, void *fn);
s32 fn_1_1CB94(s32 n);
M702MODELREC *fn_1_1CC00(M702MODELREC *thisP, s32 charNo, s32 kind);
M702MODELREC *fn_1_1CD14(M702MODELREC *thisP, M702MODELREC *volatile src);
M702MODELREC *fn_1_1CDC4(M702MODELREC *thisP, M702MODELREC *src);
void fn_1_1CE78(M702MODELREC *thisP, s16 id);
void fn_1_1CEC0(M702MODELREC *thisP, s32 attr);
void fn_1_1CEF8(M702MODELREC *thisP, s32 attr);
u32 fn_1_1CF30(M702MODELREC *thisP);
void fn_1_1CF64(M702MODELREC *thisP, f32 *src);
void fn_1_1CFE0(M702MODELREC *thisP, Vec *v);
Vec *fn_1_1D028(M702MODELREC *thisP, Vec *v);
void fn_1_1D070(M702MODELREC *thisP, Vec *v);
Vec *fn_1_1D0B8(M702MODELREC *thisP, Vec *v);
void fn_1_1D100(M702MODELREC *thisP, f32 y);
f32 fn_1_1D150(M702MODELREC *thisP);
void fn_1_1D18C(M702MODELREC *thisP, Vec *v);
void fn_1_1D1D4(M702MODELREC *thisP, f32 s);
void fn_1_1D21C(M702MODELREC *thisP, f32 lvl);
void fn_1_1D254(M702MODELREC *thisP, s16 layer);
void fn_1_1D28C(M702MODELREC *thisP, u16 bit);
u8 fn_1_1D2C4(M702MODELREC *thisP, u16 bit);
void fn_1_1D310(M702MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
s32 fn_1_1D378(M702MODELREC *thisP, u8 dynamicF);
void fn_1_1D3BC(M702MODELREC *thisP, Vec *v);
void fn_1_1D400(M702MODELREC *thisP, void *p);
Mtx *fn_1_1D420(M702MODELREC *thisP);
void fn_1_1D440(M702MODELREC *thisP, Mtx src);
void fn_1_1D4A8(M702MODELREC *thisP, char *objName, Mtx mtx);
M702NODE *fn_1_1D4EC(M702MODELREC *thisP, const char *name);
void fn_1_1D538(M702MODELREC *thisP, M702VEC *out);
void fn_1_1D5E4(M702MODELREC *thisP, M702VEC *out, char *name);
M702INTVEC *fn_1_1D67C(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_1D710(M702INTVEC *thisP, s16 del);
void fn_1_1D79C(M702MODELREC *thisP, M702VEC *out, M702VEC *names);
void fn_1_1D918(M702MODELREC *thisP);
void fn_1_1D948(M702MODELREC *thisP, char *objName);
void fn_1_1D9AC(M702MODELREC *thisP, char *objName);
void fn_1_1DA10(M702MODELREC *thisP);
void fn_1_1DA40(M702MODELREC *thisP);
void fn_1_1DA70(M702MODELREC *thisP, char *objName);
void fn_1_1DAA8(M702MODELREC *thisP);
void fn_1_1DAD8(M702MODELREC *thisP, char *objName);
void fn_1_1DB3C(M702MODELREC *thisP, char *objName);
void fn_1_1DB9C(M702MODELREC *thisP, char *objName);
void fn_1_1DBFC(M702MODELREC *thisP, char *objName);
void fn_1_1DC90(M702MODELREC *thisP, char *objName);
Vec *fn_1_1DD24(M702MODELREC *thisP, char *objName, Vec *out);
void fn_1_1DD74(M702MODELREC *thisP, f32 t);
void fn_1_1DDAC(M702MODELREC *thisP, f32 t);
void fn_1_1DDE4(M702MODELREC *thisP, f32 t);
void fn_1_1DE1C(M702MODELREC *thisP, f32 start, f32 end);
f32 fn_1_1DE94(M702MODELREC *thisP);
f32 fn_1_1DF18(M702MODELREC *thisP);
f32 fn_1_1DF4C(M702MODELREC *thisP);
f32 fn_1_1DF80(M702MODELREC *thisP);
f32 fn_1_1DFB4(M702MODELREC *thisP);
f32 fn_1_1DFE8(M702MODELREC *thisP);
void fn_1_1E01C(M702MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_1E124(M702MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_1E1C4(M702MODELREC *thisP);
s32 fn_1_1E22C(M702MODELREC *thisP);
u8 fn_1_1E354(M702MODELREC *thisP);
void fn_1_1E398(M702MODELREC *thisP);
void fn_1_1E3C8(M702MODELREC *thisP);
void fn_1_1E3F8(M702MODELREC *thisP, char *objName, u32 attr);
void fn_1_1E438(M702MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_1E478(M702MODELREC *thisP);
void fn_1_1E4A8(M702MODELREC *thisP, char *objName, s16 dst);
void fn_1_1E4FC(void);
void fn_1_1E510(void);
void **fn_1_1E524(M702VEC *v, void **it);
void fn_1_1E5B4(M702MT *r, u32 seed);
void fn_1_1E628(M702MT *r, u32 *key, u32 len);
u32 fn_1_1E7EC(M702MT *r);
u32 fn_1_1E978(M702MT *r);
f32 fn_1_1EB10(M702MT *r);
f32 fn_1_1ECD4(M702MT *r);
f32 fn_1_1EE98(M702MT *r);
f64 fn_1_1F06C(M702MT *r);
f32 fn_1_1F3E4(M702MT *r);
void *fn_1_1F5B4(void *p, s32 slot, s32 arg);
void *fn_1_1F61C(void *p, s16 del);
void fn_1_1F674(M702CHROBJ *o, s32 slot);
s32 fn_1_1F67C(void *p);
s32 fn_1_1F6E4(void *p);
s16 fn_1_1F700(void *p);
s32 fn_1_1F71C(void *p);
s16 fn_1_1F748(void *p);
void fn_1_1F764(s32 *self, s32 type, s32 time);
s32 fn_1_1F834(void);
M702INTVEC *fn_1_1F9EC(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_1FA80(M702INTVEC *thisP, s16 del);
u16 fn_1_1FB0C(void *p);
u16 fn_1_1FBBC(void *p);
u16 fn_1_1FC6C(void *p);
f32 fn_1_1FD1C(void *p);
f32 fn_1_1FDE4(void *p);
f32 fn_1_1FEAC(void *p);
f32 fn_1_1FF74(void *p);
f32 fn_1_2003C(void *p);
f32 fn_1_20104(void *p);
u8 fn_1_201CC(void *p);
u8 fn_1_20278(void *p);
u8 fn_1_20324(void *p);
u16 fn_1_203D0(void *p);
u16 fn_1_2047C(void *p);
f32 fn_1_20528(M702CHROBJ *o);
void fn_1_20578(u8 v);
M702INTVEC *fn_1_20588(M702INTVEC *thisP, s16 del);
void fn_1_2060C(M702S16VEC *v, u32 n, u16 *valp);
void fn_1_20708(M702S16VEC *v, u16 *pos, u32 n, u16 *val);
void RandSeed(u32 seed);
s32 fn_1_20AE8(void);
s32 RandMod(s32 n);
s32 fn_1_20B6C(void);
f32 fn_1_20B94(f32 scale);
f32 fn_1_20BCC(f32 a, f32 b);
void fn_1_20C1C(void);
s32 fn_1_2168C(Vec *a, Vec *b);
s32 fn_1_21734(Vec *a, Vec *b, f32 bias, f32 k);
s32 fn_1_21904(f32 *out, Vec *p0, Vec *p1, Vec *q0, Vec *q1);
void fn_1_21C08(const VoidFunc *list);
void fn_1_21C58(void);
OSPriority ThreadCurrentPriority(void);
THREADOBJ *fn_1_21C80(THREADOBJ *obj, s32 stackSize);
THREADOBJ *fn_1_21CFC(THREADOBJ *obj, s16 del);
u8 ThreadIsTerminated(THREADOBJ *obj);
s32 ThreadResume(THREADOBJ *obj, s32 arg);
s32 ThreadYield(THREADOBJ *obj, s32 arg);
void *ThreadEntry(void *arg);
M702OSTHREAD *fn_1_21EE8(M702OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
M702OSTHREAD *fn_1_21F70(M702OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_21FEC(M702OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
M702OSTHREAD *fn_1_220B0(M702OSTHREAD *os, s16 del);
s32 fn_1_221C8(M702OSTHREAD *os);
s32 fn_1_22268(u32 *stack, s32 mode);
void fn_1_222DC(u32 *stack, s32 words);
MGTIMER **fn_1_22328(MGTIMER **t, s32 kind);
MGTIMER **fn_1_223C0(MGTIMER **thisP, s16 del);
void fn_1_22414(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime);
s32 fn_1_2245C(MGTIMER **t);
void fn_1_2248C(MGTIMER **t, f32 x, f32 y);
void fn_1_224CC(MGTIMER **t, s32 xIdx, s32 yIdx);
void fn_1_2257C(MGTIMER **t, f32 *x, f32 *y);
typedef struct M708Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M702TIMER;

void fn_1_225BC(M702TIMER *t, s32 offType);
void fn_1_22640(MGTIMER **t);
void fn_1_22670(MGTIMER **t);
void fn_1_2269C(MGTIMER **t);
void fn_1_226CC(MGTIMER **t);
u8 fn_1_22708(MGTIMER **t);
void fn_1_22748(MGTIMER **t, s32 recordTime);
void fn_1_22794(MGTIMER **t, u8 r, u8 g, u8 b);

/* Runs a null-terminated list of static constructors/destructors. */
void fn_1_21C08(const VoidFunc *list)
{
    VoidFunc func;

    while ((func = *list++) != 0) {
        func();
    }
}

void fn_1_21C58(void)
{
}

OSPriority ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* CThread constructor: owns a heap stack of stackSize bytes, runs at the creator's priority. */
THREADOBJ *fn_1_21C80(THREADOBJ *obj, s32 stackSize)
{
    OSPriority prio;

    obj->vtbl = lbl_1_data_13B0;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_21EE8((M702OSTHREAD *)&obj->thread, ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

/* CThread destructor. */
THREADOBJ *fn_1_21CFC(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vtbl = lbl_1_data_13B0;
        fn_1_220B0((M702OSTHREAD *)&obj->thread, -1);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

u8 ThreadIsTerminated(THREADOBJ *obj)
{
    OSThread *thread = &obj->thread;

    return OSIsThreadTerminated(thread) != 0;
}

/* Scheduler side: run the game thread until it yields (or return the last result if it has finished). */
s32 ThreadResume(THREADOBJ *obj, s32 arg)
{
    OSThread *t0;
    OSThread *t1;
    void *sem;

    t0 = &obj->thread;
    if (OSIsThreadTerminated(t0)) {
        return obj->result;
    }
    obj->result = arg;
    t1 = &obj->thread;
    OSResumeThread(t1);
    sem = obj->sem;
    OSWaitSemaphore(sem);
    return obj->result;
}

/* Game thread side: publish `arg`, wake the waiting scheduler, then sleep until resumed. */
s32 ThreadYield(THREADOBJ *obj, s32 arg)
{
    void *sem;
    OSThread *th;

    obj->result = arg;
    sem = obj->sem;
    OSSignalSemaphore(sem);
    th = &obj->thread;
    OSSuspendThread(th);
    return obj->result;
}

typedef struct ThreadVt_s {
    void *rtti[2];
    void *dtor;
    void (*run)(THREADOBJ *obj, s32 arg);
} ThreadVt;

#pragma cplusplus on
class ThreadObjV {
public:
    virtual ~ThreadObjV() = 0;
    virtual void run(s32 arg) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void *ThreadEntry(void *arg)
{
    THREADOBJ *obj = (THREADOBJ *)arg;

    u8 *sem;

    ((ThreadObjV *)obj)->run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}
#pragma cplusplus off

/* OS thread with a heap-allocated stack. */
M702OSTHREAD *fn_1_21EE8(M702OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_F430(words * 4);

    os->stackMem = stack;
    fn_1_21FEC(os, func, arg, stack, words, prio, attr);
    return os;
}

/* OS thread on a caller-owned stack. */
M702OSTHREAD *fn_1_21F70(M702OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = stackSize / 4;
    fn_1_21FEC(os, func, arg, stack, words, prio, attr);
    return os;
}

/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_21FEC(M702OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_222DC(stack, stackWords);
    fn_1_22268(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_13C0, 0x66, lbl_1_data_13CB);
    }
}

/* OS thread destructor: cancels the thread, reports stack usage in debug builds, frees the stack. */
M702OSTHREAD *fn_1_220B0(M702OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_B00 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_221C8(os);
            printf(lbl_1_data_13E4, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_F514(os->stackMem);
        if (del > 0) {
            OpDelete(os);
        }
    }
    return os;
}

/* Returns how many bytes at the bottom of the stack were never touched. */
s32 fn_1_221C8(M702OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_22268(base, 1) != 0) {
        OSPanic(lbl_1_data_13C0, 0x85, lbl_1_data_1421);
    }
    cur = base;
    end = (u32 *)os->thread.stackBase;
    while (cur < end) {
        if (*cur != STACK_MAGIC) {
            break;
        }
        cur++;
    }
    return (s32)cur - (s32)base;
}

/* mode 0: write the guard words (first 8 words); mode 1: returns 1 if any was overwritten. */
s32 fn_1_22268(u32 *stack, s32 mode)
{
    u32 *end = stack + 8;

    switch (mode) {
        case 0:
            while (stack != end) {
                *stack++ = STACK_MAGIC;
            }
            break;
        case 1:
            while (stack != end) {
                if (*stack++ != STACK_MAGIC) {
                    return 1;
                }
            }
            break;
    }
    return 0;
}

/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_222DC(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_B00 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}

/* MgTimer wrapper (holder of one MGTIMER *) constructor: timer kind 0..2, then default position. */
const char TimerRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: timer.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const f32 lbl_1_rodata_E80[3][3] = { { 50.0f, 526.0f, 288.0f }, { 100.0f, 493.0f, 296.75f }, { 100.0f, 493.0f, 296.75f } };
const f32 lbl_1_rodata_EA4[3][2] = { { 61.0f, 419.0f }, { 75.0f, 421.0f }, { 75.0f, 421.0f } };

#pragma cplusplus on
namespace std {
namespace __fn_1_22328 {
struct MGTIMER;
struct MgTimer {
    MGTIMER *timer;
};
extern "C" MGTIMER *MgTimerCreate(s16 type);
extern "C" void fn_1_224CC(MgTimer *self, s32 a, s32 b);
inline void createTimer(MgTimer *self, s32 kind)
{
    switch (kind) {
        case 0:
            self->timer = MgTimerCreate(0);
            break;
        case 1:
            self->timer = MgTimerCreate(1);
            break;
        case 2:
            self->timer = MgTimerCreate(2);
            break;
        default:
            ((void)0); /* assert(false), compiled out */
            break;
    }
}
extern "C" MgTimer *fn_1_22328(MgTimer *self, s32 kind)
{
    createTimer(self, kind);
    fn_1_224CC(self, 2, 0);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_223C0(MGTIMER **thisP, s16 del)
{

    if (thisP != 0) {
        MgTimerKill(*thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* MgTimer wrapper (holder of one MGTIMER *) methods used by Game_Run. */
void fn_1_22414(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(*t, maxTime, endTime, recordTime);
}

s32 fn_1_2245C(MGTIMER **t)
{
    return MgTimerValueGet(*t);
}

void fn_1_2248C(MGTIMER **t, f32 x, f32 y)
{
    MgTimerPosSet(*t, x, y);
}

/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_224CC(MGTIMER **t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_E80[(*t)->type][xIdx];
    y = lbl_1_rodata_EA4[(*t)->type][yIdx];
    MgTimerPosSet(*t, x, y);
}

void fn_1_2257C(MGTIMER **t, f32 *x, f32 *y)
{
    MgTimerPosGet(*t, x, y);
}

void fn_1_225BC(M702TIMER *t, s32 offType)
{
    switch (offType) {
        case 0:
            MgTimerModeOnSet(t->timer, 0);
            break;
        case 1:
            MgTimerModeOnSet(t->timer, 1);
            break;
        case 2:
            MgTimerModeOnSet(t->timer, 2);
            return;
    }
}

void fn_1_22640(MGTIMER **t)
{
    MgTimerModeOffSet(*t);
}

/* Starts the timer once. */
void fn_1_22670(MGTIMER **t)
{
    if ((*t)->stopF == 0) {
        (*t)->stopF = 1;
        (*t)->mode = 1;
    }
}

void fn_1_2269C(MGTIMER **t)
{
    MgTimerRecordDispOn(*t);
}

/* Restarts the wrapped timer as a normal one. */
void fn_1_226CC(MGTIMER **t)
{
    MgTimerKill(*t);
    *t = MgTimerCreate(0);
}

u8 fn_1_22708(MGTIMER **t)
{
    return MgTimerDoneCheck(*t) != 0;
}

void fn_1_22748(MGTIMER **t, s32 recordTime)
{
    if (_CheckFlag(0x10010) == 0) {
        MgTimerRecordSet(*t, recordTime);
    }
}

void fn_1_22794(MGTIMER **t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(*t, r, g, b);
}
