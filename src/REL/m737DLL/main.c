#define M737DLL_IMPL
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

/* TYPES */
typedef void (*VoidFunc)(void);

void RunStaticInit(const VoidFunc *list);

#define GAME_FLAG_BATTLE_MG 0x10010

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

#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

struct M737Vec_s;

struct M737EvMap_s;

struct M737EvNode_s;

typedef struct M737Timer_s {
    /* 0x0 */ void *timer; /* MGTIMER */
} M737TIMER;

typedef struct M737IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M737INTVEC;

typedef struct M737State_s {
    /* 0x000 */ u8 unk0[0x164];
    /* 0x164 */ s32 landed; /* incremented by fn_1_95AC; the sequence waits for 8 */
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4]; /* 0 = candidate for the random pick */
    /* 0x188 */ s32 lastRow[4]; /* row last touched when a group finished */
    /* 0x198 */ s32 picked; /* number of picks made */
    /* 0x19C */ u8 unk19C[0x1AC - 0x19C];
    /* 0x1AC */ u8 rows[4][6][0x24]; /* first word of each row is cleared on a pick */
} M737STATE;

typedef struct M737Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M737GAME;

#define M737_ENTITY_FLAG(st, i) (*((u8 *)(st) + 0x45 + (i) * 0x28))

#define M737_MODEL_ATTR_CAMMOT 0x40000002

typedef struct M737Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M737DELEGATE;

#define M737_SET_CB(dst, src) \
    do { \
        M737DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)

typedef struct M737Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M737MSG;


#define M737_PARTICLE(id) ((HU3D_PARTICLE *)Hu3DData[(s16)(id)].hookData)

typedef struct M737Ent_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ u8 unkC[0x10]; /* Vec at +0xC: position the spot marker follows */
    /* 0x1C */ s32 rowId; /* copied from the row the entity last touched */
    /* 0x20 */ s32 camIdx; /* index into the camera bit table */
    /* 0x24 */ u8 hit;
    /* 0x25 */ u8 unk25[3]; /* unk25[0]: set when the player was picked */
} M737ENT;

typedef struct M737Row_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 active; /* the sequencer clears this on a pick */
    /* 0x14 */ s32 timer;
    /* 0x18 */ u32 button; /* pad button that hits this row */
    /* 0x1C */ s32 rowId;
    /* 0x20 */ u8 unk20[4];
} M737ROW;

#define M737_ENT(st, i) ((M737ENT *)((u8 *)(st) + 0x20 + (i) * 0x28))

#define M737_ROW(st, slot, i) ((M737ROW *)((u8 *)(st) + 0x19C + (slot) * 0xD8 + (i) * 0x24))

extern int printf(const char *fmt, ...);

struct M737Look_s;

struct M737Pose_s;

struct M737Emitter_s;

typedef struct M737ModelRec_s {
    /* 0x00 */ s16 model;
} M737MODELREC;

typedef struct M737Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M737NODE;

typedef struct M737Cell_s {
    /* 0x00 */ M737MODELREC *mdl;
    /* 0x04 */ Vec vel;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec home;
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ M737NODE *node;
} M737CELL;

typedef struct M737ModelSet_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M737MODELREC *bg;
    /* 0x018 */ M737MODELREC *rec[4];
    /* 0x028 */ M737MODELREC *rec2[4];
    /* 0x038 */ M737MODELREC *marks[4][6];
    /* 0x098 */ u8 pad98[0xF8 - 0x98];
    /* 0x0F8 */ s32 arr[4][2];
    /* 0x118 */ s32 timer;
    /* 0x11C */ M737CELL cells[4][6];
    /* 0x65C */ u8 pad65C[4];
    /* 0x660 */ s32 sound;
    /* 0x664 */ M737DELEGATE cb;
} M737MODELSET;

typedef struct M737Mark_s {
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
    /* 0x6C */ M737DELEGATE cb;
} M737MARK;

typedef struct M737View_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ u8 pad14[0x1B4 - 0x14];
    /* 0x1B4 */ u8 sub1B4[0x1DC - 0x1B4];
    /* 0x1DC */ s32 timer; /* frames until the slide-out starts */
    /* 0x1E0 */ s32 vals[4]; /* camera viewport widths that shrink to targets */
    /* 0x1F0 */ u8 pad1F0[0x1FC - 0x1F0];
    /* 0x1FC */ u8 movieActive;
    /* 0x1FD */ u8 pad1FD[3];
    /* 0x200 */ M737DELEGATE cb;
} M737VIEW;

typedef struct M737Trail_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ u8 sub10[4];
    /* 0x014 */ void *vtbl14;
    /* 0x018 */ Vec pos[4][6];
    /* 0x138 */ f32 size;
} M737TRAIL;

typedef struct M737Particle_s {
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
} M737PARTICLE;

struct M737Emitter_s {
    /* 0x00 */ M737PARTICLE p;
    /* 0x40 */ u8 pad40[0x74 - 0x40];
    /* 0x74 */ void *vtbl74;
    /* 0x78 */ M737DELEGATE cb;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ u8 pad88[4];
    /* 0x8C */ s32 cfg;
    /* 0x90 */ s32 index; /* row index inside the player's group */
    /* 0x94 */ s32 group; /* player/camera group */
    /* 0x98 */ s32 flag;
};

typedef struct M737Emitter_s M737EMITTER;

typedef struct M737PVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *obj, s32 del);
    /* 0x0C */ void (*tick)(void *obj);
    /* 0x10 */ void (*respawn)(void *obj, HU3D_PARTICLE_DATA *data);
    /* 0x14 */ void (*hook)(void *obj, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
} M737PVTBL;

#define M737_PVTBL(obj) ((M737PVTBL *)((M737PARTICLE *)(obj))->vtbl)

struct M737Ring_s;

typedef struct M737Burst_s {
    /* 0x00 */ M737PARTICLE p;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 maxCnt;
    /* 0x48 */ s32 group; /* player/camera group */
    /* 0x4C */ s32 index; /* row index inside the group */
    /* 0x50 */ u8 pad50[0x64 - 0x50];
    /* 0x64 */ f32 size; /* upper bound of the particle scale */
    /* 0x68 */ u8 pad68[0x74 - 0x68];
    /* 0x74 */ M737DELEGATE cb;
} M737BURST;

typedef struct M737Ring_s {
    /* 0x00 */ M737PARTICLE p;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 maxCnt;
    /* 0x48 */ s32 group;
    /* 0x4C */ u8 pad4C[0x64 - 0x4C];
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 radius; /* step along the circle per frame */
    /* 0x6C */ u8 pad6C[0x74 - 0x6C];
    /* 0x74 */ M737DELEGATE cb;
} M737RING;

struct M737Player_s;

struct M737StateObj_s;

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];

extern int fprintf(FILESTUB *file, const char *fmt, ...);

extern void fn_800F6464(void);

#define M737_VEC_MAX 0x3FFFFFFF

typedef struct M737GameData_s {
    /* 0x00 */ M737INTVEC vecA;
    /* 0x0C */ M737INTVEC vecB;
} M737GAMEDATA;

typedef struct M737StateObj_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M737INTVEC vec;
    /* 0x020 */ u8 pad20[0x160 - 0x20];
    /* 0x160 */ s32 unk160;
    /* 0x164 */ s32 landed;
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4];
    /* 0x188 */ s32 aux[4];
    /* 0x198 */ s32 picked;
    /* 0x19C */ u8 rows[0x4FC - 0x19C];
    /* 0x4FC */ M737DELEGATE cb;
} M737STATEOBJ;

typedef struct M737EntSrc_s {
    /* 0x00 */ u8 pad0[0x34];
    /* 0x34 */ s32 f34;
    /* 0x38 */ s32 f38;
    /* 0x3C */ u8 pad3C[0xC];
    /* 0x48 */ Vec pos;
    /* 0x54 */ u8 pad54[0xC];
    /* 0x60 */ Vec vel;
} M737ENTSRC;

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 count, u32 size);

struct M737Ctrl_s;

struct M737Player_s;

typedef struct M737CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M737Ctrl_s *(*dtor)(struct M737Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M737Ctrl_s *ctrl, M737MSG *msg);
    /* 0x10 */ void (*update)(struct M737Ctrl_s *ctrl, struct M737Player_s *player);
} M737CTRLVTBL;

typedef struct M737Ctrl_s {
    /* 0x00 */ M737CTRLVTBL *vtbl;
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
    /* 0x44 */ M737DELEGATE cb;
} M737CTRL;

typedef struct M737Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 inp[4];
    /* 0x14 */ M737MODELREC chr; /* character model handle: first field is the Hu3D id */
    /* 0x16 */ u8 pad16[0x28 - 0x16];
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M737CTRL *ctrl; /* AI (0x50) or human (0x2C) controller with a virtual destructor */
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
    /* 0x6C */ M737MODELREC *mdl;
    /* 0x70 */ char *hookA;
    /* 0x74 */ char *hookB;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M737DELEGATE cb;
} M737PLAYER;

typedef struct M737CtrlHolder_s {
    M737CTRL *ctrl;
} M737CTRLHOLDER;

extern f32 fn_1_6008(s32 n);

extern f64 fn_1_5FF4(f64 sec);

typedef struct M737Spot_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M737MODELREC sub10;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ Vec pos;
    /* 0x24 */ s32 index;
    /* 0x28 */ ANIMDATA *anim;
} M737SPOT;

typedef struct M737SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M737SNDVIEW;

typedef struct M737Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M737RANGE;

extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);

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

typedef struct M737Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M737LOOK;

#define Span_FIT(A, B, LO, HI)                                                                     \
    {                                                                                              \
        f32 x_ = (A);                                                                              \
        f32 y_ = (B);                                                                              \
        f32 lo_ = (LO);                                                                            \
        f32 hi_ = (HI);                                                                            \
        f32 under_ = Span_Under(x_, lo_);                                                          \
        f32 over_ = Span_Over(y_, hi_);                                                            \
        f32 shift_ = Span_Max(under_, over_);                                                      \
        x_ = Span_Clamp(x_, lo_, hi_) - shift_;                                                    \
        y_ = shift_ + Span_Clamp(y_, lo_, hi_);                                                    \
        (A) = x_;                                                                                  \
        (B) = y_;                                                                                  \
    }

typedef struct ZeroV_s {
    s32 v;
} ZEROV;

typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

#define SPR_PAR(n) SprParentOf(n)

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

#define SPR_RED(n) ((n)->parent & 1)

typedef struct M737Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M737VEC;

typedef struct M737CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M737CAMENT;

typedef struct M737Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M737VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M737VEC b; /* f32[] sphere radii */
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
} M737SOLVE;


typedef struct M737Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M737SPHERE;

typedef struct M737Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M737VPORT;

typedef struct M737Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M737POSE;

typedef struct M737CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M737CAMMOTION;


struct M737Vec_s;

typedef struct M737Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M737PTMF;

typedef struct M737Bound_s {
    /* 0x0 */ M737PTMF mfn;
    /* 0xC */ void *obj;
} M737BOUND;

/* The bound functor's constructor returns its `this`; the value is not used. */
static inline M737BOUND *M737_BoundThis(M737BOUND *b)
{
    return b;
}

/* Copies a member-function pointer (by value) into *dst. */
static inline void M737PtmfSet(M737PTMF *dst, M737PTMF f)
{
    *dst = f;
}

typedef struct M737Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M737BOUND bound;
} M737FUNCTOR;

typedef struct M737MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M737MOTENT;

typedef struct M737KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M737KILLFN;

typedef struct M737LookEx_s {
    /* 0x00 */ M737LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M737LOOKEX;

typedef struct M737Bind_s {
    /* 0x0 */ u8 (*fn)(M737MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M737BIND;

typedef struct M737FnNode_s {
    /* 0x0 */ struct M737FnNode_s *left;
    /* 0x4 */ struct M737FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M737FUNCTOR *key;
} FNNODE;

typedef struct M737FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

typedef struct M737EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

typedef struct M737EvNode_s {
    /* 0x0 */ struct M737EvNode_s *left;
    /* 0x4 */ struct M737EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

typedef struct M737EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

typedef struct M737EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M737EVMSG;

typedef struct M737QEnt_s {
    /* 0x0 */ M737EVMSG msg;
    /* 0xC */ f32 time;
} M737QENT;

typedef struct M737EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M737VEC queue; /* heap of M737QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M737EVHUB;

typedef struct M737Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M737CALLER;

typedef struct M737FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M737EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

extern char lbl_1_data_14BB[];

extern char lbl_1_data_14A1[];

extern u8 lbl_1_data_1489;

extern u8 lbl_1_data_148A;

extern u8 lbl_1_data_148B;

#define PARENT_OF(n) ((FNNODE *)(*(u32 *)&(n)->parent & ~1))

#define RB_PAR(n) ((FNNODE *)((n)->parent & ~1u))

#define RB_RED(n) (((n)->parent & 1) != 0)

#define RB_SETPAR(n, p) ((n)->parent = (u32)(p) | ((n)->parent & 1))

#define RB_SETRED(n) ((n)->parent |= 1)

#define RB_SETBLK(n) ((n)->parent &= ~1u)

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

typedef struct M737PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M737QENT *data;
    /* 0xC */ u8 cmp;
} M737PQ;

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

typedef struct M737LNode_s {
    /* 0x0 */ struct M737LNode_s *next;
    /* 0x4 */ struct M737LNode_s *prev;
} LNODE;

typedef struct M737Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M737OBJ;

typedef struct M737RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;

/* map<s32, ...>::iterator */
typedef struct M737RegIter_s {
    /* 0x0 */ struct M737RegNode_s *n;
} REGITER;

typedef struct M737RegNode_s {
    /* 0x0 */ struct M737RegNode_s *left;
    /* 0x4 */ struct M737RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;

typedef struct M737RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;

typedef struct M737Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M737REG;

typedef struct M737RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;

typedef struct M737Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M737HOOK;

typedef struct M737Lsn_s {
    struct M737Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

typedef struct M737MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M737MT;

/* Character model: model record, motion table {key, motion id} and a motion speed. */
typedef struct M737Char_s {
    /* 0x00 */ M737MODELREC m;
    /* 0x04 */ M737VEC motions;
} M737CHAR;

typedef struct M737CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M737CHAR ch;
} M737CHROBJ;

typedef struct M737S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M737S16VEC;

extern void *memmove(void *dst, const void *src, u32 n);

extern void *memcpy(void *dst, const void *src, u32 n);

#define CHROBJ ((M737CHROBJ *)p)

typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

extern void OSInitSemaphore(void *sem, s32 count);

extern s32 OSWaitSemaphore(void *sem);

extern s32 OSSignalSemaphore(void *sem);

/* EXTERNS */

extern void *lbl_1_bss_18;
extern void *lbl_1_bss_1C;
extern GAMESHELL *lbl_1_bss_30;
extern s32 lbl_1_bss_38;
extern s32 lbl_1_bss_3C;
extern M737REG *lbl_1_bss_4;
extern s32 lbl_1_bss_40;
extern SPRCACHE *lbl_1_bss_78;
extern OPHEAP *lbl_1_bss_80;
extern void *lbl_1_bss_90;
extern s32 lbl_1_bss_98;
extern s32 lbl_1_bss_9C;
extern s32 lbl_1_bss_A0;
extern u8 lbl_1_bss_A4;
extern u8 lbl_1_bss_A5;
extern u8 lbl_1_bss_A8;
extern u8 lbl_1_bss_A9;
extern M737MT lbl_1_bss_B0;
extern void *lbl_1_bss_C;
extern u8 lbl_1_data_164[];
extern char lbl_1_data_4EE[];
extern char lbl_1_data_50B[];
extern M737SNDVIEW lbl_1_data_810[16];
extern M737RANGE lbl_1_data_8D0;
extern M737DELEGATE lbl_1_data_90;
extern char lbl_1_data_918[];
extern char lbl_1_data_924[];
extern char lbl_1_data_92C[];
extern char lbl_1_data_955[];
extern char lbl_1_data_96F[];
extern char lbl_1_data_98C[];
extern char lbl_1_data_9B0[];
extern M737DELEGATE lbl_1_data_9C;
extern void *lbl_1_data_A08;
extern u8 lbl_1_data_A18;
extern u8 lbl_1_data_A19;
extern char lbl_1_data_A31[];
extern char lbl_1_data_A4B[];
extern void *lbl_1_data_B48[];
extern GAMESHELLVTBL lbl_1_data_B58;
extern u8 lbl_1_data_F4;
extern s32 lbl_1_rodata_2A8;
extern s32 lbl_1_rodata_5E8;
extern f32 lbl_1_rodata_6D8;
extern f32 lbl_1_rodata_6DC;
extern f32 lbl_1_rodata_6E0;
extern f32 lbl_1_rodata_724;
extern f32 lbl_1_rodata_738;
extern f32 lbl_1_rodata_73C;
extern f32 lbl_1_rodata_744;
extern f32 lbl_1_rodata_74C;
extern f32 lbl_1_rodata_750;
extern f32 lbl_1_rodata_758;
extern f32 lbl_1_rodata_75C;
extern f32 lbl_1_rodata_798;
extern f64 lbl_1_rodata_7C0;
extern u32 lbl_1_rodata_970[2];

/* ported types */
typedef struct M737MotModel_s M737MOTMODEL;
typedef struct TreeNode_s TREENODE;
typedef struct M737Pair28_s M737PAIR28;
typedef struct M737Wheel_s M737WHEEL;
typedef struct CtrlIn_s CTRLIN;
typedef struct M737Particle2_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ HU3D_PARTICLE_HOOK cb;
    /* 0x8 */ struct M737Emitter2_s *owner;
} M737PARTICLE2;

typedef struct M737Emitter2_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec dir;
    /* 0x18 */ f32 speed;
    /* 0x1C */ M737PARTICLE2 part;
    /* 0x28 */ f32 gravity;
} M737EMITTER2;

/* ported types */


/* ported types */
typedef struct M737Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M737BCAST;

typedef struct M737BcPair_s {
    s32 key;
    M737FUNCTOR *f;
} BCPAIR;

typedef struct M737BcNode_s {
    /* 0x0 */ struct M737BcNode_s *left;
    /* 0x4 */ struct M737BcNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ BCPAIR pair;
} BCNODE;

typedef struct M737BcMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ BCNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ BCNODE *begin;
} BCMAP;

typedef struct SprMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ SPRNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ SPRNODE *begin;
} SPRMAP;

typedef struct Listener_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ SPRMAP *map;
} LISTENER;

typedef struct SprPair2_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} SPRPAIR2;

typedef struct VObj_s {
    struct VObjVtbl_s *vtbl;
} VOBJ;

#pragma cplusplus on
/* C++ views used only for virtual calls: vptr position by name, slot 0 (vtable + 8) is the deleting dtor. */
struct M737V0 {
    virtual M737V0 *Dtor(s16 del);
    virtual void Run(void);
};
struct M737V8 {
    /* 0x00 */ s32 link[2];
    virtual M737V8 *Dtor(s16 del);
    virtual void Update(void);
};
struct M737VFunctor {
    virtual M737VFunctor *Dtor(s16 del);
    virtual void Call(void *arg);
};
#pragma cplusplus reset

typedef struct VObjVtbl_s {
    void *rtti[2];
    struct VObj_s *(*dtor)(VOBJ *, s16);
} VOBJVTBL;

typedef struct M737FVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M737FUNCTOR *(*dtor)(M737FUNCTOR *f, s16 del);
    /* 0xC */ void (*call)(M737FUNCTOR *f, s32 *ev);
} M737FVTBL;

/* Engine object vtable layout (data_AD0 and derived). */
typedef struct M737ObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *(*dtor)(void *obj, s16 del);
    /* 0xC */ void (*vf3)(void *obj);
} M737OBJVTBL;

extern void *lbl_1_data_A88[];
extern u8 lbl_1_data_AEC;
extern u8 lbl_1_data_AED;
extern u8 lbl_1_data_AEE;
extern u8 lbl_1_data_AEF;
extern void *lbl_1_data_AD0[];
extern u32 lbl_1_data_AE0[3];

/* ported types */
#define GAME_FLAG_NOREWARD 0x10010

typedef struct M737HookVt_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *dtor;
    /* 0xC */ void (*draw)(struct M737HookObj_s *obj, void *mtx);
} M737HOOKVT;

typedef struct M737HookObj_s {
    /* 0x0 */ s16 id;
    /* 0x4 */ M737HOOKVT *vt;
} M737HOOKOBJ;


typedef struct M737Model_s {
    /* 0x0 */ s16 id;
} M737MODEL;

/* ported types */
typedef struct M737CleanNode_s {
    /* 0x0 */ struct M737CleanNode_s *next;
    /* 0x4 */ void (*dtor)(void *obj, s32 del);
    /* 0x8 */ void *obj;
} M737CLEANNODE;

typedef struct FRange_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} FRANGE;


typedef struct M737Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M737WRAP;

/* Virtual stick: turns a world direction into camera-relative stick input, fed to MgPlayerPadSet. */
typedef struct AngleObj_s {
    /* 0x00 */ u16 id; /* camera bit */
    /* 0x04 */ M737WRAP dir; /* stick angle, wrapped */
    /* 0x14 */ f32 stkX;
    /* 0x18 */ f32 stkY;
    /* 0x1C */ u32 btnDown;
    /* 0x20 */ u32 btn;
} ANGLEOBJ;

extern void *lbl_1_bss_88; /* global destructor chain head */

/* ported types */
#define M737_WRAP(out, w, t) \
    do { \
        if ((t) < (w)->min) { \
            (out) = (w)->max - (f32)fmod((w)->min - (t), (w)->len); \
        } else if ((t) >= (w)->max) { \
            (out) = (w)->min + (f32)fmod((t) - (w)->max, (w)->len); \
        } else { \
            (out) = (t); \
        } \
    } while (0)

typedef struct FunctorVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *dtor;
    /* 0xC */ void (*call)(struct Functor_s *f, void *arg);
} FUNCTORVTBL;

typedef struct Functor_s {
    /* 0x0 */ FUNCTORVTBL *vtbl;
} FUNCTOR;

typedef struct EvIter_s {
    EVNODE *node;
} EVITER;


typedef struct Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ TREENODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ TREENODE *begin;
} TREE;

/* ported types */
#define QCONS(D, S) \
    { \
        M737QENT *volatile ta = (D); \
        M737QENT *volatile pa = ta; \
        if (pa != 0) { \
            M737QENT *cp = pa; \
            QENT_COPY(cp, (S)) \
            { \
                M737QENT *volatile tb = cp; \
                M737QENT *volatile tc = tb; \
                pa = tc; \
            } \
        } \
    }

#define QCONSV(D, S) \
    { \
        M737QENT *volatile ta = (D); \
        M737QENT *volatile pa = ta; \
        if (pa != 0) { \
            M737QENT *volatile cp = pa; \
            QENT_COPY(cp, (S)) \
            { \
                M737QENT *volatile tb = cp; \
                M737QENT *volatile tc = tb; \
                pa = tc; \
            } \
        } \
    }

typedef struct M737VObjVtbl_s {
    void *pad[3];
    void (*slot3)(void *self, void *arg);
} M737VOBJVTBL;

typedef struct M737VObj_s {
    M737VOBJVTBL *vtbl;
} M737VOBJ;

typedef struct EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ u8 queue[0x18];
} EVHUB;

/* ported types */
#define M737_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

typedef struct M737VObjVtbl2_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ struct M737VObj2_s *(*dtor)(struct M737VObj2_s *obj, s16 del);
} M737VOBJVTBL2;

typedef struct M737VObj2_s {
    /* 0x0 */ u8 pad0[8];
    /* 0x8 */ M737VOBJVTBL2 *vtbl;
} M737VOBJ2;

typedef struct M737Owner_s {
    /* 0x0 */ M737VOBJ2 *obj;
} M737OWNER;

typedef struct LNode2_s {
    /* 0x0 */ struct LNode2_s *next;
    /* 0x4 */ struct LNode2_s *prev;
} LNODE2;

typedef struct EngObj_s {
    /* 0x0 */ LNODE2 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} ENGOBJ;

typedef struct ModelRef_s {
    /* 0x0 */ s16 id;
} MODELREF;

typedef struct Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} LOOK;

typedef struct CamState_s {
    /* 0x00 */ LOOK look;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec target;
    /* 0x3C */ u8 pad3C[0x10];
    /* 0x4C */ u8 flag;
} CAMSTATE;

typedef struct LookEx_s {
    /* 0x00 */ LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} LOOKEX;

typedef struct CamObj_s {
    /* 0x00 */ ENGOBJ base;
    /* 0x10 */ MODELREF model;
    /* 0x14 */ CAMSTATE cam;
    /* 0x64 */ u8 pad64[0x50];
    /* 0xB4 */ LOOKEX look;
    /* 0xDC */ Vec vec;
} CAMOBJ;

typedef struct CamEnt_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ Vec c;
} CAMENT;

typedef struct M737CtlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *ctl, s16 del);
    /* 0x0C */ void (*poll)(void *ctl, u8 *out);
} M737CTLVTBL;

typedef struct M737Ctl_s {
    /* 0x00 */ M737CTLVTBL *vtbl;
    /* 0x04 */ u8 btn[2]; /* [0] A-like, [1] B-like button for the current frame */
    /* 0x08 */ s32 unk8;
    /* 0x0C */ void *owner; /* player object: +0x10 pad ref, +0x34 slot id */
} M737CTL;

/* Predicate of the std::sort partitions: compare against the value at pivot. */
typedef struct M737Cmp_s {
    /* 0x0 */ u8 less; /* empty std::less<int> */
    /* 0x4 */ s32 *pivot;
} M737CMP;

extern s32 lbl_1_bss_70;
extern s8 lbl_1_bss_74;
extern void *lbl_1_data_7FC[];

/* ported types */
typedef struct M737Ply_s M737PLY;
typedef M737PLY CTRLOWNER;

/* Per-frame controller input (stick + buttons). */
typedef struct PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} PADIN;

/* Controller base: reads PADIN and feeds a virtual stick that drives the MgPlayer. */
typedef struct CtrlBase_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ PADIN in;
    /* 0x18 */ u8 pad18[8];
    /* 0x20 */ CTRLOWNER *owner;
    /* 0x24 */ ANGLEOBJ ang;
} CTRLBASE;

typedef struct PadCtrl_s {
    /* 0x00 */ CTRLBASE base;
    /* 0x48 */ s32 padNo;
} PADCTRL;

typedef struct Ptmf_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} PTMF;

#define M737_COM_VISIT_MAX 32

/* COM controller: walks to field cells and stands on them. */
typedef struct ComCtrl_s {
    /* 0x000 */ CTRLBASE base;
    /* 0x048 */ s32 dif;
    /* 0x04C */ s32 cell; /* target cell, -1 = none */
    /* 0x050 */ Vec goal; /* target cell position */
    /* 0x05C */ f32 time; /* seconds since the round started */
    /* 0x060 */ f32 holdMax; /* how long to stay on a cell */
    /* 0x064 */ f32 hold;
    /* 0x068 */ f32 wait; /* time until the next target re-pick */
    /* 0x06C */ f32 waitMax;
    /* 0x070 */ s32 visited[M737_COM_VISIT_MAX];
    /* 0x0F0 */ s32 visitedNum;
    /* 0x0F4 */ s32 mode; /* -1 none, 0..2 random behaviour */
    /* 0x0F8 */ M737DELEGATE state;
    /* 0x104 */ M737BCAST bcast;
} COMCTRL;

typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

/* Owner of an animation state (only the field fn_1_2154 reads is known). */
typedef struct M737Act_s {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ void *anim;
} M737ACT;


typedef struct M737World_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ void *objs[4];
    /* 0x14 */ M737VEC anims; /* ANIMDATA*, killed in the dtor */
    /* 0x20 */ M737VEC things; /* objects with a virtual dtor at fn_1_1D1B4 */
} M737WORLD;

typedef struct M737Event_s {
    /* 0x0 */ s32 type;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ s32 *id;
} M737EVENT;


extern void *lbl_1_data_A8[];
extern void *lbl_1_data_BC[];
extern void *lbl_1_data_D0[];
extern void *lbl_1_data_E4[];

/* ported types */
typedef struct M737GameObj_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* thread wrapper: vtable at +0x30, OSThread at +0x38 */
    /* 0x368 */ void *state; /* 0x38 byte holder: MgTimer id at +0x30, vector at +0x34 */
    /* 0x36C */ u8 pad36C[4];
} M737GAMEOBJ;

typedef struct EngReg_s {
    /* 0x00 */ TREE types;
    /* 0x10 */ TREE pre;
    /* 0x20 */ TREE post;
} ENGREG;

typedef struct PtrVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void **data;
} PTRVEC;

typedef struct View_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ struct ModelRef2_s *bg;
    /* 0x08 */ struct ModelRef2_s *bg2;
    /* 0x0C */ PTRVEC anims;
    /* 0x18 */ PTRVEC models;
} VIEW;

typedef struct GameSub_s {
    /* 0x00 */ u8 hubHolder[4];
    /* 0x04 */ ENGREG reg;
    /* 0x34 */ VIEW view;
} GAMESUB;

typedef struct Registry_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE *map;
} REGISTRY;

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

typedef struct M737CbObj_s {
    /* 0x00 */ u8 base[0xC];
    /* 0x0C */ M737DELEGATE cb;
} M737CBOBJ;

typedef struct M737Cam_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 pad0C[4];
    /* 0x010 */ M737CAMENT ent[4];
    /* 0x100 */ u8 obj100[0x28];
    /* 0x128 */ s32 w;
    /* 0x12C */ s32 h;
    /* 0x130 */ u8 pad130[8];
    /* 0x138 */ f32 wait;
    /* 0x13C */ s16 mot;
    /* 0x140 */ M737PTMF cb;
    /* 0x14C */ M737BCAST bc;
} M737CAM;

typedef struct M737Reel_s {
    /* 0x00 */ M737MODEL *model;
    /* 0x04 */ Vec pos;
    /* 0x10 */ f32 rot; /* angle in degrees */
    /* 0x14 */ f32 spd; /* degrees per frame */
    /* 0x18 */ f32 goal; /* angle to stop on */
    /* 0x1C */ s32 state; /* 0 idle, 1 spinning up, 2 slowing to goal */
    /* 0x20 */ s32 sym[5]; /* symbol on each of the 5 faces */
    /* 0x34 */ s32 wait; /* frames until it may be started again */
} M737REEL;

struct M737Wheel_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 pad0C[8];
    /* 0x014 */ void *hsf; /* data 0xA00013, the reel textures */
    /* 0x018 */ u8 locked; /* set when somebody reached 3 and the round is over */
    /* 0x01C */ s32 cnt; /* start countdown */
    /* 0x020 */ s32 sfxA[4]; /* spin sound handles */
    /* 0x030 */ s32 sfxB[4];
    /* 0x040 */ M737MODEL *modelA;
    /* 0x044 */ M737MODEL *modelB;
    /* 0x048 */ M737REEL reelA[4];
    /* 0x128 */ M737REEL reelB[4];
    /* 0x208 */ s32 want[4][3]; /* symbols each slot still has to hit, -1 once hit */
    /* 0x238 */ s32 want2[4][3]; /* shuffled copy (what the COM aims at) */
    /* 0x268 */ s32 score[4];
    /* 0x278 */ u8 active[4]; /* reel pair is armed for a stop check */
    /* 0x27C */ s32 permA[5];
    /* 0x290 */ s32 permB[5];
    /* 0x2A4 */ s16 animA[4][5];
    /* 0x2CC */ s16 animB[4][5];
    /* 0x2F4 */ M737PTMF state;
    /* 0x300 */ M737BCAST bc;
};


typedef struct M737Spot2_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ M737MODEL model;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ s32 slot;
    /* 0x18 */ s32 side;
    /* 0x1C */ Vec goal;
    /* 0x28 */ Vec cur;
    /* 0x34 */ Vec dir;
    /* 0x40 */ Vec rot; /* z is the swing angle */
    /* 0x4C */ f32 spd;
    /* 0x50 */ s32 state;
    /* 0x54 */ M737PTMF cb;
    /* 0x60 */ M737BCAST bc;
} M737SPOT2;

typedef struct LNode3_s {
    /* 0x0 */ struct LNode3_s *prev;
    /* 0x4 */ struct LNode3_s *next;
    /* 0x8 */ void *vtbl;
} LNODE3;

typedef struct CtrlInVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ CTRLIN *(*dtor)(CTRLIN *, s16);
    /* 0x0C */ void (*update)(CTRLIN *, f32 *);
} CTRLINVTBL;

struct CtrlIn_s {
    /* 0x00 */ CTRLINVTBL *vtbl;
    /* 0x04 */ f32 f4;
    /* 0x08 */ f32 f8;
    /* 0x0C */ f32 fC;
    /* 0x10 */ s32 n10;
};


typedef struct S16Vec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ s16 *data;
} S16VEC;

typedef struct PlayerObj_s {
    /* 0x00 */ LNODE3 node;
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ Vec cur;
    /* 0x1C */ Vec prev;
    /* 0x28 */ u8 pad28[4];
    /* 0x2C */ f32 rotY;
    /* 0x30 */ u8 pad30[4];
    /* 0x34 */ u8 f34;
    /* 0x35 */ u8 f35;
    /* 0x36 */ u8 pad36[2];
    /* 0x38 */ s32 playerNo;
    /* 0x3C */ s32 state;
    /* 0x40 */ s16 shadow;
    /* 0x42 */ s16 model;
    /* 0x44 */ u8 pad44[8];
    /* 0x4C */ u32 motCur;
    /* 0x50 */ s32 cnt50;
    /* 0x54 */ f32 fallVel;
    /* 0x58 */ u8 vibrated;
    /* 0x59 */ u8 pad59[3];
    /* 0x5C */ s32 cnt;
    /* 0x60 */ u8 mode;
    /* 0x61 */ u8 pad61[3];
    /* 0x64 */ MGPLAYER *player;
    /* 0x68 */ CTRLIN *sub;
    /* 0x6C */ LISTENER lis;
    /* 0x74 */ PTMF cb;
    /* 0x80 */ S16VEC motions;
} PLAYEROBJ;

extern s32 lbl_1_bss_20;
extern s32 lbl_1_bss_24;
extern s32 lbl_1_bss_28;
extern void *lbl_1_data_200[];
extern void *lbl_1_data_30C[];
extern void *lbl_1_data_36C[];
extern void *lbl_1_data_37C[];
extern void *lbl_1_data_4C0[];
extern void *lbl_1_data_528[];
extern void *lbl_1_data_6A0[];

/* Dispatches msg to every functor registered in the hub for msg->key (CEventBroadcaster::Send). */
#define M737_HUB_FIRE(hub, mp)                                                    \
    {                                                                             \
        SPRNODE *found;                                                           \
        EVNODE *volatile it;                                                      \
        EVNODE *volatile end;                                                     \
        EVNODE *volatile e0;                                                      \
        EVPAIR *volatile pr;                                                      \
        FNSET *set;                                                               \
                                                                                  \
        fn_1_1CFEC(&found, (SPRCACHE *)&(hub)->map, &(mp)->key);                  \
        it = (EVNODE *)found;                                                     \
        e0 = (EVNODE *)&(hub)->map.root;                                          \
        end = e0;                                                                 \
        if (it != end && (pr = &it->pair, set = &pr->set, set->size) != 0) {     \
            M737CALLER f;                                                         \
            M737CALLER g;                                                         \
            FNNODE *volatile i;                                                   \
            FNNODE *volatile last;                                                \
                                                                                  \
            f.fn = (s32 (*)(void *, void *))fn_1_1C4C4;                           \
            f.arg = (mp);                                                         \
            g = f;                                                                \
            i = set->begin;                                                       \
            last = (FNNODE *)&set->root;                                          \
            while (i != last) {                                                   \
                M737FUNCTOR *volatile k = i->key;                                 \
                                                                                  \
                g.fn(k, g.arg);                                                   \
                fn_1_1D0F8((void *)&i);                                           \
            }                                                                     \
        } else {                                                                  \
            printf("CEventBroadcaster::WARNING\nlistener not found in ch.%d\n", (mp)->key); \
        }                                                                         \
    }

#define M737_CELL_NUM 18
#define M737_HU3D_DISPOFF 1
#define M737_ABS(x) ((x) < 0 ? -(x) : (x))

/* Field cell lists built by fn_1_7A78 for one player. */
typedef struct M737CellList_s {
    /* 0x00 */ s32 num;
    /* 0x04 */ s32 cell[M737_CELL_NUM];
} M737CELLLIST;

typedef struct M737Cells_s {
    /* 0x00 */ s32 pad0;
    /* 0x04 */ M737CELLLIST own; /* cells already owned by the player */
    /* 0x50 */ M737CELLLIST other; /* cells not owned by the player */
    /* 0x9C */ M737CELLLIST mate; /* cells owned by the partner */
} M737CELLS;

/* Playing field: 18 cells that players claim by standing on them (bss_0). */
typedef struct M737Field_s {
    /* 0x000 */ M737OBJ base;
    /* 0x010 */ s32 cur;
    /* 0x014 */ M737PLY *players[4];
    /* 0x024 */ u8 flag[4];
    /* 0x028 */ s32 team[4];
    /* 0x038 */ s32 slot[4];
    /* 0x048 */ s32 hold[4]; /* cell each player is standing on, -1 = none */
    /* 0x058 */ s32 target[4]; /* cell each COM is heading to, -1 = none */
    /* 0x068 */ Vec cellPos[M737_CELL_NUM];
    /* 0x140 */ s32 cellOwner[M737_CELL_NUM]; /* player number, -1 = free */
    /* 0x188 */ u8 cellOpen[M737_CELL_NUM];
    /* 0x19A */ u8 pad19A[2];
    /* 0x19C */ s32 score[2]; /* per team */
} M737FIELD;

extern M737FIELD *lbl_1_bss_0;

/* One player (0x90 bytes, vtbl data_4C0). */
struct M737Ply_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ s16 model;
    /* 0x12 */ s16 charNo;
    /* 0x14 */ s32 playerNo;
    /* 0x18 */ MGPLAYER *player;
    /* 0x1C */ CTRLBASE *ctrl;
    /* 0x20 */ Vec pos;
    /* 0x2C */ f32 f2C;
    /* 0x30 */ f32 f30;
    /* 0x34 */ f32 f34;
    /* 0x38 */ f32 rotY;
    /* 0x3C */ u8 pad3C[0xC];
    /* 0x48 */ u8 f48;
    /* 0x4C */ s32 bumps; /* body hits taken (COM re-targets when too many) */
    /* 0x50 */ u8 active;
    /* 0x51 */ u8 f51;
    /* 0x54 */ s32 f54;
    /* 0x58 */ u8 f58;
    /* 0x59 */ u8 f59;
    /* 0x5C */ struct M737Panel_s *cell; /* cell stood on */
    /* 0x60 */ s32 slot;
    /* 0x64 */ s32 team;
    /* 0x68 */ M737BCAST bcast;
    /* 0x70 */ M737DELEGATE state;
    /* 0x7C */ s32 stateNo;
    /* 0x80 */ s32 f80;
    /* 0x84 */ M737VEC vec84;
};

/* Builds a bound member-function from a PTMF table entry and registers it on a broadcaster. */
#define M737_BIND(bc, tbl, key)                 \
    {                                           \
        M737PTMF a = *(M737PTMF *)&(tbl);       \
        M737PTMF b = a;                         \
        M737PTMF c = b;                         \
        M737BOUND bd;                           \
        M737BOUND *p1;                          \
        M737BOUND *p2;                          \
        M737BOUND *p3;                          \
        bd.mfn = c;                             \
        p1 = &bd;                               \
        bd.obj = thisP;                          \
        p2 = &bd;                               \
        p3 = &bd;                               \
        fn_1_1608((bc), p3, (key));             \
    }

extern M737DELEGATE lbl_1_data_0;
extern M737DELEGATE lbl_1_data_C;
extern M737DELEGATE lbl_1_data_18;
extern M737DELEGATE lbl_1_data_24;
extern M737DELEGATE lbl_1_data_30;
extern M737DELEGATE lbl_1_data_3C;
extern M737DELEGATE lbl_1_data_48;
extern M737DELEGATE lbl_1_data_54;
extern M737DELEGATE lbl_1_data_60;
extern M737DELEGATE lbl_1_data_6C;
extern M737DELEGATE lbl_1_data_78;
extern M737DELEGATE lbl_1_data_84;
extern f32 lbl_1_rodata_50[];
extern f32 lbl_1_rodata_64[];

extern s32 lbl_1_data_320[];
extern void *lbl_1_data_338[];

/* Screen-copy object (bss_8): copies the EFB into a texture used for projected shadows. */
typedef struct M737Shadow_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ M737HOOK hook;
    /* 0x18 */ GXTexObj tex;
    /* 0x38 */ M737VEC buf;
} M737SHADOW;

/* Burst of dust particles that removes itself when all particles are gone (type 6). */
typedef struct M737Dust_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ M737PARTICLE2 part;
} M737DUST;

/* Looping sparkle emitter around a point (0x28 bytes). */
typedef struct M737Spark_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *pt;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec rot;
    /* 0x24 */ u8 on;
    /* 0x25 */ u8 done;
} M737SPARK;

/* Game resources listener (bss_14, 0x30 bytes): sprite anims and helper vectors. */
typedef struct M737Res_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ M737VEC anims; /* ANIMDATA * */
    /* 0x14 */ M737VEC v14;
    /* 0x20 */ M737VEC v20;
    /* 0x2C */ void *p2C;
} M737RES;

extern M737RES *lbl_1_bss_14;
extern M737SHADOW *lbl_1_bss_8;
extern void *lbl_1_data_130[];
extern u8 lbl_1_data_140[];
extern u8 lbl_1_data_108;
extern GXColor lbl_1_rodata_84;

/* Particle effect object types 6 (bubbles, fire) share the M737DUST layout. */
#define M737_PART_OF(o) ((o) != 0 ? &(o)->part : 0)

extern f32 lbl_1_bss_10; /* gravity per frame^2 */
extern f32 lbl_1_data_10C;
extern void *lbl_1_data_110[];
extern void *lbl_1_data_120[];

/* Appends val to an M737INTVEC (vector<T*>::push_back). */
#define M737_PUSH(vec, val)                                        \
    {                                                              \
        s32 pv = (s32)(val);                                       \
        s32 *pend = (vec)->data + (vec)->count;                    \
                                                                   \
        fn_1_54BC((vec), pend, 1, &pv);                            \
    }

extern void *lbl_1_data_1B8[];
extern Vec lbl_1_rodata_120;
extern Vec lbl_1_rodata_12C;
extern GXColor lbl_1_rodata_138;
extern Vec lbl_1_rodata_154;
extern Vec lbl_1_rodata_160[4];
extern Vec lbl_1_rodata_190[4];
extern Vec lbl_1_rodata_1F0[2];

typedef struct M737Vec2_s {
    Vec v[2];
} M737VEC2;

/* Owned by the game: event hub owner, object registry and the resources listener (0x64 bytes). */
typedef struct M737Holder_s {
    /* 0x00 */ void *hubOwner;
    /* 0x04 */ u8 reg[0x30];
    /* 0x34 */ M737RES res;
} M737HOLDER;

/* Scene/round state (bss_2C, 0x50 bytes). Only the bytes Game_Run polls are named here. */
/* Round timer (4 bytes; fn_1_FEEC): wraps a countdown, registered as bss_18. */
typedef struct M737RTimer_s {
    /* 0x0 */ M737TIMER base;
} M737RTIMER;

/* Target-kind board shown above the field (type 0, 0x88 bytes; fn_1_100C0): one icon model per kind,
   shown in a shuffled order, drawn through a water-ripple material hook. */
typedef struct M737Board_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ M737MODELREC *icon[6];
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ f32 scrollY; /* ripple texture scroll */
    /* 0x38 */ f32 warp; /* ripple strength */
    /* 0x3C */ f32 scale; /* icon scale */
    /* 0x40 */ M737INTVEC order; /* shuffled kinds */
    /* 0x4C */ s32 next; /* index into order */
    /* 0x50 */ ANIMDATA *tex[2];
    /* 0x58 */ s32 texNo;
    /* 0x5C */ f32 zoom;
    /* 0x60 */ s32 time;
    /* 0x64 */ s32 kind;
    /* 0x68 */ u8 ready; /* animation finished */
    /* 0x6A */ s16 light[6];
    /* 0x78 */ M737DELEGATE state;
    /* 0x84 */ M737MODELREC *frame;
} M737BOARD;

/* Scene/round state machine (type 0, 0x50 bytes; bss_2C). */
typedef struct M737Scene_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ M737RTIMER *timer;
    /* 0x14 */ M737BOARD *board;
    /* 0x18 */ u8 timeUp;
    /* 0x19 */ u8 over; /* game finished */
    /* 0x1C */ s32 rounds;
    /* 0x20 */ s32 kind; /* current target kind */
    /* 0x24 */ s32 points[2]; /* round wins per team */
    /* 0x2C */ u8 won[2]; /* per team: 1 = won the game */
    /* 0x30 */ s32 roundWin; /* team that won the last round, -1 none */
    /* 0x34 */ u8 shown; /* result display done */
    /* 0x38 */ M737BCAST bcast;
    /* 0x40 */ M737DELEGATE state;
    /* 0x4C */ s32 stateNo;
} M737SCENE;

extern M737SCENE *lbl_1_bss_2C;
extern void *lbl_1_data_200[];
#define M737_THREAD_OF(g) ((g) != 0 ? (void *)(g)->thread : 0)

#define M737_BIND7528(bc, tbl, key) \
    { \
        M737BOUND bd; \
        M737PTMF c; \
        M737PTMF a = *(M737PTMF *)&(tbl); \
        M737PTMF *pc; \
        M737BOUND *p1; \
        M737BOUND *p2; \
        M737BOUND *p3; \
        M737PtmfSet(&c, a); \
        pc = &c; \
        bd.mfn = c; \
        p1 = &bd; \
        bd.obj = thisP; \
        p2 = &bd; \
        p3 = &bd; \
        fn_1_7528((bc), p3, (key)); \
    }


#define M737_MOT_IDLE 0x730004
#define M737_MOT_WIN 0x730005
#define M737_MOT_LOSE 0x730006
#define M737_MOT_CHEER 0x730007

/* Team mascot beside the field (type 5, 0x60 bytes); a mirrored copy is drawn as its reflection. */
typedef struct M737Mascot_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ M737CHAR chr;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ u32 mot;
    /* 0x3C */ M737CHAR *mirror;
    /* 0x40 */ f32 time;
    /* 0x44 */ f32 frame;
    /* 0x48 */ u8 done;
    /* 0x4C */ M737DELEGATE state;
    /* 0x58 */ M737BCAST bcast;
} M737MASCOT;

extern void *lbl_1_data_2FC[];
extern M737DELEGATE lbl_1_data_230;
extern M737DELEGATE lbl_1_data_23C;
extern M737DELEGATE lbl_1_data_248;
extern M737DELEGATE lbl_1_data_254;
extern M737DELEGATE lbl_1_data_260;
extern M737DELEGATE lbl_1_data_26C;
extern M737DELEGATE lbl_1_data_278;
extern M737DELEGATE lbl_1_data_284;
extern M737DELEGATE lbl_1_data_290;
extern M737DELEGATE lbl_1_data_29C;
extern M737DELEGATE lbl_1_data_2A8;
extern M737DELEGATE lbl_1_data_2B4;
extern M737DELEGATE lbl_1_data_2C0;
extern M737DELEGATE lbl_1_data_2CC;
extern M737DELEGATE lbl_1_data_2D8;
extern M737DELEGATE lbl_1_data_2E4;
extern M737DELEGATE lbl_1_data_2F0;
extern u32 lbl_1_rodata_240[4];
extern Vec lbl_1_rodata_250;
extern Vec lbl_1_rodata_25C;
extern Vec lbl_1_rodata_268;

/* Camera object (type 8, 0x98 bytes): main camera 1 plus a mirrored camera 2 for the water reflection. */
typedef struct M737CamObj_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ M737MODELREC mdl;
    /* 0x14 */ M737CAMENT cam;
    /* 0x50 */ u8 pad50[0x10];
    /* 0x60 */ M737LOOK mirror;
    /* 0x84 */ M737BCAST bcast;
    /* 0x8C */ M737DELEGATE state;
} M737CAMOBJ;

extern void *lbl_1_data_36C[];
extern M737DELEGATE lbl_1_data_348;
extern M737DELEGATE lbl_1_data_354;
extern M737DELEGATE lbl_1_data_360;
extern Vec lbl_1_rodata_2C0;
extern Vec lbl_1_rodata_2CC;
extern Vec lbl_1_rodata_2D8;
extern Vec lbl_1_rodata_308;
extern Vec lbl_1_rodata_314;
extern Vec lbl_1_rodata_320;

#define M737_BIND85D8(bc, tbl, key)             \
    {                                           \
        M737PTMF a = *(M737PTMF *)&(tbl);       \
        M737PTMF b = a;                         \
        M737PTMF c = b;                         \
        M737BOUND bd;                           \
        M737BOUND *p1;                          \
        M737BOUND *p2;                          \
        M737BOUND *p3;                          \
        bd.mfn = c;                             \
        p1 = &bd;                               \
        bd.obj = thisP;                          \
        p2 = &bd;                               \
        p3 = &bd;                               \
        fn_1_85D8((bc), p3, (key));             \
    }

#define M737_PLY_STATE_NUM 9

typedef struct M737Vec4_s {
    Vec v[4];
} M737VEC4;

extern void *lbl_1_data_4C0[];
extern s8 lbl_1_bss_58;
extern M737DELEGATE lbl_1_data_454[M737_PLY_STATE_NUM];
extern M737DELEGATE lbl_1_data_394;
extern M737DELEGATE lbl_1_data_3A0;
extern M737DELEGATE lbl_1_data_3AC;
extern M737DELEGATE lbl_1_data_3B8;
extern M737DELEGATE lbl_1_data_3C4;
extern M737DELEGATE lbl_1_data_3D0;
extern M737DELEGATE lbl_1_data_3DC;
extern M737DELEGATE lbl_1_data_3E8;
extern M737DELEGATE lbl_1_data_3F4;
extern M737DELEGATE lbl_1_data_400;
extern M737DELEGATE lbl_1_data_40C;
extern M737DELEGATE lbl_1_data_418;
extern M737DELEGATE lbl_1_data_424;
extern M737DELEGATE lbl_1_data_430;
extern M737DELEGATE lbl_1_data_43C;
extern M737DELEGATE lbl_1_data_448;
extern M737VEC4 lbl_1_rodata_348;

#define M737_BINDC410(bc, tbl, key) \
    { \
        M737BOUND bd; \
        M737PTMF c; \
        M737PTMF a = *(M737PTMF *)&(tbl); \
        M737PTMF *pc; \
        M737BOUND *p1; \
        M737BOUND *p2; \
        M737BOUND *p3; \
        M737PtmfSet(&c, a); \
        pc = &c; \
        bd.mfn = c; \
        p1 = &bd; \
        bd.obj = thisP; \
        p2 = &bd; \
        (void)p1, (void)p1; /* MATCH HACK */ \
        p3 = &bd; \
        fn_1_C410((bc), p3, (key)); \
    }

/* Floor cell (type 3, 0x94 bytes, fn_1_11760). 18 of them, 6 kinds. */
typedef struct M737Panel_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ M737MODELREC mdl;
    /* 0x14 */ Vec home;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ f32 vel;
    /* 0x3C */ s32 idx;
    /* 0x40 */ s32 kind;
    /* 0x44 */ u8 stood; /* a player is standing on it */
    /* 0x45 */ u8 near; /* a player tried it */
    /* 0x48 */ f32 time; /* intro delay timer (seconds) */
    /* 0x4C */ f32 size; /* x/z scale while shrinking/growing */
    /* 0x50 */ u8 hidden;
    /* 0x51 */ u8 claimed;
    /* 0x54 */ s32 f54;
    /* 0x58 */ s32 step; /* claim animation step */
    /* 0x5C */ s32 slot; /* claiming player's slot */
    /* 0x60 */ s32 rank; /* team claims before this one: picks the score slot */
    /* 0x64 */ u8 settled; /* animation finished */
    /* 0x68 */ s32 phase; /* intro: 0 rising, 1 flying home */
    /* 0x6C */ f32 hopLen;
    /* 0x70 */ Vec hop; /* per-frame hop step */
    /* 0x7C */ M737SPARK *spark;
    /* 0x80 */ M737BCAST bcast;
    /* 0x88 */ M737DELEGATE state;
} M737PANEL;


extern M737VEC4 lbl_1_rodata_3A4;

#define M737_SCENE_STATE_NUM 12

typedef struct M737Int2_s {
    s32 v[2];
} M737INT2;

extern s8 lbl_1_bss_60;
extern f32 lbl_1_data_390;
extern s32 lbl_1_bss_48;
extern s32 lbl_1_bss_4C;
extern s32 lbl_1_bss_50;
extern f32 lbl_1_bss_54;
extern void *lbl_1_data_690[];
extern M737DELEGATE lbl_1_data_5F8[M737_SCENE_STATE_NUM];
extern M737DELEGATE lbl_1_data_538;
extern M737DELEGATE lbl_1_data_544;
extern M737DELEGATE lbl_1_data_550;
extern M737DELEGATE lbl_1_data_55C;
extern M737DELEGATE lbl_1_data_568;
extern M737DELEGATE lbl_1_data_574;
extern M737DELEGATE lbl_1_data_580;
extern M737DELEGATE lbl_1_data_58C;
extern M737DELEGATE lbl_1_data_598;
extern M737DELEGATE lbl_1_data_5A4;
extern M737DELEGATE lbl_1_data_5B0;
extern M737DELEGATE lbl_1_data_5BC;
extern M737DELEGATE lbl_1_data_5C8;
extern M737DELEGATE lbl_1_data_5D4;
extern M737DELEGATE lbl_1_data_5E0;
extern M737DELEGATE lbl_1_data_5EC;
extern s32 lbl_1_data_688[2];
extern M737INT2 lbl_1_rodata_3F4;

/* Bind a member-function table entry to this and register it via fn. */
#define M737_BINDF(fn, bc, tbl, key) \
    { \
        M737BOUND bd; \
        M737PTMF c; \
        M737PTMF a = *(M737PTMF *)&(tbl); \
        M737PTMF *pc; \
        M737BOUND *p1; \
        M737BOUND *p2; \
        M737BOUND *p3; \
        M737PtmfSet(&c, a); \
        pc = &c; \
        bd.mfn = c; \
        p1 = &bd; \
        bd.obj = thisP; \
        p2 = &bd; \
        p3 = &bd; \
        fn((bc), p3, (key)); \
    }

#define M737_BINDF_OLD(fn, bc, tbl, key)            \
    {                                           \
        M737PTMF a = *(M737PTMF *)&(tbl);       \
        M737PTMF b = a;                         \
        M737PTMF c = b;                         \
        M737BOUND bd;                           \
        M737BOUND *p1;                          \
        M737BOUND *p2;                          \
        M737BOUND *p3;                          \
        bd.mfn = c;                             \
        p1 = &bd;                               \
        bd.obj = thisP;                          \
        p2 = &bd;                               \
        p3 = &bd;                               \
        fn((bc), p3, (key));                    \
    }

/* Free a vector's storage. */
#define M737_VEC_FREE(v)              \
    if ((v).data != 0) {              \
        void *d_ = (v).data;          \
                                      \
        fn_1_1812C(d_);               \
    }

/* main.c's view of mid.c's icon meter (0x50 bytes): the team score row of 3 marks. */
typedef struct M737Meter_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ u8 sbox[0x2C]; /* M737SCOREBOX */
    /* 0x3C */ u8 pad3C[0x14];
} M737METER;

/* Team score display (bss_1C): one owned meter per team. */
typedef struct M737Score_s {
    /* 0x0 */ M737OWNER team[2];
} M737SCORE;

typedef struct M737Pos2_s {
    s32 x;
    s32 y;
} M737POS2;

typedef struct M737Pos2x2_s {
    M737POS2 v[2];
} M737POS2X2;

extern M737POS2X2 lbl_1_rodata_400;
extern M737DELEGATE lbl_1_data_7BC;

M737METER *fn_1_2AF7C(M737METER *thisP, s32 num, u8 *chrs, s32 chrNum, s32 *ids);
void fn_1_2B610(M737METER *thisP, f32 x, f32 y);
void fn_1_2AC98(void *sbox, s32 color);
s32 fn_1_2B284(M737METER *thisP, s32 filled);
void fn_1_2B7D0(void);
M737TIMER *fn_1_2EBE4(M737TIMER *t, s32 kind);
M737TIMER *fn_1_2EC7C(M737TIMER *t, s16 del);
void fn_1_2ECD0(M737TIMER *t, s32 maxTime, s32 endTime, s32 recordTime);
void fn_1_2EE78(M737TIMER *t, s32 offType);
void fn_1_2EEFC(M737TIMER *t);
void fn_1_2EF2C(M737TIMER *t);
u8 fn_1_2EFC4(M737TIMER *t);

extern void *lbl_1_data_704[];
extern M737DELEGATE lbl_1_data_6B0;
extern M737DELEGATE lbl_1_data_6BC;
extern M737DELEGATE lbl_1_data_6C8;
extern M737DELEGATE lbl_1_data_6D4;
extern M737DELEGATE lbl_1_data_6E0;
extern M737DELEGATE lbl_1_data_6EC;
extern M737DELEGATE lbl_1_data_6F8;
extern Vec lbl_1_rodata_41C;
extern Vec lbl_1_rodata_428;
extern Vec lbl_1_rodata_434;
extern Vec lbl_1_rodata_440;
extern GXColor lbl_1_rodata_44C;
extern Vec lbl_1_rodata_450;
extern Vec lbl_1_rodata_45C;

typedef struct M737IndMtx_s {
    f32 m[2][3];
} M737INDMTX;

extern M737INDMTX lbl_1_rodata_46C;

/* Start a board animation (shared by the ctor-less paths). */
static inline void M737Board_Reset(M737BOARD *thisP)
{
    thisP->time = 0;
    thisP->kind = -1;
    thisP->ready = 0;
    thisP->texNo = 1;
    thisP->scrollY = 0.0f;
    thisP->warp = 0.0f;
    thisP->zoom = 0.0f;
}

extern void *lbl_1_data_7EC[];
extern M737DELEGATE lbl_1_data_750;
extern M737DELEGATE lbl_1_data_75C;
extern M737DELEGATE lbl_1_data_768;
extern M737DELEGATE lbl_1_data_774;
extern M737DELEGATE lbl_1_data_780;
extern M737DELEGATE lbl_1_data_78C;
extern M737DELEGATE lbl_1_data_798;
extern M737DELEGATE lbl_1_data_7A4;
extern M737DELEGATE lbl_1_data_7B0;
extern M737DELEGATE lbl_1_data_7C8;
extern M737DELEGATE lbl_1_data_7D4;
extern M737DELEGATE lbl_1_data_7E0;
extern Vec lbl_1_rodata_524[4]; /* score slots: team 0 at 0..1, team 1 at 2..3 */
extern s8 lbl_1_bss_69;
extern u8 lbl_1_bss_68; /* landing sound played */
extern s8 lbl_1_bss_6B;
extern u8 lbl_1_bss_6A; /* rise sound played */

extern Vec lbl_1_rodata_634;

extern u8 lbl_1_data_A1A;
extern u8 lbl_1_data_A1B;

/* PROTOS */
void fn_1_0(CTRLBASE *thisP);
PADCTRL *fn_1_80(PADCTRL *thisP, CTRLOWNER *owner);
void fn_1_11C(PADCTRL *thisP, PADIN *out);
COMCTRL *fn_1_380(COMCTRL *thisP, CTRLOWNER *owner, s32 dif);
COMCTRL *fn_1_66C(COMCTRL *thisP, s16 del);
void fn_1_6F0(register COMCTRL *thisP, PADIN *in);
void fn_1_78C(void);
void fn_1_790(COMCTRL *thisP);
void fn_1_86C(COMCTRL *thisP, PADIN *in);
void fn_1_B04(COMCTRL *thisP);
void fn_1_BA4(COMCTRL *thisP, PADIN *in);
void fn_1_C70(COMCTRL *thisP);
void fn_1_C98(COMCTRL *thisP);
void fn_1_D50(COMCTRL *thisP);
u8 fn_1_13C0(COMCTRL *thisP, s32 cell);
void fn_1_140C(COMCTRL *thisP);
void fn_1_14A0(COMCTRL *thisP);
void fn_1_14E4(COMCTRL *thisP);
PADCTRL *fn_1_1528(PADCTRL *thisP, s16 del);
void *fn_1_15A0(void **obj, s16 del);
void fn_1_1604(void);
void fn_1_1608(M737BCAST *b, M737BOUND *bound, s32 key);
void *fn_1_16B8(void **thisP, s16 del);
M737CTL *fn_1_1710(M737CTL *ctl, s16 del);
void fn_1_177C(register M737FUNCTOR *fp, register void *ap);
M737SHADOW *fn_1_17C8(M737SHADOW *thisP);
M737INTVEC *fn_1_1930(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_19C4(M737INTVEC *thisP, s16 del);
M737SHADOW *fn_1_1A50(M737SHADOW *thisP, s16 del);
void fn_1_1BC4(void);
void fn_1_1BC8(M737SHADOW *thisP, Mtx mtx);
M737DUST *fn_1_1CDC(M737DUST *thisP, ANIMDATA *anim, Vec *pos);
M737DUST *fn_1_1F2C(M737DUST *thisP, s16 del);
void fn_1_1F9C(M737DUST *thisP);
void fn_1_2014(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
void fn_1_2154(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
M737SPARK *fn_1_2198(M737SPARK *thisP, Vec *pos);
M737SPARK *fn_1_2358(M737SPARK *thisP, s16 del);
void fn_1_23B8(M737SPARK *thisP, HU3D_PARTICLE_DATA *d);
void fn_1_24D8(M737SPARK *thisP, Mtx mtx);
void fn_1_2704(M737SPARK *thisP, Vec *pos);
void fn_1_276C(M737SPARK *thisP, Vec *rot);
void fn_1_2788(M737SPARK *thisP, Vec *pos);
void fn_1_291C(M737SPARK *thisP);
s32 fn_1_2928(HU3D_PARTICLE_DATA *d);
M737DUST *fn_1_2A50(M737DUST *thisP, ANIMDATA *anim, Vec *pos);
M737DUST *fn_1_2C74(M737DUST *thisP, s16 del);
void fn_1_2CE4(void);
void fn_1_2CE8(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
void fn_1_2D38(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
s32 fn_1_3184(HU3D_PARTICLE_DATA *d);
M737DUST *fn_1_3414(M737DUST *thisP, ANIMDATA *anim, Vec *pos);
M737DUST *fn_1_37AC(M737DUST *thisP, s16 del);
void fn_1_381C(M737DUST *thisP);
void fn_1_38AC(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
void fn_1_38FC(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
M737INTVEC *fn_1_3AC8(M737INTVEC *thisP, s16 del);
void fn_1_3B4C(M737VEC *v, u32 n, u8 *valp);
void fn_1_3C44(void);
M737MARK *fn_1_3C9C(M737MARK *thisP, s16 del);
M737WORLD *fn_1_3D1C(M737WORLD *w, s16 del);
ANIMDATA *fn_1_3D78(s32 dataNum);
M737RES *fn_1_3DC4(M737RES *thisP);
M737RES *fn_1_4028(M737RES *thisP, s16 del);
void fn_1_4224(M737RES *thisP);
void fn_1_4268(M737RES *thisP);
void fn_1_42AC(M737RES *thisP);
void fn_1_4530(M737RES *thisP);
void fn_1_45A0(void *obj);
void fn_1_45C8(M737RES *thisP);
M737INTVEC *fn_1_4DD0(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_4E64(M737INTVEC *thisP, s16 del);
void fn_1_4EF0(M737RES *thisP);
void fn_1_4FD0(M737RES *thisP);
void fn_1_4FD4(M737RES *thisP);
void fn_1_504C(M737RES *thisP, M737EVMSG *msg);
void fn_1_50C4(M737RES *thisP, M737EVMSG *msg);
void fn_1_50C8(M737RES *thisP, M737EVMSG *msg);
void *fn_1_51A0(void **p, s16 del);
M737INTVEC *fn_1_51F8(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_528C(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_5318(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_53AC(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_5438(M737INTVEC *thisP, s16 del);
void fn_1_54BC(M737INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
void *fn_1_5874(void *obj, s16 del);
void fn_1_58D0(M737VEC *v);
M737GAMEOBJ *fn_1_596C(M737GAMEOBJ *thisP);
M737GAMEOBJ *fn_1_5A74(M737GAMEOBJ *thisP, s16 del);
void fn_1_5B40(M737GAMEOBJ *thisP);
void fn_1_5BF0(M737GAMEOBJ *thisP);
void fn_1_5C2C(M737GAMEOBJ *thisP);
M737INTVEC *fn_1_6030(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_60C4(M737INTVEC *thisP, s16 del);
u8 fn_1_6150(M737GAMEOBJ *thisP);
void fn_1_618C(void);
u8 fn_1_6190(M737GAMEOBJ *thisP);
u8 **fn_1_61E0(u8 **thisP, s16 del);
f64 fn_1_626C(f64 sec);
s32 fn_1_6280(s32 sec);
void fn_1_6288(void);
M737MASCOT *fn_1_62CC(M737MASCOT *thisP, s32 idx, s32 dataNum, Vec *pos, Vec *rot);
void fn_1_67A8(M737MASCOT *thisP, u32 key, u8 loop);
M737MASCOT *fn_1_68B4(M737MASCOT *thisP, s16 del);
void fn_1_693C(register M737MASCOT *thisP);
void fn_1_6984(M737MASCOT *thisP);
void fn_1_6990(M737MASCOT *thisP);
void fn_1_6A9C(M737MASCOT *thisP);
void fn_1_6BA8(M737MASCOT *thisP, s32 win, u8 noState);
void fn_1_70A0(M737MASCOT *thisP);
void fn_1_71B0(M737MASCOT *thisP);
void fn_1_728C(M737MASCOT *thisP);
void fn_1_7368(M737MASCOT *thisP);
void fn_1_7444(M737MASCOT *thisP);
void fn_1_7528(M737BCAST *b, M737BOUND *bound, s32 key);
M737CTL *fn_1_75D8(M737CTL *ctl, s16 del);
void fn_1_7644(register M737FUNCTOR *fp, register void *ap);
M737FIELD *fn_1_7690(M737FIELD *thisP);
M737FIELD *fn_1_77F4(M737FIELD *thisP, s16 del);
void fn_1_7874(void);
void fn_1_7878(M737FIELD *thisP, s32 cur);
s32 fn_1_7880(M737FIELD *thisP);
void fn_1_7888(M737FIELD *thisP, s32 team);
void fn_1_78A0(M737FIELD *thisP);
s32 fn_1_78D8(M737FIELD *thisP, s32 team);
void fn_1_78E8(M737FIELD *thisP, s32 pno, M737PLY *player);
M737PLY *fn_1_78F8(M737FIELD *thisP, s32 pno);
void fn_1_7908(M737FIELD *thisP, s32 pno, s32 flag);
u8 fn_1_7918(M737FIELD *thisP, s32 pno);
void fn_1_7924(M737FIELD *thisP, s32 pno, s32 team);
s32 fn_1_7934(M737FIELD *thisP, s32 pno);
void fn_1_7944(M737FIELD *thisP, s32 pno, s32 slot);
s32 fn_1_7954(M737FIELD *thisP, s32 pno);
void fn_1_7964(M737FIELD *thisP, s32 pno, s32 cell);
s32 fn_1_7974(M737FIELD *thisP, s32 pno);
void fn_1_7984(M737FIELD *thisP, s32 pno, s32 cell);
s32 fn_1_7994(M737FIELD *thisP, s32 pno);
void fn_1_79A4(M737FIELD *thisP);
void fn_1_79DC(M737FIELD *thisP, s32 cell, Vec *pos);
void fn_1_7A18(Vec *out, M737FIELD *thisP, s32 cell);
void fn_1_7A40(M737FIELD *thisP, s32 cell, s32 owner);
s32 fn_1_7A50(M737FIELD *thisP, s32 cell);
void fn_1_7A60(M737FIELD *thisP, s32 cell, u8 open);
u8 fn_1_7A6C(M737FIELD *thisP, s32 cell);
void fn_1_7A78(M737FIELD *thisP, s32 pno, M737CELLS *out, u8 reverse);
u8 fn_1_7BD0(M737FIELD *thisP, s32 cell);
M737WHEEL *fn_1_7C30(M737WHEEL *w, s16 del);
void fn_1_7CE4(void);
M737CAMOBJ *fn_1_7D64(M737CAMOBJ *thisP);
M737MODELREC *fn_1_8170(M737MODELREC *r, s16 del);
void fn_1_81D0(register M737CAMOBJ *thisP);
void fn_1_8224(void);
void fn_1_8228(M737CAMOBJ *thisP);
void fn_1_825C(M737CAMOBJ *thisP);
void fn_1_846C(M737CAMOBJ *thisP, f32 t);
M737CAMOBJ *fn_1_8544(M737CAMOBJ *thisP, s16 del);
void fn_1_85D8(M737BCAST *b, M737BOUND *bound, s32 key);
M737CTL *fn_1_8688(M737CTL *ctl, s16 del);
void fn_1_86F4(register M737FUNCTOR *fp, register void *ap);
CTRLBASE *fn_1_8740(M737PLY *owner, s32 idx);
M737PLY *fn_1_8808(M737PLY *thisP, s32 pno, s32 *order);
M737PLY *fn_1_9088(M737PLY *thisP, s16 del);
int fn_1_9184(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
void fn_1_91FC(M737PLY *thisP);
void fn_1_920C(M737PLY *thisP, s32 st);
void fn_1_93CC(register M737PLY *thisP);
u8 fn_1_9440(M737PLY *thisP, Vec *cell);
void fn_1_9524(M737PLY *thisP, M737PLY *other);
u8 fn_1_96B0(M737PLY *thisP);
u8 fn_1_994C(M737PLY *thisP);
void fn_1_99B4(M737PLY *thisP);
void fn_1_99C0(M737PLY *thisP);
void fn_1_99C4(M737PLY *thisP);
void fn_1_9BD4(M737PLY *thisP);
void fn_1_9BE0(M737PLY *thisP);
void fn_1_9E08(M737PLY *thisP);
void fn_1_A054(M737PLY *thisP);
void fn_1_A218(M737PLY *thisP);
void fn_1_A3F0(M737PLY *thisP, s32 win);
void fn_1_A814(M737PLY *thisP);
void fn_1_AA20(M737PLY *thisP);
void fn_1_AB00(M737PLY *thisP);
void fn_1_AB04(M737PLY *thisP);
void fn_1_AB40(M737PLY *thisP);
void fn_1_AB74(M737PLY *thisP);
void fn_1_AC08(M737PLY *thisP, u32 dataNum);
void fn_1_AC7C(M737PLY *thisP, u32 idx, u8 loop, f32 shift);
void fn_1_AD3C(M737PLY *thisP);
void fn_1_AF30(M737PLY *thisP);
void fn_1_B0EC(M737PLY *thisP);
void fn_1_B350(M737PLY *thisP);
void fn_1_B54C(M737PLY *thisP);
void fn_1_B5E4(M737PLY *thisP);
void fn_1_B7D0(M737PLY *thisP);
void fn_1_BB98(M737PLY *thisP, M737EVMSG *msg);
void fn_1_BC28(M737PLY *thisP, u8 won);
M737INTVEC *fn_1_BD5C(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_BDF0(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_BE7C(M737INTVEC *thisP, s16 del);
u16 *fn_1_BF00(M737S16VEC *thisP, u32 idx);
void fn_1_BF78(M737S16VEC *v, u16 *pos, u32 n, u16 *volatile val);
M737CTL *fn_1_C328(M737CTL *ctl, s16 del);
M737CTRLHOLDER *fn_1_C394(M737CTRLHOLDER *thisP, s16 del);
void fn_1_C410(M737BCAST *b, M737BOUND *bound, s32 key);
void fn_1_C4C0(register M737FUNCTOR *fp, register void *ap);
void fn_1_C50C(void);
M737SCENE *fn_1_C5C8(M737SCENE *thisP);
M737SCENE *fn_1_C924(M737SCENE *thisP, s16 del);
void fn_1_C9BC(M737SCENE *thisP, s32 st);
void fn_1_CBF4(register M737SCENE *thisP);
void fn_1_CC3C(M737SCENE *thisP);
void fn_1_CC40(M737SCENE *thisP);
void fn_1_CF40(M737SCENE *thisP);
u8 fn_1_D20C(M737SCENE *thisP);
void fn_1_D328(M737SCENE *thisP);
void fn_1_D6B0(M737SCENE *thisP);
void fn_1_DAB0(M737SCENE *thisP);
void fn_1_E2A8(M737SCENE *thisP);
void fn_1_E508(M737SCENE *thisP);
void fn_1_E81C(M737SCENE *thisP);
void fn_1_E8EC(M737SCENE *thisP);
void fn_1_EBE4(M737SCENE *thisP);
void fn_1_EE90(M737SCENE *thisP);
void fn_1_EE94(M737SCENE *thisP);
void fn_1_F204(M737SCENE *thisP);
void fn_1_F438(M737SCENE *thisP);
void fn_1_F6D8(M737SCENE *thisP);
void fn_1_F938(M737SCENE *thisP);
M737VIEW *fn_1_FA20(M737VIEW *thisP, s16 del);
void fn_1_FA7C(M737BCAST *b, M737BOUND *bound, s32 key);
M737CTL *fn_1_FB2C(M737CTL *ctl, s16 del);
void fn_1_FB98(register M737FUNCTOR *fp, register void *ap);
void fn_1_FBE4(void *obj);
M737SCORE *fn_1_FC0C(M737SCORE *thisP);
M737SCORE *fn_1_FE00(M737SCORE *thisP, s16 del);
void fn_1_FE7C(M737SCORE *thisP);
void fn_1_FE9C(M737SCORE *thisP, s32 team, s32 n);
M737RTIMER *fn_1_FEEC(M737RTIMER *thisP);
M737RTIMER *fn_1_FF74(M737RTIMER *thisP, s16 del);
void fn_1_FFE8(M737RTIMER *thisP);
void fn_1_10048(M737RTIMER *thisP);
void fn_1_10070(M737RTIMER *thisP);
u8 fn_1_10098(M737RTIMER *thisP);
M737BOARD *fn_1_100C0(M737BOARD *thisP);
M737BOARD *fn_1_10634(M737BOARD *thisP, s16 del);
void fn_1_10754(HU3D_DRAW_OBJ *obj, HSF_MATERIAL *mat);
void fn_1_10794(M737BOARD *thisP, HU3D_DRAW_OBJ *obj, HSF_MATERIAL *mat);
void fn_1_10BDC(register M737BOARD *thisP);
void fn_1_10C24(M737BOARD *thisP);
void fn_1_10C28(M737BOARD *thisP);
void fn_1_10D88(M737BOARD *thisP);
void fn_1_11038(M737BOARD *thisP);
void fn_1_11124(M737BOARD *thisP);
void fn_1_112F4(M737BOARD *thisP);
void fn_1_1134C(M737BOARD *thisP);
void fn_1_113A8(M737BOARD *thisP);
void fn_1_11558(M737BOARD *thisP);
M737OWNER *fn_1_115E4(M737OWNER *thisP, s16 del);
void fn_1_11660(M737OWNER *thisP);
void fn_1_1168C(M737OWNER *thisP, M737VOBJ2 *obj);
M737VIEW *fn_1_11694(M737VIEW *thisP, s16 del);
void *fn_1_116F0(void *thisP, s16 del);
f32 fn_1_1174C(f32 sec);
M737PANEL *fn_1_11760(M737PANEL *thisP, M737MODELREC *src, s32 idx, s32 kind, Vec *home);
M737PANEL *fn_1_11C7C(M737PANEL *thisP, s16 del);
void fn_1_11D1C(register M737PANEL *thisP);
void fn_1_11D6C(M737PANEL *thisP);
void fn_1_11D70(M737PANEL *thisP);
void fn_1_12074(M737PANEL *thisP);
void fn_1_121B8(M737PANEL *thisP, u8 on, s32 team);
void fn_1_121C0(M737PANEL *thisP, u8 on, s32 team);
void fn_1_121C8(M737PANEL *thisP);
void fn_1_121CC(M737PANEL *thisP);
void fn_1_12248(M737PANEL *thisP);
u8 fn_1_12600(M737PANEL *thisP);
u8 fn_1_126DC(M737PANEL *thisP);
void fn_1_127AC(M737PANEL *thisP);
void fn_1_127BC(M737PANEL *thisP, s32 slot);
void fn_1_128A8(M737PANEL *thisP);
void fn_1_1295C(M737PANEL *thisP);
void fn_1_1298C(M737PANEL *thisP);
void fn_1_12A50(M737PANEL *thisP);
void fn_1_12AC0(M737PANEL *thisP);
void fn_1_12B14(M737BCAST *b, M737BOUND *bound, s32 key);
M737CTL *fn_1_12BC4(M737CTL *ctl, s16 del);
void fn_1_12C30(register M737FUNCTOR *fp, register void *ap);
void fn_1_12C7C(s32 *arr, s32 n);
void fn_1_12D30(s32 *out);
void fn_1_12E0C(s32 *out);
void fn_1_12EE8(s32 *out);
void fn_1_12FC4(s32 *out);
void fn_1_13080(s32 *first, s32 *last);
void fn_1_132E4(s32 *a, s32 *b, s32 *c);
s32 *fn_1_133D4(s32 *first, s32 *last, M737CMP *cmp);
s32 *fn_1_13700(s32 *first, s32 *last, M737CMP *cmp);
void fn_1_13AE8(s32 *first, s32 *last);
HU3D_CAMERA *fn_1_13B88(u16 mask);
M737SNDVIEW *fn_1_13BEC(u16 mask);
f32 fn_1_13C50(Vec *pos, Vec *out, HU3D_CAMERA *cam, M737SNDVIEW *view);
s16 fn_1_13DA4(f32 dist);
s16 fn_1_13E98(f32 *x, s32 *range);
s32 fn_1_13F88(s32 id);
void fn_1_13FB0(s32 id);
void fn_1_13FD8(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_14004(void);
void fn_1_14008(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_14068(s32 layout);
s16 fn_1_14490(u16 mask, Vec *pos);
s16 fn_1_14614(u16 mask, Vec *pos);
void fn_1_148AC(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_14C8C(u16 mask, s32 id, Vec *pos);
void fn_1_14F4C(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_15214(u16 mask, s32 id, Vec *pos);
void fn_1_1560C(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_15A0C(u16 mask, s32 id, Vec *pos);
void fn_1_15CDC(u16 mask, s32 id, Vec *pos);
s32 fn_1_15F9C(u16 mask, s32 id, Vec *pos);
void fn_1_1613C(u16 mask, s32 charNo, Vec *pos);
void fn_1_162D4(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_16720(s32 id, s16 pitch);
void fn_1_16758(void);
SPRCACHE *fn_1_167D8(SPRCACHE *m, s16 del);
void fn_1_1685C(void);
ANIMDATA *fn_1_168F8(s32 id);
void fn_1_169B8(void);
void fn_1_16A38(void);
void fn_1_16AD4(s32 *ids, s32 count);
ANIMDATA *fn_1_16BC4(s32 id);
void fn_1_16CA0(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_16DE8(SPRCACHE *m, s16 del);
REGPAIR *fn_1_16E64(REGMAP *m, s32 *key);
void fn_1_16F8C(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_17098(SPRCACHE *m, SPRNODE *n);
void *fn_1_174F8(void *p);
void *fn_1_17500(void *p);
void fn_1_17504(SPRCACHE *m, u8 *cmp, u8 *cmp2);
REGNODE *fn_1_17544(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
void fn_1_176AC(SPRNODE *x, SPRNODE *root);
void fn_1_17AEC(SPRNODE *x, SPRNODE **root);
void fn_1_17BB4(SPRNODE *x, SPRNODE **root);
M737VIEW *fn_1_17C7C(M737VIEW *thisP, s16 del);
void fn_1_17CD8(void *p);
void fn_1_17CDC(void *p);
void fn_1_17CE0(void *alloc, void *p, s32 n);
void fn_1_17D08(void *alloc, void *p);
void *fn_1_17D0C(s32 size);
void fn_1_17D90(void);
void fn_1_17E5C(void *object, void *dtor, void **regmem);
void fn_1_17E84(void);
M737DELEGATE *fn_1_18008(s32 adj, M737DELEGATE *src, M737DELEGATE *dst);
void *fn_1_1802C(u32 size);
void *fn_1_180AC(u32 size);
void fn_1_1812C(void *ptr);
void fn_1_18190(void *ptr);
void *fn_1_181F4(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_18288(void *volatile mem, s32 size);
void fn_1_182D8(OPHEAP *h, void *p);
void fn_1_183BC(OPHEAP *h, HEAPBLK *blk);
void fn_1_18400(OPHEAP *h, void *base0, s32 size);
void *fn_1_18478(OPHEAP *h, u32 n);
HEAPBLK *fn_1_184E0(OPHEAP *h, s32 size);
ANGLEOBJ *fn_1_18538(ANGLEOBJ *o, u16 id, f32 v);
void *fn_1_185CC(void *thisP, s16 del);
void fn_1_18618(ANGLEOBJ *thisP, f32 a);
void fn_1_18680(ANGLEOBJ *thisP, u32 btn);
void fn_1_18690(ANGLEOBJ *thisP, u32 btn);
void fn_1_186A0(ANGLEOBJ *thisP);
void fn_1_186B0(ANGLEOBJ *thisP);
void fn_1_186C0(ANGLEOBJ *thisP);
void fn_1_186D0(ANGLEOBJ *thisP, Vec *dir, f32 power);
void fn_1_18900(ANGLEOBJ *thisP, MGPLAYER *player);
void fn_1_18A9C(ANGLEOBJ *o);
void fn_1_18AE8(M737WRAP *w, f32 t);
f32 fn_1_18B24(M737WRAP *w, f32 d);
void fn_1_18B60(M737WRAP *w, f32 target, f64 rate);
f32 fn_1_18BD4(M737WRAP *w, f32 t);
f32 fn_1_18C70(M737WRAP *w);
M737WRAP *fn_1_18C78(M737WRAP *r, f32 a, f32 b, f32 v);
f32 fn_1_18DDC(M737WRAP *w, f32 a, f32 b);
void fn_1_18FF4(M737LOOK *look, f32 pitch, f32 yaw);
void fn_1_190B8(M737LOOK *look, f32 pitch);
void fn_1_19310(M737LOOK *look, f32 roll);
void fn_1_1937C(M737LOOK *look);
void fn_1_193D8(M737LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_19480(M737LOOK *look, Mtx m);
void fn_1_194D4(M737LOOK *look, Vec *v);
void fn_1_1953C(M737LOOK *look, Vec *d);
void fn_1_19590(void *p);
void fn_1_19624(M737LOOK *look, Vec *pos);
void fn_1_19690(M737LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_19748(M737CAMENT *e, u16 bit);
void fn_1_19788(M737CAMENT *e, u16 bit);
void fn_1_197C8(M737LOOK *look);
f32 fn_1_19800(M737LOOK *look, void *b, M737VEC *list);
M737SOLVE *fn_1_198CC(M737SOLVE *s, s16 del);
M737INTVEC *fn_1_19998(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_19A2C(M737INTVEC *thisP, s16 del);
f32 fn_1_19AB8(M737LOOK *look, void *b, void *target);
M737INTVEC *fn_1_19BF4(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_19C88(M737INTVEC *thisP, s16 del);
void fn_1_19D14(M737SOLVE *s, M737LOOK *look, void *b, M737VEC *arr);
s32 fn_1_19DA4(M737SOLVE *s, M737LOOK *look, M737VEC *arr);
void fn_1_19F6C(M737SOLVE *s, M737VPORT *vp);
void fn_1_1A10C(M737SOLVE *s);
void fn_1_1A3E4(M737SOLVE *s);
void fn_1_1A4B8(M737SOLVE *s, void *b);
void fn_1_1A7C8(M737SOLVE *s, M737LOOK *look);
void fn_1_1A890(f32 *p);
void fn_1_1A924(M737VPORT *v, u16 bit);
void fn_1_1A99C(M737VPORT *v, u16 bit);
void *fn_1_1A9F4(M737VEC *v, s16 del);
void *fn_1_1AA54(M737VEC *v, s16 del);
void fn_1_1AAAC(M737VEC *v, u32 n, s32 *valp);
void fn_1_1ABA4(M737VEC *v, u32 n);
void fn_1_1ACD8(M737VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_1B2CC(M737VEC *v, u32 n);
void fn_1_1B4F0(M737INTVEC *v);
M737VEC *fn_1_1B54C(M737VEC *v, s16 del);
M737CAMMOTION *fn_1_1B5F0(M737CAMMOTION *thisP, s32 dataNum, u16 bit);
M737CAMMOTION *fn_1_1B688(M737CAMMOTION *thisP, s16 del);
void fn_1_1B718(M737CAMMOTION *thisP, u16 bit);
void fn_1_1B7A4(M737CAMMOTION *thisP, u16 bit);
void fn_1_1B800(M737CAMMOTION *thisP);
s32 fn_1_1B854(M737CAMMOTION *thisP);
f32 fn_1_1B888(M737CAMMOTION *thisP);
void fn_1_1B900(M737CAMMOTION *thisP);
M737MODELREC *fn_1_1B970(M737MODELREC *thisP, s16 del);
M737EVHUB *fn_1_1B9C8(M737EVHUB *p);
void *fn_1_1BA80(void *p, s16 del);
void *fn_1_1BAE8(void *p, s16 del);
void *fn_1_1BB48(void *p, s16 del);
void *fn_1_1BBA0(void **p, s16 del);
u8 *fn_1_1BC24(u8 *p, s16 del);
void fn_1_1BCF0(EVMAP *m, s32 key, FUNCTOR *f);
EVPAIR *fn_1_1BE9C(EVPAIR *p, s16 del);
EVPAIR *fn_1_1BF30(EVPAIR *p, s16 del);
void fn_1_1BFC4(EVMAP *m, M737FUNCTOR *f);
void *fn_1_1C054(void *self);
void *fn_1_1C128(void *self, s16 del);
void fn_1_1C22C(void);
void fn_1_1C2FC(M737EVHUB *hub, M737EVMSG *msg);
s32 fn_1_1C4C4(M737VOBJ *f, void *arg);
void fn_1_1C504(M737EVMSG *msg, f32 delay);
void fn_1_1C780(void *p);
void *fn_1_1C79C(void *p, s16 del);
void fn_1_1C888(void *f, s32 key);
void fn_1_1C8DC(s32 key, s32 b, s32 *c, f32 delay);
void fn_1_1CBA0(s32 key, s32 b, f32 delay);
EVMAP *fn_1_1CE58(EVMAP *m, s16 del);
FNSET *fn_1_1CED4(FNSET *s, s16 del);
u8 fn_1_1CF50(FNSET *s, M737FUNCTOR **key);
void fn_1_1CFEC(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1D0F8(void *itp);
void fn_1_1D1B0(EVMAP *m, EVNODE *n);
void *fn_1_1D978(void *p);
void *fn_1_1D980(void *p);
void *fn_1_1D984(void *p);
void *fn_1_1D98C(void *p);
EVINS *fn_1_1D990(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_1DAE4(void *pv, u8 *a, u8 *b);
void fn_1_1DB24(FNSET *s, FNNODE *n);
FNINS *fn_1_1DF84(FNINS *out, FNSET *s, M737FUNCTOR **key);
FNSET *fn_1_1E0C0(FNSET *dst, FNSET *src);
void fn_1_1E1C4(FNSET *s, u8 *a, u8 *b);
void fn_1_1E204(FNNODE **out, FNSET *s, M737FUNCTOR **key);
EVNODE *fn_1_1E2EC(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_1E42C(FNSET *s, FNNODE *parent, u8 left, u8 upd, M737FUNCTOR **key);
FNNODE *fn_1_1E578(FNSET *dst, FNNODE *src);
void fn_1_1EC68(u32 *p, u8 red);
void fn_1_1EC94(FNNODE *n, u8 red);
u8 fn_1_1ECC0(FNNODE *n);
void fn_1_1ECF0(u32 *p, u32 v);
void fn_1_1ED04(FNSET *s, FNNODE **it);
void fn_1_1EE40(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_1FC20(EVPAIR *out, s32 key, FNSET *set);
void *fn_1_1FC78(void *sv, s16 del);
void *fn_1_1FCFC(void *obj, s16 del);
f32 fn_1_1FD58(f32 x);
void fn_1_1FD70(void *p);
void fn_1_1FD74(void *p);
void *fn_1_1FD78(void *p);
void fn_1_1FD7C(void *p);
void fn_1_1FD80(void *p);
void fn_1_1FD84(void *alloc, void *p, s32 n);
void fn_1_1FDAC(void *alloc, void *p);
void fn_1_1FDB0(void *alloc, void *p, s32 n);
void fn_1_1FDD8(void *alloc, void *elem);
void fn_1_1FE04(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_1FE58(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1FEA4(FNSET *dst, FNSET *src);
void fn_1_1FEE0(void *alloc, s32 *dst, s32 *src);
void *fn_1_1FF14(void *alloc, u32 n, void *hint);
M737VEC *fn_1_1FF78(M737VEC *v, s16 del);
void fn_1_20004(M737VEC *vp);
void fn_1_20060(M737PQ *q, M737QENT *first, M737QENT *volatile last, u8 *a);
void fn_1_201E0(M737VEC *v, M737QENT *volatile pos, u32 n, M737QENT *val);
void fn_1_208E4(M737VEC *qv);
void fn_1_20968(M737VEC *q, M737QENT *ent);
void *fn_1_209FC(M737PQ *v, u8 *volatile cmp, M737PQ *src);
void fn_1_20AE0(M737QENT *first, M737QENT *last, u8 *cmp);
void fn_1_20C08(M737QENT *first, M737QENT *last, u8 *cmp);
void fn_1_20D2C(M737QENT *first, M737QENT *last, u8 *cmp);
void fn_1_20EB4(M737QENT *first, s32 len, s32 hole, M737QENT *val, u8 *cmp);
void *fn_1_20FA0(s32 size, void *p);
void fn_1_20FA8(char *msg);
M737BCAST *fn_1_20FE4(M737BCAST *b, s32 arg);
void *fn_1_21078(M737BCAST *thisP, s16 del);
void fn_1_211B8(M737BCAST *b, M737FUNCTOR *f, s32 key);
void fn_1_21220(M737BCAST *b, s32 *ev);
void *fn_1_212C8(void **pp, s16 del);
SPRCACHE *fn_1_21368(SPRCACHE *m, s16 del);
void fn_1_213EC(void *alloc, void *p, s32 n);
void fn_1_21414(void *alloc, void *p);
SPRCACHE *fn_1_21418(SPRCACHE *m, s16 del);
void fn_1_21494(BCNODE **out, BCMAP *m, s32 *key);
void fn_1_2152C(BCNODE **out, BCMAP *m, s32 *key);
void fn_1_215C4(SPRCACHE *m, SPRNODE *n);
void *fn_1_21A24(void *p);
void *fn_1_21A2C(void *p);
void fn_1_21A30(BCNODE **out, BCMAP *m, BCPAIR *pair);
void fn_1_21B04(SPRCACHE *m, u8 *cmp, u8 *cmp2);
REGNODE *fn_1_21B44(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
void fn_1_21CAC(void *p);
void fn_1_21CB0(void *p);
void *fn_1_21CB4(void *p, s32 key);
void *fn_1_21D38(void *obj, s16 del);
void *fn_1_21D90(void *p, s16 del);
void *fn_1_21DFC(void *p);
SPRCACHE *fn_1_21E88(SPRCACHE *m, s16 del);
void *fn_1_21F0C(void *p, s16 del);
void fn_1_22138(M737REG *reg, M737OBJ *obj);
void fn_1_22220(void *obj);
void fn_1_22254(M737REG *reg, M737EVMSG *msg);
void fn_1_223C0(void);
void fn_1_22570(s32 key, void (*fn)(void));
void fn_1_22678(s32 key, void (*fn)(void));
LNODE *fn_1_22780(s32 key);
s32 fn_1_2280C(s32 key);
void fn_1_22900(s32 key, M737VEC *vec);
SPRCACHE *fn_1_22A30(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_22AAC(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_22B30(SPRCACHE *m, s16 del);
void fn_1_22BAC(SPRNODE **out, SPRCACHE *m, s32 *key);
REGPAIR *fn_1_22CB8(REGMAP *m, s32 *key);
u8 fn_1_22DE0(REGMAP *m, s32 *key);
void fn_1_22F24(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_23030(SPRCACHE *m, SPRNODE *n);
void *fn_1_23490(void *p);
void *fn_1_23498(void *p);
REGINS *fn_1_2349C(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_235F0(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_23630(SPRCACHE *m, SPRNODE *n);
void *fn_1_23A90(void *p);
void *fn_1_23A98(void *p);
REGINS *fn_1_23A9C(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_23BF0(SPRCACHE *m, u8 *cmp, u8 *cmp2);
REGNODE *fn_1_23C30(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
REGNODE *fn_1_23D98(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
void fn_1_23F00(REGMAP *m, REGNODE **it);
void *fn_1_2403C(void *thisP, s16 del);
void fn_1_24098(LNODE *head, void (*f)(void *));
void *fn_1_24188(void *obj, s16 del);
void fn_1_241E0(void *p);
void fn_1_241E4(void *p);
void fn_1_241E8(void *p);
void fn_1_241EC(void *p);
void fn_1_241F0(void *alloc, void *p, s32 n);
void fn_1_24218(void *alloc, void *p);
void fn_1_2421C(void *alloc, void *p, s32 n);
void fn_1_24244(void *alloc, void *p);
void *fn_1_24248(M737HOOK *thisP);
void *fn_1_2429C(M737HOOK *thisP, s16 del);
void fn_1_24310(HU3D_MODEL *model, void *mtx);
void fn_1_24354(LNODE *n);
void *fn_1_24360(LNODE *n, s16 del);
void fn_1_243C4(LNODE *n);
void fn_1_243E8(LNODE *n, LNODE *pos);
void fn_1_24418(LNODE *n, LNODE *pos);
void fn_1_24448(LNODE *thisP, LNODE *other);
void fn_1_244D0(LNODE *thisP, LSNCMP cmp);
#pragma cplusplus on
struct M737Links_s {
    struct M737LsnNode_s *next;
};
struct M737LsnNode_s : M737Links_s { };
#pragma cplusplus reset
typedef struct M737Links_s M737LINKS;
M737LINKS *fn_1_24588(LSNCMP cmp, M737LINKS *head);
LSN *fn_1_24C30(LSN *a);
LSN *fn_1_24C84(LSNCMP cmp, LSN *a, LSN *b);
GAMESHELL *fn_1_24D30(GAMESHELL *thisP);
GAMESHELL *fn_1_24DB4(GAMESHELL *thisP, s16 del);
void fn_1_24EBC(GAMESHELL *shell, s32 objMax, s32 prio);
void fn_1_24F40(GAMESHELL *shell);
void fn_1_24FA8(void);
void fn_1_24FBC(OMOBJ *obj);
void fn_1_25060(GAMESHELL *shell);
void fn_1_250CC(OMOBJ *obj);
void fn_1_251C8(s32 slot);
s32 fn_1_2523C(s32 slot);
void fn_1_252B0(void);
void fn_1_25310(void);
u8 fn_1_25370(void);
void fn_1_253EC(void);
void fn_1_255CC(s32 record);
void fn_1_2564C(void);
void fn_1_25678(void);
void fn_1_256A4(void);
void fn_1_256C8(void);
void fn_1_256CC(void *thread);
void fn_1_2572C(void *thread);
void *fn_1_2578C(void *thisP, s16 del);
void fn_1_257E8(void);
void fn_1_25868(void);
void fn_1_2586C(M737MODELREC *thisP);
M737MODELREC *fn_1_258E8(M737MODELREC *thisP, void *data);
M737MODELREC *fn_1_25984(M737MODELREC *thisP, s32 dataNum);
void fn_1_259C8(M737MODELREC *thisP, s32 dataNum);
void *fn_1_25A68(M737MODELREC *thisP, void *fn);
s32 fn_1_25B04(s32 n);
M737MODELREC *fn_1_25B70(M737MODELREC *thisP, s32 charNo, s32 kind);
M737MODELREC *fn_1_25C84(M737MODELREC *thisP, M737MODELREC *volatile src);
M737MODELREC *fn_1_25D34(M737MODELREC *thisP, M737MODELREC *src);
s16 fn_1_25DE8(M737MODELREC *thisP, s16 id);
void fn_1_25E30(M737MODELREC *thisP, s32 attr);
void fn_1_25E68(M737MODELREC *thisP, s32 attr);
u32 fn_1_25EA0(M737MODELREC *thisP);
void fn_1_25ED4(M737MODELREC *thisP, f32 *src);
void fn_1_25F50(M737MODELREC *thisP, Vec *v);
Vec *fn_1_25F98(M737MODELREC *thisP, Vec *v);
void fn_1_25FE0(M737MODELREC *thisP, Vec *v);
Vec *fn_1_26028(M737MODELREC *thisP, Vec *v);
void fn_1_26070(M737MODELREC *thisP, f32 y);
f32 fn_1_260C0(M737MODELREC *thisP);
void fn_1_260FC(M737MODELREC *thisP, Vec *v);
void fn_1_26144(M737MODELREC *thisP, f32 s);
void fn_1_2618C(M737MODELREC *thisP, f32 lvl);
void fn_1_261C4(M737MODELREC *thisP, s16 layer);
void fn_1_261FC(M737MODELREC *thisP, u16 bit);
u8 fn_1_26234(M737MODELREC *thisP, u16 bit);
void fn_1_26280(M737MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color);
void fn_1_262E8(M737MODEL *m, u8 dynamicF);
void fn_1_2632C(M737MODELREC *thisP, Vec *v);
void fn_1_26370(M737MODELREC *thisP, void *p);
Mtx *fn_1_26390(M737MODELREC *thisP);
void fn_1_263B0(M737MODELREC *thisP, Mtx src);
void fn_1_26418(M737MODELREC *thisP, char *objName, Mtx mtx);
M737NODE *fn_1_2645C(M737MODELREC *thisP, const char *name);
void fn_1_264A8(M737MODELREC *thisP, M737VEC *out);
void fn_1_26554(M737MODELREC *thisP, M737VEC *out, char *name);
M737INTVEC *fn_1_265EC(M737INTVEC *thisP, s16 del);
M737INTVEC *fn_1_26680(M737INTVEC *thisP, s16 del);
void fn_1_2670C(M737MODELREC *thisP, M737VEC *out, M737VEC *names);
void fn_1_26888(M737MODELREC *thisP);
void fn_1_268B8(M737MODELREC *thisP, char *objName);
void fn_1_2691C(M737MODELREC *thisP, char *objName);
void fn_1_26980(M737MODELREC *thisP);
void fn_1_269B0(M737MODELREC *thisP);
void fn_1_269E0(M737MODELREC *thisP, char *objName);
void fn_1_26A18(M737MODELREC *thisP);
void fn_1_26A48(M737MODELREC *thisP, char *objName);
void fn_1_26AAC(M737MODELREC *thisP, char *objName);
void fn_1_26B0C(M737MODELREC *thisP, char *objName);
void fn_1_26B6C(M737MODELREC *thisP, char *objName);
void fn_1_26C00(M737MODELREC *thisP, char *objName);
Vec *fn_1_26C94(M737MODELREC *thisP, char *objName, Vec *out);
void fn_1_26CE4(M737MODELREC *thisP, f32 t);
void fn_1_26D1C(M737MODELREC *thisP, f32 t);
void fn_1_26D54(M737MODELREC *thisP, f32 t);
void fn_1_26D8C(M737MODELREC *thisP, f32 start, f32 end);
f32 fn_1_26E04(M737MODELREC *thisP);
f32 fn_1_26E88(M737MODELREC *thisP);
f32 fn_1_26EBC(M737MODELREC *thisP);
f32 fn_1_26EF0(M737MODELREC *thisP);
f32 fn_1_26F24(M737MODELREC *thisP);
f32 fn_1_26F58(M737MODELREC *thisP);
void fn_1_26F8C(M737MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_27094(M737MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_27134(M737MODELREC *thisP);
s32 fn_1_2719C(M737MODELREC *thisP);
u8 fn_1_272C4(M737MODELREC *thisP);
void fn_1_27308(M737MODELREC *thisP);
void fn_1_27338(M737MODELREC *thisP);
void fn_1_27368(M737MODELREC *thisP, char *objName, u32 attr);
void fn_1_273A8(M737MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_273E8(M737MODELREC *thisP);
void fn_1_27418(M737MODELREC *thisP, char *objName, s16 dst);
void fn_1_2746C(void);
void fn_1_27480(void);
void **fn_1_27494(M737VEC *v, void **it);
M737CHAR *fn_1_27524(M737CHAR *m, s32 key);
void *fn_1_27590(M737VEC *v, s16 del);
void *fn_1_275F0(M737VEC *v, s16 del);
M737CHAR *fn_1_27648(M737CHAR *m, M737CHAR *src);
void *fn_1_276B4(M737CHAR *m, s16 del);
void fn_1_27740(M737CHAR *c, u32 key);
void fn_1_277DC(M737CHAR *c, const u32 *keys, s32 n);
void fn_1_278A0(M737CHAR *c, u32 key, s32 attr);
void fn_1_27994(M737CHAR *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_27AA8(M737CHAR *c, u32 key);
void fn_1_27B20(M737CHAR *c, u32 key, u32 attr);
void fn_1_27BF0(M737CHAR *c, u32 key, u16 attr);
s32 fn_1_27C2C(M737CHAR *volatile c);
u32 fn_1_27C70(M737MOTENT *e, u32 key);
s16 fn_1_27C84(M737CHAR *c, u32 volatile key);
void fn_1_27E00(M737VEC *v, M737MOTENT *volatile pos, u32 n, M737MOTENT *val);
M737VEC *fn_1_28438(M737VEC *v, s16 del);
void fn_1_284C4(M737VEC *v);
void fn_1_28520(M737MT *r, u32 seed);
void fn_1_28594(M737MT *r, u32 *key, u32 len);
u32 fn_1_28758(M737MT *r);
u32 fn_1_288E4(M737MT *r);
f32 fn_1_28A7C(M737MT *r);
f32 fn_1_28C40(M737MT *r);
f32 fn_1_28E04(M737MT *r);
f64 fn_1_28FD8(M737MT *r);
f32 fn_1_29350(M737MT *r);
M737PARTICLE2 *fn_1_29520(M737PARTICLE2 *p, HU3D_PARTICLE_HOOK cb, ANIMDATA *anim, s32 maxCnt);
M737PARTICLE2 *fn_1_295BC(M737PARTICLE2 *thisP, s16 del);
void *fn_1_29634(M737PARTICLE2 *p);
HU3D_PARTICLE_DATA *fn_1_2966C(M737PARTICLE2 *p);
HU3D_PARTICLE_DATA *fn_1_296BC(M737PARTICLE2 *p);
void fn_1_29718(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_2977C(M737PARTICLE2 *p, f32 v);
void fn_1_297C0(M737PARTICLE2 *p, f32 v);
M737EMITTER2 *fn_1_29804(HU3D_PARTICLE *particle);
void fn_1_29820(u32 seed);
s32 fn_1_29850(void);
s32 fn_1_29878(s32 n);
f32 fn_1_298D4(void);
f32 fn_1_298FC(f32 scale);
f32 fn_1_29934(f32 a, f32 b);
void fn_1_29984(void);
static u32 VecAllocMax(void);
asm u8 fn_1_17F14(M737DELEGATE *a, M737DELEGATE *b);
void fn_1_3C84(void);
void fn_1_3C8C(void);
void fn_1_3C94(void);
void fn_1_62BC(void);
void fn_1_62C4(void);
asm s32 fn_1_17EE4(M737DELEGATE *m);
void fn_1_17F50(void);
void fn_1_17F84(void);
void __ptmf_scall(void);
void fn_1_17FE0(void);
void fn_1_1B960(void);
void fn_1_1B968(void);
void fn_1_2C6A8(void);
void *fn_1_2C87C(void *thread, s32 arg);

/* MANUAL */


#pragma dont_inline off
static u32 MotVec_MaxC(M737VEC *v)
{
    return 0x1FFFFFFF;
}

#pragma dont_inline off
static u32 MotVec_MaxB(M737VEC *v)
{
    return MotVec_MaxC(v);
}

#pragma dont_inline off
static u32 MotVec_Max(M737VEC *v)
{
    return MotVec_MaxB(v);
}

#pragma dont_inline off
static s32 MotVec_Cap(M737VEC *v)
{
    return v->unk0;
}

#pragma dont_inline off
static M737MOTENT *MotVec_End(M737VEC *v)
{
    M737MOTENT **pd = (M737MOTENT **)&v->data;
    return *pd + v->count;
}

#pragma dont_inline off
static void *M737_PlNew(void *p)
{
    return p;
}

#pragma dont_inline off
static M737MOTENT *M737_MotCtor(M737MOTENT *t, M737MOTENT *val)
{
    t->key = val->key;
    t->mot = val->mot;
    return t;
}

#pragma dont_inline off
static M737MOTENT *M737_MotCtor2(M737MOTENT *t, M737MOTENT *val)
{
    return M737_MotCtor(t, val);
}

#pragma dont_inline off
static M737MOTENT *M737_MotCons(void *p, M737MOTENT *val)
{
    M737MOTENT *q = M737_PlNew(p);
    if (q != 0) {
        q = M737_MotCtor2(q, val);
    }
    return q;
}

#pragma dont_inline off
static BCNODE **BcRoot(BCMAP *m)
{
    return &m->root;
}

#pragma dont_inline off
static u8 MapLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

#pragma dont_inline off
static u8 LEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

#pragma dont_inline off
static u8 SprLess(u8 *self, s32 *a, s32 *b)
{
    u8 *s2 = self;
    u8 *volatile s = s2;

    return *a < *b;
}

#pragma dont_inline off
static u8 SprCmp2(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;
    u8 *volatile t = s;

    return *a < *b;
}

#pragma dont_inline off
static REGNODE **RRoot(REGMAP *m)
{
    return &m->root;
}

#pragma dont_inline off
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

#pragma dont_inline off
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile sv = self;

    return *a < *b;
}

#pragma dont_inline off
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

#pragma dont_inline off
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

#pragma dont_inline off
static SPRNODE *SprGrand(SPRNODE *n)
{
    u32 *pp = &SprParentOf(n)->parent;

    return (SPRNODE *)(*pp & ~1);
}

#pragma dont_inline off
static s32 M737_VecSize(M737VEC *v)
{
    return v->count;
}

#pragma dont_inline off
static Vec *M737_VecAt(M737VEC *v, s32 i)
{
    Vec **pp = (Vec **)&v->data;
    return *pp + i;
}

#pragma dont_inline off
static f32 *M737_FAt(M737VEC *v, s32 i)
{
    f32 **pp = (f32 **)&v->data;
    return *pp + i;
}

#pragma dont_inline off
static f32 M737_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

#pragma dont_inline off
static f32 M737_Min2(f32 a, f32 b)
{
    return M737_Min1(a, b);
}

#pragma dont_inline off
static u32 VecMaxSize3(void)
{
    u32 r = VecAllocMax();

    return r;
}

/* HELPERS */
/* vector begin()/end(). */
#pragma dont_inline off
static void **M737Vec_Begin(M737VEC *v)
{
    void **pd = (void **)&v->data;

    return (void **)*pd;
}

static void **M737Vec_End(M737VEC *v)
{
    void **pd = (void **)&v->data;

    return (void **)*pd + v->count;
}

#pragma dont_inline off
static u32 VecAllocMax(void)
{
    return M737_VEC_MAX;
}

#pragma dont_inline off
static u32 VecMaxSize2(M737INTVEC *vec)
{
    return VecAllocMax();
}

#pragma dont_inline off
static u32 VecMaxSize(M737INTVEC *vec)
{
    return VecMaxSize2(vec);
}

#pragma dont_inline off
static u32 VecCapacity(M737INTVEC *vec)
{
    return vec->unk0;
}

#pragma dont_inline off
static s32 *VecEnd(M737INTVEC *vec)
{
    s32 **p = &vec->data;

    return *p + vec->count;
}

#pragma dont_inline off
static s32 *VecCopyBackward(s32 *first, s32 *last, s32 *result)
{
    while (last > first) {
        last--;
        result--;
        *result = *last;
    }
    return result;
}

#pragma dont_inline off
static void VecFill(s32 *dst, s32 n, s32 *val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}

#pragma dont_inline off
GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_30;
}

#pragma dont_inline off
f32 M737_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M737SNDVIEW *view)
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

#pragma dont_inline off
static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

#pragma dont_inline off
static f32 M737_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

#pragma dont_inline off
static f32 M737_Max2(f32 a, f32 b)
{
    return M737_Max1(a, b);
}

#pragma dont_inline off
static f32 M737_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

/* MATCH HACK */
#define M737_DESTROY(p) ((void)(p), (void)(p))

#pragma dont_inline off
static Vec *M737_VecDtor(Vec *x)
{
    return x;
}

#pragma dont_inline off
static M737MOTENT *M737_MotDtor(M737MOTENT *x)
{
    return x;
}

#pragma dont_inline off
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

#pragma dont_inline off
static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

#pragma dont_inline off
static u8 EvLess(u8 *volatile self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 FnLessR(u8 *self, M737FUNCTOR **a, M737FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

#pragma dont_inline off
static M737QENT *M737_QEntDtor(M737QENT *x)
{
    return x;
}

#pragma dont_inline off
static u8 QEntGt(M737QENT *a, M737QENT *b)
{
    BOOL r = a->time > b->time;

    return r;
}

#pragma dont_inline off
static u16 *S16V_Begin(M737S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* BODY */
#pragma dont_inline on
/* Clears the input block and lets the controller fill it (vtbl slot 3). */
#pragma cplusplus on
/* C++ view of the controller for its virtual calls (slot 0 is the deleting dtor). */
struct M737VPad {
    virtual M737VPad *Dtor(s16 del);
    virtual void Read(PADIN *in);
};
void fn_1_0(CTRLBASE *self)
{
    self->in.x = 0.0f;
    self->in.y = 0.0f;
    self->in.len = 0.0f;
    self->in.btnDown = 0;
    self->in.btn = 0;
    ((M737VPad *)self)->Read(&self->in);
}
#pragma cplusplus reset


/* fn_1_80: from m732DLL fn_1_2874 (ops, 100.0%) */
#pragma dont_inline on
PADCTRL *fn_1_80(PADCTRL *thisP, CTRLOWNER *owner)
{
    CTRLBASE *base = &thisP->base;
    s32 pno;

    base->vtbl = lbl_1_data_D0;
    base->owner = owner;
    fn_1_18538(&base->ang, 2, 0.0f);
    thisP->base.vtbl = lbl_1_data_BC;
    pno = owner->playerNo;
    thisP->padNo = GwPlayerConf[pno].padNo;
    return thisP;
}


/* fn_1_11C: from m732DLL fn_1_2910 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_11C(PADCTRL *thisP, PADIN *out)
{
    s32 pad = thisP->padNo;
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadStkYf[pad];
    f64 len = sqrt(x * x + y * y);

    out->x = x;
    out->y = y;
    out->len = len;
    out->btnDown = HuPadBtnDown[pad];
    out->btn = HuPadBtn[pad];
}


#pragma dont_inline off
/* COM controller ctor. */
COMCTRL *fn_1_380(COMCTRL *thisP, CTRLOWNER *owner, s32 dif)
{
    /* stack objects, highest slot first: per listener bind(mem_fun(&COM::handler), this) the bound
     * functor, the copied member pointer and the table entry */
    M737BOUND bd1;
    M737PTMF c1;
    M737PTMF a1;
    M737BOUND bd2;
    M737PTMF c2;
    M737PTMF a2;
    M737BOUND bd3;
    M737PTMF c3;
    M737PTMF a3;
    CTRLBASE *base;
    M737BOUND *p1a;
    M737BOUND *p1b;
    M737BOUND *p1c;
    M737PTMF *pca;
    M737BOUND *p2a;
    M737BOUND *p3a;
    M737PTMF *pcb;
    M737BOUND *p2b;
    M737BOUND *p3b;
    M737PTMF *pcc;
    M737BOUND *p2c;
    M737BOUND *p3c;

    base = &thisP->base;
    base->vtbl = lbl_1_data_D0;
    base->owner = owner;
    fn_1_18538(&base->ang, 2, 0.0f);
    thisP->base.vtbl = lbl_1_data_A8;
    thisP->dif = dif;
    thisP->cell = -1;
    thisP->time = 0.0f;
    thisP->mode = -1;
    fn_1_20FE4(&thisP->bcast, 0);
    a1 = *(M737PTMF *)&lbl_1_data_0;
    M737PtmfSet(&c1, a1);
    pca = &c1;
    bd1.mfn = c1;
    p1a = &bd1;
    bd1.obj = thisP;
    p2a = &bd1;
    p3a = &bd1;
    (void)pca, (void)p1a, (void)p1a, (void)p2a; // MATCH HACK
    fn_1_1608(&thisP->bcast, p3a, 4);
    a2 = *(M737PTMF *)&lbl_1_data_C;
    M737PtmfSet(&c2, a2);
    pcb = &c2;
    bd2.mfn = c2;
    p1b = &bd2;
    bd2.obj = thisP;
    p2b = &bd2;
    p3b = &bd2;
    (void)pcb, (void)p1b, (void)p1b, (void)p2b; // MATCH HACK
    fn_1_1608(&thisP->bcast, p3b, 5);
    a3 = *(M737PTMF *)&lbl_1_data_18;
    M737PtmfSet(&c3, a3);
    pcc = &c3;
    bd3.mfn = c3;
    p1c = &bd3;
    bd3.obj = thisP;
    p2c = &bd3;
    p3c = &bd3;
    (void)pcc, (void)p1c, (void)p1c, (void)p2c; // MATCH HACK
    fn_1_1608(&thisP->bcast, p3c, 8);
    thisP->goal.x = 0.0f;
    thisP->goal.y = 0.0f;
    thisP->goal.z = 0.0f;
    thisP->wait = 0.0f;
    thisP->waitMax = 0.2f + fn_1_298FC(0.3f);
    M737_SET_CB(thisP->state, lbl_1_data_24);
    return thisP;
}


/* fn_1_66C: from m732DLL fn_1_2DD4 (ops, 100.0%) */
#pragma dont_inline on
COMCTRL *fn_1_66C(COMCTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_A8;
        fn_1_21078(&thisP->bcast, -1);
        if (&thisP->base != 0) {
            thisP->base.vtbl = lbl_1_data_D0;
            fn_1_185CC(&thisP->base.ang, -1);
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* COM poll: run the current state, then push the virtual stick into the MgPlayer. */
#pragma cplusplus on
struct M737Cls;
typedef void (M737Cls::*M737PMFIN)(PADIN *);
void fn_1_6F0(COMCTRL *self, PADIN *in)
{
    if (fn_1_17EE4(&self->state)) {
        (((M737Cls *)self)->*(*(M737PMFIN *)&self->state))(in);
    }
    {
        CTRLOWNER *owner = self->base.owner;
        MGPLAYER *pl = owner->player;
        MGPLAYER *p = pl;

        fn_1_18900(&self->base.ang, p);
    }
    self->time += 1.0 / 60.0;
}
#pragma cplusplus reset


/* fn_1_78C: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline off
void fn_1_78C(void)
{
}


#pragma dont_inline on
/* State: wait a short random time, then pick a new target cell. */
void fn_1_790(COMCTRL *thisP)
{
    thisP->wait += 1.0 / 60.0;
    if (!(thisP->wait < thisP->waitMax)) {
        thisP->wait = 0.0f;
        thisP->waitMax = 0.2f + fn_1_298FC(0.3f);
        {
            CTRLOWNER *ow;

            fn_1_D50(thisP);
            ow = thisP->base.owner;
            ow->bumps = 0;
        }
        M737_SET_CB(thisP->state, lbl_1_data_30);
    }
}


#pragma dont_inline on
/* State: walk toward the target cell; on arrival press the button (0x100) or move on. */
void fn_1_86C(COMCTRL *thisP, PADIN *in)
{
    Vec d;
    Vec cur;
    Vec pos;
    CTRLOWNER *owner;
    Vec *pp;
    M737FIELD *field;
    s32 no;
    s32 c;
    M737FIELD *f0;
    M737FIELD *f1;
    s32 pno;
    s32 carry;
    f32 dist;
    f32 range;
    f32 m;

    owner = thisP->base.owner;
    if (owner->active) {
        pos = owner->pos;
        pp = &pos;
        cur = *pp;
        PSVECSubtract(&thisP->goal, &cur, &d);
        m = PSVECMag(&d);
        dist = m;
        PSVECNormalize(&d, &d);
        PSVECScale(&d, &d, 10.0f);
        fn_1_186D0(&thisP->base.ang, &d, 0.2f);
        f0 = lbl_1_bss_0;
        f1 = f0;
        field = f1;
        pno = owner->playerNo;
        no = pno;
        carry = owner->bumps;
        c = carry;
        if (c > no * 4 + 4) {
            fn_1_D50(thisP);
            owner->bumps = 0;
            return;
        }
        if (fn_1_7BD0(field, thisP->cell)) {
            fn_1_D50(thisP);
            owner->bumps = 0;
            return;
        }
        range = 100.0f;
        if (thisP->mode == 1 && dist > 300.0f) {
            range = 400.0f;
        }
        if (dist > range) {
            return;
        }
        if (thisP->mode == -1) {
            in->btnDown |= 0x100;
            fn_1_18690(&thisP->base.ang, in->btnDown);
            fn_1_B04(thisP);
            return;
        }
        thisP->visited[thisP->visitedNum] = thisP->cell;
        thisP->visitedNum++;
        switch (thisP->mode) {
            case 0:
                M737_SET_CB(thisP->state, lbl_1_data_3C);
                break;
            case 1:
                fn_1_D50(thisP);
                break;
            case 2:
                in->btnDown |= 0x100;
                fn_1_18690(&thisP->base.ang, in->btnDown);
                fn_1_B04(thisP);
                break;
        }
    }
}


#pragma dont_inline on
/* Start holding the current cell for a difficulty-based time. */
void fn_1_B04(COMCTRL *thisP)
{
    thisP->holdMax = lbl_1_rodata_50[thisP->dif] + fn_1_298FC(0.1f);
    thisP->hold = 0.0f;
    M737_SET_CB(thisP->state, lbl_1_data_48);
}


#pragma dont_inline on
/* State: hold the button on the cell, then release and pick the next target. */
void fn_1_BA4(COMCTRL *thisP, PADIN *in)
{
    thisP->hold += 1.0 / 60.0;
    if (!(thisP->hold < thisP->holdMax)) {
        in->btnDown |= 0x100;
        fn_1_18690(&thisP->base.ang, in->btnDown);
        fn_1_D50(thisP);
        {
            CTRLOWNER *ow;

            ow = thisP->base.owner;
            ow->bumps = 0;
        }
        M737_SET_CB(thisP->state, lbl_1_data_54);
    }
}


/* fn_1_C70: from m784DLL fn_1_580 (same, 100.0%) */
#pragma dont_inline off
void fn_1_C70(COMCTRL *thisP)
{
    fn_1_D50(thisP);
}


#pragma dont_inline on
/* Pick a random behaviour mode (0..2; weaker COMs only 0..1). */
void fn_1_C98(COMCTRL *thisP)
{
    thisP->mode = M737_ABS(fn_1_29850()) % 3;
    if (thisP->dif >= 2) {
        thisP->mode = M737_ABS(fn_1_29850()) % 2;
    }
}


#pragma dont_inline on
/* Choose the next target cell for the COM. */
/* M737_SET_CB with the temporary declared by the caller. */
#define M737_SET_CB_IN(dst, src, tmp) \
    do { \
        (tmp) = (src); \
        (dst) = (tmp); \
    } while (0)
void fn_1_D50(COMCTRL *thisP)
{
    /* stack objects, highest slot first (the accessor results below the cell lists are kept in memory) */
    M737CELLS cells;
    Vec me_pos;
    Vec d;
    Vec cp2;
    Vec g1;
    M737DELEGATE cb1;
    M737DELEGATE cb2;
    Vec pos;
    Vec cp;
    Vec g2;
    M737DELEGATE cb3;
    M737DELEGATE cb4;
    s32 volatile team;
    s32 volatile cur;
    CTRLOWNER *volatile ow0;
    CTRLOWNER *volatile ow1;
    CTRLOWNER *volatile ow2;
    M737FIELD *volatile f0;
    M737FIELD *volatile f1;
    s32 volatile team0;
    s32 volatile team1;
    s32 volatile pno0;
    s32 volatile pno1;
    s32 pick;
    M737FIELD *field;
    s32 mate;
    s32 avoid;
    s32 i1;
    s32 i2;
    s32 i3;
    s32 i4;
    s32 i5;
    s32 i6;
    s32 me;
    s32 c;
    u8 early;
    s32 near;
    f32 best;
    f32 dist;
    f32 m;

    thisP->mode = -1;
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    ow0 = thisP->base.owner;
    team0 = ow0->team;
    team1 = team0;
    team = team1;
    ow1 = thisP->base.owner;
    pno0 = ow1->playerNo;
    pno1 = pno0;
    me = pno1;
    cur = fn_1_7880(field);
    fn_1_7A78(field, cur, &cells, (fn_1_29850() & 1) != 0);
    early = 0;
    if (thisP->time < lbl_1_rodata_64[thisP->dif]) {
        early = 1;
    }
    for (mate = 0; mate < 4; mate++) {
        if (mate != me && fn_1_7934(field, mate) == team) {
            break;
        }
    }
    avoid = fn_1_7994(field, mate);
    pick = 0;
    if ((cells.other.num != 0 || cells.mate.num != 0) && early == 1) {
        if (cells.mate.num != 0) {
            for (i1 = 0; i1 < cells.mate.num; i1++) {
                pick = cells.mate.cell[i1];
                if (avoid != pick) {
                    break;
                }
            }
            thisP->cell = pick;
        } else {
            for (i2 = 0; i2 < cells.other.num; i2++) {
                pick = cells.other.cell[i2];
                if (avoid != pick) {
                    break;
                }
            }
            thisP->cell = pick;
        }
        fn_1_7984(field, me, thisP->cell);
        fn_1_7A18(&g1, field, thisP->cell);
        thisP->goal.x = g1.x;
        thisP->goal.y = g1.y;
        thisP->goal.z = g1.z;
        thisP->mode = M737_ABS(fn_1_29850()) % 3;
        if (thisP->dif >= 2) {
            thisP->mode = M737_ABS(fn_1_29850()) % 2;
        }
        if (fn_1_13C0(thisP, thisP->cell) == 1) {
            M737_SET_CB_IN(thisP->state, lbl_1_data_60, cb1);
        } else {
            M737_SET_CB_IN(thisP->state, lbl_1_data_6C, cb2);
        }
        return;
    } else {
        best = 10000.0f;
        near = -1;
        ow2 = thisP->base.owner;
        pos = ow2->pos;
        me_pos = *(0, &pos); // MATCH HACK
        if (cells.own.num != 0) {
            for (i3 = 0; i3 < cells.own.num; i3++) {
                c = cells.own.cell[i3];

                if (avoid != c) {

                    fn_1_7A18(&cp, field, c);
                    cp2 = cp;
                    PSVECSubtract(&cp2, &me_pos, &d);
                    m = PSVECMag(&d);
                    dist = m;
                    if (!(dist > best)) {
                        near = c;
                    }
                }
            }
        }
        if (near != -1 || (cells.other.num == 0 && cells.mate.num == 0)) {
            for (i4 = 0; i4 < cells.own.num; i4++) {
                pick = cells.own.cell[i4];
                if (avoid != pick) {
                    break;
                }
            }
            thisP->cell = pick;
        } else {
            thisP->mode = M737_ABS(fn_1_29850()) % 3;
            if (thisP->dif >= 2) {
                thisP->mode = M737_ABS(fn_1_29850()) % 2;
            }
            if (cells.mate.num != 0) {
                for (i5 = 0; i5 < cells.mate.num; i5++) {
                    pick = cells.mate.cell[i5];
                    if (avoid != pick) {
                        break;
                    }
                }
                thisP->cell = pick;
            } else {
                for (i6 = 0; i6 < cells.other.num; i6++) {
                    pick = cells.other.cell[i6];
                    if (avoid != pick) {
                        break;
                    }
                }
                thisP->cell = pick;
            }
        }
        fn_1_7984(field, me, thisP->cell);
        fn_1_7A18(&g2, field, thisP->cell);
        thisP->goal.x = g2.x;
        thisP->goal.y = g2.y;
        thisP->goal.z = g2.z;
        if (fn_1_13C0(thisP, thisP->cell) == 1) {
            M737_SET_CB_IN(thisP->state, lbl_1_data_78, cb3);
        } else {
            M737_SET_CB_IN(thisP->state, lbl_1_data_84, cb4);
        }
    }
}


#pragma dont_inline on
/* TRUE if the COM already visited cell this round. */
u8 fn_1_13C0(COMCTRL *thisP, s32 cell)
{
    s32 i;

    for (i = 0; i < thisP->visitedNum; i++) {
        if (thisP->visited[i] == cell) {
            return 1;
        }
    }
    return 0;
}


#pragma dont_inline on
/* Event 5 (round start): reset timers and pick a first target. */
void fn_1_140C(COMCTRL *thisP)
{
    M737FIELD *field;
    s32 pno;
    M737FIELD *f0;
    M737FIELD *f1;
    CTRLOWNER *owner;
    s32 p0;
    s32 p1;

    thisP->time = 0.0f;
    thisP->visitedNum = 0;
    thisP->wait = 0.0f;
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    owner = thisP->base.owner;
    p0 = owner->playerNo;
    p1 = p0;
    pno = p1;
    fn_1_7984(field, pno, -1);
    fn_1_D50(thisP);
}


#pragma dont_inline off
/* COM state: wait. */
void fn_1_14A0(COMCTRL *thisP)
{
    M737_SET_CB(thisP->state, lbl_1_data_90);
}


#pragma dont_inline off
/* COM state: idle. */
void fn_1_14E4(COMCTRL *thisP)
{
    M737_SET_CB(thisP->state, lbl_1_data_9C);
}


#pragma dont_inline on
/* Pad controller dtor. */
PADCTRL *fn_1_1528(PADCTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_BC;
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_D0;
            fn_1_185CC(&thisP->base.ang, -1);
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_15A0: from m783DLL fn_1_269D0 (ops, 100.0%) */
#pragma dont_inline on
void *fn_1_15A0(void **obj, s16 del)
{
    if (obj != 0) {
        obj[0] = lbl_1_data_D0;
        fn_1_185CC((CTHREAD *)((u8 *)obj + 0x24), -1);
        if (del > 0) {
            fn_1_1812C(obj);
        }
    }
    return obj;
}


/* fn_1_1604: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline off
void fn_1_1604(void)
{
}


/* fn_1_1608: from m782DLL fn_1_39A8 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_1608(M737BCAST *b, M737BOUND *bound, s32 key)
{
    M737FUNCTOR *f = fn_1_1802C(sizeof(M737FUNCTOR));

    if (f != 0) {
        M737FUNCTOR *g = f;
        M737FUNCTOR *h;

        g->vtbl = (void *)&lbl_1_data_F4;
        g->vtbl = (void *)&lbl_1_data_E4;
        g->bound.mfn = bound->mfn;
        g->bound.obj = bound->obj;
        h = g;
        f = h;
    }
    fn_1_211B8(b, f, key);
}


/* fn_1_16B8: from m784DLL fn_1_19B78 (ops, 100.0%) */
#pragma dont_inline on
void *fn_1_16B8(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_F4;
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_1710: from m782DLL fn_1_DC (ops, 100.0%) */
#pragma dont_inline on
M737CTL *fn_1_1710(M737CTL *ctl, s16 del)
{
    if (ctl != 0) {
        ctl->vtbl = (void *)&lbl_1_data_E4;
        if (ctl != 0) {
            ctl->vtbl = (void *)&lbl_1_data_F4;
        }
        if (del > 0) {
            fn_1_1812C(ctl);
        }
    }
    return ctl;
}


/* fn_1_177C: from m782DLL fn_1_7790 (same, 100.0%) */
#pragma dont_inline on
void fn_1_177C(register M737FUNCTOR *fp, register void *ap)
{
    register M737FUNCTOR *f = fp;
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


#pragma dont_inline on
/* Screen-copy object ctor (type 6). */
M737SHADOW *fn_1_17C8(M737SHADOW *thisP)
{
    M737VEC *v;
    M737SHADOW *b;
    void *const *pd;
    M737VEC *v0;
    u32 size;
    void *d0;
    void *d;

    lbl_1_bss_8 = thisP;
    b = thisP;
    fn_1_21CB4(&b->base, 6);
    fn_1_24248(&b->hook);
    b->base.vtbl = (void **)lbl_1_data_164;
    b->hook.vtbl = (void **)(lbl_1_data_164 + 0x10);
    thisP->base.vtbl = (void **)lbl_1_data_140;
    thisP->hook.vtbl = (void **)(lbl_1_data_140 + 0x10);
    size = GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0);
    v0 = &thisP->buf;
    v = v0;
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    fn_1_3B4C(v, size, &lbl_1_data_108);
    fn_1_261FC((M737MODELREC *)&thisP->hook, 1);
    fn_1_261C4((M737MODELREC *)&thisP->hook, 6);
    pd = &thisP->buf.data;
    d0 = *pd;
    d = d0;
    GXInitTexObj(&thisP->tex, d, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&thisP->tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return thisP;
}


/* fn_1_1930: from m784DLL fn_1_46BC (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_1930(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1812C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_19C4: from m784DLL fn_1_4750 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_19C4(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Screen-copy object dtor. */
M737SHADOW *fn_1_1A50(M737SHADOW *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_140;
        thisP->hook.vtbl = (void **)(lbl_1_data_140 + 0x10);
        GXSetNumIndStages(0);
        GXSetTevDirect(GX_TEVSTAGE0);
        GXSetTevDirect(GX_TEVSTAGE1);
        GXSetTevDirect(GX_TEVSTAGE2);
        GXSetTexCoordScaleManually(GX_TEXCOORD0, GX_FALSE, 0, 0);
        GXSetTexCoordScaleManually(GX_TEXCOORD1, GX_FALSE, 0, 0);
        GXSetTexCoordScaleManually(GX_TEXCOORD2, GX_FALSE, 0, 0);
        if (&thisP->buf != 0) {
            if (&thisP->buf != 0) {
                if (&thisP->buf != 0) {
                    void *const *p = &thisP->buf.data;

                    if (*p != 0) {
                        void **q = &thisP->buf.data;
                        void *d = *q;

                        fn_1_1812C(d);
                    }
                }
            }
        }
        if (thisP != 0) {
            thisP->base.vtbl = (void **)lbl_1_data_164;
            thisP->hook.vtbl = (void **)(lbl_1_data_164 + 0x10);
            fn_1_2429C(&thisP->hook, 0);
            fn_1_21D90(&thisP->base, 0);
        }
        if (thisP != 0) {
            lbl_1_bss_8 = 0;
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_1BC4: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline off
void fn_1_1BC4(void)
{
}


#pragma dont_inline on
/* Draw hook: project the copied screen texture and grab a new copy of the EFB. */
void fn_1_1BC8(M737SHADOW *thisP, Mtx mtx)
{
    HU3D_CAMERA *cam;
    Mtx tm;
    Mtx proj;

    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    cam = &Hu3DCamera[0];
    GXSetNumTexGens(1);
    C_MTXLightPerspective(proj, cam->fov, cam->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(proj, mtx, tm);
    GXLoadTexMtxImm(tm, GX_TEXMTX0, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCopySrc(0, 0, 320, 240);
    GXSetTexCopyDst(320, 240, GX_TF_RGB565, GX_FALSE);
    {
        void *const *pd = &thisP->buf.data;
        void *d0 = *pd;
        void *d = d0;

        GXCopyTex(d, GX_TRUE);
    }
    Hu3DZClear();
}


#pragma dont_inline on
#pragma auto_inline off
/* Dust burst ctor (type 6): 32 particles flung outward from pos. */
M737DUST *fn_1_1CDC(M737DUST *thisP, ANIMDATA *anim, Vec *pos)
{
    HU3D_PARTICLE *pt;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *end;

    fn_1_21CB4(&thisP->base, 6);
    thisP->base.vtbl = lbl_1_data_130;
    fn_1_29520(&thisP->part, (HU3D_PARTICLE_HOOK)fn_1_2014, anim, 0x20);
    fn_1_25F50((M737MODELREC *)&thisP->part, pos);
    fn_1_261FC((M737MODELREC *)&thisP->part, 3);
    fn_1_261C4((M737MODELREC *)&thisP->part, 2);
    fn_1_2977C(&thisP->part, 0.0f);
    fn_1_297C0(&thisP->part, 0.0f);
    {
        s16 mdl = (s16)(s32)thisP->part.model;

        Hu3DParticleBlendModeSet(mdl, 0);
    }
    pt = fn_1_29634(&thisP->part);
    d = pt->data;
    end = &pt->data[pt->maxCnt];
    while (d != end) {
        f32 a = fn_1_29934(-3.1415927f, 3.1415927f);

        d->vel.x = 7.0 * cos(a);
        d->vel.y = 0.33333334f;
        d->vel.z = 7.0 * sin(a);
        d->pos.x = 3.0f * d->vel.x;
        d->pos.y = 100.0f * fn_1_29934(0.0f, 0.5f);
        d->pos.z = 2.5f * d->vel.z;
        d->color.r = lbl_1_rodata_84.r;
        d->color.g = lbl_1_rodata_84.g;
        d->color.b = lbl_1_rodata_84.b;
        d->color.a = lbl_1_rodata_84.a;
        d->time = 0;
        d->parManId = (fn_1_29850() & 3) + 2;
        d->scale = 75.0f;
        d++;
    }
    pt->dataCnt = 1;
    return thisP;
}
#pragma auto_inline reset


#pragma dont_inline on
/* Dust burst dtor. */
M737DUST *fn_1_1F2C(M737DUST *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_130;
        fn_1_295BC(&thisP->part, -1);
        fn_1_21D90(&thisP->base, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Dust burst update: delete self once the particle hook reports no live particles. */
#pragma cplusplus on
void fn_1_1F9C(M737DUST *self)
{
    HU3D_PARTICLE *pt = (HU3D_PARTICLE *)fn_1_29634(&self->part);

    if (pt->dataCnt == 0) {
        M737V8 *o = (M737V8 *)self;

        if (o != 0) {
            o = o->Dtor(1);
        }
    }
}
#pragma cplusplus reset


#pragma dont_inline on
/* Dust particle hook: move, slow down, grow and fade in/out; counts live particles into dataCnt. */
void fn_1_2014(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    HU3D_PARTICLE_DATA *end = &pt->data[pt->maxCnt];
    s32 live = 0;
    HU3D_PARTICLE_DATA *d;

    for (d = pt->data; d != end; d++) {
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
    pt->dataCnt = live;
}


/* fn_1_2154: from m708DLL fn_1_3698 (ops, 100.0%) */
#pragma dont_inline on
/* Sparkle particle hook: forwards to the emitter stored in pt->work. */
typedef struct M737Smoke_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *part;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec vel;
    /* 0x24 */ u8 active;
    /* 0x25 */ u8 started;
} M737SMOKE;
void fn_1_2154(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    M737SMOKE *self = pt->work;

    fn_1_24D8((M737SPARK *)self, mtx);
}


#pragma dont_inline on
/* Sparkle emitter ctor. */
/* MATCH HACK */
#define M737_MDL(m) ((s16)(s32)(m))
M737SPARK *fn_1_2198(M737SPARK *thisP, Vec *pos)
{
    s16 mdl;
    ANIMDATA ***pd;
    ANIMDATA **ee;
    M737RES *res;
    M737RES *r0;
    M737RES *r1;
    ANIMDATA **e;
    ANIMDATA *a;

    thisP->on = 0;
    thisP->done = 0;
    r0 = lbl_1_bss_14;
    r1 = r0;
    res = r1;
    pd = (ANIMDATA ***)&res->anims.data;
    e = *pd + 2;
    ee = e;
    a = *ee;
    thisP->anim = a;
    mdl = Hu3DParticleCreate(thisP->anim, 0x80);
    thisP->pt = Hu3DData[M737_MDL(M737_MDL(mdl))].hookData;
    thisP->pt->work = thisP;
    Hu3DParticleHookSet(M737_MDL(mdl), (HU3D_PARTICLE_HOOK)fn_1_2154);
    Hu3DParticleColSet(M737_MDL(mdl), 0xFF, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet(M737_MDL(mdl), 0.0f);
    Hu3DParticleBlendModeSet(M737_MDL(mdl), 1);
    Hu3DParticleHookSet(M737_MDL(mdl), (HU3D_PARTICLE_HOOK)fn_1_2154);
    Hu3DModelLayerSet(M737_MDL(mdl), 5);
    Hu3DModelCameraSet(M737_MDL(mdl), 3);
    Hu3DModelPosSet(M737_MDL(mdl), 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(M737_MDL(mdl), 0.0f, 0.0f, 0.0f);
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    thisP->model = M737_MDL(mdl);
    return thisP;
}


#pragma dont_inline on
/* Sparkle emitter dtor. */
M737SPARK *fn_1_2358(M737SPARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->pt->work = 0;
        Hu3DModelKill(thisP->model);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline off
/* (Re)spawn one sparkle near the emitter position with a random colour. */
void fn_1_23B8(M737SPARK *thisP, HU3D_PARTICLE_DATA *d)
{
    u32 c;

    d->time = 0;
    d->parManId = (fn_1_29850() & 0xF) + 7;
    d->pos.x = thisP->pos.x + fn_1_298FC(50.0f);
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z + fn_1_298FC(50.0f);
    d->scale = 100.0f * (0.2f + fn_1_298FC(0.2f));
    d->zRot = 0.017453292f * fn_1_298FC(360.0f);
    c = fn_1_29850();
    d->color.r = c;
    d->color.g = (c >> 8) & 0xFF;
    d->color.b = (c >> 16) & 0xFF;
    d->color.a = 0;
}


#pragma dont_inline off
/* Sparkle hook body: fade sparkles in/out and float them down; hides the model once all are spent. */
void fn_1_24D8(M737SPARK *thisP, Mtx mtx)
{
    if (thisP->on) {
        HU3D_MODEL *volatile model = &Hu3DData[thisP->model];
        HU3D_PARTICLE *pt = thisP->pt;
        u8 allDone = 1;
        s32 i = 0;
        HU3D_PARTICLE_DATA *d;

        for (d = pt->data; i < pt->maxCnt; i++, d++) {
            s32 a;

            if (d->time == 0xFF) {
                if (thisP->done) {
                    continue;
                }
                fn_1_23B8(thisP, d);
            }
            a = d->color.a;
            if (d->time == 0) {
                a += d->parManId;
                if (a > 0xFF) {
                    a = 0xFF;
                    d->time++;
                }
            } else {
                a -= d->parManId;
                if (a < 0) {
                    a = 0;
                    d->time = 0xFF;
                }
            }
            d->color.a = a;
            d->zRot += 0.017453292f;
            d->pos.y -= 5.0 / 3.0;
            allDone = 0;
        }
        if (allDone == 1) {
            thisP->done = 1;
            Hu3DModelAttrSet(thisP->model, M737_HU3D_DISPOFF);
        }
    }
}


#pragma dont_inline on
/* Turn the sparkles on at pos. */
void fn_1_2704(M737SPARK *thisP, Vec *pos)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->on = 1;
    thisP->done = 0;
    Hu3DModelAttrReset(thisP->model, M737_HU3D_DISPOFF);
}


#pragma dont_inline on
void fn_1_276C(M737SPARK *thisP, Vec *rot)
{
    thisP->rot.x = rot->x;
    thisP->rot.y = rot->y;
    thisP->rot.z = rot->z;
}


#pragma dont_inline off
/* Turn the sparkles on at pos and respawn every particle with a random phase. */
void fn_1_2788(M737SPARK *thisP, Vec *pos)
{
    HU3D_PARTICLE *pt = thisP->pt;
    HU3D_PARTICLE_DATA *d = pt->data;
    s32 i;

    thisP->on = 1;
    thisP->done = 0;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    for (i = 0; i < pt->maxCnt; i++, d++) {
        fn_1_23B8(thisP, d);
        d->color.a = M737_ABS(fn_1_29850() & 0xFF);
    }
}


#pragma dont_inline on
void fn_1_291C(M737SPARK *thisP)
{
    thisP->done = 1;
}


#pragma dont_inline off
/* Particle spawn callback: random point in a 100x100 square, random size and spin. */
s32 fn_1_2928(HU3D_PARTICLE_DATA *d)
{
    d->vel.x = 0.0f;
    d->vel.y = 0.0f;
    d->vel.z = 0.0f;
    d->scale = 50.0f;
    d->pos.x = fn_1_29934(-50.0f, 50.0f);
    d->pos.y = 0.5f * d->scale;
    d->pos.z = fn_1_29934(-50.0f, 50.0f);
    d->time = 0;
    d->parManId = 0.5f * (7.0f + fn_1_298FC(15.0f));
    d->zRot = fn_1_298FC(6.2831855f);
    d->color.a = 0;
    return 0;
}


#pragma dont_inline off
#pragma auto_inline off
/* Rising bubbles ctor (type 6, 16 particles). */
M737DUST *fn_1_2A50(M737DUST *thisP, ANIMDATA *anim, Vec *pos)
{
    HU3D_PARTICLE_DATA *d;
    M737PARTICLE2 *t1;
    M737PARTICLE2 *t2;
    M737PARTICLE2 *p1;
    M737PARTICLE2 *p2;
    HU3D_PARTICLE_DATA *end;
    s16 m0a;
    s16 ma;
    s16 m0b;
    s16 mb;

    fn_1_21CB4(&thisP->base, 6);
    fn_1_29520(&thisP->part, (HU3D_PARTICLE_HOOK)fn_1_2CE8, anim, 0x10);
    thisP->base.vtbl = lbl_1_data_120;
    /* upcast to the particle base (null stays null) */
    t1 = (M737PARTICLE2 *)thisP;
    if (t1 != 0) {
        t1 = &((M737DUST *)t1)->part;
    }
    p1 = t1;
    m0a = (s16)(s32)p1->model;
    ma = m0a;
    Hu3DParticleColSet(ma, 0x40, 0x40, 0xE0);
    t2 = (M737PARTICLE2 *)thisP;
    if (t2 != 0) {
        t2 = &((M737DUST *)t2)->part;
    }
    p2 = t2;
    m0b = (s16)(s32)p2->model;
    mb = m0b;
    Hu3DParticleBlendModeSet(mb, 1);
    fn_1_261C4((M737MODELREC *)&thisP->part, 2);
    fn_1_261FC((M737MODELREC *)&thisP->part, 2);
    fn_1_25F50((M737MODELREC *)&thisP->part, pos);
    d = fn_1_2966C(&thisP->part);
    end = fn_1_296BC(&thisP->part);
    for (; d != end; d++) {
        d->time = 0;
        fn_1_2928(d);
        d->color.a = 0xFF;
    }
    return thisP;
}
#pragma auto_inline reset


#pragma dont_inline on
/* Bubbles dtor. */
M737DUST *fn_1_2C74(M737DUST *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_120;
        fn_1_295BC(&thisP->part, 0);
        fn_1_21D90(&thisP->base, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_2CE4: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline off
void fn_1_2CE4(void)
{
}


#pragma dont_inline on
/* Bubbles particle hook. */
void fn_1_2CE8(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    void *w = pt->work;

    fn_1_2D38(w, model, pt, mtx);
}


#pragma dont_inline off
/* Bubbles: respawn up to 10 dead bubbles, then fade them in/out while they float up and wobble. */
void fn_1_2D38(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *e;
    s32 left;
    HU3D_PARTICLE_DATA *end;
    HU3D_PARTICLE_DATA *eend;

    d = pt->data;
    end = &pt->data[pt->maxCnt];
    left = 10;
    e = pt->data;
    eend = &e[pt->maxCnt];

    for (; e != eend; e++) {
        if (!(e->scale > 0.0f)) {
            p = e;
            fn_1_2928(p);
            if (--left < 0) {
                break;
            }
        }
    }
    for (; d != end; d++) {
        f32 vy;

        switch (d->time) {
            case 0:
                fn_1_2928(d);
                d->time++;
            case 1:
                d->color.a = d->color.a + d->parManId;
                if (d->color.a < 0xE6) {
                    break;
                }
                d->color.a = 0xFF;
                d->time++;
            case 2:
                d->color.a = d->color.a - d->parManId;
                if (d->color.a <= 0xF) {
                    d->color.a = 0;
                    d->time = 0;
                }
                break;
        }
        d->scale -= 1.0 / 12.0;
        if (d->scale < 0.0f) {
            d->scale = 0.0f;
        }
        vy = d->vel.y;
        d->vel.y += 0.5f * lbl_1_bss_10;
        if (d->vel.y > 2.0f * lbl_1_bss_10) {
            d->vel.y = 3.0f * lbl_1_bss_10;
        }
        vy = 0.5f * (vy + d->vel.y);
        d->pos.y += vy;
        d->pos.x *= 0.95f;
        d->pos.z *= 0.95f;
    }
}


#pragma dont_inline off
/* Fire spark spawn: random upward burst with a random colour. */
s32 fn_1_3184(HU3D_PARTICLE_DATA *d)
{
    f32 a = fn_1_29934(-3.1415927f, 3.1415927f);
    u32 c;

    d->vel.x = (1.0 / 60.0) * (100.0 * (2.0 * cos(a)));
    d->vel.y = (1.0 / 60.0) * (100.0f * (1.0f + fn_1_298FC(5.0f)));
    d->vel.z = (1.0 / 60.0) * (100.0 * (2.0 * sin(a)));
    d->pos.x = 0.0f;
    d->pos.y = 100.0f * fn_1_29934(0.0f, 0.5f);
    d->pos.z = 0.0f;
    d->scale = 100.0f * (0.3f + fn_1_298FC(0.4f));
    d->zRot = 0.017453292f * fn_1_298FC(360.0f);
    d->pos.x = 0.0f;
    d->pos.y = 0.0f;
    d->pos.z = 0.0f;
    d->time = 0;
    d->parManId = 0.5f * (7.0f + fn_1_298FC(15.0f));
    d->zRot = fn_1_298FC(6.2831855f);
    c = fn_1_29850();
    d->color.r = c;
    d->color.g = (c >> 8) & 0xFF;
    d->color.b = (c >> 16) & 0xFF;
    d->color.a = 0xFF;
    return 0;
}


#pragma dont_inline off
#pragma auto_inline off
/* Fire burst ctor (type 6, 32 sparks). */
M737DUST *fn_1_3414(M737DUST *thisP, ANIMDATA *anim, Vec *pos)
{
    HU3D_PARTICLE_DATA *d;
    M737PARTICLE2 *t1;
    M737PARTICLE2 *t2;
    M737PARTICLE2 *t3;
    HU3D_PARTICLE *pt;
    M737PARTICLE2 *p1;
    M737PARTICLE2 *p2;
    HU3D_PARTICLE_DATA *end;
    s16 m0a;
    s16 ma;
    s16 m0b;
    s16 mb;

    fn_1_21CB4(&thisP->base, 6);
    fn_1_29520(&thisP->part, (HU3D_PARTICLE_HOOK)fn_1_38AC, anim, 0x20);
    thisP->base.vtbl = lbl_1_data_110;
    /* upcast to the particle base (null stays null) */
    t1 = (M737PARTICLE2 *)thisP;
    if (t1 != 0) {
        t1 = &((M737DUST *)t1)->part;
    }
    p1 = t1;
    m0a = (s16)(s32)p1->model;
    ma = m0a;
    Hu3DParticleColSet(ma, 0xE0, 0x60, 0x30);
    t2 = (M737PARTICLE2 *)thisP;
    if (t2 != 0) {
        t2 = &((M737DUST *)t2)->part;
    }
    p2 = t2;
    m0b = (s16)(s32)p2->model;
    mb = m0b;
    Hu3DParticleBlendModeSet(mb, 1);
    fn_1_261C4((M737MODELREC *)&thisP->part, 4);
    fn_1_261FC((M737MODELREC *)&thisP->part, 3);
    fn_1_25F50((M737MODELREC *)&thisP->part, pos);
    d = fn_1_2966C(&thisP->part);
    end = fn_1_296BC(&thisP->part);
    for (; d != end; d++) {
        fn_1_3184(d);
    }
    t3 = (M737PARTICLE2 *)thisP;
    if (t3 != 0) {
        t3 = &((M737DUST *)t3)->part;
    }
    pt = fn_1_29634(t3);
    pt->dataCnt = 1;
    return thisP;
}
#pragma auto_inline reset


#pragma dont_inline on
/* Fire burst dtor. */
M737DUST *fn_1_37AC(M737DUST *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_110;
        fn_1_295BC(&thisP->part, 0);
        fn_1_21D90(&thisP->base, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Fire burst update: delete self once all sparks are gone. */
#pragma cplusplus on
void fn_1_381C(M737DUST *self)
{
    M737DUST *o;
    M737PARTICLE2 *t;
    HU3D_PARTICLE *pt;

    t = (M737PARTICLE2 *)self;
    if (t != 0) {
        t = &((M737DUST *)t)->part;
    }
    pt = (HU3D_PARTICLE *)fn_1_29634(t);
    if (pt->dataCnt == 0) {
        o = self;
        if (o != 0) {
            o = (M737DUST *)((M737V8 *)o)->Dtor(1);
        }
    }
}
#pragma cplusplus reset


#pragma dont_inline on
/* Fire particle hook. */
void fn_1_38AC(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    void *w = pt->work;

    fn_1_38FC(w, model, pt, mtx);
}


#pragma dont_inline on
/* Fire sparks: fly under gravity until y < -300, then fade out; counts live sparks into dataCnt. */
void fn_1_38FC(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d = pt->data;
    HU3D_PARTICLE_DATA *end = &pt->data[pt->maxCnt];

    pt->dataCnt = 0;
    for (; d != end; d++) {
        if (d->time >= 2) {
            continue;
        }
        if (d->time == 0) {
            if (d->pos.y > -300.0f) {
                f32 vy = d->vel.y;
                f32 dy;

                d->vel.y += -lbl_1_bss_10;
                dy = 0.5f * (vy + d->vel.y);
                d->zRot += 0.017453292f;
                d->vel.x *= 0.99f;
                d->vel.z *= 0.99f;
                d->pos.x += d->vel.x;
                d->pos.y += dy;
                d->pos.z += d->vel.z;
            } else {
                d->time++;
            }
        } else if (d->time == 1) {
            s32 a = d->color.a;

            a -= 0x10;
            if (a < 0) {
                a = 0;
                d->time++;
            }
            d->color.a = a;
        }
        pt->dataCnt++;
    }
    DCStoreRangeNoSync(pt->data, pt->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}


/* fn_1_3AC8: from m784DLL fn_1_4B10 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_3AC8(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1812C(d);
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_3B4C: from m702DLL fn_1_A474 (ops, 84.9%) */
#pragma dont_inline on
void fn_1_3B4C(M737VEC *v, u32 n, u8 *valp)
{
    M737VEC *volatile vv;
    s8 *it;
    u32 k;
    void **pd;
    s8 *p;
    M737VEC *v3;
    void **pd2;
    s8 *q;
    M737VEC *v2;
    u32 m1;
    u32 m2;
    u32 m3;
    M737VEC *va;

    if (n != 0) {
        v2 = v;
        (void)v2; // MATCH HACK
        m1 = -1;
        m2 = m1;
        m3 = m2;
        if (n > m3) {
            fprintf(&__files[2], "vector length error\n");
            fn_800F6464();
        }
        pd = &v->data;
        va = v;
        vv = va;
        p = fn_1_1802C(n);
        if (p == 0) {
            fprintf(&__files[2], "Memory allocation failure");
            fn_800F6464();
        }
        q = p;
        *pd = q;
        v3 = v;
        v->count = n;
        v3->unk0 = n;
        k = n;
        pd2 = &v->data;
        it = *pd2;
        while (k != 0) {
            (void)it; // MATCH HACK
            *it = *valp;
            it++;
            k--;
        }
    }
}


#pragma dont_inline on
/* Static init: gravity in units per frame^2 (980.665 cm/s^2 at 60 fps). */
void fn_1_3C44(void)
{
    lbl_1_bss_10 = (1.0 / 60.0) * ((1.0 / 60.0) * lbl_1_data_10C);
}


/* fn_1_3C84: from m784DLL fn_1_12F8 (same, 100.0%) */
#pragma dont_inline off
asm void fn_1_3C84(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_3C9C
}


/* fn_1_3C8C: from m784DLL fn_1_12F8 (same, 100.0%) */
#pragma dont_inline off
asm void fn_1_3C8C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_1BC8
}


/* fn_1_3C94: from m784DLL fn_1_12F8 (same, 100.0%) */
#pragma dont_inline off
asm void fn_1_3C94(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_1A50
}


/* fn_1_3C9C: from m784DLL fn_1_1210 (ops, 100.0%) */
#pragma dont_inline off
M737MARK *fn_1_3C9C(M737MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_164;
        thisP->vtbl14 = lbl_1_data_164 + 0x10;
        fn_1_2429C((struct M737Hook_s *)thisP->sub10, 0);
        fn_1_21D90(thisP, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_3D1C: from m782DLL fn_1_1AA0 (same, 100.0%) */
#pragma dont_inline on
M737WORLD *fn_1_3D1C(M737WORLD *w, s16 del)
{
    if (w != 0) {
        lbl_1_bss_8 = 0;
        if (del > 0) {
            fn_1_1812C(w);
        }
    }
    return w;
}


/* fn_1_3D78: from m784DLL fn_1_1320 (same, 100.0%) */
#pragma dont_inline off
ANIMDATA *fn_1_3D78(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}


#pragma dont_inline off
/* vector<T *> default ctor. */
static inline M737VEC *M737_VecInit(M737VEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    return v;
}

/* vector<ANIMDATA *>::push_back. */
static inline void M737_AnimVecPush(M737VEC *v, ANIMDATA **val)
{
    void **pd = &v->data;
    ANIMDATA **end = (ANIMDATA **)*pd + v->count;

    fn_1_54BC((M737INTVEC *)v, (s32 *)end, 1, (s32 *)val);
}

/* Resources ctor: loads the four effect sprite anims and listens on keys 0 and 2. */
M737RES *fn_1_3DC4(M737RES *thisP)
{
    /* stack objects, highest slot first: the four pushed values, then per push_back(fn_1_3D78(id))
     * the two copies of the loaded anim and the end() iterator */
    ANIMDATA *a0;
    ANIMDATA *a1;
    ANIMDATA *a2;
    ANIMDATA *a3;
    ANIMDATA *volatile t0a;
    ANIMDATA *volatile t0b;
    ANIMDATA **volatile end0;
    ANIMDATA *volatile t1a;
    ANIMDATA *volatile t1b;
    ANIMDATA **volatile end1;
    ANIMDATA *volatile t2a;
    ANIMDATA *volatile t2b;
    ANIMDATA **volatile end2;
    ANIMDATA *volatile t3a;
    ANIMDATA *volatile t3b;
    ANIMDATA **volatile end3;
    M737VEC *va;
    M737VEC *vb;
    M737VEC *vc;
    ANIMDATA *n0;
    ANIMDATA *n1;
    ANIMDATA *n2;
    ANIMDATA *n3;
    void **pd0;
    void **pd1;
    void **pd2;
    void **pd3;
    M737VEC *va0;
    M737VEC *vb0;
    M737VEC *vc0;

    lbl_1_bss_14 = thisP;
    fn_1_1C780(thisP);
    thisP->vtbl = lbl_1_data_1B8;
    va0 = &thisP->anims;
    va = va0;
    M737_VecInit(va);
    vb0 = &thisP->v14;
    vb = vb0;
    M737_VecInit(vb);
    vc0 = &thisP->v20;
    vc = vc0;
    M737_VecInit(vc);
    thisP->p2C = 0;
    n0 = HuSprAnimRead(HuDataSelHeapReadNum(0x730008 + 0, 0x10000000, 2));
    HuSprAnimLock(n0);
    t0a = n0;
    t0b = t0a;
    a0 = t0b;
    pd0 = &thisP->anims.data;
    end0 = (ANIMDATA **)*pd0 + thisP->anims.count;
    fn_1_54BC((M737INTVEC *)&thisP->anims, (s32 *)end0, 1, (s32 *)&a0);
    n1 = HuSprAnimRead(HuDataSelHeapReadNum(0x730008 + 1, 0x10000000, 2));
    HuSprAnimLock(n1);
    t1a = n1;
    t1b = t1a;
    a1 = t1b;
    pd1 = &thisP->anims.data;
    end1 = (ANIMDATA **)*pd1 + thisP->anims.count;
    fn_1_54BC((M737INTVEC *)&thisP->anims, (s32 *)end1, 1, (s32 *)&a1);
    n2 = HuSprAnimRead(HuDataSelHeapReadNum(0x730008 + 2, 0x10000000, 2));
    HuSprAnimLock(n2);
    t2a = n2;
    t2b = t2a;
    a2 = t2b;
    pd2 = &thisP->anims.data;
    end2 = (ANIMDATA **)*pd2 + thisP->anims.count;
    fn_1_54BC((M737INTVEC *)&thisP->anims, (s32 *)end2, 1, (s32 *)&a2);
    n3 = HuSprAnimRead(HuDataSelHeapReadNum(0x730008 + 3, 0x10000000, 2));
    HuSprAnimLock(n3);
    t3a = n3;
    t3b = t3a;
    a3 = t3b;
    pd3 = &thisP->anims.data;
    end3 = (ANIMDATA **)*pd3 + thisP->anims.count;
    fn_1_54BC((M737INTVEC *)&thisP->anims, (s32 *)end3, 1, (s32 *)&a3);
    fn_1_1C888(thisP, 0);
    fn_1_1C888(thisP, 2);
    return thisP;
}


/* pointer_to_unary_function<ANIMDATA *. */
typedef struct M737AnimFn_s {
    void (*fn)(ANIMDATA *);
} M737ANIMFN;

static inline void M737_AnimFnCall(M737ANIMFN *f, ANIMDATA *a)
{
    f->fn(a);
}

static inline ANIMDATA **M737_AnimVecBegin(M737VEC *v)
{
    void **pd = &v->data;

    return (ANIMDATA **)*pd;
}

static inline ANIMDATA **M737_AnimVecEnd(M737VEC *v)
{
    void **pd = &v->data;

    return (ANIMDATA **)*pd + v->count;
}

static inline M737ANIMFN M737_AnimForEach(ANIMDATA **first, ANIMDATA **last, M737ANIMFN f)
{
    for (; first != last; first++) {
        M737_AnimFnCall(&f, *first);
    }
    return f;
}

#pragma dont_inline off
/* Resources dtor. */
M737RES *fn_1_4028(M737RES *thisP, s16 del)
{
    /* stack objects, highest slot first */
    M737ANIMFN ret;
    M737ANIMFN f;
    M737ANIMFN kill;
    void *volatile d3;
    ANIMDATA **volatile e1;
    ANIMDATA **volatile e2;
    ANIMDATA **volatile b1;
    ANIMDATA **volatile b2;
    ANIMDATA **first;
    M737ANIMFN *kp;
    void **pde;
    void **pdb;
    void **p1;
    void **q1;
    void **p2;
    void **q2;
    void **p3;
    void **q3;
    ANIMDATA **last;
    ANIMDATA *a;
    void *d1;
    void *d2;

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1B8;
        kill.fn = HuSprAnimKill;
        kp = &kill;
        f.fn = kp->fn;
        pde = &thisP->anims.data;
        e1 = (ANIMDATA **)*pde + thisP->anims.count;
        e2 = e1;
        last = e2;
        pdb = &thisP->anims.data;
        b1 = (ANIMDATA **)*pdb;
        b2 = b1;
        first = b2;
        for (; first != last; first++) {
            a = *first;
            f.fn(a);
        }
        ret.fn = f.fn;
        fn_1_58D0(&thisP->v14);
        fn_1_58D0(&thisP->v20);
        if (&thisP->p2C != 0) {
            fn_1_FE00(thisP->p2C, 1);
        }
        if (&thisP->v20 != 0) {
            if (&thisP->v20 != 0) {
                if (&thisP->v20 != 0) {
                    p1 = &thisP->v20.data;
                    if (*p1 != 0) {
                        q1 = &thisP->v20.data;
                        d1 = *q1;
                        fn_1_1812C(d1);
                    }
                }
            }
        }
        if (&thisP->v14 != 0) {
            if (&thisP->v14 != 0) {
                if (&thisP->v14 != 0) {
                    p2 = &thisP->v14.data;
                    if (*p2 != 0) {
                        q2 = &thisP->v14.data;
                        d2 = *q2;
                        fn_1_1812C(d2);
                    }
                }
            }
        }
        if (&thisP->anims != 0) {
            if (&thisP->anims != 0) {
                if (&thisP->anims != 0) {
                    p3 = &thisP->anims.data;
                    if (*p3 != 0) {
                        q3 = &thisP->anims.data;
                        d3 = *q3;
                        fn_1_1812C(d3);
                    }
                }
            }
        }
        fn_1_1C79C(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_14 = 0;
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Creates the camera object. */
void fn_1_4224(M737RES *thisP)
{
    void *obj = fn_1_1802C(0x98);

    if (obj != 0) {
        obj = fn_1_7D64(obj);
    }
}


#pragma dont_inline on
/* Creates the field object (bss_0). */
void fn_1_4268(M737RES *thisP)
{
    M737FIELD *obj = fn_1_1802C(sizeof(M737FIELD));

    if (obj != 0) {
        obj = fn_1_7690(obj);
    }
}


#pragma dont_inline on
/* Stage models, the shadow light and the collision map. */
void fn_1_42AC(M737RES *thisP)
{
    /* stack objects, highest slot first */
    Vec src;
    Vec dst;
    Vec dir;
    Vec pos;
    Vec up;
    M737MODELREC *stage;
    M737MODELREC *col;
    GXColor color;
    s16 ms;
    M737MODELREC *o1;
    M737MODELREC *o2;
    M737MODELREC *c;
    void **pd1;
    void **pd2;
    s32 *end1;
    s32 *end2;
    s16 m0;
    s16 m;

    Hu3DBGColorSet(0, 0, 0);
    o1 = fn_1_1802C(sizeof(M737MODELREC));
    if (o1 != 0) {
        o1 = fn_1_25984(o1, (0x730000 + 0));
    }
    stage = o1;
    o2 = fn_1_1802C(sizeof(M737MODELREC));
    if (o2 != 0) {
        o2 = fn_1_25984(o2, (0x730000 + 1));
    }
    col = o2;
    fn_1_262E8((M737MODEL *)stage, 0);
    fn_1_261C4(stage, 1);
    fn_1_261FC(stage, 3);
    fn_1_269B0(stage);
    fn_1_25E30(col, 1);
    pd1 = &thisP->v14.data;
    end1 = (s32 *)*pd1 + thisP->v14.count;
    fn_1_54BC((M737INTVEC *)&thisP->v14, end1, 1, (s32 *)&stage);
    pd2 = &thisP->v14.data;
    end2 = (s32 *)*pd2 + thisP->v14.count;
    fn_1_54BC((M737INTVEC *)&thisP->v14, end2, 1, (s32 *)&col);
    src = lbl_1_rodata_120;
    dst = lbl_1_rodata_12C;
    color = lbl_1_rodata_138;
    PSVECSubtract(&dst, &src, &dir);
    PSVECNormalize(&dir, &dir);
    Hu3DShadowMultiCreate(45.0f, 1.0f, 10000.0f, 3);
    PSVECScale(&dir, &pos, -3000.0f);
    PSVECAdd(&pos, &dst, &pos);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    Hu3DShadowMultiPosSet(&pos, &up, &dst, 3);
    Hu3DShadowMultiColSet(0, 0, 0x40, 3);
    Hu3DShadowMultiTPLvlSet(0.45f, 3);
    c = col;
    m0 = (s16)(s32)c->model;
    m = m0;
    ms = m;
    MgActorColMapInit(&ms, 1, 0x28);
}


#pragma dont_inline on
/* Creates the four players in team order. */
void fn_1_4530(M737RES *thisP)
{
    s32 order[4];
    s32 i;

    fn_1_12EE8(order);
    for (i = 0; i < 4; i++) {
        M737PLY *p = fn_1_1802C(sizeof(M737PLY));

        if (p != 0) {
            p = fn_1_8808(p, i, order);
        }
    }
}


/* fn_1_45A0: from m784DLL fn_1_6030 (same, 100.0%) */
#pragma dont_inline off
void fn_1_45A0(void *obj)
{
    fn_1_29878((s32)obj);
}


#pragma dont_inline off
/* Field setup: cell models, side decorations, 18 shuffled cells and the four goal objects. */
void fn_1_45C8(M737RES *thisP)
{
    /* stack objects, highest slot first */
    M737VEC4 gpos;
    M737VEC4 grot;
    Vec rot;
    Vec posA;
    Vec posB;
    M737INTVEC kinds;
    Vec posC;
    M737MODELREC *m1;
    M737MODELREC *volatile m2;
    M737MODELREC *volatile m3;
    s32 val;
    s32 volatile side;
    s32 volatile kind;
    M737INTVEC *volatile kv0;
    s32 volatile nn;
    s32 volatile t;
    void *volatile d;
    void **volatile pd;
    s32 *volatile end;
    M737MODELREC *volatile o2;
    void **volatile pdA;
    M737MODELREC **volatile pA;
    M737MODELREC **volatile pB;
    M737MODELREC *volatile o3;
    void **volatile pdB;
    M737MODELREC **volatile pC;
    M737MODELREC **volatile pD;
    s32 *volatile end4;
    s32 *volatile e0;
    s32 *volatile e1;
    s32 *volatile b0;
    s32 *volatile b1;
    s32 volatile r0v;
    s32 volatile rv;
    s32 *volatile kp0;
    s32 *volatile kp;
    void *volatile cell;
    void **volatile pdC;
    M737MODELREC **volatile mp0;
    M737MODELREC **volatile mp;
    void *volatile g;
    s32 *p;
    s32 i5;
    M737INTVEC *kv;
    s32 j;
    s32 k;
    s32 idx;
    s32 col;
    s32 i;
    s32 i4;
    s32 row;
    s32 n;
    s32 *last;
    s32 *q;
    M737MODELREC *o;
    f64 px;
    f64 py;
    f64 px2;
    f64 py2;

    for (i = 0; i < 6; i++) {
        o = fn_1_1802C(sizeof(M737MODELREC));
        if (o != 0) {
            o = fn_1_25984(o, (0x730000 + 0xC) + i);
        }
        m1 = o;
        fn_1_25E30(m1, 1);
        pd = &thisP->v20.data;
        end = (s32 *)*pd + thisP->v20.count;
        fn_1_54BC((M737INTVEC *)&thisP->v20, end, 1, (s32 *)&m1);
    }
    rot = lbl_1_rodata_154;
    for (j = 0; j < 8; j++) {
        o2 = fn_1_1802C(sizeof(M737MODELREC));
        if (o2 != 0) {
            pdA = &thisP->v20.data;
            pA = (M737MODELREC **)*pdA;
            pB = pA;
            o2 = fn_1_25C84(o2, *pB);
        }
        m2 = o2;
        px = ((j / 4 != 0) ? 120.00001f : -120.00001f) - 750.0f;
        py = 100.0f * (0.1f * (j % 4));
        posA.x = px;
        posA.y = py;
        posA.z = -300.0f;
        fn_1_25F50(m2, &posA);
        fn_1_25FE0(m2, &rot);
        fn_1_25E68(m2, 1);
    }
    for (k = 0; k < 8; k++) {
        o3 = fn_1_1802C(sizeof(M737MODELREC));
        if (o3 != 0) {
            pdB = &thisP->v20.data;
            pC = (M737MODELREC **)*pdB;
            pD = pC;
            o3 = fn_1_25C84(o3, *pD);
        }
        m3 = o3;
        px2 = 750.0f + ((k / 4 != 0) ? 120.00001f : -120.00001f);
        py2 = 100.0f * (0.1f * (k % 4));
        posB.x = px2;
        posB.y = py2;
        posB.z = -300.0f;
        fn_1_25F50(m3, &posB);
        fn_1_25FE0(m3, &rot);
        fn_1_25E68(m3, 1);
    }
    kv0 = &kinds;
    kv = kv0;
    kv->unk0 = 0;
    kv->count = 0;
    kv->data = 0;
    for (i4 = 0; i4 < M737_CELL_NUM; i4++) {
        val = i4 % 6;
        end4 = kinds.data + kinds.count;
        fn_1_54BC(&kinds, end4, 1, &val);
    }
    e0 = kinds.data + kinds.count;
    e1 = e0;
    last = e1;
    b0 = kinds.data;
    b1 = b0;
    p = b1;
    n = last - p;
    if (n > 1) {
        for (last--; p < last; n--) {
            nn = n;
            r0v = fn_1_29878(nn);
            rv = r0v;
            q = p + rv;
            t = *p;
            *p = *q;
            *q = t;
            p++;
        }
    }
    idx = 0;
    for (side = 0; side < 2; side++) {
        for (row = 0; row < 3; row++) {
            for (col = 0; col < 3; col++) {
                if (idx < 9) {
                    posC.x = 100.0f * (2.2f * col) - 550.0f;
                } else {
                    posC.x = 550.0f - 100.0f * (2.2f * col);
                }
                posC.y = 0.0f;
                posC.z = 160.0f + 100.0f * (2.6f * row);
                kp0 = kinds.data + idx;
                kp = kp0;
                kind = *kp;
                cell = fn_1_1802C(0x94);
                if (cell != 0) {
                    pdC = &thisP->v20.data;
                    mp0 = (M737MODELREC **)*pdC + kind;
                    mp = mp0;
                    cell = fn_1_11760(cell, *mp, idx, kind, &posC);
                }
                idx++;
            }
        }
    }
    gpos = *(M737VEC4 *)lbl_1_rodata_160;
    grot = *(M737VEC4 *)lbl_1_rodata_190;
    for (i5 = 0; i5 < 4; i5++) {
        g = fn_1_1802C(0x60);
        if (g != 0) {
            g = fn_1_62CC(g, i5, (0x730000 + 3), &gpos.v[i5], &grot.v[i5]);
        }
    }
    if (kinds.data != 0) {
        d = kinds.data;
        fn_1_1812C(d);
    }
}


/* fn_1_4DD0: from m784DLL fn_1_46BC (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_4DD0(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1812C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_4E64: from m784DLL fn_1_4750 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_4E64(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline off
/* Screen-copy object and the two bubble columns. */
/* vector<ANIMDATA *>::operator[]. */
static inline ANIMDATA **M737_ResAnim(M737VEC *v, s32 i)
{
    void **pd = &v->data;

    return (ANIMDATA **)*pd + i;
}

void fn_1_4EF0(M737RES *thisP)
{
    M737SHADOW *sh;
    Vec pos[2];
    s32 i;

    sh = fn_1_1802C(sizeof(M737SHADOW));
    if (sh != 0) {
        sh = fn_1_17C8(sh);
    }
    *(M737VEC2 *)pos = *(M737VEC2 *)lbl_1_rodata_1F0;
    for (i = 0; i < 2; i++) {
        M737DUST *b = fn_1_1802C(sizeof(M737DUST));

        if (b != 0) {
            b = fn_1_2A50(b, *M737_ResAnim(&thisP->anims, 3), &pos[i]);
        }
    }
}


/* fn_1_4FD0: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline off
void fn_1_4FD0(M737RES *thisP)
{
}


#pragma dont_inline on
/* Replaces p2C with a new score display object. */
void fn_1_4FD4(M737RES *thisP)
{
    void *o = fn_1_1802C(8);
    void *n;

    if (o != 0) {
        o = fn_1_FC0C(o);
    }
    n = o;
    if (thisP->p2C != n) {
        fn_1_FE00(thisP->p2C, 1);
        thisP->p2C = n;
    }
}


#pragma dont_inline on
/* Resources listener: key 0 is ignored, key 2 spawns effects. */
void fn_1_504C(M737RES *thisP, M737EVMSG *msg)
{
    switch (msg->key) {
        case 0:
            fn_1_50C4(thisP, msg);
            break;
        case 1:
            break;
        case 2:
            fn_1_50C8(thisP, msg);
            break;
    }
}


#pragma dont_inline off
void fn_1_50C4(M737RES *thisP, M737EVMSG *msg)
{
}


#pragma dont_inline off
/* Key 2: b = 0 spawns a dust burst, b = 2 a fire burst at the Vec in c. */
void fn_1_50C8(M737RES *thisP, M737EVMSG *msg)
{
    M737DUST *o0;
    M737DUST *o2;
    void **pd0;
    ANIMDATA **a0;
    void **pd2;
    ANIMDATA **a2;
    Vec *pos0;
    Vec *pos2;
    ANIMDATA **r0;
    ANIMDATA **r2;

    switch (msg->b) {
        case 0:
            pos0 = (Vec *)msg->c;
            o0 = fn_1_1802C(sizeof(M737DUST));
            if (o0 != 0) {
                pd0 = &thisP->anims.data;
                r0 = (ANIMDATA **)*pd0 + 3;
                a0 = r0;
                o0 = fn_1_1CDC(o0, *a0, pos0);
            }
            (void)o0; /* the value of the new expression is discarded */
            break;
        case 1:
            break;
        case 2:
            pos2 = (Vec *)msg->c;
            o2 = fn_1_1802C(sizeof(M737DUST));
            if (o2 != 0) {
                pd2 = &thisP->anims.data;
                r2 = (ANIMDATA **)*pd2 + 2;
                a2 = r2;
                o2 = fn_1_3414(o2, *a2, pos2);
            }
            (void)o2;
            break;
    }
}


/* fn_1_51A0: from m782DLL fn_1_2240 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_51A0(void **p, s16 del)
{
    if (p != 0) {
        fn_1_FE00(*p, 1);
        if (del > 0) {
            fn_1_1812C(p);
        }
    }
    return p;
}


/* fn_1_51F8: from m784DLL fn_1_46BC (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_51F8(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1812C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_528C: from m784DLL fn_1_4750 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_528C(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_5318: from m784DLL fn_1_46BC (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_5318(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1812C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_53AC: from m784DLL fn_1_4750 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_53AC(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_5438: from m784DLL fn_1_4B10 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_5438(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1812C(d);
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_54BC: from m784DLL VecInsert (ops, 67.7%) */
#pragma dont_inline off
void fn_1_54BC(M737INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M737INTVEC *volatile av;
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
        M737INTVEC *volatile vt = vec;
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
        M737INTVEC *volatile cv = vec;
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
        M737INTVEC *volatile ca = vec;
        M737INTVEC *volatile cb;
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
        M737INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = fn_1_1802C(cap * 4);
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
        fn_1_1812C(old);
    }
    vec->count = newCount;
    {
        M737INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}


/* fn_1_5874: from m784DLL fn_1_1D1E4 (same, 100.0%) */
#pragma dont_inline off
void *fn_1_5874(void *obj, s16 del)
{
    if (obj != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            fn_1_1812C(obj);
        }
    }
    return obj;
}


/* fn_1_58D0: from m782DLL fn_1_1AFC (same, 98.7%) */
#pragma dont_inline off
void fn_1_58D0(M737VEC *v)
{
    void **it;
    void **end;

    it = M737Vec_Begin(v);
    end = M737Vec_End(v);
    (void)v; // MATCH HACK

    while (it != end) {
        void *p = *it;

        it++;
        if (p != 0) {
            if (p != 0) {
                fn_1_25DE8(p, -1);
            }
            (void)p; // MATCH HACK
            (void)p;
            fn_1_1812C(p);
        }
    }
    v->count = 0;
}


#pragma dont_inline on
/* Game ctor: shell, game thread, holder (hub, registry, resources), RNG seed and camera ranges. */
M737GAMEOBJ *fn_1_596C(M737GAMEOBJ *thisP)
{
    M737HOLDER *t;
    M737HOLDER *h;
    M737HOLDER *st;
    M737HOLDER *t2;

    fn_1_24D30(&thisP->shell);
    fn_1_2C6D0(thisP->thread, 0x10000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_200;
    *(void **)thisP->thread = lbl_1_data_200 + 6;
    h = fn_1_1802C(sizeof(M737HOLDER));
    if (h != 0) {
        t = h;
        fn_1_1C054(t);
        fn_1_21DFC(t->reg);
        fn_1_3DC4(&t->res);
        t2 = t;
        h = t2;
    }
    st = h;
    thisP->state = st;
    fn_1_29820(OSGetTick());
    fn_1_14008(2, 0x30, 0x50, 1.2f);
    fn_1_14008(1, 0x30, 0x50, 1.2f);
    fn_1_13FD8(0x68, 0x7F, 3000.0f, 1.0f);
    return thisP;
}


/* fn_1_5A74: from m702DLL Game_dtor (ops, 100.0%) */
#pragma dont_inline on
M737GAMEOBJ *fn_1_5A74(M737GAMEOBJ *thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_200;
        *(void **)thisP->thread = (u8 *)lbl_1_data_200 + 0x18;
        if (&thisP->state != 0) {
            holder = thisP->state;
            if (holder != 0) {
                fn_1_4028((M737RES *)(holder + 0x34), -1);
                fn_1_21F0C((MGTIMER **)(holder + 0x4), -1);
                fn_1_1C128((M737REG *)holder, -1);
                fn_1_1812C(holder);
            }
        }
        fn_1_2C74C(thisP->thread, 0);
        fn_1_24DB4(&thisP->shell, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Game setup (vtbl slot 3): builds everything off the resources object, then the scene. */
void fn_1_5B40(M737GAMEOBJ *thisP)
{
    M737RES *r0 = lbl_1_bss_14;
    M737RES *r1 = r0;
    M737RES *res = r1;
    void *scene;

    fn_1_4224(res);
    fn_1_4268(res);
    fn_1_42AC(res);
    fn_1_45C8(res);
    fn_1_4530(res);
    fn_1_4EF0(res);
    fn_1_4FD0(res);
    fn_1_4FD4(res);
    scene = fn_1_1802C(sizeof(M737SCENE));
    if (scene != 0) {
        scene = fn_1_C5C8(scene);
    }
}


#pragma dont_inline on
/* Per-frame update (vtbl slot 4). */
void fn_1_5BF0(M737GAMEOBJ *thisP)
{
    fn_1_2C7F8((struct CThread_s *)thisP->thread, 0);
    fn_1_1C22C();
    fn_1_223C0();
    MgActorExec();
}


#pragma dont_inline on
/* Game thread: intro, play until the scene reports the end, show the winning team, exit. */
void fn_1_5C2C(M737GAMEOBJ *thisP)
{
    /* stack objects, highest slot first */
    M737VEC objs;
    s32 win;
    s32 volatile cnt;
    void *volatile o;
    M737VEC *volatile vp0;
    M737SCENE *volatile s0;
    M737SCENE *volatile s1;
    s32 volatile cnt0;
    void **volatile pp0;
    struct {
        u8 v;
    } w; // MATCH HACK
    s32 t;
    M737VEC *vp;
    s32 i5;
    u8 *th1;
    u8 *th2;
    s32 i1;
    s32 i2;
    s32 i3;
    s32 i4;
    s32 n;
    M737SCENE *scene;
    s32 jid;
    void **pp;
    s32 bgm;

    fn_1_2564C();
    fn_1_1CBA0(0, 0, 0.0f);
    for (i1 = 0; i1 < fn_1_626C(0.5); i1++) {
        fn_1_2C87C(thisP->thread, 0);
    }
    fn_1_1CBA0(0, 1, 0.0f);
    for (i2 = 0; i2 < fn_1_626C(2.5); i2++) {
        fn_1_2C87C(thisP->thread, 0);
    }
    fn_1_1CBA0(0, 2, 0.0f);
    for (i3 = 0; i3 < fn_1_626C(1.0); i3++) {
        fn_1_2C87C(thisP->thread, 0);
    }
    bgm = HuAudBGMPlay(0x33);
    fn_1_252B0();
    fn_1_1CBA0(0, 3, 0.0f);
    while (!fn_1_25370()) {
        fn_1_2C87C(thisP->thread, 0);
    }
    fn_1_1CBA0(0, 7, 0.0f);
    while (!fn_1_6150(thisP)) {
        fn_1_2C87C(thisP->thread, 0);
    }
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_1CBA0(0, 8, 0.0f);
    fn_1_25310();
    for (i4 = 0; i4 < fn_1_6280(2); i4++) {
        fn_1_2C87C(thisP->thread, 0);
    }
    while (!fn_1_6190(thisP)) {
        fn_1_2C87C(thisP->thread, 0);
    }
    s0 = lbl_1_bss_2C;
    s1 = s0;
    scene = s1;
    n = 0;
    win = -1;
    for (t = 0; t < 2; t++) {
        w.v = scene->won[t];
        if (w.v == 1) {
            n++;
            win = t;
        }
    }
    if (n == 0) {
        win = -1;
    }
    th1 = (u8 *)thisP;
    if (th1 != 0) {
        th1 += 0x30;
    }
    fn_1_256CC(th1);
    fn_1_1CBA0(0, 9, 0.0f);
    th2 = (u8 *)thisP;
    if (th2 != 0) {
        th2 += 0x30;
    }
    fn_1_2572C(th2);
    if (win != -1) {
        jid = 0x68;
    } else {
        jid = 0x6A;
    }
    HuAudJinglePlay((s16)jid);
    fn_1_1C8DC(0, 10, &win, 0.0f);
    vp0 = &objs;
    vp = vp0;
    vp->unk0 = 0;
    vp->count = 0;
    vp->data = 0;
    fn_1_22900(5, &objs);
    cnt0 = objs.count;
    cnt = cnt0;
    for (i5 = 0; i5 < cnt; i5++) {
        pp0 = (void **)objs.data + i5;
        pp = pp0;
        o = *pp;
        fn_1_6BA8(o, win, 1);
    }
    fn_1_253EC();
    while (!fn_1_25370()) {
        fn_1_2C87C(thisP->thread, 0);
    }
    fn_1_256A4();
    while (1) {
        fn_1_2C87C(thisP->thread, -1);
    }
}


/* fn_1_6030: from m784DLL fn_1_46BC (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_6030(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1812C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_60C4: from m784DLL fn_1_4750 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_60C4(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* TRUE once the round is over. */
u8 fn_1_6150(M737GAMEOBJ *thisP)
{
    M737SCENE *s0 = lbl_1_bss_2C;
    M737SCENE *s1 = s0;
    M737SCENE *scene = s1;

    return scene->over;
}


/* fn_1_618C: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline off
void fn_1_618C(void)
{
}


#pragma dont_inline on
/* TRUE once the result display finished. */
u8 fn_1_6190(M737GAMEOBJ *thisP)
{
    M737SCENE *s0 = lbl_1_bss_2C;
    M737SCENE *s1 = s0;
    M737SCENE *scene = s1;

    if (scene->shown == 0) {
        return 0;
    }
    return 1;
}


/* fn_1_61E0: from m784DLL fn_1_5EB8 (same, 100.0%) */
#pragma dont_inline off
u8 **fn_1_61E0(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_4028((M737RES *)(holder + 0x34), -1);
            fn_1_21F0C(holder + 4, -1);
            fn_1_1C128(holder, -1);
            fn_1_1812C(holder);
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_626C: from m784DLL SecToFramesF (ops, 100.0%) */
#pragma dont_inline on
f64 fn_1_626C(f64 sec)
{
    return 60.0 * sec;
}


/* fn_1_6280: from m784DLL SecToFrames (same, 100.0%) */
#pragma dont_inline on
s32 fn_1_6280(s32 sec)
{
    return sec * 60;
}


/* fn_1_6288: from m781DLL fn_1_2C38 (ops, 100.0%) */
void fn_1_6288(void)
{
    lbl_1_bss_20 = 120;
    lbl_1_bss_24 = 210;
    lbl_1_bss_28 = 210;
}


/* fn_1_62BC: from m784DLL fn_1_6010 (same, 100.0%) */
#pragma dont_inline off
asm void fn_1_62BC(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_5C2C
}


/* fn_1_62C4: from m784DLL fn_1_6010 (same, 100.0%) */
#pragma dont_inline off
asm void fn_1_62C4(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_5A74
}


#pragma dont_inline off
/* Mascot ctor: model plus mirrored copy at pos/rot; listens for events 1, 3, 8 and 10. */
M737MASCOT *fn_1_62CC(M737MASCOT *thisP, s32 idx, s32 dataNum, Vec *pos, Vec *rot)
{
    /* stack objects, highest slot first */
    Vec sA;
    Vec sB;
    Vec sC;
    M737BOUND bd0;
    M737PTMF c0;
    M737PTMF a0;
    M737BOUND bd1;
    M737PTMF c1;
    M737PTMF a1;
    M737BOUND bd2;
    M737PTMF c2;
    M737PTMF a2;
    M737BOUND bd3;
    M737PTMF c3;
    M737PTMF a3;
    M737CHAR *m;
    M737CHAR *o;
    M737BOUND *p10;
    M737BOUND *p11;
    M737BOUND *p12;
    M737BOUND *p13;
    M737PTMF *pc0;
    M737BOUND *p20;
    M737BOUND *p30;
    M737PTMF *pc1;
    M737BOUND *p21;
    M737BOUND *p31;
    M737PTMF *pc2;
    M737BOUND *p22;
    M737BOUND *p32;
    M737PTMF *pc3;
    M737BOUND *p23;
    M737BOUND *p33;

    fn_1_21CB4(&thisP->base, 5);
    fn_1_27524(&thisP->chr, dataNum);
    thisP->base.vtbl = lbl_1_data_2FC;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->mot = -1;
    thisP->time = 0.0f;
    thisP->done = 0;
    fn_1_20FE4(&thisP->bcast, 0);
    a0 = *(M737PTMF *)&lbl_1_data_230;
    M737PtmfSet(&c0, a0);
    pc0 = &c0;
    bd0.mfn = c0;
    p10 = &bd0;
    bd0.obj = thisP;
    p20 = &bd0;
    p30 = &bd0;
    (void)pc0, (void)p10, (void)p10, (void)p20; // MATCH HACK
    fn_1_7528(&thisP->bcast, p30, 1);
    a1 = *(M737PTMF *)&lbl_1_data_23C;
    M737PtmfSet(&c1, a1);
    pc1 = &c1;
    bd1.mfn = c1;
    p11 = &bd1;
    bd1.obj = thisP;
    p21 = &bd1;
    p31 = &bd1;
    (void)pc1, (void)p11, (void)p11, (void)p21; // MATCH HACK
    fn_1_7528(&thisP->bcast, p31, 3);
    a2 = *(M737PTMF *)&lbl_1_data_248;
    M737PtmfSet(&c2, a2);
    pc2 = &c2;
    bd2.mfn = c2;
    p12 = &bd2;
    bd2.obj = thisP;
    p22 = &bd2;
    p32 = &bd2;
    (void)pc2, (void)p12, (void)p12, (void)p22; // MATCH HACK
    fn_1_7528(&thisP->bcast, p32, 8);
    a3 = *(M737PTMF *)&lbl_1_data_254;
    M737PtmfSet(&c3, a3);
    pc3 = &c3;
    bd3.mfn = c3;
    p13 = &bd3;
    bd3.obj = thisP;
    p23 = &bd3;
    p33 = &bd3;
    (void)pc3, (void)p13, (void)p13, (void)p23; // MATCH HACK
    fn_1_7528(&thisP->bcast, p33, 10);
    fn_1_261C4(&thisP->chr.m, 0);
    fn_1_25F50(&thisP->chr.m, &thisP->pos);
    fn_1_25FE0(&thisP->chr.m, &thisP->rot);
    fn_1_261FC(&thisP->chr.m, 2);
    fn_1_277DC(&thisP->chr, lbl_1_rodata_240, 4);
    sA = lbl_1_rodata_250;
    sB = lbl_1_rodata_25C;
    sC = lbl_1_rodata_268;
    o = fn_1_1802C(sizeof(M737CHAR));
    if (o != 0) {
        o = fn_1_27524(o, dataNum);
    }
    m = o;
    fn_1_261C4(&m->m, 0);
    fn_1_25F50(&m->m, &thisP->pos);
    fn_1_25FE0(&m->m, &thisP->rot);
    if (idx & 1) {
        fn_1_260FC(&m->m, &sA);
        fn_1_25E30(&m->m, 0x800000);
    } else {
        fn_1_260FC(&thisP->chr.m, &sB);
        fn_1_25E30(&thisP->chr.m, 0x800000);
        fn_1_260FC(&m->m, &sC);
    }
    fn_1_261FC(&m->m, 2);
    fn_1_277DC(m, lbl_1_rodata_240, 4);
    thisP->mirror = m;
    fn_1_278A0(&thisP->chr, M737_MOT_IDLE, 0);
    fn_1_278A0(thisP->mirror, M737_MOT_IDLE, 0);
    thisP->mot = M737_MOT_IDLE;
    M737_SET_CB(thisP->state, lbl_1_data_260);
    return thisP;
}


#pragma dont_inline off
/* Play motion key on both models (loop when loop != 0); the lose motion runs at 0.26 speed. */
void fn_1_67A8(M737MASCOT *thisP, u32 key, u8 loop)
{
    if (thisP->mot != key) {
        fn_1_27994(&thisP->chr, key, 8.0f, 0.0f, !loop ? 0 : 0x40000001);
        fn_1_27994(thisP->mirror, key, 8.0f, 0.0f, !loop ? 0 : 0x40000001);
        if (key == M737_MOT_LOSE) {
            fn_1_26F8C(&thisP->chr.m, 0.26f, 1);
            fn_1_26F8C(&thisP->mirror->m, 0.26f, 1);
        }
        thisP->mot = key;
    }
}


#pragma dont_inline on
/* Mascot dtor. */
M737MASCOT *fn_1_68B4(M737MASCOT *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_2FC;
        fn_1_276B4(thisP->mirror, 1);
        fn_1_21078(&thisP->bcast, -1);
        fn_1_276B4(&thisP->chr, 0);
        fn_1_21D90(&thisP->base, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Mascot update: run the state. */
void fn_1_693C(register M737MASCOT *thisP)
{
    if (fn_1_17EE4(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x4C
            bl __ptmf_scall
            nop
        }
    }
}


#pragma dont_inline off
/* State: finished. */
void fn_1_6984(M737MASCOT *thisP)
{
    thisP->done = 1;
}


#pragma dont_inline off
/* State: after the lose motion has played 30 frames' worth, go idle. */
void fn_1_6990(M737MASCOT *thisP)
{
    thisP->frame += 0.26f;
    if (!(thisP->frame < 30.0f)) {
        fn_1_67A8(thisP, M737_MOT_IDLE, 1);
        M737_SET_CB(thisP->state, lbl_1_data_26C);
    }
}


#pragma dont_inline off
/* State: after 102 frames of the win motion, go idle. */
void fn_1_6A9C(M737MASCOT *thisP)
{
    thisP->frame += 1.0f;
    if (!(thisP->frame < 102.0f)) {
        fn_1_67A8(thisP, M737_MOT_IDLE, 1);
        M737_SET_CB(thisP->state, lbl_1_data_278);
    }
}


#pragma dont_inline off
/* Result reaction: win = winning team (-1 draw). Mascots on the winning side (team 0 left, x < 0) cheer.
   When noState is set only the motion changes. */
void fn_1_6BA8(M737MASCOT *thisP, s32 win, u8 noState)
{
    thisP->done = 0;
    thisP->frame = 0.0f;
    if (win == -1) {
        fn_1_67A8(thisP, M737_MOT_LOSE, 1);
        if (!noState) {
            M737_SET_CB(thisP->state, lbl_1_data_284);
        }
        return;
    } else if (win == 0) {
        if (thisP->pos.x < 0.0f) {
            fn_1_67A8(thisP, M737_MOT_WIN, 1);
            if (!noState) {
                M737_SET_CB(thisP->state, lbl_1_data_290);
            }
        } else {
            fn_1_67A8(thisP, M737_MOT_LOSE, 1);
            if (!noState) {
                M737_SET_CB(thisP->state, lbl_1_data_29C);
            }
        }
    } else {
        if (thisP->pos.x > 0.0f) {
            fn_1_67A8(thisP, M737_MOT_WIN, 1);
            if (!noState) {
                M737_SET_CB(thisP->state, lbl_1_data_2A8);
            }
        } else {
            fn_1_67A8(thisP, M737_MOT_LOSE, 1);
            if (!noState) {
                M737_SET_CB(thisP->state, lbl_1_data_2B4);
            }
        }
    }
}


#pragma dont_inline off
/* State: cheer for 2 seconds, then idle. */
void fn_1_70A0(M737MASCOT *thisP)
{
    thisP->time += 1.0 / 60.0;
    if (!(thisP->time < 2.0f)) {
        fn_1_67A8(thisP, M737_MOT_IDLE, 1);
        M737_SET_CB(thisP->state, lbl_1_data_2C0);
    }
}


#pragma dont_inline off
/* Event 1: cheer. */
void fn_1_71B0(M737MASCOT *thisP)
{
    fn_1_67A8(thisP, M737_MOT_CHEER, 1);
    M737_SET_CB(thisP->state, lbl_1_data_2CC);
}


#pragma dont_inline off
/* Event 3: idle. */
void fn_1_728C(M737MASCOT *thisP)
{
    fn_1_67A8(thisP, M737_MOT_IDLE, 1);
    M737_SET_CB(thisP->state, lbl_1_data_2D8);
}


#pragma dont_inline off
/* Event 8: idle. */
void fn_1_7368(M737MASCOT *thisP)
{
    fn_1_67A8(thisP, M737_MOT_IDLE, 1);
    M737_SET_CB(thisP->state, lbl_1_data_2E4);
}


#pragma dont_inline off
/* Event 10 (results): play the win motion. */
void fn_1_7444(M737MASCOT *thisP)
{
    thisP->done = 0;
    fn_1_67A8(thisP, M737_MOT_WIN, 1);
    M737_SET_CB(thisP->state, lbl_1_data_2F0);
}


/* fn_1_7528: from m782DLL fn_1_39A8 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_7528(M737BCAST *b, M737BOUND *bound, s32 key)
{
    M737FUNCTOR *f = fn_1_1802C(sizeof(M737FUNCTOR));

    if (f != 0) {
        M737FUNCTOR *g = f;
        M737FUNCTOR *h;

        g->vtbl = (void *)&lbl_1_data_F4;
        g->vtbl = (void *)&lbl_1_data_30C;
        g->bound.mfn = bound->mfn;
        g->bound.obj = bound->obj;
        h = g;
        f = h;
    }
    fn_1_211B8(b, f, key);
}


/* fn_1_75D8: from m782DLL fn_1_DC (ops, 100.0%) */
#pragma dont_inline on
M737CTL *fn_1_75D8(M737CTL *ctl, s16 del)
{
    if (ctl != 0) {
        ctl->vtbl = (void *)&lbl_1_data_30C;
        if (ctl != 0) {
            ctl->vtbl = (void *)&lbl_1_data_F4;
        }
        if (del > 0) {
            fn_1_1812C(ctl);
        }
    }
    return ctl;
}


/* fn_1_7644: from m782DLL fn_1_7790 (same, 100.0%) */
#pragma dont_inline on
void fn_1_7644(register M737FUNCTOR *fp, register void *ap)
{
    register M737FUNCTOR *f = fp;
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


#pragma dont_inline on
/* Field ctor (type 8): publishes itself in bss_0 and clears all cells. */
M737FIELD *fn_1_7690(M737FIELD *thisP)
{
    s32 i;
    s32 j;
    s32 k;

    fn_1_21CB4(&thisP->base, 8);
    {
        u8 *iface = (u8 *)&thisP->cur;

        if (iface != 0) {
            iface -= 0x10;
        }
        lbl_1_bss_0 = (M737FIELD *)iface;
    }
    thisP->base.vtbl = lbl_1_data_338;
    thisP->cur = -1;
    for (i = 0; i < 4; i++) {
        thisP->flag[i] = 0;
        thisP->team[i] = 0;
        thisP->hold[i] = -1;
        thisP->target[i] = -1;
    }
    for (j = 0; j < M737_CELL_NUM; j++) {
        thisP->cellPos[j].x = 0.0f;
        ((f32 *)&thisP->cellPos[j])[1] = 0.0f;
        ((f32 *)&thisP->cellPos[j])[2] = 0.0f;
        thisP->cellOwner[j] = -1;
        thisP->cellOpen[j] = 1;
    }
    for (k = 0; k < 2; k++) {
        thisP->score[k] = 0;
    }
    return thisP;
}


#pragma dont_inline on
/* Field dtor. */
M737FIELD *fn_1_77F4(M737FIELD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_338;
        if (&thisP->cur != 0) {
            lbl_1_bss_0 = 0;
        }
        fn_1_21D90(&thisP->base, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_7874: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline on
void fn_1_7874(void)
{
}


#pragma dont_inline on
void fn_1_7878(M737FIELD *thisP, s32 cur)
{
    thisP->cur = cur;
}


#pragma dont_inline on
s32 fn_1_7880(M737FIELD *thisP)
{
    return thisP->cur;
}


#pragma dont_inline on
void fn_1_7888(M737FIELD *thisP, s32 team)
{
    thisP->score[team]++;
}


#pragma dont_inline on
void fn_1_78A0(M737FIELD *thisP)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        thisP->score[i] = 0;
    }
}


#pragma dont_inline on
s32 fn_1_78D8(M737FIELD *thisP, s32 team)
{
    return thisP->score[team];
}


#pragma dont_inline on
void fn_1_78E8(M737FIELD *thisP, s32 pno, M737PLY *player)
{
    thisP->players[pno] = player;
}


#pragma dont_inline on
M737PLY *fn_1_78F8(M737FIELD *thisP, s32 pno)
{
    return thisP->players[pno];
}


#pragma dont_inline on
void fn_1_7908(M737FIELD *thisP, s32 pno, s32 flag)
{
    thisP->flag[pno] = flag;
}


#pragma dont_inline on
u8 fn_1_7918(M737FIELD *thisP, s32 pno)
{
    return thisP->flag[pno];
}


#pragma dont_inline on
void fn_1_7924(M737FIELD *thisP, s32 pno, s32 team)
{
    thisP->team[pno] = team;
}


#pragma dont_inline on
s32 fn_1_7934(M737FIELD *thisP, s32 pno)
{
    return thisP->team[pno];
}


#pragma dont_inline on
void fn_1_7944(M737FIELD *thisP, s32 pno, s32 slot)
{
    thisP->slot[pno] = slot;
}


#pragma dont_inline on
s32 fn_1_7954(M737FIELD *thisP, s32 pno)
{
    return thisP->slot[pno];
}


#pragma dont_inline on
void fn_1_7964(M737FIELD *thisP, s32 pno, s32 cell)
{
    thisP->hold[pno] = cell;
}


#pragma dont_inline on
s32 fn_1_7974(M737FIELD *thisP, s32 pno)
{
    return thisP->hold[pno];
}


#pragma dont_inline on
void fn_1_7984(M737FIELD *thisP, s32 pno, s32 cell)
{
    thisP->target[pno] = cell;
}


#pragma dont_inline on
s32 fn_1_7994(M737FIELD *thisP, s32 pno)
{
    return thisP->target[pno];
}


#pragma dont_inline on
void fn_1_79A4(M737FIELD *thisP)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        thisP->hold[i] = -1;
    }
}


#pragma dont_inline on
void fn_1_79DC(M737FIELD *thisP, s32 cell, Vec *pos)
{
    thisP->cellPos[cell].x = pos->x;
    ((f32 *)&thisP->cellPos[cell])[1] = pos->y;
    ((f32 *)&thisP->cellPos[cell])[2] = pos->z;
}


#pragma dont_inline on
void fn_1_7A18(Vec *out, M737FIELD *thisP, s32 cell)
{
    *out = thisP->cellPos[cell];
}


#pragma dont_inline on
void fn_1_7A40(M737FIELD *thisP, s32 cell, s32 owner)
{
    thisP->cellOwner[cell] = owner;
}


#pragma dont_inline on
s32 fn_1_7A50(M737FIELD *thisP, s32 cell)
{
    return thisP->cellOwner[cell];
}


#pragma dont_inline on
void fn_1_7A60(M737FIELD *thisP, s32 cell, u8 open)
{
    thisP->cellOpen[cell] = open;
}


#pragma dont_inline on
u8 fn_1_7A6C(M737FIELD *thisP, s32 cell)
{
    return thisP->cellOpen[cell];
}


#pragma dont_inline on
/* Sort the free open cells into own / other / partner-owned lists for pno (optionally scanning backwards). */
void fn_1_7A78(M737FIELD *thisP, s32 pno, M737CELLS *out, u8 reverse)
{
    s32 mate = lbl_1_data_320[pno];
    M737CELLS *o = out;
    s32 i;

    o->own.num = 0;
    o->other.num = 0;
    o->mate.num = 0;
    for (i = 0; i < M737_CELL_NUM; i++) {
        s32 c = i;

        if (reverse == 1) {
            c = 17 - i;
        }
        if (thisP->cellOpen[c] == 1) {
            u8 held = 0;
            s32 k;

            for (k = 0; k < 4; k++) {
                s32 h = thisP->hold[k];

                if (h == c && h != -1) {
                    held = 1;
                }
            }
            if (held != 1) {
                if (thisP->cellOwner[c] != pno) {
                    o->other.cell[o->other.num] = c;
                    o->other.num++;
                    if (thisP->cellOwner[c] == mate) {
                        o->mate.cell[o->mate.num] = c;
                        o->mate.num++;
                    }
                } else {
                    o->own.cell[o->own.num] = c;
                    o->own.num++;
                }
            }
        }
    }
}


#pragma dont_inline on
/* TRUE if some player is standing on cell. */
u8 fn_1_7BD0(M737FIELD *thisP, s32 cell)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 h = thisP->hold[i];

        if (h == cell && h != -1 && cell != -1) {
            return 1;
        }
    }
    return 0;
}


/* fn_1_7C30: from m782DLL fn_1_7524 (same, 100.0%) */
#pragma dont_inline on
M737WHEEL *fn_1_7C30(M737WHEEL *w, s16 del)
{
    if (w != 0) {
        lbl_1_bss_0 = 0;
        if (del > 0) {
            fn_1_1812C(w);
        }
    }
    return w;
}


/* ObjectSetup: from m732DLL ObjectSetup (same, 100.0%) inl=None unknown:  */
void ObjectSetup(void)
{
    M737GAMEOBJ *game = fn_1_1802C(sizeof(M737GAMEOBJ));
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_596C(game);
    }
    shell = &game->shell;
    fn_1_24F40(shell);
}


/* fn_1_7CE4: from m784DLL fn_1_6FA8 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_7CE4(void)
{
    lbl_1_bss_38 = fn_1_6280(2);
    lbl_1_bss_3C = (s32)fn_1_626C(3.5);
    lbl_1_bss_40 = (s32)fn_1_626C(3.5);
}


#pragma dont_inline off
/* Camera ctor: sets up cameras 1 (scissored 320x240 view) and 2, copies camera 1's view and mirrors it. */
M737CAMOBJ *fn_1_7D64(M737CAMOBJ *thisP)
{
    Vec eye;
    Vec up;
    Vec tgt;
    Vec dir;
    Vec r;
    Vec n;
    M737BOUND bd;
    M737PTMF cm;
    M737PTMF am;
    M737CAMENT *e;
    HU3D_CAMERA *c;
    Vec *pa;
    Vec *pb;
    M737BOUND *p1;
    s16 m;
    Vec *pa0;
    Vec *pa1;
    Vec *pb0;
    Vec *pb1;
    M737PTMF *pc;
    M737BOUND *p2;
    M737BOUND *p3;

    fn_1_21CB4(&thisP->base, 8);
    thisP->base.vtbl = lbl_1_data_36C;
    fn_1_25984(&thisP->mdl, 0x730000);
    fn_1_20FE4(&thisP->bcast, 0);
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 80.0f, 1.0f, 3000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 320.0f, 240.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 320, 240);
    fn_1_19590(&thisP->mirror);
    Hu3DCameraCreate(2);
    Hu3DCameraViewportSet(2, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(2, 0, 0, 640, 480);
    fn_1_25E30(&thisP->mdl, 1);
    m = (s16)(s32)thisP->mdl.model;
    Hu3DModelCameraInfoSet(m, 2);
    fn_1_19590(&thisP->cam);
    c = &Hu3DCamera[1];
    e = &thisP->cam;
    (void)e; // MATCH HACK
    e->d.x = c->pos.x;
    e->d.y = c->pos.y;
    e->d.z = c->pos.z;
    pa0 = &e->d;
    pa1 = pa0;
    pa = pa1;
    e->a.x = pa->x;
    e->a.y = pa->y;
    e->a.z = pa->z;
    e->b.x = c->up.x;
    e->b.y = c->up.y;
    e->b.z = c->up.z;
    e->e.x = c->target.x;
    e->e.y = c->target.y;
    e->e.z = c->target.z;
    pb0 = &e->e;
    pb1 = pb0;
    pb = pb1;
    e->c.x = pb->x;
    e->c.y = pb->y;
    e->c.z = pb->z;
    fn_1_19748(&thisP->cam, 2);
    eye = lbl_1_rodata_2C0;
    up = lbl_1_rodata_2CC;
    PSVECSubtract(&e->e, &e->d, &dir);
    PSVECNormalize(&dir, &dir);
    n = lbl_1_rodata_2D8;
    C_VECReflect(&dir, &n, &r);
    PSVECAdd(&eye, &r, &tgt);
    thisP->mirror.pos.x = eye.x;
    thisP->mirror.pos.y = eye.y;
    thisP->mirror.pos.z = eye.z;
    thisP->mirror.up.x = up.x;
    thisP->mirror.up.y = up.y;
    thisP->mirror.up.z = up.z;
    thisP->mirror.target.x = tgt.x;
    thisP->mirror.target.y = tgt.y;
    thisP->mirror.target.z = tgt.z;
    fn_1_19748((M737CAMENT *)&thisP->mirror, 1);
    am = *(M737PTMF *)&lbl_1_data_348;
    M737PtmfSet(&cm, am);
    pc = &cm;
    bd.mfn = cm;
    p1 = &bd;
    bd.obj = thisP;
    p2 = &bd;
    p3 = &bd;
    (void)pc, (void)p1, (void)p1, (void)p2; // MATCH HACK
    fn_1_85D8(&thisP->bcast, p3, 9);
    M737_SET_CB(thisP->state, lbl_1_data_354);
    return thisP;
}


/* fn_1_8170: from m784DLL fn_1_14644 (same, 100.0%) */
#pragma dont_inline off
M737MODELREC *fn_1_8170(M737MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_25DE8((M737MODELREC *)r, -1);
        }
        if (del > 0) {
            fn_1_1812C(r);
        }
    }
    return r;
}


#pragma dont_inline on
/* Camera update: run the state, then apply camera 1. */
void fn_1_81D0(register M737CAMOBJ *thisP)
{
    if (fn_1_17EE4(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x8C
            bl __ptmf_scall
            nop
        }
    }
    fn_1_19748(&thisP->cam, 2);
}


/* fn_1_8224: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline off
void fn_1_8224(void)
{
}


#pragma dont_inline on
/* State: snap to the goal view. */
void fn_1_8228(M737CAMOBJ *thisP)
{
    fn_1_846C(thisP, 1.0f);
}


#pragma dont_inline on
/* Event 9 (results): move to the overview and re-aim the mirror camera. */
void fn_1_825C(M737CAMOBJ *thisP)
{
    Vec eye;
    Vec at;
    Vec eye2;
    Vec up2;
    Vec tgt;
    Vec dir;
    Vec r;
    Vec n;

    eye.x = 0.0f;
    eye.y = 1200.0f;
    eye.z = 900.0f;
    at.x = 0.0f;
    at.y = 200.0f;
    at.z = 150.0f;
    eye2 = lbl_1_rodata_308;
    up2 = lbl_1_rodata_314;
    PSVECSubtract(&at, &eye, &dir);
    PSVECNormalize(&dir, &dir);
    n = lbl_1_rodata_320;
    C_VECReflect(&dir, &n, &r);
    PSVECAdd(&eye2, &r, &tgt);
    thisP->mirror.pos.x = eye2.x;
    thisP->mirror.pos.y = eye2.y;
    thisP->mirror.pos.z = eye2.z;
    thisP->mirror.up.x = up2.x;
    thisP->mirror.up.y = up2.y;
    thisP->mirror.up.z = up2.z;
    thisP->mirror.target.x = tgt.x;
    thisP->mirror.target.y = tgt.y;
    thisP->mirror.target.z = tgt.z;
    fn_1_19748((M737CAMENT *)&thisP->mirror, 1);
    thisP->cam.d.x = 0.0f;
    thisP->cam.d.y = 900.0f;
    thisP->cam.d.z = 1300.0f;
    thisP->cam.e.x = 0.0f;
    thisP->cam.e.y = 200.0f;
    thisP->cam.e.z = 50.0f;
    M737_SET_CB(thisP->state, lbl_1_data_360);
}


#pragma dont_inline on
/* Move position and target a fraction t toward their goals. */
void fn_1_846C(M737CAMOBJ *thisP, f32 t)
{
    M737CAMENT *e = &thisP->cam;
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
/* Camera dtor. */
M737CAMOBJ *fn_1_8544(M737CAMOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_36C;
        fn_1_21078(&thisP->bcast, -1);
        if (&thisP->mdl != 0) {
            if (&thisP->mdl != 0) {
                fn_1_25DE8(&thisP->mdl, -1);
            }
        }
        fn_1_21D90(&thisP->base, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_85D8: from m782DLL fn_1_39A8 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_85D8(M737BCAST *b, M737BOUND *bound, s32 key)
{
    M737FUNCTOR *f = fn_1_1802C(sizeof(M737FUNCTOR));

    if (f != 0) {
        M737FUNCTOR *g = f;
        M737FUNCTOR *h;

        g->vtbl = (void *)&lbl_1_data_F4;
        g->vtbl = (void *)&lbl_1_data_37C;
        g->bound.mfn = bound->mfn;
        g->bound.obj = bound->obj;
        h = g;
        f = h;
    }
    fn_1_211B8(b, f, key);
}


/* fn_1_8688: from m782DLL fn_1_DC (ops, 100.0%) */
#pragma dont_inline on
M737CTL *fn_1_8688(M737CTL *ctl, s16 del)
{
    if (ctl != 0) {
        ctl->vtbl = (void *)&lbl_1_data_37C;
        if (ctl != 0) {
            ctl->vtbl = (void *)&lbl_1_data_F4;
        }
        if (del > 0) {
            fn_1_1812C(ctl);
        }
    }
    return ctl;
}


/* fn_1_86F4: from m782DLL fn_1_7790 (same, 100.0%) */
#pragma dont_inline on
void fn_1_86F4(register M737FUNCTOR *fp, register void *ap)
{
    register M737FUNCTOR *f = fp;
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


#pragma dont_inline off
/* New controller for player idx: COM (fn_1_380) or pad (fn_1_80). */
CTRLBASE *fn_1_8740(M737PLY *owner, s32 idx)
{
    if (GwPlayerConf[idx].iscom != 0) {
        COMCTRL *p = fn_1_1802C(sizeof(COMCTRL));

        if (p != 0) {
            p = fn_1_380(p, owner, GwPlayerConf[idx].dif);
        }
        return &p->base;
    } else {
        PADCTRL *p = fn_1_1802C(sizeof(PADCTRL));

        if (p != 0) {
            p = fn_1_80(p, owner);
        }
        return &p->base;
    }
}


#pragma dont_inline off
/* Player ctor: team/slot from the order list, event listeners, controller, MgPlayer and start position. */
#pragma cplusplus on
M737PLY *fn_1_8808(M737PLY *self, s32 pno, s32 *order)
{
    /* stack objects, highest slot first */
    M737VEC4 start;
    M737VEC *volatile v0;
    M737FIELD *volatile f0;
    M737FIELD *volatile f1;
    MGACTOR_PARAM param;
    M737BOUND bd0;
    M737PTMF c0;
    M737PTMF a0;
    M737BOUND bd1;
    M737PTMF c1;
    M737PTMF a1;
    M737BOUND bd2;
    M737PTMF c2;
    M737PTMF a2;
    M737BOUND bd3;
    M737PTMF c3;
    M737PTMF a3;
    M737BOUND bd4;
    M737PTMF c4;
    M737PTMF a4;
    M737BOUND bd5;
    M737PTMF c5;
    M737PTMF a5;
    M737BOUND bd6;
    M737PTMF c6;
    M737PTMF a6;
    Vec *sp;
    M737VEC *v;
    s32 slot;
    COMCTRL *pcom;
    PADCTRL *ppad;
    M737FIELD *field;
    CTRLBASE *old;
    CTRLBASE *c;
    CTRLBASE *ret;
    M737PTMF *pc0;
    M737BOUND *p10;
    M737BOUND *p20;
    M737BOUND *p30;
    M737PTMF *pc1;
    M737BOUND *p11;
    M737BOUND *p21;
    M737BOUND *p31;
    M737PTMF *pc2;
    M737BOUND *p12;
    M737BOUND *p22;
    M737BOUND *p32;
    M737PTMF *pc3;
    M737BOUND *p13;
    M737BOUND *p23;
    M737BOUND *p33;
    M737PTMF *pc4;
    M737BOUND *p14;
    M737BOUND *p24;
    M737BOUND *p34;
    M737PTMF *pc5;
    M737BOUND *p15;
    M737BOUND *p25;
    M737BOUND *p35;
    M737PTMF *pc6;
    M737BOUND *p16;
    M737BOUND *p26;
    M737BOUND *p36;

    fn_1_21CB4(&self->base, 2);
    self->base.vtbl = lbl_1_data_4C0;
    self->playerNo = pno;
    self->ctrl = 0;
    self->f48 = 0;
    self->bumps = 0;
    self->active = 1;
    self->f51 = 0;
    self->f54 = -1;
    self->f58 = 0;
    self->f59 = 0;
    fn_1_20FE4(&self->bcast, 0);
    self->f80 = -1;
    v0 = &self->vec84;
    v = v0;
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    start = lbl_1_rodata_348;
    for (slot = 0; slot < 4; slot++) {
        if (pno == order[slot]) {
            break;
        }
    }
    self->slot = slot;
    if (self->slot < 2) {
        self->team = 0;
    } else {
        self->team = 1;
    }
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    fn_1_7924(field, pno, self->team);
    fn_1_7944(field, pno, self->slot);
    sp = &start.v[self->slot];
    self->pos.x = sp->x;
    self->pos.y = sp->y;
    self->pos.z = sp->z;
    a0 = *(M737PTMF *)&lbl_1_data_394;
    M737PtmfSet(&c0, a0);
    pc0 = &c0;
    bd0.mfn = c0;
    p10 = &bd0;
    (void)p10->obj; // MATCH HACK
    bd0.obj = self;
    p20 = &bd0;
    p30 = &bd0;
    fn_1_C410(&self->bcast, p30, 2);
    a1 = *(M737PTMF *)&lbl_1_data_3A0;
    M737PtmfSet(&c1, a1);
    pc1 = &c1;
    bd1.mfn = c1;
    p11 = &bd1;
    (void)p11->obj; // MATCH HACK
    bd1.obj = self;
    p21 = &bd1;
    p31 = &bd1;
    fn_1_C410(&self->bcast, p31, 4);
    a2 = *(M737PTMF *)&lbl_1_data_3AC;
    M737PtmfSet(&c2, a2);
    pc2 = &c2;
    bd2.mfn = c2;
    p12 = &bd2;
    (void)p12->obj; // MATCH HACK
    bd2.obj = self;
    p22 = &bd2;
    p32 = &bd2;
    fn_1_C410(&self->bcast, p32, 5);
    a3 = *(M737PTMF *)&lbl_1_data_3B8;
    M737PtmfSet(&c3, a3);
    pc3 = &c3;
    bd3.mfn = c3;
    p13 = &bd3;
    (void)p13->obj; // MATCH HACK
    bd3.obj = self;
    p23 = &bd3;
    p33 = &bd3;
    fn_1_C410(&self->bcast, p33, 6);
    a4 = *(M737PTMF *)&lbl_1_data_3C4;
    M737PtmfSet(&c4, a4);
    pc4 = &c4;
    bd4.mfn = c4;
    p14 = &bd4;
    (void)p14->obj; // MATCH HACK
    bd4.obj = self;
    p24 = &bd4;
    p34 = &bd4;
    fn_1_C410(&self->bcast, p34, 8);
    a5 = *(M737PTMF *)&lbl_1_data_3D0;
    M737PtmfSet(&c5, a5);
    pc5 = &c5;
    bd5.mfn = c5;
    p15 = &bd5;
    (void)p15->obj; // MATCH HACK
    bd5.obj = self;
    p25 = &bd5;
    p35 = &bd5;
    fn_1_C410(&self->bcast, p35, 9);
    a6 = *(M737PTMF *)&lbl_1_data_3DC;
    M737PtmfSet(&c6, a6);
    pc6 = &c6;
    bd6.mfn = c6;
    p16 = &bd6;
    (void)p16->obj; // MATCH HACK
    bd6.obj = self;
    p26 = &bd6;
    p36 = &bd6;
    fn_1_C410(&self->bcast, p36, 10);
    if (GwPlayerConf[pno].iscom != 0) {
        pcom = (COMCTRL *)fn_1_1802C(sizeof(COMCTRL));
        if (pcom != 0) {
            pcom = fn_1_380(pcom, (CTRLOWNER *)self, GwPlayerConf[pno].dif);
        }
        ret = &pcom->base;
    } else {
        ppad = (PADCTRL *)fn_1_1802C(sizeof(PADCTRL));
        if (ppad != 0) {
            ppad = fn_1_80(ppad, (CTRLOWNER *)self);
        }
        ret = &ppad->base;
    }
    c = ret;
    if (self->ctrl != c) {
        old = self->ctrl;
        if (old != 0) {
            old = (CTRLBASE *)((M737V0 *)old)->Dtor(1);
        }
        self->ctrl = c;
    }
    param.height = 150.0f;
    param.radius = 60.000004f;
    param.param = pno;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = fn_1_9184;
    param.correctHook = 0;
    self->player = MgPlayerCreate(pno, &param, 0x10, 2, 0x33, 0);
    self->model = self->player->actor->mdlId;
    self->charNo = self->player->charNo;
    Hu3DModelLayerSet(self->model, 5);
    Hu3DModelCameraSet(self->model, 3);
    CharEffectLayerSet(4);
    CharModelVoiceFlagSet(self->charNo, 1);
    fn_1_AB74(self);
    self->rotY = 0.0f;
    self->f2C = 0.0f;
    self->f30 = 0.0f;
    self->f34 = 0.0f;
    MgActorPosSet(self->player->actor, &self->pos);
    MgActorRotYSet(self->player->actor, self->rotY);
    Hu3DModelRotSet(self->model, 0.0f, self->rotY, 0.0f);
    fn_1_AB40(self);
    MgPlayerDespawn(self->player);
    MgPlayerVibrateCreate(self->player);
    fn_1_AC7C(self, 0, 1, 8.0f);
    fn_1_920C(self, 1);
    fn_1_78E8(field, self->playerNo, self);
    return self;
}
#pragma cplusplus reset


#pragma dont_inline on
/* Player dtor. */
#pragma cplusplus on
M737PLY *fn_1_9088(M737PLY *self, s16 del)
{
    if (self != 0) {
        self->base.vtbl = lbl_1_data_4C0;
        MgPlayerColDisable(self->player->actor);
        if (&self->vec84 != 0) {
            if (&self->vec84 != 0) {
                if (&self->vec84 != 0) {
                    void **p = &self->vec84.data;

                    if (*p != 0) {
                        void **q = &self->vec84.data;
                        void *d = *q;

                        fn_1_1812C(d);
                    }
                }
            }
        }
        fn_1_21078(&self->bcast, -1);
        if (&self->ctrl != 0) {
            M737V0 *c = (M737V0 *)self->ctrl;

            if (c != 0) {
                c = c->Dtor(1);
            }
        }
        fn_1_21D90(&self->base, 0);
        if (del > 0) {
            fn_1_1812C(self);
        }
    }
    return self;
}
#pragma cplusplus reset


#pragma dont_inline on
/* Collision hook: counts body hits from other players (paramB = their player number). */
int fn_1_9184(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    s32 pno;
    M737FIELD *field;
    M737PLY *p;
    M737FIELD *f0;
    M737FIELD *f1;

    if (b->type != 0) {
        return 0;
    }
    pno = b->paramB;
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    p = fn_1_78F8(field, pno);
    fn_1_91FC(p);
    return 1;
}


#pragma dont_inline on
void fn_1_91FC(M737PLY *thisP)
{
    thisP->bumps++;
}


#pragma dont_inline on
/* Switch to state st (0..8); the PTMF table is filled on first use. */
#pragma dont_inline off
/* Switch to state st (0..8); the PTMF table is filled on first use. */
void fn_1_920C(M737PLY *thisP, s32 st)
{
    if (!lbl_1_bss_58) {
        lbl_1_data_454[0] = lbl_1_data_3E8;
        lbl_1_data_454[1] = lbl_1_data_3F4;
        lbl_1_data_454[2] = lbl_1_data_400;
        lbl_1_data_454[3] = lbl_1_data_40C;
        lbl_1_data_454[4] = lbl_1_data_418;
        lbl_1_data_454[5] = lbl_1_data_424;
        lbl_1_data_454[6] = lbl_1_data_430;
        lbl_1_data_454[7] = lbl_1_data_43C;
        lbl_1_data_454[8] = lbl_1_data_448;
        lbl_1_bss_58 = 1;
    }
    thisP->state = lbl_1_data_454[st];
    thisP->stateNo = st;
}


#pragma dont_inline on
/* Player update: read the actor position, run the state, write the position back. */
#pragma cplusplus on
struct M737Cls;
typedef void (M737Cls::*M737PMFV)(void);
void fn_1_93CC(M737PLY *self)
{
    MgActorPosGet(self->player->actor, &self->pos);
    if (fn_1_17EE4(&self->state)) {
        (((M737Cls *)self)->*(*(M737PMFV *)&self->state))();
    }
    MgActorPosSetRaw(self->player->actor, &self->pos);
    Hu3DModelPosSetV(self->model, &self->pos);
}
#pragma cplusplus reset


#pragma dont_inline on
/* TRUE if the player stands within a cell's footprint (|dx| <= 100, |dz| <= 125). */
#pragma dont_inline off
/* TRUE if the player stands within a cell's footprint (|dx| <= 100, |dz| <= 125). */
u8 fn_1_9440(M737PLY *thisP, Vec *cell)
{
    Vec d;

    PSVECSubtract(&thisP->pos, cell, &d);
    if (M737_ABS(d.x) > 100.0f) {
        return 0;
    }
    if (M737_ABS(d.z) > 125.0f) {
        return 0;
    }
    return 1;
}


#pragma dont_inline off
static f32 M737_VecLen(Vec *v)
{
    return PSVECMag(v);
}

static void M737_VecMulSelf(Vec *v, f32 s)
{
    PSVECScale(v, v, s);
}

/* Push this and other apart (half each) when closer than 140; counts a bump. */
void fn_1_9524(M737PLY *thisP, M737PLY *other)
{
    Vec o2;
    Vec *opp;
    Vec d;
    Vec a;
    Vec b;
    Vec op;
    f32 dist;

    op = other->pos;
    opp = &op;
    o2 = *opp;
    PSVECSubtract(&thisP->pos, &o2, &d);
    if (0.0f != d.x || 0.0f != d.z) {
        dist = M737_VecLen(&d);
        if (!(dist >= 140.0f)) {
            M737_VecMulSelf(&d, (140.0f - dist) / dist);
            PSVECScale(&d, &a, 0.5f);
            PSVECScale(&d, &b, -0.5f);
            PSVECAdd(&a, &thisP->pos, &thisP->pos);
            PSVECAdd(&b, &o2, &o2);
            other->pos.x = o2.x;
            other->pos.y = o2.y;
            other->pos.z = o2.z;
            thisP->bumps++;
        }
    }
}


#pragma dont_inline off
/* Look for a visible, free cell under the player. When checking (f58) it is taken as the player's cell. */
u8 fn_1_96B0(M737PLY *thisP)
{
    M737FIELD *volatile f1;
    M737FIELD *volatile f0;
    M737VEC list;
    s32 volatile cnt;
    M737PANEL **volatile pp;
    Vec c;
    Vec c0;
    struct {
        u8 v;
    } stood; // MATCH HACK
    M737FIELD *volatile g0;
    M737FIELD *volatile g1;
    s32 volatile kind;
    M737PANEL *cell;
    M737VEC *lp;
    s32 i;
    M737FIELD *field;
    M737PANEL **pp2;
    Vec *cp;
    s32 n;
    u8 ret1;
    u8 ret0;
    M737VEC *l0;
    void *d1;
    void *d0;
    M737FIELD *fa;

    fa = lbl_1_bss_0;
    f0 = fa;
    f1 = f0;
    l0 = &list;
    lp = l0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_22900(3, &list);
    cnt = list.count;
    n = cnt;
    for (i = 0; i < n; i++) {
        pp = (M737PANEL **)list.data + i;
        pp2 = pp;
        cell = *pp2;
        if (cell->hidden == 0) {
            c0 = cell->pos;
            cp = &c0;
            c = *cp;
            stood.v = cell->stood;
            if (stood.v != 1) {
                if (fn_1_9440(thisP, &c)) {
                    g0 = lbl_1_bss_0;
                    g1 = g0;
                    field = g1;
                    fn_1_7964(field, thisP->playerNo, i);
                    if (thisP->f58 == 1) {
                        kind = cell->kind;
                        thisP->f54 = kind;
                        thisP->f51 = fn_1_994C(thisP);
                        fn_1_121B8(cell, 1, thisP->team);
                        fn_1_7908(field, thisP->playerNo, (u8)(thisP->f51 & 0xFF)); // MATCH HACK
                        thisP->cell = cell;
                        ret1 = 1;
                        if (list.data != 0) {
                            d1 = list.data;
                            fn_1_1812C(d1);
                        }
                        return ret1;
                    }
                    fn_1_121C0(cell, 1, thisP->team);
                    break;
                }
            }
        }
    }
    ret0 = 0;
    if (list.data != 0) {
        d0 = list.data;
        fn_1_1812C(d0);
    }
    return ret0;
}


#pragma dont_inline on
/* TRUE if the cell kind stood on matches the current target kind. */
u8 fn_1_994C(M737PLY *thisP)
{
    u8 ret;
    M737FIELD *field;
    s32 cur;
    M737FIELD *f0 = lbl_1_bss_0;
    M737FIELD *f1 = f0;

    field = f1;
    cur = fn_1_7880(field);
    ret = 0;

    if (cur == thisP->f54) {
        ret = 1;
    }
    return ret;
}


#pragma dont_inline on
/* State 0. */
void fn_1_99B4(M737PLY *thisP)
{
    thisP->f48 = 1;
}


#pragma dont_inline on
/* State 1: idle. */
void fn_1_99C0(M737PLY *thisP)
{
}


#pragma dont_inline off
/* State 2: wait until the player has landed (y < 20), then idle. */
void fn_1_99C4(M737PLY *thisP)
{
    if (thisP->pos.y < 20.0f) {
        omVibrate(thisP->playerNo, 20, 7, 3);
        fn_1_920C(thisP, 1);
    }
}


#pragma dont_inline on
/* State 3. */
void fn_1_9BD4(M737PLY *thisP)
{
    thisP->bumps = 0;
}


#pragma dont_inline off
/* State 4 (play): read the controller; a 0x200 collision (water) switches to state 7. */
void fn_1_9BE0(M737PLY *thisP)
{
    CTRLBASE *c0 = thisP->ctrl;
    CTRLBASE *c = c0;
    u32 volatile btn;
    f32 volatile len;

    fn_1_0(c);
    btn = c->in.btnDown;
    len = c->in.len;
    if (MgPlayerColAttrCheck(thisP->player, 0x200)) {
        fn_1_920C(thisP, 7);
    }
}


#pragma dont_inline off
/* State 7: try to claim the cell under the player, reset the controller, back to play. */
#pragma cplusplus on
/* C++ view of the controller for its virtual calls: slot 2 resets it. */
struct M737VCtrl {
    virtual M737VCtrl *Dtor(s16 del);
    virtual void Read(PADIN *in);
    virtual void Reset(void);
};
void fn_1_9E08(M737PLY *self)
{
    CTRLBASE *c;

    self->f58 = 1;
    self->active = 0;
    if (fn_1_96B0(self)) {
        fn_1_AA20(self);
    }
    c = self->ctrl;
    ((M737VCtrl *)c)->Reset();
    self->f54 = -1;
    self->f51 = 0;
    self->active = 1;
    self->f58 = 0;
    fn_1_920C(self, 4);
}
#pragma cplusplus reset


#pragma dont_inline off
/* State 8: active again, idle. */
void fn_1_A054(M737PLY *thisP)
{
    thisP->active = 1;
    fn_1_920C(thisP, 1);
}


#pragma dont_inline off
/* Push apart from every other player. */
void fn_1_A218(M737PLY *thisP)
{
    M737FIELD *field;
    M737FIELD *f0 = lbl_1_bss_0;
    M737FIELD *f1 = f0;
    s32 i;

    field = f1;

    for (i = 0; i < 4; i++) {
        if (thisP->playerNo != i) {
            fn_1_9524(thisP, fn_1_78F8(field, i));
        }
    }
}


#pragma dont_inline off
/* Result pose for team win (-1 draw): lose motion unless the team won, then state 6. */
void fn_1_A3F0(M737PLY *thisP, s32 win)
{
    fn_1_AB40(thisP);
    thisP->f80 = -1;
    if (win == -1) {
        fn_1_AC7C(thisP, 3, 0, 8.0f);
        fn_1_920C(thisP, 6);
    } else {
        if (win == thisP->team) {
            fn_1_AC7C(thisP, 2, 0, 8.0f);
        } else {
            fn_1_AC7C(thisP, 3, 0, 8.0f);
        }
        fn_1_920C(thisP, 6);
    }
}


#pragma dont_inline off
/* State 6: when the motion ends, idle. */
void fn_1_A814(M737PLY *thisP)
{
    if (CharMotionEndCheck(thisP->charNo)) {
        fn_1_AC7C(thisP, 0, 1, 8.0f);
        fn_1_920C(thisP, 1);
    }
}


#pragma dont_inline on
void fn_1_AA20(M737PLY *thisP)
{
    M737PANEL *cell;
    u8 claimed;
    M737FIELD *field;
    u8 c0;
    u8 c1;
    M737FIELD *f0;
    M737FIELD *f1;

    fn_1_121B8(thisP->cell, 0, thisP->team);
    cell = thisP->cell;
    c0 = cell->claimed;
    c1 = c0;
    claimed = c1;
    if (thisP->f51 == 1 && !claimed) {
        fn_1_127BC(thisP->cell, thisP->slot);
        omVibrate(thisP->playerNo, 20, 4, 4);
        fn_1_1C8DC(2, 2, (s32 *)&thisP->pos, 0.0f);
        f0 = lbl_1_bss_0;
        f1 = f0;
        field = f1;
        fn_1_7888(field, thisP->team);
        fn_1_15214(2, 0x610, &thisP->pos);
    }
    fn_1_127AC(thisP->cell);
}


#pragma dont_inline on
/* State 5. */
void fn_1_AB00(M737PLY *thisP)
{
}


#pragma dont_inline off
void fn_1_AB04(M737PLY *thisP)
{
    thisP->f80 = -1;
    MgPlayerAttrReset(thisP->player, 1);
}


#pragma dont_inline on
void fn_1_AB40(M737PLY *thisP)
{
    MgPlayerAttrSet(thisP->player, 1);
}


#pragma dont_inline on
/* Load the player's motions. */
void fn_1_AB74(M737PLY *thisP)
{
    thisP->vec84.count = 0;
    fn_1_AC08(thisP, 0xB00000);
    fn_1_AC08(thisP, 0xAA0038);
    fn_1_AC08(thisP, 0xB0001D);
    fn_1_AC08(thisP, 0xB0001E);
    fn_1_AC08(thisP, 0xB0001F);
    fn_1_AC08(thisP, 0xAA0031);
    CharMotionDataClose(thisP->charNo);
}


#pragma dont_inline on
/* Create a character motion and append its id. */
void fn_1_AC08(M737PLY *thisP, u32 dataNum)
{
    s16 mot = CharMotionCreate(thisP->charNo, dataNum);
    u16 **pd = (u16 **)&thisP->vec84.data;
    u16 *end = *pd + thisP->vec84.count;

    fn_1_BF78((M737S16VEC *)&thisP->vec84, end, 1, (u16 *)&mot);
}


#pragma dont_inline on
/* Switch to motion idx (looping when loop != 0). */
#pragma dont_inline off
/* Switch to motion idx (looping when loop != 0). */
void fn_1_AC7C(M737PLY *thisP, u32 idx, u8 loop, f32 shift)
{
    s16 *p;
    s16 mot;

    if (thisP->f80 != idx) {
        p = (s16 *)fn_1_BF00((M737S16VEC *)&thisP->vec84, idx);
        mot = *p;
        Hu3DModelAttrSet(thisP->model, 0x40000002);
        CharMotionShiftSet(thisP->charNo, mot, 0.0f, shift, loop ? 0x40000001 : 0);
        CharMotionSpeedSet(thisP->charNo, 1.0f);
        thisP->f80 = idx;
    }
}


#pragma dont_inline off
/* Event 2 (start): shadow on, spawn, wait to land. */
void fn_1_AD3C(M737PLY *thisP)
{
    Hu3DModelShadowSet(thisP->model);
    MgPlayerSpawn(thisP->player, &thisP->pos);
    fn_1_920C(thisP, 2);
}


#pragma dont_inline off
/* Event 4. */
void fn_1_AF30(M737PLY *thisP)
{
    fn_1_920C(thisP, 3);
}


#pragma dont_inline off
/* Event 5 (play): clear the cell state, spawn and start playing. */
void fn_1_B0EC(M737PLY *thisP)
{
    M737FIELD *field;
    M737FIELD *f0 = lbl_1_bss_0;
    M737FIELD *f1 = f0;

    field = f1;

    fn_1_7908(field, thisP->playerNo, 0);
    thisP->f54 = -1;
    thisP->f51 = 0;
    thisP->active = 1;
    thisP->f58 = 0;
    thisP->f59 = 0;
    MgPlayerSpawn(thisP->player, &thisP->pos);
    fn_1_AB04(thisP);
    fn_1_920C(thisP, 4);
}


#pragma dont_inline off
/* Event 6 (round over): freeze. */
void fn_1_B350(M737PLY *thisP)
{
    thisP->f59 = 1;
    thisP->active = 0;
    MgPlayerAttrSet(thisP->player, 1);
    fn_1_920C(thisP, 8);
}


#pragma dont_inline off
/* Clear stun/mode state and restore the model. */
void fn_1_B54C(M737PLY *thisP)
{
    MgPlayerModeAttrReset(thisP->player, 0x1F);
    MgPlayerAttrReset(thisP->player, 4);
    Hu3DModelScaleSet(thisP->model, 1.0f, 1.0f, 1.0f);
    Hu3DModelAttrReset(thisP->model, 1);
    thisP->player->stunType = 0;
    thisP->player->stunTime = 0.0f;
}


#pragma dont_inline off
/* Event 8: freeze. */
void fn_1_B5E4(M737PLY *thisP)
{
    MgPlayerAttrSet(thisP->player, 1);
    fn_1_920C(thisP, 0);
}


#pragma dont_inline off
/* Event 9 (results): back to the start position facing the camera, idle. */
void fn_1_B7D0(M737PLY *thisP)
{
    M737VEC4 start;
    Vec *sp;

    start = lbl_1_rodata_3A4;
    sp = &start.v[thisP->slot];
    thisP->pos.x = sp->x;
    thisP->pos.y = sp->y;
    thisP->pos.z = sp->z;
    MgPlayerDespawn(thisP->player);
    MgActorPosSetHit(thisP->player, &thisP->pos);
    fn_1_B54C(thisP);
    fn_1_AC7C(thisP, 0, 1, 0.0f);
    thisP->rotY = 0.0f;
    MgActorRotYSet(thisP->player->actor, thisP->rotY);
    Hu3DModelRotSet(thisP->model, 0.0f, thisP->rotY, 0.0f);
    fn_1_920C(thisP, 1);
}


#pragma dont_inline on
/* Event 10 (winner team in msg->c, -1 draw): win or lose pose. */
void fn_1_BB98(M737PLY *thisP, M737EVMSG *msg)
{
    s32 win;

    MgPlayerAttrSet(thisP->player, 1);
    win = *msg->c;
    if (win != -1) {
        if (win == thisP->team) {
            fn_1_BC28(thisP, 1);
        } else {
            fn_1_BC28(thisP, 0);
        }
    } else {
        fn_1_BC28(thisP, 0);
    }
}


#pragma dont_inline off
/* Win pose (and record the player as a winner) or lose pose. */
void fn_1_BC28(M737PLY *thisP, u8 won)
{
    if (won) {
        fn_1_AC7C(thisP, 4, 0, 8.0f);
        fn_1_251C8(thisP->playerNo);
    } else {
        fn_1_AC7C(thisP, 5, 0, 8.0f);
    }
}


/* fn_1_BD5C: from m784DLL fn_1_46BC (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_BD5C(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1812C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_BDF0: from m784DLL fn_1_4750 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_BDF0(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_BE7C: from m784DLL fn_1_4B10 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_BE7C(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1812C(d);
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline off
/* vector<s16>::at */
u16 *fn_1_BF00(M737S16VEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    {
        u16 **dp = &thisP->data;

        return *dp + idx;
    }
}


/* fn_1_BF78: from m784DLL fn_1_22820 (ops, 84.9%) */
#pragma dont_inline off
void fn_1_BF78(M737S16VEC *vec, u16 *pos, u32 n, u16 *volatile val)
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
    M737S16VEC *volatile av;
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
        M737S16VEC *volatile vt = vec;
        volatile u32 m1 = 0x7FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        max = m3;
    }
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], lbl_1_data_4EE);
        fn_800F6464();
    }
    {
        M737S16VEC *volatile cv = vec;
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
        M737S16VEC *volatile ca = vec;
        M737S16VEC *volatile cb;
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
        M737S16VEC *volatile av0 = vec;

        av = av0;
    }
    ap = fn_1_1802C(cap * 2);
    if (ap == 0) {
        fprintf(&__files[2], lbl_1_data_50B);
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
        fn_1_1812C(old);
    }
    vec->count = newCount;
    {
        M737S16VEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}


/* fn_1_C328: from m782DLL fn_1_DC (ops, 100.0%) */
#pragma dont_inline on
M737CTL *fn_1_C328(M737CTL *ctl, s16 del)
{
    if (ctl != 0) {
        ctl->vtbl = (void *)&lbl_1_data_528;
        if (ctl != 0) {
            ctl->vtbl = (void *)&lbl_1_data_F4;
        }
        if (del > 0) {
            fn_1_1812C(ctl);
        }
    }
    return ctl;
}


/* fn_1_C394: from m784DLL fn_1_9F44 (same, 98.1%) */
#pragma dont_inline off
#pragma cplusplus on
M737CTRLHOLDER *fn_1_C394(M737CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        M737V0 *c = (M737V0 *)self->ctrl;

        if (c != 0) {
            c = c->Dtor(1);
        }
        if (del > 0) {
            fn_1_1812C(self);
        }
    }
    return self;
}
#pragma cplusplus reset


/* fn_1_C410: from m782DLL fn_1_39A8 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_C410(M737BCAST *b, M737BOUND *bound, s32 key)
{
    M737FUNCTOR *f = fn_1_1802C(sizeof(M737FUNCTOR));

    if (f != 0) {
        M737FUNCTOR *g = f;
        M737FUNCTOR *h;

        g->vtbl = (void *)&lbl_1_data_F4;
        g->vtbl = (void *)&lbl_1_data_528;
        g->bound.mfn = bound->mfn;
        g->bound.obj = bound->obj;
        h = g;
        f = h;
    }
    fn_1_211B8(b, f, key);
}


/* fn_1_C4C0: from m782DLL fn_1_7790 (same, 100.0%) */
#pragma dont_inline on
void fn_1_C4C0(register M737FUNCTOR *fp, register void *ap)
{
    register M737FUNCTOR *f = fp;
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


#pragma dont_inline on
/* Static init: frame constants and gravity per frame^2 (980.665 cm/s^2). */
void fn_1_C50C(void)
{
    lbl_1_bss_48 = fn_1_6280(2);
    lbl_1_bss_4C = fn_1_626C(3.5);
    lbl_1_bss_50 = fn_1_626C(3.5);
    lbl_1_bss_54 = 1.0 / 60.0 * (1.0 / 60.0 * lbl_1_data_390);
}


#pragma dont_inline off
/* Scene ctor: registers as bss_2C, listens for events 0, 7, 8, 9, creates the round timer and the board. */
M737SCENE *fn_1_C5C8(M737SCENE *thisP)
{
    /* stack objects, highest slot first: per listener the bound functor, the copied member pointer and the table entry */
    M737BOUND bd0;
    M737PTMF c0;
    M737PTMF a0;
    M737BOUND bd1;
    M737PTMF c1;
    M737PTMF a1;
    M737BOUND bd2;
    M737PTMF c2;
    M737PTMF a2;
    M737BOUND bd3;
    M737PTMF c3;
    M737PTMF a3;
    s32 i;
    u8 *s;
    M737RTIMER *t;
    M737BOARD *b;
    M737BOUND *p10;
    M737BOUND *p11;
    M737BOUND *p12;
    M737BOUND *p13;
    M737PTMF *pc0;
    M737BOUND *p20;
    M737BOUND *p30;
    M737PTMF *pc1;
    M737BOUND *p21;
    M737BOUND *p31;
    M737PTMF *pc2;
    M737BOUND *p22;
    M737BOUND *p32;
    M737PTMF *pc3;
    M737BOUND *p23;
    M737BOUND *p33;

    fn_1_21CB4(&thisP->base, 0);
    s = (u8 *)&thisP->timer;
    if (s != 0) {
        s -= 0x10;
    }
    lbl_1_bss_2C = (M737SCENE *)s;
    thisP->base.vtbl = lbl_1_data_690;
    thisP->timeUp = 0;
    thisP->over = 0;
    thisP->rounds = 0;
    thisP->kind = -1;
    thisP->shown = 0;
    fn_1_20FE4(&thisP->bcast, 0);
    a0 = *(M737PTMF *)&lbl_1_data_538;
    M737PtmfSet(&c0, a0);
    pc0 = &c0;
    bd0.mfn = c0;
    p10 = &bd0;
    bd0.obj = thisP;
    p20 = &bd0;
    p30 = &bd0;
    (void)pc0, (void)p10, (void)p10, (void)p20; // MATCH HACK
    fn_1_FA7C(&thisP->bcast, p30, 0);
    a1 = *(M737PTMF *)&lbl_1_data_544;
    M737PtmfSet(&c1, a1);
    pc1 = &c1;
    bd1.mfn = c1;
    p11 = &bd1;
    bd1.obj = thisP;
    p21 = &bd1;
    p31 = &bd1;
    (void)pc1, (void)p11, (void)p11, (void)p21; // MATCH HACK
    fn_1_FA7C(&thisP->bcast, p31, 7);
    a2 = *(M737PTMF *)&lbl_1_data_550;
    M737PtmfSet(&c2, a2);
    pc2 = &c2;
    bd2.mfn = c2;
    p12 = &bd2;
    bd2.obj = thisP;
    p22 = &bd2;
    p32 = &bd2;
    (void)pc2, (void)p12, (void)p12, (void)p22; // MATCH HACK
    fn_1_FA7C(&thisP->bcast, p32, 8);
    a3 = *(M737PTMF *)&lbl_1_data_55C;
    M737PtmfSet(&c3, a3);
    pc3 = &c3;
    bd3.mfn = c3;
    p13 = &bd3;
    bd3.obj = thisP;
    p23 = &bd3;
    p33 = &bd3;
    (void)pc3, (void)p13, (void)p13, (void)p23; // MATCH HACK
    fn_1_FA7C(&thisP->bcast, p33, 9);
    for (i = 0; i < 2; i++) {
        thisP->points[i] = 0;
    }
    t = fn_1_1802C(sizeof(M737RTIMER));
    if (t != 0) {
        t = fn_1_FEEC(t);
    }
    thisP->timer = t;
    b = fn_1_1802C(sizeof(M737BOARD));
    if (b != 0) {
        b = fn_1_100C0(b);
    }
    thisP->board = b;
    fn_1_C9BC(thisP, 0);
    return thisP;
}


#pragma dont_inline on
/* Scene dtor. */
M737SCENE *fn_1_C924(M737SCENE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_690;
        fn_1_FF74(thisP->timer, 1);
        fn_1_21078(&thisP->bcast, -1);
        if (&thisP->timer != 0) {
            lbl_1_bss_2C = 0;
        }
        fn_1_21D90(&thisP->base, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline off
/* Switch to state st (0..11); the PTMF table is filled on first use. */
void fn_1_C9BC(M737SCENE *thisP, s32 st)
{
    if (!lbl_1_bss_60) {
        lbl_1_data_5F8[0] = lbl_1_data_568;
        lbl_1_data_5F8[1] = lbl_1_data_574;
        lbl_1_data_5F8[2] = lbl_1_data_580;
        lbl_1_data_5F8[3] = lbl_1_data_58C;
        lbl_1_data_5F8[4] = lbl_1_data_598;
        lbl_1_data_5F8[5] = lbl_1_data_5A4;
        lbl_1_data_5F8[6] = lbl_1_data_5B0;
        lbl_1_data_5F8[7] = lbl_1_data_5BC;
        lbl_1_data_5F8[8] = lbl_1_data_5C8;
        lbl_1_data_5F8[9] = lbl_1_data_5D4;
        lbl_1_data_5F8[10] = lbl_1_data_5E0;
        lbl_1_data_5F8[11] = lbl_1_data_5EC;
        lbl_1_bss_60 = 1;
    }
    thisP->state = lbl_1_data_5F8[st];
    thisP->stateNo = st;
}


#pragma dont_inline on
/* Scene update: run the state. */
void fn_1_CBF4(register M737SCENE *thisP)
{
    if (fn_1_17EE4(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x40
            bl __ptmf_scall
            nop
        }
    }
}


#pragma dont_inline on
/* State 0: idle. */
void fn_1_CC3C(M737SCENE *thisP)
{
}


#pragma dont_inline off
/* State 3: once the board shows the new kind, start the timer, set the field's target kind and start play. */
void fn_1_CC40(M737SCENE *thisP)
{
    s32 i;
    M737FIELD *field;
    M737BOARD *b = thisP->board;
    M737BOARD *b2;
    u8 r0 = b->ready;
    u8 ready = r0;
    s32 k0;
    s32 k;
    M737FIELD *f0;
    M737FIELD *f1;

    if (ready) {
        thisP->timeUp = 0;
        fn_1_FFE8(thisP->timer);
        b2 = thisP->board;
        k0 = b2->kind;
        k = k0;
        thisP->kind = k;
        f0 = lbl_1_bss_0;
        f1 = f0;
        field = f1;
        fn_1_7878(field, thisP->kind);
        fn_1_78A0(field);
        for (i = 0; i < 2; i++) {
            thisP->won[i] = 0;
        }
        thisP->roundWin = -1;
        fn_1_C9BC(thisP, 2);
        fn_1_1CBA0(0, 5, 0.0f);
    }
}


#pragma dont_inline off
void fn_1_CF40(M737SCENE *thisP)
{
    u8 done;

    if (fn_1_10098(thisP->timer)) {
        thisP->timeUp = 1;
    }
    done = fn_1_D20C(thisP);
    if (thisP->timeUp || done == 1) {
        fn_1_10048(thisP->timer);
        fn_1_1CBA0(0, 6, 0.0f);
        fn_1_C9BC(thisP, 10);
        thisP->rounds++;
    }
}


#pragma dont_inline on
/* Returns TRUE if decided. */
u8 fn_1_D20C(M737SCENE *thisP)
{
    u8 ret = 0;
    M737FIELD *field;
    M737FIELD *f0 = lbl_1_bss_0;
    M737FIELD *f1 = f0;
    M737INT2 n;
    s32 t;

    field = f1;
    n = lbl_1_rodata_3F4;

    for (t = 0; t < 2; t++) {
        n.v[t] = fn_1_78D8(field, t);
    }
    if (n.v[0] >= 2 && n.v[1] >= 2) {
        thisP->roundWin = fn_1_29850() & 1;
        thisP->points[thisP->roundWin]++;
        ret = 1;
    } else {
        if (n.v[0] >= 2) {
            thisP->roundWin = 0;
            thisP->points[0]++;
            ret = 1;
        }
        if (n.v[1] >= 2) {
            thisP->roundWin = 1;
            thisP->points[1]++;
            ret = 1;
        }
    }
    return ret;
}


#pragma dont_inline off
/* State 10: wait until all cells settled, show the round score and play its sound. */
void fn_1_D328(M737SCENE *thisP)
{
    M737VEC list;
    M737VEC *lp;
    M737PANEL *cell;
    s32 i;
    M737PANEL **pp;
    s32 n;
    M737FIELD *field;
    void *score;
    M737VEC *l0;
    void *d1;
    void *d2;
    s32 c0;
    M737FIELD *f0;
    M737FIELD *f1;
    M737PANEL **p0;

    l0 = &list;
    lp = l0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_22900(3, &list);
    c0 = list.count;
    n = c0;
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    for (i = 0; i < n; i++) {
        p0 = (M737PANEL **)list.data + i;
        pp = p0;
        cell = *pp;
        if (!fn_1_7A6C(field, i) && cell->settled == 0) {
            if (list.data != 0) {
                d1 = list.data;
                fn_1_1812C(d1);
            }
            return;
        }
    }
    if (thisP->roundWin != -1) {
        void *volatile s0 = lbl_1_bss_1C;
        void *volatile s1 = s0;

        score = s1;
        fn_1_FE9C(score, thisP->roundWin, thisP->points[thisP->roundWin]);
        fn_1_13F88(lbl_1_data_688[thisP->roundWin]);
    }
    fn_1_C9BC(thisP, 9);
    if (list.data != 0) {
        d2 = list.data;
        fn_1_1812C(d2);
    }
}


#pragma dont_inline off
/* State 9: once all players are active, mascots and players react to the round result. */
void fn_1_D6B0(M737SCENE *thisP)
{
    /* stack objects, highest slot first (the temporaries below the two lists found no register) */
    M737VEC plys;
    M737VEC mas;
    M737VEC *volatile ml0;
    void *volatile d1;
    void *volatile d2;
    void *volatile d3;
    s32 volatile pc0;
    M737PLY **volatile p0;
    s32 volatile mc0;
    M737MASCOT **volatile m0;
    M737PLY **volatile p0b;
    M737VEC *pl;
    M737VEC *ml;
    s32 i;
    s32 j;
    s32 k;
    s32 np;
    M737PLY *p;
    M737PLY **pp;
    M737MASCOT **mp;
    M737PLY **ppb;
    s32 nm;
    M737MASCOT *m;
    M737PLY *pb;
    M737VEC *pl0;

    pl0 = &plys;
    pl = pl0;
    pl->unk0 = 0;
    pl->count = 0;
    pl->data = 0;
    fn_1_22900(2, &plys);
    pc0 = plys.count;
    np = pc0;
    for (i = 0; i < np; i++) {
        p0 = (M737PLY **)plys.data + i;
        pp = p0;
        p = *pp;
        if (p->active == 0) {
            if (plys.data != 0) {
                d1 = plys.data;
                fn_1_1812C(d1);
            }
            return;
        }
    }
    ml0 = &mas;
    ml = ml0;
    ml->unk0 = 0;
    ml->count = 0;
    ml->data = 0;
    fn_1_22900(5, &mas);
    mc0 = mas.count;
    nm = mc0;
    for (j = 0; j < nm; j++) {
        m0 = (M737MASCOT **)mas.data + j;
        mp = m0;
        m = *mp;
        fn_1_6BA8(m, thisP->roundWin, 0);
    }
    for (k = 0; k < np; k++) {
        p0b = (M737PLY **)plys.data + k;
        ppb = p0b;
        pb = *ppb;
        fn_1_A3F0(pb, thisP->roundWin);
    }
    if (thisP->roundWin != -1) {
        fn_1_1C8DC(2, 1, &thisP->roundWin, 0.0f);
    }
    fn_1_C9BC(thisP, 11);
    if (mas.data != 0) {
        d2 = mas.data;
        fn_1_1812C(d2);
    }
    if (plys.data != 0) {
        d3 = plys.data;
        fn_1_1812C(d3);
    }
}


#pragma dont_inline off
/* State 11: after the mascots finish, end the game (a team at 3 round wins, or 5 rounds) or start the next round. */
void fn_1_DAB0(M737SCENE *thisP)
{
    s32 j;
    M737VEC *lp;
    s32 i;
    M737MASCOT *m;
    u8 end;
    M737MASCOT **pp;
    s32 n;
    M737VEC *l0;
    void *d1;
    void *d2;
    void *d3;
    void *d4;
    s32 c0;
    M737MASCOT **p0;
    M737VEC list;

    l0 = &list;
    lp = l0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_22900(5, &list);
    c0 = list.count;
    n = c0;
    for (i = 0; i < n; i++) {
        p0 = (M737MASCOT **)list.data + i;
        pp = p0;
        m = *pp;
        if (m->done == 0) {
            if (list.data != 0) {
                d1 = list.data;
                fn_1_1812C(d1);
            }
            return;
        }
    }
    end = 0;
    for (j = 0; j < 2; j++) {
        if (thisP->points[j] == 3) {
            thisP->won[j] = 1;
            end = 1;
        }
    }
    if (end == 1) {
        thisP->over = 1;
        fn_1_C9BC(thisP, 0);
        if (list.data != 0) {
            d2 = list.data;
            fn_1_1812C(d2);
        }
        return;
    }
    if (thisP->rounds >= 5) {
        thisP->over = 1;
        fn_1_C9BC(thisP, 0);
        if (list.data != 0) {
            d3 = list.data;
            fn_1_1812C(d3);
        }
        return;
    }
    fn_1_C9BC(thisP, 6);
    if (list.data != 0) {
        d4 = list.data;
        fn_1_1812C(d4);
    }
}


#pragma dont_inline off
/* State 6: board picks the next kind. */
void fn_1_E2A8(M737SCENE *thisP)
{
    fn_1_1134C(thisP->board);
    fn_1_C9BC(thisP, 8);
}


#pragma dont_inline off
/* State 8: wait for the board and all players. */
void fn_1_E508(M737SCENE *thisP)
{
    M737VEC list;
    M737VEC *lp;
    s32 i;
    M737PLY *p;
    M737BOARD *b = thisP->board;
    M737PLY **pp;
    s32 n;
    M737VEC *l0;
    void *d1;
    void *d2;
    u8 r0 = b->ready;
    u8 ready = r0;
    s32 c0;
    M737PLY **p0;

    if (ready) {
        l0 = &list;
        lp = l0;
        lp->unk0 = 0;
        lp->count = 0;
        lp->data = 0;
        fn_1_22900(2, &list);
        c0 = list.count;
        n = c0;
        for (i = 0; i < n; i++) {
            p0 = (M737PLY **)list.data + i;
            pp = p0;
            p = *pp;
            if (p->active == 0) {
                if (list.data != 0) {
                    d1 = list.data;
                    fn_1_1812C(d1);
                }
                return;
            }
        }
        fn_1_C9BC(thisP, 4);
        if (list.data != 0) {
            d2 = list.data;
            fn_1_1812C(d2);
        }
    }
}


#pragma dont_inline on
/* Highlight the cells of the current kind and update the board. */
void fn_1_E81C(M737SCENE *thisP)
{
    M737VEC list;
    M737VEC *lp;
    M737PANEL *cell;
    s32 i;
    M737PANEL **pp;
    s32 n;
    M737VEC *l0;
    void *d;
    s32 c0;
    M737PANEL **p0;
    s32 k;

    l0 = &list;
    lp = l0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_22900(3, &list);
    c0 = list.count;
    n = c0;
    for (i = 0; i < n; i++) {
        p0 = (M737PANEL **)list.data + i;
        pp = p0;
        cell = *pp;
        if (cell->hidden == 0) {
            k = cell->kind;            if (thisP->kind == k) {
                fn_1_1295C(cell);
            }
        }
    }
    fn_1_112F4(thisP->board);
    if (list.data != 0) {
        d = list.data;
        fn_1_1812C(d);
    }
}


#pragma dont_inline off
/* State 4: flash the cells of the current kind. */
void fn_1_E8EC(M737SCENE *thisP)
{
    M737VEC list;
    M737VEC *lp;
    M737PANEL *cell;
    s32 i;
    M737PANEL **pp;
    s32 n;
    M737VEC *l0;
    void *d;
    s32 c0;
    M737PANEL **p0;
    s32 k;

    l0 = &list;
    lp = l0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_22900(3, &list);
    c0 = list.count;
    n = c0;
    for (i = 0; i < n; i++) {
        p0 = (M737PANEL **)list.data + i;
        pp = p0;
        cell = *pp;
        if (cell->hidden == 0) {
            k = cell->kind;            if (thisP->kind == k) {
                fn_1_128A8(cell);
            }
        }
    }
    fn_1_C9BC(thisP, 5);
    if (list.data != 0) {
        d = list.data;
        fn_1_1812C(d);
    }
}


#pragma dont_inline off
/* State 5: next round (event 4), board and field reset. */
void fn_1_EBE4(M737SCENE *thisP)
{
    M737FIELD *field;
    M737FIELD *f0;
    M737FIELD *f1;

    fn_1_1CBA0(0, 4, 0.0f);
    fn_1_10C28(thisP->board);
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    fn_1_79A4(field);
    fn_1_C9BC(thisP, 3);
}


#pragma dont_inline on
/* State 1: idle. */
void fn_1_EE90(M737SCENE *thisP)
{
}


#pragma dont_inline off
/* State 7 (after event 8): wait for cells and board, then flag the results as shown. */
void fn_1_EE94(M737SCENE *thisP)
{
    M737VEC list;
    M737VEC *lp;
    s32 i;
    M737PANEL *cell;
    M737BOARD *b;
    M737PANEL **pp;
    s32 n;
    M737FIELD *field;
    M737VEC *l0;
    void *d1;
    void *d2;
    void *d3;
    s32 c0;
    M737FIELD *f0;
    M737FIELD *f1;

    l0 = &list;
    lp = l0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_22900(3, &list);
    c0 = list.count;
    n = c0;
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    for (i = 0; i < n; i++) {
        M737PANEL **volatile p0 = (M737PANEL **)list.data + i;

        pp = p0;
        cell = *pp;
        if (!fn_1_7A6C(field, i) && cell->settled == 0) {
            if (list.data != 0) {
                d1 = list.data;
                fn_1_1812C(d1);
            }
            return;
        }
    }
    {
        struct {
            u8 v;
        } r0, ready; // MATCH HACK

        b = thisP->board;
        r0.v = b->ready;
        ready.v = r0.v;
        if (!ready.v) {
            if (list.data != 0) {
                d2 = list.data;
                fn_1_1812C(d2);
            }
            return;
        }
    }
    thisP->shown = 1;
    fn_1_C9BC(thisP, 0);
    if (list.data != 0) {
        d3 = list.data;
        fn_1_1812C(d3);
    }
}


#pragma dont_inline off
/* Event 0: idle. */
void fn_1_F204(M737SCENE *thisP)
{
    fn_1_C9BC(thisP, 1);
}


#pragma dont_inline off
/* Event 7 (start): show the score, start the board and field, begin the first round. */
void fn_1_F438(M737SCENE *thisP)
{
    void *score;
    M737FIELD *field;
    void *s0 = lbl_1_bss_1C;
    void *s1 = s0;
    M737FIELD *f0;
    M737FIELD *f1;

    score = s1;
    fn_1_FE7C(score);
    fn_1_113A8(thisP->board);
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    fn_1_79A4(field);
    fn_1_C9BC(thisP, 3);
}


#pragma dont_inline off
/* Event 8 (finish): stop the timer, wait for the results. */
void fn_1_F6D8(M737SCENE *thisP)
{
    fn_1_10048(thisP->timer);
    fn_1_C9BC(thisP, 7);
}


#pragma dont_inline on
/* Event 9 (results): highlight the cells of the last kind and update the board. */
void fn_1_F938(M737SCENE *thisP)
{
    M737VEC list;
    s32 volatile k;
    M737VEC *lp;
    s32 i;
    M737PANEL *c1;
    M737PANEL *cell;
    M737PANEL *c2;
    M737PANEL **pp;
    s32 n;
    M737VEC *l0;
    s32 j;
    void *d;
    s32 c0;
    M737PANEL **p0;
    M737PANEL **p1;
    s32 kk;

    l0 = &list;
    lp = l0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_22900(3, &list);
    c0 = list.count;
    n = c0;
    for (i = 0; i < n; i++) {
        j = i;
        p0 = (M737PANEL **)list.data + j;
        p1 = p0;
        pp = p1;
        c1 = *pp;
        cell = c1;
        if (cell->hidden == 0) {
            c2 = c1;
            kk = c2->kind;
            k = kk;
            if (thisP->kind == k) {
                fn_1_1295C(c1);
            }
        }
    }
    fn_1_112F4(thisP->board);
    if (list.data != 0) {
        d = list.data;
        fn_1_1812C(d);
    }
}


/* fn_1_FA20: from m784DLL fn_1_1EE4 (same, 100.0%) */
#pragma dont_inline off
M737VIEW *fn_1_FA20(M737VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_2C = NULL;
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_FA7C: from m782DLL fn_1_39A8 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_FA7C(M737BCAST *b, M737BOUND *bound, s32 key)
{
    M737FUNCTOR *f = fn_1_1802C(sizeof(M737FUNCTOR));

    if (f != 0) {
        M737FUNCTOR *g = f;
        M737FUNCTOR *h;

        g->vtbl = (void *)&lbl_1_data_F4;
        g->vtbl = (void *)&lbl_1_data_6A0;
        g->bound.mfn = bound->mfn;
        g->bound.obj = bound->obj;
        h = g;
        f = h;
    }
    fn_1_211B8(b, f, key);
}


/* fn_1_FB2C: from m782DLL fn_1_DC (ops, 100.0%) */
#pragma dont_inline on
M737CTL *fn_1_FB2C(M737CTL *ctl, s16 del)
{
    if (ctl != 0) {
        ctl->vtbl = (void *)&lbl_1_data_6A0;
        if (ctl != 0) {
            ctl->vtbl = (void *)&lbl_1_data_F4;
        }
        if (del > 0) {
            fn_1_1812C(ctl);
        }
    }
    return ctl;
}


/* fn_1_FB98: from m782DLL fn_1_7790 (same, 100.0%) */
#pragma dont_inline on
void fn_1_FB98(register M737FUNCTOR *fp, register void *ap)
{
    register M737FUNCTOR *f = fp;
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


/* fn_1_FBE4: from m784DLL fn_1_6030 (same, 100.0%) */
#pragma dont_inline off
void fn_1_FBE4(void *obj)
{
    fn_1_29878((s32)obj);
}


#pragma dont_inline on
/* Score ctor: per team a 3-mark meter showing the team's two characters. */
#pragma cplusplus on
M737SCORE *fn_1_FC0C(M737SCORE *self)
{
    M737POS2X2 pos;
    u8 chrs[4];
    M737FIELD *f0;
    M737FIELD *f1;
    M737FIELD *field;
    s32 t;
    s32 n;
    s32 p;

    lbl_1_bss_1C = self;
    __construct_array(self, fn_1_11660, fn_1_115E4, sizeof(M737OWNER), 2);
    pos = lbl_1_rodata_400;
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    for (t = 0; t < 2; t++) {
        M737OWNER *o;
        M737METER *m;

        n = 0;
        for (p = 0; p < 4; p++) {
            if (t == fn_1_7934(field, p)) {
                M737PLY *ply = fn_1_78F8(field, p);

                s16 chr = ply->charNo;

                chrs[n] = chr;
                n++;
            }
        }
        o = &self->team[t];
        m = (M737METER *)fn_1_1802C(sizeof(M737METER));
        if (m != 0) {
            m = fn_1_2AF7C(m, 3, chrs, 2, 0);
        }
        {
            M737VOBJ2 *nm = (M737VOBJ2 *)m;

            if (o->obj != nm) {
                M737VOBJ2 *old = o->obj;

                if (old != 0) {
                    old = (M737VOBJ2 *)((M737V8 *)old)->Dtor(1);
                }
                o->obj = nm;
            }
        }
        {
            M737METER *mt = (M737METER *)o->obj;

            fn_1_2B610(mt, pos.v[t].x, pos.v[t].y);
        }
        {
            M737METER *mt = (M737METER *)o->obj;

            fn_1_2AC98(mt->sbox, t);
        }
    }
    return self;
}
#pragma cplusplus reset


#pragma dont_inline on
/* Score dtor. */
M737SCORE *fn_1_FE00(M737SCORE *thisP, s16 del)
{
    if (thisP != 0) {
        __destroy_arr(thisP, fn_1_115E4, sizeof(M737OWNER), 2);
        if (thisP != 0) {
            lbl_1_bss_1C = 0;
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Show the score meters. */
void fn_1_FE7C(M737SCORE *thisP)
{
    fn_1_2B7D0();
}


#pragma dont_inline on
/* Set team's filled marks. */
void fn_1_FE9C(M737SCORE *thisP, s32 team, s32 n)
{
    M737METER *m = (M737METER *)thisP->team[team].obj;

    fn_1_2B284(m, n);
}


#pragma dont_inline on
/* Round timer ctor: registers as bss_18, 10 seconds. */
M737RTIMER *fn_1_FEEC(M737RTIMER *thisP)
{
    fn_1_2EBE4(&thisP->base, 0);
    {
        u8 *s = (u8 *)thisP + 4;

        if (s != 0) {
            s -= 4;
        }
        lbl_1_bss_18 = s;
    }
    fn_1_2ECD0(&thisP->base, fn_1_1174C(10.0f), 0, 0);
    return thisP;
}


#pragma dont_inline on
/* Round timer dtor. */
M737RTIMER *fn_1_FF74(M737RTIMER *thisP, s16 del)
{
    if (thisP != 0) {
        if ((u8 *)thisP + 4 != 0) {
            lbl_1_bss_18 = 0;
        }
        fn_1_2EC7C(&thisP->base, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Restart the round timer at 10 seconds. */
void fn_1_FFE8(M737RTIMER *thisP)
{
    fn_1_2ECD0(&thisP->base, fn_1_1174C(10.0f), 0, 0);
    fn_1_2EE78(&thisP->base, 1);
}


#pragma dont_inline on
void fn_1_10048(M737RTIMER *thisP)
{
    fn_1_2EF2C(&thisP->base);
}


#pragma dont_inline on
void fn_1_10070(M737RTIMER *thisP)
{
    fn_1_2EEFC(&thisP->base);
}


#pragma dont_inline on
/* TRUE when the round time is up. */
u8 fn_1_10098(M737RTIMER *thisP)
{
    fn_1_2EFC4((M737TIMER *)thisP);
}


#pragma dont_inline on
/* Board ctor: six kind icons with their own light, the kind order shuffled, and the ripple frame model. */
M737BOARD *fn_1_100C0(M737BOARD *thisP)
{
    /* stack objects, highest slot first */
    Vec pos;
    Vec rot;
    Vec lpos;
    Vec ldir;
    Vec lscale;
    Vec sc;
    M737DELEGATE cbTmp;
    GXColor lcol;
    M737RES *volatile res;
    s32 volatile k;
    M737INTVEC *volatile ov0;
    s32 volatile nn;
    s32 volatile t;
    M737RES *volatile r0;
    M737RES *volatile r1;
    M737MODELREC **volatile pp0;
    M737MODELREC *volatile src;
    s32 **volatile dp;
    s32 *volatile end;
    s32 **volatile d0;
    s32 *volatile e0;
    s32 *volatile e1;
    s32 **volatile d1;
    s32 *volatile b0;
    s32 *volatile b1;
    s32 volatile rr0;
    s32 volatile rr;
    M737RES *volatile q0;
    M737RES *volatile q1;
    ANIMDATA ***volatile ta;
    ANIMDATA **volatile tb;
    ANIMDATA **volatile tc;
    ANIMDATA *volatile td;
    ANIMDATA ***volatile te;
    ANIMDATA **volatile tf;
    ANIMDATA **volatile tg;
    ANIMDATA *volatile th;
    struct {
        s16 v;
    } mdl, mdl2, fa, fb; // MATCH HACK
    M737MODELREC *m;
    s32 *p;
    s32 i;
    M737INTVEC *ov;
    s32 n;
    s32 *last;
    s32 *q;
    M737MODELREC *o;
    M737MODELREC *f;
    s16 id;
    M737RES *rs;
    M737MODELREC *fr;
    void **pd;
    M737MODELREC **pp;

    fn_1_21CB4(&thisP->base, 0);
    thisP->base.vtbl = lbl_1_data_704;
    ov0 = &thisP->order;
    ov = ov0;
    ov->unk0 = 0;
    ov->count = 0;
    ov->data = 0;
    thisP->time = 0;
    thisP->kind = -1;
    thisP->ready = 0;
    pos = lbl_1_rodata_41C;
    rot = lbl_1_rodata_428;
    thisP->scale = 0.0f;
    lpos = lbl_1_rodata_434;
    ldir = lbl_1_rodata_440;
    lcol = lbl_1_rodata_44C;
    lscale = lbl_1_rodata_450;
    r0 = lbl_1_bss_14;
    r1 = r0;
    res = r1;
    for (i = 0; i < 6; i++) {
        o = fn_1_1802C(sizeof(M737MODELREC));
        if (o != 0) {
            pd = &res->v20.data;
            pp0 = (M737MODELREC **)*pd + i;
            pp = pp0;
            src = *pp;
            o = fn_1_25C84(o, src);
        }
        m = o;
        sc = lbl_1_rodata_45C;
        fn_1_260FC(m, &sc);
        fn_1_25E30(m, 0x800000);
        fn_1_261FC(m, 1);
        fn_1_261C4(m, 5);
        fn_1_25E30(m, 1);
        fn_1_25E30(m, 0x400000);
        fn_1_25F50(m, &pos);
        fn_1_25FE0(m, &rot);
        fn_1_2618C(m, thisP->scale);
        mdl.v = (s16)(s32)m->model;
        id = mdl.v;
        thisP->light[i] = Hu3DLLightCreateV(id, &lpos, &ldir, &lcol);
        Hu3DLLightStaticSet(id, thisP->light[i], 1);
        Hu3DLLightInfinitytSet(id, thisP->light[i]);
        fn_1_2632C(m, &lscale);
        mdl2.v = (s16)(s32)m->model;
        Hu3DModelLightBitReset(mdl2.v, 0);
        thisP->icon[i] = m;
    }
    for (k = 0; k < 6; k++) {
        dp = &thisP->order.data;
        end = *dp + thisP->order.count;
        fn_1_54BC(&thisP->order, end, 1, (s32 *)&k);
    }
    d0 = &thisP->order.data;
    e0 = *d0 + thisP->order.count;
    e1 = e0;
    last = e1;
    d1 = &thisP->order.data;
    b0 = *d1;
    b1 = b0;
    p = b1;
    n = last - p;
    if (n > 1) {
        for (last--; p < last; n--) {
            nn = n;
            rr0 = fn_1_29878(nn);
            rr = rr0;
            q = p + rr;
            t = *p;
            *p = *q;
            *q = t;
            p++;
        }
    }
    thisP->next = 0;
    thisP->scrollY = 0.0f;
    thisP->warp = 0.0f;
    q0 = lbl_1_bss_14;
    q1 = q0;
    rs = q1;
    ta = (ANIMDATA ***)&rs->anims.data;
    tb = *ta;
    tc = tb;
    td = *tc;
    thisP->tex[0] = td;
    te = (ANIMDATA ***)&rs->anims.data;
    tf = *te + 1;
    tg = tf;
    th = *tg;
    thisP->tex[1] = th;
    thisP->texNo = 0;
    thisP->zoom = 0.0f;
    f = fn_1_1802C(sizeof(M737MODELREC));
    if (f != 0) {
        f = fn_1_25984(f, 0x730002);
    }
    thisP->frame = f;
    fn_1_261C4(thisP->frame, 0);
    fn_1_261FC(thisP->frame, 2);
    fn_1_26370(thisP->frame, thisP);
    fr = thisP->frame;
    fa.v = (s16)(s32)fr->model;
    fb.v = fa.v;
    Hu3DModelMatHookSet(fb.v, (HU3D_MAT_HOOK)fn_1_10754);
    cbTmp = lbl_1_data_6B0;
    thisP->state = cbTmp;
    return thisP;
}


#pragma dont_inline on
/* Board dtor. */
M737BOARD *fn_1_10634(M737BOARD *thisP, s16 del)
{
    s32 i;
    M737MODELREC *m2;
    M737MODELREC *m;
    s32 **p;
    s32 **q;
    s32 *d;
    s16 mdl0;
    s16 mdl;

    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_704;
        for (i = 0; i < 6; i++) {
            m = thisP->icon[i];
            mdl0 = (s16)(s32)m->model;
            mdl = mdl0;
            Hu3DLLightKill(mdl, thisP->light[i]);
            m2 = thisP->icon[i];
            if (m2 != 0) {
                if (m2 != 0) {
                    fn_1_25DE8(m2, -1);
                }
                fn_1_1812C(m2);
            }
        }
        if (&thisP->order != 0) {
            if (&thisP->order != 0) {
                if (&thisP->order != 0) {
                    p = &thisP->order.data;
                    if (*p != 0) {
                        q = &thisP->order.data;
                        d = *q;
                        fn_1_1812C(d);
                    }
                }
            }
        }
        fn_1_21D90(&thisP->base, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Material hook of the ripple frame. */
void fn_1_10754(HU3D_DRAW_OBJ *obj, HSF_MATERIAL *mat)
{
    fn_1_10794(obj->model->hookData, obj, mat);
}


#pragma dont_inline on
/* Ripple material: shadow texture plus the board texture through an indirect warp. */
void fn_1_10794(M737BOARD *thisP, HU3D_DRAW_OBJ *obj, HSF_MATERIAL *mat)
{
    GXTexObj *tp;
    M737SHADOW *sh;
    M737SHADOW *s0 = lbl_1_bss_8;
    M737SHADOW *s1 = s0;
    GXTexObj tex;
    Mtx m;
    Mtx s;
    M737INDMTX ind;
    f32 o;

    sh = s1;
    tp = &sh->tex;
    tex = *tp;
    GXLoadTexObj(&tex, GX_TEXMAP0);
    if (thisP->texNo == 0) {
        HuSprTexLoad(thisP->tex[thisP->texNo], 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    } else {
        HuSprTexLoad(thisP->tex[thisP->texNo], 0, GX_TEXMAP1, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    }
    GXSetCullMode(GX_CULL_NONE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_COPY);
    GXSetZCompLoc(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumTexGens(2);
    PSMTXTrans(m, 1.0f, 0.0f, 0.0f);
    PSMTXScale(s, -1.0f, 1.0f, 1.0f);
    PSMTXConcat(m, s, m);
    GXLoadTexMtxImm(m, GX_TEXMTX0, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    ind = lbl_1_rodata_46C;
    ind.m[0][0] = thisP->warp;
    if (thisP->texNo == 0) {
        PSMTXTrans(m, 0.0f, thisP->scrollY, 0.0f);
        PSMTXScale(s, 1.0f, 8.0f, 1.0f);
    } else {
        o = 0.5f - 0.5f * thisP->zoom;
        PSMTXTrans(m, o, o, 0.0f);
        PSMTXScale(s, thisP->zoom, thisP->zoom, 1.0f);
    }
    PSMTXConcat(m, s, m);
    GXLoadTexMtxImm(m, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetIndTexMtx(GX_ITM_1, ind.m, 0);
    Hu3DMatLightSet(obj->model, 0, mat->hiliteScale);
}


#pragma dont_inline on
/* Board update: run the state. */
void fn_1_10BDC(register M737BOARD *thisP)
{
    if (fn_1_17EE4(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x78
            bl __ptmf_scall
            nop
        }
    }
}


#pragma dont_inline on
/* State: idle. */
void fn_1_10C24(M737BOARD *thisP)
{
}


#pragma dont_inline off
/* Show the next kind from the shuffled order. */
void fn_1_10C28(M737BOARD *thisP)
{
    s32 i;

    thisP->time = 0;
    thisP->kind = -1;
    thisP->ready = 0;
    thisP->texNo = 1;
    thisP->scrollY = 0.0f;
    thisP->warp = 0.0f;
    thisP->scale = 0.0f;
    thisP->zoom = 0.0f;
    {
        s32 idx = thisP->next;
        s32 **dp = &thisP->order.data;
        s32 *p0 = *dp + idx;
        s32 *p1 = p0;
        s32 *p = p1;

        thisP->kind = *p;
    }
    thisP->next++;
    for (i = 0; i < 6; i++) {
        fn_1_2618C(thisP->icon[i], thisP->scale);
        if (thisP->kind == i) {
            fn_1_25E68(thisP->icon[i], 1);
        } else {
            fn_1_25E30(thisP->icon[i], 1);
        }
    }
    fn_1_13F88(0x60F);
    M737_SET_CB(thisP->state, lbl_1_data_6BC);
}


#pragma dont_inline on
/* State: the icon grows in over 30 frames while the ripple fades. */
void fn_1_10D88(M737BOARD *thisP)
{
    thisP->scale = thisP->time / 30.0f;
    fn_1_2618C(thisP->icon[thisP->kind], thisP->scale);
    thisP->scrollY = thisP->time / 15.0f;
    if (thisP->time < 15.0f) {
        thisP->warp = 0.1f * (thisP->time / 15.0f);
    } else {
        thisP->warp = 0.1f * (1.0f - (thisP->time - 15.0f) / 15.0f);
    }
    if (thisP->warp > 0.1f) {
        thisP->warp = 0.1f;
    }
    thisP->zoom = 1.0f - thisP->time / 30.0f;
    thisP->time++;
    if (!(thisP->time <= 30.0f)) {
        thisP->ready = 1;
        M737_SET_CB(thisP->state, lbl_1_data_6C8);
    }
}


#pragma dont_inline on
/* State: the icon shrinks away. */
void fn_1_11038(M737BOARD *thisP)
{
    u8 done;

    thisP->scale = thisP->scale + (f64)0.05f * -thisP->scale;
    done = 0;
    if (thisP->scale < 0.05f) {
        thisP->scale = 0.0f;
        done = 1;
    }
    fn_1_2618C(thisP->icon[thisP->kind], thisP->scale);
    if (done) {
        thisP->ready = 1;
        M737_SET_CB(thisP->state, lbl_1_data_6D4);
    }
}


#pragma dont_inline on
/* State: ripple pulse over 60 frames. */
void fn_1_11124(M737BOARD *thisP)
{
    if (thisP->time < 30.0f) {
        thisP->warp = 0.4f * (thisP->time / 30.0f);
    } else {
        thisP->warp = 0.4f * (1.0f - (thisP->time - 60.0f) / 30.0f);
    }
    if (thisP->warp > 0.4f) {
        thisP->warp = 0.4f;
    }
    thisP->zoom = 1.0f - thisP->time / 60.0f;
    thisP->time++;
    if (thisP->time > 60) {
        thisP->ready = 1;
        M737_SET_CB(thisP->state, lbl_1_data_6E0);
    }
}


#pragma dont_inline on
/* Hide all icons. */
void fn_1_112F4(M737BOARD *thisP)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        fn_1_25E30(thisP->icon[i], 1);
    }
}


#pragma dont_inline on
/* Shrink the current icon away. */
void fn_1_1134C(M737BOARD *thisP)
{
    thisP->scale = 1.0f;
    thisP->ready = 0;
    M737_SET_CB(thisP->state, lbl_1_data_6EC);
}


#pragma dont_inline off
/* First round: reset and show the first kind. */
void fn_1_113A8(M737BOARD *thisP)
{
    s32 i;
    s32 **dp;
    s32 *p;
    s32 idx;
    s32 *p0;
    s32 *p1;

    M737Board_Reset(thisP);
    thisP->time = 0;
    thisP->kind = -1;
    thisP->ready = 0;
    thisP->texNo = 1;
    thisP->scrollY = 0.0f;
    thisP->warp = 0.0f;
    thisP->scale = 0.0f;
    thisP->zoom = 0.0f;
    idx = thisP->next;
    dp = &thisP->order.data;
    p0 = *dp + idx;
    p1 = p0;
    p = p1;
    thisP->kind = *p;
    thisP->next++;
    for (i = 0; i < 6; i++) {
        fn_1_2618C(thisP->icon[i], thisP->scale);
        if (thisP->kind == i) {
            fn_1_25E68(thisP->icon[i], 1);
        } else {
            fn_1_25E30(thisP->icon[i], 1);
        }
    }
    fn_1_13F88(0x60F);
    M737_SET_CB(thisP->state, lbl_1_data_6BC);
}


#pragma dont_inline on
/* Start the ripple pulse. */
void fn_1_11558(M737BOARD *thisP)
{
    thisP->time = 0;
    thisP->ready = 0;
    thisP->texNo = 1;
    thisP->scrollY = 0.0f;
    thisP->warp = 0.0f;
    thisP->zoom = 0.0f;
    M737_SET_CB(thisP->state, lbl_1_data_6F8);
}


/* fn_1_115E4: from m781DLL fn_1_26D4 (same, 98.1%) */
#pragma cplusplus on
M737OWNER *fn_1_115E4(M737OWNER *self, s16 del)
{
    if (self != 0) {
        M737V8 *obj = (M737V8 *)self->obj;

        if (obj != 0) {
            obj = obj->Dtor(1);
        }
        if (del > 0) {
            fn_1_1812C(self);
        }
    }
    return self;
}
#pragma cplusplus reset


#pragma dont_inline on
void fn_1_11660(M737OWNER *thisP)
{
    fn_1_1168C(thisP, 0);
}


#pragma dont_inline on
void fn_1_1168C(M737OWNER *thisP, M737VOBJ2 *obj)
{
    thisP->obj = obj;
}


/* fn_1_11694: from m784DLL fn_1_1EE4 (ops, 100.0%) */
#pragma dont_inline off
M737VIEW *fn_1_11694(M737VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C = NULL;
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_116F0: from m784DLL fn_1_19B1C (same, 100.0%) */
#pragma dont_inline on
void *fn_1_116F0(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_1174C: from m784DLL SecToFramesF32 (ops, 100.0%) */
#pragma dont_inline on
f32 fn_1_1174C(f32 sec)
{
    return 60.0f * sec;
}


#pragma dont_inline off
/* Cell ctor: model copy, field registration, start position in the stack beside the field. */
M737PANEL *fn_1_11760(M737PANEL *thisP, M737MODELREC *src, s32 idx, s32 kind, Vec *home)
{
    /* stack objects, highest slot first */
    M737BOUND bd0;
    M737PTMF c0;
    M737PTMF a0;
    M737BOUND bd1;
    M737PTMF c1;
    M737PTMF a1;
    M737BOUND bd2;
    M737PTMF c2;
    M737PTMF a2;
    M737SPARK *sp;
    M737FIELD *field;
    M737BOUND *p10;
    M737BOUND *p11;
    M737BOUND *p12;
    M737PTMF *pc0;
    M737BOUND *p20;
    M737BOUND *p30;
    M737PTMF *pc1;
    M737BOUND *p21;
    M737BOUND *p31;
    M737PTMF *pc2;
    M737BOUND *p22;
    M737BOUND *p32;
    /* the field singleton copies sit below the spilled bind references */
    M737FIELD *volatile f0;
    M737FIELD *volatile f1;
    f32 x;
    f64 px;
    f64 py;

    fn_1_21CB4(&thisP->base, 3);
    fn_1_25C84(&thisP->mdl, src);
    thisP->base.vtbl = lbl_1_data_7EC;
    thisP->home = *home;
    thisP->idx = idx;
    thisP->kind = kind;
    thisP->stood = 0;
    thisP->near = 0;
    thisP->time = 0.0f;
    thisP->hidden = 0;
    thisP->claimed = 0;
    thisP->f54 = 0;
    thisP->step = 0;
    thisP->settled = 0;
    thisP->phase = 0;
    fn_1_20FE4(&thisP->bcast, 0);
    fn_1_26888(&thisP->mdl);
    fn_1_261C4(&thisP->mdl, 3);
    fn_1_261FC(&thisP->mdl, 3);
    fn_1_25E68(&thisP->mdl, 1);
    thisP->vel = -6.6666665f;
    a0 = *(M737PTMF *)&lbl_1_data_750;
    M737PtmfSet(&c0, a0);
    pc0 = &c0;
    bd0.mfn = c0;
    p10 = &bd0;
    bd0.obj = thisP;
    p20 = &bd0;
    p30 = &bd0;
    (void)pc0, (void)p10, (void)p10, (void)p20; // MATCH HACK
    fn_1_12B14(&thisP->bcast, p30, 1);
    a1 = *(M737PTMF *)&lbl_1_data_75C;
    M737PtmfSet(&c1, a1);
    pc1 = &c1;
    bd1.mfn = c1;
    p11 = &bd1;
    bd1.obj = thisP;
    p21 = &bd1;
    p31 = &bd1;
    (void)pc1, (void)p11, (void)p11, (void)p21; // MATCH HACK
    fn_1_12B14(&thisP->bcast, p31, 4);
    a2 = *(M737PTMF *)&lbl_1_data_768;
    M737PtmfSet(&c2, a2);
    pc2 = &c2;
    bd2.mfn = c2;
    p12 = &bd2;
    bd2.obj = thisP;
    p22 = &bd2;
    p32 = &bd2;
    (void)pc2, (void)p12, (void)p12, (void)p22; // MATCH HACK
    fn_1_12B14(&thisP->bcast, p32, 5);
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    fn_1_79DC(field, idx, home);
    fn_1_7A40(field, idx, kind);
    x = (thisP->idx / 9 != 0) ? 750.0f : -750.0f;
    px = x + ((thisP->idx & 1) ? 120.00001f : -120.00001f);
    py = 40.0f + 100.0f * (0.1f * ((thisP->idx % 9) / 2));
    thisP->pos.x = px;
    thisP->pos.y = py;
    thisP->pos.z = -300.0f;
    fn_1_25F50(&thisP->mdl, &thisP->pos);
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 180.0f;
    fn_1_25FE0(&thisP->mdl, &thisP->rot);
    sp = fn_1_1802C(sizeof(M737SPARK));
    if (sp != 0) {
        sp = fn_1_2198(sp, &thisP->home);
    }
    thisP->spark = sp;
    M737_SET_CB(thisP->state, lbl_1_data_774);
    return thisP;
}


#pragma dont_inline on
/* Cell dtor. */
M737PANEL *fn_1_11C7C(M737PANEL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_7EC;
        fn_1_2358(thisP->spark, 1);
        fn_1_21078(&thisP->bcast, -1);
        if (&thisP->mdl != 0) {
            if (&thisP->mdl != 0) {
                fn_1_25DE8(&thisP->mdl, -1);
            }
        }
        fn_1_21D90(&thisP->base, 0);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Cell update: run the state, clear the per-frame 'tried' flag. */
void fn_1_11D1C(register M737PANEL *thisP)
{
    if (fn_1_17EE4(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x88
            bl __ptmf_scall
            nop
        }
    }
    thisP->near = 0;
}


#pragma dont_inline on
/* State: idle. */
void fn_1_11D6C(M737PANEL *thisP)
{
}


#pragma dont_inline on
/* State (event 1): after a staggered delay rise out of the stack, fly to the home slot and land. */
void fn_1_11D70(M737PANEL *thisP)
{
    Vec tgt;
    Vec d;
    f32 dist;
    f32 m;

    if (!lbl_1_bss_69) {
        lbl_1_bss_68 = 0;
        lbl_1_bss_69 = 1;
    }
    thisP->time += 1.0 / 60.0;
    if (!(thisP->time < 0.2f * ((17 - thisP->idx) % 9))) {
        if (thisP->phase == 0) {
            thisP->pos.y += (200.0f - thisP->pos.y) / 6.0f;
            if (thisP->pos.y > 190.0f) {
                thisP->pos.y = 200.0f;
                thisP->phase++;
            }
        } else {
            tgt = thisP->home;
            tgt.y += 200.0f;
            thisP->rot.y += 0.1f * -thisP->rot.y;
            thisP->pos.x += 0.1f * (tgt.x - thisP->pos.x);
            thisP->pos.y += 0.1f * (tgt.y - thisP->pos.y);
            thisP->pos.z += 0.1f * (tgt.z - thisP->pos.z);
            PSVECSubtract(&tgt, &thisP->pos, &d);
            m = PSVECMag(&d);
            dist = m;
            if (dist < 1.0f) {
                thisP->rot.y = 0.0f;
                if (!lbl_1_bss_68) {
                    fn_1_13F88(0x60E);
                    lbl_1_bss_68 = 1;
                }
                M737_SET_CB(thisP->state, lbl_1_data_780);
            }
        }
        fn_1_25F50(&thisP->mdl, &thisP->pos);
        fn_1_25FE0(&thisP->mdl, &thisP->rot);
    }
}


#pragma dont_inline on
/* State: flip over and drop into the water at the home slot (splash). */
void fn_1_12074(M737PANEL *thisP)
{
    thisP->rot.z += -6.0;
    if (thisP->rot.z < 0.0f) {
        thisP->rot.z = 0.0f;
    }
    thisP->pos.y += -5.0;
    if (thisP->pos.y < -5.0f) {
        thisP->pos.x = thisP->home.x;
        thisP->pos.y = thisP->home.y;
        thisP->pos.z = thisP->home.z;
        thisP->pos.y = -5.0f;
        fn_1_1C8DC(2, 0, (s32 *)&thisP->pos, 0.0f);
        fn_1_26980(&thisP->mdl);
        fn_1_269B0(&thisP->mdl);
        M737_SET_CB(thisP->state, lbl_1_data_78C);
    }
    fn_1_25F50(&thisP->mdl, &thisP->pos);
    fn_1_25FE0(&thisP->mdl, &thisP->rot);
}


#pragma dont_inline on
void fn_1_121B8(M737PANEL *thisP, u8 on, s32 team)
{
    thisP->stood = on;
}


#pragma dont_inline on
void fn_1_121C0(M737PANEL *thisP, u8 on, s32 team)
{
    thisP->near = on;
}


#pragma dont_inline on
/* State: idle. */
void fn_1_121C8(M737PANEL *thisP)
{
}


#pragma dont_inline on
/* State: shrink away, then settled. */
void fn_1_121CC(M737PANEL *thisP)
{
    if (fn_1_12600(thisP)) {
        thisP->settled = 1;
        M737_SET_CB(thisP->state, lbl_1_data_798);
    }
}


#pragma dont_inline on
/* State (claimed): shrink, hop to the team's score slot in an arc, splash, grow back. */
void fn_1_12248(M737PANEL *thisP)
{
    u8 done = 0;
    M737FIELD *f0 = lbl_1_bss_0;
    M737FIELD *f1 = f0;
    M737FIELD *volatile field = f1;
    s32 k;
    Vec d;
    Vec p;
    f32 dist;
    f32 t;
    f32 h;
    f32 m;
    f32 m2;

    switch (thisP->step) {
        case 0:
            if (!fn_1_12600(thisP)) {
                break;
            }
            k = thisP->rank + (thisP->slot & 2);
            thisP->home.x = lbl_1_rodata_524[k].x;
            thisP->home.y = lbl_1_rodata_524[k].y;
            thisP->home.z = lbl_1_rodata_524[k].z;
            thisP->home.y = thisP->pos.y;
            PSVECSubtract(&thisP->home, &thisP->pos, &thisP->hop);
            m = PSVECMag(&thisP->hop);
            thisP->hopLen = m;
            PSVECScale(&thisP->hop, &thisP->hop, 1.0f / 30.0f);
            fn_1_2788(thisP->spark, &thisP->pos);
            thisP->step++;
        case 1:
            thisP->pos.x += thisP->hop.x;
            thisP->pos.z += thisP->hop.z;
            p.x = thisP->pos.x;
            p.y = thisP->pos.y;
            p.z = thisP->pos.z;
            p.y = thisP->home.y;
            PSVECSubtract(&thisP->home, &p, &d);
            m2 = PSVECMag(&d);
            dist = m2;
            if (dist / thisP->hopLen - 0.5f < 0.0f) {
                t = -(dist / thisP->hopLen - 0.5f);
            } else {
                t = dist / thisP->hopLen - 0.5f;
            }
            h = 2.0f * t;
            thisP->pos.y = 200.0f - 100.0f * h;
            if (dist < 50.0f) {
                k = thisP->rank + (thisP->slot & 2);
                thisP->pos.x = lbl_1_rodata_524[k].x;
                thisP->pos.y = lbl_1_rodata_524[k].y;
                thisP->pos.z = lbl_1_rodata_524[k].z;
                done = 1;
            }
            fn_1_2704(thisP->spark, &thisP->pos);
            fn_1_25F50(&thisP->mdl, &thisP->pos);
            if (!done) {
                break;
            }
            fn_1_1C8DC(2, 2, (s32 *)&thisP->pos, 0.0f);
            fn_1_25E30(&thisP->mdl, 0x400000);
            fn_1_25E68(&thisP->mdl, 1);
            thisP->settled = 1;
            thisP->step++;
        case 2:
            if (fn_1_126DC(thisP)) {
                fn_1_291C(thisP->spark);
                M737_SET_CB(thisP->state, lbl_1_data_7A4);
                thisP->step++;
            }
            break;
    }
}


#pragma dont_inline on
/* Shrink step; TRUE (and hidden) when gone. */
u8 fn_1_12600(M737PANEL *thisP)
{
    u8 done = 0;
    double sx;
    double sz;
    Vec s;

    thisP->size -= 1.0f / 24.0f;
    if (thisP->size < 0.1f) {
        thisP->size = 0.0f;
        fn_1_25E30(&thisP->mdl, 1);
        done = 1;
    }
    sz = thisP->size;
    sx = thisP->size;
    s.x = sx;
    s.y = 1.0f;
    s.z = sz;
    fn_1_260FC(&thisP->mdl, &s);
    return done;
}


#pragma dont_inline on
/* Grow step; TRUE when full size. */
u8 fn_1_126DC(M737PANEL *thisP)
{
    u8 done = 0;
    double sx;
    double sz;
    Vec s;

    thisP->size += 1.0f / 24.0f;
    if (thisP->size > 1.0f) {
        thisP->size = 1.0f;
        done = 1;
    }
    sz = thisP->size;
    sx = thisP->size;
    s.x = sx;
    s.y = 1.0f;
    s.z = sz;
    fn_1_260FC(&thisP->mdl, &s);
    return done;
}


#pragma dont_inline on
void fn_1_127AC(M737PANEL *thisP)
{
    if (thisP->claimed == 1) {
        return;
    }
}


#pragma dont_inline on
/* Claimed by the player in slot: close the cell, ding, and hop to the team's score slot. */
void fn_1_127BC(M737PANEL *thisP, s32 slot)
{
    M737FIELD *f0;
    M737FIELD *f1;
    M737FIELD *field;

    thisP->claimed = 1;
    thisP->size = 1.0f;
    thisP->slot = slot;
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    thisP->rank = fn_1_78D8(field, thisP->slot / 2);
    fn_1_7A60(field, thisP->idx, 0);
    fn_1_15214(2, 0x613, &thisP->pos);
    M737_SET_CB(thisP->state, lbl_1_data_7B0);
}


#pragma dont_inline on
/* Sink the cell (it is hidden from play). */
void fn_1_128A8(M737PANEL *thisP)
{
    M737FIELD *field;
    M737FIELD *f0;
    M737FIELD *f1;

    thisP->size = 1.0f;
    thisP->hidden = 1;
    f0 = lbl_1_bss_0;
    f1 = f0;
    field = f1;
    fn_1_7A60(field, thisP->idx, 0);
    M737_SET_CB(thisP->state, lbl_1_data_7BC);
}


#pragma dont_inline on
void fn_1_1295C(M737PANEL *thisP)
{
    fn_1_25E30(&thisP->mdl, 1);
}


#pragma dont_inline on
/* Event 1 (intro): rise sound once, then rise. */
void fn_1_1298C(M737PANEL *thisP)
{
    if (!lbl_1_bss_6B) {
        lbl_1_bss_6A = 0;
        lbl_1_bss_6B = 1;
    }
    if (!lbl_1_bss_6A) {
        fn_1_13F88(0x60D);
        lbl_1_bss_6A = 1;
    }
    M737_SET_CB(thisP->state, lbl_1_data_7C8);
}


#pragma dont_inline on
/* Event 4 (next round): reset the flags of visible cells. */
void fn_1_12A50(M737PANEL *thisP)
{
    if (thisP->hidden != 1) {
        thisP->stood = 0;
        thisP->near = 0;
        thisP->settled = 0;
        thisP->claimed = 0;
        M737_SET_CB(thisP->state, lbl_1_data_7D4);
    }
}


#pragma dont_inline on
/* Event 5 (play): clear the flags. */
void fn_1_12AC0(M737PANEL *thisP)
{
    thisP->stood = 0;
    thisP->near = 0;
    M737_SET_CB(thisP->state, lbl_1_data_7E0);
}


/* fn_1_12B14: from m782DLL fn_1_39A8 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_12B14(M737BCAST *b, M737BOUND *bound, s32 key)
{
    M737FUNCTOR *f = fn_1_1802C(sizeof(M737FUNCTOR));

    if (f != 0) {
        M737FUNCTOR *g = f;
        M737FUNCTOR *h;

        g->vtbl = (void *)&lbl_1_data_F4;
        g->vtbl = (void *)&lbl_1_data_7FC;
        g->bound.mfn = bound->mfn;
        g->bound.obj = bound->obj;
        h = g;
        f = h;
    }
    fn_1_211B8(b, f, key);
}


/* fn_1_12BC4: from m782DLL fn_1_DC (ops, 100.0%) */
#pragma dont_inline on
M737CTL *fn_1_12BC4(M737CTL *ctl, s16 del)
{
    if (ctl != 0) {
        ctl->vtbl = (void *)lbl_1_data_7FC;
        if (ctl != 0) {
            ctl->vtbl = (void *)&lbl_1_data_F4;
        }
        if (del > 0) {
            fn_1_1812C(ctl);
        }
    }
    return ctl;
}


/* fn_1_12C30: from m782DLL fn_1_7790 (same, 100.0%) */
#pragma dont_inline on
void fn_1_12C30(register M737FUNCTOR *fp, register void *ap)
{
    register M737FUNCTOR *f = fp;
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


/* fn_1_12C7C: from m782DLL fn_1_8BB8 (same, 100.0%) */
#pragma dont_inline on
void fn_1_12C7C(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_13080(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}


/* fn_1_12D30: from m782DLL fn_1_8C6C (same, 100.0%) */
#pragma dont_inline on
void fn_1_12D30(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_13080(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}


/* fn_1_12E0C: from m782DLL fn_1_8D48 (same, 100.0%) */
#pragma dont_inline on
void fn_1_12E0C(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_13080(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}


/* fn_1_12EE8: from m782DLL fn_1_8D48 (same, 100.0%) */
#pragma dont_inline on
void fn_1_12EE8(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_13080(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}


/* fn_1_12FC4: from m782DLL fn_1_8F00 (same, 100.0%) */
#pragma dont_inline on
void fn_1_12FC4(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_13080(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}


#pragma cplusplus on
/* Range of the pivot jitter: a C++ const, so it folds to a converted constant (cost 1, not 0). */
static const s32 M737_SORT_JITTER = 5;

/* std::sort<int *> (MSL): quicksort with a pseudo random median-of-three pivot, selection sort below 21. */
void fn_1_13080(s32 *first, s32 *last)
{
    M737CMP pred1;
    M737CMP pred3;
    M737CMP pred2;
    u8 lessA; /* MATCH HACK */
    u8 lessB;
    s32 *m;
    s32 *c;
    s32 n;
    M737CMP *p3a;
    s32 *b;
    s32 tmp;
    M737CMP *pp;
    M737CMP *p3b;
    M737CMP *p3c;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_13AE8(first, last);
            break;
        }
        if (!lbl_1_bss_74) {
            lbl_1_bss_70 = -4;
            lbl_1_bss_74 = 1;
        }
        m = first + (n / 4 + lbl_1_bss_70 % M737_SORT_JITTER);
        if (++lbl_1_bss_70 >= 5) {
            lbl_1_bss_70 = -4;
        }
        b = first + (n * 3 / 4 + lbl_1_bss_70 % M737_SORT_JITTER);
        if (++lbl_1_bss_70 >= 5) {
            lbl_1_bss_70 = -4;
        }
        c = last - 1;
        fn_1_132E4(m, b, c);
        pred1.less = lessA;
        pred1.pivot = c;
        pp = &pred1;
        m = fn_1_133D4(first, c, pp);
        if (m == first) {
            tmp = *m;
            *m = *c;
            *c = tmp;
            m++;
            pred2.less = lessB;
            pred2.pivot = first;
            pred3.less = pred2.less;
            pred3.pivot = pred2.pivot;
            p3a = &pred3;
            p3b = &pred3;
            p3c = &pred3;
            (void)p3a; /* MATCH HACK */
            (void)p3b; /* MATCH HACK */
            m = fn_1_13700(m, last, p3c);
            first = m;
        } else if (m - first < last - m) {
            fn_1_13080(first, m);
            first = m;
        } else {
            fn_1_13080(m, last);
            last = m;
        }
    }
}
#pragma cplusplus reset

/* Order a, b and c so that the median of the three ends up in c. */
#define M783_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }
void fn_1_132E4(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M783_SWAP(a, b);
        } else {
            if (*b < *a) {
                M783_SWAP(a, b);
            }
            if ((u8)ac) {
                M783_SWAP(b, c);
            } else {
                M783_SWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
#pragma cplusplus on
static u8 M737_Lt0(s32 *a, s32 *b)
{
    return (bool)(*a < *b); // MATCH HACK
}

static u8 M737_Lt1(M737CMP *c, s32 *a)
{
    return M737_Lt0(a, c->pivot);
}
#pragma cplusplus reset

static u8 M737_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M737_Gt1(M737CMP *c, s32 *a)
{
    return M737_Gt0(c->pivot, a);
}

/* Empty comparator functor (std::less<int>), passed by value. */
#pragma cplusplus on
typedef struct M737Less_s {
    M737Less_s() { }
} M737LESS;
#pragma cplusplus reset

/* std::swap<int> and std::iter_swap. */
static void M737_IntSwap(s32 *a, s32 *b)
{
    s32 tmp = *a;

    *a = *b;
    *b = tmp;
}

static void M737_IterSwap(s32 *a, s32 *b)
{
    M737_IntSwap(a, b);
}

/* Unguarded partition loop: first..last hold a value on each side of the pivot. */
static s32 *M737_PartLt(s32 *first, s32 *last, M737CMP *cmp, M737LESS lt)
{
    s32 *i;
    s32 *j;

    for (;;) {
        while (M737_Lt1(cmp, first)) {
            first++;
        }
        while (!M737_Lt1(cmp, --last)) {
        }
        if (first < last) {
            M737_IterSwap(first, last);
            first++;
        } else {
            return first;
        }
    }
}

/* Partition with the predicate x < *piv. */
#pragma cplusplus on
s32 *fn_1_133D4(s32 *first, s32 *last, M737CMP *cmp)
{
    u8 a;
    bool b;

    if (first == last) {
        return first;
    }
    a = M737_Lt1(cmp, first);
    b = !M737_Lt1(cmp, --last);
    if (a && b) {
        return M737_PartLt(++first, last, cmp, M737LESS());
    } else if (b) {
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                break;
            }
        } while (!(M737_Lt1(cmp, last)));
        if (first == last) {
            return first;
        }
    } else if (a) {
        last++;
        first++;
        while (first != last && M737_Lt1(cmp, first)) {
            first++;
        }
        if (first == last) {
            return first;
        }
        last--;
    }
    M737_IterSwap(first, last);
    {
        return M737_PartLt(++first, last, cmp, M737LESS());
    }
}
#pragma cplusplus reset
#pragma dont_inline off

/* !(*piv < x): the predicate of the second partition. */
static u8 M737_Ge1(M737CMP *c, s32 *x)
{
    return !M737_Gt1(c, x);
}

/* Unguarded partition loop for M737_Ge1. */
static s32 *M737_PartGe(s32 *first, s32 *last, M737CMP *cmp, M737LESS lt)
{
    for (;;) {
        while (M737_Ge1(cmp, first)) {
            first++;
        }
        while (!M737_Ge1(cmp, --last)) {
        }
        if (first < last) {
            M737_IterSwap(first, last);
            first++;
        } else {
            return first;
        }
    }
}

/* std::partition with !(*pivot < x): moves the values equal to the pivot to the front. */
#pragma cplusplus on
s32 *fn_1_13700(s32 *first, s32 *last, M737CMP *cmp)
{
    u8 a;
    bool b;

    if (first == last) {
        return first;
    }
    a = M737_Ge1(cmp, first);
    b = !M737_Ge1(cmp, --last);
    if (a && b) {
        return M737_PartGe(++first, last, cmp, M737LESS());
    } else if (b) {
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                break;
            }
        } while (!M737_Ge1(cmp, last));
        if (first == last) {
            return first;
        }
    } else if (a) {
        last++;
        first++;
        while (first != last && M737_Ge1(cmp, first)) {
            first++;
        }
        if (first == last) {
            return first;
        }
        last--;
    }
    M737_IterSwap(first, last);
    {
        return M737_PartGe(++first, last, cmp, M737LESS());
    }
}
#pragma cplusplus reset


/* fn_1_13AE8: from m782DLL fn_1_9A24 (same, 100.0%) */
#pragma dont_inline on
void fn_1_13AE8(s32 *first, s32 *last)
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
                M737_SWAP(m3, first);
            }
            first++;
        }
    }
}


/* fn_1_13B88: from m784DLL fn_1_BC50 (same, 100.0%) */
#pragma dont_inline off
HU3D_CAMERA *fn_1_13B88(u16 mask)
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


/* fn_1_13BEC: from m784DLL fn_1_BCB4 (ops, 100.0%) */
#pragma dont_inline off
M737SNDVIEW *fn_1_13BEC(u16 mask)
{
    s32 i;
    M737SNDVIEW *v;

    v = lbl_1_data_810;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_810;
}


/* fn_1_13C50: from m784DLL fn_1_BD18 (ops, 99.8%) */
#pragma dont_inline off
f32 fn_1_13C50(Vec *pos, Vec *out, HU3D_CAMERA *cam, M737SNDVIEW *view)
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


/* fn_1_13DA4: from m784DLL fn_1_BE6C (ops, 100.0%) */
#pragma dont_inline off
s16 fn_1_13DA4(f32 dist)
{
    M737RANGE *r = &lbl_1_data_8D0;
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


/* fn_1_13E98: from m784DLL fn_1_BF60 (ops, 100.0%) */
#pragma dont_inline off
s16 fn_1_13E98(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}


/* fn_1_13F88: from m784DLL fn_1_C050 (same, 100.0%) */
#pragma dont_inline off
s32 fn_1_13F88(s32 id)
{
    return HuAudFXPlay(id);
}


/* fn_1_13FB0: from m784DLL fn_1_C078 (same, 100.0%) */
#pragma dont_inline off
void fn_1_13FB0(s32 id)
{
    HuAudFXStop(id);
}


/* fn_1_13FD8: from m784DLL fn_1_C0A0 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_13FD8(s32 lo, s32 hi, f32 far, f32 near)
{
    M737RANGE *r = &lbl_1_data_8D0;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}


/* fn_1_14004: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline off
void fn_1_14004(void)
{
}


/* fn_1_14008: from m784DLL fn_1_C0D0 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_14008(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M737SNDVIEW *v;
    s32 i;

    v = lbl_1_data_810;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}


/* fn_1_14068: from m784DLL fn_1_C130 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_14068(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_14008(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_14008(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_14008(1, 0x30, 0x40, 0.59999996f);
        fn_1_14008(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_14008(5, 0x30, 0x40, 1.2f);
        fn_1_14008(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_14008(1, 0x30, 0x38, 0.29999998f);
        fn_1_14008(2, 0x38, 0x40, 0.29999998f);
        fn_1_14008(4, 0x40, 0x48, 0.29999998f);
        fn_1_14008(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}


/* fn_1_14490: from m784DLL fn_1_C558 (ops, 100.0%) */
#pragma dont_inline off
s16 fn_1_14490(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_13B88(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_13DA4(PSVECMag(&d));
}


/* fn_1_14614: from m784DLL fn_1_C6DC (ops, 99.6%) */
#pragma dont_inline off
s16 fn_1_14614(u16 mask, Vec *pos)
{
    M737SNDVIEW *view = fn_1_13BEC(mask);
    Vec out;

    M737_Proj(pos, &out, fn_1_13B88(mask), view);
    return fn_1_13E98(&out.x, (s32 *)view);
}


/* fn_1_148AC: from m784DLL fn_1_C974 (ops, 96.9%) */
#pragma dont_inline off
void fn_1_148AC(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M737SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_13BEC(mask);
    dist = M737_Proj(pos, &out, fn_1_13B88(mask), view);
    *vol = fn_1_13DA4(dist);
    *pan = fn_1_13E98(&out.x, (s32 *)view);
}


/* fn_1_14C8C: from m784DLL fn_1_CD54 (ops, 92.3%) */
#pragma dont_inline off
void fn_1_14C8C(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_14614(mask, pos));
}


/* fn_1_14F4C: from m784DLL fn_1_D014 (ops, 92.4%) */
#pragma dont_inline off
void fn_1_14F4C(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_14614(mask, pos), delay);
}


/* fn_1_15214: from m784DLL fn_1_D2DC (ops, 94.4%) */
#pragma dont_inline off
void fn_1_15214(u16 mask, s32 id, Vec *pos)
{
    s32 vol;
    s32 pan;

    fn_1_148AC(mask, pos, &vol, &pan);
    HuAudFXPlayVolPan(id, vol, pan);
}


/* fn_1_1560C: from m784DLL fn_1_D6D4 (ops, 96.5%) */
#pragma dont_inline off
void fn_1_1560C(u16 mask, s32 id, Vec *pos, u16 delay)
{
    s32 vol;
    s32 pan;

    fn_1_148AC(mask, pos, &vol, &pan);
    HuAudFXPlayDelayVolPan(id, vol, pan, delay);
}


/* fn_1_15A0C: from m784DLL fn_1_DAD4 (ops, 92.5%) */
#pragma dont_inline off
s16 fn_1_15A0C(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_14614(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}


/* fn_1_15CDC: from m784DLL fn_1_CD54 (ops, 92.3%) */
#pragma dont_inline off
void fn_1_15CDC(u16 mask, s32 id, Vec *pos)
{
    CharModelVoicePanSet(id, fn_1_14614(mask, pos));
}


/* fn_1_15F9C: from m784DLL fn_1_E064 (ops, 100.0%) */
#pragma dont_inline off
s32 fn_1_15F9C(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_13B88(mask);
    Vec d;
    s16 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_13DA4(PSVECMag(&d));
    return HuAudFXVolSet(id, (s32)vol) == 0;
}


/* fn_1_1613C: from m784DLL fn_1_E204 (ops, 98.9%) */
#pragma dont_inline off
void fn_1_1613C(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_13B88(mask);
    Vec d;
    s16 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_13DA4(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, (s32)vol);
}


/* fn_1_162D4: from m784DLL fn_1_E39C (ops, 91.6%) */
#pragma dont_inline off
void fn_1_162D4(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_14614(mask, pos));
    CharModelVoiceVolSet(charNo, fn_1_14490(mask, pos));
}


/* fn_1_16720: from m784DLL fn_1_E7E8 (same, 100.0%) */
#pragma dont_inline on
s32 fn_1_16720(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}


/* fn_1_16758: from m784DLL fn_1_FA50 (ops, 98.1%) */
#pragma dont_inline on
void fn_1_16758(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_78;

    if (m == 0) {
        u8 cmp[2];

        n = fn_1_1802C(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_78 = self;
            base = self;
            fn_1_17504(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}


/* fn_1_167D8: from m784DLL fn_1_FAD0 (same, 100.0%) */
#pragma dont_inline off
SPRCACHE *fn_1_167D8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_17098(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1812C(m);
        }
    }
    return m;
}


/* fn_1_1685C: from m784DLL fn_1_FB54 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_1685C(void)
{
    SPRCACHE *t = lbl_1_bss_78;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_17098(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_78 = NULL;
        }
        fn_1_1812C(m);
    }
}


/* fn_1_168F8: from m784DLL fn_1_FBF0 (ops, 99.0%) */
#pragma dont_inline off
ANIMDATA *fn_1_168F8(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_78;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_16F8C(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&fn_1_16E64((REGMAP *)m, (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}


/* fn_1_169B8: from m784DLL fn_1_FA50 (ops, 98.1%) */
#pragma dont_inline on
void fn_1_169B8(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_78;

    if (m == 0) {
        u8 cmp[2];

        n = fn_1_1802C(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_78 = self;
            base = self;
            fn_1_17504(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}


/* fn_1_16A38: from m784DLL fn_1_FB54 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_16A38(void)
{
    SPRCACHE *t = lbl_1_bss_78;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_17098(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_78 = NULL;
        }
        fn_1_1812C(m);
    }
}


/* fn_1_16AD4: from m784DLL fn_1_FDCC (ops, 96.7%) */
#pragma dont_inline off
void fn_1_16AD4(s32 *ids, s32 volatile count)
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
        a = lbl_1_bss_78;
        b = a;
        m = b;
        m2 = m;
        fn_1_16F8C(&it.n, m2, &k);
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
            vp = (ANIMDATA **)&fn_1_16E64((REGMAP *)m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}


/* fn_1_16BC4: from m784DLL fn_1_FEBC (ops, 97.3%) */
#pragma dont_inline off
ANIMDATA *fn_1_16BC4(s32 id)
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
        SPRCACHE *a = lbl_1_bss_78;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_16F8C(&it.n, m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&fn_1_16E64((REGMAP *)m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}


/* fn_1_16CA0: from m784DLL fn_1_FF98 (ops, 97.6%) */
#pragma dont_inline off
void fn_1_16CA0(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT)
{
    /* stack objects, highest slot first */
    SPRITER end;
    SPRITER it;
    SPRITER cur;
    s32 k;
    SPRCACHE *volatile b;
    SPRNODE **volatile er;
    ANIMDATA **volatile vp;
    ANIMDATA *an;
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
    a = lbl_1_bss_78;
    b = a;
    m = b;
    m2 = m;
    fn_1_16F8C(&it.n, m2, &k);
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
        vp = (ANIMDATA **)&fn_1_16E64((REGMAP *)m3, (s32 *)&k)->val;
        vp2 = vp;
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    an = ret;
    if (bmp < 0) {
        idx = 0;
    } else {
        if (bmp >= an->bmpNum) {
            t = an->bmpNum - 1;
        } else {
            t = bmp;
        }
        idx = t;
    }
    idx2 = idx;
    HuSprTexLoad(an, (s16)idx2, (s16)texMap, wrapS, wrapT, 1);
}


/* fn_1_16DE8: from m784DLL fn_1_100E0 (same, 100.0%) */
#pragma dont_inline off
SPRCACHE *fn_1_16DE8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_17098(m, *q);
        }
        if (del > 0) {
            fn_1_1812C(m);
        }
    }
    return m;
}


/* REGPAIR(key, val) constructor. */
#pragma dont_inline off
static REGPAIR *RegPairInit(REGPAIR *p, s32 *k, void **v)
{
    p->key = *k;
    p->val = *v;
    return p;
}


/* fn_1_16E64: from m782DLL fn_1_1A190 (same, 88.9%) */
#pragma dont_inline off
REGPAIR *fn_1_16E64(REGMAP *m, s32 *key)
{
    REGNODE *pred = NULL;
    REGNODE **ra = &m->root;
    REGNODE *parent = (REGNODE *)ra;
    u8 left;
    u8 upd;
    REGNODE **cr = &m->root;
    REGNODE **cr2 = cr;
    REGNODE *cur = *cr2;
    void *volatile nv; /* MATCH HACK */
    u8 *cp;
    u8 *volatile c; /* MATCH HACK */
    u8 *cp2;
    u8 *volatile c2; /* MATCH HACK */
    REGPAIR pair;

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
        return &fn_1_17544(m, parent, left, upd, RegPairInit(&pair, key, (void **)&nv))->pair;
    }
    return &pred->pair;
}


/* fn_1_16F8C: from m781DLL fn_1_104D4 (same, 85.2%) */
#pragma dont_inline off
void fn_1_16F8C(SPRNODE **volatile out, SPRCACHE *m, s32 *key)
{
    u8 *volatile c;
    u8 *volatile c2;
    u8 *volatile c1;
    SPRNODE *volatile e;
    SPRNODE **volatile ot;
    SPRNODE **volatile otb;
    SPRNODE *cur;
    SPRNODE *best;
    SPRNODE **ob;
    SPRNODE **o;
    SPRNODE **rp;
    SPRNODE **o2;
    SPRNODE **volatile *po;
    SPRNODE **o2b;
    SPRNODE *e2;
    SPRNODE **ra;
    SPRNODE **ba;
    u8 *cp;
    SPRNODE **ea;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (SPRNODE *)ba;
    while (cur != 0) {
        cp = &m->cmp;
        c = cp;
        if ((u8)(cur->pair.key < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (SPRNODE *)ea || (c1 = &m->cmp, c2 = c1, (u8)(*key < best->pair.key) != 0)) {
        e = (SPRNODE *)&m->root;
        e2 = e;
        o = out;
        *o = e2;
        ot = o;
        o2 = ot;
        (void)o2; /* MATCH HACK */
        (void)o2;
        po = (SPRNODE ***)&out;
        /* MATCH HACK */
        (void)po;
        (void)po;
        asm { opword 0x80790000 }
    } else {
        ob = out;
        *ob = best;
        otb = ob;
        o2b = otb;
        (void)o2b; /* MATCH HACK */
    }
}


/* fn_1_17098: from m784DLL fn_1_10390 (same, 95.1%) */
#pragma dont_inline on
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_17CDC(m); \
    fn_1_17CD8(&m->root); \
    fn_1_1812C(a);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_17500(m); \
    fn_1_174F8(m); \
    fn_1_1812C(b);
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_17098(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17098(m, (c)->right); \
    } \
    fn_1_17500(m); \
    fn_1_17D08(m, &(c)->pair); \
    fn_1_17CE0(fn_1_174F8(m), (c), 1);
void fn_1_17098(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17098(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17098(m, (c)->right);      }      fn_1_17D08(fn_1_17500(m), &(c)->pair);      fn_1_17CE0(fn_1_174F8((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17098(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17098(m, (c)->right);      }      fn_1_17D08(fn_1_17500(m), &(c)->pair);      fn_1_17CE0(fn_1_174F8((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_17500(m);      fn_1_174F8((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17098(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17098(m, (c)->right);      }      fn_1_17D08(fn_1_17500(m), &(c)->pair);      fn_1_17CE0(fn_1_174F8((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17098(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17098(m, (c)->right);      }      fn_1_17D08(fn_1_17500(m), &(c)->pair);      fn_1_17CE0(fn_1_174F8((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_17500(m);      fn_1_174F8((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      fn_1_17CDC(m);      fn_1_17CD8(&m->root);      fn_1_1812C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17098(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17098(m, (c)->right);      }      fn_1_17D08(fn_1_17500(m), &(c)->pair);      fn_1_17CE0(fn_1_174F8((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17098(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17098(m, (c)->right);      }      fn_1_17D08(fn_1_17500(m), &(c)->pair);      fn_1_17CE0(fn_1_174F8((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_17500(m);      fn_1_174F8((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17098(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17098(m, (c)->right);      }      fn_1_17D08(fn_1_17500(m), &(c)->pair);      fn_1_17CE0(fn_1_174F8((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17098(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17098(m, (c)->right);      }      fn_1_17D08(fn_1_17500(m), &(c)->pair);      fn_1_17CE0(fn_1_174F8((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_17500(m);      fn_1_174F8((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      fn_1_17CDC(m);      fn_1_17CD8(&m->root);      fn_1_1812C(a);
    }
    (void)n;
    fn_1_1812C(n);
}
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3


/* fn_1_174F8: from m784DLL fn_1_17798 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_174F8(void *p)
{
    return (u8 *)p + 4;
}


/* fn_1_17500: from m784DLL fn_1_177A0 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_17500(void *p)
{
    return p;
}


/* fn_1_17504: from m784DLL fn_1_107FC (same, 100.0%) */
#pragma dont_inline on
void fn_1_17504(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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


/* fn_1_17544: from m708DLL fn_1_18118 (ops, 99.0%) */
#pragma dont_inline on
REGNODE *fn_1_17544(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, REGPAIR *pair)
{
    REGNODE *n;
    REGNODE *n2;
    REGNODE *n3;
    REGMAP *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], "tree::insert length error\n");
        fn_800F6464();
    }
    {
        REGNODE **ra = &m->root;
        REGNODE **volatile rv = ra;
    }
    n = fn_1_1802C(0x14);
    if (n == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        REGPAIR *volatile dst = &n3->pair;
        REGPAIR *d = dst;

        if (d != 0) {
            REGPAIR *d2 = d;
            REGPAIR *volatile r1;
            REGPAIR *volatile r2;

            d2->key = pair->key;
            d2->val = pair->val;
            r1 = d2;
            r2 = r1;
            d = r2;
        }
        (void)d; // MATCH HACK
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
        REGNODE **volatile rp = &m->root;
        REGNODE **r = rp;

        fn_1_176AC((SPRNODE *)n3, (SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}


/* fn_1_176AC: from m781DLL fn_1_68F4 (same, 94.8%) */
#pragma dont_inline off
void fn_1_176AC(SPRNODE *x, SPRNODE *root)
{
    /* stack objects, highest slot first */
    u32 *volatile qB8;
    u32 *volatile qB4;
    SPRNODE *volatile pB0;
    u32 *volatile qAC;
    u32 *volatile qA8;
    SPRNODE *volatile vA4;
    SPRNODE *volatile vA0;
    SPRNODE *volatile v9C;
    SPRNODE *volatile v98;
    SPRNODE *volatile v94;
    SPRNODE *volatile v90;
    SPRNODE *volatile v8C;
    SPRNODE *volatile v88;
    SPRNODE *volatile v84;
    SPRNODE *volatile v80;
    SPRNODE *volatile v7C;
    SPRNODE *volatile v78;
    SPRNODE *volatile v74;
    SPRNODE *volatile v70;
    SPRNODE *volatile v6C;
    SPRNODE *volatile v68;
    SPRNODE *volatile v64;
    SPRNODE *volatile v60;
    SPRNODE *volatile v5C;
    SPRNODE *volatile v58;
    SPRNODE *volatile v54;
    SPRNODE *volatile v50;
    SPRNODE *volatile v4C;
    SPRNODE *volatile v48;
    SPRNODE *volatile v44;
    SPRNODE *volatile v40;
    SPRNODE *volatile v3C;
    SPRNODE *volatile v38;
    SPRNODE *volatile v34;
    SPRNODE *volatile v30;
    SPRNODE *volatile v2C;
    SPRNODE *volatile v28;
    SPRNODE *volatile v24;
    SPRNODE *volatile v20;
    SPRNODE *volatile v1C;
    SPRNODE *volatile v18;
    SPRNODE *volatile v14;
    u8 volatile b12;
    u8 volatile b11;
    u8 volatile b10;
    u8 volatile bF;
    u8 volatile bE;
    u8 volatile bD;
    u8 volatile bC;
    SPRNODE *u;
    SPRNODE *u2;
    SPRNODE *t1;
    SPRNODE *t2;
    SPRNODE *t3;
    SPRNODE *t4;
    SPRNODE *t5;
    SPRNODE *t6;
    SPRNODE *r;
    u32 *q1;
    u32 *q2;
    u32 *q3;
    u32 *q4;
    u32 *q5;

    x->parent |= 1;
    goto test;
body:
    vA4 = SPR_PARR(x);
    q1 = &vA4->parent;
    vA0 = (SPRNODE *)(*q1 & ~1);
    v9C = vA0;
    v98 = SPR_PARR(x);
    if (v98 == v9C->left) {
        v94 = SPR_PARR(x);
        q2 = &v94->parent;
        v90 = (SPRNODE *)(*q2 & ~1);
        v8C = v90;
        u = v8C->right;
        if (u != 0) {
            b12 = (u8)((u->parent & 1) != 0);
            b11 = (u8)(b12 & 0xFF);
            if (b11 == 1) {
                v88 = SPR_PARR(x);
                t1 = v88;
                t1->parent &= ~1;
                u->parent &= ~1;
                v84 = SPR_PARR(x);
                q3 = &v84->parent;
                v80 = (SPRNODE *)(*q3 & ~1);
                v7C = v80;
                x = v7C;
                x->parent |= 1;
                goto test;
            }
        }
        v78 = SPR_PARR(x);
        if (x == v78->right) {
            v74 = SPR_PARR(x);
            x = v74;
            fn_1_17BB4(x, &root);
        }
        v70 = SPR_PARR(x);
        t2 = v70;
        t2->parent &= ~1;
        v6C = SPR_PARR(x);
        qAC = &v6C->parent;
        v68 = (SPRNODE *)(*qAC & ~1);
        v64 = v68;
        t3 = v64;
        t3->parent |= 1;
        v60 = SPR_PARR(x);
        q4 = &v60->parent;
        v5C = (SPRNODE *)(*q4 & ~1);
        v58 = v5C;
        fn_1_17AEC(v58, &root);
    } else {
        v54 = SPR_PARR(x);
        q5 = &v54->parent;
        v50 = (SPRNODE *)(*q5 & ~1);
        v4C = v50;
        u2 = v4C->left;
        if (u2 != 0) {
            b10 = (u8)((u2->parent & 1) != 0);
            bF = (u8)(b10 & 0xFF);
            if (bF == 1) {
                v48 = SPR_PARR(x);
                t4 = v48;
                t4->parent &= ~1;
                u2->parent &= ~1;
                v44 = SPR_PARR(x);
                qB8 = &v44->parent;
                v40 = (SPRNODE *)(*qB8 & ~1);
                v3C = v40;
                x = v3C;
                x->parent |= 1;
                goto test;
            }
        }
        v38 = SPR_PARR(x);
        if (x == v38->left) {
            v34 = SPR_PARR(x);
            x = v34;
            fn_1_17AEC(x, &root);
        }
        v30 = SPR_PARR(x);
        t5 = v30;
        t5->parent &= ~1;
        v2C = SPR_PARR(x);
        qA8 = &v2C->parent;
        v28 = (SPRNODE *)(*qA8 & ~1);
        v24 = v28;
        t6 = v24;
        t6->parent |= 1;
        v20 = SPR_PARR(x);
        qB4 = &v20->parent;
        v1C = (SPRNODE *)(*qB4 & ~1);
        v18 = v1C;
        fn_1_17BB4(v18, &root);
    }
test:
    if (x != root) {
        v14 = SPR_PARR(x);
        pB0 = v14;
        bE = (u8)((pB0->parent & 1) != 0);
        bD = (u8)(bE & 0xFF);
        bC = bD;
        if (bC == 1) {
            goto body;
        }
    }
    r = root;
    r->parent &= ~1;
}


/* fn_1_17AEC: from m784DLL fn_1_10DE4 (same, 100.0%) */
#pragma dont_inline off
void fn_1_17AEC(SPRNODE *x, SPRNODE **root)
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


/* fn_1_17BB4: from m784DLL fn_1_10EAC (same, 100.0%) */
#pragma dont_inline off
void fn_1_17BB4(SPRNODE *x, SPRNODE **root)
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


/* fn_1_17C7C: from m784DLL fn_1_1EE4 (ops, 100.0%) */
#pragma dont_inline off
M737VIEW *fn_1_17C7C(M737VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_78 = NULL;
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_17CD8: from m784DLL fn_1_19BE8 (same, 100.0%) */
#pragma dont_inline on
void fn_1_17CD8(void *p)
{
}


/* fn_1_17CDC: from m784DLL fn_1_19BEC (same, 100.0%) */
#pragma dont_inline on
void fn_1_17CDC(void *p)
{
}


/* fn_1_17CE0: from m784DLL fn_1_19BFC (same, 100.0%) */
#pragma dont_inline on
void fn_1_17CE0(void *alloc, void *p, s32 n)
{
    fn_1_1812C(p);
}


/* fn_1_17D08: from m784DLL fn_1_19C24 (same, 100.0%) */
#pragma dont_inline on
void fn_1_17D08(void *alloc, void *p)
{
}


/* fn_1_17D0C: from m784DLL fn_1_11004 (ops, 100.0%) */
#pragma dont_inline on
void *fn_1_17D0C(s32 size)
{
    void *p;

    switch (lbl_1_rodata_5E8) {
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


/* fn_1_17D90: from m784DLL fn_1_11088 (ops, 99.6%) */
#pragma dont_inline on
void fn_1_17D90(void)
{
    if (lbl_1_bss_80 == 0) {
        s32 size = lbl_1_rodata_2A8;
        void *mem;

        switch (lbl_1_rodata_5E8) {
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
            lbl_1_bss_80 = fn_1_18288(m2, size);
        }
    }
}


/* fn_1_17E5C: from m783DLL fn_1_148BC (ops, 100.0%) */
#pragma dont_inline off
void fn_1_17E5C(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_88;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_88 = regmem;
}


/* fn_1_17E84: from m783DLL fn_1_148E4 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_17E84(void)
{
    M737CLEANNODE *n;

    while ((n = (M737CLEANNODE *)lbl_1_bss_88) != 0) {
        lbl_1_bss_88 = n->next;
        n->dtor(n->obj, -1);
    }
}


/* fn_1_17EE4: from m702DLL fn_1_F268 (same, 100.0%) */
#pragma dont_inline on
asm s32 fn_1_17EE4(M737DELEGATE *m)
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


/* fn_1_17F14: from m702DLL fn_1_F298 (same, 100.0%) */
#pragma dont_inline on
asm u8 fn_1_17F14(M737DELEGATE *a, M737DELEGATE *b)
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


/* fn_1_17F50: from m784DLL fn_1_111C0 (same, 100.0%) */
#pragma dont_inline on
asm void fn_1_17F50(void)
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


/* fn_1_17F84: from m784DLL fn_1_111F4 (same, 100.0%) */
#pragma dont_inline on
asm void fn_1_17F84(void)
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


/* __ptmf_scall: from m784DLL fn_1_11228 (same, 100.0%) */
#pragma dont_inline on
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


/* fn_1_17FE0: from m784DLL fn_1_11250 (same, 100.0%) */
#pragma dont_inline on
asm void fn_1_17FE0(void)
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


/* fn_1_18008: from m784DLL fn_1_11278 (same, 100.0%) */
#pragma dont_inline on
M737DELEGATE *fn_1_18008(s32 adj, M737DELEGATE *src, M737DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}


/* fn_1_1802C: from m784DLL OpNew (ops, 100.0%) */
#pragma dont_inline on
void *fn_1_1802C(u32 size)
{
    void *p;

    if (lbl_1_bss_80 == 0) {
        fn_1_17D90();
    }
    p = fn_1_18478(lbl_1_bss_80, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_918, lbl_1_data_924, 0x20);
    return p;
}


/* fn_1_180AC: from m784DLL OpNew (ops, 100.0%) */
#pragma dont_inline on
void *fn_1_180AC(u32 size)
{
    void *p;

    if (lbl_1_bss_80 == 0) {
        fn_1_17D90();
    }
    p = fn_1_18478(lbl_1_bss_80, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_918, lbl_1_data_924, 0x20);
    return p;
}


/* fn_1_1812C: from m784DLL OpDelete (ops, 100.0%) */
#pragma dont_inline on
void fn_1_1812C(void *ptr)
{
    lbl_1_bss_80 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_92C, lbl_1_data_924, 0x26);
    fn_1_182D8(lbl_1_bss_80, ptr);
}


/* fn_1_18190: from m784DLL OpDelete (ops, 100.0%) */
#pragma dont_inline on
void fn_1_18190(void *ptr)
{
    lbl_1_bss_80 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_92C, lbl_1_data_924, 0x26);
    fn_1_182D8(lbl_1_bss_80, ptr);
}


/* fn_1_181F4: from m784DLL fn_1_11464 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_181F4(OPHEAP *h, HEAPBLK *blk, s32 size)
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


/* fn_1_18288: from m783DLL fn_1_14CE8 (same, 100.0%) */
#pragma dont_inline on
OPHEAP *fn_1_18288(void *volatile mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_18400(h, (u8 *)h + 0xC, size);
    return h;
}


/* fn_1_182D8: from m783DLL fn_1_14D38 (same, 100.0%) */
#pragma dont_inline on
void fn_1_182D8(OPHEAP *h, void *p)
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
        fn_1_183BC(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_183BC(h, blk);
    }
}


/* fn_1_183BC: from m784DLL fn_1_1162C (same, 100.0%) */
#pragma dont_inline on
void fn_1_183BC(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}


/* fn_1_18400: from m784DLL fn_1_11670 (same, 99.7%) */
#pragma dont_inline on
void fn_1_18400(OPHEAP *h, void *base0, s32 size)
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


/* fn_1_18478: from m781DLL fn_1_113F0 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_18478(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_181F4(h, fn_1_184E0(h, n), n);
}


/* fn_1_184E0: from m784DLL fn_1_11750 (same, 100.0%) */
#pragma dont_inline on
HEAPBLK *fn_1_184E0(OPHEAP *h, s32 size)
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


/* fn_1_18538: from m732DLL fn_1_133BC (ops, 100.0%) */
#pragma dont_inline on
ANGLEOBJ *fn_1_18538(ANGLEOBJ *o, u16 id, f32 v)
{
    o->id = (u16)id;
    fn_1_18C78(&o->dir, -3.1415927f, 3.1415927f, v);
    o->stkX = 0.0f;
    o->stkY = 0.0f;
    o->btnDown = 0;
    o->btn = 0;
    return o;
}


/* fn_1_185CC: from m732DLL fn_1_13450 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_185CC(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
/* Reset the stick to angle a. */
void fn_1_18618(ANGLEOBJ *thisP, f32 a)
{
    fn_1_18AE8(&thisP->dir, a);
    thisP->stkX = 0.0f;
    thisP->stkY = 0.0f;
    thisP->btnDown = 0;
    thisP->btn = 0;
}


#pragma dont_inline on
void fn_1_18680(ANGLEOBJ *thisP, u32 btn)
{
    thisP->btn |= btn;
}


#pragma dont_inline on
void fn_1_18690(ANGLEOBJ *thisP, u32 btn)
{
    thisP->btnDown |= btn;
}


#pragma dont_inline on
void fn_1_186A0(ANGLEOBJ *thisP)
{
    thisP->btnDown |= PAD_BUTTON_B;
}


#pragma dont_inline on
void fn_1_186B0(ANGLEOBJ *thisP)
{
    thisP->btnDown |= PAD_BUTTON_A;
}


#pragma dont_inline on
void fn_1_186C0(ANGLEOBJ *thisP)
{
    thisP->btn |= PAD_BUTTON_A;
}


#pragma dont_inline on
/* Steer toward world direction dir (x/z) relative to the camera; power (0.1..1) is the turn rate.
   The stick deflection shrinks while the turn is large. */
void fn_1_186D0(ANGLEOBJ *thisP, Vec *dir, f32 power)
{
    Vec v;
    Vec pos;
    Vec up;
    Vec tgt;
    Mtx m;
    f32 ang;
    f32 k;
    f32 d;
    f64 a0;
    f64 a;
    f32 mag;
    f32 rate;
    f32 len;

    v = lbl_1_rodata_634;
    v.x = dir->x;
    v.z = dir->z;
    Hu3DCameraPosGet(thisP->id, &pos, &up, &tgt);
    tgt.y = pos.y;
    C_MTXLookAt(m, &pos, &up, &tgt);
    PSMTXMultVecSR(m, &v, &v);
    ang = atan2(v.x, v.z);
    d = fn_1_18B24(&thisP->dir, ang) / 2;
    a0 = __fabs(d);
    a = a0;
    k = 1.0 - a / M_PI;
    len = PSVECMag(&v);
    mag = k * len;
    if (power < 0.1f) {
        rate = 0.1f;
    } else if (power > 1.0f) {
        rate = 1.0f;
    } else {
        rate = power;
    }
    fn_1_18B60(&thisP->dir, ang, rate);
    thisP->stkX = mag * sin(fn_1_18C70(&thisP->dir));
    thisP->stkY = -mag * cos(fn_1_18C70(&thisP->dir));
}


#pragma dont_inline on
/* Feed the stick (scaled to +-56) and buttons to the player, then decay. */
void fn_1_18900(ANGLEOBJ *thisP, MGPLAYER *player)
{
    f32 x;
    f32 x0;
    f32 y;
    f32 y0;
    s32 sx;
    s32 sy;

    x0 = thisP->stkX / 10.0f;
    if (x0 < -1.0f) {
        x = -1.0f;
    } else if (x0 > 1.0f) {
        x = 1.0f;
    } else {
        x = x0;
    }
    sx = 56.0f * x;
    y0 = thisP->stkY / 10.0f;
    if (y0 < -1.0f) {
        y = -1.0f;
    } else if (y0 > 1.0f) {
        y = 1.0f;
    } else {
        y = y0;
    }
    sy = 56.0f * y;
    MgPlayerPadSet(player, sx, sy, thisP->btnDown, thisP->btn | thisP->btnDown);
    fn_1_18A9C(thisP);
}


/* fn_1_18A9C: from m732DLL fn_1_13920 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_18A9C(ANGLEOBJ *o)
{
    o->stkX *= 0.9;
    o->stkY *= 0.9;
    o->btnDown = 0;
    o->btn = 0;
}


/* fn_1_18AE8: from m783DLL fn_1_9468 (same, 100.0%) */
#pragma dont_inline on
void fn_1_18AE8(M737WRAP *w, f32 t)
{
    w->val = fn_1_18BD4(w, t);
}


/* fn_1_18B24: from m783DLL fn_1_94A4 (same, 100.0%) */
#pragma dont_inline on
f32 fn_1_18B24(M737WRAP *w, f32 d)
{
    return fn_1_18DDC(w, w->val, d);
}


/* fn_1_18B60: from m783DLL fn_1_94E0 (same, 100.0%) */
#pragma dont_inline on
void fn_1_18B60(M737WRAP *w, f32 target, f64 rate)
{
    f32 d = fn_1_18DDC(w, w->val, target);

    w->val = fn_1_18BD4(w, w->val + rate * d);
}


/* fn_1_18BD4: from m783DLL fn_1_9554 (same, 100.0%) */
#pragma dont_inline on
f32 fn_1_18BD4(M737WRAP *w, f32 t)
{
    if (t < w->min) {
        return w->max - (f32)fmod(w->min - t, w->len);
    } else if (t >= w->max) {
        return w->min + (f32)fmod(t - w->max, w->len);
    }
    return t;
}


/* fn_1_18C70: from m783DLL fn_1_95F0 (same, 100.0%) */
f32 fn_1_18C70(M737WRAP *w)
{
    return w->val;
}


/* fn_1_18C78: from m783DLL fn_1_95F8 (same, 100.0%) */
#pragma dont_inline on
M737WRAP *fn_1_18C78(M737WRAP *r, f32 a, f32 b, f32 v)
{
    f32 lo = a < b ? a : b;
    f32 hi;
    f32 val;

    r->min = lo;
    hi = a > b ? a : b;
    r->max = hi;
    r->len = r->max - r->min;
    if (v < r->min) {
        val = r->max - (f32)fmod(r->min - v, r->len);
    } else if (v >= r->max) {
        val = r->min + (f32)fmod(v - r->max, r->len);
    } else {
        val = v;
    }
    r->val = val;
    return r;
}


/* fn_1_18DDC: from m783DLL fn_1_975C (ops, 96.9%) */
#pragma dont_inline on
f32 fn_1_18DDC(M737WRAP *w, f32 a, f32 b)
{
    f32 d;
    f32 x;
    f32 y;
    f32 ad;
    f32 t;
    f32 r;

    M737_WRAP(x, w, b);
    M737_WRAP(y, w, a);
    d = x - y;
    if (d < 0.0f) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->len / 2.0f) {
        r = d;
    } else {
        r = (w->len - ad) * ((d < 0.0f) ? 1 : -1);
    }
    return r;
}


/* fn_1_18FF4: from m784DLL fn_1_117A8 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_18FF4(M737LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_193D8(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}


/* fn_1_190B8: from m784DLL fn_1_1186C (ops, 100.0%) */
#pragma dont_inline off
void fn_1_190B8(M737LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_193D8(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}


/* fn_1_19310: from m784DLL fn_1_11AC4 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_19310(M737LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}


/* fn_1_1937C: from m784DLL fn_1_11B30 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_1937C(M737LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_193D8(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}


/* fn_1_193D8: from m784DLL fn_1_11B8C (same, 100.0%) */
#pragma dont_inline on
void fn_1_193D8(M737LOOK *look, Vec *x, Vec *y, Vec *z)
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


/* fn_1_19480: from m784DLL fn_1_11C34 (same, 100.0%) */
#pragma dont_inline on
void fn_1_19480(M737LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}


/* fn_1_194D4: from m784DLL fn_1_11C88 (same, 100.0%) */
#pragma dont_inline on
void fn_1_194D4(M737LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_1953C(look, &d);
}


/* fn_1_1953C: from m784DLL fn_1_11CF0 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1953C(M737LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}


/* fn_1_19590: from m784DLL fn_1_11D44 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_19590(void *p)
{
#define LK ((M737LOOK *)p)
    LK->up.x = lbl_1_rodata_6D8;
    LK->up.y = lbl_1_rodata_6DC;
    LK->up.z = lbl_1_rodata_6D8;
    LK->pos.x = lbl_1_rodata_6D8;
    LK->pos.y = lbl_1_rodata_6D8;
    LK->pos.z = lbl_1_rodata_6E0;
    LK->target.x = lbl_1_rodata_6D8;
    LK->target.y = lbl_1_rodata_6D8;
    LK->target.z = lbl_1_rodata_6D8;
#undef LK
}


/* fn_1_19624: from m784DLL fn_1_11DD8 (same, 100.0%) */
#pragma dont_inline on
void fn_1_19624(M737LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}


/* fn_1_19690: from m784DLL fn_1_11E44 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_19690(M737LOOK *look, Vec *a, Vec *b, f32 t)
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


/* fn_1_19748: from m784DLL fn_1_11EFC (same, 100.0%) */
#pragma dont_inline on
void fn_1_19748(M737CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}


/* fn_1_19788: from m784DLL fn_1_11F3C (same, 100.0%) */
#pragma dont_inline on
void fn_1_19788(M737CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}


/* fn_1_197C8: from m784DLL fn_1_11F7C (same, 100.0%) */
#pragma dont_inline on
void fn_1_197C8(M737LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}


/* fn_1_19800: from m784DLL fn_1_11FB4 (same, 100.0%) */
#pragma dont_inline on
f32 fn_1_19800(M737LOOK *look, void *b, M737VEC *list)
{
    M737SOLVE s;
    M737SOLVE *sp = &s;
    M737VEC *va = &sp->a;
    M737VEC *va2 = va;
    M737VEC *vb;
    M737VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_19D14(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_1812C(d);
    }
    fn_1_1B54C(&s.a, 0);
    return res;
}


/* fn_1_198CC: from m784DLL fn_1_12080 (same, 100.0%) */
#pragma dont_inline on
M737SOLVE *fn_1_198CC(M737SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1812C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_1B54C(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1812C(s);
        }
    }
    return s;
}


/* fn_1_19998: from m784DLL fn_1_46BC (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_19998(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1812C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_19A2C: from m784DLL fn_1_4750 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_19A2C(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_19AB8: from m784DLL fn_1_1226C (same, 99.5%) */
#pragma dont_inline on
f32 fn_1_19AB8(M737LOOK *look, void *b, void *target)
{
    M737SOLVE s;
    M737VEC list;
    M737VEC *lp = &list;
    M737VEC *lp2;
    M737SOLVE *sp;
    M737VEC *va;
    M737VEC *va2;
    M737VEC *vb;
    M737VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_1AAAC(lp2, 1, (s32 *)&target);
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
    fn_1_19D14(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        fn_1_1812C(d);
    }
    fn_1_1B54C(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        fn_1_1812C(d2);
    }
    return ret;
}


/* fn_1_19BF4: from m784DLL fn_1_46BC (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_19BF4(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1812C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_19C88: from m784DLL fn_1_4750 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_19C88(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_19D14: from m784DLL fn_1_124C8 (same, 100.0%) */
#pragma dont_inline on
void fn_1_19D14(M737SOLVE *s, M737LOOK *look, void *b, M737VEC *arr)
{
    if (fn_1_19DA4(s, look, arr) > 0) {
        fn_1_19F6C(s, b);
        fn_1_1A10C(s);
        fn_1_1A3E4(s);
        fn_1_1A4B8(s, b);
        fn_1_1A7C8(s, look);
    }
}


/* fn_1_19DA4: from m784DLL fn_1_12558 (ops, 78.5%) */
#pragma dont_inline on
s32 fn_1_19DA4(M737SOLVE *s, M737LOOK *look, M737VEC *arr)
{
    f32 r;
    M737SPHERE **volatile ptmp;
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
    M737SPHERE *sp;
    M737SPHERE ***pd;
    M737SPHERE **pp;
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
    fn_1_1B4F0((M737INTVEC *)(&s->a));
    s->b.count = 0;
    fn_1_1B2CC(&s->a, cnt);
    fn_1_1ABA4(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M737SPHERE ***)&arr->data;
        ptmp = (M737SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_724) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_1ACD8(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_54BC((M737INTVEC *)((M737INTVEC *)&s->b), (s32 *)((s32 *)dstB), 1, (s32 *)((s32 *)&r));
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


/* fn_1_19F6C: from m783DLL fn_1_15DF0 (ops, 94.2%) */
#pragma dont_inline off
void fn_1_19F6C(M737SOLVE *s, M737VPORT *vp)
{
    s32 cnt;
    s32 n;
    f32 *t1;
    f32 *t2;
    f32 **pb;
    f32 *radii;
    Vec **pa;
    Vec *pts;
    s32 i;
    f32 **pb2;
    f32 *rp;
    Vec **pa2;
    Vec *vq;

    n = s->a.count;
    cnt = n;
    pb = (f32 **)&s->b.data;
    t1 = *pb;
    radii = t1;
    pa = (Vec **)&s->a.data;
    pts = *pa;
    s->zmin = pts[0].z - radii[0];
    for (i = 1; i < cnt; i++) {
        pb2 = (f32 **)&s->b.data;
        t2 = *pb2 + i;
        rp = t2;
        pa2 = (Vec **)&s->a.data;
        vq = *pa2 + i;
        s->zmin = M737_Min1(s->zmin, vq->z - *rp);
    }
    s->aspect = vp->w / vp->h;
    s->tanHalf = (f32)tan(vp->fov / 2);
    s->halfW = s->aspect * (s->tanHalf * ((vp->w - (vp->mLeft + vp->mRight)) / vp->w));
    s->halfH = s->tanHalf * ((vp->h - (vp->mTop + vp->mBottom)) / vp->h);
}


/* fn_1_1A10C: from m783DLL fn_1_15F90 (ops, 87.3%) */
/* vector::begin(). */
#pragma dont_inline off
static void **M737_VecBegin(M737VEC *v)
{
    return (void **)&v->data;
}

/* The reference returned by vector<f32>::operator[] when it is used inside an expression. */
static f32 *M737_F32Ref(f32 *p)
{
    return p;
}

#pragma dont_inline off
void fn_1_1A10C(M737SOLVE *s)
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
    pd0 = (void **)&s->a.data;
    d0 = *pd0;
    s->xmin = d0->x;
    pd1 = (void **)&s->a.data;
    d1 = *pd1;
    s->xmax = d1->x;
    pd2 = (void **)&s->a.data;
    d2 = *pd2;
    s->ymax = d2->y;
    pd3 = (void **)&s->a.data;
    d3 = *pd3;
    s->ymin = d3->y;
    for (i = 0; i < cnt; i++) {
        pd = (void **)&s->a.data;
        pv = (Vec *)*pd + i;
        p = pv;
        dz = p->z - s->zmin;
        if (dz < lbl_1_rodata_724) {
            continue;
        }
        pr = (void **)&s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M737_F32Ref(qv);
        qv2 = (f32 *)*M737_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M737_F32Ref(qv2);
        s->xmin = M737_Min2(s->xmin, p->x - ex);
        s->xmax = M737_Max2(s->xmax, p->x + ex);
        s->ymax = M737_Max2(s->ymax, p->y + ey);
        s->ymin = M737_Min2(s->ymin, p->y - ey);
    }
}


/* fn_1_1A3E4: from m784DLL fn_1_12B98 (ops, 99.6%) */
#pragma dont_inline off
void fn_1_1A3E4(M737SOLVE *s)
{
    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M737_Max2(s->sx, s->sy);
}


/* fn_1_1A4B8: from m784DLL fn_1_12C6C (ops, 100.0%) */
#pragma dont_inline off
void fn_1_1A4B8(M737SOLVE *s, void *b)
{
#define vp ((M737VPORT *)b)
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
        k = M737_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M737_Clamp01(vp->biasX);
        s->xmin = s->xmin - k * extra;
        s->xmax = s->xmax + (1.0 - k) * extra;
    }
    s->xmin = s->xmin - s->sx * (*ml / mx);
    s->xmax = s->xmax + s->sx * (*mr / mx);
    s->ymax = s->ymax + s->sy * (*mt / my);
    s->ymin = s->ymin - s->sy * (*mb / my);
#undef vp
}


/* fn_1_1A7C8: from m784DLL fn_1_12F7C (ops, 100.0%) */
#pragma dont_inline on
void fn_1_1A7C8(M737SOLVE *s, M737LOOK *look)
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
/* Default 2D layout block (unused in this module): 576x480 frame at (16,16), 40 margins, pi/4, half scale. */
void fn_1_1A890(f32 *p)
{
    p[0] = 576.0f;
    p[1] = 480.0f;
    p[2] = 16.0f;
    p[3] = 16.0f;
    p[4] = 40.0f;
    p[5] = 40.0f;
    p[6] = 0.7853982f;
    p[7] = 0.5f;
    p[8] = 0.5f;
}


/* fn_1_1A924: from m784DLL fn_1_130D8 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_1A924(M737VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_74C * v->fov, near, far, v->w / v->h);
}


/* fn_1_1A99C: from m784DLL fn_1_13150 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_1A99C(M737VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_750 * v->fov;
}


/* fn_1_1A9F4: from m784DLL fn_1_131A8 (same, 100.0%) */
#pragma dont_inline off
void *fn_1_1A9F4(M737VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1B54C(v, 0);
        }
        if (del > 0) {
            fn_1_1812C(v);
        }
    }
    return v;
}


/* fn_1_1AA54: from m784DLL fn_1_13208 (same, 100.0%) */
#pragma dont_inline off
void *fn_1_1AA54(M737VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1B54C(v, 0);
        if (del > 0) {
            fn_1_1812C(v);
        }
    }
    return v;
}


/* fn_1_1AAAC: from m783DLL fn_1_9370 (ops, 93.5%) */
#pragma dont_inline on
void fn_1_1AAAC(M737VEC *v, u32 n, s32 *valp)
{
    M737VEC *volatile vv;
    s32 *it;
    u32 k;
    void **pd;
    s32 *p;
    M737VEC *v3;
    void **pd2;
    s32 *q;
    M737VEC *v2;
    u32 m1;
    u32 m2;
    u32 m3;
    M737VEC *va;

    if (n != 0) {
        v2 = v;
        (void)v2; // MATCH HACK
        m1 = 0x3FFFFFFF;
        m2 = m1;
        m3 = m2;
        if (n > m3) {
            fprintf(&__files[2], "vector length error\n");
            fn_800F6464();
        }
        pd = &v->data;
        va = v;
        vv = va;
        p = fn_1_1802C(n * 4);
        if (p == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_955);
            fn_800F6464();
        }
        q = p;
        *pd = q;
        v3 = v;
        v->count = n;
        v3->unk0 = n;
        k = n;
        pd2 = &v->data;
        it = *pd2;
        while (k != 0) {
            (void)it; // MATCH HACK
            *it = *valp;
            it++;
            k--;
        }
    }
}


/* fn_1_1ABA4: from m783DLL fn_1_3E90 (ops, 93.1%) */
#pragma dont_inline off
void fn_1_1ABA4(M737VEC *v, u32 n)
{
    /* stack objects, highest slot first */
    M737VEC *volatile vv2;
    u32 volatile a14;
    u32 volatile a10;
    u32 volatile a0c;
    M737VEC *volatile vv1;
    s32 *src;
    s32 *old;
    s32 *dst;
    void **pd2;
    s32 *nbuf;
    M737VEC *vc;
    void **pd1;
    void **pd3;
    M737VEC *vc2;
    s32 *nb2;
    s32 *end;
    s32 *nb;
    M737VEC *v2;

    vc = v;
    if (n > (u32)vc->unk0) {
        v2 = v;
        (void)v2; // MATCH HACK
        a14 = 0x3FFFFFFF;
        a10 = a14;
        a0c = a10;
        if (n > a0c) {
            fprintf(&__files[2], lbl_1_data_98C);
            fn_800F6464();
        }
        pd1 = &v->data;
        old = *pd1;
        pd2 = &v->data;
        vv1 = v;
        vv2 = vv1;
        nbuf = fn_1_1802C(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_955);
            fn_800F6464();
        }
        nb2 = nbuf;
        *pd2 = nb2;
        if (old != 0) {
            pd3 = &v->data;
            nb = *pd3;
            end = old + v->count;
            dst = nb;
            for (src = old; src < end;) {
                *dst = *src;
                src++;
                dst++;
            }
            fn_1_1812C(old);
        }
        vc2 = v;
        vc2->unk0 = n;
    }
}


/* fn_1_1ACD8: from m784DLL fn_1_1348C (ops, 50.6%) */
#pragma dont_inline off
void fn_1_1ACD8(M737VEC *v, Vec *pos, u32 n, Vec *volatile val)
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
    M737VEC *volatile owner;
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
    M737VEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M737VEC *volatile v54;
    u32 volatile cap50;
    Vec **volatile p4c;
    Vec *volatile p48;
    Vec *volatile a44;
    Vec *volatile a40;
    Vec *volatile a3c;
    M737VEC *volatile o38;
    M737VEC *volatile v34;
    M737VEC *volatile v30;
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
        fprintf(&__files[2], lbl_1_data_96F);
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
                (void)p; // MATCH HACK
                a44 = p;
                if ((b1 = a44) != 0) {
                    *b1 = *val;
                } else {
                    (void)0; // MATCH HACK
                }
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                a40 = p;
                if ((b2 = a40) != 0) {
                    *b2 = *q;
                } else {
                    (void)0; // MATCH HACK
                }
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pp = end;
            while (q2 < end) {
                a3c = pp;
                if ((b3 = a3c) != 0) {
                    *b3 = *q2;
                } else {
                    (void)0; // MATCH HACK
                }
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
                s = it88 - 1;
                it88 = s;
                d = it84 - 1;
                it84 = d;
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
        n98 = fn_1_1802C(cap * 12);
        if (n98 == 0) {
            fprintf(&__files[2], lbl_1_data_955);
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
            if ((b4 = a14) != 0) {
                *b4 = *src;
            } else {
                (void)0; // MATCH HACK
            }
            src++;
            dst++;
            tmp.count++;
        }
        while (n != 0) {
            a10 = dst;
            if ((b5 = a10) != 0) {
                *b5 = *val;
            } else {
                (void)0; // MATCH HACK
            }
            dst++;
            n--;
            tmp.count++;
        }
        while (src < eb8) {
            a0c = dst;
            if ((b6 = a0c) != 0) {
                *b6 = *src;
            } else {
                (void)0; // MATCH HACK
            }
            src++;
            dst++;
            tmp.count++;
        }
        if ((M737VEC *)&tmp != v) {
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
        b7c = tmp.data;
        it80 = b7c + tmp.count;
        while (it80 > b7c) {
            dd6c = it80 = it80 - 1;
            dd6c; /* the destroyed element pointer is read back (trivial destructor) */
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            d78 = tmp.data;
            fn_1_1812C(d78);
        }
    }
}


/* fn_1_1B2CC: from m784DLL fn_1_13A80 (ops, 55.9%) */
#pragma dont_inline on
void fn_1_1B2CC(M737VEC *v, u32 n)
{
    struct {
        M737VEC *owner;
        M737VEC vec;
    } tmp;
    M737VEC *volatile thisp;
    Vec *volatile p38;
    volatile s32 s34;
    volatile s32 s30;
    volatile s32 s2c;
    volatile s32 cap;
    M737VEC *volatile v24;
    volatile u32 m20;
    volatile u32 m1c;
    volatile u32 m18;
    M737VEC *volatile o14;
    Vec *volatile t10;
    Vec *volatile t0c;
    Vec *volatile t08;
    Vec *src;
    Vec *dst;
    Vec *it;
    Vec *nbuf;
    Vec *b;
    Vec *dd;
    M737VEC *vp;
    s32 *pt;
    Vec **pd1;
    Vec **pd2;
    Vec *end;
    Vec *nb2;
    Vec *del;

    vp = v;
    cap = vp->unk0;
    if (n > (u32)cap) {
        v24 = v;
        m20 = 0x15555555;
        m1c = m20;
        m18 = m1c;
        if (n > m18) {
            fprintf(&__files[2], lbl_1_data_98C);
            fn_800F6464();
        }
        o14 = v;
        tmp.owner = o14;
        tmp.vec.unk0 = 0;
        tmp.vec.count = 0;
        tmp.vec.data = NULL;
        thisp = &tmp.vec;
        nbuf = fn_1_1802C(n * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_955);
            fn_800F6464();
        }
        nb2 = nbuf;
        tmp.vec.data = nb2;
        pt = &tmp.vec.unk0;
        *pt = n;
        dst = tmp.vec.data;
        pd1 = (Vec **)&v->data;
        t10 = *pd1;
        src = t10;
        pd2 = (Vec **)&v->data;
        t0c = *pd2 + v->count;
        end = t0c;
        while (src < end) {
            t08 = dst;
            if ((p38 = t08) != 0) {
                *p38 = *src;
            } else {
                (void)0; // MATCH HACK
            }
            src++;
            dst++;
            tmp.vec.count++;
        }
        if (&tmp.vec != v) {
            s2c = tmp.vec.unk0;
            tmp.vec.unk0 = v->unk0;
            v->unk0 = s2c;
            s34 = (s32)tmp.vec.data;
            tmp.vec.data = v->data;
            v->data = (void *)s34;
            s30 = tmp.vec.count;
            tmp.vec.count = v->count;
            v->count = s30;
        }
        b = tmp.vec.data;
        it = b + tmp.vec.count;
        while (it > b) {
            dd = --it;
            M737_DESTROY(dd);
        }
        tmp.vec.count = 0;
        if (tmp.vec.data != 0) {
            del = tmp.vec.data;
            fn_1_1812C(del);
        }
    }
}


/* fn_1_1B4F0: from m783DLL fn_1_4AAC (same, 95.0%) */
#pragma dont_inline off
void fn_1_1B4F0(M737INTVEC *v)
{
    Vec *it;
    Vec *begin;
    Vec *dd;
    Vec **pd;

    pd = (Vec **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        dd = --it;
        M737_DESTROY(dd);
    }
    v->count = 0;
}


/* fn_1_1B54C: from m784DLL fn_1_13D00 (same, 96.6%) */
#pragma dont_inline off
M737VEC *fn_1_1B54C(M737VEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec *dd;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            dd = --it;
            M737_DESTROY(dd);
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(v);
        }
    }
    return v;
}


/* fn_1_1B5F0: from m784DLL fn_1_14128 (ops, 100.0%) */
#pragma dont_inline on
M737CAMMOTION *fn_1_1B5F0(M737CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_21CB4(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_9B0;
    thisP->vtbl = lbl_1_data_9B0 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1B718(thisP, bit);
    fn_1_25E30((M737MODELREC *)thisP, 0x40000002);
    return thisP;
}


/* fn_1_1B688: from m784DLL fn_1_141C0 (ops, 100.0%) */
#pragma dont_inline on
M737CAMMOTION *fn_1_1B688(M737CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_9B0;
        thisP->vtbl = lbl_1_data_9B0 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_21D90(thisP->base, 0);
        if (thisP != 0) {
            fn_1_25DE8((M737MODELREC *)thisP, -1);
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_1B718: from m784DLL fn_1_14250 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_1B718(M737CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_25DE8((M737MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_261C4((M737MODELREC *)thisP, 0);
    fn_1_26F8C((M737MODELREC *)thisP, lbl_1_rodata_758, 1);
}


/* fn_1_1B7A4: from m784DLL fn_1_142DC (same, 98.9%) */
#pragma dont_inline reset
void fn_1_1B7A4(M737CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_1B854(thisP)) {
        m = (s16)(s32)((M737MODELREC *)thisP)->model;
        Hu3DCameraMotionOn(m, bit);
    }
}


/* fn_1_1B800: from m784DLL fn_1_14338 (same, 98.8%) */
#pragma dont_inline reset
void fn_1_1B800(M737CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_1B854(thisP)) {
        m = (s16)(s32)((M737MODELREC *)thisP)->model;
        Hu3DCameraMotionOff(m);
    }
}


/* fn_1_1B854: from m784DLL fn_1_1438C (same, 100.0%) */
#pragma dont_inline on
s32 fn_1_1B854(M737CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}


/* fn_1_1B888: from m784DLL fn_1_143C0 (ops, 100.0%) */
#pragma dont_inline on
f32 fn_1_1B888(M737CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_75C;
    }
    return fn_1_26E04((M737MODELREC *)thisP) / fn_1_26EF0((M737MODELREC *)thisP);
}


/* fn_1_1B900: from m784DLL fn_1_14438 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1B900(M737CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_27134((M737MODELREC *)thisP)) {
        fn_1_25DE8((M737MODELREC *)thisP, -1);
    }
}


/* fn_1_1B960: from m784DLL fn_1_14498 (same, 100.0%) */
#pragma dont_inline on
asm void fn_1_1B960(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_1B900
}


/* fn_1_1B968: from m784DLL fn_1_144A0 (same, 100.0%) */
#pragma dont_inline on
asm void fn_1_1B968(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_1B688
}


/* fn_1_1B970: from m784DLL fn_1_144A8 (same, 100.0%) */
#pragma dont_inline on
M737MODELREC *fn_1_1B970(M737MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_25DE8((M737MODELREC *)thisP, -1);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_1B9C8: from m784DLL fn_1_157E8 (ops, 98.8%) */
#pragma dont_inline on
M737EVHUB *fn_1_1B9C8(M737EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M737VEC vec;
    M737EVHUB *self = p;
    M737VEC *v1;
    M737VEC *v2;

    fn_1_1DAE4(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_209FC((M737PQ *)&p->queue, (u8 *)&t2, (M737PQ *)&vec);
    fn_1_1FF78(&vec, 0);
    lbl_1_bss_90 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_798;
    return p;
}


/* fn_1_1BA80: from m784DLL fn_1_158A0 (same, 100.0%) */
#pragma dont_inline off
void *fn_1_1BA80(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1FF78(p, 0);
            }
        }
        if (del > 0) {
            fn_1_1812C(p);
        }
    }
    return p;
}


/* fn_1_1BAE8: from m784DLL fn_1_15908 (same, 100.0%) */
#pragma dont_inline off
void *fn_1_1BAE8(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_1FF78(p, 0);
        }
        if (del > 0) {
            fn_1_1812C(p);
        }
    }
    return p;
}


/* fn_1_1BB48: from m784DLL fn_1_15968 (same, 100.0%) */
#pragma dont_inline off
void *fn_1_1BB48(void *p, s16 del)
{
    if (p != 0) {
        fn_1_1FF78(p, 0);
        if (del > 0) {
            fn_1_1812C(p);
        }
    }
    return p;
}


/* fn_1_1BBA0: from m784DLL fn_1_159C0 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_1BBA0(void **p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            void **r = p + 1;
            void **r1 = r;

            if (*r1 != 0) {
                void **q = p + 1;
                void **q1 = q;

                fn_1_1D1B0((struct M737EvMap_s *)p, (struct M737EvNode_s *)*q1);
            }
        }
        if (del > 0) {
            fn_1_1812C(p);
        }
    }
    return p;
}


/* fn_1_1BC24: from m784DLL fn_1_15A44 (ops, 100.0%) */
#pragma dont_inline on
u8 *fn_1_1BC24(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_90 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1FF78((M737VEC *)(p + 0x10), 0);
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

                    fn_1_1D1B0((struct M737EvMap_s *)p, (struct M737EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(p);
        }
    }
    return p;
}


/* fn_1_1BCF0: from m716DLL fn_1_1584C (same, 95.8%) */
#pragma dont_inline on
void fn_1_1BCF0(EVMAP *m, s32 key, FUNCTOR *f)
{
    /* stack objects, highest slot first */
    FNSET s;
    EVPAIR p;
    EVPAIR q;
    EVINS res;
    FNINS r3;
    FNINS r;
    FNINS r2;
    EVNODE *volatile it;
    EVNODE *tmp;
    EVNODE *volatile end;
    FNNODE *volatile rit;
    FNNODE **volatile rp1v;
    FNNODE **volatile rq1v;
    FNNODE **volatile rp2v;
    FNNODE **volatile rq2v;
    FNNODE **volatile rp3v;
    FNNODE **volatile rq3v;
    EVPAIR *volatile prv;
    u8 cb;
    u8 ca;
    EVPAIR *pq;
    EVINS *pres;
    FNNODE **rp1;
    FNNODE **rq1;
    FNNODE **rp2;
    FNNODE **rq2;
    FNNODE **rp3;
    FNNODE **rq3;
    FNSET *ps;
    FNSET *vs;
    FNSET *qs;
    EVNODE *e1;
    EVNODE *e0;
    EVINS *pr0;

    fn_1_1CFEC((SPRNODE **)&tmp, (SPRCACHE *)m, (s32 *)&key);
    it = tmp;
    e0 = (EVNODE *)&m->root;
    e1 = e0;
    end = e1;
    if (it == end) {
        ps = &s;
        fn_1_1E1C4(ps, &ca, &cb);
        fn_1_1FC20(&p, key, &s);
        pq = &q;
        pq->key = p.key;
        qs = &pq->set;
        fn_1_1E0C0(qs, &p.set);
        fn_1_1D990(&res, m, &q);
        pr0 = &res;
        pres = pr0;
        it = pres->it;
        rp1v = &q.set.root;
        rp1 = rp1v;
        if (*rp1 != 0) {
            rq1v = &q.set.root;
            rq1 = rq1v;
            fn_1_1DB24(&q.set, *rq1);
        }
        rp2v = &p.set.root;
        rp2 = rp2v;
        if (*rp2 != 0) {
            rq2v = &p.set.root;
            rq2 = rq2v;
            fn_1_1DB24(&p.set, *rq2);
        }
        rp3v = &s.root;
        rp3 = rp3v;
        if (*rp3 != 0) {
            rq3v = &s.root;
            rq3 = rq3v;
            fn_1_1DB24(&s, *rq3);
        }
    }
    prv = &it->pair;
    vs = &prv->set;
    fn_1_1DF84(&r, vs, (M737FUNCTOR **)&f);
    r2.it = r.it;
    r2.ok = r.ok;
    rit = r2.it;
    r3.it = rit;
    r3.ok = (u8)(r2.ok & 0xFF); /* MATCH HACK */
}


/* fn_1_1BE9C: from m784DLL fn_1_15CBC (same, 100.0%) */
#pragma dont_inline on
EVPAIR *fn_1_1BE9C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1DB24(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(p);
        }
    }
    return p;
}


/* fn_1_1BF30: from m784DLL fn_1_15CBC (same, 100.0%) */
#pragma dont_inline on
EVPAIR *fn_1_1BF30(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1DB24(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(p);
        }
    }
    return p;
}


/* fn_1_1BFC4: from m784DLL fn_1_15DE4 (same, 98.9%) */
#pragma dont_inline on
void fn_1_1BFC4(EVMAP *m, M737FUNCTOR *f)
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
        fn_1_1CF50(s, &f);
        fn_1_1D0F8(&it);
    }
}


/* fn_1_1C054: from m784DLL fn_1_15E74 (ops, 99.6%) */
#pragma dont_inline on
void *fn_1_1C054(void *self)
{
    M737EVHUB *hub;

    lbl_1_bss_C = self;
    hub = fn_1_1802C(sizeof(M737EVHUB));
    if (hub != 0) {
        M737EVHUB *h = hub;
        M737VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M737EVHUB *h3;
        M737EVHUB *h2;
        M737VEC *v;
        M737VEC *v2;

        h2 = h;
        fn_1_1DAE4((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_209FC((M737PQ *)((M737VEC *)&h->queue), &t2, (M737PQ *)(&vec));
        fn_1_1FF78(&vec, 0);
        lbl_1_bss_90 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_798;
        h3 = h;
        hub = h3;
    }
    return self;
}


/* fn_1_1C128: from m784DLL fn_1_15F48 (ops, 100.0%) */
#pragma dont_inline on
void *fn_1_1C128(void *self, s16 del)
{
    if (self != 0) {
        M737EVHUB *tmp = lbl_1_bss_90;
        M737EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_90 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1FF78(&hub->queue, 0);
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

                        fn_1_1D1B0((struct M737EvMap_s *)hub, *q1);
                    }
                }
            }
            fn_1_1812C(hub);
        }
        if (self != 0) {
            lbl_1_bss_C = NULL;
        }
        if (del > 0) {
            fn_1_1812C(self);
        }
    }
    return self;
}


/* fn_1_1C22C: from m784DLL EngineUpdateA (ops, 100.0%) */
#pragma dont_inline on
void fn_1_1C22C(void)
{
    M737EVHUB *tmp = lbl_1_bss_90;
    M737EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M737VEC *q;

        t = fn_1_1FD58((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M737QENT *e1 = (M737QENT *)*dp;
            M737QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1C2FC(hub, (M737EVMSG *)e);
            fn_1_208E4(q);
        }
    }
}


typedef struct M737BoundCall_s {
    /* 0x0 */ s32 (*fn)(M737FUNCTOR *, void *);
    /* 0x4 */ void *arg;
} M737BOUNDCALL;

#pragma dont_inline on
/* Sends msg to the hub's listeners right away. */
void fn_1_1C2FC(M737EVHUB *volatile hub, M737EVMSG *msg)
{
    /* stack objects, highest slot first */
    M737BOUNDCALL ret;
    M737BOUNDCALL g;
    M737BOUNDCALL f;
    EVNODE *volatile it;
    EVNODE *tmp;
    EVNODE *volatile end;
    FNNODE *i;
    FNNODE *bvar;
    FNNODE *volatile last2;
    FNNODE *last;
    void *volatile fp;
    FNNODE *volatile c;
    FNNODE *volatile b2;
    M737FUNCTOR *volatile tk;
    void *volatile ta;
    EVNODE *volatile e2;
    FNNODE *volatile l2;
    FNNODE *volatile b1;
    EVNODE *volatile e1;
    EVPAIR *volatile pr;
    M737BOUNDCALL *volatile pv;
    FNNODE *volatile l1;
    FNNODE **volatile pl1;
    FNNODE **volatile bp1;
    M737FUNCTOR **volatile kp;
    FNSET *set;
    M737FUNCTOR **kr;
    FNSET *s2;
    M737BOUNDCALL *pf1;
    M737BOUNDCALL *pf2;
    FNNODE *volatile *pc;
    FNNODE **pa;
    FNNODE **pb;
    FNNODE **pc2;
    FNNODE **pd;
    FNNODE *volatile *pe;
    FNNODE **pf;
    FNNODE **pg;
    FNNODE **ph;

    fn_1_1CFEC((SPRNODE **)&tmp, (SPRCACHE *)&hub->map, &msg->key);
    it = tmp;
    e1 = (EVNODE *)&hub->map.root;
    e2 = e1;
    end = e2;
    if (it != end) {
        pr = &it->pair;
        set = &pr->set;
        s2 = set;
        if (s2->size != 0) {
            fp = (void *)fn_1_1C4C4;
            f.fn = fp;
            pf1 = &f;
            f.arg = msg;
            pv = &f;
            pf2 = &f;
            g = *pf2;
            l1 = (FNNODE *)&set->root;
            l2 = l1;
            c = l2;
            pc = &c;
            last = c;
            pl1 = &last;
            pa = pl1;
            pb = &last;
            pc2 = &last;
            last2 = *pc2;
            pd = &set->begin;
            b1 = *pd;
            b2 = b1;
            pe = &b2;
            bvar = b2;
            bp1 = &bvar;
            pf = bp1;
            pg = &bvar;
            ph = &bvar;
            i = *ph;
            /* MATCH HACK */
            (void)pf1, (void)pf1;
            (void)pc, (void)pc;
            (void)pa, (void)pa;
            (void)pb, (void)pb;
            (void)pe, (void)pe;
            (void)pf, (void)pf;
            (void)pg, (void)pg;
            while (i != last2) {
                kp = &i->key;
                kr = kp;
                ta = g.arg;
                tk = *kr;
                g.fn(tk, ta);
                fn_1_1D0F8(&i);
            }
            ret.fn = g.fn;
            ret.arg = g.arg;
            goto done;
        }
    }
    printf("CEventBroadcaster::WARNING\nlistener not found in ch.%d\n", msg->key);
done:;
}


/* fn_1_1C4C4: from m783DLL fn_1_194A0 (same, 92.4%) */
#pragma dont_inline on
#pragma cplusplus on
s32 fn_1_1C4C4(M737VOBJ *f, void *arg)
{
    ((M737VFunctor *)f)->Call(arg);
    return 0;
}
#pragma cplusplus reset


#pragma dont_inline on
/* Posts msg: queued until hub time + delay when delay > 0, else sent at once. */
void fn_1_1C504(M737EVMSG *msg, f32 delay)
{
    /* stack objects, highest slot first */
    M737QENT ent;
    M737BOUNDCALL f;
    M737BOUNDCALL g;
    M737BOUNDCALL ret;
    void *volatile fp;
    FNNODE *last;
    FNNODE *volatile last2;
    FNNODE *bvar;
    FNNODE *i;
    EVNODE *volatile end;
    EVNODE *tmp;
    EVNODE *volatile it;
    FNSET *volatile s2v;
    FNNODE *volatile c;
    FNSET *volatile sv1;
    FNNODE *volatile b2;
    FNSET *volatile sv2;
    M737FUNCTOR *volatile tk;
    void *volatile ta;
    EVNODE *volatile e2;
    FNNODE *volatile l2;
    FNNODE *volatile b1;
    M737EVHUB *volatile hubt;
    M737QENT *volatile qp;
    EVNODE *volatile e1;
    EVPAIR *volatile pr;
    M737BOUNDCALL *volatile pv;
    FNNODE *volatile l1;
    FNNODE **volatile pl1;
    FNNODE **volatile pl2;
    FNNODE **volatile bp1;
    FNNODE **volatile bp2;
    FNNODE **volatile bp3;
    M737FUNCTOR **volatile kp;
    M737EVHUB *hub;
    FNSET *set;
    M737FUNCTOR **kr;
    FNSET *s2;
    M737BOUNDCALL *pf1;
    M737BOUNDCALL *pf2;
    FNNODE *volatile *pc;
    FNNODE **pa;
    FNNODE **pb;
    FNNODE **pc2;
    FNNODE **pd;
    FNNODE *volatile *pe;
    FNNODE **pf;
    FNNODE **pg;
    f32 t;

    hubt = lbl_1_bss_90;
    hub = hubt;
    if (hub != 0) {
        if (delay > 0.0f) {
            t = hub->time + delay;
            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_20968(&hub->queue, qp);
        } else {
            fn_1_1CFEC((SPRNODE **)&tmp, (SPRCACHE *)&hub->map, &msg->key);
            it = tmp;
            e1 = (EVNODE *)&hub->map.root;
            e2 = e1;
            end = e2;
            if (it != end) {
                pr = &it->pair;
                set = &pr->set;
                s2v = set;
                s2 = s2v;
                if (s2->size != 0) {
                    fp = (void *)fn_1_1C4C4;
                    f.fn = fp;
                    pf1 = &f;
                    f.arg = msg;
                    pv = &f;
                    pf2 = &f;
                    g = *pf2;
                    sv1 = set;
                    l1 = (FNNODE *)&sv1->root;
                    l2 = l1;
                    c = l2;
                    pc = &c;
                    last = c;
                    pl1 = &last;
                    pa = pl1;
                    pl2 = &last;
                    pb = pl2;
                    pc2 = &last;
                    last2 = *pc2;
                    sv2 = set;
                    pd = &sv2->begin;
                    b1 = *pd;
                    b2 = b1;
                    pe = &b2;
                    bvar = b2;
                    bp1 = &bvar;
                    pf = bp1;
                    bp2 = &bvar;
                    pg = bp2;
                    bp3 = &bvar;
                    i = *bp3;
                    /* MATCH HACK */
                    (void)pf1, (void)pf1;
                    (void)pc, (void)pc;
                    (void)pa, (void)pa;
                    (void)pb, (void)pb;
                    (void)pe, (void)pe;
                    (void)pf, (void)pf;
                    (void)pg, (void)pg;
                    while (i != last2) {
                        kp = &i->key;
                        kr = kp;
                        ta = g.arg;
                        tk = *kr;
                        g.fn(tk, ta);
                        fn_1_1D0F8(&i);
                    }
                    ret.fn = g.fn;
                    ret.arg = g.arg;
                    goto done;
                }
            }
            printf("CEventBroadcaster::WARNING\nlistener not found in ch.%d\n", msg->key);
        }
    }
done:;
}


/* fn_1_1C780: from m784DLL fn_1_165A0 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_1C780(void *p)
{
    *(void **)p = &lbl_1_data_F4;
    *(void **)p = &lbl_1_data_A08;
}


/* fn_1_1C79C: from m784DLL fn_1_165BC (ops, 99.2%) */
#pragma dont_inline on
void *fn_1_1C79C(void *p, s16 del)
{
#define self ((M737FUNCTOR *)p)
    M737EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M737EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {

        self->vtbl = (void *)&lbl_1_data_A08;
        tmp = lbl_1_bss_90;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M737FUNCTOR *fp;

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
                fn_1_1CF50(s, &fp);
                fn_1_1D0F8(&it);
            }
        }
        if (self != 0) {
            self->vtbl = (void *)&lbl_1_data_F4;
        }
        if (del > 0) {
            fn_1_1812C(self);
        }
    }
    return p;
#undef self
}


/* fn_1_1C888: from m732DLL fn_1_18994 (same, 99.0%) */
#pragma dont_inline on
void fn_1_1C888(void *f, s32 key)
{
    M737EVHUB *hub;
    M737EVHUB *tmp = lbl_1_bss_90;

    hub = tmp;
    fn_1_1BCF0(&hub->map, key, f);
}


#pragma dont_inline on
/* Posts {key, b, c}. */
void fn_1_1C8DC(s32 volatile a, s32 volatile b, s32 *volatile c3, f32 delay)
{
    /* stack objects, highest slot first */
    M737EVMSG msg = { 0, 0, 0 };
    M737QENT ent;
    M737BOUNDCALL f;
    M737BOUNDCALL g;
    M737BOUNDCALL ret;
    void *volatile fp;
    FNNODE *last;
    FNNODE *volatile last2;
    FNNODE *bvar;
    FNNODE *i;
    EVNODE *volatile end;
    EVNODE *tmp;
    EVNODE *volatile it;
    FNSET *volatile s2v;
    FNNODE *volatile c;
    FNSET *volatile sv1;
    FNNODE *volatile b2;
    FNSET *volatile sv2;
    M737FUNCTOR *volatile tk;
    void *volatile ta;
    EVNODE *volatile e2;
    FNNODE *volatile l2;
    FNNODE *volatile b1;
    M737EVHUB *volatile hubt;
    M737QENT *volatile qp;
    EVNODE *volatile e1;
    EVPAIR *volatile pr;
    M737BOUNDCALL *volatile pv;
    FNNODE *volatile l1;
    FNNODE **volatile pl1;
    FNNODE **volatile pl2;
    FNNODE **volatile bp1;
    FNNODE **volatile bp2;
    FNNODE **volatile bp3;
    M737FUNCTOR **volatile kp;
    M737EVHUB *hub;
    FNSET *set;
    M737EVHUB *hub2;
    M737FUNCTOR **kr;
    FNSET *s2;
    M737BOUNDCALL *pf1;
    M737BOUNDCALL *pf2;
    FNNODE *volatile *pc;
    FNNODE **pa;
    FNNODE **pb;
    FNNODE **pc2;
    FNNODE **pd;
    FNNODE *volatile *pe;
    FNNODE **pf;
    FNNODE **pg;
    f32 t;

    msg.key = a;
    msg.b = b;
    msg.c = c3;
    hubt = lbl_1_bss_90;
    hub = hubt;
    if (hub != 0) {
        if (delay > 0.0f) {
            t = hub->time + delay;
            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_20968(&hub->queue, qp);
        } else {
            hub2 = hub;
            fn_1_1CFEC((SPRNODE **)&tmp, (SPRCACHE *)&hub2->map, &msg.key);
            it = tmp;
            e1 = (EVNODE *)&hub2->map.root;
            e2 = e1;
            end = e2;
            if (it != end) {
                pr = &it->pair;
                set = &pr->set;
                s2v = set;
                s2 = s2v;
                if (s2->size != 0) {
                    fp = (void *)fn_1_1C4C4;
                    f.fn = fp;
                    pf1 = &f;
                    f.arg = &msg;
                    pv = &f;
                    pf2 = &f;
                    g = *pf2;
                    sv1 = set;
                    l1 = (FNNODE *)&sv1->root;
                    l2 = l1;
                    c = l2;
                    pc = &c;
                    last = c;
                    pl1 = &last;
                    pa = pl1;
                    pl2 = &last;
                    pb = pl2;
                    pc2 = &last;
                    last2 = *pc2;
                    sv2 = set;
                    pd = &sv2->begin;
                    b1 = *pd;
                    b2 = b1;
                    pe = &b2;
                    bvar = b2;
                    bp1 = &bvar;
                    pf = bp1;
                    bp2 = &bvar;
                    pg = bp2;
                    bp3 = &bvar;
                    i = *bp3;
                    /* MATCH HACK */
                    (void)pf1, (void)pf1;
                    (void)pc, (void)pc;
                    (void)pa, (void)pa;
                    (void)pb, (void)pb;
                    (void)pe, (void)pe;
                    (void)pf, (void)pf;
                    (void)pg, (void)pg;
                    while (i != last2) {
                        kp = &i->key;
                        kr = kp;
                        ta = g.arg;
                        tk = *kr;
                        g.fn(tk, ta);
                        fn_1_1D0F8(&i);
                    }
                    ret.fn = g.fn;
                    ret.arg = g.arg;
                    goto done;
                }
            }
            printf("CEventBroadcaster::WARNING\nlistener not found in ch.%d\n", msg.key);
        }
    }
done:;
}


#pragma dont_inline on
/* Posts {key, b} (no payload pointer). */
void fn_1_1CBA0(s32 volatile a, s32 volatile b, f32 delay)
{
    /* stack objects, highest slot first */
    M737EVMSG msg = { 0, 0, 0 };
    M737QENT ent;
    M737BOUNDCALL f;
    M737BOUNDCALL g;
    M737BOUNDCALL ret;
    void *volatile fp;
    FNNODE *last;
    FNNODE *volatile last2;
    FNNODE *bvar;
    FNNODE *i;
    EVNODE *volatile end;
    EVNODE *tmp;
    EVNODE *volatile it;
    FNSET *volatile s2v;
    FNNODE *volatile c;
    FNSET *volatile sv1;
    FNNODE *volatile b2;
    FNSET *volatile sv2;
    M737FUNCTOR *volatile tk;
    void *volatile ta;
    EVNODE *volatile e2;
    FNNODE *volatile l2;
    FNNODE *volatile b1;
    M737EVHUB *volatile hubt;
    M737QENT *volatile qp;
    EVNODE *volatile e1;
    EVPAIR *volatile pr;
    M737BOUNDCALL *volatile pv;
    FNNODE *volatile l1;
    FNNODE **volatile pl1;
    FNNODE **volatile pl2;
    FNNODE **volatile bp1;
    FNNODE **volatile bp2;
    FNNODE **volatile bp3;
    M737FUNCTOR **volatile kp;
    M737EVHUB *hub;
    FNSET *set;
    M737EVHUB *hub2;
    M737FUNCTOR **kr;
    FNSET *s2;
    M737BOUNDCALL *pf1;
    M737BOUNDCALL *pf2;
    FNNODE *volatile *pc;
    FNNODE **pa;
    FNNODE **pb;
    FNNODE **pc2;
    FNNODE **pd;
    FNNODE *volatile *pe;
    FNNODE **pf;
    FNNODE **pg;
    f32 t;

    msg.key = a;
    msg.b = b;
    hubt = lbl_1_bss_90;
    hub = hubt;
    if (hub != 0) {
        if (delay > 0.0f) {
            t = hub->time + delay;
            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_20968(&hub->queue, qp);
        } else {
            hub2 = hub;
            fn_1_1CFEC((SPRNODE **)&tmp, (SPRCACHE *)&hub2->map, &msg.key);
            it = tmp;
            e1 = (EVNODE *)&hub2->map.root;
            e2 = e1;
            end = e2;
            if (it != end) {
                pr = &it->pair;
                set = &pr->set;
                s2v = set;
                s2 = s2v;
                if (s2->size != 0) {
                    fp = (void *)fn_1_1C4C4;
                    f.fn = fp;
                    pf1 = &f;
                    f.arg = &msg;
                    pv = &f;
                    pf2 = &f;
                    g = *pf2;
                    sv1 = set;
                    l1 = (FNNODE *)&sv1->root;
                    l2 = l1;
                    c = l2;
                    pc = &c;
                    last = c;
                    pl1 = &last;
                    pa = pl1;
                    pl2 = &last;
                    pb = pl2;
                    pc2 = &last;
                    last2 = *pc2;
                    sv2 = set;
                    pd = &sv2->begin;
                    b1 = *pd;
                    b2 = b1;
                    pe = &b2;
                    bvar = b2;
                    bp1 = &bvar;
                    pf = bp1;
                    bp2 = &bvar;
                    pg = bp2;
                    bp3 = &bvar;
                    i = *bp3;
                    /* MATCH HACK */
                    (void)pf1, (void)pf1;
                    (void)pc, (void)pc;
                    (void)pa, (void)pa;
                    (void)pb, (void)pb;
                    (void)pe, (void)pe;
                    (void)pf, (void)pf;
                    (void)pg, (void)pg;
                    while (i != last2) {
                        kp = &i->key;
                        kr = kp;
                        ta = g.arg;
                        tk = *kr;
                        g.fn(tk, ta);
                        fn_1_1D0F8(&i);
                    }
                    ret.fn = g.fn;
                    ret.arg = g.arg;
                    goto done;
                }
            }
            printf("CEventBroadcaster::WARNING\nlistener not found in ch.%d\n", msg.key);
        }
    }
done:;
}


/* fn_1_1CE58: from m784DLL fn_1_16C78 (same, 100.0%) */
#pragma dont_inline off
EVMAP *fn_1_1CE58(EVMAP *m, s16 del)
{
    if (m != 0) {
        EVNODE **p = EvRoot(m);

        if (*p != 0) {
            EVNODE **q = EvRoot(m);

            fn_1_1D1B0(m, *q);
        }
        if (del > 0) {
            fn_1_1812C(m);
        }
    }
    return m;
}


/* fn_1_1CED4: from m784DLL fn_1_16CF4 (same, 100.0%) */
#pragma dont_inline off
FNSET *fn_1_1CED4(FNSET *s, s16 del)
{
    if (s != 0) {
        FNNODE **p = FnRoot(s);

        if (*p != 0) {
            FNNODE **q = FnRoot(s);

            fn_1_1DB24(s, *q);
        }
        if (del > 0) {
            fn_1_1812C(s);
        }
    }
    return s;
}


/* fn_1_1CF50: from m784DLL fn_1_16D70 (same, 100.0%) */
#pragma dont_inline on
u8 fn_1_1CF50(FNSET *s, M737FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1E204(&tmp, s, key);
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

        fn_1_1ED04(s, px);
    }
    return 1;
}


/* fn_1_1CFEC: from m781DLL fn_1_104D4 (same, 85.2%) */
#pragma dont_inline off
void fn_1_1CFEC(SPRNODE **volatile out, SPRCACHE *m, s32 *key)
{
    u8 *volatile c;
    u8 *volatile c2;
    u8 *volatile c1;
    SPRNODE *volatile e;
    SPRNODE **volatile ot;
    SPRNODE **volatile otb;
    SPRNODE *cur;
    SPRNODE *best;
    SPRNODE **ob;
    SPRNODE **o;
    SPRNODE **rp;
    SPRNODE **o2;
    SPRNODE **volatile *po;
    SPRNODE **o2b;
    SPRNODE *e2;
    SPRNODE **ra;
    SPRNODE **ba;
    u8 *cp;
    SPRNODE **ea;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (SPRNODE *)ba;
    while (cur != 0) {
        cp = &m->cmp;
        c = cp;
        if ((u8)(cur->pair.key < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (SPRNODE *)ea || (c1 = &m->cmp, c2 = c1, (u8)(*key < best->pair.key) != 0)) {
        e = (SPRNODE *)&m->root;
        e2 = e;
        o = out;
        *o = e2;
        ot = o;
        o2 = ot;
        (void)o2; /* MATCH HACK */
        (void)o2;
        po = (SPRNODE ***)&out;
        /* MATCH HACK */
        (void)po;
        (void)po;
        asm { opword 0x80790000 }
    } else {
        ob = out;
        *ob = best;
        otb = ob;
        o2b = otb;
        (void)o2b; /* MATCH HACK */
    }
}


/* fn_1_1D0F8: from m784DLL fn_1_16F18 (same, 98.5%) */
#pragma dont_inline on
#define IT ((FNNODE **)itp)
void fn_1_1D0F8(void *itp)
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
        u32 *pp;
        FNNODE *a;
        FNNODE *b;
        u32 *pq;
        FNNODE *g;
        u32 *pe;
        FNNODE *h;
        FNNODE *e;
        FNNODE *f;

        goto test;
    body:
        pp = &(*IT)->parent;
        a = (FNNODE *)(*pp & ~1);
        b = a;
        *IT = b;
    test:
        pq = &(*IT)->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*IT != h->left) {
            goto body;
        }
        pe = &(*IT)->parent;
        e = (FNNODE *)(*pe & ~1);
        f = e;
        *IT = f;
    }
}
#undef IT


/* EVMAP subtree erase (post order). */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1DB24(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1DB24(s, (c)->right); \
    } \
    fn_1_1FDAC(fn_1_1D980(s), &(c)->key); \
    fn_1_1FD84(fn_1_1D978(s), (c), 1);

/* MATCH HACK */
#define FN_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        FN_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        FN_ERASE3(C1) \
    } \
    fn_1_1D980(s); \
    (void)(b); \
    fn_1_1D978(s); \
    fn_1_1812C(b);

#define FN_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        FN_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        FN_ERASE2(B1, C2, C3) \
    } \
    fn_1_1FD74(s); \
    (void)(a); \
    fn_1_1FD70(&s->root); \
    fn_1_1812C(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1D1B0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1D1B0(m, (c)->right); \
    } \
    fn_1_1FDD8(fn_1_1D98C(m), &(c)->pair); \
    fn_1_1FDB0(fn_1_1D984(m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_1D98C(m); \
    fn_1_1BE9C(&(b)->pair, -1); \
    fn_1_1D984(m); \
    fn_1_1812C(b);

#define EV_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EV_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EV_ERASE2(B1, C2, C3) \
    } \
    fn_1_1FD80(m); \
    if (&(a)->pair != 0) { \
        fn_1_1FC78(&(a)->pair.set, -1); \
    } \
    fn_1_1FD7C(&m->root); \
    fn_1_1812C(a);

#define s (&n->pair.set)
void fn_1_1D1B0(EVMAP *m, EVNODE *n)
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
        EV_ERASE1(a, lb0, lb1, lc0, lc1, lc2, lc3)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EV_ERASE1(a, rb0, rb1, rc0, rc1, rc2, rc3)
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_1FD78(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    FN_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    fn_1_1812C(n);
}
#undef s
#undef FN_ERASE1
#undef FN_ERASE2
#undef FN_ERASE3
#undef EV_ERASE1
#undef EV_ERASE2
#undef EV_ERASE3


/* fn_1_1D978: from m784DLL fn_1_17798 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_1D978(void *p)
{
    return (u8 *)p + 4;
}


/* fn_1_1D980: from m784DLL fn_1_177A0 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_1D980(void *p)
{
    return p;
}


/* fn_1_1D984: from m784DLL fn_1_177A4 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_1D984(void *p)
{
    return (u8 *)p + 4;
}


/* fn_1_1D98C: from m784DLL fn_1_177AC (same, 100.0%) */
#pragma dont_inline on
void *fn_1_1D98C(void *p)
{
    return p;
}


#pragma dont_inline off
/* map<s32, set<functor>>::insert_unique: returns the node and whether it was inserted. */
EVINS *fn_1_1D990(EVINS *out, EVMAP *m, EVPAIR *pair)
{
    EVNODE *pred = NULL;
    EVNODE **ra = &m->root;
    EVNODE *parent = (EVNODE *)ra;
    u8 left;
    u8 upd;
    EVNODE **cr = &m->root;
    EVNODE **cr2 = cr;
    EVNODE *cur = *cr2;
    EVNODE *volatile vt;
    EVNODE *volatile vp;
    u8 *cp;
    u8 *volatile c; /* MATCH HACK */
    u8 *cp2;
    u8 *volatile c2; /* MATCH HACK */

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
        cur = fn_1_1E2EC(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_A1A & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_A1B & 0xFF); /* MATCH HACK */
    return out;
}


/* fn_1_1DAE4: from m784DLL fn_1_17904 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1DAE4(void *pv, u8 *a, u8 *b)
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


/* fn_1_1DB24: from m784DLL fn_1_17944 (same, 98.0%) */
#pragma dont_inline on
#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_1FD74(s); \
    fn_1_1FD70(&s->root); \
    fn_1_1812C(a);
#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_1D980(s); \
    fn_1_1D978(s); \
    fn_1_1812C(b);
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1DB24(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1DB24(s, (c)->right); \
    } \
    fn_1_1FDAC(fn_1_1D980(s), &(c)->key); \
    fn_1_1FD84(fn_1_1D978(s), (c), 1);
void fn_1_1DB24(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DB24(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DB24(s, (c)->right);      }      fn_1_1FDAC(fn_1_1D980(s), &(c)->key);      fn_1_1FD84(fn_1_1D978((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DB24(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DB24(s, (c)->right);      }      fn_1_1FDAC(fn_1_1D980(s), &(c)->key);      fn_1_1FD84(fn_1_1D978((void *)((FNSET *)s)), (c), 1);      }      fn_1_1D980(s);      fn_1_1D978((void *)((FNSET *)s));      fn_1_1812C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DB24(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DB24(s, (c)->right);      }      fn_1_1FDAC(fn_1_1D980(s), &(c)->key);      fn_1_1FD84(fn_1_1D978((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DB24(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DB24(s, (c)->right);      }      fn_1_1FDAC(fn_1_1D980(s), &(c)->key);      fn_1_1FD84(fn_1_1D978((void *)((FNSET *)s)), (c), 1);      }      fn_1_1D980(s);      fn_1_1D978((void *)((FNSET *)s));      fn_1_1812C(b);      }      fn_1_1FD74(s);      fn_1_1FD70(&s->root);      fn_1_1812C(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DB24(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DB24(s, (c)->right);      }      fn_1_1FDAC(fn_1_1D980(s), &(c)->key);      fn_1_1FD84(fn_1_1D978((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DB24(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DB24(s, (c)->right);      }      fn_1_1FDAC(fn_1_1D980(s), &(c)->key);      fn_1_1FD84(fn_1_1D978((void *)((FNSET *)s)), (c), 1);      }      fn_1_1D980(s);      fn_1_1D978((void *)((FNSET *)s));      fn_1_1812C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DB24(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DB24(s, (c)->right);      }      fn_1_1FDAC(fn_1_1D980(s), &(c)->key);      fn_1_1FD84(fn_1_1D978((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DB24(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DB24(s, (c)->right);      }      fn_1_1FDAC(fn_1_1D980(s), &(c)->key);      fn_1_1FD84(fn_1_1D978((void *)((FNSET *)s)), (c), 1);      }      fn_1_1D980(s);      fn_1_1D978((void *)((FNSET *)s));      fn_1_1812C(b);      }      fn_1_1FD74(s);      fn_1_1FD70(&s->root);      fn_1_1812C(a);
    }
    (void)n;
    fn_1_1812C(n);
}
#undef FN_ERASE1
#undef FN_ERASE2
#undef FN_ERASE3


/* fn_1_1DF84: from m784DLL fn_1_17DA4 (ops, 91.3%) */
#pragma dont_inline off
FNINS *fn_1_1DF84(FNINS *out, FNSET *s, M737FUNCTOR **key)
{
    FNNODE *pred = NULL;
    FNNODE **ra = &s->root;
    FNNODE *parent = (FNNODE *)ra;
    u8 left;
    u8 upd;
    FNNODE **cr = &s->root;
    FNNODE **cr2 = cr;
    FNNODE *cur = *cr2;
    FNNODE *volatile vt;
    FNNODE *volatile vp;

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
        cur = fn_1_1E42C(s, parent, left, upd, key);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_A18 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_A19 & 0xFF); /* MATCH HACK */
    return out;
}


/* fn_1_1E0C0: from m708DLL fn_1_13220 (same, 93.7%) */
#pragma dont_inline on
FNSET *fn_1_1E0C0(FNSET *dst, FNSET *src)
{
    FNNODE **volatile t1;
    FNNODE **volatile t2;
    FNNODE **volatile t3;
    FNNODE **volatile bpv;
    FNNODE **volatile t4;
    FNNODE *volatile rv;
    FNNODE *x;
    u32 *par;
    FNNODE **bp;
    FNNODE **t5;
    FNNODE **p1;
    FNNODE **p2;
    FNNODE **rp;
    FNNODE **pp;
    FNNODE **bp2;
    FNNODE *tv;
    FNNODE *y;
    FNNODE *v1;
    FNNODE *sroot;

    dst->size = src->size;
    dst->root = src->root;
    dst->begin = src->begin;
    p1 = &src->root;
    v1 = *p1;
    if (v1 != 0) {
        p2 = &src->root;
        sroot = *p2;
        t1 = &dst->root;
        rp = t1;
        *rp = fn_1_1E578(dst, sroot);
        t2 = &dst->root;
        tv = (FNNODE *)t2;
        t3 = &dst->root;
        pp = t3;
        par = &(*pp)->parent;
        *par = (u32)tv | (*par & 1);
        bpv = &dst->begin;
        bp = bpv;
        t4 = &dst->root;
        t5 = t4;
        x = *t5;
        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *bp = y;
    } else {
        rv = (FNNODE *)&dst->root;
        bp2 = &dst->begin;
        *bp2 = rv;
    }
    return dst;
}


/* fn_1_1E1C4: from m784DLL fn_1_17FE4 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1E1C4(FNSET *s, u8 *a, u8 *b)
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


/* fn_1_1E204: from m781DLL fn_1_180D0 (same, 90.4%) */
#pragma dont_inline off
void fn_1_1E204(FNNODE **volatile out, FNSET *s, M737FUNCTOR **key)
{
    FNNODE **volatile ot;
    FNNODE **volatile otb;
    FNNODE *cur;
    FNNODE *best;
    FNNODE **ob;
    FNNODE **o;
    FNNODE **rp;
    FNNODE **o2;
    FNNODE **volatile *po;
    FNNODE **o2b;
    FNNODE *e2;
    FNNODE **ra;
    FNNODE **ba;
    FNNODE **ea;
    FNNODE *e;

    ra = &s->root;
    rp = ra;
    cur = *rp;
    ba = &s->root;
    best = (FNNODE *)ba;
    while (cur != 0) {
        if ((u8)((u32)cur->key < (u32)*key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &s->root;
    if (best == (FNNODE *)ea || (u8)((u32)*key < (u32)best->key) != 0) {
        e = (FNNODE *)&s->root;
        e2 = e;
        o = out;
        *o = e2;
        ot = o;
        o2 = ot;
        (void)o2; /* MATCH HACK */
        (void)o2;
        po = (FNNODE ***)&out;
        /* MATCH HACK */
        (void)po;
        (void)po;
        asm { opword 0x80790000 }
    } else {
        ob = out;
        *ob = best;
        otb = ob;
        o2b = otb;
        (void)o2b; /* MATCH HACK */
    }
}


/* fn_1_1E2EC: from m784DLL fn_1_1810C (ops, 89.4%) */
#pragma dont_inline on
EVNODE *fn_1_1E2EC(EVMAP *m, EVNODE *parent, volatile u8 left, volatile u8 upd, EVPAIR *volatile pair)
{
    EVNODE *nn;
    EVNODE *nn2;
    EVNODE *nn3;
    s32 maxn = -1;
    EVMAP *ms = m;
    u32 sz = ms->size;

    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_A4B);
        fn_800F6464();
    }
    {
        EVNODE **ra = &m->root;
        EVNODE **volatile rp0 = ra; /* MATCH HACK */
    }
    nn = fn_1_1802C(0x1C);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_A31);
        fn_800F6464();
    }
    nn2 = nn;
    nn3 = nn2;
    {
        EVMAP *ma = m;

        fn_1_1FE04(ma, &nn3->pair, pair);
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

        fn_1_176AC((SPRNODE *)nn3, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        EVNODE **bp = &m->begin;

        *bp = nn3;
    }
    return nn3;
}


/* fn_1_1E42C: from m784DLL fn_1_1824C (ops, 87.3%) */
#pragma dont_inline on
FNNODE *fn_1_1E42C(FNSET *s, FNNODE *parent, u8 left, u8 upd, M737FUNCTOR **key)
{
    FNNODE *nn;
    FNNODE *nn2;
    FNSET *sc;
    FNSET *sp;
    FNNODE **rp;
    FNNODE **bp;
    FNNODE *nt;
    s32 maxn = -1;
    u32 sz;
    FNNODE **t0;
    M737FUNCTOR **dst;
    FNNODE **rq;
    FNNODE **volatile tv;
    M737FUNCTOR **volatile dv;

    sc = s;
    sz = sc->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_A4B);
        fn_800F6464();
    }
    t0 = (FNNODE **)&s->root;
    tv = t0;
    nn = fn_1_1802C(0x10);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_A31);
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
    fn_1_176AC((SPRNODE *)nn2, (SPRNODE *)*rp);
    if (upd != 0) {
        bp = &s->begin;
        *bp = nn2;
    }
    return nn2;
}


/* fn_1_1E578: from m784DLL fn_1_18398 (ops, 85.3%) */
#pragma dont_inline on
#define FN_COPY2(p, s, par, fld, ca, cb) \
    { \
        FNNODE *tmp = fn_1_1802C(0x10); \
        if (tmp == 0) { \
            fn_1_20FA8(lbl_1_data_A31); \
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
        M737FUNCTOR **kp = &p->key; \
        fn_1_1D980(dst); \
        kp = fn_1_20FA0(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_1ECC0(s); \
        fn_1_1EC68(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1FF14(fn_1_1D978(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_1E578(dst, (s)->left); \
        fn_1_1ECF0(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_1E578(dst, (s)->right); \
        fn_1_1ECF0(&c->right->parent, (u32)c); \
    } \
    fn_1_1FEE0(fn_1_1D980(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_1EC94(c, fn_1_1ECC0(s)); \
    { \
        FNNODE *t = c; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
FNNODE *fn_1_1E578(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M737FUNCTOR **volatile vb0;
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
    M737FUNCTOR **volatile v80;
    M737FUNCTOR **volatile v7c;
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
    M737FUNCTOR **volatile v50;
    M737FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M737FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M737FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M737FUNCTOR **volatile v10;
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
    vbc = fn_1_1802C(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_A31);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_1802C(0x10);
        if (v9c == 0) {
            fn_1_20FA8(lbl_1_data_A31);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1FF14(fn_1_1D978(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_1E578(dst, ls1->left);
                fn_1_1ECF0(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_1E578(dst, ls1->right);
                fn_1_1ECF0(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1FEE0(fn_1_1D980(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1EC94(c3a, fn_1_1ECC0(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1FF14(fn_1_1D978(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_1E578(dst, ls2->left);
                fn_1_1ECF0(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_1E578(dst, ls2->right);
                fn_1_1ECF0(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1FEE0(fn_1_1D980(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1EC94(c3b, fn_1_1ECC0(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1D980(dst);
        if ((v80 = fn_1_20FA0(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M737FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1ECC0(s2a);
        v2c = v78 = p2a;
        fn_1_1EC68(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_1802C(0x10);
        if (v6c == 0) {
            fn_1_20FA8(lbl_1_data_A31);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1FF14(fn_1_1D978(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_1E578(dst, ls3->left);
                fn_1_1ECF0(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_1E578(dst, ls3->right);
                fn_1_1ECF0(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1FEE0(fn_1_1D980(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1EC94(c3c, fn_1_1ECC0(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1FF14(fn_1_1D978(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_1E578(dst, ls4->left);
                fn_1_1ECF0(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_1E578(dst, ls4->right);
                fn_1_1ECF0(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1FEE0(fn_1_1D980(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1EC94(c3d, fn_1_1ECC0(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1D980(dst);
        if ((v50 = fn_1_20FA0(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M737FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1ECC0(s2b);
        v14 = v48 = p2b;
        fn_1_1EC68(&v48->parent, v0a != 0);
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
#undef FN_COPY2
#undef FN_COPY3


/* fn_1_1EC68: from m784DLL fn_1_18A88 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1EC68(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}


/* fn_1_1EC94: from m784DLL fn_1_18AB4 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1EC94(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}


/* fn_1_1ECC0: from m784DLL fn_1_18AE0 (same, 100.0%) */
#pragma dont_inline on
u8 fn_1_1ECC0(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}


/* fn_1_1ECF0: from m784DLL fn_1_18B10 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1ECF0(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}


/* fn_1_1ED04: from m781DLL fn_1_18BD0 (same, 95.4%) */
#pragma dont_inline off
void fn_1_1ED04(FNSET *s, FNNODE **it)
{
    FNNODE *volatile bg;
    FNNODE *volatile a;
    FNNODE *volatile b;
    FNNODE *volatile g;
    FNNODE *volatile a2;
    FNNODE *volatile b2;
    FNNODE **volatile rp;
    FNNODE *x;
    FNNODE *node;
    FNNODE **pbeg;
    FNNODE **src;
    u32 *pq;
    u32 *pp;
    u32 *pq2;
    FNNODE **pb;
    FNNODE *g2;
    FNNODE **r;
    u32 *sp;
    FNNODE *b0;
    FNNODE *y;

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
                a = (FNNODE *)(*pq & ~1);
                b = a;
                *it = b;
            climb:
                pp = &(*it)->parent;
                g = (FNNODE *)(*pp & ~1);
                g2 = g;
            } while (*it != g2->left);
            pq2 = &(*it)->parent;
            a2 = (FNNODE *)(*pq2 & ~1);
            b2 = a2;
            *it = b2;
        }
        src = it;
        *pbeg = *src;
    }
    rp = &s->root;
    r = rp;
    fn_1_1EE40(node, *r);
    fn_1_1812C(node);
    (void)node; /* MATCH HACK */
    sp = &s->size;
    (*sp)--;
}


#pragma dont_inline on
/* Red-black tree erase: unlink z (the node being removed) and rebalance. Shared by the functor sets and the event map. */
#pragma cplusplus on
void fn_1_1EE40(FNNODE *z, FNNODE *root)
{
    u32 *volatile s184;
    u32 *volatile s180;
    u32 *volatile s17c;
    u32 *volatile s178;
    FNNODE *volatile s174;
    u32 *volatile s170;
    u32 *volatile s16c;
    u32 *volatile s168;
    u32 *volatile s164;
    u32 *volatile s160;
    FNNODE *volatile s15c;
    u32 *volatile s158;
    FNNODE *volatile s154;
    FNNODE *volatile s150;
    FNNODE *volatile s14c;
    FNNODE *volatile s148;
    FNNODE *volatile s144;
    FNNODE *volatile s140;
    FNNODE *volatile s13c;
    FNNODE *volatile s138;
    FNNODE *volatile s134;
    FNNODE *volatile s130;
    FNNODE *volatile s12c;
    FNNODE *volatile s128;
    u32 *volatile s124;
    u32 *volatile s120;
    u32 *volatile s11c;
    u32 *volatile s118;
    u32 *volatile s114;
    FNNODE *volatile s110;
    u32 *volatile s10c;
    u32 *volatile s108;
    FNNODE *volatile s104;
    u32 *volatile s100;
    u32 *volatile sfc;
    FNNODE *volatile sf8;
    u32 *volatile sf4;
    u32 *volatile sf0;
    FNNODE *volatile sec;
    u32 *volatile se8;
    u32 *volatile se4;
    FNNODE *volatile se0;
    u32 *volatile sdc;
    u32 *volatile sd8;
    FNNODE *volatile sd4;
    FNNODE *volatile sd0;
    FNNODE *volatile scc;
    FNNODE *volatile sc8;
    FNNODE *volatile sc4;
    FNNODE *volatile sc0;
    FNNODE *volatile sbc;
    FNNODE *volatile sb8;
    FNNODE *volatile sb4;
    FNNODE *volatile sb0;
    FNNODE *volatile sac;
    FNNODE *volatile sa8;
    FNNODE *volatile sa4;
    FNNODE *volatile sa0;
    FNNODE *volatile s9c;
    FNNODE *volatile s98;
    FNNODE *volatile s94;
    FNNODE *volatile s90;
    FNNODE *volatile s8c;
    FNNODE *volatile s88;
    FNNODE *volatile s84;
    FNNODE *volatile s80;
    FNNODE *volatile s7c;
    FNNODE *volatile s78;
    FNNODE *volatile s74;
    FNNODE *volatile s70;
    FNNODE *volatile s6c;
    FNNODE *volatile s68;
    FNNODE *volatile s64;
    FNNODE *volatile s60;
    FNNODE *volatile s5c;
    FNNODE *volatile s58;
    FNNODE *volatile s54;
    FNNODE *volatile s50;
    FNNODE *volatile s4c;
    FNNODE *volatile s48;
    FNNODE *volatile s44;
    FNNODE *volatile s40;
    FNNODE *volatile s3c;
    FNNODE *volatile s38;
    FNNODE *volatile s34;
    FNNODE *volatile s30;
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
    FNNODE *xp;
    FNNODE *w;
    FNNODE *w2;
    FNNODE *y;
    FNNODE *x;
    FNNODE *r26;
    FNNODE *r25;
    FNNODE *r24;
    FNNODE *r23;
    FNNODE *r22;
    FNNODE *r21;
    FNNODE *n20;
    FNNODE *wl;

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
                sd0 = (FNNODE *)(*s124 & ~1);
                scc = sd0;
                y = scc;
            climb:
                s120 = &y->parent;
                sc8 = (FNNODE *)(*s120 & ~1);
                sc4 = sc8;
            } while (y != sc4->left);
            s11c = &y->parent;
            sc0 = (FNNODE *)(*s11c & ~1);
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
    sb4 = (FNNODE *)(*s184 & ~1);
    sb0 = sb4;
    xp = sb0;
    if (x != 0) {
        x->parent = (u32)xp | (x->parent & 1);
    }
    s180 = &y->parent;
    sac = (FNNODE *)(*s180 & ~1);
    sa8 = sac;
    if (y == sa8->left) {
        s17c = &y->parent;
        sa4 = (FNNODE *)(*s17c & ~1);
        sa0 = sa4;
        sa0->left = x;
        left = 1;
    } else {
        s178 = &y->parent;
        s9c = (FNNODE *)(*s178 & ~1);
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
        s94 = (FNNODE *)(*s16c & ~1);
        s90 = s94;
        if (z == s90->left) {
            s168 = &y->parent;
            s8c = (FNNODE *)(*s168 & ~1);
            s88 = s8c;
            s88->left = y;
        } else {
            s164 = &y->parent;
            s84 = (FNNODE *)(*s164 & ~1);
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
                s7c = (FNNODE *)(xp->parent & ~1);
                if (xp == s7c->left) {
                    s78 = (FNNODE *)(xp->parent & ~1);
                    s78->left = r26;
                } else {
                    s74 = (FNNODE *)(xp->parent & ~1);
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
                s70 = (FNNODE *)(x->parent & ~1);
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
                    s6c = (FNNODE *)(w->parent & ~1);
                    if (w == s6c->left) {
                        s68 = (FNNODE *)(w->parent & ~1);
                        s68->left = r25;
                    } else {
                        s64 = (FNNODE *)(w->parent & ~1);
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
                s60 = (FNNODE *)(xp->parent & ~1);
                if (xp == s60->left) {
                    s5c = (FNNODE *)(xp->parent & ~1);
                    s5c->left = r24;
                } else {
                    s58 = (FNNODE *)(xp->parent & ~1);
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
                s54 = (FNNODE *)(xp->parent & ~1);
                if (xp == s54->left) {
                    s50 = (FNNODE *)(xp->parent & ~1);
                    s50->left = r23;
                } else {
                    s4c = (FNNODE *)(xp->parent & ~1);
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
                s48 = (FNNODE *)(x->parent & ~1);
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
                    s44 = (FNNODE *)(w2->parent & ~1);
                    if (w2 == s44->left) {
                        s40 = (FNNODE *)(w2->parent & ~1);
                        s40->left = r22;
                    } else {
                        s3c = (FNNODE *)(w2->parent & ~1);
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
                s38 = (FNNODE *)(xp->parent & ~1);
                if (xp == s38->left) {
                    s34 = (FNNODE *)(xp->parent & ~1);
                    s34->left = r21;
                } else {
                    s30 = (FNNODE *)(xp->parent & ~1);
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


/* fn_1_1FC20: from m784DLL fn_1_19A40 (same, 100.0%) */
#pragma dont_inline on
EVPAIR *fn_1_1FC20(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1E0C0(dst, set);
    return self;
}


/* fn_1_1FC78: from m784DLL fn_1_19A98 (same, 100.0%) */
#pragma dont_inline off
void *fn_1_1FC78(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_1DB24(S, *q);
            }
        }
        if (del > 0) {
            fn_1_1812C(S);
        }
    }
    return S;
#undef S
}


/* fn_1_1FCFC: from m708DLL fn_1_CE8 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_1FCFC(void *obj, s16 del)
{
    if (obj != 0) {
        lbl_1_bss_C = 0;
        if (del > 0) {
            fn_1_1812C(obj);
        }
    }
    return obj;
}


/* fn_1_1FD58: from m784DLL fn_1_19BD0 (ops, 100.0%) */
#pragma dont_inline on
f32 fn_1_1FD58(f32 x)
{
    return lbl_1_rodata_7C0 * x;
}


/* fn_1_1FD70: from m784DLL fn_1_19BE8 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1FD70(void *p)
{
}


/* fn_1_1FD74: from m784DLL fn_1_19BEC (same, 100.0%) */
#pragma dont_inline on
void fn_1_1FD74(void *p)
{
}


/* fn_1_1FD78: from m784DLL fn_1_19BF0 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_1FD78(void *p)
{
    return p;
}


/* fn_1_1FD7C: from m784DLL fn_1_19BF4 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1FD7C(void *p)
{
}


/* fn_1_1FD80: from m784DLL fn_1_19BF8 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1FD80(void *p)
{
}


/* fn_1_1FD84: from m784DLL fn_1_19BFC (same, 100.0%) */
#pragma dont_inline on
void fn_1_1FD84(void *alloc, void *p, s32 n)
{
    fn_1_1812C(p);
}


/* fn_1_1FDAC: from m784DLL fn_1_19C24 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1FDAC(void *alloc, void *p)
{
}


/* fn_1_1FDB0: from m784DLL fn_1_19C28 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1FDB0(void *alloc, void *p, s32 n)
{
    fn_1_1812C(p);
}


/* fn_1_1FDD8: from m784DLL fn_1_19C50 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1FDD8(void *alloc, void *elem)
{
    fn_1_1BE9C(elem, -1);
}


/* fn_1_1FE04: from m784DLL fn_1_19C7C (same, 100.0%) */
#pragma dont_inline on
void fn_1_1FE04(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1FE58(p, srcv);
    }
}


/* fn_1_1FE58: from m784DLL fn_1_19CD0 (same, 100.0%) */
#pragma dont_inline on
EVPAIR *fn_1_1FE58(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1FEA4(&dst->set, &src->set);
    return dst;
}


/* fn_1_1FEA4: from m784DLL fn_1_19D1C (same, 100.0%) */
#pragma dont_inline on
FNSET *fn_1_1FEA4(FNSET *dst, FNSET *src)
{
    fn_1_1E0C0(dst, src);
    return dst;
}


/* fn_1_1FEE0: from m784DLL fn_1_19D58 (same, 100.0%) */
#pragma dont_inline on
void fn_1_1FEE0(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}


/* fn_1_1FF14: from m784DLL fn_1_19D8C (ops, 100.0%) */
#pragma dont_inline on
void *fn_1_1FF14(void *alloc, u32 n, void *hint)
{
    void *p = fn_1_1802C(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_A31);
        fn_800F6464();
    }
    return p;
}


/* fn_1_1FF78: from m784DLL fn_1_19DF0 (same, 99.4%) */
#pragma dont_inline on
M737VEC *fn_1_1FF78(M737VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_20004(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1812C(d);
        }
        if (del > 0) {
            fn_1_1812C(v);
        }
    }
    return v;
}


/* fn_1_20004: from m784DLL fn_1_19E7C (same, 95.0%) */
#pragma dont_inline off
void fn_1_20004(M737VEC *vp)
{
#define v ((M737VEC *)vp)
    M737QENT *it;
    M737QENT *begin;
    M737QENT *pe;
    M737QENT **pd;

    pd = (M737QENT **)&v->data;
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


/* fn_1_20060: from m783DLL fn_1_1D094 (ops, 92.2%) */
#pragma dont_inline off
void fn_1_20060(M737PQ *q, M737QENT *first, M737QENT *volatile last, u8 *a)
{
    M737PQ *volatile qb;
    volatile s32 m0;
    volatile s32 m1;
    volatile s32 m2;
    M737PQ *volatile qa;
    M737QENT *volatile dv;
    M737QENT *volatile dst;
    M737QENT *volatile r1;
    M737QENT *volatile r2;
    u8 al;
    u8 al2;
    M737QENT *d2;
    M737QENT *p;
    u32 n;
    M737QENT *cur;
    M737QENT **pd;
    M737QENT *buf;
    M737PQ *qc;
    M737QENT **pd2;
    M737QENT *b2;
    s32 n0;
    s32 n1;
    s32 n2;
    M737PQ *qq;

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
        fprintf(&__files[2], "vector length error\n");
        fn_800F6464();
    }
    if (n != 0) {
        pd = &q->data;
        qa = q;
        qb = qa;
        buf = fn_1_1802C(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_A31);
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


/* Placement-construct one entry at p from *s (iterator temporaries on the stack). */
#define QCONS4(a1, a2, a3, a4, d, p, s) \
    a1 = (p);                           \
    a2 = a1;                            \
    if (a2 != 0) {                      \
        d = a2;                         \
        d->msg = (s)->msg;              \
        d->time = (s)->time;            \
        a3 = d;                         \
        a4 = a3;                        \
        a2 = a4;                        \
    }

/* fn_1_201E0: from m783DLL fn_1_1D214 (ops, 90.0%) */
#pragma dont_inline off
void fn_1_201E0(M737VEC *v, M737QENT *volatile pos, u32 n, M737QENT *val)
{
    M737VEC tmp;
    volatile u32 maxn;
    volatile s32 after;
    M737QENT *volatile p3;
    volatile u32 newCount;
    M737QENT *volatile oldEnd;
    volatile u32 k;
    M737VEC *volatile vv4;
    M737VEC *volatile tpx;
    M737QENT *volatile nb2;
    M737QENT *volatile nbuf;
    M737QENT *volatile dB1;
    M737QENT *volatile dB2;
    M737QENT *volatile qb;
    M737QENT *volatile pb;
    M737QENT *volatile dR1;
    M737QENT *volatile dR2;
    M737QENT *volatile dR3;
    M737QENT *volatile e;
    M737QENT *volatile b0;
    M737QENT *volatile dd;
    volatile s32 sw2;
    volatile s32 sw3;
    M737QENT *volatile itt;
    volatile s32 sw1;
    M737VEC *volatile vv;
    volatile u32 m0;
    volatile u32 m1;
    volatile u32 m2;
    M737VEC *volatile v2;
    volatile u32 cap0;
    void **volatile pd;
    M737QENT *volatile t;
    M737QENT *volatile a1;
    M737QENT *volatile a2;
    M737QENT *volatile a3;
    M737QENT *volatile a4;
    M737QENT *volatile b1;
    M737QENT *volatile b2;
    M737QENT *volatile b3;
    M737QENT *volatile b4;
    M737QENT *volatile c1;
    M737QENT *volatile c2;
    M737QENT *volatile c3;
    M737QENT *volatile c4;
    M737VEC *volatile v3;
    M737VEC *volatile vv4a;
    M737VEC *volatile v5;
    M737VEC *volatile v6;
    volatile u32 cp1;
    M737VEC *volatile tp;
    void **volatile pd2;
    M737QENT *volatile old0;
    void **volatile pd3;
    M737QENT *volatile t3;
    M737QENT *volatile r1;
    M737QENT *volatile r2;
    M737QENT *volatile r3;
    M737QENT *volatile r4;
    M737QENT *volatile s1;
    M737QENT *volatile s2;
    M737QENT *volatile s3;
    M737QENT *volatile s4;
    M737QENT *volatile u1;
    M737QENT *volatile u2;
    M737QENT *volatile u3;
    M737QENT *volatile u4;
    M737QENT *end;
    M737QENT *p;
    M737QENT *q;
    M737QENT *q2;
    M737QENT *val2;
    M737QENT *d1;
    M737QENT *pn;
    M737QENT *dst24;
    M737QENT *src23;
    M737QENT *tailp;
    M737QENT *q3;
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
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    v2 = v;
    cap0 = v2->unk0;
    if (v->count + n <= cap0) {
        pd = &v->data;
        t = (M737QENT *)*pd + v->count;
        end = t;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                QCONS4(a1, a2, a3, a4, d1, p, val)
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                QCONS4(b1, b2, b3, b4, dB1, p, q)
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            p3 = end;
            while (q2 < end) {
                QCONS4(c1, c2, c3, c4, dB2, p3, q2)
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
        nbuf = fn_1_1802C(cap << 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_A31);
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
        t3 = (M737QENT *)*pd3 + v->count;
        oldEnd = t3;
        while (q3 < pos) {
            QCONS4(r1, r2, r3, r4, dR1, pn, q3)
            q3++;
            pn++;
            tmp.count++;
        }
        while (n != 0) {
            QCONS4(s1, s2, s3, s4, dR2, pn, val)
            pn++;
            n--;
            tmp.count++;
        }
        while (q3 < oldEnd) {
            QCONS4(u1, u2, u3, u4, dR3, pn, q3)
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
        b0 = (M737QENT *)tmp.data;
        e = b0 + tmp.count;
        while (e > b0) {
            itt = e = e - 1;
            itt; // MATCH HACK
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            dd = (M737QENT *)tmp.data;
            fn_1_1812C(dd);
        }
    }
}


/* fn_1_208E4: from m784DLL fn_1_1A75C (same, 95.0%) */
#pragma dont_inline on
void fn_1_208E4(M737VEC *qv)
{
#define Q ((M737PQ *)qv)
    M737QENT *e;
    M737QENT **pd;
    M737QENT **pd2;
    M737QENT **pd3;
    u8 *pc;
    M737QENT *last;
    M737QENT *first;
    u8 c;

    c = Q->cmp;
    pc = &c;
    pd = &Q->data;
    last = *pd + Q->count;
    pd2 = &Q->data;
    first = *pd2;
    fn_1_20C08(first, last, pc);
    pd3 = &Q->data;
    e = *pd3 + --Q->count;
    e = e; /* MATCH HACK */
#undef Q
}


/* fn_1_20968: from m782DLL fn_1_17E40 (same, 99.5%) */
#pragma dont_inline on
void fn_1_20968(M737VEC *q, M737QENT *ent)
{
    u8 c;
    M737QENT *end;
    u8 *pc;
    M737QENT *end2;
    M737QENT *first;
    M737QENT **pd1;
    M737QENT **pd2;
    M737QENT **pd3;

    pd1 = (M737QENT **)&q->data;
    end = *pd1 + q->count;
    fn_1_201E0((M737VEC *)q, (M737QENT *)end, 1, (M737QENT *)ent);
    c = ((M737PQ *)q)->cmp;
    pc = &c;
    pd2 = (M737QENT **)&q->data;
    end2 = *pd2 + q->count;
    pd3 = (M737QENT **)&q->data;
    first = *pd3;
    fn_1_20AE0(first, end2, pc);
}


/* fn_1_209FC: from m783DLL fn_1_1DA30 (same, 94.5%) */
#pragma dont_inline on
void *fn_1_209FC(M737PQ *v, u8 *volatile cmp, M737PQ *src)
{
    M737QENT **pd1;
    M737QENT **pd2;
    M737QENT **pd3;
    M737QENT **pd4;
    M737PQ *self = v;
    M737PQ *self2 = self;
    M737PQ *srcv = src;
    M737PQ *volatile src2 = srcv;
    u8 *pc1;
    M737QENT *last;
    M737QENT *first;
    u8 *pc2;
    M737QENT *mlast;
    M737QENT *mfirst;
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
    fn_1_20060(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_20D2C(mfirst, mlast, pc2);
    return v;
}


/* fn_1_20AE0: from m784DLL fn_1_1A958 (same, 98.5%) */
#pragma dont_inline off
void fn_1_20AE0(M737QENT *first, M737QENT *last, u8 *cmp)
{
    s32 parent;
    s32 n = last - first;
    M737QENT *pp;
    M737QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M737QENT tmp;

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


/* fn_1_20C08: from m782DLL fn_1_180E0 (same, 100.0%) */
#pragma dont_inline off
void fn_1_20C08(M737QENT *first, M737QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M737QENT t2;
    M737QENT t1;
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
            fn_1_20EB4(first, n, 0, &t2, pc);
        }
    }
}


/* Sift-down call with the comparator copy. */
static inline void M737HeapAdjust(M737QENT *first, s32 len, s32 hole, M737QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_20EB4(first, len, hole, val, pc);
}

/* fn_1_20D2C: from m784DLL fn_1_1ABA4 (same, 93.8%) */
#pragma dont_inline off
void fn_1_20D2C(M737QENT *first, M737QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M737QENT *pp;
    M737QENT *cr;
    M737QENT *cl;
    s32 ci;
    s32 child;
    M737QENT *cp;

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
                M737QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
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


/* fn_1_20EB4: from m782DLL fn_1_1838C (same, 99.2%) */
#pragma dont_inline off
void fn_1_20EB4(M737QENT *first, s32 len, s32 hole, M737QENT *val, u8 *cmp)
{
    M737QENT *cur = first + hole;
    s32 child = (hole + 1) * 2;

    while (child <= len) {
        M737QENT *c = first + child;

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


/* fn_1_20FA0: from m784DLL fn_1_1AE18 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_20FA0(s32 size, void *p)
{
    return p;
}


/* fn_1_20FA8: from m784DLL fn_1_1AE20 (same, 100.0%) */
#pragma dont_inline on
void fn_1_20FA8(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}


/* fn_1_20FE4: from m782DLL fn_1_184BC (ops, 99.5%) */
#pragma dont_inline on
M737BCAST *fn_1_20FE4(M737BCAST *b, s32 arg)
{
    BCMAP *m;
    BCMAP *self;
    BCMAP *t;
    BCMAP *res;
    BCMAP *base;
    u8 cmp[2];

    fn_1_1C780(b);
    b->vtbl = lbl_1_data_A88;
    m = fn_1_1802C(0x10);
    if (m != 0) {
        self = m;
        base = self;
        fn_1_21B04((SPRCACHE *)base, (u8 *)&cmp[0], (u8 *)&cmp[1]);
        res = self;
        m = res;
    }
    t = m;
    b->tree = t;
    fn_1_1C888(b, arg);
    return b;
}


/* fn_1_21078: from m732DLL fn_1_1D184 (ops, 99.3%) */
#pragma dont_inline on
#pragma cplusplus on
void *fn_1_21078(M737BCAST *self, s16 del)
{
    if (self != 0) {
        SPRCACHE *m;

        self->vtbl = lbl_1_data_A88;
        {
            SPRNODE *b0;
            SPRNODE **pend;
            SPRCACHE *t = (SPRCACHE *)self->tree;
            SPRCACHE *tt = t;
            SPRNODE *volatile it;
            SPRNODE *volatile end;
            SPRNODE *volatile btmp;
            SPRNODE *volatile etmp;
            SPRNODE **pbeg;
            SPRNODE **pend0;
            void *obj;

            pbeg = &tt->begin;
            b0 = *pbeg;
            btmp = b0;
            it = btmp;
            pend0 = (SPRNODE **)&tt->root;
            pend = pend0;
            etmp = (SPRNODE *)pend;
            end = etmp;
            while (it != end) {
                SPRPAIR *pr = &it->pair;

                obj = pr->val;
                if (obj != 0) {
                    obj = ((M737V0 *)obj)->Dtor(1);
                }
                fn_1_1D0F8((void *)&it);
            }
        }
        if ((void *)&self->tree != 0) {
            m = (SPRCACHE *)self->tree;
            if (m != 0) {
                if (m != 0) {
                    if (m != 0) {
                        SPRNODE **pr0 = &m->root;
                        SPRNODE **pr = pr0;
                        SPRNODE **pr2;
                        SPRNODE **pr20;

                        if (*pr != 0) {
                            pr20 = &m->root;
                            pr2 = pr20;
                            fn_1_215C4(m, *pr2);
                        }
                    }
                }
                fn_1_1812C(m);
            }
        }
        fn_1_1C79C(self, 0);
        if (del > 0) {
            fn_1_1812C(self);
        }
    }
    return self;
}
#pragma cplusplus reset


/* fn_1_211B8: from m782DLL fn_1_18690 (same, 99.1%) */
#pragma dont_inline on
void fn_1_211B8(M737BCAST *b, M737FUNCTOR *f, s32 key)
{
    BCPAIR pair;
    BCNODE *out[1];
    BCMAP *mp;
    BCMAP *m;

    pair.key = key;
    pair.f = f;
    m = b->tree;
    mp = m;
    fn_1_21A30(out, mp, &pair);
}


/* fn_1_21220: from m782DLL fn_1_186F8 (same, 90.0%) */
#pragma dont_inline on
#pragma cplusplus on
void fn_1_21220(M737BCAST *b, s32 *ev)
{
    BCMAP *m = (BCMAP *)b->tree;
    BCMAP *mp = m;
    BCNODE *volatile it;
    BCNODE *volatile end;
    BCNODE *lo;
    BCNODE *hi;

    fn_1_21494(&lo, mp, ev + 1);
    it = lo;
    fn_1_2152C(&hi, mp, ev + 1);
    end = hi;
    while (it != end) {
        BCPAIR *pr = &it->pair;

        ((M737VFunctor *)pr->f)->Call(ev);
        fn_1_1D0F8((BCNODE **)&it);
    }
}
#pragma cplusplus reset


/* fn_1_212C8: from m782DLL fn_1_187A0 (same, 99.9%) */
#pragma dont_inline off
void *fn_1_212C8(void **pp, s16 del)
{
    if (pp != 0) {
        SPRCACHE *m = *pp;

        if (m != 0) {
            if (m != 0) {
                if (m != 0) {
                    SPRNODE **p = SprRoot(m);

                    if (*p != 0) {
                        SPRNODE **q = SprRoot(m);

                        fn_1_215C4(m, *q);
                    }
                }
            }
            fn_1_1812C(m);
        }
        if (del > 0) {
            fn_1_1812C(pp);
        }
    }
    return pp;
}


/* fn_1_21368: from m784DLL fn_1_FAD0 (same, 100.0%) */
#pragma dont_inline off
SPRCACHE *fn_1_21368(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_215C4(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1812C(m);
        }
    }
    return m;
}


/* fn_1_213EC: from m784DLL fn_1_19BFC (same, 100.0%) */
#pragma dont_inline on
void fn_1_213EC(void *alloc, void *p, s32 n)
{
    fn_1_1812C(p);
}


/* fn_1_21414: from m784DLL fn_1_19C24 (same, 100.0%) */
#pragma dont_inline on
void fn_1_21414(void *alloc, void *p)
{
}


/* fn_1_21418: from m784DLL fn_1_100E0 (same, 100.0%) */
#pragma dont_inline off
SPRCACHE *fn_1_21418(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_215C4(m, *q);
        }
        if (del > 0) {
            fn_1_1812C(m);
        }
    }
    return m;
}


/* fn_1_21494: from m782DLL fn_1_1896C (same, 92.0%) */
#pragma dont_inline off
void fn_1_21494(BCNODE **out, BCMAP *m, s32 *key)
{
    BCNODE *cur;
    BCNODE *best;
    BCNODE **cr;
    BCNODE **o2;
    BCNODE **cr0;
    BCNODE **b0;
    u8 *cp;
    BCNODE **o1;
    u8 *volatile c;

    cr0 = &m->root;
    cr = cr0;
    cur = *cr;
    b0 = &m->root;
    best = (BCNODE *)b0;
    while (cur != 0) {
        cp = &m->cmp;
        c = cp;
        if ((u8)(cur->pair.key < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    *out = best;
    o1 = out;
    o2 = o1;
    (void)o2; /* MATCH HACK */
}


/* fn_1_2152C: from m782DLL fn_1_18A04 (same, 92.0%) */
#pragma dont_inline off
void fn_1_2152C(BCNODE **out, BCMAP *m, s32 *key)
{
    BCNODE *cur;
    BCNODE *best;
    BCNODE **cr;
    BCNODE **o2;
    BCNODE **cr0;
    BCNODE **b0;
    u8 *cp;
    BCNODE **o1;
    u8 *volatile c;

    cr0 = &m->root;
    cr = cr0;
    cur = *cr;
    b0 = &m->root;
    best = (BCNODE *)b0;
    while (cur != 0) {
        cp = &m->cmp;
        c = cp;
        if ((u8)(*key < cur->pair.key) != 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    *out = best;
    o1 = out;
    o2 = o1;
    (void)o2; /* MATCH HACK */
}


/* fn_1_215C4: from m784DLL fn_1_10390 (same, 95.1%) */
#pragma dont_inline on
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_21CB0(m); \
    fn_1_21CAC(&m->root); \
    fn_1_1812C(a);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_21A2C(m); \
    fn_1_21A24(m); \
    fn_1_1812C(b);
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_215C4(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_215C4(m, (c)->right); \
    } \
    fn_1_21A2C(m); \
    fn_1_21414(m, &(c)->pair); \
    fn_1_213EC(fn_1_21A24(m), (c), 1);
void fn_1_215C4(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_215C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_215C4(m, (c)->right);      }      fn_1_21414(fn_1_21A2C(m), &(c)->pair);      fn_1_213EC(fn_1_21A24((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_215C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_215C4(m, (c)->right);      }      fn_1_21414(fn_1_21A2C(m), &(c)->pair);      fn_1_213EC(fn_1_21A24((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21A2C(m);      fn_1_21A24((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_215C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_215C4(m, (c)->right);      }      fn_1_21414(fn_1_21A2C(m), &(c)->pair);      fn_1_213EC(fn_1_21A24((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_215C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_215C4(m, (c)->right);      }      fn_1_21414(fn_1_21A2C(m), &(c)->pair);      fn_1_213EC(fn_1_21A24((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21A2C(m);      fn_1_21A24((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      fn_1_21CB0(m);      fn_1_21CAC(&m->root);      fn_1_1812C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_215C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_215C4(m, (c)->right);      }      fn_1_21414(fn_1_21A2C(m), &(c)->pair);      fn_1_213EC(fn_1_21A24((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_215C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_215C4(m, (c)->right);      }      fn_1_21414(fn_1_21A2C(m), &(c)->pair);      fn_1_213EC(fn_1_21A24((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21A2C(m);      fn_1_21A24((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_215C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_215C4(m, (c)->right);      }      fn_1_21414(fn_1_21A2C(m), &(c)->pair);      fn_1_213EC(fn_1_21A24((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_215C4(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_215C4(m, (c)->right);      }      fn_1_21414(fn_1_21A2C(m), &(c)->pair);      fn_1_213EC(fn_1_21A24((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_21A2C(m);      fn_1_21A24((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      fn_1_21CB0(m);      fn_1_21CAC(&m->root);      fn_1_1812C(a);
    }
    (void)n;
    fn_1_1812C(n);
}
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3


/* fn_1_21A24: from m784DLL fn_1_17798 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_21A24(void *p)
{
    return (u8 *)p + 4;
}


/* fn_1_21A2C: from m784DLL fn_1_177A0 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_21A2C(void *p)
{
    return p;
}


/* fn_1_21A30: from m782DLL fn_1_18F08 (same, 93.5%) */
#pragma dont_inline off
void fn_1_21A30(BCNODE **out, BCMAP *m, BCPAIR *pair)
{
    BCNODE *parent;
    BCNODE *cur;
    u8 left;
    u8 upd;
    BCNODE **cr;
    BCNODE **po2;
    BCNODE *nn;
    BCNODE **p0;
    BCNODE **cr0;
    u8 *cp;
    BCNODE **po;
    u8 *volatile c;

    p0 = &m->root;
    parent = (BCNODE *)p0;
    cr0 = &m->root;
    cr = cr0;
    cur = *cr;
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
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    nn = (BCNODE *)fn_1_21B44((REGMAP *)m, (REGNODE *)parent, left, upd, (REGPAIR *)pair);
    *out = nn;
    po = out;
    po2 = po;
    (void)po2; /* MATCH HACK */
    (void)po2; /* MATCH HACK */
}


/* fn_1_21B04: from m784DLL fn_1_107FC (same, 100.0%) */
#pragma dont_inline on
void fn_1_21B04(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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


/* fn_1_21B44: from m708DLL fn_1_18118 (ops, 99.0%) */
#pragma dont_inline on
REGNODE *fn_1_21B44(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, REGPAIR *pair)
{
    REGNODE *n;
    REGNODE *n2;
    REGNODE *n3;
    REGMAP *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], "tree::insert length error\n");
        fn_800F6464();
    }
    {
        REGNODE **ra = &m->root;
        REGNODE **volatile rv = ra;
    }
    n = fn_1_1802C(0x14);
    if (n == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        REGPAIR *volatile dst = &n3->pair;
        REGPAIR *d = dst;

        if (d != 0) {
            REGPAIR *d2 = d;
            REGPAIR *volatile r1;
            REGPAIR *volatile r2;

            d2->key = pair->key;
            d2->val = pair->val;
            r1 = d2;
            r2 = r1;
            d = r2;
        }
        (void)d; // MATCH HACK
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
        REGNODE **volatile rp = &m->root;
        REGNODE **r = rp;

        fn_1_176AC((SPRNODE *)n3, (SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}


/* fn_1_21CAC: from m784DLL fn_1_19BE8 (same, 100.0%) */
#pragma dont_inline on
void fn_1_21CAC(void *p)
{
}


/* fn_1_21CB0: from m784DLL fn_1_19BEC (same, 100.0%) */
#pragma dont_inline on
void fn_1_21CB0(void *p)
{
}


/* fn_1_21CB4: from m782DLL fn_1_1918C (ops, 100.0%) */
#pragma dont_inline on
void *fn_1_21CB4(void *p, s32 key)
{
#define o ((M737OBJ *)p)
    LNODE *self;
    M737REG *reg;
    M737REG *reg2;

    self = (LNODE *)o;
    fn_1_24354(self);
    o->vtbl = lbl_1_data_AD0;
    o->type = key;
    reg = lbl_1_bss_4;
    reg2 = reg;
    fn_1_22138(reg2, o);
    return p;
#undef o
}


/* fn_1_21D38: from m784DLL fn_1_1AEE0 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_21D38(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_24360((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1812C(obj);
        }
    }
    return obj;
}


/* fn_1_21D90: from m782DLL fn_1_19268 (ops, 100.0%) */
#pragma dont_inline on
void *fn_1_21D90(void *p, s16 del)
{
#define o ((M737OBJ *)p)
    if (o != 0) {
        o->vtbl = lbl_1_data_AD0;
        if (o != 0) {
            fn_1_24360((LNODE *)o, 0);
        }
        if (del > 0) {
            fn_1_1812C(o);
        }
    }
    return p;
#undef o
}


/* fn_1_21DFC: from m782DLL fn_1_192D4 (ops, 100.0%) */
#pragma dont_inline on
void *fn_1_21DFC(void *p)
{
#define reg ((M737REG *)p)
    u8 c1[2];
    u8 c2[2];
    u8 c3[2];
    M737REG *self;
    REGMAP *m2;
    REGMAP *m3;

    lbl_1_bss_4 = reg;
    self = reg;
    fn_1_235F0((SPRCACHE *)&self->types, (u8 *)&c1[0], (u8 *)&c1[1]);
    m2 = &reg->pre;
    fn_1_23BF0((SPRCACHE *)m2, (u8 *)&c2[0], (u8 *)&c2[1]);
    m3 = &reg->post;
    fn_1_23BF0((SPRCACHE *)m3, (u8 *)&c3[0], (u8 *)&c3[1]);
    return p;
#undef reg
}


/* fn_1_21E88: from m784DLL fn_1_FAD0 (same, 100.0%) */
#pragma dont_inline off
SPRCACHE *fn_1_21E88(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_23630(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1812C(m);
        }
    }
    return m;
}


/* fn_1_21F0C: from m782DLL fn_1_193E4 (ops, 95.0%) */
/* LnEmpty for fn_1_21F0C. */
#pragma dont_inline off
static u8 M737_RegListEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    (void)r; /* MATCH HACK */
    return r;
}

/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
#pragma cplusplus on
void *fn_1_21F0C(void *obj, s16 volatile del)
{
#define self ((M737REG *)obj)
    REGNODE *it;
    REGNODE *volatile end;
    REGNODE *volatile b0;
    REGNODE *volatile e2;
    REGNODE *volatile e1;
    REGNODE *volatile e0;
    M737OBJ *volatile t1;
    M737OBJ *volatile t2;
    REGNODE **volatile p1;
    REGNODE **volatile q1;
    REGNODE **volatile p2;
    REGNODE **volatile q2;
    REGNODE **volatile p3;
    REGNODE **volatile q3;
    LNODE *head;
    LNODE *h2;
    M737OBJ *o;
    REGNODE **pbeg;
    REGPAIR *pp;
    REGPAIR *pp2;
    REGNODE **p1r;
    REGNODE **q1r;
    REGNODE **p2r;
    REGNODE **q2r;
    REGNODE **p3r;
    REGNODE **q3r;
    REGNODE *bv;

    if (self != 0) {
        pbeg = &self->types.begin;
        bv = *pbeg;
        b0 = bv;
        it = b0;
        e0 = (REGNODE *)&self->types.root;
        e1 = e0;
        e2 = e1;
        end = e2;
        while (it != end) {
            pp = &it->pair;
            head = (LNODE *)pp->val;
            while (!M737_RegListEmpty(head)) {
                t1 = (M737OBJ *)head->prev;
                t2 = t1;
                o = t2;
                if (o != 0) {
                    o = (M737OBJ *)((M737V8 *)o)->Dtor(1);
                }
            }
            pp2 = &it->pair;
            (void)pbeg; /* MATCH HACK */
            (void)pp; /* MATCH HACK */
            h2 = (LNODE *)pp2->val;
            if (h2 != 0) {
                fn_1_24360((LNODE *)h2, 0);
                fn_1_1812C(h2);
            }
            fn_1_1D0F8(&it);
        }
        if (&self->post != 0) {
            if (&self->post != 0) {
                p1 = &self->post.root;
                p1r = p1;
                if (*p1r != 0) {
                    q1 = &self->post.root;
                    q1r = q1;
                    fn_1_23630((SPRCACHE *)&self->post, (SPRNODE *)*q1r);
                }
            }
        }
        if (&self->pre != 0) {
            if (&self->pre != 0) {
                p2 = &self->pre.root;
                p2r = p2;
                if (*p2r != 0) {
                    q2 = &self->pre.root;
                    q2r = q2;
                    fn_1_23630((SPRCACHE *)&self->pre, (SPRNODE *)*q2r);
                }
            }
        }
        if (self != 0) {
            if (self != 0) {
                p3 = &self->types.root;
                p3r = p3;
                if (*p3r != 0) {
                    q3 = &self->types.root;
                    q3r = q3;
                    fn_1_23030((SPRCACHE *)&self->types, (SPRNODE *)*q3r);
                }
            }
        }
        if (self != 0) {
            lbl_1_bss_4 = 0;
        }
        if (del > 0) {
            fn_1_1812C(self);
        }
    }
    return self;
#undef self
}
#pragma cplusplus reset


/* fn_1_22138: from m782DLL fn_1_19610 (same, 98.1%) */
#pragma dont_inline on
void fn_1_22138(M737REG *reg, M737OBJ *obj)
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
    fn_1_22BAC((SPRNODE **)&found.n, (SPRCACHE *)&reg->types, (s32 *)&key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = fn_1_1802C(8);
        if (head != 0) {
            h2 = head;
            fn_1_24354(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_2349C(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; /* MATCH HACK */
    fn_1_24418((LNODE *)obj, lst);
}


/* fn_1_22220: from m783DLL fn_1_1E584 (same, 90.7%) */
#pragma dont_inline on
#pragma cplusplus on
void fn_1_22220(void *obj)
{
    ((M737V8 *)obj)->Update();
}
#pragma cplusplus reset


/* fn_1_22254: from m782DLL fn_1_1972C (ops, 79.7%) */
#pragma dont_inline on
#pragma cplusplus on
void fn_1_22254(M737REG *reg, M737EVMSG *msg)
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

    key = msg->key;
    if (fn_1_2280C(key) != 0) {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_22F24((SPRNODE **)&tmp, (SPRCACHE *)&reg->pre, (s32 *)&key);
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
            pv = (void **)&fn_1_22CB8(&reg->pre, &key)->val;
            ((void (*)(void))*pv)();
        }
        fn_1_24098((LNODE *)msg->b, fn_1_22220);
        f0 = (REGNODE *)&reg->post.root;
        f1 = f0;
        end2 = f1;
        pf = &end2;
        fn_1_22F24((SPRNODE **)&tmp2, (SPRCACHE *)&reg->post, (s32 *)&key);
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
            pw = (void **)&fn_1_22CB8(&reg->post, &key)->val;
            ((void (*)(void))*pw)();
        }
    }
}
#pragma cplusplus reset


/* fn_1_223C0: from m782DLL fn_1_19898 (ops, 76.3%) */
#pragma dont_inline on
#pragma cplusplus on
struct M737Cls;
typedef void (M737Cls::*M737PMFARG)(void *);

void fn_1_223C0(void)
{
    M737BOUND b3;
    M737BOUND b2;
    M737BOUND b;
    M737DELEGATE m3;
    M737DELEGATE m1;
    M737DELEGATE m2;
    REGNODE *volatile it;
    REGNODE *volatile it0;
    REGNODE *volatile end;
    REGNODE *volatile end0;
    M737REG *volatile t1;
    M737REG *volatile t2;
    M737DELEGATE *volatile pm3;
    M737BOUND *volatile pb0;
    M737BOUND *volatile pb1;
    REGNODE *volatile e0;
    REGNODE *volatile *volatile pe1;
    REGNODE *volatile *volatile pi1;
    REGPAIR *volatile pp0;
    M737REG *reg;
    M737BOUND *pb;
    M737BOUND *pb2;
    REGNODE *volatile *pe;
    REGNODE *volatile *pe2;
    REGNODE **pbeg;
    REGNODE *volatile *pi;
    REGNODE *volatile *pi2;
    M737REG *ra;
    M737REG *rb;
    REGPAIR *pp;
    M737REG *rc;
    void *o;
    REGNODE *e1;
    REGNODE *b0;

    t1 = lbl_1_bss_4;
    t2 = t1;
    reg = t2;
    m1 = *(M737DELEGATE *)&lbl_1_data_AE0;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rc = reg;
    *(M737DELEGATE *)&b.mfn = m3;
    pb0 = &b;
    pb = pb0;
    b.obj = rc;
    pb1 = &b;
    pb2 = &b;
    b2 = *pb2;
    ra = reg;
    e0 = (REGNODE *)&ra->types.root;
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
        o = b2.obj;
        (((M737Cls *)o)->*(*(M737PMFARG *)&b2.mfn))(pp);
        fn_1_1D0F8((REGNODE **)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset


/* fn_1_22570: from m782DLL fn_1_19A48 (ops, 85.5%) */
#pragma dont_inline on
void fn_1_22570(s32 key, void (*fn)(void))
{
    REGINS res;
    REGPAIR p2;
    REGPAIR p1;
    REGNODE *volatile end;
    REGNODE *volatile it;
    REGNODE *tmp;
    M737REG *reg;
    REGNODE *volatile *pe;
    REGNODE *volatile *pi;
    void **pv;
    s32 k;
    void (*f)(void);
    REGNODE *e1;
    M737REG *r1;
    M737REG *r2;
    REGNODE *e0;
    REGNODE *volatile *pi2;
    s32 eq;
    s32 eq2;
    u8 ne;

    r1 = lbl_1_bss_4;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_22DE0(&reg->pre, &key);
    } else {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_22F24((SPRNODE **)&tmp, (SPRCACHE *)&reg->pre, (s32 *)&key);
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
            fn_1_23A9C(&res, &reg->pre, &p2);
        } else {
            pv = (void **)&fn_1_22CB8(&reg->pre, &key)->val;
            *pv = fn;
        }
    }
}


/* fn_1_22678: from m782DLL fn_1_19A48 (ops, 85.5%) */
#pragma dont_inline on
void fn_1_22678(s32 key, void (*fn)(void))
{
    REGINS res;
    REGPAIR p2;
    REGPAIR p1;
    REGNODE *volatile end;
    REGNODE *volatile it;
    REGNODE *tmp;
    M737REG *reg;
    REGNODE *volatile *pe;
    REGNODE *volatile *pi;
    void **pv;
    s32 k;
    void (*f)(void);
    REGNODE *e1;
    M737REG *r1;
    M737REG *r2;
    REGNODE *e0;
    REGNODE *volatile *pi2;
    s32 eq;
    s32 eq2;
    u8 ne;

    r1 = lbl_1_bss_4;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_22DE0(&reg->post, &key);
    } else {
        e0 = (REGNODE *)&reg->post.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_22F24((SPRNODE **)&tmp, (SPRCACHE *)&reg->post, (s32 *)&key);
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
            fn_1_23A9C(&res, &reg->post, &p2);
        } else {
            pv = (void **)&fn_1_22CB8(&reg->post, &key)->val;
            *pv = fn;
        }
    }
}


/* fn_1_22780: from m784DLL fn_1_1B928 (ops, 98.7%) */
#pragma dont_inline on
LNODE *fn_1_22780(s32 key)
{
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;
    M737REG *reg;
    REGPAIR *pp;
    REGNODE *e2;
    M737REG *tmp = lbl_1_bss_4;
    M737REG *tmp2 = tmp;
    REGNODE *e1;

    reg = tmp2;
    fn_1_22BAC((SPRNODE **)&found, (SPRCACHE *)&reg->types, (s32 *)&key);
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


/* fn_1_2280C: from m782DLL fn_1_19CE4 (ops, 88.9%) */
#pragma dont_inline on
s32 fn_1_2280C(s32 key)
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
    M737REG *tmp3;
    LNODE *q;
    REGPAIR *pp;
    M737REG *reg;
    M737REG *r23;
    REGNODE *e2;
    M737REG *tmp;
    M737REG *tmp2;
    REGNODE *e1;
    LNODE *p1;
    LNODE *p2;

    keyc = key;
    tmp = lbl_1_bss_4;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_22BAC((SPRNODE **)&found, (SPRCACHE *)&reg->types, (s32 *)&keyc);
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


/* fn_1_22900: from m782DLL fn_1_19DD8 (ops, 89.8%) */
#pragma dont_inline on
void fn_1_22900(s32 key, M737VEC *out)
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
    M737REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M737REG *reg;
    M737REG *r23;
    REGNODE *e2;
    M737REG *tmp;
    M737REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_4;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_22BAC((SPRNODE **)&found, (SPRCACHE *)&reg->types, &keyc);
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
            pd = (s32 **)&out->data;
            pos = *pd + out->count;
            fn_1_54BC((M737INTVEC *)out, pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}


/* fn_1_22A30: from m784DLL fn_1_100E0 (same, 100.0%) */
#pragma dont_inline off
SPRCACHE *fn_1_22A30(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_23630(m, *q);
        }
        if (del > 0) {
            fn_1_1812C(m);
        }
    }
    return m;
}


/* fn_1_22AAC: from m784DLL fn_1_FAD0 (same, 100.0%) */
#pragma dont_inline off
SPRCACHE *fn_1_22AAC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_23030(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1812C(m);
        }
    }
    return m;
}


/* fn_1_22B30: from m784DLL fn_1_100E0 (same, 100.0%) */
#pragma dont_inline off
SPRCACHE *fn_1_22B30(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_23030(m, *q);
        }
        if (del > 0) {
            fn_1_1812C(m);
        }
    }
    return m;
}


/* fn_1_22BAC: from m781DLL fn_1_104D4 (same, 85.2%) */
#pragma dont_inline off
void fn_1_22BAC(SPRNODE **volatile out, SPRCACHE *m, s32 *key)
{
    u8 *volatile c;
    u8 *volatile c2;
    u8 *volatile c1;
    SPRNODE *volatile e;
    SPRNODE **volatile ot;
    SPRNODE **volatile otb;
    SPRNODE *cur;
    SPRNODE *best;
    SPRNODE **ob;
    SPRNODE **o;
    SPRNODE **rp;
    SPRNODE **o2;
    SPRNODE **volatile *po;
    SPRNODE **o2b;
    SPRNODE *e2;
    SPRNODE **ra;
    SPRNODE **ba;
    u8 *cp;
    SPRNODE **ea;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (SPRNODE *)ba;
    while (cur != 0) {
        cp = &m->cmp;
        c = cp;
        if ((u8)(cur->pair.key < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (SPRNODE *)ea || (c1 = &m->cmp, c2 = c1, (u8)(*key < best->pair.key) != 0)) {
        e = (SPRNODE *)&m->root;
        e2 = e;
        o = out;
        *o = e2;
        ot = o;
        o2 = ot;
        (void)o2; /* MATCH HACK */
        (void)o2;
        po = (SPRNODE ***)&out;
        /* MATCH HACK */
        (void)po;
        (void)po;
        asm { opword 0x80790000 }
    } else {
        ob = out;
        *ob = best;
        otb = ob;
        o2b = otb;
        (void)o2b; /* MATCH HACK */
    }
}


/* fn_1_22CB8: from m782DLL fn_1_1A190 (same, 88.9%) */
#pragma dont_inline off
REGPAIR *fn_1_22CB8(REGMAP *m, s32 *key)
{
    REGNODE *pred = NULL;
    REGNODE **ra = &m->root;
    REGNODE *parent = (REGNODE *)ra;
    u8 left;
    u8 upd;
    REGNODE **cr = &m->root;
    REGNODE **cr2 = cr;
    REGNODE *cur = *cr2;
    void *volatile nv; /* MATCH HACK */
    u8 *cp;
    u8 *volatile c; /* MATCH HACK */
    u8 *cp2;
    u8 *volatile c2; /* MATCH HACK */
    REGPAIR pair;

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
        return &fn_1_23D98(m, parent, left, upd, RegPairInit(&pair, key, (void **)&nv))->pair;
    }
    return &pred->pair;
}


/* fn_1_22DE0: from m782DLL fn_1_1A2B8 (same, 76.3%) */
#pragma dont_inline off
u8 fn_1_22DE0(REGMAP *m, s32 *key)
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
    u8 *volatile c; /* MATCH HACK */
    u8 *volatile c2; /* MATCH HACK */
    REGNODE *volatile e; /* MATCH HACK */
    REGNODE *volatile e3; /* MATCH HACK */
    REGITER *volatile pit; /* MATCH HACK */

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
    fn_1_23F00(m, &pit->n);
    return 1;
}


/* fn_1_22F24: from m781DLL fn_1_104D4 (same, 85.2%) */
#pragma dont_inline off
void fn_1_22F24(SPRNODE **volatile out, SPRCACHE *m, s32 *key)
{
    u8 *volatile c;
    u8 *volatile c2;
    u8 *volatile c1;
    SPRNODE *volatile e;
    SPRNODE **volatile ot;
    SPRNODE **volatile otb;
    SPRNODE *cur;
    SPRNODE *best;
    SPRNODE **ob;
    SPRNODE **o;
    SPRNODE **rp;
    SPRNODE **o2;
    SPRNODE **volatile *po;
    SPRNODE **o2b;
    SPRNODE *e2;
    SPRNODE **ra;
    SPRNODE **ba;
    u8 *cp;
    SPRNODE **ea;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (SPRNODE *)ba;
    while (cur != 0) {
        cp = &m->cmp;
        c = cp;
        if ((u8)(cur->pair.key < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (SPRNODE *)ea || (c1 = &m->cmp, c2 = c1, (u8)(*key < best->pair.key) != 0)) {
        e = (SPRNODE *)&m->root;
        e2 = e;
        o = out;
        *o = e2;
        ot = o;
        o2 = ot;
        (void)o2; /* MATCH HACK */
        (void)o2;
        po = (SPRNODE ***)&out;
        /* MATCH HACK */
        (void)po;
        (void)po;
        asm { opword 0x80790000 }
    } else {
        ob = out;
        *ob = best;
        otb = ob;
        o2b = otb;
        (void)o2b; /* MATCH HACK */
    }
}


/* fn_1_23030: from m784DLL fn_1_10390 (same, 95.1%) */
#pragma dont_inline on
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_241E4(m); \
    fn_1_241E0(&m->root); \
    fn_1_1812C(a);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_23498(m); \
    fn_1_23490(m); \
    fn_1_1812C(b);
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_23030(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_23030(m, (c)->right); \
    } \
    fn_1_23498(m); \
    fn_1_24218(m, &(c)->pair); \
    fn_1_241F0(fn_1_23490(m), (c), 1);
void fn_1_23030(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23030(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23030(m, (c)->right);      }      fn_1_24218(fn_1_23498(m), &(c)->pair);      fn_1_241F0(fn_1_23490((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23030(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23030(m, (c)->right);      }      fn_1_24218(fn_1_23498(m), &(c)->pair);      fn_1_241F0(fn_1_23490((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_23498(m);      fn_1_23490((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23030(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23030(m, (c)->right);      }      fn_1_24218(fn_1_23498(m), &(c)->pair);      fn_1_241F0(fn_1_23490((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23030(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23030(m, (c)->right);      }      fn_1_24218(fn_1_23498(m), &(c)->pair);      fn_1_241F0(fn_1_23490((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_23498(m);      fn_1_23490((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      fn_1_241E4(m);      fn_1_241E0(&m->root);      fn_1_1812C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23030(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23030(m, (c)->right);      }      fn_1_24218(fn_1_23498(m), &(c)->pair);      fn_1_241F0(fn_1_23490((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23030(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23030(m, (c)->right);      }      fn_1_24218(fn_1_23498(m), &(c)->pair);      fn_1_241F0(fn_1_23490((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_23498(m);      fn_1_23490((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23030(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23030(m, (c)->right);      }      fn_1_24218(fn_1_23498(m), &(c)->pair);      fn_1_241F0(fn_1_23490((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23030(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23030(m, (c)->right);      }      fn_1_24218(fn_1_23498(m), &(c)->pair);      fn_1_241F0(fn_1_23490((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_23498(m);      fn_1_23490((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      fn_1_241E4(m);      fn_1_241E0(&m->root);      fn_1_1812C(a);
    }
    (void)n;
    fn_1_1812C(n);
}
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3


/* fn_1_23490: from m784DLL fn_1_17798 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_23490(void *p)
{
    return (u8 *)p + 4;
}


/* fn_1_23498: from m784DLL fn_1_177A0 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_23498(void *p)
{
    return p;
}


/* fn_1_2349C: from m708DLL fn_1_17984 (ops, 92.8%) */
#pragma dont_inline off
REGINS *fn_1_2349C(REGINS *out, REGMAP *m, REGPAIR *pair)
{
    REGNODE *pred = NULL;
    REGNODE **ra = &m->root;
    REGNODE *parent = (REGNODE *)ra;
    u8 left;
    u8 upd;
    REGNODE **cr = &m->root;
    REGNODE **cr2 = cr;
    REGNODE *cur = *cr2;
    REGNODE *volatile vt;
    REGNODE *volatile vp;
    u8 *cp;
    u8 *volatile c; /* MATCH HACK */
    u8 *cp2;
    u8 *volatile c2; /* MATCH HACK */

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
        cur = fn_1_23C30(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_AEE & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_AEF & 0xFF); /* MATCH HACK */
    return out;
}


/* fn_1_235F0: from m784DLL fn_1_107FC (same, 100.0%) */
#pragma dont_inline on
void fn_1_235F0(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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


/* fn_1_23630: from m784DLL fn_1_10390 (same, 95.1%) */
#pragma dont_inline on
#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_241EC(m); \
    fn_1_241E8(&m->root); \
    fn_1_1812C(a);
#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_23A98(m); \
    fn_1_23A90(m); \
    fn_1_1812C(b);
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_23630(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_23630(m, (c)->right); \
    } \
    fn_1_23A98(m); \
    fn_1_24244(m, &(c)->pair); \
    fn_1_2421C(fn_1_23A90(m), (c), 1);
void fn_1_23630(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23630(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23630(m, (c)->right);      }      fn_1_24244(fn_1_23A98(m), &(c)->pair);      fn_1_2421C(fn_1_23A90((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23630(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23630(m, (c)->right);      }      fn_1_24244(fn_1_23A98(m), &(c)->pair);      fn_1_2421C(fn_1_23A90((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_23A98(m);      fn_1_23A90((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23630(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23630(m, (c)->right);      }      fn_1_24244(fn_1_23A98(m), &(c)->pair);      fn_1_2421C(fn_1_23A90((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23630(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23630(m, (c)->right);      }      fn_1_24244(fn_1_23A98(m), &(c)->pair);      fn_1_2421C(fn_1_23A90((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_23A98(m);      fn_1_23A90((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      fn_1_241EC(m);      fn_1_241E8(&m->root);      fn_1_1812C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23630(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23630(m, (c)->right);      }      fn_1_24244(fn_1_23A98(m), &(c)->pair);      fn_1_2421C(fn_1_23A90((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23630(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23630(m, (c)->right);      }      fn_1_24244(fn_1_23A98(m), &(c)->pair);      fn_1_2421C(fn_1_23A90((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_23A98(m);      fn_1_23A90((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23630(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23630(m, (c)->right);      }      fn_1_24244(fn_1_23A98(m), &(c)->pair);      fn_1_2421C(fn_1_23A90((void *)((SPRCACHE *)m)), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23630(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23630(m, (c)->right);      }      fn_1_24244(fn_1_23A98(m), &(c)->pair);      fn_1_2421C(fn_1_23A90((void *)((SPRCACHE *)m)), (c), 1);      }      fn_1_23A98(m);      fn_1_23A90((void *)((SPRCACHE *)m));      fn_1_1812C(b);      }      fn_1_241EC(m);      fn_1_241E8(&m->root);      fn_1_1812C(a);
    }
    (void)n;
    fn_1_1812C(n);
}
#undef SPR_ERASE1
#undef SPR_ERASE2
#undef SPR_ERASE3


/* fn_1_23A90: from m784DLL fn_1_17798 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_23A90(void *p)
{
    return (u8 *)p + 4;
}


/* fn_1_23A98: from m784DLL fn_1_177A0 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_23A98(void *p)
{
    return p;
}


/* fn_1_23A9C: from m708DLL fn_1_17984 (ops, 92.8%) */
#pragma dont_inline off
REGINS *fn_1_23A9C(REGINS *out, REGMAP *m, REGPAIR *pair)
{
    REGNODE *pred = NULL;
    REGNODE **ra = &m->root;
    REGNODE *parent = (REGNODE *)ra;
    u8 left;
    u8 upd;
    REGNODE **cr = &m->root;
    REGNODE **cr2 = cr;
    REGNODE *cur = *cr2;
    REGNODE *volatile vt;
    REGNODE *volatile vp;
    u8 *cp;
    u8 *volatile c; /* MATCH HACK */
    u8 *cp2;
    u8 *volatile c2; /* MATCH HACK */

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
        cur = fn_1_23D98(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_AEC & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_AED & 0xFF); /* MATCH HACK */
    return out;
}


/* fn_1_23BF0: from m784DLL fn_1_107FC (same, 100.0%) */
#pragma dont_inline on
void fn_1_23BF0(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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


/* fn_1_23C30: from m708DLL fn_1_18118 (ops, 99.0%) */
#pragma dont_inline on
REGNODE *fn_1_23C30(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, REGPAIR *pair)
{
    REGNODE *n;
    REGNODE *n2;
    REGNODE *n3;
    REGMAP *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], "tree::insert length error\n");
        fn_800F6464();
    }
    {
        REGNODE **ra = &m->root;
        REGNODE **volatile rv = ra;
    }
    n = fn_1_1802C(0x14);
    if (n == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        REGPAIR *volatile dst = &n3->pair;
        REGPAIR *d = dst;

        if (d != 0) {
            REGPAIR *d2 = d;
            REGPAIR *volatile r1;
            REGPAIR *volatile r2;

            d2->key = pair->key;
            d2->val = pair->val;
            r1 = d2;
            r2 = r1;
            d = r2;
        }
        (void)d; // MATCH HACK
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
        REGNODE **volatile rp = &m->root;
        REGNODE **r = rp;

        fn_1_176AC((SPRNODE *)n3, (SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}


/* fn_1_23D98: from m708DLL fn_1_18118 (ops, 99.0%) */
#pragma dont_inline on
REGNODE *fn_1_23D98(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, REGPAIR *pair)
{
    REGNODE *n;
    REGNODE *n2;
    REGNODE *n3;
    REGMAP *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], "tree::insert length error\n");
        fn_800F6464();
    }
    {
        REGNODE **ra = &m->root;
        REGNODE **volatile rv = ra;
    }
    n = fn_1_1802C(0x14);
    if (n == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        REGPAIR *volatile dst = &n3->pair;
        REGPAIR *d = dst;

        if (d != 0) {
            REGPAIR *d2 = d;
            REGPAIR *volatile r1;
            REGPAIR *volatile r2;

            d2->key = pair->key;
            d2->val = pair->val;
            r1 = d2;
            r2 = r1;
            d = r2;
        }
        (void)d; // MATCH HACK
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
        REGNODE **volatile rp = &m->root;
        REGNODE **r = rp;

        fn_1_176AC((SPRNODE *)n3, (SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}


/* fn_1_23F00: from m784DLL fn_1_1D0A8 (same, 85.9%) */
#pragma dont_inline off
void fn_1_23F00(REGMAP *m, REGNODE **it)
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
    s32 *sp;
    REGNODE *b0;
    REGNODE *y;

    node = *it;
    pb = &m->begin;
    b0 = *pb;
    bg = b0;
    if (*it == bg) {
        /* ++begin: the in-order successor of the erased node */
        pbeg = &m->begin;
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
    rp = &m->root;
    r = rp;
    fn_1_1EE40((FNNODE *)node, (FNNODE *)*r);
    fn_1_1812C(node);
    (void)node; /* MATCH HACK */
    sp = &m->size;
    (*sp)--;
}


/* fn_1_2403C: from m782DLL fn_1_171D4 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_2403C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4 = NULL;
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_24098: from m782DLL fn_1_1B570 (same, 100.0%) */
#pragma dont_inline off
void fn_1_24098(LNODE *head, void (*f)(void *))
{
    if (!LEmpty(head)) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_24354(t);
        fn_1_24448(head, &tmp);
        while (!LEmpty(&tmp)) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_243C4(n);
            fn_1_24418(n, head);
            f(n);
        }
        fn_1_24360(&tmp, 0);
    }
}


/* fn_1_24188: from m784DLL fn_1_1AEE0 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_24188(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_24360((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_1812C(obj);
        }
    }
    return obj;
}


/* fn_1_241E0: from m784DLL fn_1_19BE8 (same, 100.0%) */
#pragma dont_inline on
void fn_1_241E0(void *p)
{
}


/* fn_1_241E4: from m784DLL fn_1_19BEC (same, 100.0%) */
#pragma dont_inline on
void fn_1_241E4(void *p)
{
}


/* fn_1_241E8: from m784DLL fn_1_19BE8 (same, 100.0%) */
#pragma dont_inline on
void fn_1_241E8(void *p)
{
}


/* fn_1_241EC: from m784DLL fn_1_19BEC (same, 100.0%) */
#pragma dont_inline on
void fn_1_241EC(void *p)
{
}


/* fn_1_241F0: from m784DLL fn_1_19BFC (same, 100.0%) */
#pragma dont_inline on
void fn_1_241F0(void *alloc, void *p, s32 n)
{
    fn_1_1812C(p);
}


/* fn_1_24218: from m784DLL fn_1_19C24 (same, 100.0%) */
#pragma dont_inline on
void fn_1_24218(void *alloc, void *p)
{
}


/* fn_1_2421C: from m784DLL fn_1_19BFC (same, 100.0%) */
#pragma dont_inline on
void fn_1_2421C(void *alloc, void *p, s32 n)
{
    fn_1_1812C(p);
}


/* fn_1_24244: from m784DLL fn_1_19C24 (same, 100.0%) */
#pragma dont_inline on
void fn_1_24244(void *alloc, void *p)
{
}


/* fn_1_24248: from m784DLL fn_1_1D3F0 (ops, 100.0%) */
#pragma dont_inline off
void *fn_1_24248(M737HOOK *thisP)
{

    fn_1_25A68((M737MODELREC *)thisP, fn_1_24310);
    thisP->vtbl = lbl_1_data_B48;
    fn_1_26370((M737MODELREC *)thisP, thisP);
    return thisP;
}


/* fn_1_2429C: from m784DLL fn_1_1D444 (ops, 100.0%) */
#pragma dont_inline off
void *fn_1_2429C(M737HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_B48;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_25DE8((M737MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_24310: from m777DLL fn_1_1ABA8 (same, 92.8%) */
#pragma dont_inline on
#pragma cplusplus on
/* C++ view of a hook object: vptr at +4, slot 1 draws. */
struct M737VHook {
    /* 0x00 */ s32 unk0;
    virtual M737VHook *Dtor(s16 del);
    virtual void Draw(void *mtx);
};
void fn_1_24310(HU3D_MODEL *model, void *mtx)
{
    ((M737VHook *)model->hookData)->Draw(mtx);
}
#pragma cplusplus reset


/* fn_1_24354: from m784DLL fn_1_1D4FC (same, 100.0%) */
#pragma dont_inline off
void fn_1_24354(LNODE *n)
{

    n->next = n;
    n->prev = n;
}


/* fn_1_24360: from m784DLL fn_1_1D508 (same, 100.0%) */
#pragma dont_inline off
void *fn_1_24360(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            fn_1_1812C(n);
        }
    }
    return n;
}


/* fn_1_243C4: from m784DLL fn_1_1D56C (same, 100.0%) */
#pragma dont_inline off
void fn_1_243C4(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}


/* fn_1_243E8: from m784DLL fn_1_1D590 (same, 100.0%) */
#pragma dont_inline off
void fn_1_243E8(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}


/* fn_1_24418: from m784DLL fn_1_1D5C0 (same, 100.0%) */
#pragma dont_inline off
void fn_1_24418(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}


/* fn_1_24448: from m784DLL fn_1_1D5F0 (same, 100.0%) */
#pragma dont_inline off
void fn_1_24448(LNODE *thisP, LNODE *other)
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


/* fn_1_244D0: from m784DLL fn_1_1D678 (same, 100.0%) */
#pragma dont_inline off
void fn_1_244D0(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = (LSN *)fn_1_24588(cmp, (M737LINKS *)thisP->next);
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


/* fn_1_24588: from m784DLL fn_1_1D730 (same, 88.1%) */
#pragma dont_inline off
#pragma cplusplus on
/* Sorts a 0-terminated chain by splitting it in two, sorting each half and merging them (MP6 sortChain). */
M737LINKS *fn_1_24588(LSNCMP cmp, M737LINKS *head)
{
    if (head == 0)
        return 0;
    if (static_cast<M737LsnNode_s *>(head)->next == 0)
        return head;
    M737LINKS *first = head;
    M737LINKS *second = (M737LINKS *)fn_1_24C30((LSN *)first);
    first = fn_1_24588(cmp, first);
    second = fn_1_24588(cmp, second);
    return (M737LINKS *)fn_1_24C84(cmp, (LSN *)static_cast<M737LsnNode_s *>(first), (LSN *)static_cast<M737LsnNode_s *>(second));
}
#pragma cplusplus reset


/* fn_1_24C30: from m784DLL fn_1_1DDD8 (same, 100.0%) */
#pragma dont_inline on
LSN *fn_1_24C30(LSN *a)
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


/* fn_1_24C84: from m784DLL fn_1_1DE2C (same, 99.8%) */
#pragma dont_inline on
LSN *fn_1_24C84(LSNCMP cmp, LSN *a, LSN *b)
{
    LNODE head;
    LSN **tail = (LSN **)&head.next;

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
    return (LSN *)head.next;
}


/* fn_1_24D30: from m784DLL GameShell_ctor (ops, 100.0%) */
#pragma dont_inline off
GAMESHELL *fn_1_24D30(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_30 = thisP;
    thisP->vtbl = (void *)&lbl_1_data_B58;
    thisP->mode = 0;
    thisP->retHis = 1;
    fn_1_2C6A8();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}


/* fn_1_24DB4: from m784DLL GameShell_dtor (ops, 98.4%) */
#pragma dont_inline off
GAMESHELL *fn_1_24DB4(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_B58;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = lbl_1_bss_30;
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
            lbl_1_bss_30 = NULL;
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


#pragma cplusplus on
/* C++ view of the game shell for its virtual calls. */
struct GameShellV {
    virtual GameShellV *Dtor(s16 del);
    virtual void Setup(OMOBJMAN *objMan);
    virtual void Update(void);
    virtual void OnExit(void);
};
#pragma cplusplus reset

/* fn_1_24EBC: from m702DLL GameShell_Start (ops, 96.3%) */
#pragma dont_inline on
#pragma cplusplus on
void fn_1_24EBC(GAMESHELL *shell, s32 objMax, s32 prio)
{
    OMOBJMAN *objMan = omInitObjMan((s16)objMax, prio);

    omGameSysInit(objMan);
    ((GameShellV *)shell)->Setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, fn_1_24FBC);
}
#pragma cplusplus reset


/* fn_1_24F40: from m783DLL fn_1_212A4 (ops, 95.3%) */
#pragma dont_inline on
#pragma cplusplus on
void fn_1_24F40(GAMESHELL *shell)
{
    OMOBJMAN *objMan = MgActorObjectSetup();

    ((GameShellV *)shell)->Setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, fn_1_24FBC);
}
#pragma cplusplus reset


/* fn_1_24FA8: from m784DLL GameShell_SetNoFade (ops, 100.0%) */
#pragma dont_inline off
void fn_1_24FA8(void)
{
    lbl_1_bss_A5 = 1;
}


/* fn_1_24FBC: from m784DLL GameShell_ObjFunc (ops, 100.0%) */
#pragma dont_inline off
void fn_1_24FBC(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_25678();
        if (lbl_1_bss_A5 == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_250CC;
    } else {
        GAMESHELL *shell = ShellGet();

        fn_1_25060(shell);
    }
}


/* fn_1_25060: from m784DLL GameShell_IsFinal (same, 99.4%) */
#pragma dont_inline off
#pragma cplusplus on
void fn_1_25060(GAMESHELL *shell)
{
    s32 done;

    ((GameShellV *)shell)->Update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
    (void)done; // MATCH HACK
    (void)done;
}
#pragma cplusplus reset


/* fn_1_250CC: from m784DLL GameShell_ExitObjFunc (ops, 98.9%) */
#pragma dont_inline off
#pragma cplusplus on
void fn_1_250CC(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        fn_1_25060(shell);
        return;
    }
    ((GameShellV *)shell)->OnExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((GameShellV *)del)->Dtor(1);
    }
    CharModelKill(-1);
    if (lbl_1_bss_A4 == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma cplusplus reset


/* fn_1_251C8: from m782DLL fn_1_1C594 (same, 61.8%) */
#pragma dont_inline on
void fn_1_251C8(s32 slot)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_30;
    s2 = s;
    shell = s2;
    winner = shell->winner;

    for (i = 0; i < 8; i++) {
        if (winner[i] < 0) {
            winner[i] = slot;
            break;
        }
    }
}


/* fn_1_2523C: from m782DLL fn_1_1C608 (same, 67.4%) */
#pragma dont_inline on
s32 fn_1_2523C(s32 slot)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_30;
    s2 = s;
    shell = s2;
    winner = shell->winner;
    for (i = 0; i < 8; i++) {
        if (slot == winner[i]) {
            return 1;
        }
    }
    return 0;
}


/* fn_1_252B0: from m782DLL fn_1_1C67C (same, 67.7%) */
#pragma dont_inline on
void fn_1_252B0(void)
{
    GAMESHELL *a = lbl_1_bss_30;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}


/* fn_1_25310: from m782DLL fn_1_1C6DC (same, 67.7%) */
#pragma dont_inline on
void fn_1_25310(void)
{
    GAMESHELL *a = lbl_1_bss_30;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}


/* fn_1_25370: from m782DLL fn_1_1C73C (same, 61.3%) */
#pragma dont_inline on
u8 fn_1_25370(void)
{
    GAMESHELL *a = lbl_1_bss_30;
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


/* fn_1_253EC: from m782DLL fn_1_1C7B8 (ops, 92.4%) */
#pragma dont_inline on
void fn_1_253EC(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = lbl_1_bss_30;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_9C;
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


/* fn_1_255CC: from m782DLL fn_1_1C998 (same, 57.0%) */
#pragma dont_inline on
void fn_1_255CC(s32 record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = lbl_1_bss_30;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}


/* fn_1_2564C: from m784DLL WipeFadeIn (same, 100.0%) */
#pragma dont_inline off
void fn_1_2564C(void)
{
    WipeCreate(1, 5, 60);
}


/* fn_1_25678: from m784DLL WipeFadeOut (same, 100.0%) */
#pragma dont_inline off
void fn_1_25678(void)
{
    WipeCreate(2, 0, 60);
}


/* fn_1_256A4: from m784DLL GameShell_Finish (ops, 100.0%) */
#pragma dont_inline off
void fn_1_256A4(void)
{
    lbl_1_bss_A4 = 1;
    omSysExitReq = 1;
}


/* fn_1_256C8: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline off
void fn_1_256C8(void)
{
}


/* fn_1_256CC: from m784DLL GameShell_FadeOutWait (same, 100.0%) */
#pragma dont_inline off
void fn_1_256CC(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        fn_1_2C87C(thread, 0);
    }
}


/* fn_1_2572C: from m784DLL GameShell_FadeInWait (same, 100.0%) */
#pragma dont_inline off
void fn_1_2572C(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        fn_1_2C87C(thread, 0);
    }
}


/* fn_1_2578C: from m783DLL fn_1_1458 (same, 100.0%) */
#pragma dont_inline off
void *fn_1_2578C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_30 = 0;
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_257E8: from m784DLL fn_1_6FA8 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_257E8(void)
{
    lbl_1_bss_98 = fn_1_6280(2);
    lbl_1_bss_9C = (s32)fn_1_626C(3.5);
    lbl_1_bss_A0 = (s32)fn_1_626C(3.5);
}


/* fn_1_25868: from m784DLL fn_1_1290 (same, 100.0%) */
#pragma dont_inline off
void fn_1_25868(void)
{
}


/* fn_1_2586C: from m784DLL fn_1_1EA14 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_2586C(M737MODELREC *thisP)
{
    if (lbl_1_bss_A8 != 0) {
        fn_1_25E30(thisP, 0x4000);
    }
    if (lbl_1_bss_A9 != 0) {
        fn_1_25E30(thisP, 0x40000040);
        fn_1_25E30(thisP, 0x40000001);
    }
}


/* fn_1_258E8: from m784DLL fn_1_1EA90 (ops, 100.0%) */
#pragma dont_inline off
M737MODELREC *fn_1_258E8(M737MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_2586C(thisP);
    return thisP;
}


/* fn_1_25984: from m784DLL fn_1_1EB2C (same, 100.0%) */
#pragma dont_inline off
M737MODELREC *fn_1_25984(M737MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_259C8(thisP, dataNum);
    return thisP;
}


/* fn_1_259C8: from m784DLL fn_1_1EB70 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_259C8(M737MODELREC *thisP, s32 dataNum)
{
    fn_1_25DE8(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_2586C(thisP);
}


/* fn_1_25A68: from m784DLL fn_1_1EC10 (ops, 100.0%) */
#pragma dont_inline off
void *fn_1_25A68(M737MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_2586C(thisP);
    return thisP;
}


/* fn_1_25B04: from m784DLL fn_1_1ECAC (same, 100.0%) */
#pragma dont_inline off
s32 fn_1_25B04(s32 n)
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


/* fn_1_25B70: from m784DLL fn_1_1ED18 (ops, 100.0%) */
#pragma dont_inline off
M737MODELREC *fn_1_25B70(M737MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_25B04(kind));

    thisP->model = id;
    fn_1_2586C(thisP);
    return thisP;
}


/* fn_1_25C84: from m784DLL fn_1_1EE2C (ops, 100.0%) */
#pragma dont_inline off
M737MODELREC *fn_1_25C84(M737MODELREC *thisP, M737MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_2586C(thisP);
    return thisP;
}


/* fn_1_25D34: from m784DLL fn_1_1EEDC (ops, 100.0%) */
#pragma dont_inline off
M737MODELREC *fn_1_25D34(M737MODELREC *thisP, M737MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_2586C(thisP);
    return thisP;
}


/* fn_1_25DE8: from m784DLL fn_1_1EF90 (same, 99.4%) */
#pragma dont_inline off
s16 fn_1_25DE8(M737MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}


/* fn_1_25E30: from m784DLL fn_1_1EFD8 (same, 100.0%) */
#pragma dont_inline off
void fn_1_25E30(M737MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}


/* fn_1_25E68: from m784DLL fn_1_1F010 (same, 100.0%) */
#pragma dont_inline off
void fn_1_25E68(M737MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}


/* fn_1_25EA0: from m784DLL fn_1_1F048 (same, 100.0%) */
#pragma dont_inline off
u32 fn_1_25EA0(M737MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}


/* fn_1_25ED4: from m784DLL fn_1_1F07C (same, 100.0%) */
#pragma dont_inline off
void fn_1_25ED4(M737MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}


/* fn_1_25F50: from m784DLL fn_1_1F0F8 (same, 100.0%) */
#pragma dont_inline off
void fn_1_25F50(M737MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}


/* fn_1_25F98: from m784DLL fn_1_1F140 (same, 100.0%) */
#pragma dont_inline off
Vec *fn_1_25F98(M737MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}


/* fn_1_25FE0: from m784DLL fn_1_1F188 (same, 100.0%) */
#pragma dont_inline off
void fn_1_25FE0(M737MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}


/* fn_1_26028: from m784DLL fn_1_1F1D0 (same, 100.0%) */
#pragma dont_inline off
Vec *fn_1_26028(M737MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}


/* fn_1_26070: from m784DLL fn_1_1F218 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_26070(M737MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}


/* fn_1_260C0: from m784DLL fn_1_1F268 (same, 100.0%) */
#pragma dont_inline off
f32 fn_1_260C0(M737MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}


/* fn_1_260FC: from m784DLL fn_1_1F2A4 (same, 100.0%) */
#pragma dont_inline off
void fn_1_260FC(M737MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}


/* fn_1_26144: from m784DLL fn_1_1F2EC (same, 100.0%) */
#pragma dont_inline off
void fn_1_26144(M737MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}


/* fn_1_2618C: from m784DLL fn_1_1F334 (same, 100.0%) */
#pragma dont_inline off
void fn_1_2618C(M737MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}


/* fn_1_261C4: from m784DLL fn_1_1F36C (same, 100.0%) */
#pragma dont_inline off
void fn_1_261C4(M737MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}


/* fn_1_261FC: from m784DLL fn_1_1F3A4 (same, 100.0%) */
#pragma dont_inline off
void fn_1_261FC(M737MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}


/* fn_1_26234: from m784DLL fn_1_1F3DC (same, 100.0%) */
#pragma dont_inline off
u8 fn_1_26234(M737MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}


/* fn_1_26280: from m782DLL fn_1_1D64C (same, 100.0%) */
#pragma dont_inline on
void fn_1_26280(M737MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)m->id, name);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}


/* fn_1_262E8: from m782DLL fn_1_1D6B4 (same, 100.0%) */
#pragma dont_inline on
void fn_1_262E8(M737MODEL *m, u8 dynamicF)
{
    Hu3DModelLightInfoSet(m->id, (u8)!dynamicF);
}


/* fn_1_2632C: from m784DLL fn_1_1F4D4 (same, 99.9%) */
#pragma dont_inline off
void fn_1_2632C(M737MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}


/* fn_1_26370: from m784DLL fn_1_1F518 (same, 100.0%) */
#pragma dont_inline off
void fn_1_26370(M737MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}


/* fn_1_26390: from m784DLL fn_1_1F538 (same, 100.0%) */
#pragma dont_inline off
Mtx *fn_1_26390(M737MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}


/* fn_1_263B0: from m784DLL fn_1_1F558 (same, 100.0%) */
#pragma dont_inline off
void fn_1_263B0(M737MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}


/* fn_1_26418: from m784DLL fn_1_1F5C0 (same, 100.0%) */
#pragma dont_inline off
void fn_1_26418(M737MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}


/* fn_1_2645C: from m784DLL fn_1_1F604 (same, 100.0%) */
#pragma dont_inline off
M737NODE *fn_1_2645C(M737MODELREC *thisP, const char *name)
{
    M737NODE *obj = (M737NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}


/* fn_1_264A8: from m784DLL fn_1_1F650 (same, 100.0%) */
#pragma dont_inline off
void fn_1_264A8(M737MODELREC *thisP, M737VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            fn_1_54BC((M737INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}


/* fn_1_26554: from m784DLL fn_1_1F6FC (same, 100.0%) */
#pragma dont_inline off
void fn_1_26554(M737MODELREC *thisP, M737VEC *out, char *name)
{
    M737VEC tmp;
    M737VEC *a = &tmp;
    M737VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_1AAAC(b, 1, (s32 *)&name);
    fn_1_2670C(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        fn_1_1812C(d);
    }
}


/* fn_1_265EC: from m784DLL fn_1_46BC (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_265EC(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1812C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_26680: from m784DLL fn_1_4750 (same, 100.0%) */
#pragma dont_inline off
M737INTVEC *fn_1_26680(M737INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_2670C: from m784DLL fn_1_1F8B4 (same, 94.0%) */
#pragma dont_inline off
void fn_1_2670C(M737MODELREC *thisP, M737VEC *out, M737VEC *names)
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
            fn_1_54BC((M737INTVEC *)out, (s32 *)at, 1, (s32 *)o2);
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
                    er = (char **)fn_1_27494(out, (void **)it);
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


/* fn_1_26888: from m784DLL fn_1_1FA30 (same, 100.0%) */
#pragma dont_inline off
void fn_1_26888(M737MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}


/* fn_1_268B8: from m784DLL fn_1_1FA60 (same, 100.0%) */
#pragma dont_inline off
void fn_1_268B8(M737MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}


/* fn_1_2691C: from m784DLL fn_1_1FAC4 (same, 100.0%) */
#pragma dont_inline off
void fn_1_2691C(M737MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}


/* fn_1_26980: from m784DLL fn_1_1FB28 (same, 100.0%) */
#pragma dont_inline off
void fn_1_26980(M737MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}


/* fn_1_269B0: from m784DLL fn_1_1FB58 (same, 100.0%) */
#pragma dont_inline off
void fn_1_269B0(M737MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}


/* fn_1_269E0: from m784DLL fn_1_1FB88 (same, 100.0%) */
#pragma dont_inline off
void fn_1_269E0(M737MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}


/* fn_1_26A18: from m784DLL fn_1_1FBC0 (same, 100.0%) */
#pragma dont_inline off
void fn_1_26A18(M737MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}


/* fn_1_26A48: from m784DLL fn_1_1FBF0 (same, 100.0%) */
#pragma dont_inline off
void fn_1_26A48(M737MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}


/* fn_1_26AAC: from m784DLL fn_1_1FC54 (same, 100.0%) */
#pragma dont_inline off
void fn_1_26AAC(M737MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}


/* fn_1_26B0C: from m784DLL fn_1_1FCB4 (same, 100.0%) */
#pragma dont_inline off
void fn_1_26B0C(M737MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}


/* fn_1_26B6C: from m784DLL fn_1_1FD14 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_26B6C(M737MODELREC *thisP, char *objName)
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


/* fn_1_26C00: from m784DLL fn_1_1FDA8 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_26C00(M737MODELREC *thisP, char *objName)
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


/* fn_1_26C94: from m784DLL fn_1_1FE3C (same, 100.0%) */
#pragma dont_inline off
Vec *fn_1_26C94(M737MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}


/* fn_1_26CE4: from m784DLL fn_1_1FE8C (same, 100.0%) */
#pragma dont_inline off
void fn_1_26CE4(M737MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}


/* fn_1_26D1C: from m784DLL fn_1_1FEC4 (same, 100.0%) */
#pragma dont_inline off
void fn_1_26D1C(M737MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}


/* fn_1_26D54: from m784DLL fn_1_1FEFC (same, 100.0%) */
#pragma dont_inline off
void fn_1_26D54(M737MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}


/* fn_1_26D8C: from m784DLL fn_1_1FF34 (same, 100.0%) */
#pragma dont_inline off
void fn_1_26D8C(M737MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}


/* fn_1_26E04: from m784DLL fn_1_1FFAC (ops, 100.0%) */
#pragma dont_inline off
f32 fn_1_26E04(M737MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}


/* fn_1_26E88: from m784DLL fn_1_20030 (same, 100.0%) */
#pragma dont_inline off
f32 fn_1_26E88(M737MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}


/* fn_1_26EBC: from m784DLL fn_1_20064 (same, 100.0%) */
#pragma dont_inline off
f32 fn_1_26EBC(M737MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}


/* fn_1_26EF0: from m784DLL fn_1_20098 (same, 100.0%) */
#pragma dont_inline off
f32 fn_1_26EF0(M737MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}


/* fn_1_26F24: from m784DLL fn_1_200CC (same, 100.0%) */
#pragma dont_inline off
f32 fn_1_26F24(M737MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}


/* fn_1_26F58: from m784DLL fn_1_20100 (same, 100.0%) */
#pragma dont_inline off
f32 fn_1_26F58(M737MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}


/* fn_1_26F8C: from m784DLL fn_1_20134 (ops, 100.0%) */
#pragma dont_inline off
void fn_1_26F8C(M737MODELREC *thisP, f32 speed, u8 inFrames)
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


/* fn_1_27094: from m784DLL fn_1_2023C (ops, 100.0%) */
#pragma dont_inline off
void fn_1_27094(M737MODELREC *thisP, f32 speed, u8 inFrames)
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


/* fn_1_27134: from m784DLL fn_1_202DC (same, 100.0%) */
#pragma dont_inline off
u8 fn_1_27134(M737MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}


/* fn_1_2719C: from m784DLL fn_1_20344 (ops, 99.6%) */
#pragma dont_inline off
s32 fn_1_2719C(M737MODELREC *thisP)
{
    u32 attr;
    f32 t;
    f32 mx;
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


/* fn_1_272C4: from m784DLL fn_1_2046C (same, 100.0%) */
#pragma dont_inline off
u8 fn_1_272C4(M737MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}


/* fn_1_27308: from m784DLL fn_1_204B0 (same, 100.0%) */
#pragma dont_inline off
void fn_1_27308(M737MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}


/* fn_1_27338: from m784DLL fn_1_204E0 (same, 100.0%) */
#pragma dont_inline off
void fn_1_27338(M737MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}


/* fn_1_27368: from m784DLL fn_1_20510 (same, 100.0%) */
#pragma dont_inline off
void fn_1_27368(M737MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}


/* fn_1_273A8: from m784DLL fn_1_20550 (same, 100.0%) */
#pragma dont_inline off
void fn_1_273A8(M737MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}


/* fn_1_273E8: from m784DLL fn_1_20590 (same, 100.0%) */
#pragma dont_inline off
void fn_1_273E8(M737MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}


/* fn_1_27418: from m784DLL fn_1_205C0 (same, 100.0%) */
#pragma dont_inline off
void fn_1_27418(M737MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}


/* fn_1_2746C: from m732DLL fn_1_23578 (same, 100.0%) */
void fn_1_2746C(void)
{
    lbl_1_bss_A8 = 1;
}


/* fn_1_27480: from m732DLL fn_1_2358C (same, 100.0%) */
void fn_1_27480(void)
{
    lbl_1_bss_A9 = 1;
}


/* fn_1_27494: from m784DLL fn_1_2063C (same, 100.0%) */
#pragma dont_inline off
void **fn_1_27494(M737VEC *v, void **it)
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


/* fn_1_27524: from m708DLL fn_1_1B870 (same, 100.0%) */
#pragma dont_inline on
M737CHAR *fn_1_27524(M737CHAR *m, s32 key)
{
    fn_1_25984((M737MODELREC *)m, key);
    {
        M737VEC *m1 = &m->motions;
        M737VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}


/* fn_1_27590: from m784DLL fn_1_1458C (same, 100.0%) */
#pragma dont_inline off
void *fn_1_27590(M737VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_28438(v, 0);
        }
        if (del > 0) {
            fn_1_1812C(v);
        }
    }
    return v;
}


/* fn_1_275F0: from m784DLL fn_1_145EC (same, 100.0%) */
#pragma dont_inline off
void *fn_1_275F0(M737VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_28438(v, 0);
        if (del > 0) {
            fn_1_1812C(v);
        }
    }
    return v;
}


/* fn_1_27648: from m708DLL fn_1_1B870 (same, 100.0%) */
#pragma dont_inline on
M737CHAR *fn_1_27648(M737CHAR *m, M737CHAR *src)
{
    fn_1_25D34(&m->m, &src->m);
    {
        M737VEC *m1 = &m->motions;
        M737VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}


/* fn_1_276B4: from m777DLL fn_1_1E8E8 (same, 100.0%) */
#pragma dont_inline on
void *fn_1_276B4(M737CHAR *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_28438(&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_25DE8(&m->m, -1);
            }
        }
        if (del > 0) {
            fn_1_1812C(m);
        }
    }
    return m;
}


/* fn_1_27740: from m777DLL fn_1_1E974 (same, 99.0%) */
#pragma dont_inline on
void fn_1_27740(M737CHAR *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M737MOTENT *pos;
    M737MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.model;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M737MOTENT *)*pd + c->motions.count;
    fn_1_27E00(&c->motions, pos, 1, &ent);
}


/* fn_1_277DC: from m708DLL fn_1_1BB28 (same, 98.5%) */
#pragma dont_inline on
void fn_1_277DC(M737CHAR *c, const u32 *keys, s32 n)
{
    const u32 *end = keys + n;
    const u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        s16 mot;
        M737MOTENT ent;
        void *d;
        u32 k2;
        void **pd;
        s16 m2;
        s16 mid;
        M737MOTENT *pos;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M737MOTENT *)*pd + c->motions.count;
        fn_1_27E00(&c->motions, pos, 1, &ent);
    }
}


/* fn_1_278A0: from m777DLL fn_1_1EAD4 (ops, 99.5%) */
#pragma dont_inline on
void fn_1_278A0(M737CHAR *c, u32 key, s32 attr)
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

    e0 = (s16)(s32)c->m.model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->m.model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_27C84(c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->m.model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->m.model;
        Hu3DMotionSpeedSet(e2, 1.0f);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_25E68(&c->m, resetBits);
        fn_1_25E30(&c->m, setBits);
    }
}


/* fn_1_27994: from m777DLL fn_1_1EBC8 (ops, 99.4%) */
#pragma dont_inline on
void fn_1_27994(M737CHAR *c, u32 key, f32 a, f32 b, u32 flags)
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

    e0 = (s16)(s32)c->m.model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->m.model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    e2 = (s16)(s32)c->m.model;
    shift = Hu3DMotionShiftIDGet(e2);
    if (shift > 0) {
        sel = shift;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_27C84(c, key);
    if (mot != target) {
        fn_1_25E30(&c->m, 0x40000002);
        e3 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSpeedSet(e4, 1.0f);
    }
}


/* fn_1_27AA8: from m777DLL fn_1_1ECDC (ops, 100.0%) */
#pragma dont_inline on
void fn_1_27AA8(M737CHAR *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.model;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_27C84(c, key));
    mdl2 = (s16)(s32)c->m.model;
    Hu3DMotionOverlaySpeedSet(mdl2, 1.0f);
}


/* fn_1_27B20: from m777DLL fn_1_1ED54 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_27B20(M737CHAR *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.model;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_27C84(c, key));
    mdl2 = (s16)(s32)c->m.model;
    Hu3DMotionShapeSpeedSet(mdl2, 1.0f);
    fn_1_25E68(&c->m, 0x400001C0);
    fn_1_25E30(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_26D54(&c->m, fn_1_26F58(&c->m));
    }
}


/* fn_1_27BF0: from m784DLL fn_1_14B5C (same, 100.0%) */
#pragma dont_inline on
void fn_1_27BF0(M737CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_27C84(c, key), attr);
}


/* fn_1_27C2C: from m777DLL fn_1_1EE60 (same, 83.2%) */
#pragma dont_inline on
s32 fn_1_27C2C(M737CHAR *volatile c) /* MATCH HACK */
{
    s16 mdl = (s16)(s32)c->m.model;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}


/* fn_1_27C70: from m784DLL fn_1_14DD8 (same, 100.0%) */
#pragma dont_inline on
u32 fn_1_27C70(M737MOTENT *e, u32 key)
{
    return e->key == key;
}


/* fn_1_27C84: from m708DLL fn_1_1BFD0 (ops, 90.1%) */
#pragma dont_inline on
s16 fn_1_27C84(M737CHAR *c, u32 volatile key)
{
    /* stack objects, highest slot first */
    M737BIND b2;
    M737BIND b1;
    M737MOTENT ent;
    u8 (*volatile fnslot)(M737MOTENT *, u32);
    u32 volatile kslot;
    M737MOTENT *volatile first0;
    M737MOTENT *volatile last0;
    M737MOTENT *volatile pos0;
    s16 volatile motslot;
    struct {
        s16 v;
    } midslot; /* the model id, kept in a stack object */
    M737MOTENT *first;
    M737MOTENT *it;
    M737MOTENT *last;
    u32 k2;
    M737MOTENT **pd1;
    M737MOTENT **pd2;
    M737MOTENT **pd3;
    M737MOTENT **pd4;
    M737MOTENT *back;
    u32 k1;
    M737MOTENT *found;
    s16 mot;
    void *d;
    u32 arg;

    pd1 = (M737MOTENT **)&c->motions.data;
    first0 = *pd1;
    first = first0;
    pd2 = (M737MOTENT **)&c->motions.data;
    last0 = *pd2 + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M737MOTENT *, u32))fn_1_27C70;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    /* find_if: stops at the first entry the bound predicate accepts */
    it = first;
    goto test;
next:
    it++;
test:
    if (it != last) {
        arg = b2.arg;
        if (b2.fn(it, arg) == 0) {
            goto next;
        }
    }
    found = it;
    first = found;
    if (first == last) {
        k2 = key;
        d = HuDataSelHeapReadNum(k2, 0x10000000, 2);
        midslot.v = (s16)c->m.model;
        mot = Hu3DJointMotion(midslot.v, d);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd3 = (M737MOTENT **)&c->motions.data;
        pos0 = *pd3 + c->motions.count;
        fn_1_27E00(&c->motions, pos0, 1, &ent);
        pd4 = (M737MOTENT **)&c->motions.data;
        back = *pd4 + c->motions.count - 1;
        return back->mot;
    }
    return (s16)(s32)first->mot;
}


#define M737_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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

/* fn_1_27E00: from m702DLL fn_1_12EE0 (ops, 64.6%) */
#pragma dont_inline off
void fn_1_27E00(M737VEC *v, M737MOTENT *volatile pos, u32 n, M737MOTENT *val)
{
    M737MOTENT *val2;
    M737MOTENT *end;
    M737MOTENT *p;
    M737MOTENT *p1;
    M737MOTENT *q1;
    M737MOTENT *q2;
    M737MOTENT *pf;
    M737MOTENT *r19;
    M737MOTENT *r18;
    M737MOTENT *r17;
    M737MOTENT *q;
    M737VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M737MOTENT *volatile pe;
    volatile u32 newCount;
    M737MOTENT *volatile oldEnd;
    volatile u32 kk;
    M737VEC *volatile vp;
    M737VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M737MOTENT *volatile bs;
    M737MOTENT *volatile bd;


    M737MOTENT *volatile rl1;
    M737MOTENT *volatile rl2;
    M737MOTENT *volatile rl3;
    void *volatile dl;
    M737MOTENT *volatile t_c0;
    M737MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M737VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M737VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M737MOTENT *volatile t_90;
    M737MOTENT *volatile t_8c;
    M737MOTENT *volatile t_88;
    M737MOTENT *volatile t_84;
    M737MOTENT *volatile t_80;
    M737MOTENT *volatile t_7c;
    M737MOTENT *volatile t_78;
    M737MOTENT *volatile t_74;
    M737MOTENT *volatile t_70;
    M737MOTENT *volatile t_6c;
    M737MOTENT *volatile t_68;
    M737MOTENT *volatile t_64;
    M737MOTENT *volatile t_60;
    M737VEC *volatile t_5c;
    M737VEC *volatile t_58;
    M737VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M737MOTENT *volatile t_44;
    void **volatile t_40;
    M737MOTENT *volatile t_3c;
    M737MOTENT *volatile t_38;
    M737MOTENT *volatile t_34;
    M737MOTENT *volatile t_30;
    M737MOTENT *volatile t_2c;
    M737MOTENT *volatile t_28;
    M737MOTENT *volatile t_24;
    M737MOTENT *volatile t_20;
    M737MOTENT *volatile t_1c;
    M737MOTENT *volatile t_18;
    M737MOTENT *volatile t_14;
    M737MOTENT *volatile t_10;
    M737MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M737MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M737_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M737_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M737_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
        nb1 = fn_1_1802C(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], "Memory allocation failure");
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
        t_3c = (M737MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M737_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M737_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M737_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_284C4(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            fn_1_1812C(dl);
        }
    }
}


/* fn_1_28438: from m784DLL fn_1_15630 (same, 99.4%) */
#pragma dont_inline on
M737VEC *fn_1_28438(M737VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_284C4(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1812C(d);
        }
        if (del > 0) {
            fn_1_1812C(v);
        }
    }
    return v;
}


/* fn_1_284C4: from m784DLL fn_1_156BC (same, 95.0%) */
#pragma dont_inline off
void fn_1_284C4(M737VEC *v)
{
    M737MOTENT *it;
    M737MOTENT *begin;
    M737MOTENT *dd;
    M737MOTENT **pd;

    pd = (M737MOTENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        dd = --it;
        M737_DESTROY(dd);
    }
    v->count = 0;
}


/* fn_1_28520: from m784DLL fn_1_206CC (same, 100.0%) */
#pragma dont_inline on
void fn_1_28520(M737MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}


/* fn_1_28594: from m784DLL fn_1_20740 (same, 99.9%) */
#pragma dont_inline on
void fn_1_28594(M737MT *r, u32 *key, u32 len)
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


/* fn_1_28758: from m784DLL fn_1_20904 (ops, 100.0%) */
#pragma dont_inline off
u32 fn_1_28758(M737MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_970[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_970[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_970[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}


/* fn_1_288E4: from m784DLL fn_1_20A90 (ops, 100.0%) */
#pragma dont_inline off
u32 fn_1_288E4(M737MT *r)
{
    return fn_1_28758(r) >> 1;
}


/* fn_1_28A7C: from m784DLL fn_1_20C28 (ops, 100.0%) */
#pragma dont_inline off
f32 fn_1_28A7C(M737MT *r)
{
    return fn_1_28758(r) * 2.3283064e-10f;
}


/* fn_1_28C40: from m784DLL fn_1_20C28 (ops, 100.0%) */
#pragma dont_inline off
f32 fn_1_28C40(M737MT *r)
{
    return fn_1_28758(r) * 2.3283064e-10f;
}


/* fn_1_28E04: from m784DLL fn_1_20FB0 (ops, 100.0%) */
#pragma dont_inline off
f32 fn_1_28E04(M737MT *r)
{
    return (0.5f + fn_1_28758(r)) * 2.3283064e-10f;
}


/* fn_1_28FD8: from m784DLL fn_1_21184 (ops, 100.0%) */
#pragma dont_inline off
f64 fn_1_28FD8(M737MT *r)
{
    u32 a = fn_1_28758(r) >> 5;
    u32 b = fn_1_28758(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}


/* fn_1_29350: from m784DLL fn_1_214FC (ops, 100.0%) */
#pragma dont_inline off
f32 fn_1_29350(M737MT *r)
{
    u32 v = fn_1_28758(r) >> 9;

    return v * 1.1920929e-7f;
}


/* fn_1_29520: from m741DLL fn_1_22D68 (ops, 100.0%) */
M737PARTICLE2 *fn_1_29520(M737PARTICLE2 *p, HU3D_PARTICLE_HOOK cb, ANIMDATA *anim, s32 maxCnt)
{
    s16 id = Hu3DParticleCreate(anim, (s16)maxCnt);
    s16 h1;
    s16 h2;
    HU3D_PARTICLE *pt;

    p->model = id;
    p->cb = cb;
    h1 = (s16)(s32)p->model;
    Hu3DParticleHookSet(h1, fn_1_29718);
    h2 = (s16)(s32)p->model;
    Hu3DParticleBlendModeSet(h2, 0);
    pt = fn_1_29634(p);
    pt->work = p;
    return p;
}


/* fn_1_295BC: from m741DLL fn_1_22E04 (same, 100.0%) */
#pragma dont_inline on
M737PARTICLE2 *fn_1_295BC(M737PARTICLE2 *thisP, s16 del)
{
    if (thisP != 0) {
        s16 id = (s16)(s32)thisP->model;

        Hu3DModelKill(id);
        if (thisP != 0) {
            fn_1_25DE8((M737MODELREC *)thisP, -1);
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


/* fn_1_29634: from m741DLL fn_1_22E7C (same, 100.0%) */
#pragma dont_inline off
void *fn_1_29634(M737PARTICLE2 *p)
{
    s16 id = (s16)(s32)p->model;

    return Hu3DData[(s16)id].hookData;
}


/* fn_1_2966C: from m741DLL fn_1_22EB4 (same, 98.5%) */
HU3D_PARTICLE_DATA *fn_1_2966C(M737PARTICLE2 *p)
{
    s16 id = (s16)(s32)p->model;
    HU3D_PARTICLE *q = Hu3DData[(s16)id].hookData;
    HU3D_PARTICLE *r = q;

    return r->data;
}


/* fn_1_296BC: from m741DLL fn_1_22F04 (same, 86.7%) */
HU3D_PARTICLE_DATA *fn_1_296BC(M737PARTICLE2 *p)
{
    s16 id = (s16)(s32)p->model;
    HU3D_PARTICLE *q = Hu3DData[(s16)id].hookData;
    HU3D_PARTICLE *r = q;

    return r->data + r->maxCnt;
}


/* fn_1_29718: from m741DLL fn_1_22F60 (same, 100.0%) */
void fn_1_29718(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    M737PARTICLE2 *p = particleP->work;

    p->cb(modelP, particleP, mtx);
    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}


/* fn_1_2977C: from m741DLL fn_1_22FC4 (same, 100.0%) */
void fn_1_2977C(M737PARTICLE2 *p, f32 v)
{
    s16 m = (s16)(s32)(*(M737PARTICLE2 *volatile *)&p)->model;

    Hu3DParticleScaleSet(m, *(volatile f32 *)&v);
}


/* fn_1_297C0: from m741DLL fn_1_23008 (same, 100.0%) */
void fn_1_297C0(M737PARTICLE2 *p, f32 v)
{
    s16 m = (s16)(s32)(*(M737PARTICLE2 *volatile *)&p)->model;

    Hu3DParticleTPLvlSet(m, *(volatile f32 *)&v);
}


/* fn_1_29804: from m741DLL fn_1_2304C (same, 100.0%) */
#pragma dont_inline on
M737EMITTER2 *fn_1_29804(HU3D_PARTICLE *particle)
{
    M737PARTICLE2 *w = particle->work;

    return w->owner;
}


/* fn_1_29820: from m784DLL RandSeed (ops, 100.0%) */
#pragma dont_inline on
void fn_1_29820(u32 seed)
{
    fn_1_28520(&lbl_1_bss_B0, seed);
}


/* fn_1_29850: from m784DLL RandNext (ops, 100.0%) */
#pragma dont_inline on
s32 fn_1_29850(void)
{
    return fn_1_288E4(&lbl_1_bss_B0);
}


/* fn_1_29878: from m784DLL RandMod (ops, 100.0%) */
#pragma dont_inline on
s32 fn_1_29878(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_288E4(&lbl_1_bss_B0) % n;
    }
    return r;
}


/* fn_1_298D4: from m784DLL fn_1_22C84 (ops, 100.0%) */
#pragma dont_inline on
f32 fn_1_298D4(void)
{
    return fn_1_29350(&lbl_1_bss_B0);
}


/* fn_1_298FC: from m784DLL fn_1_22CAC (ops, 100.0%) */
#pragma dont_inline on
f32 fn_1_298FC(f32 scale)
{
    return scale * fn_1_28FD8(&lbl_1_bss_B0);
}


/* fn_1_29934: from m784DLL fn_1_22CE4 (ops, 100.0%) */
#pragma dont_inline on
f32 fn_1_29934(f32 a, f32 b)
{
    return a + (b - a) * fn_1_28A7C(&lbl_1_bss_B0);
}


/* fn_1_29984: from m784DLL fn_1_22D34 (ops, 100.0%) */
#pragma dont_inline on
void fn_1_29984(void)
{
    fn_1_28520(&lbl_1_bss_B0, 5489);
}
