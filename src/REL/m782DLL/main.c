#define M782DLL_IMPL
#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/hu3d.h"
#include "game/misc.h"
#include "game/pad.h"
#include "math.h"
#define STD_DELETE fn_1_F210
#define STD_NEW fn_1_F110
#include "REL/std_views.h"

/* m782 is a C++ port (vtables, CThread, STL vector/tree, "thread.cpp"). */

#define GAME_FLAG_NOREWARD 0x10010

typedef struct MgGame_s MGGAME;

typedef struct MgGameVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ MGGAME *(*dtor)(MGGAME *game, s16 del);
    /* 0x0C */ void (*init)(MGGAME *game, OMOBJMAN *objman);
    /* 0x10 */ void (*update)(MGGAME *game);
    /* 0x14 */ void (*end)(MGGAME *game);
} MGGAMEVTBL;

/* Game base class. The derived class keeps the minigame state; this holds the list of players
 * that took part (slot index, -1 = empty), the result code and the frame countdown. */
struct MgGame_s {
    /* 0x00 */ MGGAMEVTBL *vtbl;
    /* 0x04 */ s32 players[8];
    /* 0x24 */ s32 result; /* argument of omOvlReturnEx */
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 timer;
};

/* Game vtable (0x18) followed by 0x50 bytes of unlabelled text in the original object. */
typedef struct M782GameVtblData_s {
    MGGAMEVTBL vtbl;
    u8 text[0x50];
} M782GAMEVTBLDATA;

static M782GAMEVTBLDATA lbl_1_data_1348;
extern OMOBJMAN *MgActorObjectSetup(void);
extern void fn_1_223C4(void);
extern void fn_1_F210(void *ptr);
extern s32 fn_1_22598(void *thread, s16 arg);
static s32 lbl_1_bss_8C;
static u8 lbl_1_bss_94;
static u8 lbl_1_bss_95;
static MGGAME *lbl_1_bss_30;


/* Thread wrapper object that owns an MgTimer (+0x0 holds the MGTIMER pointer). */
typedef struct M782Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M782TIMER;

/* The minigame: game base class, then a CThread (script coroutine) at +0x30. */
typedef struct M782Game_s {
    /* 0x000 */ MGGAME base;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ u8 timerStarted; /* 270 s of play have passed, the final countdown is running */
    /* 0x369 */ u8 won; /* somebody finished (state 3) */
    /* 0x36C */ M782TIMER *timer;
    /* 0x370 */ void *unk370;
} M782GAME;

static void *lbl_1_bss_0;
static f32 lbl_1_bss_1C;
static s8 lbl_1_bss_20;
extern void fn_1_14078(s32 a, s32 b, f32 c);
typedef struct M782Wheel_s M782WHEEL;
extern u8 fn_1_71A0(M782WHEEL *w);
extern void fn_1_22B80(M782TIMER *t, s32 maxTime, s32 endTime, s32 recordTime);
extern void fn_1_22D28(M782TIMER *t, s32 offType);
extern u8 fn_1_22E74(M782TIMER *t);
extern void fn_1_22DDC(M782TIMER *t);
extern void fn_1_1CA18(void);
extern void fn_1_1C67C(void);
extern void fn_1_1C6DC(void);
extern u8 fn_1_1C73C(void);
extern void fn_1_1C7B8(void);
extern void fn_1_1CA70(void);

extern u8 fn_1_2070(M782GAME *game);

/* ---- Slice 0x0-0x1E80: controller classes, COM AI, world class, derived game ---- */

/* Every call in this slice is a real call in the original. */
#pragma dont_inline on

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M782Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M782PTMF;

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M782Bound_s {
    /* 0x0 */ M782PTMF mfn;
    /* 0xC */ void *obj;
} M782BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). Vtable data_90 (data_A0 is its base). */
typedef struct M782Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M782BOUND bound;
} M782FUNCTOR;

/* Event broadcaster (8 bytes): vtable data_1288, pointer to a tree of functors (key -> functor). */
typedef struct M782Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M782BCAST;

/* std::vector<T*> layout used throughout the module. */
typedef struct M782Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M782VEC;

/* Controller base class (vtbl data_80): the buttons it produced this frame and the owner object. */
typedef struct M782CtlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *ctl, s16 del);
    /* 0x0C */ void (*poll)(void *ctl, u8 *out);
} M782CTLVTBL;

typedef struct M782Ctl_s {
    /* 0x00 */ M782CTLVTBL *vtbl;
    /* 0x04 */ u8 btn[2]; /* [0] A-like, [1] B-like button for the current frame */
    /* 0x08 */ s32 unk8;
    /* 0x0C */ void *owner; /* player object: +0x10 pad ref, +0x34 slot id */
} M782CTL;

/* COM controller (vtbl data_60): a small AI state machine, state is a ptmf (this->*state)(out). */
typedef struct M782Com_s {
    /* 0x00 */ M782CTL base;
    /* 0x10 */ s32 level; /* difficulty 0..3 */
    /* 0x14 */ s32 team; /* picks out[0] or out[1] */
    /* 0x18 */ s32 wantIdx; /* index into want[] */
    /* 0x1C */ s32 target; /* slot (0..4) the AI is waiting for */
    /* 0x20 */ s32 delay; /* frames until the next press */
    /* 0x24 */ s32 presses; /* presses left */
    /* 0x28 */ M782PTMF state;
    /* 0x34 */ s32 slots[5];
    /* 0x48 */ s32 want[3];
    /* 0x54 */ M782BCAST startEvt;
    /* 0x5C */ M782BCAST pickEvt;
} M782COM;

/* Event passed to the broadcaster handlers: +8 points at the id of the player that acted. */
typedef struct M782Event_s {
    /* 0x0 */ s32 type;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ s32 *id;
} M782EVENT;

/* World class (bss_8 points at it, it sits at +0x34 inside a 0x60 byte holder). */
typedef struct M782World_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ void *objs[4];
    /* 0x14 */ M782VEC anims; /* ANIMDATA*, killed in the dtor */
    /* 0x20 */ M782VEC things; /* objects with a virtual dtor at fn_1_1D1B4 */
} M782WORLD;

static M782PTMF lbl_1_data_0;
static M782PTMF lbl_1_data_C;
static M782PTMF lbl_1_data_18;
static M782PTMF lbl_1_data_24;
static M782PTMF lbl_1_data_30;
static M782PTMF lbl_1_data_3C;
static M782PTMF lbl_1_data_48;
static M782PTMF lbl_1_data_54;
static M782CTLVTBL lbl_1_data_60;
static M782CTLVTBL lbl_1_data_70;
static M782CTLVTBL lbl_1_data_80;
static void * lbl_1_data_90[4];
static void * lbl_1_data_A0[4];
static void * lbl_1_data_B0[4];
static void *lbl_1_data_C0[12];
static M782WORLD *lbl_1_bss_8;

/* ---- Slice 0x21B0-0x4FB4: scene helpers, stage vectors, camera rig, spot and slot objects ---- */

/* Model wrapper: a single s16 model id (ctor fn_1_1CD50, dtor fn_1_1D1B4). */
typedef struct M782Model_s {
    /* 0x0 */ s16 id;
} M782MODEL;

/* Scene object base class (ctor fn_1_1918C, dtor fn_1_19268): vtbl at +8. */
typedef struct M782Stage_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 pad[4];
    /* 0x10 */ M782VEC vecA; /* unk0 = capacity */
    /* 0x1C */ M782VEC vecB;
} M782STAGE;

typedef struct M782CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M782CAMENT;

/* Camera rig (0x154 bytes, vtbl data_174, bss_2C): 4 cameras that ease toward their goal values. */
typedef struct M782Cam_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 pad0C[4];
    /* 0x010 */ M782CAMENT ent[4];
    /* 0x100 */ u8 obj100[0x28];
    /* 0x128 */ s32 w;
    /* 0x12C */ s32 h;
    /* 0x130 */ u8 pad130[8];
    /* 0x138 */ f32 wait;
    /* 0x13C */ s16 mot;
    /* 0x140 */ M782PTMF cb;
    /* 0x14C */ M782BCAST bc;
} M782CAM;

/* Panel (0x2C bytes, virtual dtor in slot 2). */
typedef struct M782PanelVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *p, s16 del);
} M782PANELVTBL;

typedef struct M782Panel_s {
    /* 0x0 */ M782PANELVTBL *vtbl;
} M782PANEL;

/* Spot (0x68 bytes, vtbl data_2EC): a lamp that swings its model and walks to a goal. */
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
    /* 0x54 */ M782PTMF cb;
    /* 0x60 */ M782BCAST bc;
} M782SPOT;

/* Slot (0x54 bytes, vtbl data_2DC): one scoreboard entry; 4 of them are created by fn_1_16E8. */
typedef struct M782Slot_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ M782MODEL model;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ s32 idx;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8 unk20;
    /* 0x24 */ M782MODEL *model2;
    /* 0x28 */ M782SPOT *spotA;
    /* 0x2C */ M782SPOT *spotB;
    /* 0x30 */ M782PANEL *panel;
    /* 0x34 */ s16 grp;
    /* 0x38 */ M782PTMF cb;
    /* 0x44 */ M782BCAST bcA;
    /* 0x4C */ M782BCAST bcB;
} M782SLOT;

/* ---- Slice 0x4FB4-0x7B00: slot handlers, the wheel (reel) object, vector at(), functor templates ---- */

/* One reel of the wheel object (0x38 bytes): a model that spins and stops on a goal angle. */
typedef struct M782Reel_s {
    /* 0x00 */ M782MODEL *model;
    /* 0x04 */ Vec pos;
    /* 0x10 */ f32 rot; /* angle in degrees */
    /* 0x14 */ f32 spd; /* degrees per frame */
    /* 0x18 */ f32 goal; /* angle to stop on */
    /* 0x1C */ s32 state; /* 0 idle, 1 spinning up, 2 slowing to goal */
    /* 0x20 */ s32 sym[5]; /* symbol on each of the 5 faces */
    /* 0x34 */ s32 wait; /* frames until it may be started again */
} M782REEL;

/* Wheel object (0x308 bytes, vtbl data_2CC, bss_0): 4 pairs of reels (A spins up, B spins down), per-slot wanted symbols,
 * scores and the state ptmf. */
struct M782Wheel_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 pad0C[8];
    /* 0x014 */ void *hsf; /* data 0xA00013, the reel textures */
    /* 0x018 */ u8 locked; /* set when somebody reached 3 and the round is over */
    /* 0x01C */ s32 cnt; /* start countdown */
    /* 0x020 */ s32 sfxA[4]; /* spin sound handles */
    /* 0x030 */ s32 sfxB[4];
    /* 0x040 */ M782MODEL *modelA;
    /* 0x044 */ M782MODEL *modelB;
    /* 0x048 */ M782REEL reelA[4];
    /* 0x128 */ M782REEL reelB[4];
    /* 0x208 */ s32 want[4][3]; /* symbols each slot still has to hit, -1 once hit */
    /* 0x238 */ s32 want2[4][3]; /* shuffled copy (what the COM aims at) */
    /* 0x268 */ s32 score[4];
    /* 0x278 */ u8 active[4]; /* reel pair is armed for a stop check */
    /* 0x27C */ s32 permA[5];
    /* 0x290 */ s32 permB[5];
    /* 0x2A4 */ s16 animA[4][5];
    /* 0x2CC */ s16 animB[4][5];
    /* 0x2F4 */ M782PTMF state;
    /* 0x300 */ M782BCAST bc;
};

/* One of the 8 objects in stage->vecA (players). */
typedef struct M782Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void **vtbl; /* data_3E0: dtor (8114), update (826C) */
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 chr; /* char object (ctor fn_1_1F8F0, dtor fn_1_1F958) */
    /* 0x14 */ M782MODEL model; /* its model id */
    /* 0x16 */ u8 pad16[0x12];
    /* 0x28 */ s32 slot; /* GwPlayerConf slot */
    /* 0x2C */ s32 modelId; /* copy of model.id (Hu3D model) */
    /* 0x30 */ s32 motion; /* char motion data id */
    /* 0x34 */ s32 team; /* idx / 2 */
    /* 0x38 */ s32 idx; /* position in the board object list */
    /* 0x3C */ s32 anim; /* current animation id, -1 = none */
    /* 0x40 */ Vec pos;
    /* 0x4C */ f32 rot;
    /* 0x50 */ u8 win;
    /* 0x51 */ u8 isCom;
    /* 0x54 */ s32 timer;
    /* 0x58 */ M782CTL *ctl;
    /* 0x5C */ M782BCAST bcA;
    /* 0x64 */ M782BCAST bcB;
    /* 0x6C */ M782PTMF state;
} M782PLAYER;

static M782PTMF lbl_1_data_260;
static M782PTMF lbl_1_data_26C;
static M782PTMF lbl_1_data_278;
static M782PTMF lbl_1_data_284;
static M782PTMF lbl_1_data_290;
static M782PTMF lbl_1_data_29C;
static M782PTMF lbl_1_data_2A8;
static M782PTMF lbl_1_data_2B4;
static M782PTMF lbl_1_data_2C0;
static void * lbl_1_data_2CC[4];
static char * lbl_1_data_1C8[5];
static char lbl_1_data_2FC[32];
static void * lbl_1_data_31C[4];
static void * lbl_1_data_32C[4];
static void * lbl_1_data_33C[5];
static const s32 lbl_1_rodata_290[4];

extern f32 fn_1_1E1D0(M782MODEL *m);
extern M782MODEL *fn_1_1D100(M782MODEL *m, M782MODEL *src);
extern void fn_1_1D43C(M782MODEL *m, f32 rot);
extern void fn_1_1D234(M782MODEL *m, u32 v);
extern s32 fn_1_EFF8(M782PTMF *a, M782PTMF *b);
extern void fn_1_88CC(M782PLAYER *p);
extern void fn_1_13DB4(s32 a, s32 b, s32 *c, f32 d);
extern void *fn_1_7874(M782VEC *v, u32 idx);
M782REEL *M782_Reel(M782WHEEL *w, s32 idx, s32 isB);
void fn_1_5E24(M782WHEEL *w, M782REEL *r, s32 idx);
void fn_1_6338(M782WHEEL *w, M782REEL *r, s32 idx, s32 isB);
void fn_1_6524(M782WHEEL *w, s32 idx);
M782CTL *fn_1_7A30(struct M782Player_s *p, s32 team, s32 unused, s32 slot);

static void * lbl_1_data_F0[4];
static void * lbl_1_data_174[4];
static void * lbl_1_data_184[5];
static void * lbl_1_data_2EC[4];
static void * lbl_1_data_2DC[4];
static char lbl_1_data_100[29];
static char lbl_1_data_11D[27];
static M782PTMF lbl_1_data_138;
static M782PTMF lbl_1_data_144;
static M782PTMF lbl_1_data_150;
static M782PTMF lbl_1_data_15C;
static M782PTMF lbl_1_data_168;
static M782PTMF lbl_1_data_1DC;
static M782PTMF lbl_1_data_1E8;
static M782PTMF lbl_1_data_1F4;
static M782PTMF lbl_1_data_200;
static M782PTMF lbl_1_data_20C;
static M782PTMF lbl_1_data_218;
static M782PTMF lbl_1_data_224;
static M782PTMF lbl_1_data_230;
static M782PTMF lbl_1_data_23C;
static M782PTMF lbl_1_data_248;
static M782PTMF lbl_1_data_254;
static const u16 lbl_1_rodata_F8[4];
static const u16 lbl_1_rodata_148[4];
static const s32 lbl_1_rodata_150[4];
static const s32 lbl_1_rodata_160[4][2];
static const s32 lbl_1_rodata_180[7];
static const Vec lbl_1_rodata_19C;
static const Vec lbl_1_rodata_1D8;
static const s32 lbl_1_rodata_1E4[8];
static const s32 lbl_1_rodata_210[10];
extern u8 __files[];
extern s32 fprintf(void *f, const char *fmt, ...);
extern void fn_800F6464(void);

static s32 lbl_1_bss_10;
static s32 lbl_1_bss_14;
static s32 lbl_1_bss_18;
static M782STAGE *lbl_1_bss_24;
static M782CAM *lbl_1_bss_2C;
static s32 lbl_1_bss_38;
static s32 lbl_1_bss_3C;
static s32 lbl_1_bss_40;
static f32 lbl_1_bss_48;
static s8 lbl_1_bss_4C;

extern void *fn_1_1918C(void *obj, s32 arg);
extern void *fn_1_19268(void *obj, s16 del);
extern void fn_1_19DD8(s32 kind, M782VEC *out);
extern void *fn_1_12DD8(void *p);
extern void fn_1_FBB8(void *p);
extern void fn_1_FD70(M782CAMENT *ent, u16 bit);
extern void fn_1_D3F4(s32 a);
extern void fn_1_D2B8(s32 a);
extern void fn_1_D588(s32 a);
extern void fn_1_D630(s32 w, s32 h);
extern M782MODEL *fn_1_1CD50(M782MODEL *m, s32 dataNum);
extern void fn_1_1D31C(M782MODEL *m, Vec *pos);
extern void fn_1_1D3AC(M782MODEL *m, Vec *rot);
extern void fn_1_1D5C8(M782MODEL *m, u16 v);
extern void fn_1_1D590(M782MODEL *m, s16 v);
extern void fn_1_1DD7C(M782MODEL *m);
extern void fn_1_1E0B0(M782MODEL *m, f32 v);
extern void fn_1_7580(M782BCAST *b, M782BOUND *bound, s32 key);
extern void fn_1_7630(M782BCAST *b, M782BOUND *bound, s32 key);
extern void fn_1_76E0(M782BCAST *b, M782BOUND *bound, s32 key);
extern void *fn_1_219C8(void *p, s32 w, s32 h);
extern void fn_1_21EB4(void *p, f32 x, f32 y);
extern void fn_1_2226C(void *p, s32 idx);
extern void fn_1_222AC(void *p, f32 v);
extern f32 fn_1_21D18(void *p);
extern f32 fn_1_21D20(void *p);
extern M782WORLD *fn_1_155C(M782WORLD *w, s16 del);
extern void fn_1_1C288(MGGAME *game, s32 objMax, s32 prio);
extern void fn_1_2B6C(M782VEC *v, void **pos, u32 n, void **val);
extern void fn_1_2A34(M782STAGE *s);
extern void fn_1_2AD0(M782STAGE *s);
extern void fn_1_274C(M782STAGE *s);
extern void fn_1_2934(M782STAGE *s);
extern void fn_1_39A8(M782BCAST *b, M782BOUND *bound, s32 key);
extern void fn_1_4118(M782SPOT *s);
extern void fn_1_4634(M782SPOT *s);
extern s32 fn_1_232C(s32 sec);
extern f64 fn_1_2318(f64 sec);

/* Same as M782_ADD but binds to an arbitrary object. */
#define M782_ADDO(evt, tbl, key, objp, fnadd) \
    { \
        M782PTMF a_ = tbl; \
        M782PTMF b_ = a_; \
        M782PTMF c_ = b_; \
        M782PTMF *pc_ = &c_; \
        M782BOUND d_; \
        M782PTMF *pd_; \
        M782BOUND *q1_; \
        M782BOUND *q2_; \
        d_.mfn = c_; \
        pd_ = &d_.mfn; \
        d_.obj = objp; \
        q1_ = &d_; \
        q2_ = &d_; \
        fnadd(evt, q2_, key); \
    }

/* Function-scope variant of M782_ADDO: the locals are declared once per call site by M782_ADDV_DECL(n). */
#define M782_ADDV_DECL(n)     M782PTMF a##n;     M782PTMF b##n;     M782PTMF c##n;     register M782PTMF *pc##n;     M782BOUND d##n;     register M782PTMF *pd##n;     register M782BOUND *q1##n;     register M782BOUND *q2##n;
#define M782_ADDW_DECL(n)     M782PTMF a##n;     M782PTMF b##n;     M782PTMF c##n;     M782PTMF *pc##n;     M782BOUND d##n;     register M782PTMF *pd##n;     M782BOUND *q1##n;     M782BOUND *volatile q2##n;
#define M782_ADDV(n, evt, tbl, key, objp, fnadd)     a##n = tbl;     b##n = a##n;     c##n = b##n;     pc##n = &c##n;     d##n.mfn = c##n; (void)pc##n; (void)pd##n; (void)q1##n;     pd##n = &d##n.mfn; (void)pd##n;     d##n.obj = objp;     q1##n = &d##n;     q2##n = &d##n;     fnadd(evt, q2##n, key);
#define M782_ADDW(n, evt, tbl, key, objp, fnadd)     a##n = tbl;     b##n = a##n;     c##n = b##n;     pc##n = &c##n;     d##n.mfn = c##n; (void)pd##n;     pd##n = &d##n.mfn; (void)pd##n;     d##n.obj = objp;     q1##n = &d##n;     q2##n = &d##n;     fnadd(evt, q2##n, key);

M782CAM *fn_1_3060(M782CAM *c);
M782STAGE *fn_1_2344(M782STAGE *s);
M782SLOT *fn_1_46D8(M782SLOT *s, s32 dataNum, s32 idx);

extern void fn_1_F210(void *ptr);
extern void *fn_1_F110(u32 size);
extern s32 fn_1_1F9B8(void *padRef);
extern u32 fn_1_1FEF8(void *padRef);
extern f32 fn_1_20ED0(f32 scale);
extern s32 fn_1_20E24(void);
extern void fn_1_20DF4(u32 seed);
extern M782BCAST *fn_1_184BC(M782BCAST *b, s32 arg);
extern M782BCAST *fn_1_18550(M782BCAST *b, s16 del);
extern void fn_1_18690(M782BCAST *b, M782FUNCTOR *f, s32 key);
extern s32 fn_1_71E8(M782WHEEL *g, s32 id, s32 team);
extern s32 fn_1_72E8(M782WHEEL *g, s32 id, s32 team);
extern void fn_1_7230(M782WHEEL *g, s32 id, s32 team, s32 *slots);
extern void fn_1_72A4(M782WHEEL *g, s32 id, s32 *want);
extern void fn_1_1D6B4(M782MODEL *p, u8 arg);
extern M782PLAYER *fn_1_7B00(M782PLAYER *p, s32 i, s32 arg);
extern void fn_1_8F00(s32 *out);
extern void fn_1_1D1FC(M782MODEL *p, u32 arg);
extern s16 fn_1_1D1B4(M782MODEL *p, s16 id);
extern void fn_1_13C58(void *p);
void * fn_1_13C74(void *p, s16 del);

extern void fn_1_13D60(void *p, s32 arg);
extern void *fn_1_1352C(void *p);
extern void *fn_1_13600(void *p, s16 del);
extern void fn_1_13704(void);
extern void *fn_1_192D4(void *p);
extern void *fn_1_193E4(void *rp, s16 del);
extern void fn_1_19898(void);
extern void fn_1_223EC(void *thread, u32 stackSize);
extern void *fn_1_22468(void *thread, s32 arg);
extern s32 fn_1_22514(void *thread, s32 arg);
extern void *fn_1_22A94(void *p, s32 arg);
extern MGTIMER **fn_1_22B2C(void *p, s32 del);
extern void fn_1_9F44(u16 mask, s32 b, s32 c, f32 d);
extern M782WHEEL *fn_1_5400(M782WHEEL *p);
MGGAME *fn_1_1C0FC(MGGAME *game);
extern MGGAME *fn_1_1C180(MGGAME *game, s16 del);

/* Calling a ptmf goes through __ptmf_scall. It uses a private register convention. */
extern s32 fn_1_EFC8(M782PTMF *m);
extern void __ptmf_scall(void);
#pragma cplusplus on
struct M782Cls;
typedef void (M782Cls::*M782PMF)(void); /* real member pointer view of M782PTMF: C++ calls go through __ptmf_scall */
#pragma cplusplus reset

/* Controller base ctor. */
M782CTL *fn_1_0(M782CTL *ctl, void *owner)
{
    ctl->vtbl = &lbl_1_data_80;
    ctl->owner = owner;
    return ctl;
}

/* Controller base dtor. */
M782CTL *fn_1_14(M782CTL *ctl, s16 del)
{
    if (ctl != 0) {
        ctl->vtbl = &lbl_1_data_80;
        if (del > 0) {
            fn_1_F210(ctl);
        }
    }
    return ctl;
}

/* C++ view of M782CTLVTBL. */
#pragma cplusplus on
class M782CtlV {
public:
    virtual ~M782CtlV() = 0;
    virtual void poll(u8 *out) = 0;
};

/* Clears the buttons and polls the controller through its vtable. */
extern "C" void fn_1_6C(M782CTL *ctl)
{
    ctl->btn[0] = 0;
    ctl->btn[1] = 0;
    ((M782CtlV *)ctl)->poll(ctl->btn);
}
#pragma cplusplus reset

/* Human controller ctor (vtbl data_70). */
M782CTL *fn_1_BC(M782CTL *ctl, void *owner)
{
    ctl->vtbl = &lbl_1_data_80;
    ctl->owner = owner;
    ctl->vtbl = &lbl_1_data_70;
    return ctl;
}

/* Human controller dtor. */
M782CTL *fn_1_DC(M782CTL *ctl, s16 del)
{
    if (ctl != 0) {
        ctl->vtbl = &lbl_1_data_70;
        if (ctl != 0) {
            ctl->vtbl = &lbl_1_data_80;
        }
        if (del > 0) {
            fn_1_F210(ctl);
        }
    }
    return ctl;
}

/* Human controller poll: reads the pad's new presses of the player. */
void fn_1_148(M782CTL *ctl, u8 *out)
{
    s32 pad = fn_1_1F9B8((u8 *)ctl->owner + 0x10);

    u32 a;
    u32 b;

    if (fn_1_1FEF8((u8 *)ctl->owner + 0x10) & 0x4000) {
        a = 1;
    } else {
        a = 0;
    }
    out[0] = a;
    if (fn_1_1FEF8((u8 *)ctl->owner + 0x10) & 0x2000) {
        b = 1;
    } else {
        b = 0;
    }
    out[1] = b;
}

void fn_1_BD4(M782COM *com);
void fn_1_D2C(M782COM *com);
void fn_1_ED0(M782COM *com);
void fn_1_1074(M782BCAST *b, M782BOUND *bound, s32 key);

/* Binds a member function of com (copied through a few temporaries) and registers it under key. */
#define M782_ADD(evt, tbl, key)                        {                                                      M782PTMF a_ = tbl;                                 M782PTMF b_ = a_;                                  M782PTMF c_ = b_;                                  M782BOUND d_;                                      d_.mfn = c_;                                       d_.obj = com;                                      fn_1_1074(evt, &d_, key);                      }

/* COM controller ctor: registers its event handlers and picks the first delay and press count. */
M782COM *fn_1_1F4(M782COM *com, void *owner, s32 level, s32 team)
{
    M782BOUND d1;
    M782PTMF c1;
    M782PTMF a1;
    register M782PTMF *pc1;
    register M782PTMF *pd1;
    register M782BOUND *q11;
    register M782BOUND *q21;
    M782BOUND d2;
    M782PTMF c2;
    M782PTMF a2;
    register M782PTMF *pc2;
    register M782PTMF *pd2;
    register M782BOUND *q12;
    register M782BOUND *q22;
    M782BOUND d3;
    M782PTMF c3;
    M782PTMF a3;
    register M782PTMF *pc3;
    register M782PTMF *pd3;
    register M782BOUND *q13;
    register M782BOUND *q23;
    M782BOUND d4;
    M782PTMF c4;
    M782PTMF a4;
    register M782PTMF *pc4;
    register M782PTMF *pd4;
    register M782BOUND *q14;
    register M782BOUND *q24;
    M782PTMF tmp;
    M782PTMF b1;
    M782PTMF b2;
    M782PTMF b3;
    M782PTMF b4;

    com->base.vtbl = &lbl_1_data_80;
    com->base.owner = owner;
    com->base.vtbl = &lbl_1_data_60;
    com->level = level;
    com->team = team;
    com->wantIdx = 0;
    fn_1_184BC(&com->startEvt, 0);
    fn_1_184BC(&com->pickEvt, 1);
    M782_ADDV(1, &com->startEvt, lbl_1_data_0, 0, com, fn_1_1074)
    M782_ADDV(2, &com->startEvt, lbl_1_data_C, 2, com, fn_1_1074)
    M782_ADDV(3, &com->startEvt, lbl_1_data_18, 3, com, fn_1_1074)
    M782_ADDV(4, &com->pickEvt, lbl_1_data_24, 2, com, fn_1_1074)
    com->delay = (s32)(60.0f * (1.0f + fn_1_20ED0(3.0f)));
    fn_1_BD4(com);
    tmp = lbl_1_data_30;
    com->state = tmp;
    return com;
}

/* COM controller dtor. */
M782COM *fn_1_53C(M782COM *com, s16 del)
{
    if (com != 0) {
        com->base.vtbl = &lbl_1_data_60;
        fn_1_18550(&com->pickEvt, -1);
        fn_1_18550(&com->startEvt, -1);
        if (com != 0) {
            com->base.vtbl = &lbl_1_data_80;
        }
        if (del > 0) {
            fn_1_F210(com);
        }
    }
    return com;
}

/* COM controller poll: runs the current state if there is one. */
void fn_1_5C0(register M782COM *com, register u8 *out)
{
    if (fn_1_EFC8(&com->state)) {
        asm {
            mr r3, com
            lwz r4, out
            addi r12, com, 0x28
            bl __ptmf_scall
            nop
        }
    }
}

/* Empty state: waits. */
void fn_1_610(void)
{
}

#pragma dont_inline off
/* Team (reel index) of the player that owns a controller. */
s32 M782_OwnerId(M782PLAYER *owner)
{
    return owner->team;
}

void *M782_Global(void)
{
    void *g = lbl_1_bss_0;

    return g;
}

/* Wheel singleton as the original has it: a base-typed instance getter wrapped by a casting one (lwz, mr, mr). */
void *M782_GlobalBase(void)
{
    return lbl_1_bss_0;
}

struct M782Wheel_s *M782_GlobalC(void)
{
    return (struct M782Wheel_s *)M782_GlobalBase();
}
#pragma dont_inline on

/* Playing state: presses a button when the cursor (slot) is where the AI wants it. */
#pragma dont_inline off
void fn_1_614(M782COM *com, u8 *out)
{
    s32 id = M782_OwnerId(com->base.owner);
    s32 team = com->team;
    u8 *p;
    void *g;
    s32 state;
    s32 pos;
    u8 found;
    s32 i;

    p = (team == 0) ? out : out + 1;
    g = M782_GlobalC();
    state = fn_1_71E8(g, id, team);
    pos = fn_1_72E8(g, id, team);
    switch (state) {
    case 1:
        if (--com->delay <= 0) {
            if (com->presses > 0) {
                if (pos != com->target) {
                    *p = 1;
                    com->presses--;
                    found = 0;
                    for (i = 0; i < 3; i++) {
                        if (com->want[i] == com->slots[pos]) {
                            found = 1;
                            break;
                        }
                    }
                    if (found) {
                        fn_1_ED0(com);
                    } else {
                        fn_1_D2C(com);
                    }
                }
            } else if (pos == com->target) {
                *p = 1;
                fn_1_D2C(com);
            }
        }
        break;
    case 0:
        if (pos != com->target) {
            if (--com->delay <= 0) {
                *p = 1;
                fn_1_D2C(com);
            }
        }
        break;
    }
}
#pragma dont_inline on

/* Start event: reads the slot layout and picks the first target. */
#pragma dont_inline off
void fn_1_7C0(M782COM *com)
{
    void *g;
    s32 id;
    s32 team;
    s32 i;
    f32 f;
    s32 ofs;

    g = M782_GlobalC();
    id = M782_OwnerId(com->base.owner);
    team = com->team;

    fn_1_7230(g, id, team, com->slots);
    fn_1_72A4(g, id, com->want);
    for (i = 0; i < 5; i++) {
        if (com->slots[i] == com->want[0]) {
            break;
        }
    }
    if (com->team == 0) {
        f = 5.0f;
    } else {
        f = 5.0f;
    }
    ofs = (s32)f;
    com->target = (i + ofs) % 5;
}
#pragma dont_inline on

/* Event handlers that switch the state ptmf. */
void fn_1_8D4(M782COM *com)
{
    M782PTMF st = lbl_1_data_3C;

    com->state = st;
}

void fn_1_918(M782COM *com)
{
    M782PTMF st = lbl_1_data_48;

    com->state = st;
}

/* Pick event: a player took slot id; drop it from the wanted list and retarget. */
#pragma dont_inline off
void fn_1_95C(M782COM *com, M782EVENT *ev)
{
    s32 id = *ev->id;
    void *g;
    s32 pos;
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    u8 empty;
    f32 f;
    s32 ofs;

    if (id == M782_OwnerId(com->base.owner)) {
        g = M782_GlobalC();
        pos = fn_1_72E8(g, id, com->team);
        if (pos == com->target) {
            com->want[com->wantIdx] = -1;
            for (i = 0; i < 3; i++) {
                if (com->want[i] != -1) {
                    com->wantIdx = i;
                    break;
                }
            }
        } else {
            for (j = 0; j < 3; j++) {
                if (com->slots[pos] == com->want[j]) {
                    com->want[j] = -1;
                }
            }
        }
        empty = 1;
        for (k = 0; k < 3; k++) {
            if (com->want[k] >= 0) {
                empty = 0;
            }
        }
        if (empty) {
            M782PTMF st = lbl_1_data_54;

            com->state = st;
            return;
        }
        com->delay = (s32)(60.0f * (1.0f + fn_1_20ED0(2.0f)));
        fn_1_BD4(com);
        for (m = 0; m < 5; m++) {
            if (com->slots[m] == com->want[com->wantIdx]) {
                break;
            }
        }
        if (com->team == 0) {
            f = 5.0f;
        } else {
            f = 5.0f;
        }
        ofs = (s32)f;
        com->target = (m + ofs) % 5;
    }
}
#pragma dont_inline on

/* Picks how many presses the AI makes, by level. */
void fn_1_BD4(M782COM *com)
{
    switch (com->level) {
    case 0:
        com->presses = (fn_1_20E24() % 3 > 0) ? 3 : 2;
        break;
    case 1:
        com->presses = fn_1_20E24() % 2 + 2;
        break;
    case 2:
        com->presses = (fn_1_20E24() % 3 > 0) ? 2 : 1;
        break;
    case 3:
        com->presses = fn_1_20E24() % 2;
        break;
    default:
        com->presses = (fn_1_20E24() % 3 > 0) ? 3 : 2;
        break;
    }
}

/* Picks the delay (frames) before the next press, by level. */
void fn_1_D2C(M782COM *com)
{
    switch (com->level) {
    case 0:
        com->delay = (s32)(60.0f * (1.0f + fn_1_20ED0(3.0f)));
        break;
    case 1:
        com->delay = (s32)(60.0f * (1.0f + fn_1_20ED0(2.0f)));
        break;
    case 2:
        com->delay = (s32)(60.0f * (1.0f + fn_1_20ED0(2.0f)));
        break;
    case 3:
        com->delay = (s32)(60.0f * (1.0f + fn_1_20ED0(2.0f)));
        break;
    default:
        com->delay = (s32)(60.0f * (1.0f + fn_1_20ED0(3.0f)));
        break;
    }
}

/* Same as fn_1_D2C with a longer base delay (2.5 s). */
void fn_1_ED0(M782COM *com)
{
    switch (com->level) {
    case 0:
        com->delay = (s32)(60.0 * (2.5 + fn_1_20ED0(3.0f)));
        break;
    case 1:
        com->delay = (s32)(60.0 * (2.5 + fn_1_20ED0(2.0f)));
        break;
    case 2:
        com->delay = (s32)(60.0 * (2.5 + fn_1_20ED0(2.0f)));
        break;
    case 3:
        com->delay = (s32)(60.0 * (2.5 + fn_1_20ED0(2.0f)));
        break;
    default:
        com->delay = (s32)(60.0 * (2.5 + fn_1_20ED0(3.0f)));
        break;
    }
}

/* Adds a functor (member function bound to an object) to a broadcaster under key. */
void fn_1_1074(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *f = fn_1_F110(sizeof(M782FUNCTOR));

    if (f != 0) {
        M782FUNCTOR *g = f;
        M782FUNCTOR *h;

        g->vtbl = lbl_1_data_A0;
        g->vtbl = lbl_1_data_90;
        g->bound.mfn = bound->mfn;
        g->bound.obj = bound->obj;
        h = g;
        f = h;
    }
    fn_1_18690(b, f, key);
}

/* Functor base dtor. */
M782FUNCTOR *fn_1_1124(M782FUNCTOR *f, s16 del)
{
    if (f != 0) {
        f->vtbl = lbl_1_data_A0;
        if (del > 0) {
            fn_1_F210(f);
        }
    }
    return f;
}

/* Functor dtor. */
M782FUNCTOR *fn_1_117C(M782FUNCTOR *f, s16 del)
{
    if (f != 0) {
        f->vtbl = lbl_1_data_90;
        if (f != 0) {
            f->vtbl = lbl_1_data_A0;
        }
        if (del > 0) {
            fn_1_F210(f);
        }
    }
    return f;
}

/* Functor call: (obj->*mfn)(arg). */
void fn_1_11E8(register M782FUNCTOR *fp0, register s32 ap)
{
    register M782FUNCTOR *fp = fp0;
    s32 arg = ap;
    register void *obj = fp->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, fp, 4
        bl __ptmf_scall
        nop
    }
}

/* World class ctor (bss_8 = this). Sits at +0x34 of the holder built by the game ctor. */
M782WORLD *fn_1_1234(M782WORLD *w)
{
    s32 i;
    s32 n;
    M782VEC *va;
    M782VEC *va2;
    M782VEC *vb;
    M782VEC *vb2;
    s32 cnt;

    lbl_1_bss_8 = w;
    fn_1_13C58(w);
    w->vtbl = lbl_1_data_B0;
    va = &w->anims;
    va2 = va;
    va2->unk0 = 0;
    va2->count = 0;
    va2->data = 0;
    vb = &w->things;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = 0;
    cnt = w->things.count;
    n = cnt;
    for (i = 0; i < n; i++) {
        void ***pd = (void ***)&w->things.data;
        void **e = *pd + i;
        void **e2 = e;

        fn_1_1D1FC(*e2, 1);
    }
    fn_1_13D60(w, 0);
    fn_1_13D60(w, 2);
    return w;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M782VEC *fn_1_131C(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    fn_1_F210(d);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_13B0(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                fn_1_F210(d);
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_143C(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    fn_1_F210(d);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_14D0(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                fn_1_F210(d);
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

void fn_1_1AFC(M782VEC *v);

/* vector begin()/end()/for_each. */
#pragma dont_inline off
void **M782Vec_Begin(M782VEC *v)
{
    void **pd = (void **)&v->data;

    return (void **)*pd;
}

void **M782Vec_End(M782VEC *v)
{
    void **pd = (void **)&v->data;

    return (void **)*pd + v->count;
}

/* for_each: calls f on every element (f is passed and returned by value, hence the copies). */
void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
#pragma dont_inline on

/* World class dtor. */
#pragma dont_inline off
M782WORLD *fn_1_155C(M782WORLD *w, s16 del)
{
    if (w != 0) {
        /* MATCH HACK */
        void (*volatile fret)(ANIMDATA *);
        void (**pf)(ANIMDATA *);
        void (*volatile f)(ANIMDATA *);
        void (*volatile fslot)(ANIMDATA *);
        ANIMDATA **volatile t1;
        ANIMDATA **volatile t2;
        ANIMDATA **it;
        ANIMDATA **end;
        ANIMDATA *a;
        void *buf;
        void *buf2;
        ANIMDATA **e0;
        ANIMDATA **e1;
        ANIMDATA **pd1;
        ANIMDATA **pd;

        w->vtbl = lbl_1_data_B0;
        fslot = HuSprAnimKill;
        pf = (void (**)(ANIMDATA *))&fslot;
        f = *pf;
        pd1 = (ANIMDATA **)&w->anims.data;
        e0 = (ANIMDATA **)((u8 *)*pd1 + w->anims.count * 4);
        e1 = e0;
        end = e1;
        pd = (ANIMDATA **)&w->anims.data;
        t1 = (ANIMDATA **)*pd;
        t2 = t1;
        it = t2;
        for (; it != end; it++) {
            a = *it;
            f(a);
        }
        fret = f;
        fn_1_1AFC(&w->things);
        if (&w->things != 0) {
            if (&w->things != 0) {
                if (&w->things != 0) {
                    void **pd2 = (void **)&w->things.data;

                    if (*pd2 != 0) {
                        void **pd3 = (void **)&w->things.data;

                        buf = *pd3;
                        fn_1_F210(buf);
                    }
                }
            }
        }
        if (&w->anims != 0) {
            if (&w->anims != 0) {
                if (&w->anims != 0) {
                    void **pd2 = (void **)&w->anims.data;

                    if (*pd2 != 0) {
                        void **pd3 = (void **)&w->anims.data;

                        buf2 = *pd3;
                        fn_1_F210(buf2);
                    }
                }
            }
        }
        fn_1_13C74((M782FUNCTOR *)w, 0);
        if (w != 0) {
            lbl_1_bss_8 = 0;
        }
        if (del > 0) {
            fn_1_F210(w);
        }
    }
    return w;
}

/* Creates the 4 camera/object slots and the multi-shadow light. */
void fn_1_16E8(M782WORLD *w)
{
    s32 tbl[4] = { 0xA00000, 0xA00001, 0xA00002, 0xA00003 };
    s32 i;

    for (i = 0; i < 4; i++) {
        void *p = fn_1_F110(0x54);

        if (p != 0) {
            p = fn_1_46D8(p, tbl[i], i);
        }
        w->objs[i] = p;
        if (i == 0) {
            fn_1_1D6B4((M782MODEL *)((u8 *)w->objs[i] + 0x10), 0);
        }
    }
    Hu3DBGColorSet(0, 0, 0);
    {
        Vec from = { 0.0f, 4500.0f, 2000.0f };
        Vec to = { 0.0f, 0.0f, 0.0f };
        Vec dir;
        Vec pos;
        Vec up;
        GXColor col = { 255, 255, 255, 255 };

        PSVECSubtract(&to, &from, &dir);
        PSVECNormalize(&dir, &dir);
        Hu3DShadowMultiCreate(30.0f, 1000.0f, 8000.0f, 0xF);
        PSVECScale(&dir, &pos, -2000.0f);
        PSVECAdd(&pos, &to, &pos);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        Hu3DShadowMultiPosSet(&pos, &up, &to, 0xF);
        Hu3DShadowMultiColSet(0, 0, 0x40, 0xF);
        Hu3DShadowMultiTPLvlSet(0.3f, 0xF);
        Hu3DShadowMultiSizeSet(0x80, 0xF);
    }
}
#pragma dont_inline on

/* Creates the 8 board-slot objects. */
void fn_1_1918(M782WORLD *w)
{
    s32 arr[8];
    s32 i;

    fn_1_8F00(arr);
    for (i = 0; i < 8; i++) {
        M782PLAYER *p = fn_1_F110(0x78);

        if (p != 0) {
            p = fn_1_7B00(p, i, arr[i]);
        }
    }
}

void fn_1_1990(M782WORLD *w)
{
}

void fn_1_1994(M782WORLD *w)
{
}

void fn_1_1998(M782WORLD *w)
{
}

void fn_1_1A14(M782WORLD *w, M782EVENT *ev);
void fn_1_1A18(M782WORLD *w, M782EVENT *ev);

/* World vfunc: dispatch by event type. */
void fn_1_199C(M782WORLD *w, M782EVENT *ev)
{
    switch (ev->type) {
    case 0:
        fn_1_1A14(w, ev);
        break;
    case 1:
        break;
    case 2:
        fn_1_1A18(w, ev);
        break;
    }
}

void fn_1_1A14(M782WORLD *w, M782EVENT *ev)
{
}

void fn_1_1A18(M782WORLD *w, M782EVENT *ev)
{
}

M782VEC *fn_1_1A1C(M782VEC *v, s16 del)
{
    if (v != 0) {
        void *const *p = &v->data;

        if (*p != 0) {
            void **q = &v->data;
            void *d = *q;

            fn_1_F210(d);
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

/* Singleton release (bss_8 = NULL). */
M782WORLD *fn_1_1AA0(M782WORLD *w, s16 del)
{
    if (w != 0) {
        lbl_1_bss_8 = 0;
        if (del > 0) {
            fn_1_F210(w);
        }
    }
    return w;
}

/* Deletes every object in the vector and empties it. */
#pragma dont_inline off
/* Model record delete. */
static void M782_ModelDelete(void *p)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_1D1B4(p, -1);
        }
        fn_1_F210(p);
    }
}

void fn_1_1AFC(M782VEC *v)
{
    void **it = M782Vec_Begin(v);
    void **end = M782Vec_End(v);

    while (it != end) {
        void *m = *it++;

        (void)m; /* MATCH HACK */
        M782_ModelDelete(m);
    }
    v->count = 0;
}
#pragma dont_inline on

/* Derived game ctor: base, thread, timer, the 0x60 byte world holder. */
/* Holder ctor (world + two members). */
#pragma dont_inline off
static void M782_HolderCtor(u8 *self)
{
    fn_1_1352C(self);
    fn_1_192D4(self + 4);
    fn_1_1234((M782WORLD *)(self + 0x34));
}

M782GAME *fn_1_1B98(M782GAME *game)
{
    u8 *n;
    void *timer;
    u8 *holder;
    void *t;
    u8 *h;
    u8 *made;

    fn_1_1C0FC((MGGAME *)game);
    fn_1_223EC(game->thread, 0x10000);
    game->base.vtbl = (MGGAMEVTBL *)lbl_1_data_C0;
    *(void **)game->thread = &lbl_1_data_C0[6];
    game->timerStarted = 0;
    game->won = 0;
    timer = fn_1_F110(4);
    if (timer != 0) {
        timer = fn_1_22A94(timer, 0);
    }
    t = timer;
    game->timer = t;
    holder = fn_1_F110(0x60);
    if (holder != 0) {
        n = holder;
        M782_HolderCtor(n);
        made = n; /* the constructed object (the ctor result of the original new expression) */
        holder = made;
    }
    h = holder;
    game->unk370 = h;
    fn_1_20DF4(OSGetTick());
    fn_1_9F44(1, 0x30, 0x50, 1.2f);
    return game;
}
#pragma dont_inline on

/* Derived game dtor. */
M782GAME *fn_1_1C9C(M782GAME *game, s16 del)
{
    if (game != 0) {
        u8 *holder;

        game->base.vtbl = (MGGAMEVTBL *)lbl_1_data_C0;
        *(void **)game->thread = &lbl_1_data_C0[6];
        if (&game->unk370 != 0) {
            holder = game->unk370;
            if (holder != 0) {
                fn_1_155C((M782WORLD *)(holder + 0x34), -1);
                fn_1_193E4(holder + 4, -1);
                fn_1_13600(holder, -1);
                fn_1_F210(holder);
            }
        }
        if (&game->timer != 0) {
            fn_1_22B2C(game->timer, 1);
        }
        fn_1_22468(game->thread, 0);
        fn_1_1C180((MGGAME *)game, 0);
        if (del > 0) {
            fn_1_F210(game);
        }
    }
    return game;
}

/* Game vfunc init: builds the world content and the three object classes. */
void fn_1_1D80(M782GAME *game, OMOBJMAN *objman)
{
    M782WORLD *x = lbl_1_bss_8;
    M782WORLD *y = x;
    M782WORLD *w = y;
    void *a;
    void *b;
    void *c;

    fn_1_16E8(w);
    fn_1_1918(w);
    fn_1_1990(w);
    fn_1_1994(w);
    fn_1_1998(w);
    a = fn_1_F110(0x154);
    if (a != 0) {
        a = fn_1_3060(a);
    }
    b = fn_1_F110(0x28);
    if (b != 0) {
        b = fn_1_2344(b);
    }
    c = fn_1_F110(0x308);
    if (c != 0) {
        c = fn_1_5400(c);
    }
}

/* Game vfunc update: resume the script thread, then the engine updates. */
void fn_1_1E48(M782GAME *game)
{
    fn_1_22514(game->thread, 0);
    fn_1_13704();
    fn_1_19898();
}
#pragma dont_inline reset

/* Thread body of the minigame: intro, play, finish, results, then request exit. */
void fn_1_1E80(M782GAME *game)
{
    s32 i;
    s32 j;
    s32 k;
    s32 bgm;

    fn_1_1CA18();
    fn_1_14078(0, 0, 0.0f);
    for (i = 0; i < 240; i++) {
        fn_1_22598(game->thread, 0);
    }
    bgm = HuAudBGMPlay(0x35);
    fn_1_1C67C();
    fn_1_14078(0, 1, 0.0f);
    while (!fn_1_1C73C()) {
        fn_1_22598(game->thread, 0);
    }
    fn_1_14078(0, 2, 0.0f);
    {
        M782TIMER *t = game->timer;

        fn_1_22B80(t, 0x708, 0, 0);
    }
    while (!fn_1_2070(game)) {
        fn_1_22598(game->thread, 0);
    }
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_14078(0, 3, 0.0f);
    if (game->timerStarted != 0) {
        M782TIMER *t = game->timer;

        fn_1_22DDC(t);
    }
    fn_1_1C6DC();
    for (j = 0; (f64)j < 120.0; j++) {
        fn_1_22598(game->thread, 0);
    }
    HuAudJinglePlay(game->won != 0 ? 0x68 : 0x6A);
    fn_1_14078(0, 4, 0.0f);
    fn_1_1C7B8();
    for (k = 0; k < 240; k++) {
        fn_1_22598(game->thread, 0);
    }
    fn_1_1CA70();
    while (1) {
        fn_1_22598(game->thread, -1);
    }
}

/* Returns nonzero when the round is over. A 30 s MgTimer countdown only starts after 270 s of
 * play; before that the round ends when a player reaches state 3 (slots 0..3 at +0x268 of the
 * object in bss_0). */
u8 fn_1_2070(M782GAME *game)
{
    M782WHEEL *w;

    if (lbl_1_bss_20 == 0) {
        lbl_1_bss_1C = 0.0f;
        lbl_1_bss_20 = 1;
    }
    lbl_1_bss_1C += 1.0 / 60.0;
    if (game->timerStarted == 0 && lbl_1_bss_1C >= 270.0f) {
        M782TIMER *t = game->timer;

        fn_1_22D28(t, 1);
        game->timerStarted = 1;
    }
    {
        M782TIMER *t = game->timer;

        if (fn_1_22E74(t)) {
            return 1;
        }
    }
    {
        void *a = lbl_1_bss_0;
        void *b = a;

        w = b;
    }
    if (fn_1_71A0(w)) {
        game->won = 1;
        return 1;
    }
    return 0;
}

#pragma dont_inline on
void fn_1_21B0(void)
{
}

/* Frees the holder (world + two members) built by the game ctor, then itself. */
M782TIMER *fn_1_21B4(M782TIMER *t, s16 del)
{
    if (t != 0) {
        u8 *h = *(u8 **)t;

        if (h != 0) {
            fn_1_155C((M782WORLD *)(h + 0x34), -1);
            fn_1_193E4(h + 4, -1);
            fn_1_13600(h, -1);
            fn_1_F210(h);
        }
        if (del > 0) {
            fn_1_F210(t);
        }
    }
    return t;
}

void *fn_1_2240(void **p, s16 del)
{
    if (p != 0) {
        fn_1_22B2C(*p, 1);
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}

void fn_1_2298(void)
{
    lbl_1_bss_10 = fn_1_232C(2);
    lbl_1_bss_14 = (s32)fn_1_2318(3.5);
    lbl_1_bss_18 = (s32)fn_1_2318(3.5);
}

f64 fn_1_2318(f64 sec)
{
    return 60.0 * sec;
}

s32 fn_1_232C(s32 sec)
{
    return sec * 60;
}

/* Thunks that adjust this by -0x30 (the CThread member) and jump to the real function. */
asm void fn_1_2334(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_1E80
}

asm void fn_1_233C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_1C9C
}

/* Stage ctor: two pointer vectors filled from fn_1_19DD8. */
M782STAGE *fn_1_2344(M782STAGE *s)
{
    M782VEC *a;
    M782VEC *b;

    fn_1_1918C(s, 5);
    {
        u8 *q = (u8 *)&s->vecA;

        if (q != 0) {
            q -= 0x10;
        }
        lbl_1_bss_24 = (M782STAGE *)q;
    }
    s->vtbl = lbl_1_data_F0;
    a = &s->vecA;
    {
        M782VEC *p = a;

        p->unk0 = 0;
        p->count = 0;
        p->data = 0;
    }
    b = &s->vecB;
    {
        M782VEC *p = b;

        p->unk0 = 0;
        p->count = 0;
        p->data = 0;
    }
    fn_1_274C(s);
    fn_1_2934(s);
    return s;
}

M782VEC *fn_1_23FC(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    fn_1_F210(d);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_2490(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                fn_1_F210(d);
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_251C(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    fn_1_F210(d);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_25B0(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                fn_1_F210(d);
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

/* Stage dtor. */
M782STAGE *fn_1_263C(M782STAGE *s, s16 del)
{
    if (s != 0) {
        s->vtbl = lbl_1_data_F0;
        if (&s->vecB != 0) {
            if (&s->vecB != 0) {
                if (&s->vecB != 0) {
                    void **p = (void **)&s->vecB.data;

                    if (*p != 0) {
                        void **q = (void **)&s->vecB.data;
                        void *d = *q;

                        fn_1_F210(d);
                    }
                }
            }
        }
        if (&s->vecA != 0) {
            if (&s->vecA != 0) {
                if (&s->vecA != 0) {
                    void **p = (void **)&s->vecA.data;

                    if (*p != 0) {
                        void **q = (void **)&s->vecA.data;
                        void *d = *q;

                        fn_1_F210(d);
                    }
                }
            }
        }
        if (&s->vecA != 0) {
            lbl_1_bss_24 = 0;
        }
        fn_1_19268(s, 0);
        if (del > 0) {
            fn_1_F210(s);
        }
    }
    return s;
}

/* Copies the 8 entries of fn_1_19DD8(3) into vecA. */
void fn_1_274C(M782STAGE *s)
{
    M782VEC vec;
    s32 val;
    s32 i;
    M782VEC *t = &vec;
    M782VEC *p = t;
    void *d;

    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_19DD8(3, &vec);
    for (i = 0; i < 8; i++) {
        s32 *it = (s32 *)vec.data + i;
        s32 *it2 = it;
        s32 *endp;
        s32 *const *pe;

        val = *it2;
        pe = (s32 *const *)&s->vecA.data;
        endp = *pe + s->vecA.count;
        fn_1_2B6C(&s->vecA, (void **)endp, 1, (void **)&val);
    }
    if (vec.data != 0) {
        d = vec.data;

        fn_1_F210(d);
    }
}

M782VEC *fn_1_2814(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    fn_1_F210(d);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_28A8(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                fn_1_F210(d);
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

/* Copies the 4 entries of fn_1_19DD8(0) into vecB. */
void fn_1_2934(M782STAGE *s)
{
    M782VEC vec;
    s32 val;
    s32 i;
    M782VEC *t = &vec;
    M782VEC *p = t;
    void *d;

    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_19DD8(0, &vec);
    for (i = 0; i < 4; i++) {
        s32 *it = (s32 *)vec.data + i;
        s32 *it2 = it;
        s32 *endp;
        s32 *const *pe;

        val = *it2;
        pe = (s32 *const *)&s->vecB.data;
        endp = *pe + s->vecB.count;
        fn_1_2B6C(&s->vecB, (void **)endp, 1, (void **)&val);
    }
    if (vec.data != 0) {
        d = vec.data;

        fn_1_F210(d);
    }
}

void fn_1_29FC(M782STAGE *s)
{
    fn_1_2A34(s);
    fn_1_2AD0(s);
}

/* Same walk as fn_1_274C without the insert (the insert was optimised out in the original). */
void fn_1_2A34(M782STAGE *s)
{
    M782VEC vec;
    s32 val;
    s32 i;
    M782VEC *t = &vec;
    M782VEC *p = t;
    void *d;

    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_19DD8(3, &vec);
    for (i = 0; i < 8; i++) {
        s32 *it = (s32 *)vec.data + i;
        s32 *it2 = it;

        val = *it2;
    }
    if (vec.data != 0) {
        d = vec.data;

        fn_1_F210(d);
    }
}

void fn_1_2AD0(M782STAGE *s)
{
    M782VEC vec;
    M782VEC *t;
    M782VEC *p;
    s32 i;
    void *d;
    s32 *it;
    s32 *it2;
    s32 val;

    t = &vec;
    p = t;
    p->unk0 = 0;
    p->count = 0;
    p->data = 0;
    fn_1_19DD8(0, &vec);
    for (i = 0; i < 4; i++) {
        it = (s32 *)vec.data + i;
        it2 = it;
        val = *it2;
    }
    if (vec.data != 0) {
        d = vec.data;
        fn_1_F210(d);
    }
}

/* vector<T*>::insert(pos, n, value) from the MSL headers (n copies of *val before pos). */
void fn_1_2B6C(M782VEC *v, void **volatile pos, u32 n, void **volatile val)
{
    volatile u32 after;
    volatile u32 newCount;
    void ***volatile pd4;
    M782VEC *volatile vpx;
    void **volatile nb1;
    void **volatile nb0;
    volatile u32 kk;
    void **volatile t4;
    void **volatile e2;
    void **volatile e1;
    void **volatile qq;
    void **volatile pp;
    M782VEC *volatile vp1;
    volatile u32 m1;
    volatile u32 m2;
    volatile u32 m3;
    M782VEC *volatile vp2;
    volatile u32 cap0;
    void ***volatile pd1;
    void **volatile t1;
    void ***volatile pd2;
    void **volatile t3;
    void ***volatile pd3;
    M782VEC *volatile vp3;
    M782VEC *volatile vp4;
    volatile u32 cap1;
    M782VEC *volatile vp5;
    void ***volatile pd5;
    void ***volatile pd6;
    void ***volatile pd7;
    M782VEC *volatile vp6;
    u32 cap;
    void **vv;
    void **old;
    void **end;
    void **q;
    void **q2;
    u32 maxn;
    s32 before;
    void **p;
    void **pf;
    void **pc1;
    void **pc2;
    u32 k;

    if (n == 0) {
        return;
    }
    vp1 = v;
    m1 = 0x3FFFFFFF;
    m2 = m1;
    m3 = m2;
    maxn = m3;
    if (n > maxn || v->count > maxn - n) {
        fprintf(__files + 0xA0, lbl_1_data_100);
        fn_800F6464();
    }
    vp2 = v;
    cap0 = vp2->unk0;
    if (v->count + n <= cap0) {
        pd1 = (void ***)&v->data;
        t1 = *pd1 + v->count;
        end = t1;
        after = end - pos;
        vv = val;
        if (end - (after - n) <= vv && vv < end) {
            vv += n;
        }
        if (after != 0) {
            pp = end + n;
            qq = end;
            while (qq > pos) {
                *--pp = *--qq;
            }
        }
        k = n;
        p = pos;
        while (k != 0) {
            *p = *vv;
            p++;
            k--;
        }
        v->count += n;
    } else {
        pd2 = (void ***)&v->data;
        t3 = *pd2;
        before = pos - t3;
        pd3 = (void ***)&v->data;
        old = *pd3;
        newCount = v->count + n;
        vp3 = v;
        if ((u32)vp3->unk0 != 0) {
            vp4 = v;
            cap1 = vp4->unk0;
        } else {
            cap1 = 1;
        }
        cap = cap1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        pd4 = (void ***)&v->data;
        vp5 = v;
        vpx = vp5;
        nb0 = fn_1_F110(cap * 4);
        if (nb0 == 0) {
            fprintf(__files + 0xA0, lbl_1_data_11D);
            fn_800F6464();
        }
        nb1 = nb0;
        *pd4 = nb1;
        kk = n;
        pd5 = (void ***)&v->data;
        pf = *pd5 + before;
        while (kk != 0) {
            *pf = *val;
            pf++;
            kk--;
        }
        if (old != 0) {
            pd6 = (void ***)&v->data;
            t4 = *pd6;
            pc1 = t4;
            q = old;
            while (q < old + before) {
                *pc1 = *q;
                q++;
                pc1++;
            }
            pd7 = (void ***)&v->data;
            e1 = (void **)((u8 *)(*pd7 + before) + n * 4);
            e2 = old + v->count;
            pc2 = e1;
            q2 = old + before;
            while (q2 < e2) {
                *pc2 = *q2;
                q2++;
                pc2++;
            }
            fn_1_F210(old);
        }
        v->count = newCount;
        vp6 = v;
        vp6->unk0 = cap;
    }
}

M782STAGE *fn_1_2F24(M782STAGE *s, s16 del)
{
    if (s != 0) {
        lbl_1_bss_24 = NULL;
        if (del > 0) {
            fn_1_F210(s);
        }
    }
    return s;
}

/* Creates the minigame object and registers it with the object manager. */
void fn_1_2F80(void)
{
    M782GAME *g = fn_1_F110(0x378);
    M782GAME *g2;

    if (g != 0) {
        g = fn_1_1B98(g);
    }
    g2 = g;
    fn_1_1C288((MGGAME *)g2, 1, 0x2000);
}

void fn_1_2FE0(void)
{
    lbl_1_bss_38 = fn_1_232C(2);
    lbl_1_bss_3C = (s32)fn_1_2318(3.5);
    lbl_1_bss_40 = (s32)fn_1_2318(3.5);
}

/* Camera rig ctor: creates the 4 cameras, the camera motion and registers the handlers. */
M782CAM *fn_1_3060(M782CAM *c)
{
    s16 mot;
    M782BOUND d1;
    M782PTMF c1;
    M782PTMF a1;
    register M782PTMF *pc1;
    register M782PTMF *pd1;
    register M782BOUND *q11;
    register M782BOUND *q21;
    M782BOUND d2;
    M782PTMF c2;
    M782PTMF a2;
    register M782PTMF *pc2;
    register M782PTMF *pd2;
    register M782BOUND *q12;
    register M782BOUND *q22;
    M782PTMF tmp;
    M782PTMF b1;
    M782PTMF b2;
    s32 i;

    lbl_1_bss_2C = c;
    fn_1_1918C(c, 5);
    c->vtbl = lbl_1_data_174;
    fn_1_12DD8(c->obj100);
    fn_1_184BC(&c->bc, 0);
    M782_ADDV(1, &c->bc, lbl_1_data_138, 0, c, fn_1_39A8)
    M782_ADDV(2, &c->bc, lbl_1_data_144, 4, c, fn_1_39A8)
    Hu3DCameraCreate(0xF);
    Hu3DCameraViewportSet(0xF, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(0xF, 0, 0, 640, 480);
    mot = Hu3DMotionCreate(HuDataSelHeapReadNum(0xA00010, HU_MEMNUM_OVL, HEAP_DATA));
    c->mot = Hu3DModelCameraCreate((s16)mot, 0xF); // MATCH HACK
    Hu3DCameraMotionStart(c->mot, 0xF);
    for (i = 0; i < 4; i++) {
        HU3D_CAMERA *cam = &Hu3DCamera[i];
        M782CAMENT *e = &c->ent[i];

        fn_1_FBB8(e);
        e->d.x = cam->pos.x;
        e->d.y = cam->pos.y;
        e->d.z = cam->pos.z;
        {
            Vec *p1 = &e->d;
            Vec *p2 = p1;
            Vec *p3 = p2;

            e->a.x = p3->x;
            e->a.y = p3->y;
            e->a.z = p3->z;
        }
        e->b.x = cam->up.x;
        e->b.y = cam->up.y;
        e->b.z = cam->up.z;
        e->e.x = cam->target.x;
        e->e.y = cam->target.y;
        e->e.z = cam->target.z;
        {
            Vec *p1 = &e->e;
            Vec *p2 = p1;
            Vec *p3 = p2;

            e->c.x = p3->x;
            e->c.y = p3->y;
            e->c.z = p3->z;
        }
    }
    fn_1_D3F4(1);
    fn_1_D2B8(2);
    fn_1_D588(2);
    c->w = 0x282;
    c->h = 0x1E2;
    fn_1_D630(c->w, c->h);
    c->wait = 90.0f;
    fn_1_FBB8(c->obj100);
    tmp = lbl_1_data_150;
    c->cb = tmp;
    return c;
}

/* Camera rig per-frame: runs the callback, then feeds every entry to fn_1_FD70. */
#pragma cplusplus on
extern "C" void fn_1_33E8(M782CAM *c)
{
    s32 i;

    if (fn_1_EFC8(&c->cb)) {
        (((M782Cls *)c)->*(*(M782PMF *)&c->cb))();
    }
    for (i = 0; i < 4; i++) {
        fn_1_FD70(&c->ent[i], lbl_1_rodata_F8[i]);
    }
}
#pragma cplusplus reset

/* Intro zoom: shrinks the virtual screen, then restores the cameras and kills the camera motion. */
/* Linear blend of two screen sizes. */
#pragma dont_inline off
s32 M782_Lerp(f64 a, f64 b, f64 t)
{
    return (s32)((1.0 - t) * a + t * b);
}

/* Camera entry vectors as the original reads them: a base-typed getter wrapped by a casting one (addi, mr, mr). */
void *M782_EntPosBase(M782CAMENT *e)
{
    return &e->d;
}

Vec *M782_EntPos(M782CAMENT *e)
{
    return (Vec *)M782_EntPosBase(e);
}

void *M782_EntTargetBase(M782CAMENT *e)
{
    return &e->e;
}

Vec *M782_EntTarget(M782CAMENT *e)
{
    return (Vec *)M782_EntTargetBase(e);
}

void fn_1_3474(M782CAM *c)
{
    s32 i;

    if (lbl_1_bss_4C == 0) {
        lbl_1_bss_48 = 0.0f;
        lbl_1_bss_4C = 1;
    }
    if (c->wait > 0.0f) {
        c->wait = c->wait - 1.0f;
    } else if (lbl_1_bss_48 <= 1.5f) {
        f32 t = lbl_1_bss_48 / 1.5f;
        s32 xx = M782_Lerp(642.0, 320.0, t);
        s32 yy = M782_Lerp(482.0, 240.0, t);

        fn_1_D630(xx, yy);
        lbl_1_bss_48 += 1.0 / 60.0;
    }
    if (Hu3DMotionEndCheck(c->mot) == 0 || lbl_1_bss_48 <= 1.5f) {
        return;
    }
    for (i = 0; i < 4; i++) {
        HU3D_CAMERA *cam = &Hu3DCamera[i];
        M782CAMENT *e = &c->ent[i];

        e->d.x = cam->pos.x;
        e->d.y = cam->pos.y;
        e->d.z = cam->pos.z;
        {
            Vec *p3 = M782_EntPos(e);

            e->a.x = p3->x;
            e->a.y = p3->y;
            e->a.z = p3->z;
        }
        e->b.x = cam->up.x;
        e->b.y = cam->up.y;
        e->b.z = cam->up.z;
        e->e.x = cam->target.x;
        e->e.y = cam->target.y;
        e->e.z = cam->target.z;
        {
            Vec *p3 = M782_EntTarget(e);

            e->c.x = p3->x;
            e->c.y = p3->y;
            e->c.z = p3->z;
        }
        fn_1_FD70(e, 0xF);
    }
    Hu3DModelKill(c->mot);
    {
        M782PTMF tmp = lbl_1_data_15C;

        c->cb = tmp;
    }
}
#pragma dont_inline on

void fn_1_376C(void)
{
}

void fn_1_3770(void)
{
}

void fn_1_3774(void)
{
}

void fn_1_3778(M782CAM *c)
{
    M782PTMF tmp = lbl_1_data_168;

    c->cb = tmp;
}

/* Eases entry idx toward its goal position and target by factor t. */
void fn_1_37BC(M782CAM *c, s32 idx, f32 t)
{
    M782CAMENT *e = &c->ent[idx];
    Vec *p = &e->a;
    Vec *q = &e->c;

    p->x += t * (e->d.x - p->x);
    p->y += t * (e->d.y - p->y);
    p->z += t * (e->d.z - p->z);
    q->x += t * (e->e.x - q->x);
    q->y += t * (e->e.y - q->y);
    q->z += t * (e->e.z - q->z);
}

/* Reads the current position of entry idx. */
void fn_1_389C(Vec *out, M782CAM *c, s32 idx)
{
    *out = c->ent[idx].a;
}

/* Camera rig dtor. */
M782CAM *fn_1_38C4(M782CAM *c, s16 del)
{
    if (c != 0) {
        c->vtbl = lbl_1_data_174;
        fn_1_18550(&c->bc, -1);
        fn_1_19268(c, 0);
        if (c != 0) {
            lbl_1_bss_2C = 0;
        }
        if (del > 0) {
            fn_1_F210(c);
        }
    }
    return c;
}

M782CAM *fn_1_394C(M782CAM *c, s16 del)
{
    if (c != 0) {
        lbl_1_bss_2C = 0;
        if (del > 0) {
            fn_1_F210(c);
        }
    }
    return c;
}

/* Adds a functor (member function bound to an object) to a broadcaster under key. */
void fn_1_39A8(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *f = fn_1_F110(sizeof(M782FUNCTOR));

    if (f != 0) {
        M782FUNCTOR *g = f;
        M782FUNCTOR *h;

        g->vtbl = lbl_1_data_A0;
        g->vtbl = lbl_1_data_184;
        g->bound.mfn = bound->mfn;
        g->bound.obj = bound->obj;
        h = g;
        f = h;
    }
    fn_1_18690(b, f, key);
}

M782FUNCTOR *fn_1_3A58(M782FUNCTOR *f, s16 del)
{
    if (f != 0) {
        f->vtbl = lbl_1_data_184;
        if (f != 0) {
            f->vtbl = lbl_1_data_A0;
        }
        if (del > 0) {
            fn_1_F210(f);
        }
    }
    return f;
}

/* Functor call: (obj->*mfn)(arg). */
void fn_1_3AC4(register M782FUNCTOR *fp, register void *ap)
{
    register M782FUNCTOR *f = fp;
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

ANIMDATA *fn_1_3B10(s32 dataNum)
{
    ANIMDATA *a = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));

    return a;
}

/* Spot ctor: slot picks the model and the swing direction (side 0 swings positive). */
M782SPOT *fn_1_3B54(M782SPOT *s, s32 dataNum, volatile s32 slot, volatile s32 side, Vec *pos)
{
    M782BOUND d1;
    M782PTMF c1;
    M782PTMF a1;
    register M782PTMF *pc1;
    register M782PTMF *pd1;
    register M782BOUND *q11;
    register M782BOUND *q21;
    M782BOUND d2;
    M782PTMF c2;
    M782PTMF a2;
    register M782PTMF *pc2;
    register M782PTMF *pd2;
    register M782BOUND *q12;
    register M782BOUND *q22;
    M782BOUND d3;
    M782PTMF c3;
    M782PTMF a3;
    register M782PTMF *pc3;
    register M782PTMF *pd3;
    register M782BOUND *q13;
    register M782BOUND *q23;
    M782PTMF tmp;
    M782PTMF b1;
    M782PTMF b2;
    M782PTMF b3;
    s32 sgn;

    fn_1_1918C(s, 5);
    fn_1_1CD50(&s->model, dataNum);
    s->vtbl = lbl_1_data_2EC;
    s->slot = slot;
    s->side = side;
    fn_1_184BC(&s->bc, 0);
    M782_ADDV(1, &s->bc, lbl_1_data_1DC, 0, s, fn_1_7580)
    M782_ADDV(2, &s->bc, lbl_1_data_1E8, 2, s, fn_1_7580)
    M782_ADDV(3, &s->bc, lbl_1_data_1F4, 3, s, fn_1_7580)
    s->goal.x = pos->x;
    s->goal.y = pos->y;
    s->goal.z = pos->z;
    {
        Vec *p1 = &s->goal;
        Vec *p2 = p1;
        Vec *p3 = p2;

        s->cur.x = p3->x;
        s->cur.y = p3->y;
        s->cur.z = p3->z;
    }
    s->dir.x = 0.0f;
    s->dir.y = 0.0f;
    s->dir.z = 0.0f;
    s->rot.x = 0.0f;
    s->rot.y = 0.0f;
    s->rot.z = 0.0f;
    if (s->side == 0) {
        sgn = 1;
    } else {
        sgn = -1;
    }
    s->spd = 0.2 * sgn;
    s->state = 0;
    fn_1_1D31C(&s->model, &s->cur);
    fn_1_1D3AC(&s->model, &s->rot);
    fn_1_1D5C8(&s->model, lbl_1_rodata_148[slot]);
    fn_1_1D590(&s->model, 2);
    tmp = lbl_1_data_200;
    s->cb = tmp;
    return s;
}

M782MODEL *fn_1_3F00(M782MODEL *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_1D1B4(p, -1);
        }
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}

/* Spot dtor. */
M782SPOT *fn_1_3F60(M782SPOT *s, s16 del)
{
    if (s != 0) {
        s->vtbl = lbl_1_data_2EC;
        fn_1_18550(&s->bc, -1);
        if (&s->model != 0) {
            if (&s->model != 0) {
                fn_1_1D1B4(&s->model, -1);
            }
        }
        fn_1_19268(s, 0);
        if (del > 0) {
            fn_1_F210(s);
        }
    }
    return s;
}

/* Runs the spot's callback if one is set. */
void fn_1_3FF4(register M782SPOT *s)
{
    if (fn_1_EFC8(&s->cb)) {
        asm {
            mr r3, s
            addi r12, s, 0x54
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_403C(void)
{
}

/* Walking state: swing, then step along dir until close to the origin marker. */
void fn_1_4040(M782SPOT *s)
{
    Vec step;
    Vec d;
    f32 len;

    fn_1_4118(s);
    PSVECScale(&s->dir, &step, 5.0f);
    PSVECAdd(&step, &s->cur, &s->cur);
    PSVECSubtract(&lbl_1_rodata_19C, &s->cur, &d);
    len = PSVECMag(&d);
    if (len < 5.0f) {
        s->cur.x = lbl_1_rodata_19C.x;
        s->cur.y = lbl_1_rodata_19C.y;
        s->cur.z = lbl_1_rodata_19C.z;
    }
    fn_1_1D31C(&s->model, &s->cur);
}

/* Swing state machine on rot.z: 1 swings out to +-3.1, 2 swings back to 0. */
void fn_1_4118(M782SPOT *s)
{
    switch (s->state) {
    case 1:
        s->rot.z = s->rot.z + s->spd;
        if (s->side == 0) {
            if (s->rot.z > 3.1f) {
                s->rot.z = 3.1f;
                s->state = 2;
            }
        } else {
            if (s->rot.z < -3.1f) {
                s->rot.z = -3.1f;
                s->state = 2;
            }
        }
        break;
    case 2:
        s->rot.z = s->rot.z - 2.0 * s->spd;
        if (s->side == 0) {
            if (s->rot.z < 0.0f) {
                s->rot.z = 0.0f;
                s->state = 0;
            }
        } else {
            if (s->rot.z > 0.0f) {
                s->rot.z = 0.0f;
                s->state = 0;
            }
        }
        break;
    }
    fn_1_1D3AC(&s->model, &s->rot);
}

/* Return state: swing, walk back to the goal, then go idle. */
#pragma dont_inline off
void fn_1_4280(M782SPOT *s)
{
    Vec step;
    Vec d;
    f32 len;

    switch (s->state) {
    case 1:
        s->rot.z = s->rot.z + s->spd;
        if (s->side == 0) {
            if (s->rot.z > 3.1f) {
                s->rot.z = 3.1f;
                s->state = 2;
            }
        } else {
            if (s->rot.z < -3.1f) {
                s->rot.z = -3.1f;
                s->state = 2;
            }
        }
        break;
    case 2:
        s->rot.z = s->rot.z - 2.0 * s->spd;
        if (s->side == 0) {
            if (s->rot.z < 0.0f) {
                s->rot.z = 0.0f;
                s->state = 0;
            }
        } else {
            if (s->rot.z > 0.0f) {
                s->rot.z = 0.0f;
                s->state = 0;
            }
        }
        break;
    }
    fn_1_1D3AC(&s->model, &s->rot);
    PSVECScale(&s->dir, &step, 5.0f);
    PSVECAdd(&step, &s->cur, &s->cur);
    PSVECSubtract(&s->goal, &s->cur, &d);
    len = PSVECMag(&d);
    if (len < 5.0f) {
        s->cur.x = s->goal.x;
        s->cur.y = s->goal.y;
        s->cur.z = s->goal.z;
        {
            M782PTMF tmp = lbl_1_data_20C;

            s->cb = tmp;
        }
    }
    fn_1_1D31C(&s->model, &s->cur);
}
#pragma dont_inline on

void fn_1_44AC(M782SPOT *s)
{
    Vec d;

    PSVECSubtract(&lbl_1_rodata_19C, &s->goal, &d);
    PSVECNormalize(&d, &s->dir);
    {
        M782PTMF tmp = lbl_1_data_218;

        s->cb = tmp;
    }
}

void fn_1_452C(M782SPOT *s)
{
    M782PTMF tmp = lbl_1_data_224;

    s->cb = tmp;
}

void fn_1_4570(M782SPOT *s)
{
    Vec d;

    PSVECSubtract(&s->goal, &lbl_1_rodata_19C, &d);
    PSVECNormalize(&d, &s->dir);
    fn_1_4634(s);
    {
        M782PTMF tmp = lbl_1_data_230;

        s->cb = tmp;
    }
}

void fn_1_45F8(M782SPOT *s, s32 state)
{
    s->state = state;
    fn_1_4634(s);
}

/* Plays the swing sound for the spot's slot and side. */
void fn_1_4634(M782SPOT *s)
{
    if (s->slot == 0 || s->slot == 2) {
        if (s->side == 0) {
            HuAudFXPlay(lbl_1_rodata_180[4]);
        } else {
            HuAudFXPlay(lbl_1_rodata_180[5]);
        }
    } else {
        if (s->side == 0) {
            HuAudFXPlay(lbl_1_rodata_180[5]);
        } else {
            HuAudFXPlay(lbl_1_rodata_180[6]);
        }
    }
}

/* Slot ctor: model, two lamps, panel and the event handlers. */
#pragma cplusplus on
class M782VObj {
public:
    virtual ~M782VObj() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
static M782PANEL *M782_SlotPanel(M782SLOT *s)
{
    return s->panel;
}
#pragma cplusplus on
extern "C" M782SLOT *fn_1_46D8(M782SLOT *s, s32 dataNum, s32 idx)
{
    Vec v;
    M782MODEL *m2;
    M782SPOT *a;
    M782SPOT *b;
    M782PANEL *np;
    M782PANEL *n2;
    M782BOUND d1;
    M782PTMF c1;
    M782PTMF a1;
    register M782PTMF *pc1;
    register M782PTMF *pd1;
    register M782BOUND *q11;
    register M782BOUND *q21;
    M782BOUND d2;
    M782PTMF c2;
    M782PTMF a2;
    register M782PTMF *pc2;
    register M782PTMF *pd2;
    register M782BOUND *q12;
    register M782BOUND *q22;
    M782PTMF tmp;
    M782PTMF b1;
    M782PTMF b2;

    fn_1_1918C(s, 0);
    fn_1_1CD50(&s->model, dataNum);
    s->vtbl = lbl_1_data_2DC;
    s->idx = idx;
    s->unk18 = 0;
    s->unk1C = 0;
    s->panel = 0;
    fn_1_184BC(&s->bcA, 0);
    fn_1_184BC(&s->bcB, 1);
    M782_ADDV(1, &s->bcA, lbl_1_data_23C, 2, s, fn_1_7630)
    M782_ADDV(2, &s->bcB, lbl_1_data_248, 2, s, fn_1_7630)
    fn_1_1D590(&s->model, 2);
    fn_1_1DD7C(&s->model);
    fn_1_1D5C8(&s->model, lbl_1_rodata_148[idx]);
    fn_1_1D1FC(&s->model, 0x40000001);
    m2 = (M782MODEL *)fn_1_F110(2);
    if (m2 != 0) {
        m2 = fn_1_1CD50(m2, lbl_1_rodata_150[idx]);
    }
    s->model2 = m2;
    fn_1_1D5C8(s->model2, lbl_1_rodata_148[idx]);
    fn_1_1D590(s->model2, 2);
    fn_1_1D1FC(s->model2, 0x40000001);
    fn_1_1E0B0(&s->model, 0.0f);
    fn_1_1E0B0(s->model2, 0.0f);
    s->unk20 = 0;
    {
    v = lbl_1_rodata_1D8;
    a = (M782SPOT *)fn_1_F110(0x68);
    if (a != 0) {
        a = fn_1_3B54(a, lbl_1_rodata_160[idx][0], s->idx, 0, &v);
    }
    s->spotA = a;
    v.x = -110.0f;
    v.y = 10.0f;
    v.z = -45.0f;
    b = (M782SPOT *)fn_1_F110(0x68);
    if (b != 0) {
        b = fn_1_3B54(b, lbl_1_rodata_160[idx][1], s->idx, 1, &v);
    }
    s->spotB = b;
    {
    s32 pairs[4][2] = { { 0, 0xDD }, { 0x280, 0xDD }, { 0, 0x1E0 }, { 0x280, 0x1E0 } };
    np = (M782PANEL *)fn_1_F110(0x2C);
    if (np != 0) {
        np = (M782PANEL *)fn_1_219C8(np, 0x60, 0x20);
    }
    n2 = np;
    if (s->panel != n2) {
        delete (M782VObj *)s->panel;
        s->panel = n2;
    }
    fn_1_21EB4(M782_SlotPanel(s), (f32)pairs[s->idx][0], (f32)pairs[s->idx][1]);
    fn_1_2226C(M782_SlotPanel(s), s->idx);
    fn_1_222AC(M782_SlotPanel(s), 0.0f);
    }
    }
    tmp = lbl_1_data_254;
    s->cb = tmp;
    return s;
}
#pragma cplusplus reset

/* Reads one sprite animation of the overlay data. */
ANIMDATA *M782_AnimRead(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));

    return anim;
}

/* Builds the 6 sprites (3 front, 3 back) of the slot from the 3 ids and parks the group on the panel. */
void fn_1_4BD8(M782SLOT *s, s32 *ids)
{
    s32 tbl[10] = { 0xA00014, 0xA00015, 0xA00016, 0xA00017, 0xA00018, 0xA00019, 0xA0001A, 0xA0001B, 0xA0001C, 0xA0001D };
    ANIMDATA *a[3];
    ANIMDATA *b[3];
    s32 i;
    s32 j;

    s->grp = HuSprGrpCreate(6);
    for (i = 0; i < 3; i++) {
        a[i] = M782_AnimRead(tbl[ids[i]]);
        b[i] = M782_AnimRead((&tbl[5])[ids[i]]);
        HuSprGrpMemberSet(s->grp, i, HuSprCreate(a[i], 0x5A, 0));
        HuSprScaleSet(s->grp, i, 0.5f, 0.5f);
        HuSprPosSet(s->grp, i, 32.0f * (0.5f + i), 0.0f);
        HuSprGrpMemberSet(s->grp, i + 3, HuSprCreate(b[i], 0x5B, 0));
        HuSprScaleSet(s->grp, i + 3, 0.5f, 0.5f);
        HuSprPosSet(s->grp, i + 3, 32.0f * (0.5f + i), 0.0f);
    }
    HuSprGrpPosSet(s->grp, fn_1_21D20(M782_SlotPanel(s)), fn_1_21D18(M782_SlotPanel(s)));
    for (j = 0; j < 6; j++) {
        HuSprAttrSet(s->grp, j, 1);
        HuSprAttrSet(s->grp, j, 4);
    }
}
#pragma dont_inline on

/* An owned object with a virtual dtor in vtable slot 2 (panel, controller): deleted through it. */

/* Slot dtor. */
#pragma cplusplus on
extern "C" M782SLOT *fn_1_4ED0(M782SLOT *s, s16 del)
{
    if (s != 0) {
        s->vtbl = lbl_1_data_2DC;
        HuSprGrpKill(s->grp);
        fn_1_18550(&s->bcB, -1);
        fn_1_18550(&s->bcA, -1);
        if (&s->panel != 0) {
            delete (M782VObj *)s->panel;
        }
        if (&s->model != 0) {
            if (&s->model != 0) {
                fn_1_1D1B4(&s->model, -1);
            }
        }
        fn_1_19268(s, 0);
        if (del > 0) {
            fn_1_F210(s);
        }
    }
    return s;
}
#pragma cplusplus reset

/* ---- Slice 0x4FB4-0x7B00 ---- */

/* Slot per-frame: runs its callback, then the blink animation of the two models. */
#pragma cplusplus on
extern "C" void fn_1_4FB4(M782SLOT *s)
{
    if (fn_1_EFC8(&s->cb)) {
        (((M782Cls *)s)->*(*(M782PMF *)&s->cb))();
    }
    if (s->unk20 == 0) {
        if (fn_1_1E1D0(&s->model) > 34.0f) {
            fn_1_1E0B0(&s->model, 0.0f);
            fn_1_1E0B0(s->model2, 0.0f);
        }
        if (fn_1_1E1D0(s->model2) > 34.0f) {
            fn_1_1E0B0(s->model2, 0.0f);
        }
    } else {
        if (fn_1_1E1D0(&s->model) > 64.0f) {
            s->unk1C = s->unk1C + 1;
            if (s->unk1C < 3) {
                fn_1_1E0B0(&s->model, 40.0f);
                fn_1_1E0B0(s->model2, 40.0f);
            } else {
                fn_1_1E0B0(&s->model, 0.0f);
                fn_1_1E0B0(s->model2, 0.0f);
                s->unk20 = 0;
            }
        }
    }
}
#pragma cplusplus reset

void fn_1_5110(void)
{
}

/* Slot key 2 handler: shows the back sprites and parks the panel. */
void fn_1_5114(M782SLOT *s)
{
    M782PANEL *panel;
    s32 i;

    panel = s->panel;
    fn_1_222AC(panel, 1.0f);
    for (i = 0; i < 3; i++) {
        HuSprAttrReset(s->grp, i + 3, 1);
        HuSprAttrReset(s->grp, i + 3, 4);
    }
}

/* Slot key 2 handler: when the event names this slot, start the long blink. */
void fn_1_51A0(M782SLOT *s, M782EVENT *e)
{
    s32 id = *e->id;

    if (id == s->idx) {
        s->unk1C = 0;
        fn_1_1E0B0(&s->model, 40.0f);
        fn_1_1E0B0(s->model2, 40.0f);
        s->unk20 = 1;
    }
}

/* Starts a spot (state 1 plus the swing sound). */
#pragma dont_inline off
void M782_SpotGo(M782SPOT *s)
{
    s->state = 1;
    if (s->slot == 0 || s->slot == 2) {
        if (s->side == 0) {
            HuAudFXPlay(lbl_1_rodata_180[4]);
        } else {
            HuAudFXPlay(lbl_1_rodata_180[5]);
        }
    } else {
        if (s->side == 0) {
            HuAudFXPlay(lbl_1_rodata_180[5]);
        } else {
            HuAudFXPlay(lbl_1_rodata_180[6]);
        }
    }
}

/* Slot key 3 handler: starts spot A (arg 0) or spot B. */
void fn_1_5228(M782SLOT *s, s32 side)
{
    if (side == 0) {
        M782_SpotGo(s->spotA);
    } else {
        M782_SpotGo(s->spotB);
    }
}
#pragma dont_inline on

/* Shows front sprite i of the slot and hides back sprite i. */
void fn_1_5384(M782SLOT *s, s32 i)
{
    HuSprAttrReset(s->grp, i, 1);
    HuSprAttrReset(s->grp, i, 4);
    HuSprAttrSet(s->grp, i + 3, 1);
    HuSprAttrSet(s->grp, i + 3, 4);
}

/* Wheel ctor: two reel models per slot, textures, random symbol orders and the event handlers. */
M782WHEEL *fn_1_5400(M782WHEEL *w)
{
    M782MODEL l[2];
    s32 i1;
    s32 k1;
    s32 sa1;
    s32 sb1;
    s32 st1;
    s32 i2;
    s32 k2;
    s32 sa2;
    s32 sb2;
    s32 st2;
    s32 i3;
    M782REEL *ra;
    M782REEL *rb;
    s32 j3;
    s32 j3b;
    s32 k4;
    s32 v4;
    s32 j4;
    s32 i5;
    s32 j5;
    s32 i6;
    s32 j6;
    s32 i7;
    s32 k7;
    s32 sa7;
    s32 sb7;
    s32 st7;
    M782MODEL *t1;
    M782MODEL *t2;
    M782MODEL *qa;
    M782MODEL *qb;
    M782MODEL *dA;
    M782MODEL *dB;
    M782MODEL *v1;
    M782MODEL *v2;
    M782BOUND d1;
    M782PTMF c1;
    M782PTMF a1;
    M782PTMF *volatile pc1;
    M782PTMF *volatile pd1;
    M782BOUND *volatile q11;
    M782BOUND *volatile q21;
    M782BOUND d2;
    M782PTMF c2;
    M782PTMF a2;
    M782PTMF *volatile pc2;
    M782PTMF *volatile pd2;
    M782BOUND *volatile q12;
    M782BOUND *volatile q22;
    M782BOUND d3;
    M782PTMF c3;
    M782PTMF a3;
    M782PTMF *volatile pc3;
    M782PTMF *volatile pd3;
    M782BOUND *volatile q13;
    M782BOUND *volatile q23;
    M782PTMF st;
    M782PTMF b1;
    M782PTMF b2;
    M782PTMF b3;
    M782MODEL *ma;
    M782MODEL *mb;

    lbl_1_bss_0 = w;
    fn_1_1918C(w, 1);
    w->vtbl = lbl_1_data_2CC;
    w->locked = 0;
    w->cnt = 0x5A;
    v1 = fn_1_F110(2);
    if (v1 != 0) {
        v1 = fn_1_1CD50(v1, 0xA00012);
    }
    w->modelA = v1;
    v2 = fn_1_F110(2);
    if (v2 != 0) {
        v2 = fn_1_1CD50(v2, 0xA00011);
    }
    w->modelB = v2;
    fn_1_184BC(&w->bc, 0);
    a1 = lbl_1_data_260;
    b1 = a1;
    c1 = b1;
    pc1 = &c1;
    d1.mfn = c1;
    pd1 = &d1.mfn;
    (void)pd1;
    d1.obj = w;
    q11 = &d1;
    q21 = &d1;
    fn_1_76E0(&w->bc, q21, 0);
    a2 = lbl_1_data_26C;
    b2 = a2;
    c2 = b2;
    pc2 = &c2;
    d2.mfn = c2;
    pd2 = &d2.mfn;
    (void)pd2;
    d2.obj = w;
    q12 = &d2;
    q22 = &d2;
    fn_1_76E0(&w->bc, q22, 2);
    a3 = lbl_1_data_278;
    b3 = a3;
    c3 = b3;
    pc3 = &c3;
    d3.mfn = c3;
    pd3 = &d3.mfn;
    (void)pd3;
    d3.obj = w;
    q13 = &d3;
    q23 = &d3;
    fn_1_76E0(&w->bc, q23, 3);
    t1 = w->modelA;
    l[0].id = t1->id;
    t2 = w->modelB;
    l[1].id = t2->id;
    fn_1_1D1FC(w->modelA, 1);
    fn_1_1D1FC(w->modelB, 1);
    w->hsf = HuDataSelHeapReadNum(0xA00013, HU_MEMNUM_OVL, HEAP_DATA);
    for (i1 = 0; i1 < 5; i1++) {
        w->permA[i1] = i1;
    }
    for (k1 = 0; k1 < 20; k1++) {
        sa1 = fn_1_20E24() % 5;
        sb1 = fn_1_20E24() % 5;
        st1 = w->permA[sa1];
        w->permA[sa1] = w->permA[sb1];
        w->permA[sb1] = st1;
    }
    w->permB[0] = w->permA[0];
    for (i2 = 1; i2 < 5; i2++) {
        w->permB[i2] = i2;
        if (w->permB[i2] == w->permB[0]) {
            w->permB[i2] = 0;
        }
    }
    for (k2 = 0; k2 < 20; k2++) {
        sa2 = fn_1_20E24() % 4 + 1;
        sb2 = fn_1_20E24() % 4 + 1;
        st2 = w->permB[sa2];
        w->permB[sa2] = w->permB[sb2];
        w->permB[sb2] = st2;
    }
    for (i3 = 0; i3 < 4; i3++) {
        s16 ida;
        s16 idb;

        ra = &w->reelA[i3];
        rb = &w->reelB[i3];
        ma = fn_1_F110(2);
        if (ma != 0) {
            ma = fn_1_1D100(ma, &l[0]);
        }
        ra->model = ma;
        mb = fn_1_F110(2);
        if (mb != 0) {
            mb = fn_1_1D100(mb, &l[1]);
        }
        rb->model = mb;
        fn_1_5E24(w, ra, i3);
        fn_1_5E24(w, rb, i3);
        {
            s16 x;
            s16 y;

            qa = ra->model;
            x = (s16)qa->id;
            y = x;

            ida = y;
        }
        {
            s16 x;
            s16 y;

            qb = rb->model;
            x = (s16)qb->id;
            y = x;

            idb = y;
        }
        for (j3 = 0; j3 < 5; j3++) {
            w->animA[i3][j3] = Hu3DAnimCreate(w->hsf, ida, lbl_1_data_1C8[j3]);
            w->animB[i3][j3] = Hu3DAnimCreate(w->hsf, idb, lbl_1_data_1C8[j3]);
            Hu3DAnimBankSet(w->animA[i3][j3], w->permA[j3]);
            Hu3DAnimBankSet(w->animB[i3][j3], w->permB[j3]);
        }
        for (j3b = 0; j3b < 5; j3b++) {
            ra->sym[j3b] = w->permA[j3b];
            rb->sym[j3b] = w->permB[j3b];
        }
        w->active[i3] = 0;
        w->sfxA[i3] = -1;
        w->sfxB[i3] = -1;
    }
    for (k4 = 0; k4 < 3; k4++) {
        u8 dup;

        do {
            v4 = fn_1_20E24() % 5;
            dup = 0;
            if (k4 > 0) {
                for (j4 = 0; j4 < k4; j4++) {
                    if (w->want[0][j4] == v4) {
                        dup = 1;
                    }
                }
            }
        } while (dup == 1);
        w->want[0][k4] = v4;
    }
    w->score[0] = 0;
    for (i5 = 1; i5 < 4; i5++) {
        for (j5 = 0; j5 < 3; j5++) {
            w->want[i5][j5] = w->want[0][j5];
        }
        w->score[i5] = 0;
    }
    for (i6 = 0; i6 < 4; i6++) {
        for (j6 = 0; j6 < 3; j6++) {
            w->want2[i6][j6] = w->want[i6][j6];
        }
    }
    for (i7 = 0; i7 < 4; i7++) {
        for (k7 = 0; k7 < 20; k7++) {
            sa7 = fn_1_20E24() % 3;
            sb7 = fn_1_20E24() % 3;
            st7 = w->want2[i7][sa7];
            w->want2[i7][sa7] = w->want2[i7][sb7];
            w->want2[i7][sb7] = st7;
        }
    }
    dA = w->modelA;
    (void)dA; /* MATCH HACK */
    if (dA != 0) {
        if (dA != 0) {
            fn_1_1D1B4(dA, -1);
        }
        fn_1_F210(dA);
    }
    dB = w->modelB;
    if (dB != 0) {
        if (dB != 0) {
            fn_1_1D1B4(dB, -1);
        }
        fn_1_F210(dB);
    }
    st = lbl_1_data_284;
    w->state = st;
    fn_1_1D1B4(&l[1], -1);
    fn_1_1D1B4(&l[0], -1);
    return w;
}

/* Reel init: model setup, parks it at the origin with no spin. */
void fn_1_5E24(M782WHEEL *w, M782REEL *r, s32 idx)
{
    fn_1_1D234(r->model, 1);
    fn_1_1D590(r->model, 2);
    fn_1_1D5C8(r->model, lbl_1_rodata_148[idx]);
    r->pos.x = 0.0f;
    r->pos.y = 0.0f;
    r->pos.z = 0.0f;
    r->rot = 0.0f;
    fn_1_1D31C(r->model, &r->pos);
    fn_1_1D43C(r->model, r->rot);
    r->spd = 0.0f;
    r->state = 0;
    r->wait = 0;
}

/* Wheel dtor. */
M782WHEEL *fn_1_5F04(M782WHEEL *w, s16 del)
{
    if (w != 0) {
        w->vtbl = lbl_1_data_2CC;
        fn_1_18550(&w->bc, -1);
        fn_1_19268(w, 0);
        if (w != 0) {
            lbl_1_bss_0 = 0;
        }
        if (del > 0) {
            fn_1_F210(w);
        }
    }
    return w;
}

/* Wheel per-frame: runs the state ptmf. */
void fn_1_5F8C(register M782WHEEL *w)
{
    if ((s32)fn_1_EFC8((M782PTMF *)&w->state) != 0) {
        asm {
            mr r3, w
            addi r12, w, 0x2F4
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_5FD4(void)
{
}

#pragma dont_inline off
M782STAGE *M782_Stage(void)
{
    M782STAGE *s = lbl_1_bss_24;

    return s;
}

M782STAGE *M782_Inst(void)
{
    return lbl_1_bss_24;
}

M782STAGE *M782_StageR(void)
{
    return M782_Inst();
}

/* Stage singleton as the original has it: a base-typed instance getter wrapped by a casting one (lwz, mr, mr). */
void *M782_InstBase(void)
{
    return lbl_1_bss_24;
}

M782STAGE *M782_StageC(void)
{
    return (M782STAGE *)M782_InstBase();
}

M782REEL *M782_Reel(M782WHEEL *w, s32 idx, s32 isB)
{
    return isB == 0 ? &w->reelA[idx] : &w->reelB[idx];
}

M782SLOT *M782_SlotR(M782STAGE *st, s32 idx)
{
    M782SLOT **pp = fn_1_7874(&st->vecB, idx);

    return *pp;
}

/* Typed element access of the slot vector. */
M782SLOT **M782_SlotAt(M782VEC *v, s32 idx)
{
    return (M782SLOT **)fn_1_7874(v, idx);
}

M782SLOT *M782_SlotQ(M782VEC *v, s32 idx)
{
    return *M782_SlotAt(v, idx);
}

M782SLOT *M782_Slot(M782STAGE *st, s32 idx)
{
    M782SLOT **pp = fn_1_7874(&st->vecB, idx);
    M782SLOT *s = *pp;

    return s;
}

/* Typed element access of the player vector, and its dereferencing operator[]. */
M782PLAYER **M782_PlayerAt(M782VEC *v, s32 idx)
{
    return (M782PLAYER **)fn_1_7874(v, idx);
}

M782PLAYER *M782_PlayerQ(M782VEC *v, s32 idx)
{
    return *M782_PlayerAt(v, idx);
}

M782PLAYER *M782_Player(M782STAGE *st, s32 idx)
{
    M782PLAYER **pp = fn_1_7874(&st->vecA, idx);
    M782PLAYER *p = *pp;

    return p;
}

/* Start state: when the countdown ends, spin every reel, start the spots and the sounds. */
void fn_1_5FD8(M782WHEEL *w)
{
    M782STAGE *st;
    s32 i;
    M782REEL *ra;
    M782REEL *rb;
    M782SLOT *sl;

    if ((w->cnt -= 1) <= 0) {
        st = M782_StageC();
        for (i = 0; i < 4; i++) {
            ra = &w->reelA[i];
            rb = &w->reelB[i];

            ra->spd = 3.0f;
            ra->state = 1;
            rb->spd = 3.0f;
            rb->state = 1;
            sl = M782_SlotQ(&st->vecB, i);
            fn_1_5228(sl, 0);
            fn_1_5228(sl, 1);
            w->sfxA[i] = HuAudFXPlay(lbl_1_rodata_180[0]);
            w->sfxB[i] = HuAudFXPlay(lbl_1_rodata_180[1]);
        }
        HuAudFXPlay(lbl_1_rodata_180[4]);
        HuAudFXPlay(lbl_1_rodata_180[6]);
        {
            s32 j;

            for (j = 0; j < 8; j++) {
                M782PLAYER *p;

                p = M782_PlayerQ(&st->vecA, j);
                fn_1_88CC(p);
            }
        }
        {
            M782PTMF tmp = lbl_1_data_290;

            w->state = tmp;
        }
    }
}
#pragma dont_inline on

/* Playing state: steps every reel pair and checks the stop. */
void fn_1_6280(M782WHEEL *w)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        M782REEL *ra = &w->reelA[i];
        M782REEL *rb = &w->reelB[i];

        fn_1_6338(w, ra, i, 0);
        fn_1_6338(w, rb, i, 1);
        if (ra->state == 0 && rb->state == 0) {
            fn_1_6524(w, i);
        }
    }
}

/* Steps one reel: spin up, slow down onto the goal (and stop its sound), then set the model angle. */
void fn_1_6338(M782WHEEL *w, M782REEL *r, s32 idx, s32 isB)
{
    switch (r->state) {
    case 2:
        if (r->rot > r->goal - 60.0) {
            r->spd = r->spd - 0.07583333651224772;
            if (r->spd < 0.08333333333333333) {
                r->spd = 0.083333336f;
            }
        }
        if (r->rot >= r->goal) {
            r->spd = 0.0f;
            r->rot = fmod(r->goal, 360.0);
            r->state = 0;
            r->wait = 30;
            if (isB == 0) {
                HuAudFXStop(w->sfxA[idx]);
            } else {
                HuAudFXStop(w->sfxB[idx]);
            }
        }
        r->rot = r->rot + r->spd;
        break;
    case 1:
        r->rot = r->rot + r->spd;
        if (r->rot >= 360.0f) {
            r->rot = r->rot - 360.0f;
        }
        break;
    }
    if (r->wait > 0) {
        r->wait = r->wait - 1;
    }
    if (isB == 0) {
        fn_1_1D43C(r->model, r->rot);
    } else {
        fn_1_1D43C(r->model, 360.0f - r->rot);
    }
}

#pragma dont_inline off
/* Both reels of slot idx are stopped: compare the symbols they show, tick off a wanted symbol on a match. */
void fn_1_6524(M782WHEEL *w, s32 idx)
{
    M782REEL *ra;
    M782REEL *rb;
    u8 hit;
    s32 ia;
    s32 ib;
    s32 j;

    if (w->active[idx] != 0 && w->locked == 0 && !fn_1_EFF8(&w->state, &lbl_1_data_29C)) {
        w->active[idx] = 0;
        ra = &w->reelA[idx];
        rb = &w->reelB[idx];
        hit = 0;
        ia = (s32)(ra->rot / 72.0f);
        ib = (s32)(fmod(360.0f - rb->rot, 360.0) / 72.0);
        if (ra->sym[ia] == rb->sym[ib]) {
            for (j = 0; j < 3; j++) {
                if (w->want[idx][j] == ra->sym[ia]) {
                    M782STAGE *st = M782_StageC();
                    M782SLOT *sl = M782_SlotQ(&st->vecB, idx);

                    HuSprAttrReset(sl->grp, j, 1);
                    HuSprAttrReset(sl->grp, j, 4);
                    HuSprAttrSet(sl->grp, j + 3, 1);
                    HuSprAttrSet(sl->grp, j + 3, 4);
                    w->want[idx][j] = -1;
                    hit = 1;
                    ra->wait = 0x78;
                    rb->wait = 0x78;
                    if (idx == 0 || idx == 2) {
                        HuAudFXPlay(lbl_1_rodata_180[2]);
                    } else {
                        HuAudFXPlay(lbl_1_rodata_180[3]);
                    }
                    break;
                }
            }
        }
        if (hit == 1) {
            w->score[idx]++;
            fn_1_13DB4(1, 2, &idx, 0.0f);
        }
    }
}

/* Wheel key 0 handler: builds the 6 sprites of each of the 4 slots from the wanted symbols. */
void fn_1_67B0(M782WHEEL *w)
{
    M782STAGE *st = M782_StageC();
    s32 i;
    s32 j;
    s32 ids[3];
    M782PTMF tmp;

    for (i = 0; i < 4; i++) {
        M782SLOT *s = M782_SlotQ(&st->vecB, i);

        for (j = 0; j < 3; j++) {
            ids[j] = w->want[i][j];
        }
        fn_1_4BD8(s, ids);
    }
    tmp = lbl_1_data_2A8;
    w->state = tmp;
}

/* Wheel key 2 handler: arms every reel pair and switches to the update state. */
void fn_1_6B70(M782WHEEL *w)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        w->active[i] = 1;
    }
    {
        M782PTMF tmp = lbl_1_data_2B4;

        w->state = tmp;
    }
}

/* Wheel key 3 handler: picks (at random) one slot that reached 3 as the winner and flags its two players. */
void fn_1_6BDC(M782WHEEL *w)
{
    s32 order[4] = { -1, -1, -1, -1 };
    s32 i;
    s32 k;
    s32 j;

    for (i = 0; i < 4; i++) {
        if (w->score[i] >= 3) {
            order[i] = i;
        }
    }
    for (k = 0; k < 20; k++) {
        s32 a = fn_1_20E24() % 4;
        s32 b = fn_1_20E24() % 4;
        s32 t = order[a];

        order[a] = order[b];
        order[b] = t;
    }
    for (j = 0; j < 4; j++) {
        if (order[j] != -1) {
            M782STAGE *st = M782_StageC();
            M782PLAYER *p;

            p = M782_PlayerQ(&st->vecA, order[j] * 2);
            p->win = 1;
            p = M782_PlayerQ(&st->vecA, order[j] * 2 + 1);
            p->win = 1;
            break;
        }
    }
    w->locked = 1;
}

/* Per-frame reel start: after the wait, an idle reel starts spinning, a spinning one gets its goal (next
 * multiple of 72 after a full turn) and starts to slow down. */
void fn_1_6DA0(M782WHEEL *w, s32 idx, s32 isB)
{
    M782REEL *r = isB == 0 ? &w->reelA[idx] : &w->reelB[idx];
    M782SLOT *sl;
    M782STAGE *st;
    s32 n;
    f32 g;

    if (!fn_1_EFF8(&w->state, &lbl_1_data_2C0) && r->wait <= 0) {
        st = M782_StageC();
        sl = M782_SlotQ(&st->vecB, idx);
        switch (r->state) {
        case 1:
            n = (s32)(0.5 + r->rot / 72.0f);
            g = n * 72;
            r->goal = 360.0f + g;
            r->state = 2;
            if (isB == 0) {
                M782_SpotGo(sl->spotA);
            } else {
                M782_SpotGo(sl->spotB);
            }
            break;
        case 0:
            r->spd = 3.0f;
            r->state = 1;
            r->wait = 30;
            w->active[idx] = 1;
            if (isB == 0) {
                M782_SpotGo(sl->spotA);
            } else {
                M782_SpotGo(sl->spotB);
            }
            if (isB == 0) {
                w->sfxA[idx] = HuAudFXPlay(lbl_1_rodata_180[0]);
            } else {
                w->sfxB[idx] = HuAudFXPlay(lbl_1_rodata_180[1]);
            }
            break;
        }
    }
}

#pragma dont_inline on

/* Any slot with 3 points? */
u8 fn_1_71A0(M782WHEEL *w)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (w->score[i] == 3) {
            return 1;
        }
    }
    return 0;
}

/* Reel state of slot idx (side isB). */
s32 fn_1_71E8(M782WHEEL *w, s32 idx, s32 isB)
{
    M782REEL *r = isB == 0 ? &w->reelA[idx] : &w->reelB[idx];

    return r->state;
}

/* Copies the 5 face symbols of the reel to out. */
void fn_1_7230(M782WHEEL *w, s32 idx, s32 isB, s32 *out)
{
    M782REEL *r = isB == 0 ? &w->reelA[idx] : &w->reelB[idx];
    s32 i;

    for (i = 0; i < 5; i++) {
        out[i] = r->sym[i];
    }
}

/* Copies the 3 shuffled wanted symbols of slot idx to out. */
void fn_1_72A4(M782WHEEL *w, s32 idx, s32 *out)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        out[i] = w->want2[idx][i];
    }
}

/* Face index (0..4) the reel currently shows. */
s32 fn_1_72E8(M782WHEEL *w, s32 idx, s32 isB)
{
    M782REEL *r = isB == 0 ? &w->reelA[idx] : &w->reelB[idx];
    s32 n;

    if (isB == 0) {
        n = (s32)(0.5 + w->reelA[idx].rot / 72.0f);
    } else {
        n = (s32)(0.5 + (360.0f - w->reelB[idx].rot) / 72.0f);
    }
    n = n % 5;
    return n;
}

/* Is the reel free to be started (no wait left, not slowing down)? */
s32 fn_1_73DC(M782WHEEL *w, s32 idx, s32 isB)
{
    s32 ret = 1;
    M782REEL *r = isB == 0 ? &w->reelA[idx] : &w->reelB[idx];

    if (r->wait > 0) {
        ret = 0;
    }
    if (r->state == 2) {
        ret = 0;
    }
    return ret;
}

/* Deletes the panel object held in the first member, then itself. */
typedef struct M701CtrlHolder_s {
    struct M701Ctrl_s *ctrl;
} M782CTRLHOLDER;

#pragma cplusplus on
class M782CtrlV {
public:
    virtual ~M782CtrlV();
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma auto_inline off

#pragma cplusplus on
extern "C" M782CTRLHOLDER * fn_1_7450(M782CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M782CtrlV *)self->ctrl;
        if (del > 0) {
            fn_1_F210(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma auto_inline reset
#pragma dont_inline on

M782MODEL *fn_1_74CC(M782MODEL *m, s16 del)
{
    if (m != 0) {
        fn_1_1D1B4(m, -1);
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}

M782WHEEL *fn_1_7524(M782WHEEL *w, s16 del)
{
    if (w != 0) {
        lbl_1_bss_0 = 0;
        if (del > 0) {
            fn_1_F210(w);
        }
    }
    return w;
}

/* Functor templates for the three handler types of the wheel / slot (vtbls data_31C, data_32C, data_33C). */
void fn_1_7580(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *p = fn_1_F110(0x14);

    if (p != 0) {
        M782FUNCTOR *f = p;
        M782FUNCTOR *t;

        f->vtbl = lbl_1_data_A0;
        f->vtbl = lbl_1_data_33C;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_18690(b, p, key);
}

void fn_1_7630(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *p = fn_1_F110(0x14);

    if (p != 0) {
        M782FUNCTOR *f = p;
        M782FUNCTOR *t;

        f->vtbl = lbl_1_data_A0;
        f->vtbl = lbl_1_data_32C;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_18690(b, p, key);
}

void fn_1_76E0(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *p = fn_1_F110(0x14);

    if (p != 0) {
        M782FUNCTOR *f = p;
        M782FUNCTOR *t;

        f->vtbl = lbl_1_data_A0;
        f->vtbl = lbl_1_data_31C;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_18690(b, p, key);
}

/* Functor calls: (obj->*mfn)(arg). */
void fn_1_7790(register M782FUNCTOR *fp, register void *ap)
{
    register M782FUNCTOR *f = fp;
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

void fn_1_77DC(register M782FUNCTOR *fp, register void *ap)
{
    register M782FUNCTOR *f = fp;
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

void fn_1_7828(register M782FUNCTOR *fp, register void *ap)
{
    register M782FUNCTOR *f = fp;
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

/* vector::at: aborts on an out of range index, returns the element address. */
void *fn_1_7874(M782VEC *v, u32 idx)
{
    void **p;

    if (idx >= v->count) {
        fprintf(__files + 0xA0, lbl_1_data_2FC);
        fn_800F6464();
    }
    p = &v->data;
    return (u8 *)*p + idx * 4;
}

/* Functor dtors (vtbl data_31C / data_32C / data_33C, then the base data_A0). */
M782FUNCTOR *fn_1_78EC(M782FUNCTOR *f, s16 del)
{
    if (f != 0) {
        f->vtbl = lbl_1_data_31C;
        if (f != 0) {
            f->vtbl = lbl_1_data_A0;
        }
        if (del > 0) {
            fn_1_F210(f);
        }
    }
    return f;
}

M782FUNCTOR *fn_1_7958(M782FUNCTOR *f, s16 del)
{
    if (f != 0) {
        f->vtbl = lbl_1_data_32C;
        if (f != 0) {
            f->vtbl = lbl_1_data_A0;
        }
        if (del > 0) {
            fn_1_F210(f);
        }
    }
    return f;
}

M782FUNCTOR *fn_1_79C4(M782FUNCTOR *f, s16 del)
{
    if (f != 0) {
        f->vtbl = lbl_1_data_33C;
        if (f != 0) {
            f->vtbl = lbl_1_data_A0;
        }
        if (del > 0) {
            fn_1_F210(f);
        }
    }
    return f;
}

#pragma dont_inline off
/* Controller factory for player slot: COM controller for COM players, human controller otherwise. */
M782CTL *fn_1_7A30(M782PLAYER *p, s32 team, s32 unused, s32 slot)
{
    M782COM *com;
    M782CTL *ctl;
    s32 t;

    if (GwPlayerConf[slot].iscom != 0) {
        p->isCom = 1;
        t = team & 1;
        com = fn_1_F110(0x64);
        if (com != 0) {
            com = fn_1_1F4(com, p, GwPlayerConf[slot].dif, t);
        }
        return (M782CTL *)com;
    } else {
        ctl = fn_1_F110(0x14);
        if (ctl != 0) {
            ctl = fn_1_BC(ctl, p);
        }
        return ctl;
    }
}
#pragma dont_inline on

/* ---- Slice 0x7B00-0xA7E8: player objects, sort helpers, viewport helpers ---- */

static void * lbl_1_data_3E0[4];
static void * lbl_1_data_3F0[4];
static M782PTMF lbl_1_data_350;
static M782PTMF lbl_1_data_35C;
static M782PTMF lbl_1_data_368;
static M782PTMF lbl_1_data_374;
static M782PTMF lbl_1_data_380;
static M782PTMF lbl_1_data_38C;
static M782PTMF lbl_1_data_398;
static M782PTMF lbl_1_data_3A4;
static M782PTMF lbl_1_data_3B0;
static M782PTMF lbl_1_data_3BC;
static M782PTMF lbl_1_data_3C8;
static M782PTMF lbl_1_data_3D4;
static const u16 lbl_1_rodata_2A8[4];
static const s32 lbl_1_rodata_2B0[6];
static s32 lbl_1_bss_50;
static s32 lbl_1_bss_54;
static s32 lbl_1_bss_58;
static s32 lbl_1_bss_60;
static s8 lbl_1_bss_64;

extern void *fn_1_1F8F0(void *chr, s32 slot, s32 arg);
extern void *fn_1_1F958(void *chr, s16 del);
extern s32 fn_1_1FA20(void *chr);
extern void fn_1_11F9C(struct M782Char_s *c, u32 *keys, s32 n);
extern void fn_1_1E358(M782MODEL *m, f32 speed, u8 flag);
extern void fn_1_12124(void *model, s32 anim, f32 a, f32 b, u32 flags);
extern void fn_1_1C594(s32 slot);

void fn_1_81D8(M782PLAYER *p, u32 anim, u8 loop, f32 blend);
void fn_1_89D0(M782BCAST *b, M782BOUND *bound, s32 key);

/* Player (board object) ctor: char + model, controller (COM or human), event handlers. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" M782PLAYER *fn_1_7B00(M782PLAYER *p, s32 idx, s32 slot)
{
    s32 t;
    M782MODEL *m;
    M782COM *com;
    M782CTL *ctl;
    M782MODEL *m2;
    M782CTL *newCtl;
    M782CTL *made;
    M782BOUND d1;
    M782PTMF c1;
    M782PTMF a1;
    M782PTMF *pc1;
    register M782PTMF *pd1;
    M782BOUND *q11;
    M782BOUND *volatile q21;
    M782BOUND d2;
    M782PTMF c2;
    M782PTMF a2;
    M782PTMF *pc2;
    register M782PTMF *pd2;
    M782BOUND *q12;
    M782BOUND *volatile q22;
    M782BOUND d3;
    M782PTMF c3;
    M782PTMF a3;
    M782PTMF *pc3;
    register M782PTMF *pd3;
    M782BOUND *q13;
    M782BOUND *volatile q23;
    M782BOUND d4;
    M782PTMF c4;
    M782PTMF a4;
    M782PTMF *pc4;
    register M782PTMF *pd4;
    M782BOUND *q14;
    M782BOUND *volatile q24;
    M782BOUND d5;
    M782PTMF c5;
    M782PTMF a5;
    M782PTMF *pc5;
    register M782PTMF *pd5;
    M782BOUND *q15;
    M782BOUND *volatile q25;
    M782PTMF st;
    M782PTMF b1;
    M782PTMF b2;
    M782PTMF b3;
    M782PTMF b4;
    M782PTMF b5;

    fn_1_1918C(p, 3);
    fn_1_1F8F0(&p->chr, slot, 4);
    p->vtbl = lbl_1_data_3E0;
    p->slot = slot;
    p->team = idx / 2;
    p->idx = idx;
    p->anim = -1;
    p->win = 0;
    p->isCom = 0;
    p->ctl = 0;
    fn_1_184BC(&p->bcA, 0);
    fn_1_184BC(&p->bcB, 1);
    M782_ADDW(1, &p->bcA, lbl_1_data_350, 0, p, fn_1_89D0)
    M782_ADDW(2, &p->bcA, lbl_1_data_35C, 2, p, fn_1_89D0)
    M782_ADDW(3, &p->bcA, lbl_1_data_368, 3, p, fn_1_89D0)
    M782_ADDW(4, &p->bcA, lbl_1_data_374, 4, p, fn_1_89D0)
    M782_ADDW(5, &p->bcB, lbl_1_data_380, 2, p, fn_1_89D0)
    p->motion = fn_1_1FA20(&p->chr);
    m = (M782MODEL *)p;
    if (m != 0) {
        m = &((M782PLAYER *)m)->model;
    }
    m2 = m;
    {
        s16 t1 = (s16)m2->id;
        s16 t2 = t1;

        p->modelId = t2;
    }
    fn_1_11F9C((struct M782Char_s *)&p->model, (u32 *)lbl_1_rodata_2B0, 6);
    CharMotionDataClose(p->motion);
    /* MATCH HACK */
    if (GwPlayerConf[slot].iscom != 0) {
        p->isCom = 1;
        t = idx & 1;
        com = (M782COM *)fn_1_F110(0x64);
        if (com != 0) {
            com = fn_1_1F4(com, p, GwPlayerConf[slot].dif, t);
        }
        made = (M782CTL *)com;
    } else {
        ctl = (M782CTL *)fn_1_F110(0x14);
        if (ctl != 0) {
            ctl = fn_1_BC(ctl, p);
        }
        made = ctl;
    }
    newCtl = made;
    if (p->ctl != newCtl) {
        delete (M782VObj *)p->ctl;
        p->ctl = newCtl;
    }
    if ((idx & 1) == 0) {
        p->pos.x = -338.0f;
        p->pos.y = -180.0f;
        p->pos.z = 70.0f;
        p->rot = 30.0f;
    } else {
        p->pos.x = 338.0f;
        p->pos.y = -41.0f;
        p->pos.z = 70.0f;
        p->rot = -30.0f;
    }
    p->timer = 30;
    fn_1_1D31C(&p->model, &p->pos);
    fn_1_1D43C(&p->model, p->rot);
    fn_1_1D5C8(&p->model, lbl_1_rodata_2A8[p->team]);
    Hu3DModelLayerSet(p->modelId, 4);
    fn_1_81D8(p, 0xB00000, 1, 8.0f);
    st = lbl_1_data_38C;
    p->state = st;
    return p;
}
#pragma cplusplus reset
#pragma dont_inline on

/* Player dtor. */
#pragma cplusplus on
extern "C" M782PLAYER *fn_1_8114(M782PLAYER *p, s16 del)
{
    if (p != 0) {
        p->vtbl = lbl_1_data_3E0;
        fn_1_18550(&p->bcB, -1);
        fn_1_18550(&p->bcA, -1);
        if (&p->ctl != 0) {
            delete (M782VObj *)p->ctl;
        }
        fn_1_1F958(&p->chr, 0);
        fn_1_19268(p, 0);
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}
#pragma cplusplus reset

/* Switches the player animation (no-op when it is already playing). */
void fn_1_81D8(M782PLAYER *p, u32 anim, u8 loop, f32 blend)
{
    s32 flags;

    if (p->anim != anim) {
        if (loop) {
            flags = 0x40000001;
        } else {
            flags = 0;
        }
        fn_1_12124(&p->model, anim, 8.0f, 0.0f, flags);
        p->anim = anim;
    }
}

/* Player vfunc 3 (per frame): runs the state, loops the finished animations, updates the model. */
#pragma cplusplus on
extern "C" void fn_1_826C(M782PLAYER *p)
{
    if (fn_1_EFC8(&p->state)) {
        (((M782Cls *)p)->*(*(M782PMF *)&p->state))();
    }
    if (p->anim == 0xAA004C || p->anim == 0xB0001D) {
        if (CharMotionEndCheck(p->motion)) {
            fn_1_1E358(&p->model, 1.0f, 1);
            if (p->anim != 0xAA009E) {
                fn_1_12124(&p->model, 0xAA009E, 8.0f, 0.0f, 0x40000001);
                p->anim = 0xAA009E;
            }
        }
    }
    fn_1_1D43C(&p->model, p->rot);
    fn_1_1D31C(&p->model, &p->pos);
}
#pragma cplusplus reset

void fn_1_8364(void)
{
}

/* State data_3BC: counts down, then idles. */
void fn_1_8368(M782PLAYER *p)
{
    if (--p->timer <= 0) {
        if (p->anim != 0xAA009E) {
            fn_1_12124(&p->model, 0xAA009E, 8.0f, 0.0f, 0x40000001);
            p->anim = 0xAA009E;
        }
        {
            M782PTMF t = lbl_1_data_398;

            p->state = t;
        }
    }
}

/* State data_3C8: reads the controller, a press on this side's button hits the wheel. */
void fn_1_8428(M782PLAYER *p)
{
    M782CTL *ctl = p->ctl;
    M782CTL *c = ctl;
    s32 side;
    u8 btn;
    void *w;
    void *w2;
    void *w3;

    fn_1_6C(c);
    side = p->idx & 1;
    if (side == 0) {
        btn = c->btn[0];
    } else {
        btn = c->btn[1];
    }
    if (btn == 1) {
        w = lbl_1_bss_0;
        w2 = w;
        w3 = w2;
        if ((u8)fn_1_73DC(w3, p->team, side) != 0) {
            fn_1_88CC(p);
        }
        fn_1_6DA0(w3, p->team, side);
    }
}

/* State data_3D4: waits for the swing animation to end. */
void fn_1_84D8(M782PLAYER *p)
{
    if (p->anim == 0xB0001D) {
        if (CharMotionEndCheck(p->motion)) {
            fn_1_1E358(&p->model, 1.0f, 1);
            if (p->anim != 0xB00000) {
                fn_1_12124(&p->model, 0xB00000, 8.0f, 0.0f, 0x40000001);
                p->anim = 0xB00000;
            }
            {
                M782PTMF t = lbl_1_data_3A4;

                p->state = t;
            }
        }
    } else {
        fn_1_1E358(&p->model, 1.0f, 1);
        if (p->anim != 0xB00000) {
            fn_1_12124(&p->model, 0xB00000, 8.0f, 0.0f, 0x40000001);
            p->anim = 0xB00000;
        }
        {
            M782PTMF t = lbl_1_data_3B0;

            p->state = t;
        }
    }
}

/* Handlers that only switch the state ptmf (keys 0, 2, 3 of the broadcaster). */
void fn_1_8650(M782PLAYER *p)
{
    M782PTMF t = lbl_1_data_3BC;

    p->state = t;
}

void fn_1_8694(M782PLAYER *p)
{
    M782PTMF t = lbl_1_data_3C8;

    p->state = t;
}

void fn_1_86D8(M782PLAYER *p)
{
    M782PTMF t = lbl_1_data_3D4;

    p->state = t;
}

/* Round end for this player: winners (win flag) cheer and are added to the result list, others lose. */
void fn_1_871C(M782PLAYER *p)
{
    if (p->win != 0) {
        fn_1_1E358(&p->model, 1.0f, 1);
        if (p->anim != 0xB0002A) {
            fn_1_12124(&p->model, 0xB0002A, 8.0f, 0.0f, 0);
            p->anim = 0xB0002A;
        }
        fn_1_1C594(p->slot);
    } else {
        fn_1_1E358(&p->model, 1.0f, 1);
        if (p->anim != 0xAA0031) {
            fn_1_12124(&p->model, 0xAA0031, 8.0f, 0.0f, 0);
            p->anim = 0xAA0031;
        }
    }
}

/* Slot scored (bcB key 2): the player of that team cheers. */
void fn_1_881C(M782PLAYER *p, M782EVENT *ev)
{
    s32 id = *ev->id;

    if (id == p->team) {
        fn_1_1E358(&p->model, 1.0f, 1);
        if (p->anim != 0xB0001D) {
            fn_1_12124(&p->model, 0xB0001D, 8.0f, 0.0f, 0);
            p->anim = 0xB0001D;
        }
    }
}

/* Plays the press animation. */
void fn_1_88CC(M782PLAYER *p)
{
    fn_1_1E358(&p->model, 1.0f, 1);
    if (p->anim != 0xAA004C) {
        fn_1_12124(&p->model, 0xAA004C, 8.0f, 0.0f, 0);
        p->anim = 0xAA004C;
    }
}

/* Deletes the panel object held in the first member, then itself (twin of fn_1_7450). */
#pragma dont_inline off
#pragma auto_inline off

#pragma cplusplus on
extern "C" M782CTRLHOLDER * fn_1_8954(M782CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M782CtrlV *)self->ctrl;
        if (del > 0) {
            fn_1_F210(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma auto_inline reset
#pragma dont_inline on

/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_89D0(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *p = fn_1_F110(0x14);

    if (p != 0) {
        M782FUNCTOR *f = p;
        M782FUNCTOR *t;

        f->vtbl = lbl_1_data_A0;
        f->vtbl = lbl_1_data_3F0;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_18690(b, p, key);
}

M782FUNCTOR *fn_1_8A80(M782FUNCTOR *f, s16 del)
{
    if (f != 0) {
        f->vtbl = lbl_1_data_3F0;
        if (f != 0) {
            f->vtbl = lbl_1_data_A0;
        }
        if (del > 0) {
            fn_1_F210(f);
        }
    }
    return f;
}

void fn_1_8AEC(register M782FUNCTOR *fp, register void *ap)
{
    register M782FUNCTOR *f = fp;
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

/* Frame constants (2 s, 3.5 s, 3.5 s), static constructor like fn_1_2FE0. */
void fn_1_8B38(void)
{
    lbl_1_bss_50 = fn_1_232C(2);
    lbl_1_bss_54 = (s32)fn_1_2318(3.5);
    lbl_1_bss_58 = (s32)fn_1_2318(3.5);
}

/* ---- Ranking: sort the player slots by team group (key = slot | grp << 16), then keep the slot ---- */

/* Comparator functor: compares against the pivot the pointer refers to. */
typedef struct M782Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M782CMP;

void fn_1_8FBC(s32 *first, s32 *last);
void fn_1_9220(s32 *a, s32 *b, s32 *c);
s32 *fn_1_9310(s32 *first, s32 *last, M782CMP *cmp);
s32 *fn_1_963C(s32 *first, s32 *last, M782CMP *cmp);
void fn_1_9A24(s32 *first, s32 *last);

void fn_1_8BB8(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_8FBC(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* Same for the 4 players, keeps the first 2. */
void fn_1_8C6C(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_8FBC(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* Same, keeps all 4 (two identical copies). */
void fn_1_8D48(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_8FBC(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

void fn_1_8E24(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_8FBC(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Sorts all 8 board players in place (called by the world init to get the slot order). */
void fn_1_8F00(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_8FBC(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

#define M782_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_60. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_8FBC {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
inline void iter_swap(s32 *a, s32 *b)
{
    s32 saved = *a;
    *a = *b;
    *b = saved;
}
extern "C" void fn_1_9A24(s32 *first, s32 *last);
extern "C" void fn_1_9220(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_9310(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_963C(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_60;
extern "C" s8 lbl_1_bss_64;
extern "C" void fn_1_8FBC(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_9A24(first, last);
            return;
        }
        if (!lbl_1_bss_64) { /* the static sample offset is set on the first use */
            lbl_1_bss_60 = -4;
            lbl_1_bss_64 = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_60 % 5);
        if (++lbl_1_bss_60 >= 5) {
            lbl_1_bss_60 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_60 % cycle);
        if (++lbl_1_bss_60 >= 5) {
            lbl_1_bss_60 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_9220(left, right, pivot);
        sort_less before;
        left = fn_1_9310(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_963C(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_8FBC(first, left);
            first = left;
        } else {
            fn_1_8FBC(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_9220(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M782_SWAP(a, b);
        } else {
            if (*b < *a) {
                M782_SWAP(a, b);
            }
            if ((u8)ac) {
                M782_SWAP(b, c);
            } else {
                M782_SWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
u8 M782_Lt0(s32 *a, s32 *b)
{
    return *a < *b;
}

u8 M782_Lt1(M782CMP *c, s32 *a)
{
    return M782_Lt0(a, c->piv);
}

u8 M782_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

u8 M782_Gt1(M782CMP *c, s32 *a)
{
    return M782_Gt0(c->piv, a);
}

/* Partition with the predicate x < *piv. */
#pragma cplusplus on
namespace std {
namespace __fn_1_9310 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
struct random_access_tag {
    random_access_tag() {}
};
inline void iter_swap(s32 *a, s32 *b)
{
    swap(*a, *b);
}
template <class Predicate>
inline s32 *__partition_guarded(s32 *first, s32 *last, const Predicate &pred, random_access_tag)
{
    for (;;) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first < last) {
            iter_swap(first, last);
            ++first;
        } else {
            return first;
        }
    }
}
template <class Predicate> inline s32 *partition(s32 *first, s32 *last, const Predicate &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
extern "C" s32 *fn_1_9310(s32 *first, s32 *last, const before_pivot &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Same partition with the predicate !(*piv < x). */
#pragma cplusplus on
namespace std {
namespace __fn_1_963C {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
struct random_access_tag {
    random_access_tag() {}
};
inline void iter_swap(s32 *a, s32 *b)
{
    swap(*a, *b);
}
template <class Predicate>
inline s32 *__partition_guarded(s32 *first, s32 *last, const Predicate &pred, random_access_tag)
{
    for (;;) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first < last) {
            iter_swap(first, last);
            ++first;
        } else {
            return first;
        }
    }
}
template <class Predicate> inline s32 *partition(s32 *first, s32 *last, const Predicate &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
extern "C" s32 *fn_1_963C(s32 *first, s32 *last, const not_after_pivot &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

/* Selection sort. */
void fn_1_9A24(s32 *first, s32 *last)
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
                M782_SWAP(m3, first);
            }
            first++;
        }
    }
}

/* ---- Viewport / camera helpers ---- */

/* One entry per camera bit: the range a sound pans over. */
typedef struct M782View_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M782VIEW;

/* Value range lo..hi, distance range near..far. */
typedef struct M782Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M782RANGE;

static M782VIEW lbl_1_data_400[16];
static M782RANGE lbl_1_data_4C0;

#pragma dont_inline off
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_9AC4(u16 mask)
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

M782VIEW *fn_1_9B28(u16 mask)
{
    s32 i;
    M782VIEW *v;

    v = lbl_1_data_400;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_400;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_9B8C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M782VIEW *view)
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

/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_9CE0(f32 dist)
{
    M782RANGE *r = &lbl_1_data_4C0;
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
s16 fn_1_9DD4(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

void fn_1_9EC4(s32 id)
{
    HuAudFXPlay(id);
}

void fn_1_9EEC(s32 id)
{
    HuAudFXStop(id);
}

/* Sets the distance range table (data_4C0). */
void fn_1_9F14(s32 lo, s32 hi, f32 far, f32 near)
{
    M782RANGE *r = &lbl_1_data_4C0;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

void fn_1_9F40(void)
{
}

/* Sets the view entries of every camera bit in mask. */
void fn_1_9F44(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M782VIEW *v;
    s32 i;

    v = lbl_1_data_400;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */
void fn_1_9FA4(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_9F44(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_9F44(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_9F44(1, 0x30, 0x40, 0.59999996f);
        fn_1_9F44(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_9F44(5, 0x30, 0x40, 1.2f);
        fn_1_9F44(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_9F44(1, 0x30, 0x38, 0.29999998f);
        fn_1_9F44(2, 0x38, 0x40, 0.29999998f);
        fn_1_9F44(4, 0x40, 0x48, 0.29999998f);
        fn_1_9F44(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Pan value of a sound for a position seen by the cameras in mask. */
s32 fn_1_A3CC(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_9AC4(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_9CE0(PSVECMag(&d));
}

f32 M784_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M782VIEW *view)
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
s16 fn_1_A550(u16 mask, Vec *pos)
{
    M782VIEW *view = fn_1_9B28(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_9AC4(mask), view);
    return fn_1_9DD4(&out.x, (s32 *)view);
}

f32 M782_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M782VIEW *view)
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

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_A7E8(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M782VIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_9B28(mask);
    dist = M784_Proj(pos, &out, fn_1_9AC4(mask), view);
    *vol = (s16)fn_1_9CE0(dist);
    *pan = fn_1_9DD4(&out.x, (s32 *)view);
}

void fn_1_ABC8(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_A550(mask, pos));
}

void fn_1_AE88(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_A550(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_B150 {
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
extern "C" CameraSoundParam lbl_1_data_400[16];
extern "C" SoundVolumeCurve lbl_1_data_4C0;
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
    CameraSoundParam *param = lbl_1_data_400;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_400;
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
    SoundVolumeCurve *param = &lbl_1_data_4C0;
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
extern "C" void fn_1_B150(u16 mask, s32 id, const Vec *source)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_B548 {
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
extern "C" CameraSoundParam lbl_1_data_400[16];
extern "C" SoundVolumeCurve lbl_1_data_4C0;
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
    CameraSoundParam *param = lbl_1_data_400;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_400;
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
    SoundVolumeCurve *param = &lbl_1_data_4C0;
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
extern "C" void fn_1_B548(u16 mask, s32 id, const Vec *source, u16 delay)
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

s16 fn_1_B948(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_A550(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_BC18(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_A550(mask, pos));
}

s32 fn_1_BED8(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_9AC4(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_9CE0(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_C078(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_9AC4(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_9CE0(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_C210 {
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
extern "C" CameraSoundParam lbl_1_data_400[16];
extern "C" SoundVolumeCurve lbl_1_data_4C0;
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
    CameraSoundParam *param = lbl_1_data_400;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_400;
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
    SoundVolumeCurve *param = &lbl_1_data_4C0;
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
extern "C" void fn_1_C210(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
/* Camera / screen split helpers (screen is 640x480, viewport math in fn_1_CB34). */
static u16 lbl_1_data_4D0;
static s32 lbl_1_data_4D4;
static f32 lbl_1_data_4D8;
static f32 lbl_1_data_4DC[17];
static u16 lbl_1_bss_68;

extern void fn_1_CB34(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1);
extern void fn_1_D6F8(s32 *xs, s32 *ys, volatile s32 nx, volatile s32 ny);
extern f32 fn_1_D484(f32 h, f32 w);
extern void fn_1_D3B8(s32 on);
extern void fn_1_D430(u16 mask);
extern void fn_1_D450(u16 mask);
extern void fn_1_D474(f32 v);

s32 fn_1_C65C(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

#pragma dont_inline off
/* Remembers each camera's fov, then blanks and kills the cameras of mask. */
void fn_1_C694(u16 mask)
{
    u16 bit = 1;
    s32 i;
    f32 fov;
    f32 near;
    f32 far;

    for (i = 0; i < 16;) {
        if ((mask & bit) != 0) {
            Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
            if (fov > 0.0f) {
                lbl_1_data_4DC[i] = fov;
            }
        }
        i++;
        bit <<= 1;
    }
    Hu3DCameraViewportSet(mask, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, 0, 0, 0, 0);
    Hu3DCameraKill(mask);
}

/* Restores the saved fov of the cameras of mask (when they have none) and sets their aspect. */
void fn_1_C7B8(u16 mask, f32 aspect)
{
    u16 bit = 1;
    s32 i;
    f32 fov;
    f32 near;
    f32 far;

    for (i = 0; i < 16;) {
        if ((mask & bit) != 0) {
            Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
            if (fov <= 0.0f) {
                fov = lbl_1_data_4DC[i];
            }
            Hu3DCameraPerspectiveSet(bit, fov, near, far, aspect);
        }
        i++;
        bit <<= 1;
    }
}

/* Fits a 4:3 box: if the span a..b is too narrow for the height, widens it (returns the stored aspect). */
f32 fn_1_C884(f32 y0, f32 y1, f32 *a, f32 *b)
{
    f32 h = y1 - y0;
    f32 w = *b - *a;

    if (480.0f * h > 640.0f * w) {
        w = (480.0f * h) / 640.0f - w;
        *a = *a - w / 2;
        *b = *b + w / 2;
        return lbl_1_data_4D8;
    }
    return fn_1_D484(h, w);
}

/* max(0, m - a) */
static f32 M782_Under(f32 a, f32 m)
{
    f32 r;

    if (a < m) {
        r = m - a;
    } else {
        r = 0.0f;
    }
    return r;
}

/* max(0, b - limit) */
static f32 M782_Over(f32 b, f32 limit)
{
    f32 r;

    if (b > limit) {
        r = b - limit;
    } else {
        r = 0.0f;
    }
    return r;
}

static f32 M782_Max(f32 a, f32 b)
{
    f32 r;

    if (a > b) {
        r = a;
    } else {
        r = b;
    }
    return r;
}

static f32 M782_Clamp(f32 v, f32 lo, f32 hi)
{
    f32 r;
    f32 t;

    if (v < lo) {
        r = lo;
    } else {
        if (v > hi) {
            t = hi;
        } else {
            t = v;
        }
        r = t;
    }
    return r;
}

/* Moves the span a..b inside m..(total - m): pushes it back by the largest overshoot at either end. */
void fn_1_C998(f32 *a, f32 *b, f32 total, f32 m)
{
    f32 lo = *a;
    f32 hi = *b;
    f32 margin = m;
    f32 limit = total - m;
    f32 under = (lo < margin) ? (margin - lo) : 0.0f;
    f32 over = (hi > limit) ? (hi - limit) : 0.0f;
    f32 shift = (under > over) ? under : over;
    lo = ((lo < margin) ? margin : ((lo > limit) ? limit : lo)) - shift;
    hi = shift + ((hi < margin) ? margin : ((hi > limit) ? limit : hi));
    *a = lo;
    *b = hi;
}

#define M782_FIT(A, B, LO, HI)                                                                     \
    {                                                                                              \
        f32 x_ = (A);                                                                              \
        f32 y_ = (B);                                                                              \
        f32 lo_ = (LO);                                                                            \
        f32 hi_ = (HI);                                                                            \
        f32 under_ = M782_Under(x_, lo_);                                                          \
        f32 over_ = M782_Over(y_, hi_);                                                            \
        f32 shift_ = M782_Max(under_, over_);                                                      \
        x_ = M782_Clamp(x_, lo_, hi_) - shift_;                                                    \
        y_ = shift_ + M782_Clamp(y_, lo_, hi_);                                                    \
        (A) = x_;                                                                                  \
        (B) = y_;                                                                                  \
    }

/* Sets viewport and scissor of the cameras in mask to the box x0..x1, y0..y1 (640x480 screen).
 * An empty or off-screen box hides the cameras instead. Flags data_4D0 / bss_68 select the margin fit
 * and the 4:3 aspect fit. */
void fn_1_CB34(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1)
{
    f32 wf;
    f32 hf;
    f32 aspect;
    f32 x0f;
    f32 x1f;
    f32 y0f;
    f32 y1f;

    if (x1 <= x0 || y1 <= y0 || x1 <= 0 || y1 <= 0 || x0 >= 640 || y0 >= 480) {
        fn_1_C694(mask);
        return;
    }
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > 640) {
        x1 = 640;
    }
    if (y1 > 480) {
        y1 = 480;
    }
    wf = x1 - x0;
    hf = y1 - y0;
    x0f = x0;
    x1f = x1;
    y0f = y0;
    y1f = y1;
    aspect = lbl_1_data_4D8;
    if ((lbl_1_data_4D0 & mask) != 0) {
        fn_1_C998(&x0f, &x1f, 640.0f, 17.777779f);
        fn_1_C998(&y0f, &y1f, 480.0f, 40.0f);
    }
    if ((lbl_1_bss_68 & mask) != 0) {
        aspect = fn_1_C884(x0f, x1f, &y0f, &y1f);
    }
    Hu3DCameraViewportSet(mask, x0f, y0f, x1f - x0f, y1f - y0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, x0, y0, (u32)wf, (u32)hf);
    fn_1_C7B8(mask, aspect);
}
#pragma dont_inline on

void fn_1_D2B8(s32 mode)
{
    fn_1_D588(2);
    switch (mode) {
    case 0:
        fn_1_D3B8(1);
        fn_1_D474(2.057143f);
        fn_1_D430(1);
        fn_1_D450(2);
        break;
    case 1:
        fn_1_D3B8(1);
        fn_1_D474(0.6333333f);
        fn_1_D430(1);
        fn_1_D450(2);
        break;
    case 2:
        fn_1_D3B8(1);
        fn_1_D474(1.0857143f);
        fn_1_D430(1);
        fn_1_D450(14);
        break;
    case 3:
        fn_1_D3B8(0);
        fn_1_D474(0.3f);
        fn_1_D430(1);
        fn_1_D450(14);
        break;
    }
}

void fn_1_D3B8(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_data_4D0 = v;
}

void fn_1_D3F4(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_bss_68 = v;
}

void fn_1_D430(u16 mask)
{
    lbl_1_bss_68 |= mask;
}

void fn_1_D450(u16 mask)
{
    lbl_1_bss_68 &= ~mask;
}

void fn_1_D474(f32 v)
{
    lbl_1_data_4D8 = v;
}

f32 fn_1_D484(f32 h, f32 w)
{
    return (276480.0f * h) / (307200.0f * w);
}

/* Calls fn_1_CB34 for every cell of the (nx+1) x (ny+1) grid cut by the xs / ys split lines. */
void fn_1_D4AC(s32 *xs, s32 *ys, s32 nx, s32 ny)
{
    u16 mask = 1;
    s32 n = 0;
    s32 i;
    s32 j;
    s32 k;

    for (j = 0; j < ny; j++) {
        for (i = 0; i < nx; i++) {
            s32 x0 = xs[i * 2];
            s32 x1 = xs[i * 2 + 1];
            s32 y0 = ys[j * 2];
            s32 y1 = ys[j * 2 + 1];

            fn_1_CB34(mask, x0, x1, y0, y1);
            if (++n >= 16) {
                return;
            }
            mask <<= 1;
        }
    }
}

void fn_1_D588(s32 v)
{
    lbl_1_data_4D4 = v;
}

s32 fn_1_D598(void)
{
    return lbl_1_data_4D4;
}

typedef struct M782Zero_s {
    s32 v;
} M782ZERO;

void fn_1_D5A8(s32 x)
{
    M782ZERO zero = { 0 };

    fn_1_D6F8(&x, &zero.v, 1, 0);
}

void fn_1_D5EC(s32 y)
{
    M782ZERO zero = { 0 };

    fn_1_D6F8(&zero.v, &y, 0, 1);
}

void fn_1_D630(s32 w, s32 h)
{
    fn_1_D6F8(&w, &h, 1, 1);
}

void fn_1_D668(s32 *xs, s32 nx)
{
    M782ZERO zero = { 0 };

    fn_1_D6F8(xs, &zero.v, nx, 0);
}

#pragma dont_inline on
s32 fn_1_1C42C(MGGAME *game);
void fn_1_1CA44(void);
#pragma dont_inline off
/* Inlinable copy of fn_1_1C42C for the exit path. */
#pragma cplusplus on
/* C++ view of the game vtable (MGGAMEVTBL). */
class M782GameV {
public:
    virtual ~M782GameV() = 0;
    virtual void init(OMOBJMAN *objman) = 0;
    virtual void update() = 0;
    virtual void end() = 0;
};
static MGGAME *MgGameInstance()
{
    return lbl_1_bss_30;
}
/* Overlay return level: 1 unless the result window ran (MP6 MinigameCore::returnLevel). */
static s32 MgGameReturnLevel(MGGAME *game)
{
    if (lbl_1_bss_94 == 0) {
        return 1;
    }
    return game->result;
}

static s32 MgGameTick(MGGAME *game)
{
    s32 done;

    ((M782GameV *)game)->update();
    done = 0;
    if (game->timer > 0) {
        if (--game->timer == 0) {
            done = 1;
        }
    }
    (void)done; /* MATCH HACK */
    return done;
}
#pragma cplusplus reset
#pragma dont_inline on

void fn_1_1C498(OMOBJ *obj);
void fn_1_1C388(OMOBJ *obj);
#pragma dont_inline reset

MGGAME *fn_1_1C0FC(MGGAME *game)
{
    s32 i;

    lbl_1_bss_30 = game;
    game->vtbl = &lbl_1_data_1348.vtbl;
    game->timer = 0;
    game->result = 1;
    fn_1_223C4();
    for (i = 0; i < 8; i++) {
        game->players[i] = -1;
    }
    return game;
}

MGGAME *fn_1_1C180(MGGAME *game, s16 del)
{
    if (game != 0) {
        game->vtbl = &lbl_1_data_1348.vtbl;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            MGGAME *tmp = lbl_1_bss_30;
            MGGAME *t2 = tmp;
            MGGAME *cur = t2;
            s32 i;
            for (i = 0; i < 8; i++) {
                s32 idx = cur->players[i];
                if (idx >= 0 && !_CheckFlag(GAME_FLAG_NOREWARD)) {
                    GwPlayer[idx].mgCoinBonus = 10;
                }
            }
        }
        if (game != 0) {
            lbl_1_bss_30 = NULL;
        }
        if (del > 0) {
            fn_1_F210(game);
        }
    }
    return game;
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1C288 {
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
extern "C" void fn_1_1C388(OMOBJ *object);
extern "C" void fn_1_1C288(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, fn_1_1C388);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma cplusplus on
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void fn_1_1C30C(MGGAME * volatile game)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)game)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, fn_1_1C388);
}
#pragma cplusplus off


void fn_1_1C374(void)
{
    lbl_1_bss_95 = 1;
}

void fn_1_1C388(OMOBJ *obj)
{
    MGGAME *game2;
    MGGAME *game;

    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_1CA44();
        if (lbl_1_bss_95 == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_1C498;
    } else {
        game = lbl_1_bss_30;
        game2 = game;
        fn_1_1C42C(game2);
    }
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1C42C {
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
extern "C" void fn_1_1C42C(MinigameCore *self)
{
    self->updateGame();
    self->decrementMessageFrames();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma cplusplus on
extern "C" void fn_1_1C498(OMOBJ *obj)
{
    MGGAME *game = MgGameInstance();

    if (WipeCheckEnd()) {
        MgGameTick(game);
        return;
    }
    ((M782GameV *)game)->end();
    delete (M782GameV *)game;
    CharModelKill(-1);
    omOvlReturnEx(MgGameReturnLevel(game), 1);
}
#pragma cplusplus reset

void fn_1_1C594(s32 slot)
{
    s32 i;
    s32 *p;
    MGGAME *game;
    MGGAME *a;
    MGGAME *b;

    a = lbl_1_bss_30;
    b = a;
    game = b;
    p = game->players;

    for (i = 0; i < 8; i++) {
        if (p[i] < 0) {
            p[i] = slot;
            break;
        }
    }
}

s32 fn_1_1C608(s32 slot)
{
    s32 i;
    s32 *p;
    MGGAME *game;
    MGGAME *a;
    MGGAME *b;

    a = lbl_1_bss_30;
    b = a;
    game = b;
    p = game->players;

    for (i = 0; i < 8; i++) {
        if (slot == p[i]) {
            return 1;
        }
    }
    return 0;
}

void fn_1_1C67C(void)
{
    MGGAME *game;
    MGGAME *a;
    MGGAME *b;

    a = lbl_1_bss_30;
    b = a;
    game = b;

    game->mesId = GMesCreate(2, 0);
}

void fn_1_1C6DC(void)
{
    MGGAME *game;
    MGGAME *tmp;
    MGGAME *tmp2;

    tmp = lbl_1_bss_30;
    tmp2 = tmp;
    game = tmp2;
    game->mesId = GMesCreate(2, 1);
}

u8 fn_1_1C73C(void)
{
    MGGAME *game;
    MGGAME *a;
    MGGAME *b;
    u8 ret;
    s32 flag;

    a = lbl_1_bss_30;
    b = a;
    game = b;
    ret = 0;

    if (GMesStatGet(-1) == 0) {
        flag = game->timer <= 0;
        if ((u8)flag) {
            ret = 1;
        }
    }
    return ret;
}

/* Show the result window: players are ranked by their GwPlayerConf group (lower first). */
void fn_1_1C7B8(void)
{
    s32 *list;
    s32 n, j, m, i, k;
    MGGAME *game;
    s32 v;
    s32 tmp;
    MGGAME *a;
    MGGAME *b;
    s32 ids[8];

    a = lbl_1_bss_30;
    b = a;
    game = b;
    game->timer = lbl_1_bss_8C;
    list = game->players;
    for (n = 0; n < 8; n++) {
        if (list[n] < 0) {
            break;
        }
        list[n] |= GwPlayerConf[list[n]].grp << 16;
    }
    if (n == 0) {
        GMesCreate(2, 2);
        return;
    }
    for (i = 1; i < n; i++) {
        for (j = i; j >= 1 && list[j - 1] > list[j]; j--) {
            tmp = list[j - 1];
            list[j - 1] = list[j];
            list[j] = tmp;
        }
    }
    for (k = 0; k < n; k++) {
        list[k] &= 0xFFFF;
    }
    for (m = 0; m < 8; m++) {
        if (list[m] < 0) {
            v = -1;
        } else {
            v = GwPlayerConf[list[m]].charNo;
        }
        ids[m] = v;
    }
    GMesCreate(4, 3, ids[0], ids[1], ids[2], ids[3], ids[4], ids[5], ids[6], ids[7]);
}

void fn_1_1C998(s32 volatile record)
{
    if (!_CheckFlag(GAME_FLAG_NOREWARD)) {
        MGGAME *a = lbl_1_bss_30;
        MGGAME *b = a;
        MGGAME *game = b;

        game->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

void fn_1_1CA18(void)
{
    WipeCreate(1, 5, 60);
}

void fn_1_1CA44(void)
{
    WipeCreate(2, 0, 60);
}

void fn_1_1CA70(void)
{
    lbl_1_bss_94 = 1;
    omSysExitReq = 1;
}

void fn_1_1CA94(void)
{
}

void fn_1_1CA98(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        fn_1_22598(thread, 0);
    }
}

void fn_1_1CAF8(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        fn_1_22598(thread, 0);
    }
}

MGGAME *fn_1_1CB58(MGGAME *game, s16 del)
{
    if (game != 0) {
        lbl_1_bss_30 = 0;
        if (del > 0) {
            fn_1_F210(game);
        }
    }
    return game;
}

/* ---- Slice 0xD6B0-0x103CC: sprite cache (std::map<int, ANIMDATA *>), free-list heap, camera rig math ---- */
#pragma dont_inline on

static char lbl_1_data_520[27];
static char lbl_1_data_53B[29];
static char lbl_1_data_558[12];
static char lbl_1_data_564[8];
static char lbl_1_data_56C[20];
static const s32 lbl_1_rodata_E0;
static const s32 lbl_1_rodata_E4;
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);

/* Free-list heap behind operator new / delete (new.cpp). Blocks have a 0x20 byte header; size < 0 = in use. */
typedef struct M782Blk_s M782BLK;
struct M782Blk_s {
    /* 0x00 */ M782BLK *prev;
    /* 0x04 */ M782BLK *next;
    /* 0x08 */ M782BLK *nextFree;
    /* 0x0C */ s32 size;
    /* 0x10 */ u8 pad[0x10];
};

typedef struct M782Heap_s {
    /* 0x00 */ M782BLK *freeHead;
    /* 0x04 */ M782BLK *last;
    /* 0x08 */ s32 count;
} M782HEAP;

static M782HEAP *lbl_1_bss_78;
static const f32 lbl_1_rodata_468;
static const f32 lbl_1_rodata_46C;
static const f32 lbl_1_rodata_470[17];
static const f32 lbl_1_rodata_448;
static const f64 lbl_1_rodata_450;

/* Red-black tree node of the sprite cache; bit 0 of parent is the colour (1 = red). */
typedef struct M782Node_s M782NODE;
typedef struct M782Pair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ ANIMDATA *val;
} M782PAIR;

struct M782Node_s {
    /* 0x00 */ M782NODE *left;
    /* 0x04 */ M782NODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ M782PAIR pair;
};

/* The map object. `root` doubles as the header node: &root is end(), root is end()->left. */
typedef struct M782Map_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ M782NODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ M782NODE *begin;
} M782MAP;

/* Map iterator (std::map::iterator, by value). */
typedef struct M782Iter_s {
    /* 0x0 */ M782NODE *n;
} M782ITER;

static M782MAP *lbl_1_bss_70;

typedef struct M782Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M782LOOK;

/* Camera solver object (0x4C): result, view matrix, two vectors. Built by fn_1_1033C. */
typedef struct M782Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M782VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M782VEC b; /* f32[] sphere radii */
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
} M782SOLVE;

extern M782VEC *fn_1_11B74(M782VEC *vec, s16 del);
extern void fn_1_110D4(M782VEC *v, u32 n, s32 *valp);
extern void fn_1_10594(M782SOLVE *s, void *b);
extern void fn_1_10734(M782SOLVE *s);
extern void fn_1_10A0C(M782SOLVE *s);
extern void fn_1_10AE0(M782SOLVE *s, void *b);
extern void fn_1_10DF0(M782SOLVE *s, M782LOOK *look);
extern s32 fn_1_103CC(M782SOLVE *s, M782LOOK *look, M782VEC *arr);
extern void *fn_1_F55C(M782HEAP *h, u32 n);
extern void fn_1_F3BC(M782HEAP *h, void *p);
extern M782HEAP *fn_1_F36C(void *mem, s32 size);
extern void fn_1_EEFC(void);
extern M782NODE **fn_1_E0F8(M782NODE **out, M782MAP *m, s32 *key);
extern M782PAIR *fn_1_DFD0(M782MAP *m, s32 *key);
extern M782NODE *fn_1_E6B0(M782MAP *m, M782NODE *parent, u8 left, u8 upd, M782PAIR *pair);
extern void fn_1_E204(M782MAP *m, M782NODE *n);
extern void fn_1_E670(M782MAP *m, u8 *cmp, u8 *cmp2);
extern void fn_1_EE44(void *a);
extern void fn_1_EE48(void *a);
extern void fn_1_EE74(void *alloc, void *p);
extern void *fn_1_E664(M782MAP *m);
extern void *fn_1_E66C(void *a);
extern void fn_1_EE4C(void *alloc, void *p, s32 n);
extern void fn_1_EC58(M782NODE *x, M782NODE **root);
extern void fn_1_ED20(M782NODE *x, M782NODE **root);
extern void fn_1_E818(M782NODE *x, M782NODE *root);
extern void fn_1_F4A0(M782HEAP *h, M782BLK *blk);
extern void fn_1_F4E4(M782HEAP *h, void *volatile base, s32 size);
extern void *fn_1_F2D8(M782HEAP *h, M782BLK *blk, s32 size);
extern M782BLK *fn_1_F5C4(M782HEAP *h, s32 size);
extern void fn_1_FA00(M782LOOK *look, Vec *x, Vec *y, Vec *z);
extern void fn_1_FB64(M782LOOK *look, Vec *d);
extern void fn_1_1033C(M782SOLVE *s, M782LOOK *look, void *b, M782VEC *arr);

/* ---- 2D split grid helpers (D6F8 wrapper) ---- */

void fn_1_D6B0(s32 *ys, s32 ny)
{
    M782ZERO zero = { 0 };

    fn_1_D6F8(&zero.v, ys, 0, ny);
}

#pragma dont_inline off
void fn_1_D6F8(s32 *xs, s32 *ys, s32 nx, s32 ny)
{
    s32 xe[32];
    s32 ye[32];
    s32 i;
    s32 *px;
    s32 *py;
    s32 j;
    s32 k;
    s32 half;
    u16 bit;
    s32 rest;
    s32 cnt;

    half = lbl_1_data_4D4 / 2;
    rest = lbl_1_data_4D4 - half;
    px = xe;
    py = ye;
    *px++ = 0;
    for (i = 0; i < nx; i++) {
        *px++ = xs[i] - half;
        *px++ = rest + xs[i];
    }
    *px = 640;
    *py++ = 0;
    for (i = 0; i < ny; i++) {
        *py++ = ys[i] - half;
        *py++ = rest + ys[i];
    }
    *py = 480;
    bit = 1;
    cnt = 0;
    for (j = 0; j < ny + 1; j++) {
        for (k = 0; k < nx + 1; k++) {
            s32 y1;
            s32 y0;
            s32 x1;
            s32 x0;

            x0 = xe[k * 2];
            x1 = xe[k * 2 + 1];
            y0 = ye[j * 2];
            y1 = ye[j * 2 + 1];
            fn_1_CB34(bit, x0, x1, y0, y1);
            if (++cnt >= 16) {
                return;
            }
            bit <<= 1;
        }
    }
}
#pragma dont_inline on

/* ---- Sprite cache: lazily creates the map ---- */

void fn_1_D8C4(void)
{
    M782MAP *self;
    M782MAP *res;
    M782MAP *base;
    M782MAP *m = lbl_1_bss_70;

    if (m == 0) {
        M782MAP *n = fn_1_F110(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;

            lbl_1_bss_70 = self;
            base = self;
            fn_1_E670(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

M782MAP *fn_1_D944(M782MAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            M782NODE **r = &m->root;
            M782NODE **r1 = r;

            if (*r1 != 0) {
                M782NODE **q = &m->root;
                M782NODE **q1 = q;

                fn_1_E204(m, *q1);
            }
        }
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}

void fn_1_D9C8(void)
{
    M782MAP *t = lbl_1_bss_70;
    M782MAP *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                M782NODE **p = &m->root;
                M782NODE **p1 = p;

                if (*p1 != 0) {
                    M782NODE **q = &m->root;
                    M782NODE **q1 = q;

                    fn_1_E204(m, *q1);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_70 = NULL;
        }
        fn_1_F210(m);
    }
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
#pragma dont_inline off
static M782NODE **MapRoot(M782MAP *m)
{
    return &m->root;
}

static M782PAIR *MapDeref(M782ITER *it)
{
    return &it->n->pair;
}

ANIMDATA *fn_1_DA64(s32 id)
{
    M782MAP *m;
    ANIMDATA *anim;
    M782PAIR *pr;
    ANIMDATA **vp;
    M782NODE **er;
    M782MAP *a = lbl_1_bss_70;
    M782MAP *b = a;
    M782ITER cur;
    M782ITER it;
    M782ITER end;

    m = b;
    fn_1_E0F8(&it.n, m, &id);
    cur = it;
    er = MapRoot(m);
    end.n = (M782NODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = &fn_1_DFD0(m, &id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}
#pragma dont_inline on

void fn_1_DB24(void)
{
    M782MAP *self;
    M782MAP *res;
    M782MAP *base;
    M782MAP *m = lbl_1_bss_70;

    if (m == 0) {
        M782MAP *n = fn_1_F110(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;

            lbl_1_bss_70 = self;
            base = self;
            fn_1_E670(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

void fn_1_DBA4(void)
{
    M782MAP *t = lbl_1_bss_70;
    M782MAP *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                M782NODE **p = &m->root;
                M782NODE **p1 = p;

                if (*p1 != 0) {
                    M782NODE **q = &m->root;
                    M782NODE **q1 = q;

                    fn_1_E204(m, *q1);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_70 = NULL;
        }
        fn_1_F210(m);
    }
}

/* Preloads a list of sprite data numbers. */
#pragma dont_inline off
void fn_1_DC40(s32 *ids, s32 volatile count) /* MATCH HACK */
{
    s32 *end = ids + count;

    while (ids != end) {
        M782ITER e;
        M782ITER it;
        M782ITER cur;
        s32 k;
        M782MAP *m;
        M782MAP *m3;
        M782MAP *m2;
        M782MAP *em;
        M782NODE **er2;
        M782MAP *a;
        M782MAP *b;
        M782NODE **er;
        M782PAIR *pp;

        k = *ids++;
        a = lbl_1_bss_70;
        b = a;
        m = b;
        m2 = m;
        fn_1_E0F8(&it.n, m2, &k);
        cur = it;
        em = m;
        er = &em->root;
        er2 = er;
        e.n = (M782NODE *)er2;
        if (cur.n != e.n) {
            pp = &cur.n->pair;

            (void)pp;
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            ANIMDATA **vp;
            ANIMDATA **vp2;

            m3 = m;
            vp = &fn_1_DFD0(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
#pragma dont_inline on

#pragma dont_inline off
ANIMDATA *fn_1_DD30(s32 id)
{
    M782ITER end;
    M782ITER it;
    M782ITER cur;
    s32 k = id;
    ANIMDATA *anim;
    M782MAP *m;
    ANIMDATA *ret;
    M782PAIR *pp;
    ANIMDATA **vp2;
    M782MAP *m3;
    M782MAP *m2;
    M782MAP *e;
    M782NODE *en;

    {
        M782MAP *a = lbl_1_bss_70;
        M782MAP *b = a;

        m = b;
    }
    m2 = m;
    fn_1_E0F8(&it.n, m2, &k);
    cur = it;
    e = m;
    {
        M782NODE **er = &e->root;

        en = (M782NODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = &fn_1_DFD0(m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}
#pragma dont_inline on

/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_DE0C {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_E0F8(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_DFD0(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_E0F8(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_DFD0(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_70;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_70;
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
extern "C" void fn_1_DE0C(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

M782MAP *fn_1_DF54(M782MAP *m, s16 del)
{
    if (m != 0) {
        M782NODE **r = &m->root;
        M782NODE **r1 = r;

        if (*r1 != 0) {
            M782NODE **q = &m->root;
            M782NODE **q1 = q;

            fn_1_E204(m, *q1);
        }
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}

/* Key comparator (std::less<int>). */
#pragma dont_inline off
static u8 M782_Less(u8 *self, s32 a, s32 b)
{
    return a < b;
}
#pragma dont_inline on

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
/* std::less through a spilled `this` (as MapLess). */
static u8 M782_LessP(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self; // MATCH HACK

    return *a < *b;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_DFD0 {
extern "C" __int_map::node *fn_1_E6B0(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_DFD0(__int_map *self, const s32 &key)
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
        return fn_1_E6B0(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_E0F8 {
extern "C" __iterator fn_1_E0F8(__int_map *self, const s32 &key)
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

/* Child deleters of the tree erase. */
#define M782_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_E204(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_E204(m, (c)->right); \
    } \
    fn_1_E66C(m); \
    fn_1_EE74(m, &(c)->pair); \
    fn_1_EE4C(fn_1_E664(m), (c), 1);

#define M782_ERASE2(b) \
    if ((b)->left != 0) { \
        M782NODE *c = (b)->left; \
        M782_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        M782NODE *c = (b)->right; \
        M782_ERASE3(c) \
    } \
    fn_1_E66C(m); \
    fn_1_E664(m); \
    fn_1_F210(b);

#define M782_ERASE1(a) \
    if ((a)->left != 0) { \
        M782NODE *b = (a)->left; \
        M782_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        M782NODE *b = (a)->right; \
        M782_ERASE2(b) \
    } \
    fn_1_EE48(m); \
    fn_1_EE44(&m->root); \
    fn_1_F210(a);

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_E204(M782MAP *m, M782NODE *volatile n)
{
    if (n->left != 0) {
        M782NODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          M782NODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          M782NODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_E204(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_E204(m, (c)->right);      }      fn_1_EE74(fn_1_E66C(m), &(c)->pair);      fn_1_EE4C(fn_1_E664((M782MAP *)m), (c), 1);      }      if ((b)->right != 0) {          M782NODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_E204(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_E204(m, (c)->right);      }      fn_1_EE74(fn_1_E66C(m), &(c)->pair);      fn_1_EE4C(fn_1_E664((M782MAP *)m), (c), 1);      }      fn_1_E66C(m);      fn_1_E664((M782MAP *)m);      fn_1_F210(b);      }      if ((a)->right != 0) {          M782NODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          M782NODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_E204(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_E204(m, (c)->right);      }      fn_1_EE74(fn_1_E66C(m), &(c)->pair);      fn_1_EE4C(fn_1_E664((M782MAP *)m), (c), 1);      }      if ((b)->right != 0) {          M782NODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_E204(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_E204(m, (c)->right);      }      fn_1_EE74(fn_1_E66C(m), &(c)->pair);      fn_1_EE4C(fn_1_E664((M782MAP *)m), (c), 1);      }      fn_1_E66C(m);      fn_1_E664((M782MAP *)m);      fn_1_F210(b);      }      fn_1_EE48(m);      fn_1_EE44(&m->root);      fn_1_F210(a);
    }
    if (n->right != 0) {
        M782NODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          M782NODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          M782NODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_E204(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_E204(m, (c)->right);      }      fn_1_EE74(fn_1_E66C(m), &(c)->pair);      fn_1_EE4C(fn_1_E664((M782MAP *)m), (c), 1);      }      if ((b)->right != 0) {          M782NODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_E204(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_E204(m, (c)->right);      }      fn_1_EE74(fn_1_E66C(m), &(c)->pair);      fn_1_EE4C(fn_1_E664((M782MAP *)m), (c), 1);      }      fn_1_E66C(m);      fn_1_E664((M782MAP *)m);      fn_1_F210(b);      }      if ((a)->right != 0) {          M782NODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          M782NODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_E204(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_E204(m, (c)->right);      }      fn_1_EE74(fn_1_E66C(m), &(c)->pair);      fn_1_EE4C(fn_1_E664((M782MAP *)m), (c), 1);      }      if ((b)->right != 0) {          M782NODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_E204(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_E204(m, (c)->right);      }      fn_1_EE74(fn_1_E66C(m), &(c)->pair);      fn_1_EE4C(fn_1_E664((M782MAP *)m), (c), 1);      }      fn_1_E66C(m);      fn_1_E664((M782MAP *)m);      fn_1_F210(b);      }      fn_1_EE48(m);      fn_1_EE44(&m->root);      fn_1_F210(a);
    }
    (void)n;
    fn_1_F210(n);
}

void *fn_1_E664(M782MAP *m)
{
    return &m->root;
}

void *fn_1_E66C(void *a)
{
    return a;
}

void fn_1_E670(M782MAP *m, u8 *cmp, u8 *cmp2)
{
    M782NODE **pRoot;
    M782NODE **pBegin;

    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    pRoot = (M782NODE **)&m->root;
    pBegin = (M782NODE **)&m->begin;
    *pBegin = (M782NODE *)pRoot;
}

#pragma dont_inline off
static M782NODE *M782_ParentOf(M782NODE *n)
{
    M782NODE *p = (M782NODE *)(n->parent & ~1);
    return p;
}
#pragma dont_inline on
#define M782_PAR(n) M782_ParentOf(n)
#define M782_PARR(n) ((M782NODE *)((n)->parent & ~1))
#define M782_RED(n) ((n)->parent & 1)

/* Allocates a node under `parent`, links it and rebalances. */
/* MATCH HACK */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_E6B0 {
extern "C" char lbl_1_data_53B[];
extern "C" void fn_1_E818(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_520[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_53B> __map_lbl_1_data_53B;
extern "C" __map_lbl_1_data_53B::node *fn_1_E6B0(__map_lbl_1_data_53B *self, __map_lbl_1_data_53B::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_520);
    }
    __map_lbl_1_data_53B::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_E818(added, self->root());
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
static M782NODE *M782_Parent(M782NODE *n)
{
    return (M782NODE *)(n->parent & ~1);
}

static u8 M782_IsRed(M782NODE *n)
{
    return (n->parent & 1) != 0;
}

/* Red-black insert fixup. */
#pragma cplusplus on
namespace std {
namespace __fn_1_E818 {
extern "C" void fn_1_ED20(__node_base *p, __node_base *&root);
extern "C" void fn_1_EC58(__node_base *p, __node_base *&root);
extern "C" void fn_1_E818(__node_base *p, __node_base *root)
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
                    fn_1_ED20(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_EC58(p->parent->parent, root);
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
                    fn_1_EC58(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_ED20(p->parent->parent, root);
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

/* Right rotation: the left child moves up. */
#define SPR_PARR(n) ((M782NODE *)((n)->parent & ~1))
void fn_1_EC58(M782NODE *x, M782NODE **root)
{
    M782NODE *y = x->left;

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
        M782NODE *p1 = SPR_PARR(x);

        if (x == p1->left) {
            M782NODE *p2 = SPR_PARR(x);

            p2->left = y;
        } else {
            M782NODE *p3 = SPR_PARR(x);

            p3->right = y;
        }
    }
    y->right = x;
    x->parent = (u32)y | (x->parent & 1);
}

/* Left rotation: the right child moves up. */
void fn_1_ED20(M782NODE *x, M782NODE **root)
{
    M782NODE *y = x->right;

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
        M782NODE *p1 = SPR_PARR(x);

        if (x == p1->left) {
            M782NODE *p2 = SPR_PARR(x);

            p2->left = y;
        } else {
            M782NODE *p3 = SPR_PARR(x);

            p3->right = y;
        }
    }
    y->left = x;
    x->parent = (u32)y | (x->parent & 1);
}

/* Sprite cache holder release: clears the singleton. */
M782MAP *fn_1_EDE8(M782MAP *m, s16 del)
{
    if (m != 0) {
        lbl_1_bss_70 = NULL;
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}

void fn_1_EE44(void *a)
{
}

void fn_1_EE48(void *a)
{
}

/* operator delete(allocator, ptr). */
void fn_1_EE4C(void *alloc, void *p, s32 n)
{
    fn_1_F210(p);
}

void fn_1_EE74(void *alloc, void *p)
{
}

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_EE78(s32 size)
{
    void *p;

    switch (lbl_1_rodata_E4) {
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

/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_EEFC(void)
{
    if (lbl_1_bss_78 == 0) {
        s32 size = lbl_1_rodata_E0;
        void *mem;

        switch (lbl_1_rodata_E4) {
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
            void *m1;

            m1 = mem;
            m2 = m1;
            lbl_1_bss_78 = fn_1_F36C(m2, size);
        }
    }
}

/* ---- ptmf helpers ---- */

/* Runtime __ptmf_test. */
asm s32 fn_1_EFC8(M782PTMF *m)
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

/* Runtime __ptmf_cmpr. */
asm s32 fn_1_EFF8(M782PTMF *a, M782PTMF *b)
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

/* Member call thunks. */
asm void fn_1_F034(void)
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

asm void fn_1_F068(void)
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

asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_F0BC
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_F0BC:
    mtctr r12
    bctr
}

asm void fn_1_F0C4(void)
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

/* Binds a ptmf to an object adjustment. */
M782PTMF *fn_1_F0EC(s32 adj, M782PTMF *src, M782PTMF *dst)
{
    dst->delta = src->delta + adj;
    dst->vtOff = src->vtOff;
    dst->fn = src->fn;
    return dst;
}

/* ---- operator new / delete on the free-list heap ---- */

void *fn_1_F110(u32 size)
{
    void *p;

    if (lbl_1_bss_78 == 0) {
        fn_1_EEFC();
    }
    p = fn_1_F55C(lbl_1_bss_78, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_558, lbl_1_data_564, 0x20);
    return p;
}

void *fn_1_F190(u32 size)
{
    void *p;

    if (lbl_1_bss_78 == 0) {
        fn_1_EEFC();
    }
    p = fn_1_F55C(lbl_1_bss_78, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_558, lbl_1_data_564, 0x20);
    return p;
}

void fn_1_F210(void *ptr)
{
    lbl_1_bss_78 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_56C, lbl_1_data_564, 0x26);
    fn_1_F3BC(lbl_1_bss_78, ptr);
}

void fn_1_F274(void *ptr)
{
    lbl_1_bss_78 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_56C, lbl_1_data_564, 0x26);
    fn_1_F3BC(lbl_1_bss_78, ptr);
}

/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_F2D8(M782HEAP *h, M782BLK *blk, s32 size)
{
    s32 rem;
    M782BLK *nb;

    if (blk == 0) {
        return NULL;
    }
    rem = blk->size - size;
    if (rem < 0x20) {
        blk->size = -blk->size;
        return (u8 *)blk + 0x20;
    }
    nb = (M782BLK *)((u8 *)blk + size);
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

M782HEAP *fn_1_F36C(void *mem, s32 size)
{
    M782HEAP *h = mem;

    size -= 0xC;
    fn_1_F4E4(h, (u8 *)h + 0xC, size);
    return h;
}

/* Frees a block and merges it with free neighbours. */
void fn_1_F3BC(M782HEAP *h, void *p)
{
    M782BLK *b0;
    M782BLK *blk;
    M782BLK *prev;
    M782BLK *next;

    if (p == 0) {
        return;
    }
    b0 = (M782BLK *)((u8 *)p - 0x20);
    blk = b0;
    blk->size = -blk->size;
    blk->nextFree = h->freeHead;
    h->freeHead = blk;
    prev = blk->prev;
    if (prev->size > 0 && prev > blk) {
        blk->size += prev->size;
        blk->prev = prev->prev;
        prev->prev->next = blk;
        fn_1_F4A0(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_F4A0(h, blk);
    }
}

/* Unlinks a block from the free list. */
void fn_1_F4A0(M782HEAP *h, M782BLK *blk)
{
    M782BLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_F4E4(M782HEAP *h, void *base, s32 size)
{
    void *volatile b = base;
    M782BLK *volatile blk = (M782BLK *)(((u32)b + 0x1F) & ~0x1F);

    size -= (u32)blk - (u32)b;
    size &= ~0x1F;
    h->freeHead = blk;
    h->count = 1;
    h->last = blk;
    blk->prev = blk;
    blk->next = blk;
    blk->size = size;
    blk->nextFree = NULL;
}

void *fn_1_F55C(M782HEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_F2D8(h, fn_1_F5C4(h, n), n);
}

/* First fit search of the free list. */
M782BLK *fn_1_F5C4(M782HEAP *h, s32 size)
{
    M782BLK **link = &h->freeHead;

    while (*link != 0) {
        M782BLK *b = *link;

        if ((u32)b->size >= (u32)size) {
            *link = b->nextFree;
            return b;
        }
        link = &b->nextFree;
    }
    return NULL;
}

/* ---- Camera look-at helpers (M782LOOK: pos, up, target) ---- */

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_F61C(M782LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_FA00(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* Sets the camera pitch to an absolute angle (degrees). */
#pragma dont_inline off
void fn_1_F6E0(M782LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_FA00(look, &x, &y, &z);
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
void fn_1_F938(M782LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_F9A4(M782LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_FA00(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_FA00(M782LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* Camera to world matrix. */
void fn_1_FAA8(M782LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* Moves the camera by v given in view space. */
void fn_1_FAFC(M782LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_FB64(look, &d);
}

/* Translates position and target by d. */
void fn_1_FB64(M782LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_FBB8(void *p)
{
#define LK ((M782LOOK *)p)
    LK->up.x = lbl_1_rodata_468;
    LK->up.y = lbl_1_rodata_46C;
    LK->up.z = lbl_1_rodata_468;
    LK->pos.x = lbl_1_rodata_468;
    LK->pos.y = lbl_1_rodata_468;
    LK->pos.z = lbl_1_rodata_470[0];
    LK->target.x = lbl_1_rodata_468;
    LK->target.y = lbl_1_rodata_468;
    LK->target.z = lbl_1_rodata_468;
#undef LK
}

/* Moves the camera to pos, dragging the target along. */
void fn_1_FC4C(M782LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_FCB8(M782LOOK *look, Vec *a, Vec *b, f32 t)
{
    Vec q;
    Vec p;
    Vec d;

    PSVECScale(a, &q, lbl_1_rodata_46C - t);
    PSVECScale(b, &p, t);
    PSVECAdd(&q, &p, &p);
    PSVECSubtract(&p, &look->pos, &d);
    look->pos.x = p.x;
    look->pos.y = p.y;
    look->pos.z = p.z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_FD70(M782CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_FDB0(M782CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_FDF0(M782LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_FE28(M782LOOK *look, void *b, M782VEC *list)
{
    M782SOLVE s;
    M782SOLVE *sp = &s;
    M782VEC *va = &sp->a;
    M782VEC *va2 = va;
    M782VEC *vb;
    M782VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_1033C(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_F210(d);
    }
    fn_1_11B74(&s.a, 0);
    return res;
}

M782SOLVE *fn_1_FEF4(M782SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_F210(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_11B74(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_F210(s);
        }
    }
    return s;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M782VEC *fn_1_FFC0(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    fn_1_F210(d);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_10054(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                fn_1_F210(d);
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

/* Single target version of fn_1_FE28. */
f32 fn_1_100E0(M782LOOK *look, void *b, void *target)
{
    M782SOLVE s;
    M782VEC list;
    M782VEC *lp = &list;
    M782VEC *lp2;
    M782SOLVE *sp;
    M782VEC *va;
    M782VEC *va2;
    M782VEC *vb;
    M782VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_110D4(lp2, 1, (s32 *)&target);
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
    fn_1_1033C(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        fn_1_F210(d);
    }
    fn_1_11B74(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        fn_1_F210(d2);
    }
    return ret;
}

M782VEC *fn_1_1021C(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    fn_1_F210(d);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_102B0(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                fn_1_F210(d);
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_1033C(M782SOLVE *s, M782LOOK *look, void *b, M782VEC *arr)
{
    if (fn_1_103CC(s, look, arr) > 0) {
        fn_1_10594(s, b);
        fn_1_10734(s);
        fn_1_10A0C(s);
        fn_1_10AE0(s, b);
        fn_1_10DF0(s, look);
    }
}

/* ---- Slice 0x103CC-0x131C8: camera solver passes, vector templates, char motion wrapper ---- */

static const f32 lbl_1_rodata_4B4;
static const f32 lbl_1_rodata_4B8;
static const f32 lbl_1_rodata_4BC;
static const f64 lbl_1_rodata_4C0;
static const f32 lbl_1_rodata_4C8;
static const f32 lbl_1_rodata_4CC;
static const f32 lbl_1_rodata_4D0;
static const f32 lbl_1_rodata_4D4;
static const f32 lbl_1_rodata_4D8;
static const f32 lbl_1_rodata_4DC;
static const f32 lbl_1_rodata_4E0[18];
static const f32 lbl_1_rodata_528[30];
static const f32 lbl_1_rodata_5A0;
static char lbl_1_data_580[21];
static char lbl_1_data_595[26];
static char lbl_1_data_5AF[29];
static char lbl_1_data_5CC[36];
static char lbl_1_data_116C[40];
static char lbl_1_data_1194[29];
static char lbl_1_data_11B1[31];
static char * lbl_1_data_E5C[196];
static void *lbl_1_bss_80;

extern void *fn_1_17450(void *vec, s16 del);
extern void fn_1_14FBC(void *p, u8 *a, u8 *b);
extern void *fn_1_17ED4(struct M782PQ_s *p, u8 *a, M782VEC *vec);
extern M782MODEL *fn_1_1CF3C(M782MODEL *p, s32 id, s32 arg);

/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M782Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M782SPHERE;

/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M782Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M782VPORT;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M782MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M782MOTENT;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct M782Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M782VEC motions; /* M782MOTENT[] */
} M782CHAR;

typedef struct M782KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M782KILLFN;

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M782LookEx_s {
    /* 0x00 */ M782LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M782LOOKEX;

extern void fn_1_126B0(M782VEC *v, M782MOTENT *pos, u32 n, M782MOTENT *val);
extern void fn_1_11300(M782VEC *v, Vec *pos, u32 n, Vec *val);
extern void fn_1_12638(M782MOTENT *first, M782MOTENT *last, M782KILLFN *fn);
extern void fn_1_11B18(M782VEC *v);
extern void fn_1_118F4(M782VEC *v, u32 n);
extern void fn_1_111CC(M782VEC *v, u32 n);
extern M782VEC *fn_1_12CE8(M782VEC *v, s16 del);
extern void fn_1_12D74(M782VEC *v);
extern s16 fn_1_124A4(M782CHAR *c, u32 key);

/* Collects the sphere centers and radii into the solver and moves them into view space. */
typedef struct M782IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M782INTVEC;
s32 fn_1_103CC(M782SOLVE *s, M782LOOK *look, M782VEC *arr)
{
    f32 r;
    M782SPHERE **volatile ptmp;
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
    M782SPHERE *sp;
    M782SPHERE ***pd;
    M782SPHERE **pp;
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
    fn_1_11B18(&s->a);
    s->b.count = 0;
    fn_1_118F4(&s->a, cnt);
    fn_1_111CC(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M782SPHERE ***)&arr->data;
        ptmp = (M782SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_4B4) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_11300(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_2B6C((M782VEC *)((M782INTVEC *)&s->b), (void * *)((s32 *)dstB), 1, (void * *)((s32 *)&r));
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
static f32 M782_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M782_Min2(f32 a, f32 b)
{
    return M782_Min1(a, b);
}

static f32 M782_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M782_Max2(f32 a, f32 b)
{
    return M782_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_10594 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_4B8; /* one half */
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
extern "C" void fn_1_10594(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_4B8);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Bounding box (in view space at the nearest depth) of all spheres. */
#pragma optimization_level 0
static void **M751_VecBegin(M782VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_10734(M782SOLVE *s)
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
        if (dz < lbl_1_rodata_4B4) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M782_Min2(s->xmin, p->x - ex);
        s->xmax = M782_Max2(s->xmax, p->x + ex);
        s->ymax = M782_Max2(s->ymax, p->y + ey);
        s->ymin = M782_Min2(s->ymin, p->y - ey);
    }
}
#pragma optimization_level 0
#pragma optimization_level reset

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_10A0C(M782SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M782_Max2(s->sx, s->sy);
}
#pragma dont_inline on

#pragma dont_inline off
static f32 M782_Clamp01(f32 x)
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
void fn_1_10AE0(M782SOLVE *s, void *b)
{
#define vp ((M782VPORT *)b)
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
        k = M782_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M782_Clamp01(vp->biasX);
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
void fn_1_10DF0(M782SOLVE *s, M782LOOK *look)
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

/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_10EB8(M782VPORT *v)
{
    v->w = lbl_1_rodata_4C8;
    v->h = lbl_1_rodata_4CC;
    v->mLeft = lbl_1_rodata_4D0;
    v->mRight = lbl_1_rodata_4D0;
    v->mTop = lbl_1_rodata_4D4;
    v->mBottom = lbl_1_rodata_4D4;
    v->fov = lbl_1_rodata_4D8;
    v->biasX = lbl_1_rodata_4B8;
    v->biasY = lbl_1_rodata_4B8;
}

/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_10F4C(M782VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_4DC * v->fov, near, far, v->w / v->h);
}

/* Reads the camera fov into the layout, converted to radians. */
void fn_1_10FC4(M782VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_4E0[0] * v->fov;
}

#pragma dont_inline off
void *fn_1_1101C(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_11B74(v, 0);
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

void *fn_1_1107C(M782VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_11B74(v, 0);
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}
#pragma dont_inline on

/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_110D4 {
extern "C" char lbl_1_data_595[];
extern "C" char lbl_1_data_580[];
extern "C" void fn_1_110D4(__vector<u32, lbl_1_data_595> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_580);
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

static Vec *M782_VecDtorR(Vec *x)
{
    return x;
}
#pragma dont_inline on

/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_111CC {
extern "C" char lbl_1_data_595[];
extern "C" char lbl_1_data_5CC[];
extern "C" void fn_1_111CC(__vector<u32, lbl_1_data_595> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_5CC);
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

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_11300 {
extern "C" char lbl_1_data_595[];
extern "C" char lbl_1_data_5AF[];
extern "C" void fn_1_11300(__vector<__vec3, lbl_1_data_595> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_5AF);
        }
        if (self->size_ + count <= self->capacity()) {
            __vec3 *last = self->end();
            u32 tail = last - position;
            const __vec3 *source = &value;
            if (count > tail) {
                __vec3 *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                __vec3 *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                __vec3 *in = last - count;
                __vec3 *out = last;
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
            __vector<__vec3, lbl_1_data_595> temporary(self->allocator_ref());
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
            __vec3 *out = temporary.storage_ref();
            __vec3 *in = self->begin();
            __vec3 *last = self->end();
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

#pragma dont_inline reset

/* vector<Vec>::reserve(n). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_118F4 {
extern "C" char lbl_1_data_595[];
extern "C" char lbl_1_data_5CC[];
extern "C" void fn_1_118F4(__vector<__vec3, lbl_1_data_595> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_5CC);
        }
        __vector<__vec3, lbl_1_data_595> temporary(self->allocator_ref());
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

#pragma dont_inline off
/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M782_VecDtor(Vec *x)
{
    return x;
}

static M782MOTENT *M782_MotDtor(M782MOTENT *x)
{
    return x;
}

/* vector<Vec>::clear (Vec has no destructor). */
#pragma cplusplus on
namespace std {
namespace __fn_1_11B18 {
extern "C" void fn_1_11B18(__vector<__vec3> *self)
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

/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
#pragma cplusplus on
namespace std {
namespace __fn_1_11B74 {
extern "C" __vector<__vec3> *fn_1_11B74(__vector<__vec3> *self, s16 flags)
{
    if (self) {
        self->clear();
        if (self->storage_ref()) {
            self->allocator_ref().deallocate(self->storage_ref(), self->capacity_ref());
        }
        if (flags > 0) {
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

/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */
M782CHAR *fn_1_11C18(M782CHAR *c, s32 id, s32 arg)
{
    fn_1_1CF3C((M782MODEL *)c, id, arg);
    c->id = id;
    {
        M782VEC *m1 = &c->motions;
        M782VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

#pragma dont_inline off
void *fn_1_11CA4(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_12CE8(v, 0);
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

void *fn_1_11D04(M782VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_12CE8(v, 0);
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}
#pragma dont_inline on

/* Char motion wrapper, empty state: no model, no char, empty cache. */
void fn_1_11D5C(M782CHAR *c)
{
    M782CHAR *t = c;
    M782VEC *m;
    M782VEC *m2;

    t->model = -1;
    c->id = -1;
    m2 = &c->motions;
    m = m2;
    m->unk0 = 0;
    m->count = 0;
    m->data = NULL;
}

/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_11DB4 {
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
extern "C" void fn_1_12638(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_12CE8(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_1D1B4(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_11DB4(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_12638(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_12CE8(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_1D1B4(self, -1);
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

void fn_1_11EC8(M782CHAR *c, s16 del, s32 id)
{
    fn_1_1D1B4((M782MODEL *)c, del);
    c->id = id;
}

/* Creates the char motion for key and caches it. */
void fn_1_11F0C(M782CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M782MOTENT *pos;
    M782MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M782MOTENT *)*pd + c->motions.count;
    fn_1_126B0(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* Same for a list of keys. */
void fn_1_11F9C(M782CHAR *c, u32 *keys, s32 n)
{
    u32 *p;
    u32 *end = keys + n;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        M782MOTENT *pos;
        M782MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M782MOTENT *)*pd + c->motions.count;
        fn_1_126B0(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}

/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
typedef struct M782ModelRec_s {
    /* 0x00 */ s16 model;
} M782MODELREC;
void fn_1_12054(M782CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_124A4((M782CHAR *)c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1D234((M782MODEL *)((M782MODELREC *)c), resetBits);
        fn_1_1D1FC((M782MODEL *)((M782MODELREC *)c), setBits);
    }
}

/* Blends into the motion for key unless it is already current or being shifted to. */
void fn_1_12124(void *model, s32 anim, f32 a, f32 b, u32 flags)
{
#define c ((M782CHAR *)model)
    s16 shift;
    s16 mot;
    s16 t;
    s16 sel;
    s16 cur;
    s16 target;

    if (CharMotionEndCheck((s16)c->id)) {
        t = -1;
    } else {
        s16 mdl = (s16)(u32)c->model;

        t = (s16)(u32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(u32)t;
    shift = CharMotionShiftIDGet((s16)c->id);
    if (shift < 0) {
        sel = cur;
    } else {
        sel = shift;
    }
    target = sel;
    mot = fn_1_124A4((M782CHAR *)c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

void fn_1_12214(M782CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_124A4(c, key), attr);
}

void fn_1_12250(M782CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* Current motion time, or the shift time minus one frame while blending. */
f32 fn_1_1228C(M782CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_528[0];
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_122F8(M782CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_1232C(M782CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_12370(M782CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

void fn_1_123AC(M782CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M782MODEL *)c)->id;

    Hu3DMotionOverlaySet(model, fn_1_124A4(c, key));
}

void fn_1_12400(M782CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_12448(M782CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_12490(M782MOTENT *e, u32 key)
{
    return e->key == key;
}

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M782Bind_s {
    /* 0x0 */ u8 (*fn)(M782MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M782BIND;

extern s32 printf(const char *fmt, ...);

/* Motion id for a key; creates and caches the char motion on first use. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_124A4 {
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

extern "C" void fn_1_126B0(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_12490(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_116C[];
extern "C" const char *lbl_1_data_E5C[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_126B0(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_124A4(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_12490), dataNum));
    if (record == last) {
        printf(lbl_1_data_116C, lbl_1_data_E5C[u16(dataNum)]);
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

/* for_each over the motion cache: fn(id, entry->mot). */
void fn_1_12638(M782MOTENT *it, M782MOTENT *last, M782KILLFN *f)
{
    s32 volatile mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)f->id;
        f->fn(id, mot);
    }
}

/* vector<M782MOTENT>::insert(pos, n, value) from the MSL headers. */
#define M782_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R)     do {                                                       ta = (P);                                              tb = ta;                                               if (tb != 0) {                                             R = tb;                                                R->key = (S)->key;                                     R->mot = (S)->mot;                                     tc = R;                                                td = tc;                                               tb = td;                                           }                                                  } while (0)

void fn_1_126B0(M782VEC *v, M782MOTENT *volatile pos, u32 n, M782MOTENT *val)
{
    M782MOTENT *val2;
    M782MOTENT *end;
    M782MOTENT *p;
    M782MOTENT *p1;
    M782MOTENT *q1;
    M782MOTENT *q2;
    M782MOTENT *pf;
    M782MOTENT *r19;
    M782MOTENT *r18;
    M782MOTENT *r17;
    M782MOTENT *q;
    M782VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M782MOTENT *volatile pe;
    volatile u32 newCount;
    M782MOTENT *volatile oldEnd;
    volatile u32 kk;
    M782VEC *volatile vp;
    M782VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M782MOTENT *volatile bs;
    M782MOTENT *volatile bd;


    M782MOTENT *volatile rl1;
    M782MOTENT *volatile rl2;
    M782MOTENT *volatile rl3;
    void *volatile dl;
    M782MOTENT *volatile t_c0;
    M782MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M782VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M782VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M782MOTENT *volatile t_90;
    M782MOTENT *volatile t_8c;
    M782MOTENT *volatile t_88;
    M782MOTENT *volatile t_84;
    M782MOTENT *volatile t_80;
    M782MOTENT *volatile t_7c;
    M782MOTENT *volatile t_78;
    M782MOTENT *volatile t_74;
    M782MOTENT *volatile t_70;
    M782MOTENT *volatile t_6c;
    M782MOTENT *volatile t_68;
    M782MOTENT *volatile t_64;
    M782MOTENT *volatile t_60;
    M782VEC *volatile t_5c;
    M782VEC *volatile t_58;
    M782VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M782MOTENT *volatile t_44;
    void **volatile t_40;
    M782MOTENT *volatile t_3c;
    M782MOTENT *volatile t_38;
    M782MOTENT *volatile t_34;
    M782MOTENT *volatile t_30;
    M782MOTENT *volatile t_2c;
    M782MOTENT *volatile t_28;
    M782MOTENT *volatile t_24;
    M782MOTENT *volatile t_20;
    M782MOTENT *volatile t_1c;
    M782MOTENT *volatile t_18;
    M782MOTENT *volatile t_14;
    M782MOTENT *volatile t_10;
    M782MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(__files + 0xA0, lbl_1_data_1194);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M782MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M782_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M782_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M782_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
        nb1 = fn_1_F110(cap * 8);
        if (nb1 == 0) {
            fprintf(__files + 0xA0, lbl_1_data_11B1);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = tmp.data;
        t_48 = &v->data;
        t_44 = *t_48;
        q = t_44;
        t_40 = &v->data;
        t_3c = (M782MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M782_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M782_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M782_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
            v->data = sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_12D74(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            fn_1_F210(dl);
        }
    }
}

/* vector<M782MOTENT> dtor shape: clear, free the buffer, free the object. */
M782VEC *fn_1_12CE8(M782VEC *v, s16 del)
{
#define v ((M782VEC *)v)
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_12D74(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_F210(d);
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
#undef v
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_12D74 {
extern "C" void fn_1_12D74(__vector<__words<2> > *self)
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

void fn_1_12DD0(void)
{
}

void fn_1_12DD4(void)
{
}

/* Look holder ctor: flags 0/0/1 and the default look. */
void *fn_1_12DD8(void *p)
{
#define P ((M782LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_FBB8(p);
    return p;
#undef P
}

void fn_1_12E3C(void)
{
}

/* Look copy. */
void fn_1_12E40(M782LOOK *dst, M782LOOK *src)
{
    M782LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/* Listener set node (std::set<M782FUNCTOR *>, 0x10 bytes). */
typedef struct M782FnNode_s {
    /* 0x0 */ struct M782FnNode_s *left;
    /* 0x4 */ struct M782FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M782FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M782FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M782EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M782EvNode_s {
    /* 0x0 */ struct M782EvNode_s *left;
    /* 0x4 */ struct M782EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

extern void fn_1_14688(void *p, EVNODE *node);

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M782EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* An event: key plus two payload words. */
typedef struct M782Msg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M782MSG;

/* A queued event: due time follows the message. */
typedef struct M782QEnt_s {
    /* 0x0 */ M782MSG msg;
    /* 0xC */ f32 time;
} M782QENT;

/* The event hub (0x28 bytes, singleton lbl_1_bss_80). */
typedef struct M782EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M782VEC queue; /* heap of M782QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M782EVHUB;

/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
M782EVHUB *fn_1_12EA0(M782EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M782VEC vec;
    M782EVHUB *self = p;
    M782VEC *v1;
    M782VEC *v2;

    fn_1_14FBC(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_17ED4((struct M782PQ_s *)&p->queue, &t2, &vec);
    fn_1_17450(&vec, 0);
    lbl_1_bss_80 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_5A0;
    return p;
}

#pragma dont_inline off
void *fn_1_12F58(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_17450(p, 0);
            }
        }
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}

void *fn_1_12FC0(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_17450(p, 0);
        }
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}

void *fn_1_13020(void *p, s16 del)
{
    if (p != 0) {
        fn_1_17450(p, 0);
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}
#pragma dont_inline on

/* Tree-shaped container dtor: erase the root subtree, free the object. */
void *fn_1_13078(void **p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            void **r = p + 1;
            void **r1 = r;

            if (*r1 != 0) {
                void **q = p + 1;
                void **q1 = q;

                fn_1_14688(p, *q1);
            }
        }
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}

/* World/event class dtor. */
u8 *fn_1_130FC(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_80 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_17450(p + 0x10, 0);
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

                    fn_1_14688(p, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}

#pragma dont_inline reset

/* ---- Slice 0x131C8-0x15A50: event hub (map<s32, set<functor *>> plus a delayed event queue) ---- */
#pragma dont_inline on


/* for_each functor: calls fn(element, arg). */
typedef struct M782Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M782CALLER;

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M782FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M782EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

static void *lbl_1_bss_4;
static void * lbl_1_data_1208[4];
static char lbl_1_data_11D0[56];
static char lbl_1_data_124B[27];
static char lbl_1_data_1231[26];
static u8 lbl_1_data_1218;
static u8 lbl_1_data_1219;
static u8 lbl_1_data_121A;
static u8 lbl_1_data_121B;
static const f64 lbl_1_rodata_5A8;
extern f32 fn_1_17230(f32 x);
extern s32 printf(const char *fmt, ...);

extern EVPAIR *fn_1_170F8(EVPAIR *out, s32 key, FNSET *set);
extern void fn_1_17E40(M782VEC *q, M782QENT *ent);
extern void fn_1_17DBC(M782VEC *q);
extern void *fn_1_17150(void *set, s16 del);
extern void fn_1_17248(void *p);
extern void fn_1_1724C(void *p);
extern void fn_1_17254(void *p);
extern void fn_1_17258(void *p);
extern void *fn_1_14E50(void *p);
extern void *fn_1_14E58(void *p);
extern void *fn_1_14E5C(void *p);
extern void *fn_1_14E64(void *p);
extern void fn_1_1725C(void *alloc, void *node, s32 n);
extern void fn_1_17284(void *alloc, void *elem);
extern void fn_1_17288(void *alloc, void *node, s32 n);
extern void fn_1_172B0(void *alloc, void *elem);
extern void fn_1_172DC(void *alloc, void *dst, void *src);
extern FNNODE *fn_1_15A50(FNSET *dst, FNNODE *src);
extern void fn_1_161DC(FNSET *s, FNNODE **it);
extern void fn_1_1569C(FNSET *s, u8 *a, u8 *b);
extern FNSET *fn_1_15598(FNSET *dst, FNSET *src);
extern void fn_1_14FFC(FNSET *s, FNNODE *n);
extern void fn_1_145D0(void *itp);
extern EVNODE **fn_1_144C4(EVNODE **out, EVMAP *m, s32 *key);
extern FNNODE **fn_1_156DC(FNNODE **out, FNSET *s, M782FUNCTOR **key);
extern EVINS *fn_1_14E68(EVINS *out, EVMAP *m, EVPAIR *pair);
extern EVNODE *fn_1_157C4(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
extern FNNODE *fn_1_15904(FNSET *s, FNNODE *parent, u8 left, u8 upd, M782FUNCTOR **key);
extern FNINS *fn_1_1545C(FNINS *out, FNSET *s, M782FUNCTOR **key);
extern s32 fn_1_1399C(M782FUNCTOR *f, void *arg);
extern void fn_1_137D4(M782EVHUB *hub, M782MSG *msg);
extern u8 fn_1_14428(FNSET *s, M782FUNCTOR **key);

#pragma dont_inline off
/* map::iterator. */
typedef struct M782EvIter_s {
    /* 0x0 */ EVNODE *node;
} EVITER;

static EVITER *EvIterInit(EVITER *self, EVNODE *n)
{
    self->node = n;
    return self;
}

static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}
#pragma dont_inline on

#pragma dont_inline off
/* Signed std::less<s32>. */
static u8 EvLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* std::less<T *>. */
static u8 FnLess(u8 *self, u32 a, u32 b)
{
    return a < b;
}

static u8 FnLessR(u8 *self, M782FUNCTOR **a, M782FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
#pragma dont_inline on

/* Free a listener subtree. The set pointer is passed in memory. */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_14FFC(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_14FFC(s, (c)->right); \
    } \
    fn_1_17284(fn_1_14E58(s), &(c)->key); \
    fn_1_1725C(fn_1_14E50(s), (c), 1);

#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_14E58(s); \
    fn_1_14E50(s); \
    fn_1_F210(b);

#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_1724C(s); \
    fn_1_17248(&s->root); \
    fn_1_F210(a);

/* Listener set: free the subtree under n (including n). */
void fn_1_14FFC(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14FFC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_14FFC(s, (c)->right);      }      fn_1_17284(fn_1_14E58(s), &(c)->key);      fn_1_1725C(fn_1_14E50((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14FFC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_14FFC(s, (c)->right);      }      fn_1_17284(fn_1_14E58(s), &(c)->key);      fn_1_1725C(fn_1_14E50((void *)((FNSET *)s)), (c), 1);      }      fn_1_14E58(s);      fn_1_14E50((void *)((FNSET *)s));      fn_1_F210(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14FFC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_14FFC(s, (c)->right);      }      fn_1_17284(fn_1_14E58(s), &(c)->key);      fn_1_1725C(fn_1_14E50((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14FFC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_14FFC(s, (c)->right);      }      fn_1_17284(fn_1_14E58(s), &(c)->key);      fn_1_1725C(fn_1_14E50((void *)((FNSET *)s)), (c), 1);      }      fn_1_14E58(s);      fn_1_14E50((void *)((FNSET *)s));      fn_1_F210(b);      }      fn_1_1724C(s);      fn_1_17248(&s->root);      fn_1_F210(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14FFC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_14FFC(s, (c)->right);      }      fn_1_17284(fn_1_14E58(s), &(c)->key);      fn_1_1725C(fn_1_14E50((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14FFC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_14FFC(s, (c)->right);      }      fn_1_17284(fn_1_14E58(s), &(c)->key);      fn_1_1725C(fn_1_14E50((void *)((FNSET *)s)), (c), 1);      }      fn_1_14E58(s);      fn_1_14E50((void *)((FNSET *)s));      fn_1_F210(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_14FFC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_14FFC(s, (c)->right);      }      fn_1_17284(fn_1_14E58(s), &(c)->key);      fn_1_1725C(fn_1_14E50((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_14FFC(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_14FFC(s, (c)->right);      }      fn_1_17284(fn_1_14E58(s), &(c)->key);      fn_1_1725C(fn_1_14E50((void *)((FNSET *)s)), (c), 1);      }      fn_1_14E58(s);      fn_1_14E50((void *)((FNSET *)s));      fn_1_F210(b);      }      fn_1_1724C(s);      fn_1_17248(&s->root);      fn_1_F210(a);
    }
    (void)n;
    fn_1_F210(n);
}

/* Event map: free the subtree under n (including n). */
#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_14688(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_14688(m, (c)->right); \
    } \
    fn_1_172B0(fn_1_14E64(m), &(c)->pair); \
    fn_1_17288(fn_1_14E5C(m), (c), 1);

#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_14E64(m); \
    fn_1_13374(&(b)->pair, -1); \
    fn_1_14E5C(m); \
    fn_1_F210(b);

#define EV_ERASE1(a) \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV_ERASE2(b) \
    } \
    fn_1_17258(m); \
    if (&(a)->pair != 0) { \
        fn_1_17150(&(a)->pair.set, -1); \
    } \
    fn_1_17254(&m->root); \
    fn_1_F210(a);

/* Free a listener subtree inside fn_1_14688. */
#define FN_ERASE3X(c) \
    if ((c)->left != 0) { \
        fn_1_14FFC(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_14FFC(s, (c)->right); \
    } \
    fn_1_17284(fn_1_14E58(s), &(c)->key); \
    fn_1_1725C(fn_1_14E50(s), (c), 1);

/* MATCH HACK */
#define FN_ERASE2X(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        FN_ERASE3X(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        FN_ERASE3X(C1) \
    } \
    fn_1_14E58(s); \
    (void)(b); \
    fn_1_14E50(s); \
    fn_1_F210(b);

#define FN_ERASE1X(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        FN_ERASE2X(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        FN_ERASE2X(B1, C2, C3) \
    } \
    fn_1_1724C(s); \
    (void)(a); \
    fn_1_17248(&s->root); \
    fn_1_F210(a);

#define EV_ERASE2X(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_14E64(m); \
    fn_1_13374(&(b)->pair, -1); \
    fn_1_14E5C(m); \
    fn_1_F210(b);

#define EV_ERASE1X(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EV_ERASE2X(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EV_ERASE2X(B1, C2, C3) \
    } \
    fn_1_17258(m); \
    if (&(a)->pair != 0) { \
        fn_1_17150(&(a)->pair.set, -1); \
    } \
    fn_1_17254(&m->root); \
    fn_1_F210(a);

extern void *fn_1_17250(void *p);
extern EVPAIR *fn_1_13374(EVPAIR *p, s16 del);

#define m ((EVMAP *)mv)
#define s (&n->pair.set)
/* Event map: free the subtree under n (including n). */
void fn_1_14688(void *mv, EVNODE *n)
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
        EV_ERASE1X(a, lb0, lb1, lc0, lc1, lc2, lc3)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EV_ERASE1X(a, rb0, rb1, rc0, rc1, rc2, rc3)
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_17250(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    FN_ERASE1X(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    fn_1_F210(n);
}
#undef m
#undef s

void *fn_1_14E50(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_14E58(void *p)
{
    return p;
}

void *fn_1_14E5C(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_14E64(void *p)
{
    return p;
}

#pragma dont_inline off
/* Event map: insert a (key, listener set) pair if the key is new. */
#pragma cplusplus on
namespace std {
namespace __fn_1_14E68 {
extern "C" const bool lbl_1_data_121A;
extern "C" const bool lbl_1_data_121B;
extern "C" __int_map::node *fn_1_157C4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_14E68(__int_map *self, const __int_pair &value)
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
        p = fn_1_157C4(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_121A);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_121B);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on

/* Event map ctor. */
void fn_1_14FBC(void *pv, u8 *a, u8 *b)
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

#pragma dont_inline off
/* Listener set: insert a functor if it is new. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1545C {
extern "C" const bool lbl_1_data_1218;
extern "C" const bool lbl_1_data_1219;
extern "C" __ptr_set::node *fn_1_15904(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_1545C(__ptr_set *self, const u32 &value)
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
        p = fn_1_15904(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1218);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1219);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on

/* Listener set copy ctor. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_15598 {
extern "C" __ptr_set::node *fn_1_15A50(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_15598(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_15A50(self, other.root());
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

/* Listener set ctor. */
void fn_1_1569C(FNSET *s, u8 *a, u8 *b)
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

#pragma dont_inline off
/* Listener set find: *out = the node holding key, or end(). */
#pragma cplusplus on
namespace std {
namespace __fn_1_156DC {
extern "C" __iterator fn_1_156DC(__ptr_set *self, const u32 &key)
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

/* Event map: allocate a node under parent, link it and rebalance. */
/* MATCH HACK */
EVNODE *fn_1_157C4(EVMAP *m, EVNODE *parent, volatile u8 left, volatile u8 upd, EVPAIR *volatile pair)
{
    EVNODE *nn;
    EVNODE *nn2;
    EVNODE *nn3;
    s32 maxn = -1;
    EVMAP *ms = m;
    u32 sz = ms->size;

    if (sz > (u32)(maxn - 1)) {
        fprintf(__files + 0xA0, lbl_1_data_124B);
        fn_800F6464();
    }
    {
        EVNODE **ra = &m->root;
        EVNODE **volatile rp0 = ra; // MATCH HACK
    }
    nn = fn_1_F110(0x1C);
    if (nn == 0) {
        fprintf(__files + 0xA0, lbl_1_data_1231);
        fn_800F6464();
    }
    nn2 = nn;
    nn3 = nn2;
    {
        EVMAP *ma = m;

        fn_1_172DC(ma, &nn3->pair, pair);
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
        EVNODE **ra2 = &m->root;
        EVNODE **rp = ra2;

        fn_1_E818((M782NODE *)nn3, (M782NODE *)*rp);
    }
    if (upd != 0) {
        EVNODE **bp = &m->begin;

        *bp = nn3;
    }
    return nn3;
}

/* Listener set: allocate a node under parent, link it and rebalance. */
/* MATCH HACK */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_15904 {
extern "C" char lbl_1_data_1231[];
extern "C" void fn_1_E818(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_124B[];
typedef __tree<u32, less<u32>, lbl_1_data_1231> __set_lbl_1_data_1231;
extern "C" __set_lbl_1_data_1231::node *fn_1_15904(__set_lbl_1_data_1231 *self, __set_lbl_1_data_1231::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_124B);
    }
    __set_lbl_1_data_1231::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_E818(added, self->root());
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

extern void fn_1_131C8(EVMAP *m, s32 key, M782FUNCTOR *f);

#pragma dont_inline off
/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_144C4 {
extern "C" __iterator fn_1_144C4(__int_map *self, const s32 &key)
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

#define IT ((FNNODE **)itp)
#pragma dont_inline off
#pragma auto_inline off
static inline FNNODE *FnParentInc(FNNODE **pn)
{
    u32 *pq = &(*pn)->parent;

    return (FNNODE *)(*pq & ~1);
}

/* Tree iterator ++ (works for both node types). */
void fn_1_145D0(void *itp)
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
        while (*IT != FnParentInc(IT)->left) {
            *IT = FnParentInc(IT);
        }
        *IT = FnParentInc(IT);
    }
}
#pragma auto_inline reset
#pragma dont_inline on
#undef IT

/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_14428(FNSET *s, M782FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_156DC(&tmp, s, key);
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

        fn_1_161DC(s, px);
    }
    return 1;
}

#pragma dont_inline off
/* Event map dtor (clears the tree, frees the map). */
EVMAP *fn_1_14330(EVMAP *m, s16 del)
{
    if (m != 0) {
        EVNODE **p = EvRoot(m);

        if (*p != 0) {
            EVNODE **q = EvRoot(m);

            fn_1_14688(m, *q);
        }
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}

/* Listener set dtor. */
FNSET *fn_1_143AC(FNSET *s, s16 del)
{
    if (s != 0) {
        FNNODE **p = FnRoot(s);

        if (*p != 0) {
            FNNODE **q = FnRoot(s);

            fn_1_14FFC(s, *q);
        }
        if (del > 0) {
            fn_1_F210(s);
        }
    }
    return s;
}
#pragma dont_inline on

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_13374(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_14FFC(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}

EVPAIR *fn_1_13408(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_14FFC(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}

/* Remove a listener functor from every key's set. */
void fn_1_1349C(EVMAP *m, M782FUNCTOR *f)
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
        s = &pr->set;

        fn_1_14428(s, &f);
        fn_1_145D0(&it);
    }
}

/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_1352C(void *self)
{
    M782EVHUB *hub;

    lbl_1_bss_4 = self;
    hub = fn_1_F110(sizeof(M782EVHUB));
    if (hub != 0) {
        M782EVHUB *h = hub;
        M782VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M782EVHUB *h3;
        M782EVHUB *h2;
        M782VEC *v;
        M782VEC *v2;

        h2 = h;
        fn_1_14FBC(h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_17ED4((struct M782PQ_s *)&h->queue, &t2, &vec);
        fn_1_17450(&vec, 0);
        lbl_1_bss_80 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_5A0;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* Hub holder dtor. */
void *fn_1_13600(void *self, s16 del)
{
    if (self != 0) {
        M782EVHUB *tmp = lbl_1_bss_80;
        M782EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_80 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_17450(&hub->queue, 0);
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

                        fn_1_14688(hub, *q1);
                    }
                }
            }
            fn_1_F210(hub);
        }
        if (self != 0) {
            lbl_1_bss_4 = NULL;
        }
        if (del > 0) {
            fn_1_F210(self);
        }
    }
    return self;
}

/* Per-frame: advance the hub clock and fire every queued event that is due. */
void fn_1_13704(void)
{
    M782EVHUB *tmp = lbl_1_bss_80;
    M782EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M782VEC *q;

        t = fn_1_17230((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M782QENT *e1 = (M782QENT *)*dp;
            M782QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_137D4(hub, (M782MSG *)e);
            fn_1_17DBC(q);
        }
    }
}

/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M782FunctorV {
public:
    virtual ~M782FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" s32 fn_1_1399C(M782FUNCTOR *f, void *arg)
{
    ((M782FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

#pragma dont_inline on


/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_144C4(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M782CALLER f; \
            M782CALLER g; \
            M782CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1399C; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_145D0(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_11D0, (mp)->key); \
        } \
    }

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_137D4 {
extern "C" void fn_1_145D0(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1399C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11D0[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_145D0(cursor.position);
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
extern "C" __iterator fn_1_144C4(__channel_map *self, const s32 &key);
extern "C" void fn_1_137D4(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_144C4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1399C), packet));
            return;
        }
    }
    printf(lbl_1_data_11D0, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_139DC {
extern "C" void fn_1_145D0(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1399C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11D0[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_17E40(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_80;
extern "C" const f32 lbl_1_rodata_5A0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_145D0(cursor.position);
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
extern "C" __iterator fn_1_144C4(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_144C4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1399C), packet));
            return;
        }
    }
    printf(lbl_1_data_11D0, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_80; }
extern "C" void fn_1_139DC(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_5A0) {
            fn_1_17E40(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

void fn_1_13C58(void *p)
{
    *(void **)p = lbl_1_data_A0;
    *(void **)p = lbl_1_data_1208;
}

/* Listener base dtor: unregister from every key. */
void * fn_1_13C74(void *p, s16 del)
{
    FNSET *s;
#define self ((M782FUNCTOR *)p)
    if (self != 0) {
        EVNODE *b0;
        EVNODE *e2;
        M782EVHUB *hub;
        M782EVHUB *tmp;

        self->vtbl = lbl_1_data_1208;
        tmp = lbl_1_bss_80;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M782FUNCTOR *fp;
            EVNODE **bp;
            EVNODE *e0;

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
                s = &pr->set;

                fn_1_14428(s, &fp);
                fn_1_145D0(&it);
            }
        }
        if (self != 0) {
            self->vtbl = lbl_1_data_A0;
        }
        if (del > 0) {
            fn_1_F210(self);
        }
    }
    return p;
#undef self
}

/* Register functor f for event key on the hub. */
void fn_1_13D60(void *f, s32 key)
{
    M782EVHUB *hub;
    M782EVHUB *tmp = lbl_1_bss_80;

    hub = tmp;
    fn_1_131C8(&hub->map, key, f);
}

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_13DB4 {
extern "C" void fn_1_145D0(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1399C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11D0[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_17E40(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_80;
extern "C" const f32 lbl_1_rodata_5A0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_145D0(cursor.position);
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
extern "C" __iterator fn_1_144C4(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_144C4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1399C), packet));
            return;
        }
    }
    printf(lbl_1_data_11D0, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_80; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_5A0) {
            fn_1_17E40(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_13DB4(s32 channel, u32 value, void *context, f32 delay)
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

#pragma dont_inline reset

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_14078 {
extern "C" void fn_1_145D0(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1399C(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11D0[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_17E40(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_80;
extern "C" const f32 lbl_1_rodata_5A0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_145D0(cursor.position);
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
extern "C" __iterator fn_1_144C4(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_144C4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1399C), packet));
            return;
        }
    }
    printf(lbl_1_data_11D0, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_80; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_5A0) {
            fn_1_17E40(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_14078(s32 channel, u32 value, f32 delay)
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

#pragma dont_inline reset

/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_131C8 {
extern "C" void fn_1_14FFC(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_1569C(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_15598(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_1545C(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_1569C(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_15598(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_14FFC(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_1545C(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_170F8(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_144C4(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_14E68(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_144C4(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_14E68(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_131C8(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_170F8(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline reset

/* ---- Slice 0x15A50-0x188F0: listener set copy / erase, event queue heap, broadcaster ---- */
#pragma dont_inline on

/* Delayed event queue: vector<M782QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M782PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M782QENT *data;
    /* 0xC */ u8 cmp;
} M782PQ;

typedef struct M782BcPair_s {
    s32 key;
    M782FUNCTOR *f;
} BCPAIR;

/* Broadcaster map: std::map<s32, M782FUNCTOR *>. Node 0x14: left, right, parent|red, pair. */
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

static char lbl_1_data_121C[21];
static void * lbl_1_data_1288[4];
static char lbl_1_data_1266[34];
static const f64 lbl_1_rodata_5C8[41];
extern void fn_1_18FDC(BCMAP *m, u8 *a, u8 *b);
extern void fn_1_18A9C(BCMAP *m, BCNODE *n);
extern void fn_1_18F08(BCNODE **out, BCMAP *m, BCPAIR *pair);
extern void fn_1_1896C(BCNODE **out, BCMAP *m, s32 *key);
extern void fn_1_18A04(BCNODE **out, BCMAP *m, s32 *key);
extern void fn_1_176B8(M782VEC *q, M782QENT *pos, u32 n, M782QENT *val);
extern void fn_1_17538(M782VEC *q, M782QENT *first, M782QENT *last, u8 *a);
extern void fn_1_17FB8(M782QENT *first, M782QENT *last, u8 *cmp);
extern void fn_1_180E0(M782QENT *first, M782QENT *last, u8 *cmp);
extern void fn_1_18204(M782QENT *first, M782QENT *last, u8 *cmp);
extern void fn_1_1838C(M782QENT *first, s32 len, s32 hole, M782QENT *val, u8 *cmp);
extern void fn_1_174DC(void *v);
extern void *fn_1_18478(s32 size, void *p);
extern void fn_1_18480(char *msg);
extern void *fn_1_173EC(void *alloc, u32 n, void *hint);
extern void fn_1_173B8(void *alloc, s32 *dst, s32 *src);
extern void fn_1_16140(u32 *p, u8 red);
extern void fn_1_1616C(FNNODE *n, u8 red);
extern u8 fn_1_16198(FNNODE *n);
extern void fn_1_161C8(u32 *p, u32 v);
extern void fn_1_16318(FNNODE *z, FNNODE *root);

/* Tree node colour helpers (bit 0 of parent = red). */
void fn_1_16140(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_1616C(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_16198(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

/* Set the parent pointer, keep the colour bit. */
void fn_1_161C8(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

/* Copy one inner (level 3) node; its children are copied by real recursive calls. */
#define FN_COPY3(c, s, par, fld) \
    c = fn_1_173EC(fn_1_14E50(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_15A50(dst, (s)->left); \
        fn_1_161C8(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_15A50(dst, (s)->right); \
        fn_1_161C8(&c->right->parent, (u32)c); \
    } \
    fn_1_173B8(fn_1_14E58(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_1616C(c, fn_1_16198(s)); \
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
        FNNODE *tmp = fn_1_F110(0x10); \
        if (tmp == 0) { \
            fn_1_18480(lbl_1_data_1231); \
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
        M782FUNCTOR **kp = &p->key; \
        fn_1_14E58(dst); \
        kp = fn_1_18478(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_16198(s); \
        fn_1_16140(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

/* Copy a listener subtree. */
FNNODE *fn_1_15A50(FNSET *dst, FNNODE *src)
{
    /* MATCH HACK */
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M782FUNCTOR **volatile vb0;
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
    M782FUNCTOR **volatile v80;
    M782FUNCTOR **volatile v7c;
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
    M782FUNCTOR **volatile v50;
    M782FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M782FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M782FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M782FUNCTOR **volatile v10;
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
    vbc = fn_1_F110(0x10);
    if (vbc == 0) {
        fprintf(__files + 0xA0, lbl_1_data_1231);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_F110(0x10);
        if (v9c == 0) {
            fn_1_18480(lbl_1_data_1231);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_173EC(fn_1_14E50(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_15A50(dst, ls1->left);
                fn_1_161C8(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_15A50(dst, ls1->right);
                fn_1_161C8(&c3a->right->parent, (u32)c3a);
            }
            fn_1_173B8(fn_1_14E58(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1616C(c3a, fn_1_16198(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_173EC(fn_1_14E50(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_15A50(dst, ls2->left);
                fn_1_161C8(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_15A50(dst, ls2->right);
                fn_1_161C8(&c3b->right->parent, (u32)c3b);
            }
            fn_1_173B8(fn_1_14E58(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1616C(c3b, fn_1_16198(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_14E58(dst);
        if ((v80 = fn_1_18478(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M782FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_16198(s2a);
        v2c = v78 = p2a;
        fn_1_16140(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_F110(0x10);
        if (v6c == 0) {
            fn_1_18480(lbl_1_data_1231);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_173EC(fn_1_14E50(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_15A50(dst, ls3->left);
                fn_1_161C8(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_15A50(dst, ls3->right);
                fn_1_161C8(&c3c->right->parent, (u32)c3c);
            }
            fn_1_173B8(fn_1_14E58(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1616C(c3c, fn_1_16198(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_173EC(fn_1_14E50(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_15A50(dst, ls4->left);
                fn_1_161C8(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_15A50(dst, ls4->right);
                fn_1_161C8(&c3d->right->parent, (u32)c3d);
            }
            fn_1_173B8(fn_1_14E58(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1616C(c3d, fn_1_16198(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_14E58(dst);
        if ((v50 = fn_1_18478(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M782FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_16198(s2b);
        v14 = v48 = p2b;
        fn_1_16140(&v48->parent, v0a != 0);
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

/* set::erase(iterator): advance the iterator to the successor, keep begin up to date, unlink, free. */
#pragma dont_inline off
static FNNODE *FnParentOf(FNNODE **pn)
{
    u32 *pq = &(*pn)->parent;

    return (FNNODE *)(*pq & ~1);
}

/* MATCH HACK */
#pragma cplusplus on
namespace std {
namespace __fn_1_161DC {
extern "C" void fn_1_16318(__node_base *removed, __node_base *root);
extern "C" void fn_1_161DC(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_16318(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

#define RB_PAR(n) ((FNNODE *)((n)->parent & ~1u))
#define RB_RED(n) (((n)->parent & 1) != 0)
#define RB_SETPAR(n, p) ((n)->parent = (u32)(p) | ((n)->parent & 1))
#define RB_SETRED(n) ((n)->parent |= 1)
#define RB_SETBLK(n) ((n)->parent &= ~1u)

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

/* Red-black erase fixup (the root is passed by value; the root's parent is the header node). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16318 {
extern "C" void fn_1_16318(__node_base *removed, __node_base *root)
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

#pragma dont_inline reset

/* Pair ctor: key plus a copy of the listener set. */
EVPAIR *fn_1_170F8(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_15598(dst, set);
    return self;
}

/* Listener set dtor shape. */
#pragma dont_inline off
void *fn_1_17150(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_14FFC(S, *q);
            }
        }
        if (del > 0) {
            fn_1_F210(S);
        }
    }
    return S;
#undef S
}
#pragma dont_inline on

/* Release of the holder: clears the singleton. */
void *fn_1_171D4(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4 = NULL;
        if (del > 0) {
            fn_1_F210(thisP);
        }
    }
    return thisP;
}

/* Frames to seconds (x * 1/60). */
f32 fn_1_17230(f32 x)
{
    return lbl_1_rodata_5C8[0] * x;
}

/* Empty allocator hooks. */
void fn_1_17248(void *p)
{
}

void fn_1_1724C(void *p)
{
}

void *fn_1_17250(void *p)
{
    return p;
}

void fn_1_17254(void *p)
{
}

void fn_1_17258(void *p)
{
}

/* operator delete(allocator, ptr, n). */
void fn_1_1725C(void *alloc, void *p, s32 n)
{
    fn_1_F210(p);
}

void fn_1_17284(void *alloc, void *p)
{
}

void fn_1_17288(void *alloc, void *p, s32 n)
{
    fn_1_F210(p);
}

/* Destroy a map value (pair with a listener set). */
void fn_1_172B0(void *alloc, void *elem)
{
    fn_1_13374(elem, -1);
}

extern EVPAIR *fn_1_17330(EVPAIR *dst, EVPAIR *src);
extern FNSET *fn_1_1737C(FNSET *dst, FNSET *src);

/* Construct a pair in place (placement new with a null check). */
void fn_1_172DC(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_17330(p, srcv);
    }
}

EVPAIR *fn_1_17330(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1737C(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_1737C(FNSET *dst, FNSET *src)
{
    fn_1_15598(dst, src);
    return dst;
}

/* Construct a word in place. */
void fn_1_173B8(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

/* allocate(n) for 16 byte elements. */
void *fn_1_173EC(void *alloc, u32 n, void *hint)
{
    void *p = fn_1_F110(n << 4);

    if (p == 0) {
        fprintf(__files + 0xA0, lbl_1_data_1231);
        fn_800F6464();
    }
    return p;
}

/* vector<M782QENT> dtor shape: clear, free the buffer, free the object. */
void *fn_1_17450(void *vp, s16 del)
{
#define v ((M782VEC *)vp)
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_174DC(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_F210(d);
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
#undef v
}

#pragma dont_inline off
static M782QENT *M782_QEntDtor(M782QENT *x)
{
    return x;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_174DC {
extern "C" void fn_1_174DC(__vector<__words<4> > *self)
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


#pragma dont_inline on

/* ---- delayed event queue: std::priority_queue<M782QENT> (min-heap on time) ---- */

#pragma dont_inline off
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M782QENT *a, M782QENT *b)
{
    s32 r = a->time > b->time;

    return r;
}

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

/* make_heap. */
static inline void QEntAdjustHeap(M782QENT *first, s32 n, s32 hole, M782QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1838C(first, n, hole, val, pc);
}
void fn_1_18204(M782QENT *first, M782QENT *volatile last, u8 *cmp)
{
    s32 n;
    s32 parent;
    s32 ci;
    s32 child;
    M782QENT *cl;
    M782QENT *cr;
    M782QENT *cp;
    M782QENT *pp;

    n = ((M782QENT *)last) - ((M782QENT *)first);
    if (n >= 2) {
        pp = ((M782QENT *)first) + (parent = (n - 2) / 2);
        ci = (parent + 1) * 2;
        cr = ((M782QENT *)first) + ci;
        cl = cr - 1;
        child = ci;
        cp = cr;
        if (ci == n || QEntGt(cr, cl)) {
            child--;
            cp = cl;
        }
        for (;;) {
            if (QEntGt(pp, cp)) {
                M782QENT tmp;

                (tmp).msg = (pp)->msg;      (tmp).time = (pp)->time;
                (pp)->msg.key = (cp)->msg.key;      (pp)->msg.b = (cp)->msg.b;      (pp)->msg.c = (cp)->msg.c;      (pp)->time = (cp)->time;
                QEntAdjustHeap(((M782QENT *)first), n, child, &tmp, *cmp);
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

/* push_heap. */
void fn_1_17FB8(M782QENT *first, M782QENT *last, u8 *cmp)
{
    s32 parent;
    s32 n = last - first;
    M782QENT *pp;
    M782QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M782QENT tmp;

            QENT_TMP(tmp, cp)
            do {
                QENT_COPY(cp, pp)
                cp = pp;
                if (cp == first) {
                    break;
                }
                parent--;
                parent = parent / 2;
                pp = first + parent;
            } while (QEntGt(pp, &tmp));
            QENT_COPY(cp, &tmp)
        }
    }
}

/* pop_heap. */
void fn_1_180E0(M782QENT *first, M782QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M782QENT t2;
    M782QENT t1;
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
            fn_1_1838C(first, n, 0, &t2, pc);
        }
    }
}
#pragma dont_inline on


/* priority_queue ctor from a vector: copy the elements, then make_heap. */
void *fn_1_17ED4(M782PQ *v, u8 *volatile cmp, M782VEC *src)
{
    M782QENT **pd1;
    M782QENT **pd2;
    M782QENT **pd3;
    M782QENT **pd4;
    M782PQ *self = v;
    M782PQ *self2 = self;
    M782VEC *srcv = src;
    M782VEC *volatile src2 = srcv;
    u8 *pc1;
    M782QENT *last;
    M782QENT *first;
    u8 *pc2;
    M782QENT *mlast;
    M782QENT *mfirst;
    u8 c2;
    u8 d1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = d1;
    pc1 = &c1;
    pd1 = (M782QENT **)&src->data;
    last = *pd1 + src->count;
    pd2 = (M782QENT **)&src->data;
    first = *pd2;
    fn_1_17538((M782VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = (M782QENT **)&v->data;
    mlast = *pd3 + v->count;
    pd4 = (M782QENT **)&v->data;
    mfirst = *pd4;
    fn_1_18204(mfirst, mlast, pc2);
    return v;
}

/* pop: pop_heap then drop the last element. */
#pragma dont_inline off


#pragma dont_inline on
/* pop: pop_heap then drop the last element. */
void fn_1_17DBC(M782VEC *q)
{
    M782QENT *e;
    u8 c;
    u8 *pc;
    M782QENT *end;
    M782QENT **pd1;
    M782QENT **pd2;
    M782QENT **pd3;
    M782QENT *first;

    c = ((M782PQ *)q)->cmp;
    pc = &c;
    pd1 = (M782QENT **)&q->data;
    end = *pd1 + q->count;
    pd2 = (M782QENT **)&q->data;
    first = *pd2;
    fn_1_180E0(first, end, pc);
    pd3 = (M782QENT **)&q->data;
    e = *pd3 + --q->count;
    (void)e;
    (void)e;
}
#pragma dont_inline reset

#pragma dont_inline reset

/* vector<M782QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_17538 {
extern "C" char lbl_1_data_121C[];
extern "C" char lbl_1_data_1231[];
extern "C" void fn_1_17538(__vector<EventEntry, lbl_1_data_1231> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_121C);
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

#pragma dont_inline reset

/* vector<M782QENT>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_176B8 {
extern "C" char lbl_1_data_1231[];
extern "C" char lbl_1_data_1266[];
extern "C" void fn_1_176B8(__vector<EventEntry, lbl_1_data_1231> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_1266);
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
            __vector<EventEntry, lbl_1_data_1231> temporary(self->allocator_ref());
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

#pragma dont_inline reset

/* ---- event broadcaster (std::map<s32, M782FUNCTOR *> of listeners) ---- */

void *fn_1_18478(s32 size, void *p)
{
    return p;
}

/* Print the message and abort (allocation failure). */
void fn_1_18480(char *msg)
{
    fprintf(__files + 0xA0, msg);
    fn_800F6464();
}

typedef struct M782FVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M782FUNCTOR *(*dtor)(M782FUNCTOR *f, s16 del);
    /* 0xC */ void (*call)(M782FUNCTOR *f, s32 *ev);
} M782FVTBL;

#pragma dont_inline off
static BCNODE **BcRoot(BCMAP *m)
{
    return &m->root;
}
#pragma dont_inline on

/* Broadcaster ctor: listener base, then a new empty map. */
M782BCAST *fn_1_184BC(M782BCAST *b, s32 arg)
{
    BCMAP *m;
    BCMAP *t;
    BCMAP *self;
    BCMAP *res;
    BCMAP *base;
    u8 cmp[2];

    fn_1_13C58(b);
    b->vtbl = &lbl_1_data_1288;
    m = fn_1_F110(0x10);
    if (m != 0) {
        self = m;
        base = self;
        fn_1_18FDC(base, &cmp[0], &cmp[1]);
        res = self;
        m = res;
    }
    t = m;
    b->tree = t;
    fn_1_13D60(b, arg);
    return b;
}

#pragma dont_inline off
/* Broadcaster dtor: delete every listener, free the map. */
#pragma cplusplus on
namespace std {
namespace __fn_1_18550 {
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
extern "C" void fn_1_145D0(const __node_base *&position);
extern "C" void *lbl_1_data_1288[];
extern "C" void fn_1_18A9C(__callback_map *self, void *node);
extern "C" void fn_1_13C74(Registry *self, s16 mode);
extern "C" Registry *fn_1_18550(Registry *self, s16 mode)
{
    if (self) {
        self->vtable = lbl_1_data_1288;
        __callback_map &map = self->callbacks();
        __iterator position = map.begin();
        __iterator finish = map.end();
        for (; !(position == finish); fn_1_145D0(position.position)) {
            delete __callback_of(position).second;
        }
        if (&self->map) {
            __callback_map *old = self->map;
            if (old) {
                if (old) {
                    if (old) {
                        if (old->root()) {
                            fn_1_18A9C(old, old->root());
                        }
                    }
                }
                STD_DELETE(old);
            }
        }
        fn_1_13C74(self, 0);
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

/* Register functor f under key. */
void fn_1_18690(M782BCAST *b, M782FUNCTOR *f, s32 key)
{
    BCNODE *out;
    BCPAIR pair;
    BCMAP *mp;
    BCMAP *m;

    pair.key = key;
    pair.f = f;
    m = b->tree;
    mp = m;
    fn_1_18F08(&out, mp, &pair);
}

/* Call every listener registered for the event's key. */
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

typedef SPRPAIR TREEPAIR;

typedef SPRNODE TREENODE;

typedef SPRCACHE TREE;

typedef struct M751Listener_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE *map;
} M782LISTENER;

#pragma cplusplus on
struct M782VFunctor {
    virtual M782VFunctor *Dtor(s16 del);
    virtual void Call(void *arg);
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void fn_1_186F8(M782LISTENER *b, s32 *ev)
{
    TREE *m = b->map;
    TREE *mp = m;
    TREENODE *volatile it;
    TREENODE *volatile end;
    TREENODE *lo;
    TREENODE *hi;

    fn_1_1896C((BCNODE * *)(&lo), (BCMAP *)mp, ev + 1);
    it = lo;
    fn_1_18A04((BCNODE * *)(&hi), (BCMAP *)mp, ev + 1);
    end = hi;
    while (it != end) {
        TREEPAIR *pr = &it->pair;

        ((M782VFunctor *)pr->val)->Call(ev);
        fn_1_145D0((TREENODE **)&it);
    }
}
#pragma cplusplus reset


#pragma dont_inline off
/* Pointer holder dtor: free the map the holder points to. */
void *fn_1_187A0(void **pp, s16 del)
{
    if (pp != 0) {
        BCMAP *t = *pp;

        if (t != 0) {
            if (t != 0) {
                if (t != 0) {
                    BCNODE **p = BcRoot(t);

                    if (*p != 0) {
                        BCNODE **q = BcRoot(t);

                        fn_1_18A9C(t, *q);
                    }
                }
            }
            fn_1_F210(t);
        }
        if (del > 0) {
            fn_1_F210(pp);
        }
    }
    return pp;
}

#pragma dont_inline on

/* Map dtor shape: free the tree, then the map. */
#pragma dont_inline off
BCMAP *fn_1_18840(BCMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            BCNODE **p = BcRoot(m);

            if (*p != 0) {
                BCNODE **q = BcRoot(m);

                fn_1_18A9C(m, *q);
            }
        }
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}
#pragma dont_inline on

void fn_1_188C4(void *alloc, void *p, s32 n)
{
    fn_1_F210(p);
}

void fn_1_188EC(void *alloc, void *p)
{
}
#pragma dont_inline reset

/* ---- Slice 0x17E40-0x1B570: delayed event queue push, broadcaster map, scene object registry ---- */
#pragma dont_inline on

/* Generic std::map<s32, void *> used by the scene object registry (three instances). */
typedef struct M782RPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} RPAIR;

/* Node 0x14: left, right, parent|red, pair. */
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

/* Circular intrusive list node / list head (8 bytes). A scene object starts with one. */
typedef struct M782LNode_s {
    /* 0x0 */ struct M782LNode_s *next;
    /* 0x4 */ struct M782LNode_s *prev;
} M782LNODE;

typedef struct M782ObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *(*dtor)(void *obj, s16 del);
    /* 0xC */ void (*vf3)(void *obj);
} M782OBJVTBL;

/* Scene object: list node, vtbl, registration key (ctor fn_1_1918C, dtor fn_1_19268). */
typedef struct M782Obj_s {
    /* 0x00 */ M782LNODE link;
    /* 0x08 */ M782OBJVTBL *vtbl;
    /* 0x0C */ s32 key;
} M782OBJ;

/* Scene object registry (0x30 bytes at holder + 4, singleton bss_28): key -> list of objects, plus two
 * key -> callback maps (run before / after the object list of a message). */
typedef struct M782Reg_s {
    /* 0x00 */ RMAP objs;
    /* 0x10 */ RMAP pre;
    /* 0x20 */ RMAP post;
} M782REG;

static M782REG *lbl_1_bss_28;
static char lbl_1_data_1298[27];
static char lbl_1_data_12B3[29];
static M782OBJVTBL lbl_1_data_12D0;
static M782PTMF lbl_1_data_12E0;
static char lbl_1_data_130D[26];
static char lbl_1_data_1327[33];

extern void fn_1_1B720(M782LNODE *n);
extern void *fn_1_1B72C(void *n, s16 del);
extern void fn_1_1B7E4(M782LNODE *n, M782LNODE *head);
extern void fn_1_1B570(M782LNODE *head, void (*f)(void *));
extern void fn_1_1B6B8(void *a);
extern void fn_1_1B6BC(void *a);
extern void fn_1_1B6C0(void *a);
extern void fn_1_1B6C4(void *a);
extern void fn_1_1B6C8(void *alloc, void *p, s32 n);
extern void fn_1_1B6F0(void *alloc, void *p);
extern void fn_1_1B6F4(void *alloc, void *p, s32 n);
extern void fn_1_1B71C(void *alloc, void *p);
extern void *fn_1_1A968(void *p);
extern void *fn_1_1A970(void *p);
extern void *fn_1_1AF68(void *p);
extern void *fn_1_1AF70(void *p);
extern void *fn_1_18EFC(void *p);
extern void *fn_1_18F04(void *p);
extern void fn_1_19184(void *p);
extern void fn_1_19188(void *p);
extern void fn_1_188EC(void *alloc, void *p);
extern void fn_1_1A508(RMAP *m, RNODE *n);
extern void fn_1_1AB08(RMAP *m, RNODE *n);
extern void fn_1_1AAC8(RMAP *m, u8 *a, u8 *b);
extern void fn_1_1B0C8(RMAP *m, u8 *a, u8 *b);
extern RNODE **fn_1_1A084(RNODE **out, RMAP *m, s32 *key);
extern RNODE **fn_1_1A3FC(RNODE **out, RMAP *m, s32 *key);
extern RPAIR *fn_1_1A190(RMAP *m, s32 *key);
extern u8 fn_1_1A2B8(RMAP *m, s32 *key);
extern RINS *fn_1_1A974(RINS *out, RMAP *m, RPAIR *pair);
extern RINS *fn_1_1AF74(RINS *out, RMAP *m, RPAIR *pair);
extern RNODE *fn_1_1B108(RMAP *m, RNODE *parent, u8 left, u8 upd, RPAIR *pair);
extern RNODE *fn_1_1B270(RMAP *m, RNODE *parent, u8 left, u8 upd, RPAIR *pair);
extern void fn_1_1B3D8(RMAP *m, RNODE **it);
extern BCNODE *fn_1_1901C(BCMAP *m, BCNODE *parent, u8 left, u8 upd, BCPAIR *pair);
extern void fn_1_196F8(void *obj);
extern s32 fn_1_19CE4(s32 key);
extern void fn_1_19610(M782REG *reg, M782OBJ *obj);
static u8 lbl_1_data_12EC;
static u8 lbl_1_data_12ED;
static u8 lbl_1_data_12EE;
static u8 lbl_1_data_12EF[30];

#pragma dont_inline off
/* std::less through a spilled `this`. */
static u8 MapLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

#pragma dont_inline on

/* Delayed event queue: push an entry (insert at the end, then push_heap). */
void fn_1_17E40(M782VEC *q, M782QENT *ent)
{
    u8 c;
    M782QENT *end;
    u8 *pc;
    M782QENT *end2;
    M782QENT *first;
    M782QENT **pd1;
    M782QENT **pd2;
    M782QENT **pd3;

    pd1 = (M782QENT **)&q->data;
    end = *pd1 + q->count;
    fn_1_176B8(q, end, 1, ent);
    c = ((M782PQ *)q)->cmp;
    pc = &c;
    pd2 = (M782QENT **)&q->data;
    end2 = *pd2 + q->count;
    pd3 = (M782QENT **)&q->data;
    first = *pd3;
    fn_1_17FB8(first, end2, pc);
}

/* adjust_heap: sift the hole down, then drop `val` in. */
#pragma dont_inline off
void fn_1_1838C(M782QENT *first, s32 len, s32 hole, M782QENT *val, u8 *cmp)
{
    M782QENT *cur = first + hole;
    s32 child = (hole + 1) * 2;

    while (child <= len) {
        M782QENT *c = first + child;

        if (child == len || QEntGt(c, c - 1)) {
            child--;
            c--;
        }
        if (QEntGt(val, c)) {
            QENT_COPY(cur, c)
            cur = c;
            child++;
            child *= 2;
        } else {
            break;
        }
    }
    QENT_COPY(cur, val)
}
#pragma dont_inline on

/* Broadcaster map dtor shape (the 100E0 form). */
#pragma dont_inline off
BCMAP *fn_1_188F0(BCMAP *m, s16 del)
{
    if (m != 0) {
        BCNODE **p = BcRoot(m);

        if (*p != 0) {
            BCNODE **q = BcRoot(m);

            fn_1_18A9C(m, *q);
        }
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}

/* lower_bound(key). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1896C {
extern "C" __iterator fn_1_1896C(__int_map *self, const s32 &key)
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

/* upper_bound(key). */
#pragma cplusplus on
namespace std {
namespace __fn_1_18A04 {
extern "C" __iterator fn_1_18A04(__int_map *self, const s32 &key)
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

#define BC_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_18A9C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_18A9C(m, (c)->right); \
    } \
    fn_1_18F04(m); \
    fn_1_188EC(m, &(c)->pair); \
    fn_1_188C4(fn_1_18EFC(m), (c), 1);

#define BC_ERASE2(b) \
    if ((b)->left != 0) { \
        BCNODE *c = (b)->left; \
        BC_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        BCNODE *c = (b)->right; \
        BC_ERASE3(c) \
    } \
    fn_1_18F04(m); \
    fn_1_18EFC(m); \
    fn_1_F210(b);

#define BC_ERASE1(a) \
    if ((a)->left != 0) { \
        BCNODE *b = (a)->left; \
        BC_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        BCNODE *b = (a)->right; \
        BC_ERASE2(b) \
    } \
    fn_1_19188(m); \
    fn_1_19184(&m->root); \
    fn_1_F210(a);

/* Frees a subtree. The caller checks for null. */
void fn_1_18A9C(BCMAP *m, BCNODE *volatile n)
{
    if (n->left != 0) {
        BCNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          BCNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          BCNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18A9C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18A9C(m, (c)->right);      }      fn_1_188EC(fn_1_18F04(m), &(c)->pair);      fn_1_188C4(fn_1_18EFC((void *)((BCMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          BCNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18A9C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18A9C(m, (c)->right);      }      fn_1_188EC(fn_1_18F04(m), &(c)->pair);      fn_1_188C4(fn_1_18EFC((void *)((BCMAP *)m)), (c), 1);      }      fn_1_18F04(m);      fn_1_18EFC((void *)((BCMAP *)m));      fn_1_F210(b);      }      if ((a)->right != 0) {          BCNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          BCNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18A9C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18A9C(m, (c)->right);      }      fn_1_188EC(fn_1_18F04(m), &(c)->pair);      fn_1_188C4(fn_1_18EFC((void *)((BCMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          BCNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18A9C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18A9C(m, (c)->right);      }      fn_1_188EC(fn_1_18F04(m), &(c)->pair);      fn_1_188C4(fn_1_18EFC((void *)((BCMAP *)m)), (c), 1);      }      fn_1_18F04(m);      fn_1_18EFC((void *)((BCMAP *)m));      fn_1_F210(b);      }      fn_1_19188(m);      fn_1_19184(&m->root);      fn_1_F210(a);
    }
    if (n->right != 0) {
        BCNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          BCNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          BCNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18A9C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18A9C(m, (c)->right);      }      fn_1_188EC(fn_1_18F04(m), &(c)->pair);      fn_1_188C4(fn_1_18EFC((void *)((BCMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          BCNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18A9C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18A9C(m, (c)->right);      }      fn_1_188EC(fn_1_18F04(m), &(c)->pair);      fn_1_188C4(fn_1_18EFC((void *)((BCMAP *)m)), (c), 1);      }      fn_1_18F04(m);      fn_1_18EFC((void *)((BCMAP *)m));      fn_1_F210(b);      }      if ((a)->right != 0) {          BCNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          BCNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18A9C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18A9C(m, (c)->right);      }      fn_1_188EC(fn_1_18F04(m), &(c)->pair);      fn_1_188C4(fn_1_18EFC((void *)((BCMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          BCNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18A9C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18A9C(m, (c)->right);      }      fn_1_188EC(fn_1_18F04(m), &(c)->pair);      fn_1_188C4(fn_1_18EFC((void *)((BCMAP *)m)), (c), 1);      }      fn_1_18F04(m);      fn_1_18EFC((void *)((BCMAP *)m));      fn_1_F210(b);      }      fn_1_19188(m);      fn_1_19184(&m->root);      fn_1_F210(a);
    }
    (void)n;
    fn_1_F210(n);
}


void *fn_1_18EFC(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_18F04(void *p)
{
    return p;
}

#pragma dont_inline off
/* Broadcaster map: insert a (key, functor) pair (duplicates allowed); *out = the new node. */
#pragma cplusplus on
namespace std {
namespace __fn_1_18F08 {
extern "C" __int_map::node *fn_1_1901C(__int_map *self, __node_base *parent, bool left, bool leftmost, const __int_pair &value);
extern "C" __iterator fn_1_18F08(__int_map *self, const __int_pair &value)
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
    return fn_1_1901C(self, parent, left, leftmost, value);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

/* Broadcaster map ctor. */
void fn_1_18FDC(BCMAP *m, u8 *a, u8 *b)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *a;
    {
        BCNODE *r = (BCNODE *)&m->root;
        BCNODE **bp = &m->begin;

        *bp = r;
    }
}

/* Broadcaster map: allocate a node under parent, link it and rebalance. */
/* MATCH HACK */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1901C {
extern "C" char lbl_1_data_12B3[];
extern "C" void fn_1_E818(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1298[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_12B3> __map_lbl_1_data_12B3;
extern "C" __map_lbl_1_data_12B3::node *fn_1_1901C(__map_lbl_1_data_12B3 *self, __map_lbl_1_data_12B3::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1298);
    }
    __map_lbl_1_data_12B3::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_E818(added, self->root());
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

void fn_1_19184(void *p)
{
}

void fn_1_19188(void *p)
{
}

/* Scene object base ctor: list node, vtbl, key, then register in the registry (bss_28). */
void *fn_1_1918C(void *p, s32 key)
{
#define o ((M782OBJ *)p)
    M782LNODE *self;
    M782REG *reg;
    M782REG *reg2;

    self = (M782LNODE *)o;
    fn_1_1B720(self);
    o->vtbl = &lbl_1_data_12D0;
    o->key = key;
    reg = lbl_1_bss_28;
    reg2 = reg;
    fn_1_19610(reg2, o);
    return p;
#undef o
}

/* List node holder dtor (same shape as m784 fn_1_13208). */
void *fn_1_19210(void *n, s16 del)
{
    if (n != 0) {
        fn_1_1B72C(n, 0);
        if (del > 0) {
            fn_1_F210(n);
        }
    }
    return n;
}

/* Scene object base dtor. */
void *fn_1_19268(void *p, s16 del)
{
#define o ((M782OBJ *)p)
    if (o != 0) {
        o->vtbl = &lbl_1_data_12D0;
        if (o != 0) {
            fn_1_1B72C(o, 0);
        }
        if (del > 0) {
            fn_1_F210(o);
        }
    }
    return p;
#undef o
}

/* Registry ctor (bss_28 = this): three empty maps. */
void *fn_1_192D4(void *p)
{
#define reg ((M782REG *)p)
    u8 c1[2];
    u8 c2[2];
    u8 c3[2];
    M782REG *self;
    RMAP *m2;
    RMAP *m3;

    lbl_1_bss_28 = reg;
    self = reg;
    fn_1_1AAC8(&self->objs, &c1[0], &c1[1]);
    m2 = &reg->pre;
    fn_1_1B0C8(m2, &c2[0], &c2[1]);
    m3 = &reg->post;
    fn_1_1B0C8(m3, &c3[0], &c3[1]);
    return p;
#undef reg
}

#pragma dont_inline off
static RNODE **RRoot(RMAP *m)
{
    return &m->root;
}

/* Map dtor shape (the FAD0 form, nested null checks). */
RMAP *fn_1_19360(RMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            RNODE **p = RRoot(m);

            if (*p != 0) {
                RNODE **q = RRoot(m);

                fn_1_1AB08(m, *q);
            }
        }
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}

/* list::empty() on the circular list. */
static u8 LEmpty(M782LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

/* Registry dtor: delete every object of every key list, then the three maps. */
#pragma cplusplus on
namespace std {
namespace __fn_1_193E4 {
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
extern "C" GameObjectManager *lbl_1_bss_28;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_28;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_145D0(const __node_base *&position);
extern "C" void fn_1_1B72C(Node *self, s16 mode);
extern "C" void fn_1_1AB08(__hook_map *self, void *node);
extern "C" void fn_1_1A508(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_193E4(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_145D0(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1B72C(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1AB08(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1AB08(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1A508(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_28 = 0;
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

/* Register an object in the list of its key (creating the list on first use). */
void fn_1_19610(M782REG *reg, M782OBJ *obj)
{
    M782LNODE *nl;
    RINS *pr;
    M782LNODE *s;
    RPAIR *pp;
    M782LNODE *list;
    s32 k2t;
    M782LNODE *s2;
    RNODE *e1;
    s32 kt;
    RNODE *e0;
    RNODE *volatile it;
    RNODE *tmp;
    s32 k;
    RNODE *volatile end;

    kt = obj->key;
    k = kt;
    (M782NODE *)fn_1_1A084((RNODE * *)((M782NODE **)&tmp), (RMAP *)&reg->objs, (s32 *)&k);
    it = tmp;
    e0 = (RNODE *)&reg->objs.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        s32 volatile k2;
        M782LNODE *volatile nl2;
        RINS res;
        RPAIR pair;

        nl = fn_1_F110(8);
        if (nl != 0) {
            s = nl;
            fn_1_1B720(s);
            s2 = s;
            nl = s2;
        }
        nl2 = nl;
        k2t = obj->key;
        k2 = k2t;
        pair.key = k2;
        pair.val = nl2;
        (RINS *)fn_1_1A974((RINS *)&res, (RMAP *)&reg->objs, (RPAIR *)&pair);
        pr = &res;
        it = pr->it;
    }
    pp = &it->pair;
    list = pp->val;
    (void)obj; /* MATCH HACK */
    fn_1_1B7E4((M782LNODE *)obj, list);
}

/* Calls the object's virtual slot 3. */
#pragma cplusplus on
class M782ObjV {
public:
    void *link[2];
    virtual ~M782ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" void fn_1_196F8(void *obj)
{
    ((M782ObjV *)obj)->update();
}
#pragma cplusplus off

#pragma dont_inline on


/* Event handler: run the pre hook of the entry's key, update every object of its group, then the post hook. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1972C {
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
extern "C" __iterator fn_1_1A3FC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1A190(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1A2B8(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1AF74(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1AF74(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1A3FC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1A190(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_28;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_28;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1972C(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_19CE4(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1B570((M782LNODE *)entry.second, fn_1_196F8);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
extern void fn_1_1972C(); /* C view of the handler above, for the ptmf table */

/* Per frame: call (reg->*lbl_1_data_12E0.mfn)(&node->pair) for every key of the object map. */
#pragma cplusplus on
typedef void (M782Cls::*M782PMFARG)(void *);
extern "C" void fn_1_19898(void)
{
    M782BOUND b3;
    M782BOUND b2;
    M782BOUND b;
    M782PTMF m3;
    M782PTMF m1;
    M782PTMF m2;
    RNODE *volatile it;
    RNODE *volatile it0;
    RNODE *volatile end;
    RNODE *volatile end0;
    M782REG *volatile t1;
    M782REG *volatile t2;
    M782PTMF *volatile pm3;
    M782BOUND *volatile pb0;
    M782BOUND *volatile pb1;
    RNODE *volatile e0;
    RNODE *volatile *volatile pe1;
    RNODE *volatile *volatile pi1;
    RPAIR *volatile pp0;
    M782REG *reg;
    M782BOUND *pb;
    M782BOUND *pb2;
    RNODE *volatile *pe;
    RNODE *volatile *pe2;
    RNODE **pbeg;
    RNODE *volatile *pi;
    RNODE *volatile *pi2;
    M782REG *ra;
    M782REG *rb;
    RPAIR *pp;
    M782REG *rc;
    void *o;
    RNODE *e1;
    RNODE *b0;

    t1 = (M782REG *)lbl_1_bss_28;
    t2 = t1;
    reg = t2;
    m1 = *(M782PTMF *)&lbl_1_data_12E0;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rc = reg;
    *(M782PTMF *)&b.mfn = m3;
    pb0 = &b;
    pb = pb0;
    b.obj = rc;
    pb1 = &b;
    pb2 = &b;
    b2 = *pb2;
    ra = reg;
    e0 = (RNODE *)&ra->objs.root;
    e1 = e0;
    end0 = e1;
    pe = &end0;
    pe1 = &end0;
    pe2 = &end0;
    end = *pe2;
    rb = reg;
    pbeg = &rb->objs.begin;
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
        o = b2.obj;
        (((M782Cls *)o)->*(*(M782PMFARG *)&b2.mfn))(pp);
        fn_1_145D0((RNODE **)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset

/* Set (or clear, with fn == 0) the pre callback of a key. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_19A48 {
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
extern "C" __iterator fn_1_1A3FC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1A190(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1A2B8(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1AF74(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1AF74(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1A3FC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1A190(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_28;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_28;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_19A48(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1A2B8(&manager->preUpdate, category);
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

/* Same for the post callback. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_19B50 {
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
extern "C" __iterator fn_1_1A3FC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1A190(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1A2B8(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1AF74(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1AF74(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1A3FC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1A190(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_28;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_28;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_19B50(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1A2B8(&manager->postUpdate, category);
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


/* Object list of a key, or NULL. */
M782LNODE *fn_1_19C58(s32 key)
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

    a = lbl_1_bss_28;
    b = a;
    reg = b;
    fn_1_1A084(&tmp, (struct M782RMap_s *)reg, &key);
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

/* Number of objects registered under a key. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_19CE4 {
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
extern "C" __iterator fn_1_1A084(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1A084(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_28;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_28;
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
extern "C" s32 fn_1_19CE4(s32 category)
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

/* Collect the objects registered under a key into a vector. */
void fn_1_19DD8(s32 key, M782VEC *vec)
{
    struct {
        M782LNODE *n;
    } cur;
    RNODE *volatile end;
    RNODE *found;
    RNODE *volatile it;
    s32 keyc;
    M782LNODE *volatile t1;
    M782LNODE *volatile t2;
    M782LNODE *volatile hd;
    void **volatile pos;
    M782LNODE *volatile t1b;
    M782LNODE *volatile t2b;
    M782LNODE *q;
    M782LNODE *lst;
    M782LNODE *head;
    M782REG *tmp3;
    M782LNODE *q2;
    RPAIR *pp;
    void **pd;
    M782LNODE *hd2;
    M782REG *reg;
    M782REG *r23;
    RNODE *e2;
    M782REG *tmp;
    M782REG *tmp2;
    RNODE *e1;

    vec->count = 0;
    keyc = key;
    tmp = lbl_1_bss_28;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1A084(&found, &reg->objs, &keyc);
    it = found;
    r23 = tmp3;
    e1 = (RNODE *)&r23->objs.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        head = NULL;
    } else {
        pp = &it->pair;
        head = pp->val;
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
            pd = (void **)&vec->data;
            pos = (void **)*pd + vec->count;
            fn_1_2B6C(vec, pos, 1, (void **)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}

#pragma dont_inline off
RMAP *fn_1_19F08(RMAP *m, s16 del)
{
    if (m != 0) {
        RNODE **p = RRoot(m);

        if (*p != 0) {
            RNODE **q = RRoot(m);

            fn_1_1AB08(m, *q);
        }
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}

RMAP *fn_1_19F84(RMAP *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            RNODE **p = RRoot(m);

            if (*p != 0) {
                RNODE **q = RRoot(m);

                fn_1_1A508(m, *q);
            }
        }
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}

RMAP *fn_1_1A008(RMAP *m, s16 del)
{
    if (m != 0) {
        RNODE **p = RRoot(m);

        if (*p != 0) {
            RNODE **q = RRoot(m);

            fn_1_1A508(m, *q);
        }
        if (del > 0) {
            fn_1_F210(m);
        }
    }
    return m;
}

/* lower_bound-style find on the objects map: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A084 {
extern "C" __iterator fn_1_1A084(__int_map *self, const s32 &key)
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

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A190 {
extern "C" __int_map::node *fn_1_1B270(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1A190(__int_map *self, const s32 &key)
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
        return fn_1_1B270(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* map::erase(key): true if it was there. */
typedef struct M751RegIter_s {
    /* 0x0 */ RNODE *n;
} REGITER;

u8 fn_1_1A2B8(RMAP *m, s32 *key)
{
    REGITER res2;
    REGITER res;
    REGITER endit;
    REGITER it;
    RNODE *cur;
    RNODE *best;
    s32 *ka;
    s32 *kb;
    RNODE **rp;
    RNODE *best2;
    RNODE *e4;
    RNODE *e2;
    RNODE **ra;
    RNODE **ba;
    u8 *cp;
    RNODE **ea;
    u8 *cp2;
    u8 *volatile c;
    u8 *volatile c2;
    RNODE *volatile e;
    RNODE *volatile e3;
    REGITER *volatile pit;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (RNODE *)ba;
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
    if (best == (RNODE *)ea || (kb = &best->pair.key, cp2 = &m->cmp, c2 = cp2, (u8)(*key < *kb) != 0)) {
        e = (RNODE *)&m->root;
        e2 = e;
        res.n = e2;
    } else {
        best2 = best;
        res.n = best2;
    }
    res2 = res;
    e3 = (RNODE *)&m->root;
    e4 = e3;
    endit.n = e4;
    if (res2.n == endit.n) {
        return 0;
    }
    it = res2;
    pit = &it;
    fn_1_1B3D8(m, &pit->n);
    return 1;
}

/* Same find as 1A084, used for the callback maps. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A3FC {
extern "C" __iterator fn_1_1A3FC(__int_map *self, const s32 &key)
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

#define RA_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1A508(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1A508(m, (c)->right); \
    } \
    fn_1_1A970(m); \
    fn_1_1B6F0(m, &(c)->pair); \
    fn_1_1B6C8(fn_1_1A968(m), (c), 1);

#define RA_ERASE2(b) \
    if ((b)->left != 0) { \
        RNODE *c = (b)->left; \
        RA_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        RNODE *c = (b)->right; \
        RA_ERASE3(c) \
    } \
    fn_1_1A970(m); \
    fn_1_1A968(m); \
    fn_1_F210(b);

#define RA_ERASE1(a) \
    if ((a)->left != 0) { \
        RNODE *b = (a)->left; \
        RA_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        RNODE *b = (a)->right; \
        RA_ERASE2(b) \
    } \
    fn_1_1B6BC(m); \
    fn_1_1B6B8(&m->root); \
    fn_1_F210(a);

/* Frees a subtree. The caller checks for null. */
void fn_1_1A508(RMAP *m, RNODE *volatile n)
{
    if (n->left != 0) {
        RNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          RNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1A508(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A508(m, (c)->right);      }      fn_1_1B6F0(fn_1_1A970(m), &(c)->pair);      fn_1_1B6C8(fn_1_1A968((void *)((RMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1A508(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A508(m, (c)->right);      }      fn_1_1B6F0(fn_1_1A970(m), &(c)->pair);      fn_1_1B6C8(fn_1_1A968((void *)((RMAP *)m)), (c), 1);      }      fn_1_1A970(m);      fn_1_1A968((void *)((RMAP *)m));      fn_1_F210(b);      }      if ((a)->right != 0) {          RNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1A508(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A508(m, (c)->right);      }      fn_1_1B6F0(fn_1_1A970(m), &(c)->pair);      fn_1_1B6C8(fn_1_1A968((void *)((RMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1A508(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A508(m, (c)->right);      }      fn_1_1B6F0(fn_1_1A970(m), &(c)->pair);      fn_1_1B6C8(fn_1_1A968((void *)((RMAP *)m)), (c), 1);      }      fn_1_1A970(m);      fn_1_1A968((void *)((RMAP *)m));      fn_1_F210(b);      }      fn_1_1B6BC(m);      fn_1_1B6B8(&m->root);      fn_1_F210(a);
    }
    if (n->right != 0) {
        RNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          RNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1A508(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A508(m, (c)->right);      }      fn_1_1B6F0(fn_1_1A970(m), &(c)->pair);      fn_1_1B6C8(fn_1_1A968((void *)((RMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1A508(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A508(m, (c)->right);      }      fn_1_1B6F0(fn_1_1A970(m), &(c)->pair);      fn_1_1B6C8(fn_1_1A968((void *)((RMAP *)m)), (c), 1);      }      fn_1_1A970(m);      fn_1_1A968((void *)((RMAP *)m));      fn_1_F210(b);      }      if ((a)->right != 0) {          RNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1A508(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A508(m, (c)->right);      }      fn_1_1B6F0(fn_1_1A970(m), &(c)->pair);      fn_1_1B6C8(fn_1_1A968((void *)((RMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1A508(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1A508(m, (c)->right);      }      fn_1_1B6F0(fn_1_1A970(m), &(c)->pair);      fn_1_1B6C8(fn_1_1A968((void *)((RMAP *)m)), (c), 1);      }      fn_1_1A970(m);      fn_1_1A968((void *)((RMAP *)m));      fn_1_F210(b);      }      fn_1_1B6BC(m);      fn_1_1B6B8(&m->root);      fn_1_F210(a);
    }
    (void)n;
    fn_1_F210(n);
}

void *fn_1_1A968(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_1A970(void *p)
{
    return p;
}

#pragma dont_inline off
/* Objects map: insert a (key, list) pair if the key is new. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A974 {
extern "C" const bool lbl_1_data_12EE;
extern "C" const bool lbl_1_data_12EF;
extern "C" __int_map::node *fn_1_1B108(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1A974(__int_map *self, const __int_pair &value)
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
        p = fn_1_1B108(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_12EE);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_12EF);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

/* Objects map ctor. */
void fn_1_1AAC8(RMAP *m, u8 *a, u8 *b)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *a;
    {
        RNODE *r = (RNODE *)&m->root;
        RNODE **bp = &m->begin;

        *bp = r;
    }
}

#define RB_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1AB08(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1AB08(m, (c)->right); \
    } \
    fn_1_1AF70(m); \
    fn_1_1B71C(m, &(c)->pair); \
    fn_1_1B6F4(fn_1_1AF68(m), (c), 1);

#define RB_ERASE2(b) \
    if ((b)->left != 0) { \
        RNODE *c = (b)->left; \
        RB_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        RNODE *c = (b)->right; \
        RB_ERASE3(c) \
    } \
    fn_1_1AF70(m); \
    fn_1_1AF68(m); \
    fn_1_F210(b);

#define RB_ERASE1(a) \
    if ((a)->left != 0) { \
        RNODE *b = (a)->left; \
        RB_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        RNODE *b = (a)->right; \
        RB_ERASE2(b) \
    } \
    fn_1_1B6C4(m); \
    fn_1_1B6C0(&m->root); \
    fn_1_F210(a);

/* Frees a subtree. The caller checks for null. */
void fn_1_1AB08(RMAP *m, RNODE *volatile n)
{
    if (n->left != 0) {
        RNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          RNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1AB08(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1AB08(m, (c)->right);      }      fn_1_1B71C(fn_1_1AF70(m), &(c)->pair);      fn_1_1B6F4(fn_1_1AF68((void *)((RMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1AB08(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1AB08(m, (c)->right);      }      fn_1_1B71C(fn_1_1AF70(m), &(c)->pair);      fn_1_1B6F4(fn_1_1AF68((void *)((RMAP *)m)), (c), 1);      }      fn_1_1AF70(m);      fn_1_1AF68((void *)((RMAP *)m));      fn_1_F210(b);      }      if ((a)->right != 0) {          RNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1AB08(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1AB08(m, (c)->right);      }      fn_1_1B71C(fn_1_1AF70(m), &(c)->pair);      fn_1_1B6F4(fn_1_1AF68((void *)((RMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1AB08(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1AB08(m, (c)->right);      }      fn_1_1B71C(fn_1_1AF70(m), &(c)->pair);      fn_1_1B6F4(fn_1_1AF68((void *)((RMAP *)m)), (c), 1);      }      fn_1_1AF70(m);      fn_1_1AF68((void *)((RMAP *)m));      fn_1_F210(b);      }      fn_1_1B6C4(m);      fn_1_1B6C0(&m->root);      fn_1_F210(a);
    }
    if (n->right != 0) {
        RNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          RNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1AB08(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1AB08(m, (c)->right);      }      fn_1_1B71C(fn_1_1AF70(m), &(c)->pair);      fn_1_1B6F4(fn_1_1AF68((void *)((RMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1AB08(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1AB08(m, (c)->right);      }      fn_1_1B71C(fn_1_1AF70(m), &(c)->pair);      fn_1_1B6F4(fn_1_1AF68((void *)((RMAP *)m)), (c), 1);      }      fn_1_1AF70(m);      fn_1_1AF68((void *)((RMAP *)m));      fn_1_F210(b);      }      if ((a)->right != 0) {          RNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          RNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1AB08(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1AB08(m, (c)->right);      }      fn_1_1B71C(fn_1_1AF70(m), &(c)->pair);      fn_1_1B6F4(fn_1_1AF68((void *)((RMAP *)m)), (c), 1);      }      if ((b)->right != 0) {          RNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1AB08(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1AB08(m, (c)->right);      }      fn_1_1B71C(fn_1_1AF70(m), &(c)->pair);      fn_1_1B6F4(fn_1_1AF68((void *)((RMAP *)m)), (c), 1);      }      fn_1_1AF70(m);      fn_1_1AF68((void *)((RMAP *)m));      fn_1_F210(b);      }      fn_1_1B6C4(m);      fn_1_1B6C0(&m->root);      fn_1_F210(a);
    }
    (void)n;
    fn_1_F210(n);
}

void *fn_1_1AF68(void *p)
{
    return (u8 *)p + 4;
}

void *fn_1_1AF70(void *p)
{
    return p;
}

#pragma dont_inline off
/* Callback map: insert a (key, callback) pair if the key is new. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1AF74 {
extern "C" const bool lbl_1_data_12EC;
extern "C" const bool lbl_1_data_12ED;
extern "C" __int_map::node *fn_1_1B270(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1AF74(__int_map *self, const __int_pair &value)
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
        p = fn_1_1B270(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_12EC);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_12ED);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

/* Callback map ctor. */
void fn_1_1B0C8(RMAP *m, u8 *a, u8 *b)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *a;
    {
        RNODE *r = (RNODE *)&m->root;
        RNODE **bp = &m->begin;

        *bp = r;
    }
}

/* Map: allocate a node under parent, link it and rebalance (objects map). */
/* MATCH HACK */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1B108 {
extern "C" char lbl_1_data_130D[];
extern "C" void fn_1_E818(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1327[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_130D> __map_lbl_1_data_130D;
extern "C" __map_lbl_1_data_130D::node *fn_1_1B108(__map_lbl_1_data_130D *self, __map_lbl_1_data_130D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1327);
    }
    __map_lbl_1_data_130D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_E818(added, self->root());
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

/* Same for the callback maps. */
/* MATCH HACK */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1B270 {
extern "C" char lbl_1_data_130D[];
extern "C" void fn_1_E818(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1327[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_130D> __map_lbl_1_data_130D;
extern "C" __map_lbl_1_data_130D::node *fn_1_1B270(__map_lbl_1_data_130D *self, __map_lbl_1_data_130D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1327);
    }
    __map_lbl_1_data_130D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_E818(added, self->root());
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
static RNODE *RParentOf(RNODE **pn)
{
    u32 *pq = &(*pn)->parent;

    return (RNODE *)(*pq & ~1);
}

/* MATCH HACK */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B3D8 {
extern "C" void fn_1_16318(__node_base *removed, __node_base *root);
extern "C" void fn_1_1B3D8(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_16318(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on

/* Registry holder dtor: clears the singleton. */
void *fn_1_1B514(M782REG *reg, s16 del)
{
    if (reg != 0) {
        lbl_1_bss_28 = NULL;
        if (del > 0) {
            fn_1_F210(reg);
        }
    }
    return reg;
}

#pragma dont_inline reset

/* ---- Slice 0x1B570-0x1EE4C: circular list helpers, list sort, model wrapper ---- */

typedef u8 (*M782LCMP)(void *a, void *b);

static s32 lbl_1_bss_88;
static s32 lbl_1_bss_90;
static u8 lbl_1_bss_98;
static u8 lbl_1_bss_99;

extern void fn_1_1B790(M782LNODE *n);
extern void fn_1_1B814(M782LNODE *a, M782LNODE *b);
extern M782LNODE *fn_1_1B954(M782LCMP cmp, M782LNODE *list);
extern M782LNODE *fn_1_1BFFC(M782LNODE *list);
extern M782LNODE *fn_1_1C050(M782LCMP cmp, M782LNODE *a, M782LNODE *b);
extern void fn_1_1CD94(M782MODEL *m, s32 dataNum);
extern void fn_1_1DAD8(M782MODEL *m, M782VEC *out, M782VEC *names);
extern void **fn_1_1E860(M782VEC *v, void **it);

#pragma dont_inline off
/* for_each over a circular list that tolerates the callback unlinking/relinking nodes: the nodes are
 * moved to a temporary list and put back one by one before f is called on them. */
void fn_1_1B570(M782LNODE *head, void (*f)(void *))
{
    if (!LEmpty(head)) {
        M782LNODE tmp;
        M782LNODE *t = &tmp;

        fn_1_1B720(t);
        fn_1_1B814(head, &tmp);
        while (!LEmpty(&tmp)) {
            M782LNODE *a = tmp.next;
            M782LNODE *b = a;
            M782LNODE *n = b;

            fn_1_1B790(n);
            fn_1_1B7E4(n, head);
            f(n);
        }
        fn_1_1B72C(&tmp, 0);
    }
}
#pragma dont_inline on

/* List node dtor: unlink, free if del > 0. */
void *fn_1_1B660(M782LNODE *n, s16 del)
{
    if (n != 0) {
        fn_1_1B72C(n, 0);
        if (del > 0) {
            fn_1_F210(n);
        }
    }
    return n;
}

void fn_1_1B6B8(void *a)
{
}

void fn_1_1B6BC(void *a)
{
}

void fn_1_1B6C0(void *a)
{
}

void fn_1_1B6C4(void *a)
{
}

/* operator delete(allocator, ptr, n). */
void fn_1_1B6C8(void *alloc, void *p, s32 n)
{
    fn_1_F210(p);
}

void fn_1_1B6F0(void *alloc, void *p)
{
}

void fn_1_1B6F4(void *alloc, void *p, s32 n)
{
    fn_1_F210(p);
}

void fn_1_1B71C(void *alloc, void *p)
{
}

/* List head ctor: empty circular list. */
void fn_1_1B720(M782LNODE *n)
{
    n->next = n;
    n->prev = n;
}

/* List node dtor body: unlink (the node keeps its stale pointers). */
void *fn_1_1B72C(void *p, s16 del)
{
#define n ((M782LNODE *)p)
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            fn_1_F210(n);
        }
    }
    return n;
#undef n
}

/* Unlink and reset to a single node list. */
void fn_1_1B790(M782LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */
void fn_1_1B7B4(M782LNODE *n, M782LNODE *pos)
{
    M782LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n before pos. */
void fn_1_1B7E4(M782LNODE *n, M782LNODE *pos)
{
    M782LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

#pragma dont_inline off
/* Move every node of a in front of b (list::splice). */
void fn_1_1B814(M782LNODE *a, M782LNODE *b)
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

/* list::sort: break the ring, merge sort the singly linked chain, then rebuild the prev links. */
void fn_1_1B89C(M782LNODE *list, M782LCMP cmp)
{
    if (!LEmpty(list)) {
        M782LNODE *n;
        M782LNODE *p;

        list->prev->next = 0;
        n = fn_1_1B954(cmp, list->next);
        list->next = n;
        p = list;
        while (n != 0) {
            n->prev = p;
            p = n;
            n = n->next;
        }
        list->prev = p;
        p->next = list;
    }
}

/* Merge sort of a null terminated chain (next at +0). */
M782LNODE *fn_1_1B954(M782LCMP cmp, M782LNODE *list)
{
    M782LNODE *a;
    M782LNODE *b;

    if (list == 0) {
        return 0;
    }
    if (((M782LNODE *)list)->next == 0) { /* the original downcasts the link base here (m701 fn_1_1DDA4): the cast keeps this use out of the reference count */
        return list;
    }
    a = list;
    b = fn_1_1BFFC(a);
    a = fn_1_1B954(cmp, a);
    b = fn_1_1B954(cmp, b);
    return fn_1_1C050(cmp, a, b);
}

#pragma dont_inline on

/* Cut the chain in the middle, returns the second half. */
M782LNODE *fn_1_1BFFC(M782LNODE *list)
{
    M782LNODE *fast = list->next;

    if (fast != 0) {
        fast = fast->next;
    }
    while (fast != 0) {
        list = list->next;
        fast = fast->next;
        if (fast != 0) {
            fast = fast->next;
        }
    }
    fast = list->next;
    list->next = 0;
    return fast;
}

/* Merge two sorted chains; cmp(a, b) true takes a first. */
M782LNODE *fn_1_1C050(M782LCMP cmp, M782LNODE *a, M782LNODE *b)
{
    M782LNODE *head[5];
    M782LNODE **tail = &head[0];

    while (a != 0 && b != 0) {
        if (cmp(a, b)) {
            *tail = a;
            tail = (M782LNODE **)a;
            a = a->next;
        } else {
            *tail = b;
            tail = (M782LNODE **)b;
            b = b->next;
        }
    }
    if (a == 0) {
        *tail = b;
    } else {
        *tail = a;
    }
    return head[0];
}


/* Time bases set up once at start (fn_1_232C = seconds to frames, fn_1_2318 = same, floating point). */
void fn_1_1CBB4(void)
{
    lbl_1_bss_88 = fn_1_232C(2);
    lbl_1_bss_8C = (s32)fn_1_2318(3.5);
    lbl_1_bss_90 = (s32)fn_1_2318(3.5);
}

void fn_1_1CC34(void)
{
}

#pragma dont_inline off
/* Applies the global model flags (set by fn_1_1E838 / fn_1_1E84C) to a fresh model. */
void fn_1_1CC38(M782MODEL *m)
{
    if (lbl_1_bss_98 != 0) {
        fn_1_1D1FC(m, 0x4000);
    }
    if (lbl_1_bss_99 != 0) {
        fn_1_1D1FC(m, 0x40000040);
        fn_1_1D1FC(m, 0x40000001);
    }
}

M782MODEL *fn_1_1CCB4(M782MODEL *m, void *data)
{
    s16 id = Hu3DModelCreate(data);

    m->id = id;
    fn_1_1CC38(m);
    return m;
}

M782MODEL *fn_1_1CD50(M782MODEL *m, s32 dataNum)
{
    m->id = -1;
    fn_1_1CD94(m, dataNum);
    return m;
}

/* Creates a model from a data number (heap 2) and takes ownership of it. */
void fn_1_1CD94(M782MODEL *m, s32 dataNum)
{
    fn_1_1D1B4(m, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1CC38(m);
}

M782MODEL *fn_1_1CE34(M782MODEL *m, void *data)
{
    s16 id = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)data);

    m->id = id;
    fn_1_1CC38(m);
    return m;
}

/* Character model slot -> bit mask (1 << n for n 0..4, else 0). */
s32 fn_1_1CED0(s32 n)
{
    s32 r = 0;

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
            r = 0x10;
            break;
    }
    return r;
}

M782MODEL *fn_1_1CF3C(M782MODEL *m, s32 id, s32 arg)
{
    s16 mid = CharModelCreate((s16)id, (s16)fn_1_1CED0(arg));

    m->id = mid;
    fn_1_1CC38(m);
    return m;
}

/* Link model: shares the mesh of src. The by-pointer variant. */
M782MODEL *fn_1_1D050(M782MODEL *m, M782MODEL *volatile src)
{
    s16 id;
    s16 sid = (s16)src->id;

    id = Hu3DModelLink(sid);

    m->id = id;
    fn_1_1CC38(m);
    return m;
}

M782MODEL *fn_1_1D100(M782MODEL *m, M782MODEL *src)
{
    s16 id;
    s16 sid = (s16)src->id;

    id = Hu3DModelLink(sid);

    m->id = id;
    fn_1_1CC38(m);
    return m;
}
#pragma dont_inline on

/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_1D1B4(M782MODEL *m, s16 id)
{
    if (m->id >= 0) {
        Hu3DModelKill(m->id);
    }
    return m->id = id;
}

void fn_1_1D1FC(M782MODEL *m, u32 attr)
{
    Hu3DModelAttrSet(m->id, attr);
}

void fn_1_1D234(M782MODEL *m, u32 attr)
{
    Hu3DModelAttrReset(m->id, attr);
}

u32 fn_1_1D26C(M782MODEL *m)
{
    return Hu3DModelAttrGet((s16)m->id);
}

/* Pos / rot / scale from a transform block (vectors at +0x18, +0x24, +0x30). */
typedef struct M782Xform_s {
    /* 0x00 */ u8 pad[0x18];
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ Vec scale;
} M782XFORM;

void fn_1_1D2A0(M782MODEL *m, M782XFORM *x)
{
    s16 id = m->id;

    Hu3DModelPosSet(id, x->pos.x, x->pos.y, x->pos.z);
    Hu3DModelRotSet(id, x->rot.x, x->rot.y, x->rot.z);
    Hu3DModelScaleSet(id, x->scale.x, x->scale.y, x->scale.z);
}

void fn_1_1D31C(M782MODEL *m, Vec *v)
{
    Hu3DModelPosSet(m->id, v->x, v->y, v->z);
}

Vec *fn_1_1D364(M782MODEL *m, Vec *v)
{
    Hu3DModelPosGet((s16)m->id, v);
    return v;
}

void fn_1_1D3AC(M782MODEL *m, Vec *v)
{
    Hu3DModelRotSet(m->id, v->x, v->y, v->z);
}

Vec *fn_1_1D3F4(M782MODEL *m, Vec *v)
{
    Hu3DModelRotGet((s16)m->id, v);
    return v;
}

/* Y rotation only. */
void fn_1_1D43C(M782MODEL *m, f32 y)
{
    Hu3DModelRotSet(m->id, 0.0f, y, 0.0f);
}

f32 fn_1_1D48C(M782MODEL *m)
{
    Vec rot;

    Hu3DModelRotGet((s16)m->id, &rot);
    return rot.y;
}

void fn_1_1D4C8(M782MODEL *m, Vec *v)
{
    Hu3DModelScaleSet(m->id, v->x, v->y, v->z);
}

void fn_1_1D510(M782MODEL *m, f32 s)
{
    Hu3DModelScaleSet(m->id, s, s, s);
}

void fn_1_1D558(M782MODEL *m, f32 tpLvl)
{
    Hu3DModelTPLvlSet(m->id, tpLvl);
}

void fn_1_1D590(M782MODEL *m, s16 layer)
{
    Hu3DModelLayerSet(m->id, layer);
}

void fn_1_1D5C8(M782MODEL *m, u16 cameraBit)
{
    Hu3DModelCameraSet(m->id, cameraBit);
}

u8 fn_1_1D600(M782MODEL *m, u16 cameraBit)
{
    return Hu3DModelCameraInfoSet((s16)m->id, cameraBit) != 0;
}

/* Light params of the named light object of the model. */
void fn_1_1D64C(M782MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)m->id, name);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_1D6B4(M782MODEL *m, u8 dynamicF)
{
    Hu3DModelLightInfoSet(m->id, (u8)!dynamicF);
}

/* Ambient color from a Vec (r, g, b). */
void fn_1_1D6F8(M782MODEL *m, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[m->id];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_1D73C(M782MODEL *m, void *hookData)
{
    Hu3DData[m->id].hookData = hookData;
}

Mtx *fn_1_1D75C(M782MODEL *m)
{
    return &Hu3DData[m->id].mtx;
}

/* Copies mtx over the model matrix. */
void fn_1_1D77C(M782MODEL *m, Mtx mtx)
{
    Mtx *q;
    Mtx *p = &Hu3DData[m->id].mtx;

    q = p;
    PSMTXCopy(mtx, *q);
}

void fn_1_1D7E4(M782MODEL *m, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)m->id, objName, mtx);
}

HSF_OBJECT *fn_1_1D828(M782MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);

    return obj;
}

/* Fills v with the names (first word, char *) of every object of the model. */
void fn_1_1D874(M782MODEL *m, M782VEC *v)
{
    v->count = 0;
    if (m->id >= 0) {
        HSF_DATA *hsf = Hu3DData[m->id].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum;) {
            void **pd = (void **)&v->data;
            void **endp = (void **)*pd + v->count;

            fn_1_2B6C(v, endp, 1, (void **)obj);
            i++;
            obj += 1;
        }
    }
}

/* Names of all objects of the model except the single name `name`. */
void fn_1_1D920(M782MODEL *m, M782VEC *out, char *name)
{
    M782VEC ex;
    M782VEC *p = &ex;
    M782VEC *q = p;

    q->unk0 = 0;
    q->count = 0;
    q->data = NULL;
    fn_1_110D4(q, 1, (s32 *)&name);
    fn_1_1DAD8(m, out, &ex);
    if (ex.data != 0) {
        void *d = ex.data;

        fn_1_F210(d);
    }
}

M782VEC *fn_1_1D9B8(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    fn_1_F210(d);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_1DA4C(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                fn_1_F210(d);
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

/* Names of all objects of the model except those listed in `names` (strcmp). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1DAD8 {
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
extern "C" void fn_1_2B6C(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_1E860(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { fn_1_2B6C(this, end(), 1, value); }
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
        fn_1_2B6C(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_1E860(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_1DAD8(s16 *model, NameList *found, NameList *names)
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

#pragma dont_inline reset

void fn_1_1DC54(M782MODEL *m)
{
    Hu3DModelShadowSet(m->id);
}

/* Object flags through the object const data (+8). */
void fn_1_1DC84(M782MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_CONSTDATA *cd = o4->constData;

    cd->attr |= 0x400;
}

void fn_1_1DCE8(M782MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_CONSTDATA *cd = o4->constData;

    cd->attr &= ~0x400;
}

void fn_1_1DD4C(M782MODEL *m)
{
    Hu3DModelShadowReset(m->id);
}

void fn_1_1DD7C(M782MODEL *m)
{
    Hu3DModelShadowMapSet(m->id);
}

void fn_1_1DDAC(M782MODEL *m, char *objName)
{
    Hu3DModelShadowMapObjSet(m->id, objName);
}

void fn_1_1DDE4(M782MODEL *m)
{
    Hu3DModelShadowMapReset(m->id);
}

void fn_1_1DE14(M782MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_CONSTDATA *cd = o4->constData;

    cd->attr &= ~8;
}

/* Object flags (+0xC): bit 0x400 hides the object. */
void fn_1_1DE78(M782MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;

    o4->flags |= 0x400;
}

void fn_1_1DED8(M782MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;

    o4->flags &= ~0x400;
}

/* Hide an object: flag it and scale it to zero. */
void fn_1_1DF38(M782MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_TRANSFORM *t;

    o4->flags |= 0x400;
    t = &o4->mesh.base;
    t->scale.x = 0.0f;
    t->scale.y = 0.0f;
    t->scale.z = 0.0f;
}

/* Show an object: clear the flag and scale it to one. */
void fn_1_1DFCC(M782MODEL *m, char *objName)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)m->id, objName);
    HSF_OBJECT *o2 = obj;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *o4 = o3;
    HSF_TRANSFORM *t;

    o4->flags &= ~0x400;
    t = &o4->mesh.base;
    t->scale.x = 1.0f;
    t->scale.y = 1.0f;
    t->scale.z = 1.0f;
}

Vec *fn_1_1E060(M782MODEL *m, char *objName, Vec *pos)
{
    Hu3DModelObjPosGet((s16)m->id, objName, pos);
    return pos;
}

void fn_1_1E0B0(M782MODEL *m, f32 time)
{
    Hu3DMotionTimeSet(m->id, time);
}

void fn_1_1E0E8(M782MODEL *m, f32 time)
{
    Hu3DMotionOverlayTimeSet(m->id, time);
}

void fn_1_1E120(M782MODEL *m, f32 time)
{
    Hu3DMotionShapeTimeSet(m->id, time);
}

/* Motion start / end (the shift motion when one is playing). */
void fn_1_1E158(M782MODEL *m, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(m->id) < 0) {
        Hu3DMotionStartEndSet(m->id, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(m->id, start, end);
    }
}

f32 fn_1_1E1D0(M782MODEL *m)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)m->id) < 0) {
        t = Hu3DMotionTimeGet((s16)m->id);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)m->id) - 1.0f;
    }
    return t;
}

f32 fn_1_1E254(M782MODEL *m)
{
    return Hu3DMotionOverlayTimeGet((s16)m->id);
}

f32 fn_1_1E288(M782MODEL *m)
{
    return Hu3DMotionShapeTimeGet((s16)m->id);
}

f32 fn_1_1E2BC(M782MODEL *m)
{
    return Hu3DMotionMaxTimeGet((s16)m->id);
}

f32 fn_1_1E2F0(M782MODEL *m)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)m->id);
}

f32 fn_1_1E324(M782MODEL *m)
{
    return Hu3DMotionShapeMaxTimeGet((s16)m->id);
}

/* Motion speed; flag != 0 converts from frames (speed * 60 / 60). */
void fn_1_1E358(M782MODEL *m, f32 speed, u8 flag)
{
    f64 s;
    f32 fs;
    s32 i;

    if (flag != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    fs = (f32)s;
    Hu3DMotionSpeedSet(m->id, fs);
    Hu3DMotionShiftSpeedSet(m->id, fs);
    for (i = 0; i < 4; i++) {
        if (Hu3DData[m->id].motIdCluster[i] >= 0) {
            Hu3DMotionClusterSpeedSet(m->id, i, fs);
        }
    }
}

void fn_1_1E460(M782MODEL *m, f32 speed, u8 flag)
{
    f64 s;
    s16 id;

    if (flag != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    id = (s16)m->id;
    Hu3DMotionShapeSpeedSet(id, (f32)s);
}

/* Normal motion finished (no shift motion playing). */
u8 fn_1_1E500(M782MODEL *m)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)m->id) < 0 && Hu3DMotionEndCheck((s16)m->id) != 0) {
        r = 1;
    }
    return r;
}

/* Shape motion finished. */
s32 fn_1_1E568(M782MODEL *m)
{
    u32 attr;
    f32 t;
    f32 max;
    f32 t0;
    f32 max0;

    if (Hu3DMotionShapeIDGet((s16)m->id) < 0) {
        return 1;
    }
    attr = Hu3DModelMotionAttrGet((s16)m->id) & 0xBFFFFFFF;
    if ((attr & 0x40000040) != 0) {
        return 0;
    }
    t0 = Hu3DMotionShapeTimeGet((s16)m->id);
    t = t0;
    if ((attr & 0x40000100) != 0) {
        return t <= 0.0f;
    }
    max0 = Hu3DMotionShapeMaxTimeGet((s16)m->id);
    max = max0;
    return t >= max;
}

u8 fn_1_1E690(M782MODEL *m)
{
    return Hu3DMotionOverlayEndCheck((s16)m->id) != 0;
}

void fn_1_1E6D4(M782MODEL *m)
{
    Hu3DMotionCalc(m->id);
}

void fn_1_1E704(M782MODEL *m)
{
    Hu3DMotionOverlayReset(m->id);
}

void fn_1_1E734(M782MODEL *m, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(m->id, objName, attr);
}

void fn_1_1E774(M782MODEL *m, char *objName, s16 hookId)
{
    Hu3DModelHookSet(m->id, objName, hookId);
}

void fn_1_1E7B4(M782MODEL *m)
{
    Hu3DModelHookReset(m->id);
}

/* Moves model `id` to the position of an object of this model. */
void fn_1_1E7E4(M782MODEL *m, char *objName, s16 id)
{
    Vec pos;

    Hu3DModelObjPosGet(m->id, objName, &pos);
    Hu3DModelPosSet(id, pos.x, pos.y, pos.z);
}

void fn_1_1E838(void)
{
    lbl_1_bss_98 = 1;
}

void fn_1_1E84C(void)
{
    lbl_1_bss_99 = 1;
}

/* vector::erase(it): shifts the tail down and returns it. */
#pragma dont_inline off
static void **M782Vec_End2(M782VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd + v->count;
}

void **fn_1_1E860(M782VEC *v, void **it)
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

/* Mersenne twister state: 624 words and the index. */
typedef struct M782MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M782MT;

static const u32 lbl_1_rodata_770[2];

/* init_genrand. */
void fn_1_1E8F0(M782MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* init_by_array. */
void fn_1_1E964(M782MT *r, u32 *key, u32 len)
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

/* genrand_int32. */
#pragma dont_inline off
u32 fn_1_1EB28(M782MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_770[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_770[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_770[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* genrand_int31: the tempered word >> 1. */
u32 fn_1_1ECB4(M782MT *r)
{
    return fn_1_1EB28(r) >> 1;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_1EE4C(M782MT *r)
{
    return fn_1_1EB28(r) * 2.3283064e-10f;
}

f32 fn_1_1F010(M782MT *r)
{
    return fn_1_1EB28(r) * 2.3283064e-10f;
}

f32 fn_1_1F1D4(M782MT *r)
{
    return (0.5f + fn_1_1EB28(r)) * 2.3283064e-10f;
}

f64 fn_1_1F3A8(M782MT *r)
{
    u32 a = fn_1_1EB28(r) >> 5;
    u32 b = fn_1_1EB28(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_1F720(M782MT *r)
{
    u32 v = fn_1_1EB28(r) >> 9;

    return v * 1.1920929e-7f;
}
#pragma dont_inline on

/* ===== Slice 0x1EE4C-0x20F84: char object / pad wrappers, s16 vector, rand wrappers ===== */

/* Char object: GwPlayerConf slot at +0, then the char motion wrapper. */
typedef struct M782CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M782CHAR ch;
} M782CHROBJ;

/* std::vector<s16> layout. */
typedef struct M782S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M782S16VEC;

static M782MT lbl_1_bss_A0;
static u8 lbl_1_data_13B0; /* rumble enabled */
static u16 lbl_1_data_13B2; /* s16 vector fill value (0) */
static char lbl_1_data_13B4[21];
static char lbl_1_data_13C9[26];
static char lbl_1_data_13E3[29];
static const u32 lbl_1_rodata_7A8[4];
extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);

void fn_1_1F9B0(M782CHROBJ *o, s32 slot);
void fn_1_20948(M782S16VEC *v, u32 n, u16 *valp);
void fn_1_20A44(M782S16VEC *v, u16 *pos, u32 n, u16 *val);

#define CHROBJ ((M782CHROBJ *)p)

void *fn_1_1F8F0(void *p, s32 slot, s32 arg)
{
    fn_1_1F9B0(CHROBJ, slot);
    fn_1_11C18(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

void *fn_1_1F958(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_11DB4(&CHROBJ->ch, 0);
        if (del > 0) {
            fn_1_F210(p);
        }
    }
    return p;
}

void fn_1_1F9B0(M782CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

s32 fn_1_1FA58(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

s32 fn_1_1F9B8(void *p)
{
    s32 pad;

    if ((u8)fn_1_1FA58(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

s32 fn_1_1FA20(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}

s16 fn_1_1FA3C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}

s16 fn_1_1FA84(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}

/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */
void fn_1_1FAA0(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_13B0 != 0) {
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
            default:
                (void)0; // MATCH HACK
                break;
            }
        }
    }
}

/* True when every human player's pad is connected and has rumble. */
s32 fn_1_1FB70(void)
{
    M782S16VEC v;
    M782S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s16 pad;
    s16 *pp2;
    s32 ok;
    s32 allOk;
    M782S16VEC *pv;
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
    fn_1_20948(pv2, 4, &lbl_1_data_13B2);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_20A44(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.count;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = v.data;
            fn_1_F210(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        pp = (s16 *)(v.data + j);
        pp2 = pp;
        pad = (s16)*pp2;
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_7A8[(s16)pad]) != 0) {
            cnt++;
        }
    }
    allOk = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        fn_1_F210(old2);
    }
    return allOk;
}

/* Vector buffer owners (same shapes as fn_1_131C / 13B0 / 14D0). */
M782VEC *fn_1_1FD28(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            if (v != 0) {
                void *const *p = &v->data;

                if (*p != 0) {
                    void **q = &v->data;
                    void *d = *q;

                    fn_1_F210(d);
                }
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_1FDBC(M782VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

                fn_1_F210(d);
            }
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

M782VEC *fn_1_208C4(M782VEC *v, s16 del)
{
    if (v != 0) {
        void *const *p = &v->data;

        if (*p != 0) {
            void **q = &v->data;
            void *d = *q;

            fn_1_F210(d);
        }
        if (del > 0) {
            fn_1_F210(v);
        }
    }
    return v;
}

/* Pad readers for the char object's pad (padNo -1 = COM / no pad -> 0). */
#pragma dont_inline off
static s32 M782_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

static s32 M782_ChrPad(void *p)
{
    s32 pad;

    if ((u8)M782_ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

u16 fn_1_1FE48(void *p)
{
    s32 isCom;
    s32 pad;
    s32 idx;
    s32 tmp;
    u16 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    idx = tmp;
    pad = idx;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtn[pad];
    }

    return v;
}

u32 fn_1_1FEF8(void *p)
{
    s32 isCom;
    s32 idx;
    s32 pad;
    s32 tmp;
    u32 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    idx = tmp;
    pad = idx;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnDown[pad];
    }

    return v;
}

u16 fn_1_1FFA8(void *p)
{
    s32 isCom;
    s32 idx;
    s32 pad;
    s32 tmp;
    u16 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    idx = tmp;
    pad = idx;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnRep[pad];
    }

    return v;
}

f32 fn_1_20058(void *p)
{
    s32 isCom;
    s32 idx;
    s32 pad;
    s32 tmp;
    f32 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    idx = tmp;
    pad = idx;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}

f32 fn_1_20120(void *p)
{
    s32 isCom;
    s32 idx;
    s32 pad;
    s32 tmp;
    f32 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    idx = tmp;
    pad = idx;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkYf[pad];
    }

    return v;
}

f32 fn_1_201E8(void *p)
{
    s32 isCom;
    s32 idx;
    s32 pad;
    s32 tmp;
    f32 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    idx = tmp;
    pad = idx;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkXf[pad];
    }

    return v;
}

f32 fn_1_202B0(void *p)
{
    s32 isCom;
    s32 idx;
    s32 pad;
    s32 tmp;
    f32 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    idx = tmp;
    pad = idx;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkYf[pad];
    }

    return v;
}

f32 fn_1_20378(void *p)
{
    s32 isCom;
    s32 idx;
    s32 pad;
    s32 tmp;
    f32 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    idx = tmp;
    pad = idx;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigLf[pad];
    }

    return v;
}

f32 fn_1_20440(void *p)
{
    s32 isCom;
    s32 idx;
    s32 pad;
    s32 tmp;
    f32 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    idx = tmp;
    pad = idx;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigRf[pad];
    }

    return v;
}

u8 fn_1_20508(void *p)
{
    s32 isCom;
    s32 tmp;
    s32 idx;
    s32 pad;
    u8 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    idx = tmp;
    pad = idx;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStk[pad];
    }

    return v;
}

u8 fn_1_205B4(void *p)
{
    s32 isCom;
    s32 pad;
    s32 raw;
    s32 idx;
    u8 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    raw = pad;
    idx = raw;
    if (idx < 0) {
        v = 0;
    } else {
        v = HuPadDStkRep[idx];
    }
    return v;
}

u8 fn_1_20660(void *p)
{
    s32 isCom;
    s32 pad;
    s32 raw;
    s32 idx;
    u8 v;

    isCom = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)isCom) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    raw = pad;
    idx = raw;
    if (idx < 0) {
        v = 0;
    } else {
        v = HuPadDStkDown[idx];
    }
    return v;
}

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
} M782CHR;

static s32 M783_ChrIsCom(M782CHR *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}
static s32 M783_ChrPad(M782CHR *p)
{
    return (u8)M783_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}
s32 fn_1_2070C(M782CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

s32 fn_1_207B8(M782CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}
#pragma dont_inline on

f32 fn_1_20864(M782CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

void fn_1_208B4(u8 v)
{
    lbl_1_data_13B0 = v;
}

/* vector<s16>(n, value). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_20948 {
extern "C" char lbl_1_data_13C9[];
extern "C" char lbl_1_data_13B4[];
extern "C" void fn_1_20948(__vector<u16, lbl_1_data_13C9> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_13B4);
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

#pragma dont_inline on

/* MSL vector<s16>::insert helpers. */
#pragma dont_inline off
static u32 S16V_AllocMax(void)
{
    return 0x7FFFFFFF;
}

static u32 S16V_MaxSize2(M782S16VEC *v)
{
    return S16V_AllocMax();
}

static u32 S16V_MaxSize(M782S16VEC *v)
{
    return S16V_MaxSize2(v);
}

static u32 S16V_Capacity(M782S16VEC *v)
{
    return v->unk0;
}

static u16 *S16V_End(M782S16VEC *v)
{
    u16 **p = &v->data;

    return *p + v->count;
}

static u16 *S16V_Begin(M782S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* vector<s16>::insert(pos, n, value). */
#pragma cplusplus on
namespace std {
namespace __fn_1_20A44 {
extern "C" char lbl_1_data_13C9[];
extern "C" char lbl_1_data_13E3[];
extern "C" void fn_1_20A44(__vector<u16, lbl_1_data_13C9> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_13E3);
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

/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void fn_1_20DF4(u32 seed)
{
    fn_1_1E8F0(&lbl_1_bss_A0, seed);
}

s32 fn_1_20E24(void)
{
    return fn_1_1ECB4(&lbl_1_bss_A0);
}

/* Random integer in 0..n-1 (0 when n == 0). */
s32 fn_1_20E4C(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_1ECB4(&lbl_1_bss_A0) % n;
    }
    return r;
}

f32 fn_1_20EA8(void)
{
    return fn_1_1F720(&lbl_1_bss_A0);
}

f32 fn_1_20ED0(f32 scale)
{
    return scale * fn_1_1F3A8(&lbl_1_bss_A0);
}

/* Random float in [a, b). */
f32 fn_1_20F08(f32 a, f32 b)
{
    return a + (b - a) * fn_1_1EE4C(&lbl_1_bss_A0);
}

void fn_1_20F58(void)
{
    fn_1_1E8F0(&lbl_1_bss_A0, 5489);
}

/* Data of the thread and score box wrappers (defined here, used by thread.c). */
extern void *fn_1_21CB4(void *thisP, s16 del);

u8 lbl_1_bss_A68;

void *lbl_1_data_1400[4] = {0, 0, (void *)fn_1_21CB4, 0};
void *lbl_1_data_1410[4] = {0, 0, (void *)fn_1_22468, 0};
char lbl_1_data_1420[] = "thread.cpp";
char lbl_1_data_142B[] = "OSCreateThread() failed.";
char lbl_1_data_1444[] = "delete CThread@%p\nstack remain/total = 0x%08x/0x%08x (%f%%)\n";
char lbl_1_data_1481[] = "stack overflow\n";

#pragma dont_inline reset
static const s32 lbl_1_rodata_E0 = 0x20000;
static const s32 lbl_1_rodata_E4 = 0;
static const f32 lbl_1_rodata_468 = 0.0f;
static const f32 lbl_1_rodata_46C = 1.0f;
static const f32 lbl_1_rodata_448 = 0.017453292f;
static const f32 lbl_1_rodata_4B4 = 0.0f;
static const f32 lbl_1_rodata_4B8 = 0.5f;
static const f32 lbl_1_rodata_4BC = 1.0f;
static const f32 lbl_1_rodata_4C8 = 576.0f;
static const f32 lbl_1_rodata_4CC = 480.0f;
static const f32 lbl_1_rodata_4D0 = 16.0f;
static const f32 lbl_1_rodata_4D4 = 40.0f;
static const f32 lbl_1_rodata_4D8 = 0.7853982f;
static const f32 lbl_1_rodata_4DC = 57.29578f;
static const f32 lbl_1_rodata_5A0 = 0.0f;
static const u16 lbl_1_rodata_F8[4] = {1, 2, 4, 8};
static const u16 lbl_1_rodata_148[4] = {1, 2, 4, 8};
static const u16 lbl_1_rodata_2A8[4] = {1, 2, 4, 8};
static const f64 lbl_1_rodata_450 = 0.0;
static const f64 lbl_1_rodata_4C0 = 1.0;
static const f64 lbl_1_rodata_5A8 = 4503601774854144.0;
static const u32 lbl_1_rodata_770[2] = {0, 0x9908B0DF};
static const Vec lbl_1_rodata_19C = {0.0f, 10.0f, 0.0f};
static const Vec lbl_1_rodata_1D8 = {1.1e+02f, 1e+01f, -45.0f};
static const s32 lbl_1_rodata_290[4] = {-1, -1, -1, -1};
static const s32 lbl_1_rodata_150[4] = {0xA00004, 0xA00005, 0xA00006, 0xA00007};
static const u32 lbl_1_rodata_7A8[4] = {0x80000000, 0x40000000, 0x20000000, 0x10000000};
static const s32 lbl_1_rodata_2B0[6] = {0xB00000, 0xAA009E, 0xAA004C, 0xB0001D, 0xB0002A, 0xAA0031};
static const s32 lbl_1_rodata_180[7] = {1945, 1946, 1948, 1949, 1951, 1950, 1952};
static const s32 lbl_1_rodata_160[4][2] = { { 0xA00008, 0xA00009 }, { 0xA0000A, 0xA0000B }, { 0xA0000C, 0xA0000D }, { 0xA0000E, 0xA0000F } };
static const s32 lbl_1_rodata_1E4[8] = {0, 221, 640, 221, 0, 480, 640, 480};
static const s32 lbl_1_rodata_210[10] = {0xA00014, 0xA00015, 0xA00016, 0xA00017, 0xA00018, 0xA00019, 0xA0001A, 0xA0001B, 0xA0001C, 0xA0001D};
static const f32 lbl_1_rodata_470[17] = {5000.0f, 0.0f, 0.000000000000000043669823f, 0.00000000000000000019259883f, 71538054000000000000000.0f, 309545320000000000000000000000000.0f, 4435301400000000000000.0f, 812270500000000000000000000000000.0f, 0.000000010542907f, 0.00000000064104005f, 0.00000000067369665f, 0.00000059676233f, 0.00067216496f, 0.00000004217186f, 4409394000000000000000000.0f, 0.00000000000000000016726398f, 0.0000000000000000001389134f};
static const f32 lbl_1_rodata_4E0[18] = {0.017453292f, 0.0f, 0.000000000000000043669823f, 0.00000000000000000019262184f, 4463967400000000000000000000000.0f, 75641804000000000000000000000.0f, 13492651000000000000000000000.0f, 213496900000000000000000000000.0f, 0.0000000025348865f, 0.0000000000000000001509313f, 0.00000065262753f, 0.0000000001602598f, 0.0000000025935485f, 0.00000017341229f, 0.00000000000000000020617447f, 18501482000000000000000000000.0f, 19481299000000000000000000000000000.0f, 0.0f};
static const f32 lbl_1_rodata_528[30] = {1.0f, 0.0f, 0.000000000000000043669823f, 0.00000000000000000019345896f, 293056980000000000000000000000000.0f, 297320600000000000000000000000.0f, 0.00000000000000000015007768f, 0.0000001491942f, 0.00000000065914474f, 0.00016707259f, 0.00000000000000000015009102f, 0.00000000065566325f, 0.00000059772583f, 18015570000000000000000000.0f, 3975.0078f, 0.000000000000000027755576f, 0.000000000000000043669823f, 0.00000000000000000019436228f, 18892605000000000000000000000.0f, 297320600000000000000000000000.0f, 0.00000000000000000015007768f, 0.000000009324637f, 0.00000000065914474f, 0.00016707259f, 0.00000000000000000015009102f, 0.00000000065566325f, 0.00000059772583f, 18015570000000000000000000.0f, 3975.0078f, 0.000000000000000027755576f};
static const f64 lbl_1_rodata_5C8[41] = {0.016666666666666666, 0.00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000006986835206213105, 117827078040520100000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 22093441504545158000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000013565405834379327, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000021357863747541468, 0.000000000000000000000000000000000000000000000000000000004173905490863525, 90010038291187370000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 0.0, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000698683520633599, 2038131531118670200000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000003127014418198639, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000365874796119699, 0.000000000000000000000000000000000000000000000000000000000000000000000000000000002137875551494565, 0.0000000000000000000000000000000000000000000000000000000000000000009713779203403421, 85342819655947410000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 12529306166770565000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000698683520633599, 2038131531118670200000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 48087069558637030000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001657369642199271, 0.0000000000000000000000000000000000000000000000000000000000000000006004578469063202, 0.00000000000000000000000000000000000000000000000000000000000000000000000000018244554367740128, 0.00000000000000000000000000024243306673477725, 192730672761547170000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 0.00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000006986835206658327, 312681439748289000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 22093441504545158000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000013565405834379327, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000021357863747541468, 0.000000000000000000000000000000000000000000000000000000004173907921728868, 90010038291187370000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 0.0, 0.00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000006986835206722393, 55927105035115430000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 1129892635668635600000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000.0, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000012813767646554013, 0.000000000000000000000000000000000000000000000000000000000000000000000000000182951440982374, 0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000012825512173802688, 0.000000000000000000000000000000000000000000000005628051152342966, 472699481707459900000000000.0};
static u8 lbl_1_data_1218 = 1;
static u8 lbl_1_data_1219 = 0;
static u8 lbl_1_data_121A = 1;
static u8 lbl_1_data_121B = 0;
static u8 lbl_1_data_12EC = 1;
static u8 lbl_1_data_12ED = 0;
static u8 lbl_1_data_12EE = 1;
static u8 lbl_1_data_13B0 = 1;
static u16 lbl_1_data_4D0 = 65535;
static u16 lbl_1_data_13B2 = 0;
static s32 lbl_1_data_4D4 = 2;
static f32 lbl_1_data_4D8 = 1.2f;
static char lbl_1_data_564[8] = "new.cpp";
static M782PTMF lbl_1_data_0 = {0, -1, (void *)fn_1_7C0};
static M782PTMF lbl_1_data_C = {0, -1, (void *)fn_1_8D4};
static M782PTMF lbl_1_data_18 = {0, -1, (void *)fn_1_918};
static M782PTMF lbl_1_data_24 = {0, -1, (void *)fn_1_95C};
static M782PTMF lbl_1_data_30 = {0, -1, (void *)fn_1_610};
static M782PTMF lbl_1_data_3C = {0, -1, (void *)fn_1_614};
static M782PTMF lbl_1_data_48 = {0, -1, (void *)fn_1_610};
static M782PTMF lbl_1_data_54 = {0, -1, (void *)fn_1_610};
static M782PTMF lbl_1_data_260 = {0, -1, (void *)fn_1_67B0};
static M782PTMF lbl_1_data_26C = {0, -1, (void *)fn_1_6B70};
static M782PTMF lbl_1_data_278 = {0, -1, (void *)fn_1_6BDC};
static M782PTMF lbl_1_data_284 = {0, -1, (void *)fn_1_5FD4};
static M782PTMF lbl_1_data_290 = {0, -1, (void *)fn_1_6280};
static M782PTMF lbl_1_data_29C = {0, -1, (void *)fn_1_6280};
static M782PTMF lbl_1_data_2A8 = {0, -1, (void *)fn_1_5FD8};
static M782PTMF lbl_1_data_2B4 = {0, -1, (void *)fn_1_6280};
static M782PTMF lbl_1_data_2C0 = {0, -1, (void *)fn_1_6280};
static M782PTMF lbl_1_data_138 = {0, -1, (void *)fn_1_3774};
static M782PTMF lbl_1_data_144 = {0, -1, (void *)fn_1_3778};
static M782PTMF lbl_1_data_150 = {0, -1, (void *)fn_1_3474};
static M782PTMF lbl_1_data_15C = {0, -1, (void *)fn_1_376C};
static M782PTMF lbl_1_data_168 = {0, -1, (void *)fn_1_3770};
static M782PTMF lbl_1_data_1DC = {0, -1, (void *)fn_1_44AC};
static M782PTMF lbl_1_data_1E8 = {0, -1, (void *)fn_1_452C};
static M782PTMF lbl_1_data_1F4 = {0, -1, (void *)fn_1_4570};
static M782PTMF lbl_1_data_200 = {0, -1, (void *)fn_1_403C};
static M782PTMF lbl_1_data_20C = {0, -1, (void *)fn_1_403C};
static M782PTMF lbl_1_data_218 = {0, -1, (void *)fn_1_4040};
static M782PTMF lbl_1_data_224 = {0, -1, (void *)fn_1_4118};
static M782PTMF lbl_1_data_230 = {0, -1, (void *)fn_1_4280};
static M782PTMF lbl_1_data_23C = {0, -1, (void *)fn_1_5114};
static M782PTMF lbl_1_data_248 = {0, -1, (void *)fn_1_51A0};
static M782PTMF lbl_1_data_254 = {0, -1, (void *)fn_1_5110};
static M782PTMF lbl_1_data_350 = {0, -1, (void *)fn_1_8650};
static M782PTMF lbl_1_data_35C = {0, -1, (void *)fn_1_8694};
static M782PTMF lbl_1_data_368 = {0, -1, (void *)fn_1_86D8};
static M782PTMF lbl_1_data_374 = {0, -1, (void *)fn_1_871C};
static M782PTMF lbl_1_data_380 = {0, -1, (void *)fn_1_881C};
static M782PTMF lbl_1_data_38C = {0, -1, (void *)fn_1_8364};
static M782PTMF lbl_1_data_398 = {0, -1, (void *)fn_1_8364};
static M782PTMF lbl_1_data_3A4 = {0, -1, (void *)fn_1_8364};
static M782PTMF lbl_1_data_3B0 = {0, -1, (void *)fn_1_8364};
static M782PTMF lbl_1_data_3BC = {0, -1, (void *)fn_1_8368};
static M782PTMF lbl_1_data_3C8 = {0, -1, (void *)fn_1_8428};
static M782PTMF lbl_1_data_3D4 = {0, -1, (void *)fn_1_84D8};
static char lbl_1_data_558[12] = "ptr != NULL";
static M782PTMF lbl_1_data_12E0 = {0, -1, (void *)fn_1_1972C};
static M782CTLVTBL lbl_1_data_60 = {0, 0, (void *)fn_1_53C, (void *)fn_1_5C0};
static M782CTLVTBL lbl_1_data_70 = {0, 0, (void *)fn_1_DC, (void *)fn_1_148};
static M782CTLVTBL lbl_1_data_80 = {0, 0, (void *)fn_1_14, 0};
static M782RANGE lbl_1_data_4C0 = {32, 110, 20000.0f, 100.0f};
static void * lbl_1_data_1288[4] = {0, 0, (void *)fn_1_18550, (void *)fn_1_186F8};
static M782OBJVTBL lbl_1_data_12D0 = {0, 0, (void *)fn_1_19268, 0};
static char lbl_1_data_56C[20] = {0x67, 0x5F, 0x6D, 0x65, 0x6D, 0x6D, 0x61, 0x6E, 0x20, 0x21, 0x3D, 0x20, 0x4E, 0x55, 0x4C, 0x4C, 0x00, 0x00, 0x00, 0x00};
static char lbl_1_data_580[21] = "vector length error\n";
static char lbl_1_data_121C[21] = "vector length error\n";
static char lbl_1_data_13B4[21] = "vector length error\n";
static char lbl_1_data_595[26] = "Memory allocation failure";
static char lbl_1_data_1231[26] = "Memory allocation failure";
static char lbl_1_data_130D[26] = "Memory allocation failure";
static char lbl_1_data_13C9[26] = "Memory allocation failure";
static char lbl_1_data_11D[27] = {0x4D, 0x65, 0x6D, 0x6F, 0x72, 0x79, 0x20, 0x61, 0x6C, 0x6C, 0x6F, 0x63, 0x61, 0x74, 0x69, 0x6F, 0x6E, 0x20, 0x66, 0x61, 0x69, 0x6C, 0x75, 0x72, 0x65, 0x00, 0x00};
static char lbl_1_data_520[27] = "tree::insert length error\n";
static char lbl_1_data_124B[27] = "tree::insert length error\n";
static char lbl_1_data_1298[27] = "tree::insert length error\n";
static char lbl_1_data_100[29] = "vector::insert length error\n";
static char lbl_1_data_53B[29] = {0x4D, 0x65, 0x6D, 0x6F, 0x72, 0x79, 0x20, 0x61, 0x6C, 0x6C, 0x6F, 0x63, 0x61, 0x74, 0x69, 0x6F, 0x6E, 0x20, 0x66, 0x61, 0x69, 0x6C, 0x75, 0x72, 0x65, 0x00, 0x00, 0x00, 0x00};
static char lbl_1_data_5AF[29] = "vector::insert length error\n";
static char lbl_1_data_1194[29] = "vector::insert length error\n";
static char lbl_1_data_12B3[29] = {0x4D, 0x65, 0x6D, 0x6F, 0x72, 0x79, 0x20, 0x61, 0x6C, 0x6C, 0x6F, 0x63, 0x61, 0x74, 0x69, 0x6F, 0x6E, 0x20, 0x66, 0x61, 0x69, 0x6C, 0x75, 0x72, 0x65, 0x00, 0x00, 0x00, 0x00};
static char lbl_1_data_13E3[29] = "vector::insert length error\n";
static u8 lbl_1_data_12EF[30] = {0x00, 0x76, 0x65, 0x63, 0x74, 0x6F, 0x72, 0x3A, 0x3A, 0x69, 0x6E, 0x73, 0x65, 0x72, 0x74, 0x20, 0x6C, 0x65, 0x6E, 0x67, 0x74, 0x68, 0x20, 0x65, 0x72, 0x72, 0x6F, 0x72, 0x0A, 0x00};
static char lbl_1_data_11B1[31] = {0x4D, 0x65, 0x6D, 0x6F, 0x72, 0x79, 0x20, 0x61, 0x6C, 0x6C, 0x6F, 0x63, 0x61, 0x74, 0x69, 0x6F, 0x6E, 0x20, 0x66, 0x61, 0x69, 0x6C, 0x75, 0x72, 0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static char lbl_1_data_2FC[32] = {0x76, 0x65, 0x63, 0x74, 0x6F, 0x72, 0x3A, 0x3A, 0x61, 0x74, 0x20, 0x69, 0x6E, 0x64, 0x65, 0x78, 0x20, 0x6F, 0x75, 0x74, 0x20, 0x6F, 0x66, 0x20, 0x72, 0x61, 0x6E, 0x67, 0x65, 0x00, 0x00, 0x00};
static char lbl_1_data_1327[33] = {0x74, 0x72, 0x65, 0x65, 0x3A, 0x3A, 0x69, 0x6E, 0x73, 0x65, 0x72, 0x74, 0x20, 0x6C, 0x65, 0x6E, 0x67, 0x74, 0x68, 0x20, 0x65, 0x72, 0x72, 0x6F, 0x72, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static char lbl_1_data_1266[34] = {0x76, 0x65, 0x63, 0x74, 0x6F, 0x72, 0x3A, 0x3A, 0x69, 0x6E, 0x73, 0x65, 0x72, 0x74, 0x20, 0x6C, 0x65, 0x6E, 0x67, 0x74, 0x68, 0x20, 0x65, 0x72, 0x72, 0x6F, 0x72, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static char lbl_1_data_5CC[36] = {0x76, 0x65, 0x63, 0x74, 0x6F, 0x72, 0x3A, 0x3A, 0x72, 0x65, 0x73, 0x65, 0x72, 0x76, 0x65, 0x20, 0x6C, 0x65, 0x6E, 0x67, 0x74, 0x68, 0x20, 0x65, 0x72, 0x72, 0x6F, 0x72, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static char lbl_1_data_116C[40] = "****** Requested %s is not registered.\n";
static char lbl_1_data_11D0[56] = "CEventBroadcaster::WARNING\nlistener not found in ch.%d\n";
static f32 lbl_1_data_4DC[17] = {45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 0.0f};
static M782VIEW lbl_1_data_400[16] = {{48, 80, 1.2f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}, {0, 0, 0.0f}};
static void * lbl_1_data_90[4] = {0, 0, (void *)fn_1_117C, (void *)fn_1_11E8};
static void * lbl_1_data_A0[4] = {0, 0, (void *)fn_1_1124, 0};
static void * lbl_1_data_B0[4] = {0, 0, (void *)fn_1_155C, (void *)fn_1_199C};
static void * lbl_1_data_2CC[4] = {0, 0, (void *)fn_1_5F04, (void *)fn_1_5F8C};
static void * lbl_1_data_31C[4] = {0, 0, (void *)fn_1_78EC, (void *)fn_1_7790};
static void * lbl_1_data_32C[4] = {0, 0, (void *)fn_1_7958, (void *)fn_1_77DC};
static void * lbl_1_data_F0[4] = {0, 0, (void *)fn_1_263C, (void *)fn_1_29FC};
static void * lbl_1_data_174[4] = {0, 0, (void *)fn_1_38C4, (void *)fn_1_33E8};
static void * lbl_1_data_2EC[4] = {0, 0, (void *)fn_1_3F60, (void *)fn_1_3FF4};
static void * lbl_1_data_2DC[4] = {0, 0, (void *)fn_1_4ED0, (void *)fn_1_4FB4};
static void * lbl_1_data_3E0[4] = {0, 0, (void *)fn_1_8114, (void *)fn_1_826C};
static void * lbl_1_data_3F0[4] = {0, 0, (void *)fn_1_8A80, (void *)fn_1_8AEC};
static void * lbl_1_data_1208[4] = {0, 0, (void *)fn_1_13C74, 0};
static char lbl_1_data_198[9] = "sl_dmy_a";
static char lbl_1_data_1A1[9] = "sl_dmy_b";
static char lbl_1_data_1AA[9] = "sl_dmy_c";
static char lbl_1_data_1B3[9] = "sl_dmy_d";
static char lbl_1_data_5F0[11] = "c000m1_300";
static char lbl_1_data_5FB[11] = "c000m1_301";
static char lbl_1_data_606[11] = "c000m1_302";
static char lbl_1_data_611[11] = "c000m1_303";
static char lbl_1_data_61C[11] = "c000m1_304";
static char lbl_1_data_627[11] = "c000m1_305";
static char lbl_1_data_632[11] = "c000m1_306";
static char lbl_1_data_63D[11] = "c000m1_307";
static char lbl_1_data_648[11] = "c000m1_308";
static char lbl_1_data_653[11] = "c000m1_309";
static char lbl_1_data_65E[11] = "c000m1_310";
static char lbl_1_data_669[11] = "c000m1_311";
static char lbl_1_data_674[11] = "c000m1_312";
static char lbl_1_data_67F[11] = "c000m1_315";
static char lbl_1_data_68A[11] = "c000m1_316";
static char lbl_1_data_695[11] = "c000m1_317";
static char lbl_1_data_6A0[11] = "c000m1_318";
static char lbl_1_data_6AB[11] = "c000m1_319";
static char lbl_1_data_6B6[11] = "c000m1_320";
static char lbl_1_data_6C1[11] = "c000m1_321";
static char lbl_1_data_6CC[11] = "c000m1_322";
static char lbl_1_data_6D7[11] = "c000m1_323";
static char lbl_1_data_6E2[11] = "c000m1_324";
static char lbl_1_data_6ED[11] = "c000m1_325";
static char lbl_1_data_6F8[11] = "c000m1_326";
static char lbl_1_data_703[11] = "c000m1_327";
static char lbl_1_data_70E[11] = "c000m1_328";
static char lbl_1_data_719[11] = "c000m1_332";
static char lbl_1_data_724[11] = "c000m1_333";
static char lbl_1_data_72F[11] = "c000m1_336";
static char lbl_1_data_73A[11] = "c000m1_339";
static char lbl_1_data_745[11] = "c000m1_340";
static char lbl_1_data_750[11] = "c000m1_341";
static char lbl_1_data_75B[11] = "c000m1_346";
static char lbl_1_data_766[11] = "c000m1_347";
static char lbl_1_data_771[11] = "c000m1_349";
static char lbl_1_data_77C[11] = "c000m1_350";
static char lbl_1_data_787[11] = "c000m1_351";
static char lbl_1_data_792[11] = "c000m1_354";
static char lbl_1_data_79D[11] = "c000m1_355";
static char lbl_1_data_7A8[11] = "c000m1_356";
static char lbl_1_data_7B3[11] = "c000m1_357";
static char lbl_1_data_7BE[11] = "c000m1_358";
static char lbl_1_data_7C9[11] = "c000m1_359";
static char lbl_1_data_7D4[11] = "c000m1_360";
static char lbl_1_data_7DF[11] = "c000m1_361";
static char lbl_1_data_7EA[11] = "c000m1_367";
static char lbl_1_data_7F5[11] = "c000m1_368";
static char lbl_1_data_800[11] = "c000m1_376";
static char lbl_1_data_80B[11] = "c000m1_381";
static char lbl_1_data_816[11] = "c000m1_382";
static char lbl_1_data_821[11] = "c000m1_385";
static char lbl_1_data_82C[11] = "c000m1_398";
static char lbl_1_data_837[11] = "c000m1_399";
static char lbl_1_data_842[11] = "c000m1_404";
static char lbl_1_data_84D[11] = "c000m1_405";
static char lbl_1_data_858[11] = "c000m1_406";
static char lbl_1_data_863[11] = "c000m1_422";
static char lbl_1_data_86E[11] = "c000m1_423";
static char lbl_1_data_879[11] = "c000m1_424";
static char lbl_1_data_884[11] = "c000m1_425";
static char lbl_1_data_88F[11] = "c000m1_426";
static char lbl_1_data_89A[11] = "c000m1_427";
static char lbl_1_data_8A5[11] = "c000m1_435";
static char lbl_1_data_8B0[11] = "c000m1_436";
static char lbl_1_data_8BB[11] = "c000m1_437";
static char lbl_1_data_8C6[11] = "c000m1_438";
static char lbl_1_data_8D1[11] = "c000m1_439";
static char lbl_1_data_8DC[11] = "c000m1_440";
static char lbl_1_data_8E7[11] = "c000m1_441";
static char lbl_1_data_8F2[11] = "c000m1_442";
static char lbl_1_data_8FD[11] = "c000m1_443";
static char lbl_1_data_908[11] = "c000m1_444";
static char lbl_1_data_913[11] = "c000m1_453";
static char lbl_1_data_91E[11] = "c000m1_454";
static char lbl_1_data_929[11] = "c000m1_458";
static char lbl_1_data_934[11] = "c000m1_461";
static char lbl_1_data_93F[11] = "c000m1_462";
static char lbl_1_data_94A[11] = "c000m1_464";
static char lbl_1_data_955[11] = "c000m1_468";
static char lbl_1_data_960[11] = "c000m1_480";
static char lbl_1_data_96B[11] = "c000m1_483";
static char lbl_1_data_976[11] = "c000m1_484";
static char lbl_1_data_981[11] = "c000m1_485";
static char lbl_1_data_98C[11] = "c000m1_489";
static char lbl_1_data_997[11] = "c000m1_492";
static char lbl_1_data_9A2[11] = "c000m1_493";
static char lbl_1_data_9AD[11] = "c000m1_505";
static char lbl_1_data_9B8[11] = "c000m1_600";
static char lbl_1_data_9C3[11] = "c000m1_601";
static char lbl_1_data_9CE[11] = "c000m1_603";
static char lbl_1_data_9D9[11] = "c000m1_604";
static char lbl_1_data_9E4[11] = "c000m1_605";
static char lbl_1_data_9EF[11] = "c000m1_608";
static char lbl_1_data_9FA[11] = "c000m1_609";
static char lbl_1_data_A05[11] = "c000m1_610";
static char lbl_1_data_A10[11] = "c000m1_611";
static char lbl_1_data_A1B[11] = "c000m1_612";
static char lbl_1_data_A26[11] = "c000m1_613";
static char lbl_1_data_A31[11] = "c000m1_614";
static char lbl_1_data_A3C[11] = "c000m1_623";
static char lbl_1_data_A47[11] = "c000m1_624";
static char lbl_1_data_A52[11] = "c000m1_648";
static char lbl_1_data_A5D[11] = "c000m1_650";
static char lbl_1_data_A68[11] = "c000m1_668";
static char lbl_1_data_A73[11] = "c000m1_671";
static char lbl_1_data_A7E[11] = "c000m1_678";
static char lbl_1_data_A89[11] = "c000m1_700";
static char lbl_1_data_A94[11] = "c000m1_701";
static char lbl_1_data_A9F[11] = "c000m1_702";
static char lbl_1_data_AAA[11] = "c000m1_703";
static char lbl_1_data_AB5[11] = "c000m1_704";
static char lbl_1_data_AC0[11] = "c000m1_705";
static char lbl_1_data_ACB[11] = "c000m1_706";
static char lbl_1_data_AD6[11] = "c000m1_707";
static char lbl_1_data_AE1[11] = "c000m1_708";
static char lbl_1_data_AEC[11] = "c000m1_709";
static char lbl_1_data_AF7[11] = "c000m1_710";
static char lbl_1_data_B02[11] = "c000m1_711";
static char lbl_1_data_B0D[11] = "c000m1_712";
static char lbl_1_data_B18[11] = "c000m1_713";
static char lbl_1_data_B23[11] = "c000m1_714";
static char lbl_1_data_B2E[11] = "c000m1_715";
static char lbl_1_data_B39[11] = "c000m1_716";
static char lbl_1_data_B44[11] = "c000m1_717";
static char lbl_1_data_B4F[11] = "c000m1_719";
static char lbl_1_data_B5A[11] = "c000m1_720";
static char lbl_1_data_B65[11] = "c000m1_721";
static char lbl_1_data_B70[11] = "c000m1_722";
static char lbl_1_data_B7B[11] = "c000m1_723";
static char lbl_1_data_B86[11] = "c000m1_724";
static char lbl_1_data_B91[11] = "c000m1_725";
static char lbl_1_data_B9C[11] = "c000m1_726";
static char lbl_1_data_BA7[11] = "c000m1_727";
static char lbl_1_data_BB2[11] = "c000m1_728";
static char lbl_1_data_BBD[11] = "c000m1_729";
static char lbl_1_data_BC8[11] = "c000m1_730";
static char lbl_1_data_BD3[11] = "c000m1_731";
static char lbl_1_data_BDE[11] = "c000m1_732";
static char lbl_1_data_BE9[11] = "c000m1_733";
static char lbl_1_data_BF4[11] = "c000m1_734";
static char lbl_1_data_BFF[11] = "c000m1_735";
static char lbl_1_data_C0A[11] = "c000m1_736";
static char lbl_1_data_C15[11] = "c000m1_737";
static char lbl_1_data_C20[11] = "c000m1_738";
static char lbl_1_data_C2B[11] = "c000m1_739";
static char lbl_1_data_C36[11] = "c000m1_740";
static char lbl_1_data_C41[11] = "c000m1_741";
static char lbl_1_data_C4C[11] = "c000m1_742";
static char lbl_1_data_C57[11] = "c000m1_743";
static char lbl_1_data_C62[11] = "c000m1_744";
static char lbl_1_data_C6D[11] = "c000m1_745";
static char lbl_1_data_C78[11] = "c000m1_746";
static char lbl_1_data_C83[11] = "c000m1_749";
static char lbl_1_data_C8E[11] = "c000m1_750";
static char lbl_1_data_C99[11] = "c000m1_751";
static char lbl_1_data_CA4[11] = "c000m1_752";
static char lbl_1_data_CAF[11] = "c000m1_753";
static char lbl_1_data_CBA[11] = "c000m1_754";
static char lbl_1_data_CC5[11] = "c000m1_755";
static char lbl_1_data_CD0[11] = "c000m1_756";
static char lbl_1_data_CDB[11] = "c000m1_757";
static char lbl_1_data_CE6[11] = "c000m1_758";
static char lbl_1_data_CF1[11] = "c000m1_759";
static char lbl_1_data_CFC[11] = "c000m1_760";
static char lbl_1_data_D07[11] = "c000m1_761";
static char lbl_1_data_D12[11] = "c000m1_762";
static char lbl_1_data_D1D[11] = "c000m1_763";
static char lbl_1_data_D28[11] = "c000m1_764";
static char lbl_1_data_D33[11] = "c000m1_765";
static char lbl_1_data_D3E[11] = "c000m1_766";
static char lbl_1_data_D49[11] = "c000m1_767";
static char lbl_1_data_D54[11] = "c000m1_768";
static char lbl_1_data_D5F[11] = "c000m1_769";
static char lbl_1_data_D6A[11] = "c000m1_770";
static char lbl_1_data_D75[11] = "c000m1_771";
static char lbl_1_data_D80[11] = "c000m1_772";
static char lbl_1_data_D8B[11] = "c000m1_773";
static char lbl_1_data_D96[11] = "c000m1_774";
static char lbl_1_data_DA1[11] = "c000m1_775";
static char lbl_1_data_DAC[11] = "c000m1_776";
static char lbl_1_data_DB7[11] = "c000m1_777";
static char lbl_1_data_DC2[11] = "c000m1_778";
static char lbl_1_data_DCD[11] = "c000m1_779";
static char lbl_1_data_DD8[11] = "c000m1_780";
static char lbl_1_data_DE3[11] = "c000m1_781";
static char lbl_1_data_DEE[11] = "c000m1_782";
static char lbl_1_data_DF9[11] = "c000m1_783";
static char lbl_1_data_E04[11] = "c000m1_784";
static char lbl_1_data_E0F[11] = "c000m1_785";
static char lbl_1_data_E1A[11] = "c000m1_786";
static char lbl_1_data_E25[11] = "c000m1_787";
static char lbl_1_data_E30[11] = "c000m1_788";
static char lbl_1_data_E3B[11] = "c000m1_789";
static char lbl_1_data_E46[11] = "c000m1_790";
static char lbl_1_data_E51[11] = "c000m1_eye";
static u8 lbl_1_data_1BC[12] = {0x73, 0x6C, 0x5F, 0x64, 0x6D, 0x79, 0x5F, 0x65, 0x00, 0x00, 0x00, 0x00};
static char * lbl_1_data_1C8[5] = {(char *)lbl_1_data_198, (char *)lbl_1_data_1A1, (char *)lbl_1_data_1AA, (char *)lbl_1_data_1B3, (char *)lbl_1_data_1BC};
static void * lbl_1_data_33C[5] = {0, 0, (void *)fn_1_79C4, (void *)fn_1_7828, 0};
static void * lbl_1_data_184[5] = {0, 0, (void *)fn_1_3A58, (void *)fn_1_3AC4, 0};
static void *lbl_1_data_C0[12] = {0, 0, (void *)fn_1_1C9C, (void *)fn_1_1D80, (void *)fn_1_1E48, (void *)fn_1_21B0, 0, 0, (void *)fn_1_233C, (void *)fn_1_2334, (void *)fn_1_1E80, 0};
static char * lbl_1_data_E5C[196] = {(char *)lbl_1_data_5F0, (char *)lbl_1_data_5FB, (char *)lbl_1_data_606, (char *)lbl_1_data_611, (char *)lbl_1_data_61C, (char *)lbl_1_data_627, (char *)lbl_1_data_632, (char *)lbl_1_data_63D, (char *)lbl_1_data_648, (char *)lbl_1_data_653, (char *)lbl_1_data_65E, (char *)lbl_1_data_669, (char *)lbl_1_data_674, (char *)lbl_1_data_67F, (char *)lbl_1_data_68A, (char *)lbl_1_data_695, (char *)lbl_1_data_6A0, (char *)lbl_1_data_6AB, (char *)lbl_1_data_6B6, (char *)lbl_1_data_6C1, (char *)lbl_1_data_6CC, (char *)lbl_1_data_6D7, (char *)lbl_1_data_6E2, (char *)lbl_1_data_6ED, (char *)lbl_1_data_6F8, (char *)lbl_1_data_703, (char *)lbl_1_data_70E, (char *)lbl_1_data_719, (char *)lbl_1_data_724, (char *)lbl_1_data_72F, (char *)lbl_1_data_73A, (char *)lbl_1_data_745, (char *)lbl_1_data_750, (char *)lbl_1_data_75B, (char *)lbl_1_data_766, (char *)lbl_1_data_771, (char *)lbl_1_data_77C, (char *)lbl_1_data_787, (char *)lbl_1_data_792, (char *)lbl_1_data_79D, (char *)lbl_1_data_7A8, (char *)lbl_1_data_7B3, (char *)lbl_1_data_7BE, (char *)lbl_1_data_7C9, (char *)lbl_1_data_7D4, (char *)lbl_1_data_7DF, (char *)lbl_1_data_7EA, (char *)lbl_1_data_7F5, (char *)lbl_1_data_800, (char *)lbl_1_data_80B, (char *)lbl_1_data_816, (char *)lbl_1_data_821, (char *)lbl_1_data_82C, (char *)lbl_1_data_837, (char *)lbl_1_data_842, (char *)lbl_1_data_84D, (char *)lbl_1_data_858, (char *)lbl_1_data_863, (char *)lbl_1_data_86E, (char *)lbl_1_data_879, (char *)lbl_1_data_884, (char *)lbl_1_data_88F, (char *)lbl_1_data_89A, (char *)lbl_1_data_8A5, (char *)lbl_1_data_8B0, (char *)lbl_1_data_8BB, (char *)lbl_1_data_8C6, (char *)lbl_1_data_8D1, (char *)lbl_1_data_8DC, (char *)lbl_1_data_8E7, (char *)lbl_1_data_8F2, (char *)lbl_1_data_8FD, (char *)lbl_1_data_908, (char *)lbl_1_data_913, (char *)lbl_1_data_91E, (char *)lbl_1_data_929, (char *)lbl_1_data_934, (char *)lbl_1_data_93F, (char *)lbl_1_data_94A, (char *)lbl_1_data_955, (char *)lbl_1_data_960, (char *)lbl_1_data_96B, (char *)lbl_1_data_976, (char *)lbl_1_data_981, (char *)lbl_1_data_98C, (char *)lbl_1_data_997, (char *)lbl_1_data_9A2, (char *)lbl_1_data_9AD, (char *)lbl_1_data_9B8, (char *)lbl_1_data_9C3, (char *)lbl_1_data_9CE, (char *)lbl_1_data_9D9, (char *)lbl_1_data_9E4, (char *)lbl_1_data_9EF, (char *)lbl_1_data_9FA, (char *)lbl_1_data_A05, (char *)lbl_1_data_A10, (char *)lbl_1_data_A1B, (char *)lbl_1_data_A26, (char *)lbl_1_data_A31, (char *)lbl_1_data_A3C, (char *)lbl_1_data_A47, (char *)lbl_1_data_A52, (char *)lbl_1_data_A5D, (char *)lbl_1_data_A68, (char *)lbl_1_data_A73, (char *)lbl_1_data_A7E, (char *)lbl_1_data_A89, (char *)lbl_1_data_A94, (char *)lbl_1_data_A9F, (char *)lbl_1_data_AAA, (char *)lbl_1_data_AB5, (char *)lbl_1_data_AC0, (char *)lbl_1_data_ACB, (char *)lbl_1_data_AD6, (char *)lbl_1_data_AE1, (char *)lbl_1_data_AEC, (char *)lbl_1_data_AF7, (char *)lbl_1_data_B02, (char *)lbl_1_data_B0D, (char *)lbl_1_data_B18, (char *)lbl_1_data_B23, (char *)lbl_1_data_B2E, (char *)lbl_1_data_B39, (char *)lbl_1_data_B44, (char *)lbl_1_data_B4F, (char *)lbl_1_data_B5A, (char *)lbl_1_data_B65, (char *)lbl_1_data_B70, (char *)lbl_1_data_B7B, (char *)lbl_1_data_B86, (char *)lbl_1_data_B91, (char *)lbl_1_data_B9C, (char *)lbl_1_data_BA7, (char *)lbl_1_data_BB2, (char *)lbl_1_data_BBD, (char *)lbl_1_data_BC8, (char *)lbl_1_data_BD3, (char *)lbl_1_data_BDE, (char *)lbl_1_data_BE9, (char *)lbl_1_data_BF4, (char *)lbl_1_data_BFF, (char *)lbl_1_data_C0A, (char *)lbl_1_data_C15, (char *)lbl_1_data_C20, (char *)lbl_1_data_C2B, (char *)lbl_1_data_C36, (char *)lbl_1_data_C41, (char *)lbl_1_data_C4C, (char *)lbl_1_data_C57, (char *)lbl_1_data_C62, (char *)lbl_1_data_C6D, (char *)lbl_1_data_C78, (char *)lbl_1_data_C83, (char *)lbl_1_data_C8E, (char *)lbl_1_data_C99, (char *)lbl_1_data_CA4, (char *)lbl_1_data_CAF, (char *)lbl_1_data_CBA, (char *)lbl_1_data_CC5, (char *)lbl_1_data_CD0, (char *)lbl_1_data_CDB, (char *)lbl_1_data_CE6, (char *)lbl_1_data_CF1, (char *)lbl_1_data_CFC, (char *)lbl_1_data_D07, (char *)lbl_1_data_D12, (char *)lbl_1_data_D1D, (char *)lbl_1_data_D28, (char *)lbl_1_data_D33, (char *)lbl_1_data_D3E, (char *)lbl_1_data_D49, (char *)lbl_1_data_D54, (char *)lbl_1_data_D5F, (char *)lbl_1_data_D6A, (char *)lbl_1_data_D75, (char *)lbl_1_data_D80, (char *)lbl_1_data_D8B, (char *)lbl_1_data_D96, (char *)lbl_1_data_DA1, (char *)lbl_1_data_DAC, (char *)lbl_1_data_DB7, (char *)lbl_1_data_DC2, (char *)lbl_1_data_DCD, (char *)lbl_1_data_DD8, (char *)lbl_1_data_DE3, (char *)lbl_1_data_DEE, (char *)lbl_1_data_DF9, (char *)lbl_1_data_E04, (char *)lbl_1_data_E0F, (char *)lbl_1_data_E1A, (char *)lbl_1_data_E25, (char *)lbl_1_data_E30, (char *)lbl_1_data_E3B, (char *)lbl_1_data_E46, (char *)lbl_1_data_E51};


/* Game vtable (0x18) followed by 0x50 bytes of unlabelled text in the original object. */
static M782GAMEVTBLDATA lbl_1_data_1348 = {
    {0, 0, fn_1_1C180, 0, (void (*)(MGGAME *))fn_1_1CC34, 0},
    {
    0x76, 0x65, 0x63, 0x74, 0x6F, 0x72, 0x20, 0x6C, 0x65, 0x6E, 0x67, 0x74, 0x68, 0x20, 0x65, 0x72,
    0x72, 0x6F, 0x72, 0x0A, 0x00, 0x4D, 0x65, 0x6D, 0x6F, 0x72, 0x79, 0x20, 0x61, 0x6C, 0x6C, 0x6F,
    0x63, 0x61, 0x74, 0x69, 0x6F, 0x6E, 0x20, 0x66, 0x61, 0x69, 0x6C, 0x75, 0x72, 0x65, 0x00, 0x76,
    0x65, 0x63, 0x74, 0x6F, 0x72, 0x3A, 0x3A, 0x69, 0x6E, 0x73, 0x65, 0x72, 0x74, 0x20, 0x6C, 0x65,
    0x6E, 0x67, 0x74, 0x68, 0x20, 0x65, 0x72, 0x72, 0x6F, 0x72, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00
    },
};
