#ifndef M708DLL_H
#define M708DLL_H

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

typedef struct M708Pair28_s M708PAIR28;
typedef struct M708MotModel_s M708MOTMODEL;
typedef struct M708Act_s M708ACT;
typedef struct M708Repeat_s M708REPEAT;
typedef struct M708Sel_s M708SEL;
typedef struct M708CamObj_s M708CAMOBJ;
typedef struct M708Tween_s M708TWEEN;
typedef struct M708Model2_s M708MODEL2;
typedef struct M708PropObj_s M708PROPOBJ;
typedef struct M708Clock_s M708CLOCK;
typedef struct M708SBox_s M708SBOX;
typedef struct M708Hook_s {
    /* 0x0 */ void **vtbl;
    /* 0x4 */ void *chr;
    /* 0x8 */ s32 dif;
    /* 0xC */ s32 f0C;
} M708HOOK;
typedef struct M708SprPair_s M708SPRPAIR;
typedef struct M708PairVec_s M708PAIRVEC;
typedef struct M708SbRow_s M708SBROW;
typedef struct M708ObjHolder_s {
    struct M708Obj_s *obj;
} M708OBJHOLDER;
typedef struct M708ModelHolder_s {
    struct M708ModelVec_s *p;
} M708MODELHOLDER;
typedef struct M708SprQHolder_s {
    struct M708SprQ_s *p;
} M708SPRQHOLDER;
typedef struct M708CtlObj_s M708CTLOBJ;
typedef struct M708CtlMsg_s M708CTLMSG;
typedef struct M708PlObj_s M708PLAYEROBJ;
typedef u8 (*M708PLCMP)(M708PLAYEROBJ *, M708PLAYEROBJ *);
typedef struct M708ShufObj_s M708SHUFOBJ;
typedef struct M708SprQ_s M708SPRQ;
typedef struct M708SprQVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M708SPRQ **data;
} M708SPRQVEC;
typedef u8 (*M708SPRCMP)(M708SPRQ *, M708SPRQ *);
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
    /* 0x04 */ s32 winner[8]; /* player slots, -1 = empty; the group is packed in the high half while sorting */
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
} GAMESHELL;
#pragma cplusplus on
/* C++ view of GAMESHELL (same layout, vptr at +0) for the functions that dispatch virtually. */
class GameShellV {
public:
    virtual GameShellV *vdtor(s16 del);
    virtual void setup(OMOBJMAN *objMan);
    virtual void update();
    virtual void onExit();
    /* 0x04 */ s32 winner[8];
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
};
/* C++ views of the polymorphic framework objects: the vptr at +0 (M708VObj) or after two list
 * words at +8 (M708VNode). Slot names are vtable byte offsets. */
class M708VObj {
public:
    virtual M708VObj *vdtor(s16 del);
    virtual void v0C();
    virtual void v10();
    virtual void v14();
};
class M708VNode {
public:
    void *link[2];
    virtual M708VNode *vdtor(s16 del);
    virtual void v0C();
    virtual void v10();
    virtual void v14();
};
#pragma cplusplus reset
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))
extern GAMESHELL *ShellInst;
extern GAMESHELLVTBL ShellBaseVtbl;
extern u8 ShellExitNormal;
extern u8 ShellNoFade;
extern s32 ShellTimeA;
extern s32 ShellTimeB;
extern s32 ShellTimeC;
struct M708Vec_s;
struct M708EvMap_s;
struct M708EvNode_s;
typedef struct M708IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M708INTVEC;
typedef struct M708It_s {
    s32 *p;
    s32 unk;
} M708IT;
typedef struct M708ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M708SHBUF;
typedef struct M708Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 *holder; /* 0x3C bytes: +4 REG, +0x34 MgTimer wrapper, +0x38 flags object */
} M708GAME;
typedef struct M708Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M708TIMER;
typedef struct M708Holder_s {
    /* 0x00 */ u8 base[0x34];
    /* 0x34 */ M708TIMER timerWrap;
    /* 0x38 */ u8 flags;
    /* 0x39 */ u8 playing;
    /* 0x3A */ u8 done;
} M708HOLDER;
typedef struct M708HolderRef_s {
    /* 0x0 */ M708HOLDER *h;
} M708HOLDERREF;
typedef struct M708Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M708DELEGATE;
typedef struct M708Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M708MSG;
struct M708Look_s;
struct M708Pose_s;
extern void fn_1_F714(s32 n);
typedef struct M708ModelRec_s {
    /* 0x00 */ s16 model;
} M708MODELREC;
typedef struct M708Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M708NODE;
struct M708Player_s;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void); /* abort */
struct M708Ctrl_s;
struct M708Player_s;
typedef struct M708CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M708Ctrl_s *(*dtor)(struct M708Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M708Ctrl_s *ctrl, M708MSG *msg);
    /* 0x10 */ void (*update)(struct M708Ctrl_s *ctrl, struct M708Player_s *player);
} M708CTRLVTBL;
typedef struct M708Ctrl_s {
    /* 0x00 */ M708CTRLVTBL *vtbl;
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
    /* 0x44 */ M708DELEGATE cb;
} M708CTRL;
typedef struct M708Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 inp[4];
    /* 0x14 */ M708MODELREC chr; /* character model handle: first field is the Hu3D id */
    /* 0x16 */ u8 pad16[0x28 - 0x16];
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M708CTRL *ctrl; /* AI (0x50) or human (0x2C) controller with a virtual destructor */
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
    /* 0x6C */ M708MODELREC *mdl;
    /* 0x70 */ char *hookA;
    /* 0x74 */ char *hookB;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M708DELEGATE cb;
} M708PLAYER;
typedef struct M708CtrlHolder_s {
    M708CTRL *ctrl;
} M708CTRLHOLDER;
typedef struct M708SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M708SNDVIEW;
typedef struct M708Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M708RANGE;
extern M708SNDVIEW lbl_1_data_390[16];
extern M708RANGE lbl_1_data_450;
extern u16 lbl_1_data_460;
extern s32 lbl_1_data_464;
extern f32 lbl_1_data_468;
extern f32 lbl_1_data_46C[16];
extern u16 lbl_1_bss_A0;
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
extern SPRCACHE *lbl_1_bss_A8;
typedef struct M708Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M708LOOK;
typedef struct ZeroV_s {
    s32 v;
} ZEROV;
typedef struct M708Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M708VEC;
typedef struct M708ModelVec_s {
    /* 0x00 */ M708MODELREC rec;
    /* 0x04 */ struct M708Vec_s vec;
} M708MODELVEC;
typedef struct M708Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M708VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M708VEC b; /* f32[] sphere radii */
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
} M708SOLVE;
extern f32 lbl_1_rodata_4AC;
extern f32 lbl_1_rodata_4B0;
typedef struct M708Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M708VPORT;
extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
extern f64 lbl_1_rodata_840;
extern f64 lbl_1_rodata_850;
extern f32 lbl_1_rodata_83C;
extern f32 lbl_1_rodata_858;
extern f32 lbl_1_rodata_848;
extern f64 lbl_1_rodata_868;
extern f32 lbl_1_rodata_85C;
extern f32 lbl_1_rodata_860;
extern s32 lbl_1_data_13E8;
extern u8 lbl_1_data_13FC[0x1D];
extern u8 lbl_1_data_1419[0x1A];
extern u8 lbl_1_data_1433[0x1D];
typedef struct M708Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M708POSE;
typedef struct M708CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M708CAMMOTION;
typedef struct M708Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M708VEC motions;
} M708CHAR;
extern f32 lbl_1_rodata_504;
struct M708Vec_s;
typedef struct M708Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M708PTMF;
typedef struct M708StateObj_s {
    /* 0x00 */ u8 pad0[0x2C];
    /* 0x2C */ M708PTMF state;
} M708STATEOBJ;
typedef struct M708Bound_s {
    /* 0x0 */ M708PTMF mfn;
    /* 0xC */ void *obj;
} M708BOUND;
typedef struct M708Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M708BOUND bound;
} M708FUNCTOR;
typedef struct M708MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M708MOTENT;
typedef struct M708KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M708KILLFN;
typedef struct M708LookEx_s {
    /* 0x00 */ M708LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M708LOOKEX;
extern f32 lbl_1_rodata_548;
extern void *lbl_1_bss_C8;
extern s16 fn_1_14DEC(struct M708Char_s *c, u32 key);
extern void fn_1_14FF8(M708VEC *v, void *pos, u32 n, void *val);
extern void fn_1_156BC(M708VEC *v);
typedef struct M708FnNode_s {
    /* 0x0 */ struct M708FnNode_s *left;
    /* 0x4 */ struct M708FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M708FUNCTOR *key;
} FNNODE;
typedef struct M708FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;
typedef struct M708EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;
typedef struct M708EvNode_s {
    /* 0x0 */ struct M708EvNode_s *left;
    /* 0x4 */ struct M708EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;
typedef struct M708EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;
typedef struct M708EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M708EVMSG;
typedef struct M708QEnt_s {
    /* 0x0 */ M708EVMSG msg;
    /* 0xC */ f32 time;
} M708QENT;
typedef struct M708EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M708VEC queue; /* heap of M708QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M708EVHUB;
typedef struct M708FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;
typedef struct M708EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;
extern void *lbl_1_bss_10;
extern void *lbl_1_data_11F0;
extern u8 lbl_1_data_1488;
extern f64 lbl_1_rodata_5E8;
extern char lbl_1_data_1214[];
extern char lbl_1_data_1229[];
extern char lbl_1_data_125E[];
typedef struct M708LNode_s {
    /* 0x0 */ struct M708LNode_s *next;
    /* 0x4 */ struct M708LNode_s *prev;
} LNODE;
typedef struct M708Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M708OBJ;
typedef struct M708Shadow_s {
    /* 0x00 */ M708OBJ base;
    /* 0x10 */ M708VPORT cfg;
    /* 0x34 */ u16 camBit;
    /* 0x36 */ u8 enable : 1;
    u8 flags : 7;
    /* 0x38 */ Vec dir;
    /* 0x44 */ M708INTVEC slotA[16];
    /* 0x104 */ M708INTVEC slotB[16];
} M708SHADOW; /* size 0x1C4 */
typedef struct M708RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;
typedef struct M708RegNode_s {
    /* 0x0 */ struct M708RegNode_s *left;
    /* 0x4 */ struct M708RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;
typedef struct M708RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;
typedef struct M708Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M708REG;
typedef struct M708RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;
typedef struct M708RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;
extern M708REG *lbl_1_bss_40;
extern u8 lbl_1_data_1280[];
extern void fn_1_18580(LNODE *head, void (*fn)(void *obj));
extern u8 lbl_1_bss_E0;
extern u8 lbl_1_bss_E1;
typedef struct M708Lsn_s {
    struct M708Lsn_s *next;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);
typedef struct M708MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M708MT;
typedef struct M708CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M708CHAR ch;
} M708CHROBJ;
typedef struct M708S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M708S16VEC;
extern M708MT lbl_1_bss_E8;
#define CHROBJ ((M708CHROBJ *)p)
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;
extern s32 OSSignalSemaphore(void *sem);
typedef struct M708OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M708OSTHREAD;
#define STACK_MAGIC 0xDEADBABE
extern char lbl_1_data_1548[];
extern char lbl_1_data_156C[];
extern char lbl_1_data_15A9[];
extern u8 lbl_1_bss_AF8;
extern u8 lbl_1_data_14D8[];

/* All functions in address order. Heuristic signatures where no sibling twin exists. */
M708MOTMODEL *fn_1_0(M708MOTMODEL *, s32);
void *fn_1_D0(M708MODELVEC *self, s16 del);
void fn_1_128(M708MOTMODEL *thisP, u8 flag);
void fn_1_200(M708MOTMODEL *thisP, u8 flag);
u8 MotModel_Update(M708MOTMODEL *self);
f64 SecToFramesF(f64 sec);
void fn_1_37C(void);
s32 SecToFrames(s32 sec);
M708CAMOBJ *fn_1_444(M708CAMOBJ *);
void * fn_1_61C(void *, s16);
void fn_1_6D0(M708CAMOBJ *thisP);
void fn_1_730(M708CAMOBJ *thisP, M708MSG *msg);
void fn_1_7B0(M708CAMOBJ *thisP, M708POSE *pose, f32 sec);
void fn_1_91C(M708CAMOBJ *thisP);
void fn_1_B0C(M708CAMOBJ *thisP);
void fn_1_BD4(M708CAMOBJ *thisP);
void * fn_1_CE8(void *, s16);
void fn_1_D44(M708TWEEN *t, f32 end, s32 total);
void fn_1_D88(M708TWEEN *t, f32 start, f32 end, s32 total);
f32 fn_1_DBC(M708TWEEN *t);
void fn_1_E9C(void);
f32 SecToFramesF32(f32 sec);
void fn_1_EE0(void);
void fn_1_EE8(void);
void fn_1_EF0(void);
void fn_1_EF8(void);
M708HOOK *fn_1_F00(M708HOOK *, void *);
void * fn_1_F30(void *, s16);
void fn_1_F9C(M708REPEAT *thisP);
M708HOOK *fn_1_1114(M708HOOK *, void *);
void * fn_1_117C(void *, s16);
void fn_1_11E8(M708SEL *thisP);
void fn_1_12AC(M708SEL *thisP);
void *fn_1_1398(void **thisP, s16 del);
void fn_1_13F0(void);
void fn_1_13F4(void *v);
void *fn_1_1404(void *thisP, s16 del);
void fn_1_1468(void *holder);
void fn_1_14AC(void *holder);
void fn_1_14F0(void *holder);
void *fn_1_1514(void *thisP, s16 del);
void fn_1_1570(void);
M708GAME *fn_1_15A0(M708GAME *);
M708GAME *fn_1_1688(M708GAME *thisP, s16 del);
void fn_1_177C(M708GAME *);
void Game_Update(M708GAME *game);
void Game_OnExit(void);
void Game_BroadcastMsg(M708GAME *, M708MSG *);
void Game_Run(M708GAME *);
void Game_RoundLoop(M708GAME *);
void Game_FadeOutIn(M708GAME *);
void Game_Wait(M708GAME *, f32);
void *Holder_dtor(M708HOLDERREF *r, s16 del);
void fn_1_1D60(void);
void fn_1_1DF4(void);
void fn_1_1DFC(void);
void fn_1_1E04(void);
void fn_1_1E0C(void);
void fn_1_1E74(void);
M708CLOCK *fn_1_1EF4(M708CLOCK *);
M708MODELREC *fn_1_2048(M708MODELREC *r, s16 del);
void *Clock_dtor(M708CLOCK *self, s16 del);
void fn_1_2188(M708CLOCK *self);
void Clock_Msg(M708CLOCK *self, M708MSG *msg);
void Clock_Update(M708CLOCK *self);
void Clock_CastShadow(M708CLOCK *self);
void *fn_1_2564(void *self, s16 del);
void fn_1_25C0(void);
void fn_1_25F0(void);
void fn_1_25F8(void);
void fn_1_2600(void);
void Players_CallState(M708PTMF *f);
s32 Player_ScoreGreater(M708PLAYEROBJ *a, M708PLAYEROBJ *b);
M708PLAYEROBJ *fn_1_28CC(M708PLAYEROBJ *, s32);
void *Player_dtor(M708PLAYEROBJ *p, s16 del);
void fn_1_2D44(M708PLAYEROBJ *self);
void fn_1_2D7C(void);
M708INTVEC *fn_1_3100(M708INTVEC *self, s16 del);
void *fn_1_3194(M708INTVEC *self, s16 del);
void fn_1_3220(void);
void Players_Rank(void);
s32 fn_1_33A8(void);
void fn_1_3454(void);
void Player_StatePropStart(M708PLAYEROBJ *self);
void fn_1_3494(M708PLAYEROBJ *self);
void Player_StateWait(M708PLAYEROBJ *self);
void Player_StateStart(M708PLAYEROBJ *self);
void fn_1_3600(M708PLAYEROBJ *self);
void fn_1_3698(M708ACT *act, s32 d);
void fn_1_36DC(M708ACT *act);
void fn_1_37A4(M708PLAYEROBJ *self);
void fn_1_3830(M708PLAYEROBJ *self);
void fn_1_396C(M708PLAYEROBJ *self);
void fn_1_3A34(M708PLAYEROBJ *self);
void fn_1_3AB4(M708PLAYEROBJ *self);
void fn_1_3AC8(M708PLAYEROBJ *self);
void fn_1_3B98(M708PLAYEROBJ *self);
M708CTLOBJ *fn_1_3C98(M708CTLOBJ *thisP, s16 del);
void fn_1_3D18(M708CTLOBJ *self, M708CTLMSG *volatile msg);
void fn_1_4880(void);
M708CTRLHOLDER *fn_1_4884(M708CTRLHOLDER *thisP, s16 del);
M708OBJHOLDER *fn_1_4900(M708OBJHOLDER *self, s16 del);
M708MODELHOLDER *fn_1_497C(M708MODELHOLDER *self, s16 del);
M708OBJHOLDER *fn_1_49D4(M708OBJHOLDER *self, s16 del);
M708INTVEC *fn_1_4A50(M708INTVEC *self, s16 del);
void fn_1_4AD4(M708VEC *v, u32 n, s32 *valp);
void **fn_1_4BCC(M708VEC *v, void **it);
void VecInsert(M708INTVEC *vec, s32 *pos, u32 n, s32 *val);
void Players_Sort(M708PLAYEROBJ **first, M708PLAYEROBJ **last, M708PLCMP cmp);
void Players_Median3(M708PLAYEROBJ **a, M708PLAYEROBJ **b, M708PLAYEROBJ **c, M708PLCMP cmp);
void Players_SelectSort(M708PLAYEROBJ **first, M708PLAYEROBJ **last, M708PLCMP cmp);
void fn_1_55D0(void);
void fn_1_5684(void);
void fn_1_568C(void);
void fn_1_5694(void);
void fn_1_569C(void);
M708PROPOBJ *fn_1_56A4(M708PROPOBJ *, s32);
M708PROPOBJ *fn_1_576C(M708PROPOBJ *thisP, s16 del);
void fn_1_57DC(void);
void fn_1_5800(void);
M708INTVEC *fn_1_59DC(M708INTVEC *self, s16 del);
M708INTVEC *fn_1_5A70(M708INTVEC *self, s16 del);
void Prop_Start(M708PROPOBJ *self);
void fn_1_5B60(M708PROPOBJ *o, s32 delta);
void fn_1_5C54(M708PROPOBJ *);
void fn_1_5C60(M708PROPOBJ *self);
s32 fn_1_5C90(M708PROPOBJ *);
void fn_1_5C98(M708PROPOBJ *self);
M708SHUFOBJ *fn_1_5E38(M708SHUFOBJ *, s32);
void *fn_1_6414(M708INTVEC *self, s16 del);
M708INTVEC *fn_1_64A8(M708INTVEC *self, s16 del);
M708SHUFOBJ *fn_1_6534(M708SHUFOBJ *thisP, s16 del);
s32 fn_1_6658(M708SHUFOBJ *o);
void fn_1_66DC(M708SHUFOBJ *thisP);
void fn_1_675C(M708SHUFOBJ *thisP);
void fn_1_67DC(M708SHUFOBJ *thisP);
void fn_1_689C(M708SHUFOBJ *thisP, M708MSG *msg);
void fn_1_69A8(M708SHUFOBJ *thisP);
void fn_1_6A08(M708SHUFOBJ *thisP);
void fn_1_6A48(M708VEC *v, u32 n);
void fn_1_6B7C(void);
M708SPRQHOLDER *fn_1_6BAC(M708SPRQHOLDER *self, s16 del);
void *fn_1_6C04(void *self, s16 del);
void fn_1_6C60(void);
void fn_1_6C68(void);
HU3D_CAMERA *fn_1_6C70(u16 mask);
M708SNDVIEW *fn_1_6CD4(u16 mask);
f32 fn_1_6D38(Vec *pos, Vec *out, HU3D_CAMERA *cam, M708SNDVIEW *view);
s16 fn_1_6E8C(f32 dist);
s16 fn_1_6F80(f32 *x, s32 *range);
s32 fn_1_7070(s32 se);
void fn_1_7098(s32 id);
void fn_1_70C0(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_70EC(void);
void fn_1_70F0(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_7150(s32 layout);
s16 fn_1_7578(u16 mask, Vec *pos);
s16 fn_1_76FC(u16 mask, Vec *pos);
void fn_1_7994(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_7D74(u16 mask, s32 id, Vec *pos);
void fn_1_8034(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_82FC(u16 mask, s32 id, Vec *pos);
void fn_1_86F4(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_8AF4(u16 mask, s32 id, Vec *pos);
void fn_1_8DC4(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_9084(u16 mask, s32 id, Vec *pos);
void fn_1_9224(u16 mask, s32 charNo, Vec *pos);
void fn_1_93BC(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_9808(s32 id, s16 pitch);
void fn_1_9840(u16 mask);
void fn_1_9964(u16 mask, f32 aspect);
f32 fn_1_9A30(f32 y0, f32 y1, f32 *a, f32 *b);
void fn_1_9B44(f32 *a, f32 *b, f32 total, f32 m);
void fn_1_9CE0(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1);
void fn_1_A464(s32 mode);
void fn_1_A564(s32 on);
void fn_1_A5A0(s32 on);
void fn_1_A5DC(u16 mask);
void fn_1_A5FC(u16 mask);
void fn_1_A620(f32 v);
f32 fn_1_A630(f32 h, f32 w);
void fn_1_A658(s32 *xs, s32 *ys, s32 nx, s32 ny);
void fn_1_A734(s32 v);
s32 fn_1_A744(void);
void fn_1_A754(s32 x);
void fn_1_A798(s32 y);
void fn_1_A7DC(s32 w, s32 h);
void fn_1_A814(s32 *xs, s32 nx);
void fn_1_A85C(s32 *ys, s32 ny);
void fn_1_A8A4(s32 *xs, s32 *ys, s32 nx, s32 ny);
void fn_1_AA70(void);
SPRCACHE *fn_1_AAF0(SPRCACHE *m, s16 del);
void fn_1_AB74(void);
ANIMDATA *fn_1_AC10(s32 id);
void fn_1_ACD0(void);
void fn_1_AD50(void);
void fn_1_ADEC(s32 *ids, s32 count);
ANIMDATA *fn_1_AEDC(s32 id);
void fn_1_AFB8(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_B100(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_B17C(SPRCACHE *m, s32 *key);
void fn_1_B2A4(SPRNODE **volatile out, SPRCACHE *m, s32 *key);
void fn_1_B3B0(SPRCACHE *m, SPRNODE *n);
void *fn_1_B810(SPRCACHE *m);
void *fn_1_B818(void *a);
void fn_1_B81C(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_B85C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_B9C4(SPRNODE *x, SPRNODE *root);
void fn_1_BE04(SPRNODE *x, SPRNODE **root);
void fn_1_BECC(SPRNODE *x, SPRNODE **root);
SPRCACHE *fn_1_BF94(SPRCACHE *m, s16 del);
void fn_1_BFF0(void *a);
void fn_1_BFF4(void *a);
void fn_1_BFF8(void *alloc, void *p, s32 n);
void fn_1_C020(void *alloc, void *p);
void *fn_1_C024(s32 size);
void fn_1_C0A8(void);
void fn_1_C174(void *obj, void *dtor, void **regmem);
typedef struct M708SphereNode_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ s32 value : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x14 */ u8 rest : 6;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ struct M708SphereNode_s *next;
} M708SPHNODE;
typedef struct M708Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M708SPHERE;
extern char lbl_1_data_525[];
extern char lbl_1_data_53F[];
extern char lbl_1_data_55C[];
extern f32 lbl_1_rodata_484;
extern f32 lbl_1_rodata_488;
extern f32 lbl_1_rodata_48C;
extern f64 lbl_1_rodata_490;
extern f32 lbl_1_rodata_498;
extern f32 lbl_1_rodata_49C;
extern f32 lbl_1_rodata_4A0;
extern f32 lbl_1_rodata_4A4;
extern f32 lbl_1_rodata_4A8;
extern f32 lbl_1_rodata_4F8;
extern M708SPHNODE *lbl_1_bss_C0;
void fn_1_C19C(void);
u8 fn_1_C1FC(M708DELEGATE *m);
s32 fn_1_C22C(M708DELEGATE *a, M708DELEGATE *b);
M708DELEGATE *fn_1_C320(s32 adj, M708DELEGATE *src, M708DELEGATE *dst);
void *OpNew(u32 size);
void *fn_1_C3C4(u32 size);
void OpDelete(void *ptr);
void fn_1_C4A8(void *ptr);
void *fn_1_C50C(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_C5A0(void *mem, s32 size);
void fn_1_C5F0(OPHEAP *h, void *p);
void fn_1_C6D4(OPHEAP *h, HEAPBLK *blk);
void fn_1_C718(OPHEAP *h, void *base0, s32 size);
void *fn_1_C790(OPHEAP *h, u32 n);
HEAPBLK *fn_1_C7F8(OPHEAP *h, s32 size);
void fn_1_C850(M708LOOK *look, f32 pitch, f32 yaw);
void fn_1_C914(M708LOOK *look, f32 pitch);
void fn_1_CB6C(M708LOOK *look, f32 roll);
void fn_1_CBD8(M708LOOK *look);
void fn_1_CC34(M708LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_CCDC(M708LOOK *look, Mtx m);
void fn_1_CD30(M708LOOK *look, Vec *v);
void fn_1_CD98(M708LOOK *look, Vec *d);
void fn_1_CDEC(void *p);
void fn_1_CE80(M708LOOK *look, Vec *pos);
void fn_1_CEEC(M708LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_CFA4(M708LOOK *e, u16 bit);
void fn_1_CFE4(M708LOOK *e, u16 bit);
void fn_1_D024(M708LOOK *look);
f32 fn_1_D05C(M708LOOK *look, void *b, M708VEC *list);
M708SOLVE *fn_1_D128(M708SOLVE *s, s16 del);
M708INTVEC *fn_1_D1F4(M708INTVEC *thisP, s16 del);
M708INTVEC *fn_1_D288(M708INTVEC *thisP, s16 del);
f32 fn_1_D314(M708LOOK *look, void *b, void *target);
void *fn_1_D450(M708INTVEC *self, s16 del);
M708INTVEC *fn_1_D4E4(M708INTVEC *thisP, s16 del);
void fn_1_D570(M708SOLVE *s, M708LOOK *look, void *b, M708VEC *arr);
s32 fn_1_D600(M708SOLVE *s, M708LOOK *look, M708VEC *arr);
void fn_1_D7C8(M708SOLVE *s, M708VPORT *vp);
void fn_1_D968(M708SOLVE *s);
void fn_1_DC40(M708SOLVE *s);
void fn_1_DD14(M708SOLVE *s, void *b);
void fn_1_E024(M708SOLVE *s, M708LOOK *look);
void Vport_Default(M708VPORT *v);
void fn_1_E180(M708VPORT *v, u16 bit);
void fn_1_E1F8(M708VPORT *v, u16 bit);
void *fn_1_E250(M708VEC *v, s16 del);
void *fn_1_E2B0(M708VEC *v, s16 del);
void fn_1_E308(M708VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_E8FC(M708VEC *v, u32 n);
void fn_1_EB20(M708VEC *v);
M708VEC *fn_1_EB7C(M708VEC *v, s16 del);
void fn_1_EC20(M708LOOK *look, M708POSE *pose);
void fn_1_ECC0(M708LOOK *look, M708POSE *pose);
void fn_1_ED24(M708LOOK *out, M708POSE *a, M708POSE *b, f32 t);
void fn_1_EE34(M708LOOK *out, M708LOOK *a, M708LOOK *b, f32 t);
M708SPHNODE *fn_1_EFA4(M708SPHNODE *n, s32 v);
M708SPHNODE *fn_1_F01C(M708SPHNODE *n, M708SPHNODE *o);
M708SPHNODE *fn_1_F060(M708SPHNODE *n, M708SPHNODE *p, s32 v);
M708SPHNODE *fn_1_F0F4(M708SPHNODE *n, Vec *p, s32 v);
void fn_1_F190(M708SPHNODE *n, M708SPHNODE *o);
void fn_1_F1F8(M708SPHNODE *n, M708SPHNODE *o);
void fn_1_F21C(M708SPHNODE *n, M708SPHNODE *o);
void *fn_1_F238(void *thisP, s16 del);
void fn_1_F28C(M708INTVEC *vec, s32 id);
void fn_1_F34C(M708INTVEC *vec, s32 id);
void fn_1_F40C(M708SPHNODE *n);
void fn_1_F42C(M708SPHNODE *p);
void fn_1_F468(M708SPHNODE *n, s32 v);
void fn_1_F478(M708SPHNODE *n);
void fn_1_F48C(M708SPHNODE *n);
void fn_1_F4A0(M708SPHNODE *n);
void fn_1_F4B4(M708SPHNODE *n);
M708CAMMOTION *fn_1_F4C8(M708CAMMOTION *thisP, s32 dataNum, u16 bit);
M708CAMMOTION *fn_1_F560(M708CAMMOTION *thisP, s16 del);
void fn_1_F5F0(M708CAMMOTION *thisP, u16 bit);
void fn_1_F67C(M708CAMMOTION *thisP, u16 bit);
void fn_1_F6D8(M708CAMMOTION *thisP);
s32 fn_1_F72C(M708CAMMOTION *thisP);
f32 fn_1_F760(M708CAMMOTION *thisP);
void fn_1_F7D8(M708CAMMOTION *thisP);
M708MODELREC *fn_1_F848(M708MODELREC *thisP, s16 del);
M708CHAR *fn_1_F8A0(M708CHAR *c, s32 id, s32 arg);
void *fn_1_F92C(M708VEC *v, s16 del);
void *fn_1_F98C(M708VEC *v, s16 del);
M708CHAR *fn_1_F9E4(M708CHAR *c);
M708CHAR *fn_1_FA3C(M708CHAR *c, s16 del);
void fn_1_FB50(M708CHAR *c, s16 del, s32 id);
void fn_1_FB94(M708CHAR *c, u32 key);
void fn_1_FC24(M708CHAR *c, u32 *keys, s32 n);
void fn_1_FCDC(M708CHAR *c, u32 key, u32 attr);
void fn_1_FDAC(M708CHAR *c, s32 anim, f32 a, f32 b, s32 flags);
void fn_1_FE9C(M708CHAR *c, u32 key, u16 attr);
void fn_1_FED8(M708CHAR *c, f32 time);
f32 fn_1_FF14(M708CHAR *c);
f32 fn_1_FF80(M708CHAR *c);
u8 fn_1_FFB4(M708CHAR *c);
s32 fn_1_FFF8(M708CHAR *c);
void fn_1_10034(M708CHAR *c, u32 key);
void fn_1_10088(M708CHAR *c);
void fn_1_100D0(M708CHAR *c);
u32 fn_1_10118(M708MOTENT *e, u32 key);
s16 fn_1_1012C(M708CHAR *c, u32 key);
void fn_1_102C0(M708MOTENT *it, M708MOTENT *last, M708KILLFN *f);
void fn_1_10338(M708VEC *v, M708MOTENT *pos, u32 n, M708MOTENT *val);
M708VEC *fn_1_10970(M708VEC *v, s16 del);
void fn_1_109FC(M708VEC *v);
void fn_1_10A58(void);
void fn_1_10A5C(void);
void *fn_1_10A60(void *p);
void fn_1_10AC4(void *obj, s32 a, s32 b);
void fn_1_10AC8(M708LOOK *dst, M708LOOK *src);
void *fn_1_10B28(M708EVHUB *p);
void *fn_1_10BE0(void *p, s16 del);
void *fn_1_10C48(void *p, s16 del);
void *fn_1_10CA8(void *p, s16 del);
EVMAP *fn_1_10D00(EVMAP *m, s16 del);
u8 *fn_1_10D84(u8 *p, s16 del);
void fn_1_10E50(EVMAP *m, s32 key, M708FUNCTOR *f);
EVPAIR *fn_1_10FFC(EVPAIR *p, s16 del);
EVPAIR *fn_1_11090(EVPAIR *p, s16 del);
void fn_1_11124(EVMAP *m, M708FUNCTOR *f);
void *fn_1_111B4(void *self);
void *fn_1_11288(void *self, s16 del);
void EngineUpdateA(void);
void fn_1_1145C(M708EVHUB *hub, M708EVMSG *msg);
s32 fn_1_11624(M708FUNCTOR *f, void *arg);
void fn_1_11664(M708EVMSG *msg, f32 delay);
void fn_1_118E0(void *p);
void *fn_1_118FC(void *p, s16 del);
void fn_1_119E8(void *f, s32 key);
void fn_1_11A3C(s32 a, s32 b, s32 *c, f32 delay);
void SeqLog(s32 a, s32 b, f32 delay);
EVMAP *fn_1_11FB8(EVMAP *m, s16 del);
FNSET *fn_1_12034(FNSET *s, s16 del);
u8 fn_1_120B0(FNSET *s, M708FUNCTOR **key);
void fn_1_1214C(EVNODE **volatile out, EVMAP *m, s32 *key);
void fn_1_12258(void *itp);
void fn_1_12310(EVMAP *m, EVNODE *n);
void *fn_1_12AD8(void *p);
void *fn_1_12AE0(void *p);
void *fn_1_12AE4(void *p);
void *fn_1_12AEC(void *p);
EVINS *fn_1_12AF0(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_12C44(SPRCACHE *m, u8 *a, u8 *b);
void fn_1_12C84(FNSET *m, FNNODE *n);
FNINS *fn_1_130E4(FNINS *out, FNSET *s, M708FUNCTOR **key);
FNSET *fn_1_13220(FNSET *dst, FNSET *src);
void fn_1_13324(FNSET *s, u8 *a, u8 *b);
void fn_1_13364(FNNODE **volatile out, FNSET *s, M708FUNCTOR **key);
EVNODE *fn_1_1344C(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_1358C(FNSET *s, FNNODE *parent, u8 left, u8 upd, M708FUNCTOR **key);
FNNODE *fn_1_136D8(FNSET *dst, FNNODE *src);
void fn_1_13DC8(u32 *p, u8 red);
void fn_1_13DF4(FNNODE *n, u8 red);
u8 fn_1_13E20(FNNODE *n);
void fn_1_13E50(u32 *p, u32 v);
void fn_1_13E64(FNSET *s, FNNODE **it);
void fn_1_13FA0(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_14D80(EVPAIR *out, s32 key, FNSET *set);
FNSET *fn_1_14DD8(FNSET *m, s16 del);
void *fn_1_14E5C(void *thisP, s16 del);
void *fn_1_14EB8(void **thisP, s16 del);
f32 fn_1_14F10(f32 x);
void fn_1_14F28(void *p);
void fn_1_14F2C(void *p);
void *fn_1_14F30(void *p);
void fn_1_14F34(void *p);
void fn_1_14F38(void *p);
void fn_1_14F3C(void *alloc, void *p, s32 n);
void fn_1_14F64(void *alloc, void *p);
void fn_1_14F68(void *alloc, void *p, s32 n);
void fn_1_14F90(void *alloc, void *elem);
void fn_1_14FBC(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_15010(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1505C(FNSET *dst, FNSET *src);
void fn_1_15098(void *alloc, s32 *dst, s32 *src);
void *fn_1_150CC(void *alloc, u32 n, void *hint);
M708VEC *fn_1_15130(M708VEC *v, s16 del);
void fn_1_151BC(M708VEC *vp);
void fn_1_15218(struct M708PQ_s *q, M708QENT *first, M708QENT *last, u8 *a);
void fn_1_15398(M708VEC *v, M708QENT *volatile pos, u32 n, M708QENT *val);
void fn_1_15A9C(M708VEC *qv);
void fn_1_15B20(M708VEC *qv, M708QENT *ent);
void *fn_1_15BB4(struct M708PQ_s *v, u8 *cmp, struct M708PQ_s *src);
void fn_1_15C98(M708QENT *first, M708QENT *last, u8 *cmp);
void fn_1_15DC0(M708QENT *first, M708QENT *last, u8 *cmp);
void fn_1_15EE4(M708QENT *first, M708QENT *last, u8 *cmp);
void fn_1_1606C(M708QENT *first, s32 len, s32 hole, M708QENT *val, u8 *cmp);
void *fn_1_16158(s32 size, void *p);
void fn_1_16160(char *msg);
void *fn_1_1619C(M708OBJ *thisP, s32 type);
void *fn_1_16220(LNODE *n, s16 del);
void *fn_1_16278(void *obj, s16 del);
M708REG *fn_1_162E4(M708REG *obj);
REGMAP *fn_1_16370(REGMAP *m, s16 del);
void *fn_1_163F4(M708REG *thisP, s16 del);
void fn_1_16620(M708REG *reg, M708OBJ *obj);
void fn_1_16708(void *obj);
void fn_1_1673C(M708REG *reg, REGPAIR *pair);
void EngineUpdateB(void);
void fn_1_16A58(s32 key, void (*fn)(void));
void fn_1_16B60(s32 key, void (*fn)(void));
LNODE *fn_1_16C68(s32 key);
s32 fn_1_16CF4(s32 key);
void fn_1_16DE8(s32 key, M708INTVEC *out);
REGMAP *fn_1_16F18(REGMAP *m, s16 del);
REGMAP *fn_1_16F94(REGMAP *m, s16 del);
REGMAP *fn_1_17018(REGMAP *m, s16 del);
void fn_1_17094(REGNODE **volatile out, REGMAP *m, s32 *key);
REGPAIR *fn_1_171A0(REGMAP *m, s32 *key);
u8 fn_1_172C8(REGMAP *m, s32 *key);
void fn_1_1740C(REGNODE **volatile out, REGMAP *m, s32 *key);
void fn_1_17518(REGMAP *m, REGNODE *n);
void *fn_1_17978(void *p);
void *fn_1_17980(void *p);
REGINS *fn_1_17984(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_17AD8(REGMAP *m, u8 *cmp, u8 *cmp2);
void fn_1_17B18(REGMAP *m, REGNODE *n);
void *fn_1_17F78(void *p);
void *fn_1_17F80(void *p);
REGINS *fn_1_17F84(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_180D8(REGMAP *m, u8 *a, u8 *b);
REGNODE *fn_1_18118(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
REGNODE *fn_1_18280(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
void fn_1_183E8(REGMAP *m, REGNODE **it);
void *fn_1_18524(void *obj, s16 del);
void fn_1_18580(LNODE *list, void (*fn)(void *obj));
void *fn_1_18670(LNODE *n, s16 del);
void fn_1_186C8(void *p);
void fn_1_186CC(void *p);
void fn_1_186D0(void *p);
void fn_1_186D4(void *p);
void fn_1_186D8(void *alloc, void *p, s32 n);
void fn_1_18700(void *alloc, void *p);
void fn_1_18704(void *alloc, void *p, s32 n);
void fn_1_1872C(void *alloc, void *p);
void fn_1_18730(LNODE *n);
void *fn_1_1873C(LNODE *n, s16 del);
void fn_1_187A0(LNODE *n);
void fn_1_187C4(LNODE *n, LNODE *pos);
void fn_1_187F4(LNODE *n, LNODE *pos);
void fn_1_18824(LNODE *thisP, LNODE *other);
void fn_1_188AC(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_18964(LSNCMP cmp, LSN *head);
LSN *fn_1_1900C(LSN *a);
LSN *fn_1_19060(LSNCMP cmp, LSN *a, LSN *b);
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
void fn_1_19AA4(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
GAMESHELL *GameShell_Release(GAMESHELL *thisP, s16 del);
void GameShell_InitTimes(void);
void fn_1_19C44(void);
void fn_1_19C48(M708MODELREC *thisP);
M708MODELREC *fn_1_19CC4(M708MODELREC *thisP, void *data);
M708MODELREC *fn_1_19D60(M708MODELREC *thisP, s32 dataNum);
void fn_1_19DA4(M708MODELREC *thisP, s32 dataNum);
void *fn_1_19E44(M708MODELREC *thisP, void *fn);
s32 fn_1_19EE0(s32 n);
M708MODELREC *fn_1_19F4C(M708MODELREC *thisP, s32 charNo, s32 kind);
M708MODELREC *fn_1_1A060(M708MODELREC *thisP, M708MODELREC *volatile src);
M708MODELREC *fn_1_1A110(M708MODELREC *thisP, M708MODELREC *src);
s16 fn_1_1A1C4(M708MODELREC *thisP, s16 id);
void fn_1_1A20C(M708MODELREC *thisP, s32 attr);
void fn_1_1A244(M708MODELREC *thisP, s32 attr);
u32 fn_1_1A27C(M708MODELREC *thisP);
void fn_1_1A2B0(M708MODELREC *thisP, f32 *src);
void fn_1_1A32C(M708MODELREC *thisP, Vec *v);
Vec *fn_1_1A374(M708MODELREC *thisP, Vec *v);
void fn_1_1A3BC(M708MODELREC *thisP, Vec *v);
Vec *fn_1_1A404(M708MODELREC *thisP, Vec *v);
void fn_1_1A44C(M708MODELREC *thisP, f32 y);
f32 fn_1_1A49C(M708MODELREC *thisP);
void fn_1_1A4D8(M708MODELREC *thisP, Vec *v);
void fn_1_1A520(M708MODELREC *thisP, f32 s);
void fn_1_1A568(M708MODELREC *thisP, f32 lvl);
void fn_1_1A5A0(M708MODELREC *thisP, s16 layer);
void fn_1_1A5D8(M708MODELREC *thisP, u16 bit);
u8 fn_1_1A610(M708MODELREC *thisP, u16 bit);
void fn_1_1A65C(M708MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
s32 fn_1_1A6C4(M708MODELREC *thisP, u8 dynamicF);
void fn_1_1A708(M708MODELREC *thisP, Vec *v);
void fn_1_1A74C(M708MODELREC *thisP, void *p);
Mtx *fn_1_1A76C(M708MODELREC *thisP);
void fn_1_1A78C(M708MODELREC *thisP, Mtx src);
void fn_1_1A7F4(M708MODELREC *thisP, char *objName, Mtx mtx);
M708NODE *fn_1_1A838(M708MODELREC *thisP, const char *name);
void fn_1_1A884(M708MODELREC *thisP, M708VEC *out);
void fn_1_1A930(M708MODELREC *thisP, M708VEC *out, char *name);
M708INTVEC *fn_1_1A9C8(M708INTVEC *thisP, s16 del);
M708INTVEC *fn_1_1AA5C(M708INTVEC *thisP, s16 del);
void fn_1_1AAE8(M708MODELREC *thisP, M708VEC *out, M708VEC *names);
void fn_1_1AC64(M708CHAR *c);
void fn_1_1AC94(M708MODELREC *thisP, char *objName);
void fn_1_1ACF8(M708MODELREC *thisP, char *objName);
void fn_1_1AD5C(M708MODELREC *thisP);
void ModelRec_ShadowMapSet(M708MODELREC *self);
void fn_1_1ADBC(M708MODELREC *thisP, char *objName);
void fn_1_1ADF4(M708MODELREC *thisP);
void fn_1_1AE24(M708MODELREC *thisP, char *objName);
void fn_1_1AE88(M708MODELREC *thisP, char *objName);
void fn_1_1AEE8(M708MODELREC *thisP, char *objName);
void fn_1_1AF48(M708MODELREC *thisP, char *objName);
void fn_1_1AFDC(M708MODELREC *thisP, char *objName);
Vec *fn_1_1B070(M708MODELREC *thisP, char *objName, Vec *out);
void fn_1_1B0C0(M708MODELREC *thisP, f32 time);
void fn_1_1B0F8(M708MODELREC *thisP, f32 time);
void fn_1_1B130(M708MODELREC *thisP, f32 time);
void fn_1_1B168(M708MODELREC *thisP, f32 start, f32 end);
f32 fn_1_1B1E0(M708MODELREC *thisP);
f32 fn_1_1B264(M708MODELREC *thisP);
f32 fn_1_1B298(M708MODELREC *thisP);
f32 fn_1_1B2CC(M708MODELREC *thisP);
f32 fn_1_1B300(M708MODELREC *thisP);
f32 fn_1_1B334(M708MODELREC *thisP);
void fn_1_1B368(M708MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_1B470(M708MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_1B510(M708MODELREC *thisP);
s32 ModelRec_ShapeDone(M708MODELREC *thisP);
u8 fn_1_1B6A0(M708MODELREC *thisP);
void fn_1_1B6E4(M708MODELREC *thisP);
void fn_1_1B714(M708MODELREC *thisP);
void fn_1_1B744(M708MODELREC *thisP, char *objName, u32 attr);
void fn_1_1B784(M708MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_1B7C4(M708MODELREC *thisP);
void fn_1_1B7F4(M708MODELREC *thisP, char *objName, s16 dst);
void fn_1_1B848(void);
void fn_1_1B85C(void);
M708MODEL2 *fn_1_1B870(M708MODEL2 *, s32);
void *fn_1_1B8DC(M708VEC *v, s16 del);
void *fn_1_1B93C(M708VEC *v, s16 del);
M708MODEL2 *fn_1_1B994(M708MODEL2 *m, M708MODELREC *volatile src);
void *fn_1_1BA00(M708MODELVEC *self, s16 del);
void fn_1_1BA8C(M708MOTMODEL *c, u32 key);
void fn_1_1BB28(M708MODEL2 *, const u32 *, s32);
void fn_1_1BBEC(M708MOTMODEL *c, u32 key, s32 attr);
void fn_1_1BCE0(M708MOTMODEL *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_1BDF4(M708MOTMODEL *c, u32 key);
void fn_1_1BE6C(M708MOTMODEL *c, u32 key, u32 attr);
void fn_1_1BF3C(M708CHAR *c, u32 key, u16 attr);
s32 fn_1_1BF78(M708MOTMODEL *volatile c);
u32 fn_1_1BFBC(M708MOTENT *e, u32 key);
s16 fn_1_1BFD0(M708MOTMODEL *c, u32 key);
void fn_1_1C14C(M708VEC *v, M708MOTENT *pos, u32 n, M708MOTENT *val);
M708VEC *fn_1_1C784(M708VEC *v, s16 del);
void fn_1_1C810(M708VEC *v);
void fn_1_1C86C(M708MT *r, u32 seed);
void fn_1_1C8E0(M708MT *r, u32 *key, u32 len);
u32 fn_1_1CAA4(M708MT *r);
u32 fn_1_1CC30(M708MT *r);
f32 fn_1_1CDC8(M708MT *r);
f32 fn_1_1CF8C(M708MT *r);
f32 fn_1_1D150(M708MT *r);
f64 fn_1_1D324(M708MT *r);
f32 fn_1_1D69C(M708MT *r);
void *fn_1_1D86C(void *p, s32 slot, s32 arg);
void *fn_1_1D8D4(void *p, s16 del);
void fn_1_1D92C(M708CHROBJ *o, s32 slot);
s32 fn_1_1D934(void *p);
s32 fn_1_1D99C(void *p);
s16 fn_1_1D9B8(void *p);
s32 fn_1_1D9D4(void *p);
s32 fn_1_1DA00(void *p);
void fn_1_1DA1C(M708CHROBJ *self, s32 type, s32 time);
s32 fn_1_1DAEC(void);
M708INTVEC *fn_1_1DCA4(M708INTVEC *thisP, s16 del);
M708INTVEC *fn_1_1DD38(M708INTVEC *thisP, s16 del);
u32 fn_1_1DDC4(void *);
u32 fn_1_1DE74(void *);
s32 fn_1_1DF24(void *p);
f32 fn_1_1DFD4(void *p);
f32 fn_1_1E09C(void *p);
f32 fn_1_1E164(void *p);
f32 fn_1_1E22C(void *p);
f32 fn_1_1E2F4(void *p);
f32 fn_1_1E3BC(void *p);
s32 fn_1_1E484(void *p);
s32 fn_1_1E530(void *p);
s32 fn_1_1E5DC(void *p);
s32 fn_1_1E688(M708CHROBJ *p);
s32 fn_1_1E734(M708CHROBJ *p);
f32 fn_1_1E7E0(M708CHROBJ *o);
void fn_1_1E830(u8 v);
M708INTVEC *fn_1_1E840(M708INTVEC *thisP, s16 del);
void fn_1_1E8C4(M708S16VEC *v, u32 n, u16 *valp);
void fn_1_1E9C0(M708S16VEC *v, u16 *pos, u32 n, u16 *volatile val);
void RandSeed(u32 seed);
s32 RandNext(void);
s32 RandMod(s32 n);
f32 fn_1_1EE24(void);
f32 fn_1_1EE4C(f32 scale);
f32 fn_1_1EE84(f32 a, f32 b);
void fn_1_1EED4(void);
Vec *fn_1_1F944(const Vec *dir, Vec *up);
f32 fn_1_1F9E0(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov);
void fn_1_1FA84(s32 camBit, const Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg);
void *Shadow_ctor(M708SHADOW *s, s32 camBit, Vec *dir, f32 fovDeg);
void *Shadow_dtor(M708SHADOW *s, s16 del);
void fn_1_1FF9C(M708SHADOW *s);
void fn_1_1FFB0(M708SHADOW *s);
void fn_1_1FFC4(M708SHADOW *s, u8 lowRes);
void fn_1_20020(M708SHADOW *s, u8 *rgba);
void fn_1_200B0(M708SHADOW *s, u8 r, u8 g, u8 b, u8 a);
void fn_1_20144(M708SHADOW *s, f32 tpLvl);
void fn_1_20180(M708SHADOW *s, Vec *dir);
void fn_1_201B4(M708SHADOW *s, M708INTVEC *src, u16 volatile mask);
void Shadow_AddCaster(M708SHADOW *s, s32 val, u16 mask);
void fn_1_20404(M708SHADOW *s, s32 val, u16 mask);
void fn_1_204BC(M708SHADOW *s, M708INTVEC *src, u16 mask);
void fn_1_20568(M708SHADOW *s, s32 val, u16 mask);
void fn_1_2062C(M708SHADOW *s, M708INTVEC *src, u16 volatile mask);
void fn_1_207CC(M708SHADOW *s);
void fn_1_20BA8(void);
void fn_1_20BAC(M708INTVEC *self);
void fn_1_20BDC(M708INTVEC *self);
void fn_1_20C0C(M708INTVEC *v, s32 *volatile pos, M708IT *first, M708IT *last, u8 *tag);
void fn_1_21104(M708INTVEC *v, s32 *volatile pos, M708IT *first, M708IT *last, u8 *tag);
M708INTVEC *fn_1_215FC(M708INTVEC *v, M708INTVEC *src);
void fn_1_21678(M708INTVEC *v, s32 *volatile first, s32 *volatile last, u8 *tag);
M708SBOX *fn_1_21814(M708SBOX *, s32, s32);
M708SBOX *fn_1_218D0(M708SBOX *, s32, s32, s32);
M708SBOX *fn_1_21984(M708SBOX *, s32, s32, u8 *volatile, s32);
void fn_1_21A68(M708SBOX *);
M708SBOX *fn_1_21B00(M708SBOX *, s16);
f32 fn_1_21B64(M708SBOX *);
f32 fn_1_21B6C(M708SBOX *);
f32 fn_1_21C38(M708SBOX *);
s32 fn_1_21C90(M708SBOX *);
void fn_1_21D00(M708SBOX *, f32, f32);
void fn_1_21F54(M708SBOX *, s32, s32, s32, s32);
void fn_1_21FBC(M708SBOX *, s32);
void fn_1_21FF8(M708SBOX *, s32);
void fn_1_22038(M708SBOX *, s32);
void fn_1_22078(M708SBOX *, s32);
void fn_1_220B8(M708SBOX *, s32);
void fn_1_220F8(M708SBOX *, f32);
M708SBROW *fn_1_2216C(M708SBROW *, s32, s32 *volatile);
void *fn_1_22224(M708PAIRVEC *, s16);
void *fn_1_22284(M708PAIRVEC *, s16);
M708SBROW *fn_1_222DC(M708SBROW *, s32, s32, s32 *);
M708SBROW *fn_1_2239C(M708SBROW *, s32, s32 volatile, u8 *volatile, s32 *volatile);
void fn_1_22464(M708SBROW *, s32, s32 *);
M708SPRPAIR *fn_1_22594(M708SPRPAIR *, s16);
M708SBROW *fn_1_225F8(M708SBROW *, s16);
s32 ScoreRow_Count(M708SBROW *row);
s32 fn_1_226A4(M708SBROW *, s32);
s32 fn_1_227D0(M708SBROW *row);
s32 fn_1_22900(M708SBROW *);
void fn_1_22A30(M708SBROW *, f32, f32);
s32 ScoreRow_Done(M708SBROW *row);
s32 fn_1_22BDC(M708SBROW *);
void fn_1_22BF0(void);
void fn_1_22C28(void);
void fn_1_22C60(M708SBROW *);
void fn_1_22D4C(M708PAIRVEC *, M708SPRPAIR *, u32, M708SPRPAIR *);
void fn_1_2368C(M708PAIRVEC *, u32);
void fn_1_238D8(M708PAIRVEC *);
M708PAIRVEC *fn_1_23958(M708PAIRVEC *, s16);
void fn_1_23A1C(void);
void ThreadBaseNop(void);
OSPriority fn_1_23ACC(void);
THREADOBJ *fn_1_23AF0(THREADOBJ *obj, s32 volatile stackSize);
void *fn_1_23B6C(THREADOBJ *obj, s16 del);
u8 ThreadIsTerminated(THREADOBJ *obj);
s32 ThreadResume(THREADOBJ *obj, s32 arg);
s32 ThreadYield(THREADOBJ *obj, s32 arg);
void *ThreadEntry(THREADOBJ *volatile arg);
struct M708Ovl_s *fn_1_23D58(struct M708Ovl_s *);
struct M708Ovl_s *fn_1_23E04(struct M708Ovl_s *, s16);
void fn_1_23EA4(struct M708Ovl_s *);
void fn_1_23FBC(void);
M708SPRQ *fn_1_24168(M708SPRQ *, s32, s32);
M708SPRQ *fn_1_2421C(M708SPRQ *, GXColor *, f32, f32, s32);
M708SPRQ *fn_1_24330(M708SPRQ *, M708SPRQ *);
void fn_1_24428(M708SPRQ *);
void *fn_1_24544(M708SPRQ *, s16);
f32 fn_1_24678(M708SPRQ *);
f32 fn_1_24688(M708SPRQ *);
f32 fn_1_24698(M708SPRQ *);
s32 fn_1_246A0(M708SPRQ *);
void fn_1_246A8(M708SPRQ *, s32, u8);
void fn_1_247B8(M708SPRQ *, s32);
void fn_1_247C0(M708SPRQ *, f32, f32, f32, f32);
void fn_1_247D4(M708SPRQ *, GXColor *);
void fn_1_247F8(M708SPRQ *, u8, u8, u8, u8);
void fn_1_2480C(M708SPRQ *, f32, f32);
void fn_1_24818(M708SPRQ *, f32, f32);
void fn_1_24824(M708SPRQ *, f32);
void fn_1_24830(M708SPRQ *, f32, f32);
void fn_1_2483C(M708SPRQ *, f32, f32);
void fn_1_248F4(f32, f32);
f32 fn_1_249A8(void);
void fn_1_249B8(M708SPRQ *);
s32 fn_1_249E4(M708SPRQ *, M708SPRQ *);
void fn_1_24A04(void);
void fn_1_24B34(M708SPRQ *);
void *fn_1_24F18(void *, s16);
void fn_1_24F74(M708SPRQVEC *);
M708SPRQ **fn_1_25178(M708SPRQ **first, M708SPRQ **last, M708SPRQ **out, M708SPRQ **val);
M708SPRQ **fn_1_251AC(M708SPRQ **, M708SPRQ **, M708SPRQ **);
void fn_1_251F0(M708SPRQ **first, M708SPRQ **last, M708SPRCMP cmp);
void fn_1_255D0(M708SPRQ **a, M708SPRQ **b, M708SPRQ **c, M708SPRCMP cmp);
void fn_1_256F0(M708SPRQ **first, M708SPRQ **last, M708SPRCMP cmp);
void fn_1_257AC(void);
M708SPRQVEC *fn_1_258A4(M708SPRQVEC *, s16);
M708SPRQVEC *fn_1_25938(M708SPRQVEC *, s16);
M708SPRQ **fn_1_259C4(M708SPRQVEC *v, M708SPRQ **first, M708SPRQ **last);
M708OSTHREAD *fn_1_25A6C(M708OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
M708OSTHREAD *fn_1_25AF4(M708OSTHREAD *, void *(*)(void *), void *, u32 *, u32, s32, u16);
void fn_1_25B70(M708OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
M708OSTHREAD *fn_1_25C34(M708OSTHREAD *os, s16 del);
s32 fn_1_25D4C(M708OSTHREAD *os);
s32 fn_1_25DEC(u32 *stack, s32 mode);
void fn_1_25E60(u32 *stack, s32 words);
M708TIMER *fn_1_25EAC(M708TIMER *t, s32 volatile kind);
void fn_1_26050(M708TIMER *t, s32 volatile xIdx, s32 volatile yIdx);
extern f32 lbl_1_rodata_A58[3][3];
extern f32 lbl_1_rodata_A7C[3][2];
extern char lbl_1_data_1553[];
extern void OSInitSemaphore(void *sem, s32 count);
void *fn_1_25F44(MGTIMER **thisP, s16 del);
void MgTimerWrap_ParamSet(M708TIMER *, s32, s32, s32);
s32 fn_1_25FE0(M708TIMER *);
void fn_1_26010(M708TIMER *, f32, f32);
void fn_1_26100(M708TIMER *, f32 *, f32 *);
void MgTimerWrap_ModeOnSet(M708TIMER *, s32);
void fn_1_261C4(M708TIMER *);
void MgTimerWrap_Stop(M708TIMER *);
void fn_1_26220(M708TIMER *);
void fn_1_26250(M708TIMER *);
u8 MgTimerWrap_DoneCheck(M708TIMER *);
void fn_1_262CC(M708TIMER *, s32);
void fn_1_26318(M708TIMER *, u8, u8, u8);

/* Job r1p1 declarations */
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);
extern OPHEAP *lbl_1_bss_B0;
extern s32 lbl_1_bss_0;
extern s32 lbl_1_bss_8;
extern Vec lbl_1_data_0;
extern Vec lbl_1_data_C;
extern f32 lbl_1_rodata_40;
extern f32 lbl_1_rodata_44;
extern f32 lbl_1_rodata_48;
extern f32 lbl_1_rodata_4C;
extern s32 lbl_1_rodata_190;
extern s32 lbl_1_rodata_3A0;
extern char lbl_1_data_4E8[];
extern char lbl_1_data_4F4[];
extern char lbl_1_data_4FC[];

#pragma dont_inline off
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 FnLessR(u8 *self, M708FUNCTOR **a, M708FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

/* Sprite cache (std::map<s32, ANIMDATA *>) helpers. */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}
#pragma dont_inline reset

typedef struct M708PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M708QENT *data;
    /* 0xC */ u8 cmp;
} M708PQ;
struct M708Tween_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 frame;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 a;
    /* 0x10 */ f32 b;
};
struct M708CamObj_s {
    /* 0x00 */ M708LOOK look; /* camera look, copied to/from Hu3D camera 0xF */
    /* 0x24 */ u8 sub24[8];
    /* 0x2C */ void *vtbl2C;
    /* 0x30 */ u8 pad30[4];
    /* 0x34 */ void *hubVtbl;
    /* 0x38 */ void *vtbl;
    /* 0x3C */ M708CAMMOTION motion;
    /* 0x58 */ M708POSE poseA;
    /* 0x74 */ M708POSE poseB;
    /* 0x90 */ M708TWEEN tween;
    /* 0xA4 */ u8 flagA4;
    /* 0xA5 */ u8 padA5[3];
    /* 0xA8 */ u8 subA8[4];
};
/* Model handle with a motion cache vector (same as the head of M708MOTMODEL). */
struct M708Model2_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ M708VEC motions; /* M708MOTENT[] */
};
/* Object that owns a model plus two sequence slots (vtbl data_328). */
struct M708PropObj_s {
    /* 0x00 */ M708OBJ base; /* vtbl at +8 is replaced by data_328 */
    /* 0x10 */ M708MODEL2 mdl;
    /* 0x20 */ s32 chr;
    /* 0x24 */ s16 s24;
    /* 0x26 */ s16 s26;
    /* 0x28 */ s32 s28;
    /* 0x2C */ s32 s2C;
    /* 0x30 */ s32 s30;
    /* 0x34 */ s32 s34;
};
/* Clock object (vtbl data_F4): two models, wall clock tick at creation, three hand scale pointers. */
struct M708Clock_s {
    /* 0x00 */ M708OBJ base;
    /* 0x10 */ void *hubVtbl;
    /* 0x14 */ M708MODELREC mdlA;
    /* 0x16 */ M708MODELREC mdlB;
    /* 0x18 */ s64 time;
    /* 0x20 */ f32 *hand0;
    /* 0x24 */ f32 *hand1;
    /* 0x28 */ f32 *hand2;
};
extern const u32 lbl_1_rodata_10[4];
extern const u32 lbl_1_rodata_20[4];
extern const u32 lbl_1_rodata_268[2];
extern char lbl_1_data_D0[];
extern char lbl_1_data_D8[];
extern char lbl_1_data_E0[];
extern u8 lbl_1_data_F4[];
extern u8 lbl_1_data_328[];
extern f32 lbl_1_rodata_A4;
extern f32 lbl_1_rodata_A8;
extern f32 lbl_1_rodata_AC;
extern f32 lbl_1_rodata_B0;
extern f32 lbl_1_rodata_B4;
extern M708CAMOBJ *lbl_1_bss_C;
extern void *lbl_1_bss_24;
/* Score box wrapper (vtbl data_1450): box id plus the pixel layout of its four text anchors. */
struct M708SBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 gid;
    /* 0x08 */ s32 visible;
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 ax;
    /* 0x18 */ s32 bx;
    /* 0x1C */ s32 ay;
    /* 0x20 */ s32 by;
    /* 0x24 */ f32 posX;
    /* 0x28 */ f32 posY;
};
extern s16 MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo);
extern f32 lbl_1_rodata_878;
extern u8 lbl_1_data_1450[];
extern char lbl_1_data_4B0[];
extern char lbl_1_data_4CB[];
/* Fade / sprite draw record (0x50 B), queued in bss_AE0 and drawn by fn_1_23FBC. */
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
    /* 0x28 */ f32 f28;
    /* 0x2C */ f32 f2C;
    /* 0x30 */ f32 sx;
    /* 0x34 */ f32 sy;
    /* 0x38 */ GXColor color;
    /* 0x3C */ M708TWEEN tween;
};
/* Overlay singleton (bss_AEC, vtbl data_1500): sprite group drawing the queued records. */
typedef struct M708Ovl_s {
    /* 0x00 */ M708OBJ base;
    /* 0x10 */ s16 grp;
} M708OVL;
extern M708TWEEN lbl_1_bss_AC0;
extern M708SPRQVEC lbl_1_bss_AE0;
/* Two sprite records stored side by side (0xA0 B), the element of the score row's vector. */
struct M708SprPair_s {
    /* 0x00 */ M708SPRQ a;
    /* 0x50 */ M708SPRQ b;
};
struct M708PairVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M708SPRPAIR *data;
};
/* Score row object (engine type 0x3EC, vtbl data_1460): score box wrapper plus a vector of sprite pairs. */
struct M708SbRow_s {
    /* 0x00 */ M708OBJ base;
    /* 0x10 */ M708SBOX box;
    /* 0x3C */ M708PAIRVEC pairs;
    /* 0x48 */ s32 n;
    /* 0x4C */ s32 f4C;
};
extern u8 lbl_1_data_1460[];
extern f64 lbl_1_rodata_8A0;
extern f32 lbl_1_rodata_8A8;
extern f32 lbl_1_rodata_8AC;
extern f32 lbl_1_rodata_890;
extern f32 lbl_1_rodata_894;
/* Player object (0x54 B, spawned per slot by fn_1_2600 into bss_7C): char wrapper, engine object, props, score row, input hook. */
struct M708PlObj_s {
    /* 0x00 */ M708CHROBJ chr;
    /* 0x18 */ M708OBJ node;
    /* 0x28 */ void *vtbl;
    /* 0x2C */ M708PTMF state; /* state delegate (member function pointer) */
    /* 0x38 */ u8 f38 : 1;
    u8 f38b : 7;
    u8 pad39[3];
    /* 0x3C */ s32 f3C;
    /* 0x40 */ M708PROPOBJ *prop;
    /* 0x44 */ M708MOTMODEL *model;
    /* 0x48 */ M708SBROW *row;
    /* 0x4C */ M708HOOK *hook;
    /* 0x50 */ u8 f50 : 1;
    u8 f50b : 7;
};
/* Controller object (0x14 B, vtbl data_250): hub vtable pointer then an engine object of type 1. */
struct M708CtlObj_s {
    /* 0x00 */ void *hubVtbl;
    /* 0x04 */ M708OBJ obj;
};
/* Message sent to the controller object: only the type is read. */
struct M708CtlMsg_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 type;
};
extern M708INTVEC lbl_1_bss_7C;
extern s32 lbl_1_bss_88;
extern s32 lbl_1_bss_8C;
extern s8 lbl_1_bss_90;
extern u8 lbl_1_data_178[];
extern u8 lbl_1_data_250[];
extern u8 lbl_1_data_230[];
extern u32 lbl_1_rodata_218[3];
extern Vec lbl_1_rodata_224;
extern f64 lbl_1_rodata_230;
extern f64 lbl_1_rodata_238;
extern f32 lbl_1_rodata_240;
extern f32 lbl_1_rodata_244;
extern f32 lbl_1_rodata_248;
extern f32 lbl_1_rodata_2F0;
extern f32 lbl_1_rodata_2F4;
extern f32 lbl_1_rodata_2F8;
extern f32 lbl_1_rodata_2FC;
/* Shuffled-sprite object (0x34 B, engine type 5, vtbl data_304): a sprite record, a backdrop record and a shuffled index list. */
struct M708ShufObj_s {
    /* 0x00 */ M708OBJ base;
    /* 0x10 */ void *hubVtbl;
    /* 0x14 */ M708SPRQ *recA;
    /* 0x18 */ M708SPRQ *recB;
    /* 0x1C */ M708INTVEC order; /* shuffled 0..bmpNum-1 */
    /* 0x28 */ s32 s28;
    /* 0x2C */ s32 s2C;
    /* 0x30 */ s32 s30;
};
extern s32 lbl_1_rodata_270[4];
extern GXColor lbl_1_rodata_290;
extern f32 lbl_1_rodata_294;
extern f32 lbl_1_rodata_298;
extern f32 lbl_1_rodata_29C;
extern f32 lbl_1_rodata_2A0;
extern f32 lbl_1_rodata_2B4;
extern f32 lbl_1_rodata_2B8;
extern f32 lbl_1_rodata_2A4;
extern f32 lbl_1_rodata_2A8;
extern f32 lbl_1_rodata_2AC;
extern f32 lbl_1_rodata_2B0;
extern u8 lbl_1_data_304[];
extern char lbl_1_data_2E8[];
extern char lbl_1_data_2F5[];
extern char lbl_1_data_36F[];
extern char lbl_1_data_355[];
extern char lbl_1_data_14B3[];
extern char lbl_1_data_1499[];
extern char lbl_1_data_147C[];
extern char lbl_1_data_1154[];
extern char *lbl_1_data_E44[];
extern M708OVL *lbl_1_bss_AEC;
extern s32 lbl_1_bss_AF0;
extern s8 lbl_1_bss_AF4;
extern f32 lbl_1_rodata_948;
extern f32 lbl_1_rodata_950;
extern GXColor lbl_1_rodata_94C;
extern GXVtxDescList lbl_1_rodata_960[];
extern GXVtxAttrFmtList lbl_1_rodata_978[];
extern M708DELEGATE lbl_1_data_14F4;
extern M708DELEGATE lbl_1_data_14E8;
extern GXColor lbl_1_rodata_9A8;
extern f64 lbl_1_rodata_9B0;
extern f64 lbl_1_rodata_9B8;
extern u8 lbl_1_bss_AD4;
extern u8 lbl_1_data_1500[];
extern char lbl_1_data_2C7[];
extern char lbl_1_data_2AD[];
extern u8 lbl_1_data_18[];
extern u8 lbl_1_data_5B8[];
extern u8 lbl_1_data_1200[];

#pragma dont_inline off
#define QENT_COPY(d, s)     (d)->msg.key = (s)->msg.key;     (d)->msg.b = (s)->msg.b;     (d)->msg.c = (s)->msg.c;     (d)->time = (s)->time;
#define QENT_TMP(t, s) (t).msg = (s)->msg; (t).time = (s)->time;
static M708QENT *M708_QEntDtor(M708QENT *x)
{
    return x;
}
static u8 QEntGt(M708QENT *a, M708QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
#pragma dont_inline reset

struct M708Pair28_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ M708MODELREC rec;
    /* 0x12 */ u8 pad12[0x24 - 0x12];
    /* 0x24 */ s32 *data;
    /* 0x28 */ s32 cur;
    /* 0x2C */ s32 prev; /* also the target index (fn_1_5B60) */
    /* 0x30 */ s32 speed;
};
/* Model handle at +0 with a cache of created joint motions (as m777's M777MODEL2). */
struct M708MotModel_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ M708VEC motions; /* M708MOTENT[] */
    /* 0x10 */ s32 chr; /* character index (sound base) */
    /* 0x14 */ u8 flag14 : 1;
    u8 flag14b : 1;
    u8 f14c : 6;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ s32 timer;
};
typedef struct M708Bind_s {
    /* 0x0 */ u8 (*fn)(M708MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M708BIND;
/* Pad-driven selector object (vtable data_64): +4 is a char state, see M708ACT. */
struct M708Act_s {
    /* 0x00 */ u8 pad0[0x2C];
    /* 0x2C */ M708PTMF state; /* the player's state delegate */
    /* 0x38 */ u8 done : 1;
    u8 f1 : 7;
    /* 0x39 */ u8 pad39[7];
    /* 0x40 */ M708PROPOBJ *seq;
    /* 0x44 */ M708MOTMODEL *mdl;
};
struct M708Repeat_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M708ACT *act;
    /* 0x8 */ s32 lastDir;
    /* 0xC */ s32 cnt;
};

#pragma dont_inline off
static s32 M708_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

static s32 M708_ChrPad(void *p)
{
    return (u8)M708_ChrIsCom(p) ? -1 : GwPlayerConf[CHROBJ->slot].padNo;
}
#pragma dont_inline reset

extern f32 lbl_1_rodata_4F4;
extern f32 lbl_1_rodata_500;
extern M708EVMSG lbl_1_rodata_5DC;
extern M708EVMSG lbl_1_rodata_5D0;
extern f32 lbl_1_rodata_5C0;
extern char lbl_1_data_11B8[];

extern M708POSE lbl_1_rodata_50[3];

extern M708SHUFOBJ *lbl_1_bss_18;
extern s32 lbl_1_bss_9C;
extern M708PTMF lbl_1_data_1DC;
extern u8 lbl_1_data_50[];
extern u8 lbl_1_data_90[];
extern u8 lbl_1_data_118[];
extern u8 lbl_1_data_124[];
extern u8 lbl_1_data_154[];
extern u8 lbl_1_data_160[];
extern u8 lbl_1_data_16C[];
extern u8 lbl_1_data_130[];
extern u8 lbl_1_data_13C[];
extern u8 lbl_1_data_148[];
extern u8 lbl_1_data_1A0[];
extern u8 lbl_1_data_1AC[];
extern u8 lbl_1_data_1B8[];
extern u8 lbl_1_data_1C4[];
extern u8 lbl_1_data_1D0[];
extern u8 lbl_1_data_1E8[];
extern char lbl_1_data_298[];
extern char lbl_1_data_2AD[];
extern s32 lbl_1_bss_60;
extern s32 lbl_1_bss_64;
extern s32 lbl_1_bss_68;
extern s32 lbl_1_bss_6C;
extern u8 lbl_1_bss_70[12];
extern s32 lbl_1_bss_98;
extern void **lbl_1_bss_B8;
extern u8 lbl_1_data_224[];
extern Vec lbl_1_rodata_24C;
extern f64 lbl_1_rodata_258;
extern u8 lbl_1_data_1F4[];
extern u8 lbl_1_data_200[];
extern u8 lbl_1_data_20C[];
extern u8 lbl_1_data_218[];
extern u8 lbl_1_data_1398;
extern f32 lbl_1_rodata_898;
extern f32 lbl_1_rodata_888;
extern f32 lbl_1_rodata_8B8;
extern f32 lbl_1_rodata_89C;
extern u8 lbl_1_data_13EC[];
extern char lbl_1_data_12D7[];
extern char lbl_1_data_12BD[];
extern u8 lbl_1_data_129C;
extern u8 lbl_1_data_129D;
extern u8 lbl_1_data_129E;
extern u8 lbl_1_data_129F;
extern f32 lbl_1_rodata_438;
extern f32 lbl_1_rodata_43C;
extern f32 lbl_1_rodata_440;
extern u8 lbl_1_data_64[];
extern u8 lbl_1_data_78[];
extern f32 lbl_1_rodata_718;
extern f64 lbl_1_rodata_30;
extern f64 lbl_1_rodata_100;
typedef struct M708SelEnt_s {
    /* 0x0 */ f32 a;
    /* 0x4 */ f32 b;
    /* 0x8 */ s32 c;
} M708SELENT;
struct M708Sel_s {
    /* 0x00 */ void **vtbl;
    /* 0x04 */ M708ACT *act;
    /* 0x08 */ s32 idx;
    /* 0x0C */ s32 cnt;
    /* 0x10 */ s32 base;
};
extern M708SELENT lbl_1_rodata_108[];
extern f32 lbl_1_rodata_138;
extern f32 lbl_1_rodata_13C;
extern u32 lbl_1_rodata_758[2];
extern u32 lbl_1_rodata_790[4];
extern u16 lbl_1_data_139A;
extern char lbl_1_data_139C[];
extern char lbl_1_data_117C[];
extern char lbl_1_data_1199[];
extern char lbl_1_data_1360[];
extern char lbl_1_data_137D[];
extern char lbl_1_data_13B1[];
extern char lbl_1_data_13CB[];
extern s32 lbl_1_bss_20;
extern void *lbl_1_bss_28;

#pragma dont_inline off
static M708MOTENT *M708_MotDtor(M708MOTENT *x)
{
    return x;
}

/* MATCH HACK */
#define M708_DESTROY(p) ((void)(p), (void)(p))
#pragma dont_inline reset

typedef struct M708BoundCall_s {
    /* 0x0 */ s32 (*fn)(M708FUNCTOR *, void *);
    /* 0x4 */ void *arg;
} M708BOUNDCALL;
extern int printf(const char *fmt, ...);

extern char lbl_1_data_1243[];
extern u8 lbl_1_data_1210;
extern u8 lbl_1_data_1211;
extern u8 lbl_1_data_1212;
extern u8 lbl_1_data_1213;

#endif

#pragma dont_inline off
static M708SPRQ **SprqBegin(M708SPRQVEC *v)
{
    M708SPRQ ***p = &v->data;

    return *p;
}

static M708SPRQ **SprqEnd(M708SPRQVEC *v)
{
    M708SPRQ ***p = &v->data;

    return *p + v->count;
}
#pragma dont_inline reset
