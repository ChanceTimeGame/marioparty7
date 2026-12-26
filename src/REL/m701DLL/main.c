#define M701DLL_IMPL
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
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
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
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))
typedef struct M701IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M701INTVEC;
typedef struct M701Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M701DELEGATE;
typedef struct M701Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M701MSG;
typedef struct M701Row_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 active; /* the sequencer clears this on a pick */
    /* 0x14 */ s32 timer;
    /* 0x18 */ u32 button; /* pad button that hits this row */
    /* 0x1C */ s32 rowId;
    /* 0x20 */ u8 unk20[4];
} M701ROW; /* size 0x24 */
typedef struct M701ModelRec_s {
    /* 0x00 */ s16 model;
} M701MODELREC;
typedef struct M701Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M701NODE;
typedef struct M701Mark_s {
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
    /* 0x6C */ M701DELEGATE cb;
} M701MARK;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
typedef struct M701CtrlHolder_s {
    struct M701Ctrl_s *ctrl;
} M701CTRLHOLDER;
typedef struct M701SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M701SNDVIEW;
typedef struct M701Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M701RANGE;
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
/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;
typedef struct M701Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M701LOOK;
typedef struct M701Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M701VEC;
typedef struct M701CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M701CAMENT;
typedef struct M701Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M701VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M701VEC b; /* f32[] sphere radii */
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
} M701SOLVE;
/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M701Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M701SPHERE;
typedef struct M701Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M701VPORT;
typedef struct M701Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M701POSE;
typedef struct M701CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M701CAMMOTION;
typedef struct M701Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M701VEC motions;
} M701CHAR;
typedef struct M701Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M701PTMF;
typedef struct M701Bound_s {
    /* 0x0 */ M701PTMF mfn;
    /* 0xC */ void *obj;
} M701BOUND;
typedef struct M701Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M701BOUND bound;
} M701FUNCTOR;
typedef struct M701MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M701MOTENT;
typedef struct M701KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M701KILLFN;
typedef struct M701LookEx_s {
    /* 0x00 */ M701LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M701LOOKEX;
typedef struct M701FnNode_s {
    /* 0x0 */ struct M701FnNode_s *left;
    /* 0x4 */ struct M701FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M701FUNCTOR *key;
} FNNODE;
typedef struct M701FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;
typedef struct M701EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;
typedef struct M701EvNode_s {
    /* 0x0 */ struct M701EvNode_s *left;
    /* 0x4 */ struct M701EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;
typedef struct M701EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;
typedef struct M701EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M701EVMSG;
typedef struct M701QEnt_s {
    /* 0x0 */ M701EVMSG msg;
    /* 0xC */ f32 time;
} M701QENT;
typedef struct M701EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M701VEC queue; /* heap of M701QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M701EVHUB;
typedef struct M701RegIns_s {
    struct M701RegNode_s *it;
    u8 ok;
} REGINS;
typedef struct M701FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;
typedef struct M701EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;
typedef struct M701LNode_s {
    /* 0x0 */ struct M701LNode_s *next;
    /* 0x4 */ struct M701LNode_s *prev;
} LNODE;
typedef struct M701Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M701OBJ;
#pragma cplusplus on
/* C++ view of M701OBJ: update() is its second virtual. */
class M701ObjV {
public:
    void *link[2];
    virtual ~M701ObjV() = 0;
    virtual void update() = 0;
};

/* delete obj through its virtual destructor. */
static inline void M701Obj_Delete(M701OBJ *obj)
{
    delete (M701ObjV *)obj;
}
/* Delegate member-function pointers (M701DELEGATE) seen as C++ ptmfs; calls go through __ptmf_scall. */
class M701PtmfObj {};
typedef void (M701PtmfObj::*M701PTMFN0)();
#pragma cplusplus reset

typedef struct M701RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;
typedef struct M701RegNode_s {
    /* 0x0 */ struct M701RegNode_s *left;
    /* 0x4 */ struct M701RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;
typedef struct M701RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;
typedef struct M701Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M701REG;
typedef struct M701Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M701HOOK;
typedef struct M701Lsn_s {
    struct M701Lsn_s *next;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);
typedef struct M701MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M701MT;
typedef struct M701CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M701CHAR ch;
} M701CHROBJ;
typedef struct M701S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M701S16VEC;
#define CHROBJ ((M701CHROBJ *)p)
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;
/* Engine world (size 0x4C): object list head, type registry, stage holder. */
typedef struct M701World_s {
    /* 0x00 */ u8 objList[4];
    /* 0x04 */ u8 reg[0x30]; /* M701REG */
    /* 0x34 */ u8 stage[0x18]; /* M701STAGE */
} M701WORLD;
/* Game object (size 0x374, vtable data_2B8): shell base, game thread at +0x30, event listener at +0x368. */
typedef struct M701GameObj_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ THREADOBJ thread; /* runs fn_1_78D0 */
    /* 0x368 */ void *lsn;
    /* 0x36C */ u8 unk36C;
    /* 0x370 */ M701WORLD *world;
} M701GAMEOBJ;


extern SPRCACHE *lbl_1_bss_D8;
extern void *lbl_1_bss_E8;
extern void *lbl_1_bss_10;
extern u8 lbl_1_bss_FC;
extern u8 lbl_1_bss_FD;
extern u8 lbl_1_bss_100;
extern u8 lbl_1_bss_101;
extern M701MT lbl_1_bss_108;
extern void *lbl_1_bss_3C;
extern struct M701State_s *lbl_1_bss_8;
extern M701REG *lbl_1_bss_C;
extern GAMESHELL *lbl_1_bss_5C;
extern void *lbl_1_data_9D0;
extern u8 lbl_1_data_9E0;
extern char lbl_1_data_A09[];
extern u8 lbl_1_data_A60[];
extern void *lbl_1_data_AD8[];
 /* rumble enabled */
extern M701SNDVIEW lbl_1_data_7D8[16];
extern M701RANGE lbl_1_data_898;
extern f32 lbl_1_rodata_A9C;
extern f32 lbl_1_rodata_AA0;
extern f32 lbl_1_rodata_AE4;
extern f32 lbl_1_rodata_AEC;
extern f64 lbl_1_rodata_B88;
extern u32 lbl_1_rodata_CF0[2];

/* intrusive list header: count, then a sentinel node whose links point at itself */
typedef struct M701ListNode_s {
    /* 0x0 */ struct M701ListNode_s *prev;
    /* 0x4 */ struct M701ListNode_s *next;
} M701LISTNODE;
typedef struct M701List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M701LISTNODE head;
} M701LIST;
typedef struct M701FKey_s {
    /* 0x0 */ f32 unk0;
    /* 0x4 */ f32 unk4;
    /* 0x8 */ f32 key;
} M701FKEY;
/* stack node pushed on the list at m702_lbl_1_bss_110 */
typedef struct M701PNode_s {
    /* 0x0 */ struct M701PNode_s *next;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 a;
} M701PNODE;
extern char lbl_1_data_908[21];
extern char lbl_1_data_1A5[26];
extern u8 lbl_1_data_188[0x21];
extern void *lbl_1_data_64C[13];
extern u8 lbl_1_data_91D[0x37];
extern u8 lbl_1_data_954[0x20];
extern char lbl_1_data_AB7[27];
extern u8 lbl_1_data_A9D[0x1D];
extern char lbl_1_data_8E0[12];
extern char lbl_1_data_8EC[8];
extern char lbl_1_data_8F4[0x29];
extern char lbl_1_data_937[29];
extern u8 lbl_1_data_978[0x20];
extern char lbl_1_data_998[56];
extern u8 lbl_1_data_9F0;
extern u8 lbl_1_data_9F1;
extern u8 lbl_1_data_9F2;
extern u8 lbl_1_data_9F3;
extern char lbl_1_data_9F4[21];
extern char lbl_1_data_A23[27];
extern u8 lbl_1_data_A3E[0x22];
extern s32 lbl_1_data_A70[3];
extern u8 lbl_1_data_A7C;
extern u8 lbl_1_data_A7D;
extern u8 lbl_1_data_A7E;
extern u8 lbl_1_data_A7F[0x1E];
extern char lbl_1_data_8C3[26];
extern char lbl_1_data_8A8[0x21];
extern u8 lbl_1_data_AE8[0x68];
extern char lbl_1_data_723[26];
extern char lbl_1_data_706[29];
extern u8 lbl_1_data_B60[0x10];
extern char lbl_1_data_B70[11];
extern char lbl_1_data_B7B[25];
extern char lbl_1_data_B94[61];
extern char lbl_1_data_BD1[16];
extern s32 lbl_1_bss_88;
extern s32 lbl_1_bss_8C;
extern s32 lbl_1_bss_90[2];
extern OPHEAP *lbl_1_bss_E0;
extern s32 lbl_1_rodata_588;
extern s32 lbl_1_rodata_938;
extern f32 lbl_1_rodata_AE8;
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);
extern s32 lbl_1_bss_F0;
extern s32 lbl_1_bss_F4;
extern s32 lbl_1_bss_F8;
extern u8 lbl_1_bss_AD0;
extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const void *fmt, ...);
extern int printf(const char *fmt, ...);
extern void fn_800F6464(void); /* abort */
typedef struct M701Ramp_s {
    /* 0x00 */ s32 total; /* frames */
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M701RAMP;
typedef struct M701VtblObj_s {
    /* 0x00 */ void *vtbl;
} M701VTBLOBJ;
typedef struct M701VtblObj8_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
} M701VTBLOBJ8;
typedef struct M701Blend_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M701LOOK look; /* camera position / up / target written to the Hu3D camera */
    /* 0x34 */ M701RAMP ramp; /* eased 0..1 time */
    /* 0x48 */ M701POSE from;
    /* 0x64 */ M701POSE to;
    /* 0x80 */ M701LOOKEX cam; /* camera state pushed to Hu3D camera 3 */
} M701BLEND;
typedef struct M701Pchr_s {
    /* 0x00 */ s32 slot; /* GwPlayerConf index */
    /* 0x04 */ M701CHAR ch;
    /* 0x18 */ M701OBJ obj; /* registered object (vtbl at +0x20) */
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M701DELEGATE cb2C; /* initial state: m702_lbl_1_data_240 */
    /* 0x38 */ M701DELEGATE cb;
    /* 0x44 */ char *hook; /* item hook name (CharModelItemHookGet 0x10) */
    /* 0x48 */ u8 flag48 : 1; /* bit 7: finished */
    u8 flag48b : 1;
    /* 0x49 */ u8 pad49[3];
    /* 0x4C */ Vec pos;
    /* 0x58 */ f32 radius;
    /* 0x5C */ Vec vel;
    /* 0x68 */ f32 tiltA;
    /* 0x6C */ f32 tiltB;
    /* 0x70 */ f32 f70;
    /* 0x74 */ Vec home;
    /* 0x80 */ f32 f80;
    /* 0x84 */ s32 s84;
    /* 0x88 */ M701RAMP ramp;
    /* 0x9C */ f32 f9C;
    /* 0xA0 */ f32 fA0;
    /* 0xA4 */ void *ctrl; /* human input (0x8 B) or AI (0x20 B) controller */
} M701PCHR; /* size 0xA8 */
typedef struct M701Tmr_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ void *chr; /* owning character object */
    /* 0x08 */ s32 idx; /* difficulty / level index into the time table */
    /* 0x0C */ M701DELEGATE cb;
    /* 0x18 */ s32 src;
    /* 0x1C */ s32 timer; /* frames */
} M701TMR;
typedef struct M701AiVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*done)(struct M701Ai_s *ai);
} M701AIVTBL;
typedef struct M701Ai_s {
    /* 0x00 */ M701AIVTBL *vtbl;
    /* 0x04 */ M701PCHR *chr;
    /* 0x08 */ s32 level; /* skill, index into m702_lbl_1_data_10 (hit distances) */
    /* 0x0C */ M701DELEGATE cb;
    /* 0x18 */ s32 target; /* player index of the row to walk to, -1 = none */
    /* 0x1C */ s32 timer; /* frames until the next retarget */
} M701AI;
struct M701Tmr_s *m702_fn_1_84C(struct M701Tmr_s *thisP, void *chr);
typedef struct M701CbObj_s {
    /* 0x00 */ u8 base[0xC];
    /* 0x0C */ M701DELEGATE cb;
} M701CBOBJ;
struct M701Part_s;
struct M701ListOwner_s;
struct M701ListOwner_s;
struct M701ListOwner_s;
struct M701PartNode_s;
struct M701PartNode_s;
struct M701BufOwner_s *m702_fn_1_2998(struct M701BufOwner_s *thisP, s16 del);
struct M701Backdrop_s *m702_fn_1_35EC(struct M701Backdrop_s *thisP, s16 del);
struct M701Pchr_s *m702_fn_1_3DE0(struct M701Pchr_s *thisP, s32 idx, Vec *pos);
struct M701Pair_s;
struct M701Flake_s;
struct M701Flake_s *m702_fn_1_71A4(struct M701Flake_s *thisP, Vec *pos);
struct M701Flakes_s;
struct M701Capture_s;
struct M701Capture_s *m702_fn_1_98A0(struct M701Capture_s *thisP, s16 del);
struct M701Flakes_s *m702_fn_1_A200(struct M701Flakes_s *thisP, s16 del);
typedef u8 (*M701CMP)(f32 *, f32 *);
asm void EvCall(void *obj, void *arg, struct M701Ptmf_s *mp);
typedef void (*VoidFunc)(void);
void RunStaticInit(const VoidFunc *list);
void fn_1_23310(void);
OSPriority ThreadCurrentPriority(void);
THREADOBJ *fn_1_23338(THREADOBJ *obj, s32 stackSize);
THREADOBJ *fn_1_233B4(); /* s32 a0, s32 a1 */
u8 ThreadIsTerminated(THREADOBJ *obj);
s32 ThreadResume(THREADOBJ *obj, s32 arg);
s32 ThreadYield(THREADOBJ *obj, s32 arg);
void *ThreadEntry(void *arg);
void *fn_1_235A0(void *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
void *fn_1_23628(void *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_236A4(void *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
s32 fn_1_23768(); /* void *a0, s32 a1 */
s32 fn_1_23880(); /* s32 a0 */
s32 fn_1_23920(); /* void *a0, s32 a1 */
void fn_1_23994(u32 *stack, s32 words);
MGTIMER **fn_1_239E0(MGTIMER **t, s32 kind);
MGTIMER **fn_1_23A78(); /* s32 a0, s32 a1 */
void fn_1_23ACC(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime);
s32 fn_1_23B14(MGTIMER **t);
void fn_1_23B44(MGTIMER **t, f32 x, f32 y);
void fn_1_23B84(MGTIMER **t, s32 xIdx, s32 yIdx);
void fn_1_23C34(MGTIMER **t, f32 *x, f32 *y);
void fn_1_23C74(MGTIMER **t, s32 onType);
void fn_1_23CF8(MGTIMER **t);
void fn_1_23D28(MGTIMER **t);
void fn_1_23D54(MGTIMER **t);
void fn_1_23D84(MGTIMER **t);
u8 fn_1_23DC0(MGTIMER **t);
void fn_1_23E00(MGTIMER **t, s32 recordTime);
void fn_1_23E4C(MGTIMER **t, u8 r, u8 g, u8 b);

/* Particle: position at +0, velocity at +0xC. Steps one frame with a random velocity jitter, returns 1 once it is
   farther than bss_30 from (0, bss_30 + bss_34, 0). */
typedef struct M701Part_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ f32 scale;
} M701PART;

/* Marker owner: base object at +0 (vtbl +8, second vtbl +0x14), hook at +0x10, list at +0x18. */
typedef struct M701ListOwner_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ M701LIST list;
} M701LISTOWNER;

/* Screen-capture effect (0x4C bytes): list-owner base, 640x480 texture buffer + GX texture object, a sprite, and the
   overlay object built by m702_fn_1_79E8. */
typedef struct M701Capture_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ M701VEC buf; /* texture buffer */
    /* 0x24 */ GXTexObj tex;
    /* 0x44 */ ANIMDATA *anim;
    /* 0x48 */ f32 f48;
} M701CAPTURE;

/* Screen-capture buffer: a byte vector plus the GX texture object that points at it. */
typedef struct M701CapBuf_s {
    /* 0x00 */ M701VEC buf;
    /* 0x0C */ GXTexObj tex;
} M701CAPBUF; /* size 0x2C */

/* Falling particle (0x2C bytes). */
typedef struct M701Flake_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 f0C;
    /* 0x10 */ Vec pos2;
    /* 0x1C */ Vec d;
    /* 0x28 */ f32 phase;
} M701FLAKE;

/* Particle effect (0xAC bytes): 720 flakes plus two low-resolution capture textures. */
typedef struct M701Flakes_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ s32 s18;
    /* 0x1C */ M701RAMP ramp;
    /* 0x30 */ s32 frames;
    /* 0x34 */ s32 s34;
    /* 0x38 */ f32 f38;
    /* 0x3C */ f32 f3C;
    /* 0x40 */ f32 f40;
    /* 0x44 */ f32 f44;
    /* 0x48 */ M701VEC flakes; /* vector of M701FLAKE * */
    /* 0x54 */ M701CAPBUF capA;
    /* 0x80 */ M701CAPBUF capB;
} M701FLAKES;
/* Particle node: intrusive list links, then the particle. */
typedef struct M701PartNode_s {
    /* 0x00 */ struct M701PartNode_s *prev;
    /* 0x04 */ struct M701PartNode_s *next;
    /* 0x08 */ M701PART part;
} M701PARTNODE;
typedef M701LIST M701PARTLIST;

/* Owner of a heap buffer at +4. */
typedef struct M701BufOwner_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ void *buf;
} M701BUFOWNER;

/* Holder of a model record pointer: kills the model, then frees the record and optionally itself. */
typedef struct M701ModelHolder_s {
    M701MODELREC *mdl;
} M701MODELHOLDER;

/* Backdrop object (singleton bss_40): three models whose handles are held by smart-pointer-like holders. */
typedef struct M701Backdrop_s {
    /* 0x00 */ M701OBJ base;
    /* 0x10 */ M701MODELHOLDER mdl[3];
    /* 0x1C */ u8 pad1C[0xC];
} M701BACKDROP; /* size 0x28 */

#define BD_NEWMODEL(slot, num, p, nw, old)                        p = OpNew(2);                                                 if (p != 0) {                                                     p = fn_1_1F1A0(p, num);                                   }                                                             nw = p;                                                       if (thisP->mdl[slot].mdl != nw) {                                  old = thisP->mdl[slot].mdl;                                    if (old != 0) {                                                   if (old != 0) {                                                   fn_1_1F604(old, -1);                                      }                                                             OpDelete(old);                                            }                                                             thisP->mdl[slot].mdl = nw;                                 }

extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

/* Calls f->fn(a, b) for every unordered pair of elements of the pointer vector (a before b). */
typedef struct M701Pair_s {
    void (*fn)(void *a, void *b);
} M701PAIRFN;

#define M701_SWAP(a, b)      \
    {                        \
        f32 *swapTmp = *(a); \
        *(a) = *(b);         \
        *(b) = swapTmp;      \
    }
#define SPR_PAR(n) SprParentOf(n)
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M701Bind_s {
    /* 0x0 */ u8 (*fn)(M701MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M701BIND;

/* Frees a subtree of the event map (post order); the nested set tree is freed in place. */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_17FB8((SPRCACHE *)s, (SPRNODE *)(c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17FB8((SPRCACHE *)s, (SPRNODE *)(c)->right); \
    } \
    fn_1_1A298(fn_1_17E14(s), &(c)->key); \
    fn_1_1A270(fn_1_17E0C((SPRCACHE *)s), (c), 1);

#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_17E14(s); \
    fn_1_17E0C((SPRCACHE *)s); \
    OpDelete(b);

#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_1A260(s); \
    fn_1_1A25C(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_17644(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17644(m, (c)->right); \
    } \
    fn_1_1A2C4(fn_1_17E20(m), &(c)->pair); \
    fn_1_1A29C(fn_1_17E18((SPRCACHE *)m), (c), 1);

#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_17E20(m); \
    fn_1_16330(&(b)->pair, -1); \
    fn_1_17E18((SPRCACHE *)m); \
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
    fn_1_1A26C(m); \
    if (&(a)->pair != 0) { \
        fn_1_1A10C((SPRCACHE *)&(a)->pair.set, -1); \
    } \
    fn_1_1A268(&m->root); \
    OpDelete(a);
/* The tree erase is a recursive template. Each instantiation uses its own (empty) allocator
 * helper functions: ID = identity, DESTROY = pair destructor, ROOT = &root, DEALLOC(alloc, p, n),
 * FREE4/FREE0 = empty node-free hooks. */
#define SPR_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     if ((c)->left != 0) {         NAME(m, (c)->left);     }     if ((c)->right != 0) {         NAME(m, (c)->right);     }     ID(m);     DESTROY(m, &(c)->pair);     DEALLOC(ROOT(m), (c), 1);

#define SPR_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     if ((b)->left != 0) {         SPRNODE *c = (b)->left;         SPR_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     if ((b)->right != 0) {         SPRNODE *c = (b)->right;         SPR_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     ID(m);     ROOT(m);     OpDelete(b);

#define SPR_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)     if ((a)->left != 0) {         SPRNODE *b = (a)->left;         SPR_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     if ((a)->right != 0) {         SPRNODE *b = (a)->right;         SPR_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     FREE4(m);     FREE0(&m->root);     OpDelete(a);

#define SPR_ERASE(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0)     void NAME(SPRCACHE *m, SPRNODE *n)     {         if (n->left != 0) {             SPRNODE *a = n->left;             SPR_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         if (n->right != 0) {             SPRNODE *a = n->right;             SPR_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         OpDelete(n);     }

/* Same erase template, but the pair destructor takes the (identity) result of ID(m) as its first argument. */
#define SPRX_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     if ((c)->left != 0) {         NAME(m, (c)->left);     }     if ((c)->right != 0) {         NAME(m, (c)->right);     }     DESTROY(ID(m), &(c)->pair);     DEALLOC(ROOT(m), (c), 1);
#define SPRX_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     if ((b)->left != 0) {         SPRNODE *c = (b)->left;         SPRX_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     if ((b)->right != 0) {         SPRNODE *c = (b)->right;         SPRX_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     ID(m);     ROOT(m);     OpDelete(b);
#define SPRX_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)     if ((a)->left != 0) {         SPRNODE *b = (a)->left;         SPRX_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     if ((a)->right != 0) {         SPRNODE *b = (a)->right;         SPRX_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     FREE4(m);     FREE0(&m->root);     OpDelete(a);
#define SPRX_ERASE(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0)     void NAME(SPRCACHE *m, SPRNODE *n)     {         if (n->left != 0) {             SPRNODE *a = n->left;             SPRX_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         if (n->right != 0) {             SPRNODE *a = n->right;             SPRX_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         OpDelete(n);     }

/* Delayed event queue: vector<M701QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M701PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M701QENT *data;
    /* 0xC */ u8 cmp;
} M701PQ;
extern f32 lbl_1_rodata_B60;

#define QENT_COPY(d, s)     (d)->msg.key = (s)->msg.key;     (d)->msg.b = (s)->msg.b;     (d)->msg.c = (s)->msg.c;     (d)->time = (s)->time;
/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s) (t).msg = (s)->msg; (t).time = (s)->time;
/* ---- r1p8 end ---- */

/* ---- r1p9 begin ---- */
extern u8 lbl_1_data_11F1;

/* for_each functor: calls fn(element, arg). */
typedef struct M701Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M701CALLER;

/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_17480((SPRNODE **)&tmp, (SPRCACHE *)&(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M701CALLER f; \
            M701CALLER g; \
            M701CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_16958; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1758C(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_998, (mp)->key); \
        } \
    }

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1A400(fn_1_17E0C((SPRCACHE *)dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_18A0C(dst, (s)->left); \
        fn_1_19184(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_18A0C(dst, (s)->right); \
        fn_1_19184(&c->right->parent, (u32)c); \
    } \
    fn_1_1A3CC(fn_1_17E14(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_19128(c, fn_1_19154(s)); \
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
            fn_1_1B494(lbl_1_data_A09); \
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
        M701FUNCTOR **kp = &p->key; \
        fn_1_17E14(dst); \
        kp = fn_1_1B48C(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_19154(s); \
        fn_1_190FC(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }
#define RB_PAR(n) RbPar(n)
#define RB_RED(n) RbRedBit(n)
#define RB_SETPAR(n, p) RbSetPar(&(n)->parent, (u32)(p))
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
/* ---- r1p11 end ---- */

/* data referenced by ported code */
extern void *lbl_1_bss_30;
extern void *lbl_1_bss_34;


/* Controller input snapshot, filled by the controller's getInput slot each frame (size 0x14). */
typedef struct M701Input_s {
    /* 0x00 */ f32 x; /* stick, -72 .. 72 */
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 mag;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} M701INPUT;
/* Wrapping float range: [min, max), len = max - min, val kept inside (m720/m732/m777/m783 helper). */
typedef struct M701Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M701WRAP;
/* Virtual pad fed to MgPlayerPadSet: a camera-relative steering angle plus stick and button state (size 0x24). */
typedef struct M701VPad_s {
    /* 0x00 */ u16 camBit;
    /* 0x04 */ M701WRAP angle; /* heading in [-pi, pi) */
    /* 0x14 */ f32 stickX; /* -10 .. 10 */
    /* 0x18 */ f32 stickY;
    /* 0x1C */ u32 btnDown;
    /* 0x20 */ u32 btn;
} M701VPAD;
typedef struct M701CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M701Ctrl_s *(*dtor)(struct M701Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*getInput)(struct M701Ctrl_s *ctrl, M701INPUT *in);
    /* 0x10 */ void (*unk10)(void);
} M701CTRLVTBL;
/* Controller base (size 0x48): human (data_11C) and COM (data_F4) derive from it (vtable data_130). */
typedef struct M701Ctrl_s {
    /* 0x00 */ M701CTRLVTBL *vtbl;
    /* 0x04 */ M701INPUT in;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ MGPLAYER *mgp; /* owner->mgp */
    /* 0x20 */ struct M701Player_s *owner;
    /* 0x24 */ M701VPAD vpad;
} M701CTRL;
#pragma cplusplus on
/* C++ view of M701CTRL: the vtable pointer is its first word, the destructor its first virtual. */
class M701CtrlV {
public:
    virtual ~M701CtrlV();
};
#pragma cplusplus reset
/* Human controller (size 0x4C): reads HuPad of its pad. */
typedef struct M701Human_s {
    /* 0x00 */ M701CTRL base;
    /* 0x48 */ s32 padNo;
} M701HUMAN;
/* COM controller (size 0xC4): a state machine in the delegate at +0xB8 steering the virtual pad. */
typedef struct M701Com_s {
    /* 0x00 */ M701CTRL base;
    /* 0x48 */ void *lsn; /* event listener sub-object (vtable data_F4 + 0x14) */
    /* 0x4C */ Vec dir; /* walk direction for the virtual pad */
    /* 0x58 */ s32 padNo;
    /* 0x5C */ s32 gameId; /* player index */
    /* 0x60 */ s32 unk60;
    /* 0x64 */ s32 unk64;
    /* 0x68 */ s32 level; /* GwPlayerConf dif, 0..3 */
    /* 0x6C */ f32 range; /* max distance to an instrument it goes for */
    /* 0x70 */ s32 timer; /* frames */
    /* 0x74 */ f32 delay; /* frames between decisions */
    /* 0x78 */ f32 chance; /* percent chance to go for an instrument */
    /* 0x7C */ u8 boosted; /* late game: range doubled, chance 100 */
    /* 0x80 */ M701LIST list;
    /* 0x8C */ Vec goal;
    /* 0x98 */ u8 pad98[0xC];
    /* 0xA4 */ s32 unkA4[5];
    /* 0xB8 */ M701DELEGATE cb;
} M701COM;
/* One player's record in the game state (size 0x1C). */
typedef struct M701PRec_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 item; /* instrument it is carrying or heading for */
    /* 0x10 */ u32 mask; /* collected instrument bits; 0x11111 = all five */
    /* 0x14 */ f32 unk14;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 hit; /* knocked down */
    /* 0x1A */ u8 done; /* finished (won) */
    /* 0x1B */ u8 iscom;
} M701PREC;
/* One instrument on the field (size 0x30). */
typedef struct M701Item_s {
    /* 0x00 */ u8 taken; /* a COM is going for it */
    /* 0x01 */ u8 grounded;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ s32 kind;
    /* 0x08 */ u32 bit; /* instrument bit added to the mask */
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec prevPos;
    /* 0x24 */ Vec dest; /* landing point */
} M701ITEM;
/* Game state object (size 0x298), singleton in lbl_1_bss_8. */
typedef struct M701State_s {
    /* 0x000 */ M701OBJ base;
    /* 0x010 */ void *lsn;
    /* 0x014 */ M701INTVEC vecA;
    /* 0x020 */ M701PREC rec[4];
    /* 0x090 */ s32 winner;
    /* 0x094 */ s32 winCount;
    /* 0x098 */ u8 ended;
    /* 0x099 */ u8 pad99[3];
    /* 0x09C */ M701INTVEC vecB;
    /* 0x0A8 */ M701ITEM item[10];
    /* 0x288 */ f32 time;
    /* 0x28C */ M701DELEGATE cb;
} M701STATE;

/* Player object (size 0x88, vtable data_6C4): character model, MgPlayer, controller and a state delegate. */
typedef struct M701Player_s {
    /* 0x00 */ M701OBJ base;
    /* 0x10 */ void *lsn; /* event listener sub-object */
    /* 0x14 */ s16 model;
    /* 0x16 */ s16 charNo;
    /* 0x18 */ s32 idx; /* player index 0-3 */
    /* 0x1C */ s32 grp;
    /* 0x20 */ u8 pad20[4];
    /* 0x24 */ s32 unk24;
    /* 0x28 */ u8 pad28[8];
    /* 0x30 */ f32 rotY;
    /* 0x34 */ u8 unk34;
    /* 0x35 */ u8 iscom;
    /* 0x36 */ u8 pad36[2];
    /* 0x38 */ Vec pos;
    /* 0x44 */ Vec unk44;
    /* 0x50 */ u8 pad50[0xC];
    /* 0x5C */ MGPLAYER *mgp;
    /* 0x60 */ M701CTRL *ctrl;
    /* 0x64 */ s32 mot; /* current motion slot, -1 = none */
    /* 0x68 */ M701S16VEC motions;
    /* 0x74 */ u8 unk74;
    /* 0x75 */ u8 pad75[3];
    /* 0x78 */ s32 counter;
    /* 0x7C */ M701DELEGATE cb;
} M701PLAYER;
#define M701_SET_CB(dst, src)          \
    do {                               \
        M701DELEGATE cbTmp = (src);    \
        (dst) = cbTmp;                 \
    } while (0)
extern s32 lbl_1_bss_0;
extern f32 lbl_1_bss_4;
extern void *lbl_1_data_F4[10];
extern void *lbl_1_data_11C[5];
extern void *lbl_1_data_130[6];

/* Particle effect object (base vtable data_16C, size 0x38): one Hu3D particle model owned by an engine object. */
typedef struct M701Effect_s {
    /* 0x00 */ M701OBJ base;
    /* 0x10 */ s16 model;
    /* 0x12 */ u8 pad12[6];
    /* 0x18 */ HU3D_PARTICLE *part;
    /* 0x1C */ Vec unk1C;
    /* 0x28 */ u8 unk28;
    /* 0x29 */ u8 pad29[3];
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 frame;
} M701EFFECT;
/* Ring of notes burst (vtable data_154, size 0x90): 36 particles spin out on a ring, 12 rise on a cone, then fade. */
typedef struct M701Ring_s {
    /* 0x00 */ M701EFFECT eff;
    /* 0x38 */ u8 pad38[0x30];
    /* 0x68 */ M701DELEGATE cb;
    /* 0x74 */ f32 time; /* seconds */
    /* 0x78 */ f32 life; /* seconds until the particles start to fade out */
    /* 0x7C */ s32 unk7C;
    /* 0x80 */ s32 count; /* live particles; the effect deletes itself at 0 */
    /* 0x84 */ s32 colorIdx; /* 1-5, row of lbl_1_rodata_128 */
    /* 0x88 */ s32 mode; /* 0 = coloured ring, else white */
    /* 0x8C */ u8 fading;
} M701RING;
extern void *lbl_1_data_154[6];
extern void *lbl_1_data_16C[7];
extern s32 lbl_1_bss_18;
extern f32 lbl_1_bss_1C;

/* Sprite animation bank (size 0xC, singleton lbl_1_bss_20): the six effect animations of rodata_1B0. */
typedef struct M701AnimBank_s {
    /* 0x0 */ M701INTVEC anims; /* ANIMDATA * */
} M701ANIMBANK;
/* Stage holder (size 0x18, singleton lbl_1_bss_3C): two vectors; b holds the four stage models. */
typedef struct M701Stage_s {
    /* 0x00 */ M701INTVEC a;
    /* 0x0C */ M701INTVEC b; /* M701MODELREC * */
} M701STAGE;
extern M701ANIMBANK *lbl_1_bss_20;
extern s32 lbl_1_bss_28;
extern f32 lbl_1_bss_2C;

/* Falling instrument (size 0x98; base vtable data_294, instrument vtable data_270): a model that drops from the sky
   along vel, with a one-particle glow; touching it adds its bit to the player's mask. */
typedef struct M701Note_s {
    /* 0x00 */ M701OBJ base;
    /* 0x10 */ void *lsn; /* event listener sub-object */
    /* 0x14 */ M701MODELREC *mdl;
    /* 0x18 */ Vec prevPos;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec vel; /* normalised fall direction */
    /* 0x3C */ f32 speed;
    /* 0x40 */ s32 waitAir; /* frames before respawning when it fell off the stage */
    /* 0x44 */ s32 waitGround; /* frames on the ground before falling again */
    /* 0x48 */ f32 radius; /* pick-up radius (plus 60) */
    /* 0x4C */ f32 alpha;
    /* 0x50 */ f32 startY;
    /* 0x54 */ Vec ground; /* landing point, y raised by 50 */
    /* 0x60 */ s32 kind; /* instrument 1-5 */
    /* 0x64 */ s32 slot; /* 0-9 */
    /* 0x68 */ u8 catchable;
    /* 0x69 */ u8 unk69;
    /* 0x6A */ u8 grounded; /* a ground polygon is under it */
    /* 0x6B */ u8 pad6B;
    /* 0x6C */ s16 glow; /* particle model */
    /* 0x70 */ ANIMDATA *glowAnim;
    /* 0x74 */ HU3D_PARTICLE *glowPart;
    /* 0x78 */ s32 blink; /* glow alpha direction */
    /* 0x7C */ M701DELEGATE cb;
    /* 0x88 */ M701INTVEC vec;
    /* 0x94 */ u32 bit;
} M701NOTE;
M701NOTE *fn_1_6F64(M701NOTE *thisP, s32 slot, s32 kind, u32 bit);
extern void *lbl_1_data_270[9];
extern void *lbl_1_data_294[9];
extern s32 lbl_1_bss_40;
extern f32 lbl_1_bss_44;
extern s32 lbl_1_bss_48;
extern s32 lbl_1_bss_4C;
extern s32 lbl_1_bss_50;
extern f32 lbl_1_bss_54;

extern M701STATE *fn_1_7D80(M701STATE *thisP);
extern void *lbl_1_data_2B8[16];
extern void *lbl_1_data_31C[9];
extern void *lbl_1_data_398[4];
extern s32 lbl_1_bss_60;
extern s32 lbl_1_bss_64;
extern s32 lbl_1_bss_68;
extern s32 lbl_1_bss_6C;
extern f32 lbl_1_bss_70;
extern s32 lbl_1_bss_78;
extern f32 lbl_1_bss_7C;
extern s32 lbl_1_bss_80;
extern f32 lbl_1_bss_84;
extern s32 lbl_1_bss_98;
extern f32 lbl_1_bss_9C;
extern void *lbl_1_bss_34;
extern M701MODELREC *lbl_1_bss_38;
/* Model holder object (type 4, vtable data_398). */
typedef struct M701ModelObj_s {
    /* 0x00 */ M701OBJ base;
    /* 0x10 */ M701MODELREC *mdl;
    /* 0x14 */ M701DELEGATE cb;
} M701MODELOBJ;

/* Hsf object node as returned by fn_1_1FC78: position at +0x1C, rotation at +0x28. */
typedef struct M701Joint_s {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec rot;
} M701JOINT;
/* Instrument pad base (size 0x34, vtable data_610 over base data_64C): plays when a player steps on it.
   Main vtable: +0x08 dtor, +0x0C update, +0x30 demo, +0x34 check, +0x38 message, +0x3C debug draw. */
typedef struct M701Pad_s {
    /* 0x00 */ M701OBJ base;
    /* 0x10 */ M701HOOK hook;
    /* 0x18 */ void *lsn;
    /* 0x1C */ u8 touched[4]; /* per player: already standing on it */
    /* 0x20 */ M701MODELREC mdl;
    /* 0x22 */ u8 pad22[2];
    /* 0x24 */ M701DELEGATE cb; /* per-frame action: demo (vtbl +0x30) or check (vtbl +0x34) */
    /* 0x30 */ u8 active; /* message 3: game running */
    /* 0x31 */ u8 pad31[3];
} M701PAD;
/* Xylophone bar (size 0x5C, vtable data_5D0). */
typedef struct M701Mokkin_s {
    /* 0x00 */ M701PAD pad;
    /* 0x34 */ Vec pos;
    /* 0x40 */ f32 rotY; /* degrees */
    /* 0x44 */ s32 idx; /* bar 0-11 */
    /* 0x48 */ f32 time; /* demo clock, seconds */
    /* 0x4C */ s32 step; /* next demo note */
    /* 0x50 */ M701DELEGATE cb2; /* set but never invoked */
} M701MOKKIN;
/* Drum (size 0x48, vtable data_590). */
typedef struct M701Drum_s {
    /* 0x00 */ M701PAD pad;
    /* 0x34 */ Vec pos;
    /* 0x40 */ f32 radius;
    /* 0x44 */ s32 idx; /* 0-1 */
} M701DRUM;
/* Piano (size 0x154, vtable data_550): eleven keys. */
typedef struct M701Piano_s {
    /* 0x000 */ M701PAD pad;
    /* 0x034 */ M701JOINT *key[11];
    /* 0x060 */ Vec pos[11];
    /* 0x0E4 */ f32 rotY[11];
    /* 0x110 */ s32 up[11]; /* 1 = released (key rises), 0 = held (key sinks) */
    /* 0x13C */ u8 pad13C[11];
    /* 0x147 */ u8 pressed[11];
    /* 0x152 */ u8 pad152[2];
} M701PIANO;
extern s32 lbl_1_bss_A0;
extern f32 lbl_1_bss_A4;
extern void *lbl_1_data_550[16];
extern void *lbl_1_data_590[16];
extern void *lbl_1_data_5D0[16];
extern void *lbl_1_data_610[15];

extern s32 lbl_1_bss_BC;
extern s32 lbl_1_bss_C0;
extern void *lbl_1_data_6C4[9];

/* Camera object (size 0x9C, vtable data_794): intro camera motion, then fixed views. */
typedef struct M701CamObj_s {
    /* 0x00 */ M701OBJ base;
    /* 0x10 */ void *lsn;
    /* 0x14 */ M701LOOK look; /* applied to camera bit 1 every frame */
    /* 0x38 */ u8 pad38[0x24];
    /* 0x5C */ M701LOOKEX look2;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ s32 camModel; /* Hu3D camera-motion model, -1 = none */
    /* 0x8C */ u8 pad8C[4];
    /* 0x90 */ M701DELEGATE cb;
} M701CAMOBJ;
/* Game timer (size 0xC, singleton lbl_1_bss_34): listener + MgTimer. */
typedef struct M701TimerObj_s {
    /* 0x0 */ void *lsn; /* vtable data_7C8 */
    /* 0x4 */ MGTIMER *timer;
    /* 0x8 */ u8 started;
} M701TIMEROBJ;
/* Score box object of extra.c; only the vtable is used here (slot 2 = dtor). */
typedef struct M701ScoreBox_s {
    /* 0x0 */ void **vtbl;
} M701SCOREBOX;
#pragma cplusplus on
/* C++ view of M701SCOREBOX: its destructor is its first virtual. */
class M701ScoreBoxV {
public:
    virtual ~M701ScoreBoxV();
};
#pragma cplusplus reset
/* One player's HUD entry (size 0x1C): score box with face, and a sprite group of the five instrument icons. */
typedef struct M701HudEnt_s {
    /* 0x00 */ M701SCOREBOX *box;
    /* 0x04 */ s16 grp; /* members 1-5: dim icons, 6-10: lit icons */
    /* 0x08 */ s32 charNo;
    /* 0x0C */ s32 idx;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ f32 x;
    /* 0x18 */ f32 y;
} M701HUDENT;
/* HUD (size 0x74, singleton lbl_1_bss_30, vtable data_7B8). */
typedef struct M701Hud_s {
    /* 0x00 */ void *lsn;
    /* 0x04 */ M701HUDENT ent[4];
} M701HUD;
extern s32 lbl_1_bss_A8;
extern f32 lbl_1_bss_AC;
extern s32 lbl_1_bss_B0;
extern s32 lbl_1_bss_B4;
extern s32 lbl_1_bss_B8;
extern s32 lbl_1_bss_C8;
extern f32 lbl_1_bss_CC;
extern s32 lbl_1_bss_D0;
extern f32 lbl_1_bss_D4;
extern void *lbl_1_data_794[9];
extern void *lbl_1_data_7B8[4];
extern void *lbl_1_data_7C8[4];
extern void __construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
M701SCOREBOX *fn_1_229D0(M701SCOREBOX *thisP, s32 n, s32 unused, s32 charNo);
f32 fn_1_22C64(M701SCOREBOX *thisP);
f32 fn_1_22C6C(M701SCOREBOX *thisP);
void fn_1_22E00(M701SCOREBOX *thisP, f32 x, f32 y);
void fn_1_231B8(M701SCOREBOX *thisP, s32 color);
void fn_1_231F8(M701SCOREBOX *thisP, f32 level);

/* Generic post-order subtree free of the engine's red-black trees (std::_Tree::_Erase).
 * Instantiated per tree type below. */
#define TREE_ERASE3(c) \
    if ((c)->left != 0) { \
        TREE_SELF(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        TREE_SELF(m, (c)->right); \
    } \
    TREE_P(TREE_A(m), &(c)->PAIRF); \
    TREE_D(TREE_R(m), (c), 1);
#define TREE_ERASE2(b) \
    if ((b)->left != 0) { \
        NODE *c = (b)->left; \
        TREE_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        NODE *c = (b)->right; \
        TREE_ERASE3(c) \
    } \
    TREE_A(m); \
    TREE_R(m); \
    OpDelete(b);
#define TREE_ERASE1(a) \
    if ((a)->left != 0) { \
        NODE *b = (a)->left; \
        TREE_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        NODE *b = (a)->right; \
        TREE_ERASE2(b) \
    } \
    TREE_X1(m); \
    TREE_X2(&m->root); \
    OpDelete(a);
#define TREE_ERASE0(n) \
    if ((n)->left != 0) { \
        NODE *a = (n)->left; \
        TREE_ERASE1(a) \
    } \
    if ((n)->right != 0) { \
        NODE *a = (n)->right; \
        TREE_ERASE1(a) \
    } \
    OpDelete(n);

/* Prototypes (address order) */
void fn_1_1E6D8(GAMESHELL *shell, s16 objMax, s32 prio);
void fn_1_DA44(M701HUD *thisP, s32 idx, s32 member);
void fn_1_D824(M701HUD *thisP, s32 idx, s32 charNo);
M701HUD *fn_1_D224(M701HUD *thisP);
u8 fn_1_D128(M701TIMEROBJ *thisP);
M701TIMEROBJ *fn_1_CFC0(M701TIMEROBJ *thisP);
M701CAMOBJ *fn_1_C9E4(M701CAMOBJ *thisP);
M701PLAYER *fn_1_B564(M701PLAYER *thisP, s32 idx);
M701PIANO *fn_1_A744(M701PIANO *thisP, s32 dataNum);
M701DRUM *fn_1_9F54(M701DRUM *thisP, s32 idx, s32 dataNum);
M701MOKKIN *fn_1_9410(M701MOKKIN *thisP, s32 idx, s32 dataNum);
M701NOTE *fn_1_6F64(M701NOTE *thisP, s32 slot, s32 kind, u32 bit);
void fn_1_0(M701CTRL *thisP);
M701HUMAN *fn_1_70(M701HUMAN *thisP, M701PLAYER *owner);
void fn_1_10C(M701HUMAN *thisP, M701INPUT *in);
M701COM *fn_1_394(M701COM *thisP, M701PLAYER *owner, s32 gameId, s32 level);
typedef struct M753ListNode_s {
    /* 0x0 */ struct M753ListNode_s *prev;
    /* 0x4 */ struct M753ListNode_s *next;
} M753LISTNODE;

typedef struct M753List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M753LISTNODE head;
} M753LIST;

void * fn_1_5F4(M753LIST *thisP, s16 del);
M701LIST *fn_1_68C(M701LIST *thisP, s16 del);
void fn_1_71C(M701COM *thisP, M701INPUT *in);
void fn_1_768(M701COM *thisP);
void fn_1_794(M701COM *thisP);
void fn_1_85C(void);
void fn_1_860(void);
void fn_1_864(void);
void fn_1_868(M701COM *thisP);
void fn_1_8E8(M701COM *thisP);
void fn_1_D40(M701COM *thisP);
void fn_1_1158(M701COM *thisP);
void fn_1_182C(M701COM *thisP);
u8 fn_1_1E4C(M701COM *thisP);
void fn_1_2130(M701COM *thisP, M701MSG *msg);
void fn_1_2144(M701COM *thisP);
M701COM *fn_1_21D4(M701COM *thisP, s16 del);
M701CTRL *fn_1_22C8(M701CTRL *thisP, s16 del);
void fn_1_232C(void);
M701HUMAN *fn_1_2330(M701HUMAN *thisP, s16 del);
M701LIST *fn_1_23A8(M701LIST *thisP, s16 del);
void fn_1_2430(M701LISTNODE **out, M701LIST *list, M701LISTNODE **first, M701LISTNODE **last);
void fn_1_250C(M701LIST *list);
void fn_1_2540(void);
f64 fn_1_2658(f64 sec);
f32 SecToFramesF32(f32 sec);
s32 SecToFrames(s32 sec);
asm void fn_1_2688(void);
asm void fn_1_2690(void);
M701EFFECT *fn_1_2698(M701EFFECT *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt);
M701EFFECT *fn_1_279C(M701EFFECT *thisP, s16 del);
void fn_1_2814(void);
void fn_1_2818(void);
M701RING *fn_1_281C(M701RING *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt, s32 layer, s32 unk7C, f32 life, s32 colorIdx, s32 mode);
void fn_1_2AF4(M701RING *thisP, HU3D_PARTICLE_DATA *p, s16 model, s32 idx, s32 colorIdx);
M701RING *fn_1_2EA0(M701RING *thisP, s16 del);
void fn_1_2F2C(M701RING *thisP);
void fn_1_2FFC(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);
void fn_1_3058(M701RING *thisP, HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx);
void fn_1_3104(M701RING *thisP, HU3D_PARTICLE_DATA *p);
void fn_1_32AC(M701RING *thisP, HU3D_PARTICLE_DATA *p);
void fn_1_34EC(void);
void fn_1_34F0(void);
void fn_1_34F4(void);
void fn_1_34F8(void);
ANIMDATA *fn_1_3540(s32 dataNum);
M701ANIMBANK *fn_1_358C(M701ANIMBANK *thisP);
M701INTVEC *fn_1_3668(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_36FC(M701INTVEC *thisP, s16 del);
M701ANIMBANK *fn_1_3788(M701ANIMBANK *thisP, s16 del);
void fn_1_383C(M701ANIMBANK *bank, Vec *pos, s32 maxCnt, s32 layer, s32 unk7C, f32 life, s32 colorIdx, s32 mode);
M701INTVEC *fn_1_38EC(M701INTVEC *thisP, s16 del);
void VecInsert(M701INTVEC *vec, s32 *pos, u32 n, s32 *val);
GAMESHELL *fn_1_3D28(GAMESHELL *thisP, s16 del);
ANIMDATA *fn_1_3D84(s32 dataNum);
M701STAGE *fn_1_3DC8(M701STAGE *thisP);
M701INTVEC *fn_1_3E40(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_3ED4(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_3F60(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_3FF4(M701INTVEC *thisP, s16 del);
M701STAGE *fn_1_4080(M701STAGE *thisP, s16 del);
void fn_1_4168(M701STAGE *thisP);
void fn_1_41AC(M701STAGE *thisP);
void fn_1_45CC(M701STAGE *thisP);
void fn_1_4630(M701STAGE *thisP);
void fn_1_4674(M701STAGE *thisP);
void fn_1_47A0(M701STAGE *thisP);
void fn_1_480C(M701STAGE *thisP);
void fn_1_4904(void);
GAMESHELL *fn_1_494C(GAMESHELL *thisP, s16 del);
ANIMDATA *fn_1_49A8(s32 dataNum);
M701NOTE *fn_1_49F4(M701NOTE *thisP, s32 dataNum, s32 kind, u32 bit);
M701INTVEC *fn_1_4F0C(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_4FA0(M701INTVEC *thisP, s16 del);
M701NOTE *fn_1_502C(M701NOTE *thisP, s16 del);
void fn_1_512C(register M701NOTE *thisP);
void fn_1_5198(void);
void fn_1_519C(M701NOTE *thisP);
void fn_1_529C(M701NOTE *thisP);
void fn_1_54C4(M701NOTE *thisP);
void fn_1_55D8(M701NOTE *thisP);
void fn_1_580C(M701NOTE *thisP);
void fn_1_5B68(M701NOTE *thisP, M701MSG *msg);
s32 fn_1_63C0(M701NOTE *thisP);
void fn_1_6A50(M701NOTE *thisP);
f32 fn_1_6DDC(M701NOTE *thisP, Vec *start, Vec *end);
Vec fn_1_6E6C(M701NOTE *thisP, Vec pos);
M701NOTE *fn_1_739C(M701NOTE *thisP, s16 del);
M701MODELHOLDER *fn_1_74C0(M701MODELHOLDER *thisP, s16 del);
void fn_1_753C(void);
asm void fn_1_75D0(void);
asm void fn_1_75D8(void);
asm void fn_1_75E0(void);
M701GAMEOBJ *fn_1_75E8(M701GAMEOBJ *thisP);
M701GAMEOBJ *fn_1_76FC(M701GAMEOBJ *thisP, s16 del);
void fn_1_77E4(M701GAMEOBJ *thisP, OMOBJMAN *objMan);
void fn_1_7894(M701GAMEOBJ *thisP);
void fn_1_78D0(M701GAMEOBJ *game);
u8 fn_1_7B7C(M701GAMEOBJ *game);
void fn_1_7C50(void);
void fn_1_7C54(void);
M701WORLD **fn_1_7C58(M701WORLD **thisP, s16 del);
void fn_1_7CE4(void);
asm void Game_RunThunk(void);
asm void Game_dtorThunk(void);
asm void fn_1_7D70(void);
asm void fn_1_7D78(void);
M701STATE *fn_1_7D80(M701STATE *thisP);
M701INTVEC *fn_1_7EC4(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_7F58(M701INTVEC *thisP, s16 del);
M701STATE *fn_1_7FE4(M701STATE *thisP, s16 del);
void fn_1_8110(register M701STATE *thisP);
void fn_1_8168(M701STATE *thisP);
M701INTVEC *fn_1_82BC(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_8350(M701INTVEC *thisP, s16 del);
void fn_1_83DC(M701STATE *thisP);
void fn_1_8558(M701STATE *thisP);
void fn_1_8644(M701STATE *thisP);
M701PLAYER *fn_1_8914(M701STATE *thisP, s32 idx);
void fn_1_8958(void);
void fn_1_895C(void);
void fn_1_8960(M701STATE *thisP);
void fn_1_8A70(M701STATE *thisP);
void fn_1_8A90(M701STATE *thisP, M701MSG *msg);
s32 *fn_1_8AEC(M701INTVEC *vec, u32 idx);
void fn_1_8B64(void);
void *fn_1_8BAC(void *thisP, s16 del);
asm void fn_1_8C08(void);
asm void fn_1_8C10(void);
M701MODELOBJ *fn_1_8C18(M701MODELOBJ *thisP, M701MODELREC *src);
M701MODELOBJ *fn_1_8C90(M701MODELOBJ *thisP, s16 del);
asm void fn_1_8CF4(register M701MODELOBJ *thisP);
void fn_1_8D2C(void);
void fn_1_8D30(void);
void fn_1_8D34(void);
void ObjectSetup(void);
void fn_1_8DD4(void);
M701MODELREC *fn_1_8E54(M701MODELREC *thisP);
M701MODELREC *fn_1_8EB4(M701MODELREC *r, s16 del);
M701MODELREC *fn_1_8F14(M701MODELREC *thisP, s16 del);
GAMESHELL *fn_1_8F94(GAMESHELL *thisP, s16 del);
void fn_1_8FF0(void);
M701PAD *fn_1_9038(M701PAD *thisP, s32 dataNum);
void fn_1_91DC(M701PAD *thisP, s32 i, s32 unused, s32 n);
void fn_1_92CC(M701PAD *thisP, s32 i);
void fn_1_92DC(register M701PAD *thisP);
void fn_1_9324(M701PAD *thisP);
void fn_1_9358(M701PAD *thisP, M701MSG *msg);
M701MOKKIN *fn_1_9718(M701MOKKIN *thisP, s16 del);
void fn_1_9830(void);
void fn_1_9834(M701MOKKIN *thisP);
void fn_1_99C8(M701MOKKIN *thisP);
void fn_1_9C44(M701MOKKIN *thisP, Mtx view);
M701DRUM *fn_1_A1D4(M701DRUM *thisP, s16 del);
void fn_1_A2EC(M701DRUM *thisP);
void fn_1_A4B0(M701DRUM *thisP, Mtx view);
M701PIANO *fn_1_AA74(M701PIANO *thisP, s16 del);
void fn_1_AB8C(M701PIANO *thisP);
void fn_1_AE88(M701PIANO *thisP);
void fn_1_AFF0(M701PIANO *thisP, Mtx view);
M701LISTOWNER *fn_1_B348(M701LISTOWNER *thisP, s16 del);
void fn_1_B3C8(void);
M701PAD *fn_1_B3CC(M701PAD *thisP, s16 del);
void fn_1_B4B0(void);
void fn_1_B4B4(void);
asm void fn_1_B4FC(void);
asm void fn_1_B504(void);
asm void fn_1_B50C(void);
asm void fn_1_B514(void);
asm void fn_1_B51C(void);
asm void fn_1_B524(void);
asm void fn_1_B52C(void);
asm void fn_1_B534(void);
asm void fn_1_B53C(void);
asm void fn_1_B544(void);
asm void fn_1_B54C(void);
asm void fn_1_B554(void);
asm void fn_1_B55C(void);
M701PLAYER *fn_1_B964(M701PLAYER *thisP, s16 del);
M701CTRL *fn_1_BA70(M701PLAYER *thisP, s32 idx);
s32 fn_1_BB3C(COL_NARROW_PARAM *self, COL_NARROW_PARAM *other);
void fn_1_BBB0(M701PLAYER *thisP);
void fn_1_BC10(void);
void fn_1_BC14(void);
void fn_1_BC18(void);
void fn_1_BC1C(void);
void fn_1_BC20(void);
void fn_1_BC24(M701PLAYER *thisP);
void fn_1_BC8C(M701PLAYER *thisP, M701MSG *msg);
void fn_1_BDCC(M701PLAYER *thisP);
void fn_1_C180(M701PLAYER *thisP, u32 mot, u8 force, u8 loop, f32 shift);
void fn_1_C26C(M701PLAYER *thisP, u32 dataNum);
M701INTVEC *fn_1_C2E0(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_C374(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_C400(M701INTVEC *thisP, s16 del);
u16 *fn_1_C484(M701S16VEC *v, u32 i);
void fn_1_C4FC(M701S16VEC *v, u16 *pos, u32 n, u16 *val);
void fn_1_C8AC(void);
M701CTRLHOLDER *fn_1_C958(M701CTRLHOLDER *thisP, s16 del);
asm void fn_1_C9D4(void);
asm void fn_1_C9DC(void);
M701CAMOBJ *fn_1_CB14(M701CAMOBJ *thisP, s16 del);
void fn_1_CB94(register M701CAMOBJ *thisP);
void fn_1_CBD8(void);
void fn_1_CBDC(M701CAMOBJ *thisP);
void fn_1_CC20(M701CAMOBJ *thisP);
void fn_1_CCF4(void);
void fn_1_CCF8(M701CAMOBJ *thisP);
void fn_1_CD6C(M701CAMOBJ *thisP, M701MSG *msg);
void fn_1_CEEC(void);
void fn_1_CEF0(M701CAMOBJ *thisP);
void fn_1_CF24(void);
asm void fn_1_CF6C(void);
asm void fn_1_CF74(void);
ANIMDATA *fn_1_CF7C(s32 dataNum);
M701TIMEROBJ *fn_1_D044(M701TIMEROBJ *thisP, s16 del);
void fn_1_D0D0(void);
void fn_1_D0D4(M701TIMEROBJ *thisP);
void fn_1_D184(M701TIMEROBJ *thisP, M701MSG *msg);
M701HUDENT *fn_1_D6C4(M701HUDENT *thisP, s16 del);
M701HUDENT *fn_1_D748(M701HUDENT *thisP);
M701HUD *fn_1_D754(M701HUD *thisP, s16 del);
void fn_1_D990(M701HUD *thisP);
void fn_1_D9B8(M701HUD *thisP, M701MSG *msg);
void fn_1_DAD0(M701HUD *thisP);
GAMESHELL *fn_1_DAD4(GAMESHELL *thisP, s16 del);
GAMESHELL *fn_1_DB30(GAMESHELL *thisP, s16 del);
void fn_1_DB8C(void);
M701CTRLHOLDER *fn_1_DBD4(M701CTRLHOLDER *thisP, s16 del);
HU3D_CAMERA *fn_1_DC50(u16 mask);
M701SNDVIEW *fn_1_DCB4(u16 mask);
f32 fn_1_DD18(Vec *pos, Vec *out, HU3D_CAMERA *cam, M701SNDVIEW *view);
s32 fn_1_DE6C(f32 dist);
s16 fn_1_DF60(f32 *x, s32 *range);
s32 fn_1_E050(s32 id);
void fn_1_E078(s32 id);
void fn_1_E0A0(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_E0CC(void);
void fn_1_E0D0(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_E130(s32 layout);
s32 fn_1_E558(u16 mask, Vec *pos);
s16 fn_1_E6DC(u16 mask, Vec *pos);
void fn_1_E974(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_ED54(u16 mask, s32 id, Vec *pos);
void fn_1_F014(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_F2DC(u16 mask, s32 id, Vec *pos);
void fn_1_F6D4(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_FAD4(u16 mask, s32 id, Vec *pos);
void fn_1_FDA4(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_10064(u16 mask, s32 id, Vec *pos);
void fn_1_10204(u16 mask, s32 charNo, Vec *pos);
void fn_1_1039C(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_107E8(s32 id, s16 pitch);
void fn_1_10820(void);
SPRCACHE *fn_1_108A0(SPRCACHE *m, s16 del);
void fn_1_10924(void);
ANIMDATA *fn_1_109C0(s32 id);
void fn_1_10A80(void);
void fn_1_10B00(void);
void fn_1_10B9C(s32 *ids, s32 count);
ANIMDATA *fn_1_10C8C(s32 id);
void fn_1_10D68(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_10EB0(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_10F2C(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_11054(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_11160(SPRCACHE *m, SPRNODE *volatile n);
void *fn_1_115C0(SPRCACHE *m);
void *fn_1_115C8(void *p);
void fn_1_115CC(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1160C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_11774(SPRNODE *x, SPRNODE *root);
void fn_1_11BB4(SPRNODE *x, SPRNODE **root);
void fn_1_11C7C(SPRNODE *x, SPRNODE **root);
GAMESHELL *fn_1_11D44(GAMESHELL *thisP, s16 del);
void fn_1_11DA0(void *p);
void fn_1_11DA4(void *p);
void fn_1_11DA8(void *alloc, void *p, s32 n);
void fn_1_11DD0(void *a, void *pair);
void *fn_1_11DD4(s32 size);
void fn_1_11E58(void);
asm s32 fn_1_11F24(M701DELEGATE *m);
asm s32 fn_1_11F54(M701DELEGATE *a, M701DELEGATE *b);
asm void fn_1_11F90(void);
asm void fn_1_11FC4(void);
asm void __ptmf_scall(void);
asm void fn_1_12020(void);
M701DELEGATE *fn_1_12048(s32 adj, M701DELEGATE *src, M701DELEGATE *dst);
void *OpNew(u32 size);
void *fn_1_120EC(u32 size);
void OpDelete(void *ptr);
void fn_1_121D0(void *ptr);
void *fn_1_12234(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_122C8(void *mem, s32 size);
void fn_1_12318(OPHEAP *h, void *p);
void fn_1_123FC(OPHEAP *h, HEAPBLK *blk);
void fn_1_12440(OPHEAP *h, void *base0, s32 size);
void *fn_1_124B8(OPHEAP *h, u32 n);
HEAPBLK *fn_1_12520(OPHEAP *h, s32 size);
M701VPAD *fn_1_12578(M701VPAD *vp, u16 camBit, f32 angle);
void *fn_1_1260C(void *self, s16 del);
void fn_1_12658(M701VPAD *vp, f32 angle);
void fn_1_126C0(M701VPAD *vp, u32 bits);
void fn_1_126D0(M701VPAD *vp, u32 bits);
void fn_1_126E0(M701VPAD *vp);
void fn_1_126F0(M701VPAD *vp);
void fn_1_12700(M701VPAD *vp);
void fn_1_12710(M701VPAD *vp, Vec *dir, f32 rate);
void fn_1_12940(M701VPAD *vp, MGPLAYER *player);
void fn_1_12ADC(M701VPAD *vp);
void fn_1_12B28(M701WRAP *w, f32 t);
f32 fn_1_12B64(M701WRAP *w, f32 d);
void fn_1_12BA0(M701WRAP *w, f32 target, f64 rate);
f32 fn_1_12C14(M701WRAP *w, f32 t);
f32 fn_1_12CB0(M701WRAP *w);
M701WRAP *fn_1_12CB8(M701WRAP *w, f32 a, f32 b, f32 v);
f32 fn_1_12E1C(M701WRAP *w, f32 a, f32 b);
void fn_1_13034(M701LOOK *look, f32 pitch, f32 yaw);
void fn_1_130F8(M701LOOK *look, f32 pitch);
void fn_1_13350(M701LOOK *look, f32 roll);
void fn_1_133BC(M701LOOK *look);
void fn_1_13418(M701LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_134C0(M701LOOK *look, Mtx m);
void fn_1_13514(M701LOOK *look, Vec *v);
void fn_1_1357C(M701LOOK *look, Vec *d);
void fn_1_135D0(void *p);
void fn_1_13664(M701LOOK *look, Vec *pos);
void fn_1_136D0(M701LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_13788(M701CAMENT *e, u16 bit);
void fn_1_137C8(M701CAMENT *e, u16 bit);
void fn_1_13808(M701LOOK *look);
f32 fn_1_13840(M701LOOK *look, void *b, M701VEC *list);
M701SOLVE *fn_1_1390C(M701SOLVE *s, s16 del);
M701INTVEC *fn_1_139D8(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_13A6C(M701INTVEC *thisP, s16 del);
f32 fn_1_13AF8(M701LOOK *look, void *b, void *target);
M701INTVEC *fn_1_13C34(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_13CC8(M701INTVEC *thisP, s16 del);
void fn_1_13D54(M701SOLVE *s, M701LOOK *look, void *b, M701VEC *arr);
s32 fn_1_13DE4(M701SOLVE *s, M701LOOK *look, M701VEC *arr);
void fn_1_13FAC(M701SOLVE *s, void *b);
void fn_1_1414C(M701SOLVE *s);
void fn_1_14424(M701SOLVE *s);
void fn_1_144F8(M701SOLVE *s, void *b);
void fn_1_14808(M701SOLVE *s, M701LOOK *look);
void fn_1_148D0(M701VPORT *v);
void fn_1_14964(M701VPORT *v, u16 bit);
void fn_1_149DC(M701VPORT *v, u16 bit);
void *fn_1_14A34(M701VEC *v, s16 del);
void *fn_1_14A94(M701VEC *v, s16 del);
void fn_1_14AEC(M701VEC *v, u32 n, s32 *valp);
void fn_1_14BE4(M701VEC *v, u32 n);
void fn_1_14D18(M701VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_1530C(M701VEC *v, u32 n);
void fn_1_15530(M701VEC *v);
M701VEC *fn_1_1558C(M701VEC *v, s16 del);
void fn_1_15630(M701LOOK *look, M701POSE *pose);
void fn_1_156D0(M701LOOK *look, M701POSE *pose);
void fn_1_15734(M701LOOK *out, M701POSE *a, M701POSE *b, f32 t);
void fn_1_15844(M701LOOK *out, M701LOOK *a, M701LOOK *b, f32 t);
M701CAMMOTION *fn_1_159B4(M701CAMMOTION *thisP, s32 dataNum, u16 bit);
M701CAMMOTION *fn_1_15A4C(M701CAMMOTION *thisP, s16 del);
void fn_1_15ADC(M701CAMMOTION *thisP, u16 bit);
void fn_1_15B68(M701CAMMOTION *thisP, u16 bit);
void fn_1_15BC4(M701CAMMOTION *thisP);
s32 fn_1_15C18(M701CAMMOTION *thisP);
f32 fn_1_15C4C(M701CAMMOTION *thisP);
void fn_1_15CC4(M701CAMMOTION *thisP);
asm void fn_1_15D24(void);
asm void fn_1_15D2C(void);
M701MODELREC *fn_1_15D34(M701MODELREC *thisP, s16 del);
void fn_1_15D8C(void);
void fn_1_15D90(void);
void *fn_1_15D94(void *p);
void fn_1_15DF8(void);
void fn_1_15DFC(M701LOOK *dst, M701LOOK *src);
typedef struct M702Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M702VEC;

typedef struct M702EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M702VEC queue; /* heap of M702QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M702EVHUB;

void * fn_1_15E5C(M702EVHUB *p);
void *fn_1_15F14(void *p, s16 del);
void *fn_1_15F7C(M701VEC *v, s16 del);
void *fn_1_15FDC(M701VEC *v, s16 del);
SPRCACHE *fn_1_16034(SPRCACHE *m, s16 del);
u8 *fn_1_160B8(u8 *p, s16 del);
void fn_1_16184(EVMAP *m, s32 key, M701FUNCTOR *f);
EVPAIR *fn_1_16330(EVPAIR *p, s16 del);
EVPAIR *fn_1_163C4(EVPAIR *p, s16 del);
void fn_1_16458(EVMAP *m, M701FUNCTOR *f);
void *fn_1_164E8(void *self);
void *fn_1_165BC(void *self, s16 del);
void EngineUpdateA(void);
void fn_1_16790(M701EVHUB *hub, M701EVMSG *msg);
s32 fn_1_16958(M701FUNCTOR *f, void *arg);
void fn_1_16998(M701EVMSG *msg, f32 delay);
void fn_1_16C14(void *p);
void *fn_1_16C30(void *p, s16 del);
void fn_1_16D1C(void *f, s32 key);
void fn_1_16D70(s32 a, s32 b, s32 *c, f32 delay);
void SeqLog(s32 a, s32 b, f32 delay);
SPRCACHE *fn_1_172EC(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_17368(SPRCACHE *m, s16 del);
u8 fn_1_173E4(FNSET *s, M701FUNCTOR **key);
SPRNODE *fn_1_17480(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1758C(void *itp);
void fn_1_17644(EVMAP *m, EVNODE *n);
void *fn_1_17E0C(SPRCACHE *m);
void *fn_1_17E14(void *a);
void *fn_1_17E18(SPRCACHE *m);
void *fn_1_17E20(void *m);
EVINS *fn_1_17E24(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_17F78(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_17FB8(SPRCACHE *m, SPRNODE *volatile n);
FNINS *fn_1_18418(FNINS *out, FNSET *s, M701FUNCTOR **key);
FNSET *fn_1_18554(FNSET *dst, FNSET *src);
void fn_1_18658(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_18698(FNNODE **out, FNSET *s, M701FUNCTOR **key);
EVNODE *fn_1_18780(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_188C0(FNSET *s, FNNODE *parent, u8 left, u8 upd, M701FUNCTOR **key);
FNNODE *fn_1_18A0C(FNSET *dst, FNNODE *src);
void fn_1_190FC(u32 *p, u8 red);
void fn_1_19128(FNNODE *n, u8 red);
u8 fn_1_19154(FNNODE *n);
void fn_1_19184(u32 *p, u32 v);
void fn_1_19198(FNSET *s, FNNODE **it);
void fn_1_192D4(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_1A0B4(EVPAIR *out, s32 key, FNSET *set);
SPRCACHE *fn_1_1A10C(SPRCACHE *m, s16 del);
GAMESHELL *fn_1_1A190(GAMESHELL *thisP, s16 del);
void *fn_1_1A1EC(void **thisP, s16 del);
f32 fn_1_1A244(f32 x);
void fn_1_1A25C(void *a);
void fn_1_1A260(void *a);
void *fn_1_1A264(void *p);
void fn_1_1A268(void *p);
void fn_1_1A26C(void *p);
void fn_1_1A270(void *alloc, void *p, s32 n);
void fn_1_1A298(void *m, void *pair);
void fn_1_1A29C(void *alloc, void *p, s32 n);
void fn_1_1A2C4(void *alloc, void *elem);
void fn_1_1A2F0(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_1A344(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1A390(FNSET *dst, FNSET *src);
void fn_1_1A3CC(void *alloc, s32 *dst, s32 *src);
void *fn_1_1A400(void *alloc, u32 n, void *hint);
M701VEC *fn_1_1A464(M701VEC *v, s16 del);
void fn_1_1A4F0(M701VEC *vp);
void fn_1_1A54C(M701VEC *qv, M701QENT *first, M701QENT *last, u8 *a);
void fn_1_1A6CC(M701VEC *v, M701QENT *pos, u32 n, M701QENT *val);
void fn_1_1ADD0(M701VEC *qv);
void fn_1_1AE54(M701VEC *qv, M701QENT *ent);
M701PQ *fn_1_1AEE8(M701PQ *v, u8 *cmp, M701PQ *src);
void fn_1_1AFCC(M701QENT *first, M701QENT *last, u8 *cmp);
void fn_1_1B0F4(M701QENT *first, M701QENT *last, u8 *cmp);
void fn_1_1B218(M701QENT *first, M701QENT *last, u8 *cmp);
void fn_1_1B3A0(M701QENT *first, s32 len, s32 hole, M701QENT *val, u8 *cmp);
void *fn_1_1B48C(s32 size, void *p);
void fn_1_1B494(char *msg);
void *fn_1_1B4D0(M701OBJ *thisP, s32 type);
void *fn_1_1B554(M701VEC *v, s16 del);
void *fn_1_1B5AC(void *obj, s16 del);
M701REG *fn_1_1B618(M701REG *thisP);
SPRCACHE *fn_1_1B6A4(SPRCACHE *m, s16 del);
void *fn_1_1B728(M701REG *thisP, s16 del);
void fn_1_1B954(M701REG *reg, M701OBJ *obj);
void fn_1_1BA3C(void *obj);
void fn_1_1BA70(M701REG *reg, REGPAIR *pair);
void EngineUpdateB(void);
void fn_1_1BD8C(s32 key, void (*fn)(void));
void fn_1_1BE94(s32 key, void (*fn)(void));
LNODE *fn_1_1BF9C(s32 key);
s32 fn_1_1C028(s32 key);
void fn_1_1C11C(s32 key, M701INTVEC *out);
SPRCACHE *fn_1_1C24C(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1C2C8(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1C34C(SPRCACHE *m, s16 del);
SPRNODE **fn_1_1C3C8(SPRNODE **out, SPRCACHE *m, s32 *key);
SPRPAIR *fn_1_1C4D4(SPRCACHE *m, s32 *key);
u8 fn_1_1C5FC(REGMAP *m, s32 *key);
SPRNODE *fn_1_1C740(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1C84C(SPRCACHE *m, SPRNODE *volatile n);
void *fn_1_1CCAC(SPRCACHE *m);
void *fn_1_1CCB4(void *p);
REGINS *fn_1_1CCB8(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1CE0C(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_1CE4C(SPRCACHE *m, SPRNODE *volatile n);
void *fn_1_1D2AC(SPRCACHE *m);
void *fn_1_1D2B4(void *p);
REGINS *fn_1_1D2B8(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1D40C(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1D44C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
SPRNODE *fn_1_1D5B4(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_1D71C(REGMAP *m, REGNODE **it);
GAMESHELL *fn_1_1D858(GAMESHELL *thisP, s16 del);
void fn_1_1D8B4(LNODE *list, void (*fn)(void *obj));
void *fn_1_1D9A4(M701VEC *v, s16 del);
void fn_1_1D9FC(void *p);
void fn_1_1DA00(void *p);
void fn_1_1DA04(void *p);
void fn_1_1DA08(void *p);
void fn_1_1DA0C(void *alloc, void *p, s32 n);
void fn_1_1DA34(void *a, void *pair);
void fn_1_1DA38(void *alloc, void *p, s32 n);
void fn_1_1DA60(void *a, void *pair);
void *fn_1_1DA64(M701HOOK *thisP);
void *fn_1_1DAB8(M701HOOK *thisP, s16 del);
void fn_1_1DB2C(HU3D_MODEL *model, Mtx *mtx);
void fn_1_1DB70(LNODE *n);
void *fn_1_1DB7C(LNODE *n, s16 del);
void fn_1_1DBE0(LNODE *n);
void fn_1_1DC04(LNODE *n, LNODE *pos);
void fn_1_1DC34(LNODE *n, LNODE *pos);
void fn_1_1DC64(LNODE *thisP, LNODE *other);
void fn_1_1DCEC(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1DDA4(LSNCMP cmp, LSN *head);
LSN *fn_1_1E44C(LSN *a);
LSN *fn_1_1E4A0(LSNCMP cmp, LSN *a, LSN *b);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void fn_1_1E75C(GAMESHELL *shell);
void fn_1_1E7C4(void);
void fn_1_1E7D8(OMOBJ *obj);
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
void fn_1_1EEE4(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
GAMESHELL *fn_1_1EFA8(GAMESHELL *thisP, s16 del);
void fn_1_1F004(void);
void fn_1_1F084(void);
void fn_1_1F088(M701MODELREC *thisP);
M701MODELREC *fn_1_1F104(M701MODELREC *thisP, void *data);
M701MODELREC *fn_1_1F1A0(M701MODELREC *thisP, s32 dataNum);
void fn_1_1F1E4(M701MODELREC *thisP, s32 dataNum);
void *fn_1_1F284(M701MODELREC *thisP, void *fn);
s32 fn_1_1F320(s32 n);
M701MODELREC *fn_1_1F38C(M701MODELREC *thisP, s32 charNo, s32 kind);
M701MODELREC *fn_1_1F4A0(M701MODELREC *thisP, M701MODELREC *volatile src);
M701MODELREC *fn_1_1F550(M701MODELREC *thisP, M701MODELREC *src);
s16 fn_1_1F604(M701MODELREC *thisP, s16 id);
void fn_1_1F64C(M701MODELREC *thisP, s32 attr);
void fn_1_1F684(M701MODELREC *thisP, s32 attr);
u32 fn_1_1F6BC(M701MODELREC *thisP);
void fn_1_1F6F0(M701MODELREC *thisP, f32 *src);
void fn_1_1F76C(M701MODELREC *thisP, Vec *v);
Vec *fn_1_1F7B4(M701MODELREC *thisP, Vec *v);
void fn_1_1F7FC(M701MODELREC *thisP, Vec *v);
Vec *fn_1_1F844(M701MODELREC *thisP, Vec *v);
void fn_1_1F88C(M701MODELREC *thisP, f32 y);
f32 fn_1_1F8DC(M701MODELREC *thisP);
void fn_1_1F918(M701MODELREC *thisP, Vec *v);
void fn_1_1F960(M701MODELREC *thisP, f32 s);
void fn_1_1F9A8(M701MODELREC *thisP, f32 lvl);
void fn_1_1F9E0(M701MODELREC *thisP, s16 layer);
void fn_1_1FA18(M701MODELREC *thisP, u16 bit);
u8 fn_1_1FA50(M701MODELREC *thisP, u16 bit);
void fn_1_1FA9C(M701MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
s32 fn_1_1FB04(M701MODELREC *thisP, u8 dynamicF);
void fn_1_1FB48(M701MODELREC *thisP, Vec *v);
void fn_1_1FB8C(M701MODELREC *thisP, void *p);
Mtx *fn_1_1FBAC(M701MODELREC *thisP);
void fn_1_1FBCC(M701MODELREC *thisP, Mtx src);
void fn_1_1FC34(M701MODELREC *thisP, char *objName, Mtx mtx);
M701NODE *fn_1_1FC78(M701MODELREC *thisP, const char *name);
void fn_1_1FCC4(M701MODELREC *thisP, M701VEC *out);
void fn_1_1FD70(M701MODELREC *thisP, M701VEC *out, char *name);
M701INTVEC *fn_1_1FE08(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_1FE9C(M701INTVEC *thisP, s16 del);
void fn_1_1FF28(M701MODELREC *thisP, M701VEC *out, M701VEC *names);
void fn_1_200A4(M701MODELREC *thisP);
void fn_1_200D4(M701MODELREC *thisP, char *objName);
void fn_1_20138(M701MODELREC *thisP, char *objName);
void fn_1_2019C(M701MODELREC *thisP);
void fn_1_201CC(M701MODELREC *thisP);
void fn_1_201FC(M701MODELREC *thisP, char *objName);
void fn_1_20234(M701MODELREC *thisP);
void fn_1_20264(M701MODELREC *thisP, char *objName);
void fn_1_202C8(M701MODELREC *thisP, char *objName);
void fn_1_20328(M701MODELREC *thisP, char *objName);
void fn_1_20388(M701MODELREC *thisP, char *objName);
void fn_1_2041C(M701MODELREC *thisP, char *objName);
Vec *fn_1_204B0(M701MODELREC *thisP, char *objName, Vec *out);
void fn_1_20500(M701MODELREC *thisP, f32 t);
void fn_1_20538(M701MODELREC *thisP, f32 t);
void fn_1_20570(M701MODELREC *thisP, f32 t);
void fn_1_205A8(M701MODELREC *thisP, f32 start, f32 end);
f32 fn_1_20620(M701MODELREC *thisP);
f32 fn_1_206A4(M701MODELREC *thisP);
f32 fn_1_206D8(M701MODELREC *thisP);
f32 fn_1_2070C(M701MODELREC *thisP);
f32 fn_1_20740(M701MODELREC *thisP);
f32 fn_1_20774(M701MODELREC *thisP);
void fn_1_207A8(M701MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_208B0(M701MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_20950(M701MODELREC *thisP);
s32 fn_1_209B8(M701MODELREC *thisP);
u8 fn_1_20AE0(M701MODELREC *thisP);
void fn_1_20B24(M701MODELREC *thisP);
void fn_1_20B54(M701MODELREC *thisP);
void fn_1_20B84(M701MODELREC *thisP, char *objName, u32 attr);
void fn_1_20BC4(M701MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_20C04(M701MODELREC *thisP);
void fn_1_20C34(M701MODELREC *thisP, char *objName, s16 dst);
void fn_1_20C88(void);
void fn_1_20C9C(void);
void **fn_1_20CB0(M701VEC *v, void **it);
void fn_1_20D40(M701MT *r, u32 seed);
void fn_1_20DB4(M701MT *r, u32 *key, u32 len);
u32 fn_1_20F78(M701MT *r);
u32 fn_1_21104(M701MT *r);
f32 fn_1_2129C(M701MT *r);
f32 fn_1_21460(M701MT *r);
f32 fn_1_21624(M701MT *r);
f64 fn_1_217F8(M701MT *r);
f32 fn_1_21B70(M701MT *r);
void RandSeed(u32 seed);
s32 fn_1_21D70(void);
s32 RandMod(s32 n);
f32 fn_1_21DF4(void);
f32 fn_1_21E1C(f32 scale);
f32 fn_1_21E54(f32 a, f32 b);
void fn_1_21EA4(void);


GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_5C;
}
#pragma dont_inline reset
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}
static Vec *M701_VecDtor(Vec *x)
{
    return x;
}
static M701MOTENT *M701_MotDtor(M701MOTENT *x)
{
    return x;
}
static M701QENT *M701_QEntDtor(M701QENT *x)
{
    return x;
}
#pragma dont_inline on

static u32 VecAllocMax(M701INTVEC *vec)
{
    return 0x3FFFFFFF;
}
#pragma dont_inline reset
#pragma dont_inline on

static u32 VecMaxSize2(M701INTVEC *vec)
{
    u32 r = VecAllocMax(vec);

    return r;
}
#pragma dont_inline reset
#pragma dont_inline on

static u32 VecMaxSize(M701INTVEC *vec)
{
    u32 r = VecMaxSize2(vec);

    return r;
}
#pragma dont_inline reset
#pragma dont_inline on

static u32 VecCapacity(M701INTVEC *vec)
{
    return vec->unk0;
}
#pragma dont_inline reset
#pragma dont_inline on

static s32 *VecEnd(M701INTVEC *vec)
{
    s32 **p = &vec->data;

    return *p + vec->count;
}
#pragma dont_inline reset
#pragma dont_inline on

static s32 *VecCopyBackward(s32 *first, s32 *last, s32 *result)
{
    while (last > first) {
        last--;
        result--;
        *result = *last;
    }
    return result;
}
#pragma dont_inline reset
#pragma dont_inline on

static void VecFill(s32 *dst, s32 n, s32 *val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}
#pragma dont_inline reset
#pragma dont_inline on

static u32 VecAllocMaxA(void)
{
    return 0x3FFFFFFF;
}
#pragma dont_inline reset
#pragma dont_inline on

static u32 VecMaxSize2A(M701VEC *vec)
{
    return VecAllocMaxA();
}
#pragma dont_inline reset
#pragma dont_inline on

static u32 VecMaxSizeA(M701VEC *vec)
{
    u32 r = VecMaxSize2A(vec);

    return r;
}
#pragma dont_inline reset
static u32 SphVec_MaxC(M701VEC *v)
{
    return 0x0FFFFFFF;
}
static u32 SphVec_MaxB(M701VEC *v)
{
    return SphVec_MaxC(v);
}
static u32 SphVec_MaxA(M701VEC *v)
{
    return SphVec_MaxB(v);
}
static u32 SphVec_Max(M701VEC *v)
{
    return SphVec_MaxA(v);
}
static s32 SphVec_Cap(M701VEC *v)
{
    return v->unk0;
}
static M701SPHERE *SphVec_End(M701VEC *v)
{
    M701SPHERE **pd = (M701SPHERE **)&v->data;
    return *pd + v->count;
}
static void *SphVec_PlNew(void *p)
{
    return p;
}
static M701SPHERE *SphVec_Ctor(M701SPHERE *t, M701SPHERE *val)
{
    t->pos = val->pos;
    t->radius = val->radius;
    return t;
}
static M701SPHERE *SphVec_Ctor2(M701SPHERE *t, M701SPHERE *val)
{
    return SphVec_Ctor(t, val);
}
static M701SPHERE *SphVec_Cons(void *p, M701SPHERE *val)
{
    M701SPHERE *q = SphVec_PlNew(p);
    if (q != 0) {
        q = SphVec_Ctor2(q, val);
    }
    return q;
}

f32 M701_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M701SNDVIEW *view)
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
static M701SPHERE *M701_SphereDtor(M701SPHERE *x)
{
    return x;
}
static f32 M701_Max0(f32 x)
{
    f32 r;

    if (x > 0.0f) {
        r = x;
    } else {
        r = 0.0f;
    }
    return r;
}

static f32 M701_Sat01(f32 x)
{
    f32 r;

    if (x < 0.0f) {
        r = 0.0f;
    } else if (x > 1.0f) {
        r = 1.0f;
    } else {
        r = x;
    }
    return r;
}
static f64 M701_Lerp(f64 a, f64 b, f64 t)
{
    return (1.0 - t) * a + t * b;
}
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}
/* Red-black insert fixup. */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}
static f32 M701_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M701_Min2(f32 a, f32 b)
{
    return M701_Min1(a, b);
}

static f32 M701_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M701_Max2(f32 a, f32 b)
{
    return M701_Max1(a, b);
}
static f32 M701_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}
static u32 MotVec_MaxC(M701VEC *v)
{
    return 0x1FFFFFFF;
}
static u32 MotVec_MaxB(M701VEC *v)
{
    return MotVec_MaxC(v);
}
static u32 MotVec_Max(M701VEC *v)
{
    return MotVec_MaxB(v);
}
static s32 MotVec_Cap(M701VEC *v)
{
    return v->unk0;
}
static M701MOTENT *MotVec_End(M701VEC *v)
{
    M701MOTENT **pd = (M701MOTENT **)&v->data;
    return *pd + v->count;
}
static void *M701_PlNew(void *p)
{
    return p;
}
static M701MOTENT *M701_MotCtor(M701MOTENT *t, M701MOTENT *val)
{
    t->key = val->key;
    t->mot = val->mot;
    return t;
}
static M701MOTENT *M701_MotCtor2(M701MOTENT *t, M701MOTENT *val)
{
    return M701_MotCtor(t, val);
}
static M701MOTENT *M701_MotCons(void *p, M701MOTENT *val)
{
    M701MOTENT *q = M701_PlNew(p);
    if (q != 0) {
        q = M701_MotCtor2(q, val);
    }
    return q;
}

/* Per-frame engine tick: calls the registry's per-type handler (fn_1_1BA70) for every registered type. */
/* Calls the member-function pointer *mp on obj with one argument. */
asm void EvCall(void *obj, void *arg, M701PTMF *mp)
{
    nofralloc
    mr r12, r5
    b __ptmf_scall
}
/* Key comparator (std::less<int>). */
static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

static u8 SprLessV(u8 *self, s32 a, s32 b)
{
    u8 *volatile keep = self;

    return a < b;
}
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 RegLess(u8 *self, s32 a, s32 b)
{
    u8 *volatile keep = self;

    return a < b;
}
static void **M701Vec_Begin(M701VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd;
}

static void **M701Vec_End(M701VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd + v->count;
}
static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}
static u8 QEntGt(M701QENT *a, M701QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
static u32 QVec_MaxC(M701VEC *v)
{
    return 0x0FFFFFFF;
}
static u32 QVec_MaxB(M701VEC *v)
{
    return QVec_MaxC(v);
}
static u32 QVec_MaxA(M701VEC *v)
{
    return QVec_MaxB(v);
}
static u32 QVec_Max(M701VEC *v)
{
    return QVec_MaxA(v);
}
static s32 QVec_Cap(M701VEC *v)
{
    return v->unk0;
}
static M701QENT *QVec_End(M701VEC *v)
{
    M701QENT **pd = (M701QENT **)&v->data;
    return *pd + v->count;
}
static void *QVec_PlNew(void *p)
{
    return p;
}
static M701QENT *QVec_Ctor(M701QENT *t, M701QENT *val)
{
    QENT_COPY(t, val)
    return t;
}
static M701QENT *QVec_Ctor2(M701QENT *t, M701QENT *val)
{
    return QVec_Ctor(t, val);
}
static M701QENT *QVec_Cons(void *p, M701QENT *val)
{
    M701QENT *q = QVec_PlNew(p);
    if (q != 0) {
        q = QVec_Ctor2(q, val);
    }
    return q;
}
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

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

static u8 FnLessR(u8 *self, M701FUNCTOR **a, M701FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
static u32 RbMask(u32 *p)
{
    return *p & ~1u;
}

static FNNODE *RbPar(FNNODE *n)
{
    return (FNNODE *)RbMask(&n->parent);
}

static u8 RbRedBit(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return r;
}

static void RbSetPar(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}
/* Circular list is empty (sentinel points at itself). */
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}
static u16 *S16V_Begin(M701S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}


/* Game state singleton: read as `a = lbl_1_bss_8. */
/* Controller base constructor. */
static inline M701CTRL *M701Ctrl_ctor(M701CTRL *c, M701PLAYER *owner)
{
    c->vtbl = (M701CTRLVTBL *)lbl_1_data_130;
    c->owner = owner;
    fn_1_12578(&c->vpad, 1, 0.0f);
    return c;
}


static inline HU3D_PARTICLE *M701_PartGet(s16 model)
{
    return (HU3D_PARTICLE *)Hu3DData[model].hookData;
}
/* std::vector default constructor. */
#define M701_VEC_INIT(expr)       \
    {                             \
        M701INTVEC *vt_ = (expr); \
        M701INTVEC *v_ = vt_;     \
                                  \
        v_->unk0 = 0;             \
        v_->count = 0;            \
        v_->data = 0;             \
    }
static inline s32 **M701_VecDataP(M701INTVEC *v)
{
    return &v->data;
}
static inline s32 *M701_VecEnd(M701INTVEC *v)
{
    return *M701_VecDataP(v) + v->count;
}
static inline void M701_VecPush(M701INTVEC *v, s32 *val)
{
    VecInsert(v, M701_VecEnd(v), 1, val);
}
/* Field-wise Vec copy. */
static inline void M701_VecCopy(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* vector::operator[] (M701_VecAt is the begin() + i form). */
static inline s32 *M701_VecIdx(M701INTVEC *v, s32 i)
{
    return v->data + i;
}
static inline s32 *M701_VecAt(M701INTVEC *v, s32 i)
{
    s32 **p = &v->data;

    return *p + i;
}

/* Xylophone demo tune: note count, start times (s), bar indices; key hit boxes (half width, half depth). */
s32 lbl_1_data_3A8 = 6;
f32 lbl_1_data_3AC[6] = { 1.5f, 2.5f, 3.0f, 4.0f, 4.5f, 5.0f };
s32 lbl_1_data_3C4[6] = { 6, 7, 8, 9, 10, 11 };
f32 lbl_1_data_3DC[11][2] = { { 80.0f, 135.0f }, { 60.0f, 135.0f }, { 50.0f, 135.0f }, { 50.0f, 135.0f },
    { 60.0f, 135.0f }, { 80.0f, 135.0f }, { 55.0f, 105.0f }, { 55.0f, 105.0f }, { 45.0f, 95.0f },
    { 55.0f, 105.0f }, { 55.0f, 105.0f } };
/* Pad delegates: demo (vtbl +0x30), demo again, and check (fn_1_9324 -> vtbl +0x34). */
M701DELEGATE lbl_1_data_434 = { 0, 0x30, (void *)8 };
M701DELEGATE lbl_1_data_440 = { 0, 0x30, (void *)8 };
M701DELEGATE lbl_1_data_44C = { 0, -1, fn_1_9324 };
/* Sound ids: demo tune, drums, xylophone bars, piano keys. */
const s32 lbl_1_rodata_5A8[6] = { 0x4D5, 0x4D6, 0x4D7, 0x4D8, 0x4D9, 0x4DA };
const s32 lbl_1_rodata_5C0[2] = { 0x4E6, 0x4E7 };
const s32 lbl_1_rodata_5C8[12] = { 0x4E9, 0x4EA, 0x4EB, 0x4EC, 0x4ED, 0x4EE, 0x4F4, 0x4F3, 0x4F2, 0x4F1, 0x4F0, 0x4EF };
const s32 lbl_1_rodata_5F8[11] = { 0x4DB, 0x4DD, 0x4DF, 0x4E1, 0x4E3, 0x4E5, 0x4DC, 0x4DE, 0x4E0, 0x4E2, 0x4E4 };

static inline f32 M701_Absf(f32 x)
{
    return x < 0.0f ? -x : x;
}

static inline void M701_MotTimeSet(s16 id, f32 t)
{
    Hu3DMotionTimeSet(id, t);
}

static inline void M701_ShapeTimeSet(s16 id, f32 t)
{
    Hu3DMotionShapeTimeSet(id, t);
}

static inline void M701Mdl_MotTimeSet(M701MODELREC *m, f32 t)
{
    M701_MotTimeSet((s16)(s32)m->model, t);
}

static inline void M701Mdl_ShapeTimeSet(M701MODELREC *m, f32 t)
{
    M701_ShapeTimeSet((s16)(s32)m->model, t);
}

/* Plays a pad's hit motion from the start. */
static inline void M701Pad_Strike(M701PAD *thisP)
{
    fn_1_1F684(&thisP->mdl, 0x40000082);
    M701Mdl_MotTimeSet(&thisP->mdl, 0.0f);
    M701Mdl_ShapeTimeSet(&thisP->mdl, 0.0f);
}

/* Base part of the pad constructor (object + hook, vtable data_64C). */
static inline M701PAD *M701PadBase_ctor(M701PAD *thisP)
{
    fn_1_1B4D0(&thisP->base, 4);
    fn_1_1DA64(&thisP->hook);
    thisP->base.vtbl = (void **)lbl_1_data_64C;
    thisP->hook.vtbl = (void **)((u8 *)lbl_1_data_64C + 0x10);
    return thisP;
}

static inline M701PAD *M701Pad_ctor(M701PAD *pad, s32 dataNum)
{
    M701PAD *thisP = pad;
    s32 i;
    Vec zero;

    M701PadBase_ctor(thisP);
    fn_1_16C14(&thisP->lsn);
    thisP->base.vtbl = (void **)lbl_1_data_610;
    thisP->hook.vtbl = (void **)((u8 *)lbl_1_data_610 + 0x10);
    thisP->lsn = (u8 *)lbl_1_data_610 + 0x20;
    fn_1_1F1A0(&thisP->mdl, dataNum);
    thisP->active = 0;
    fn_1_16D1C(&thisP->lsn, 0);
    fn_1_1FA18(&thisP->mdl, 1);
    fn_1_1F64C(&thisP->mdl, 0x40000082);
    fn_1_1F9E0(&thisP->mdl, 3);
    fn_1_201CC(&thisP->mdl);
    fn_1_1F9E0((M701MODELREC *)&thisP->hook, 3);
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    fn_1_1F76C((M701MODELREC *)&thisP->hook, &zero);
    for (i = 0; i < 4; i++) {
        thisP->touched[i] = 0;
    }
    M701_SET_CB(thisP->cb, lbl_1_data_434);
    fn_1_1F64C((M701MODELREC *)&thisP->hook, 1);
    return thisP;
}

static inline void M701Pad_dtor(M701PAD *thisP)
{
    thisP->base.vtbl = (void **)lbl_1_data_610;
    thisP->hook.vtbl = (void **)((u8 *)lbl_1_data_610 + 0x10);
    thisP->lsn = (u8 *)lbl_1_data_610 + 0x20;
    if (&thisP->mdl != 0) {
        if (&thisP->mdl != 0) {
            fn_1_1F604(&thisP->mdl, -1);
        }
    }
    fn_1_16C30(&thisP->lsn, 0);
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_64C;
        thisP->hook.vtbl = (void **)((u8 *)lbl_1_data_64C + 0x10);
        fn_1_1DAB8(&thisP->hook, 0);
        fn_1_1B5AC(thisP, 0);
    }
}
/*@HELPERS*/

/* The game code below was several C++ source files. */
#pragma auto_inline off

/* COM tuning per level (filled by fn_1_2540): max instrument distance and frames between decisions. */
f32 lbl_1_data_0[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
f32 lbl_1_data_10[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
/* COM states */
M701DELEGATE lbl_1_data_20 = { 0, -1, fn_1_868 };
const f32 lbl_1_rodata_10[4] = { 15.0f, 30.0f, 60.0f, 100.0f }; /* chance to go for an instrument, by level */
const f32 lbl_1_rodata_20[4] = { 25.0f, 20.0f, 10.0f, 0.0f }; /* game time after which the COM is boosted */

/* Polls the controller into its input snapshot (getInput slot). */
#pragma cplusplus on
/* C++ view of M701CTRL: getInput() is its second virtual. */
class M701CtrlInV {
public:
    virtual ~M701CtrlInV() = 0;
    virtual void getInput(M701INPUT *in) = 0;
};

extern "C" void fn_1_0(M701CTRL *ctrl)
{
    ctrl->in.x = 0.0f;
    ctrl->in.y = 0.0f;
    ctrl->in.mag = 0.0f;
    ((M701CtrlInV *)ctrl)->getInput(&ctrl->in);
}
#pragma cplusplus reset


M701HUMAN *fn_1_70(M701HUMAN *thisP, M701PLAYER *owner)
{
    M701CTRL *base = &thisP->base;
    s32 idx;

    base->vtbl = (M701CTRLVTBL *)lbl_1_data_130;
    base->owner = owner;
    fn_1_12578(&base->vpad, 1, 0.0f);
    thisP->base.vtbl = (M701CTRLVTBL *)lbl_1_data_11C;
    idx = owner->idx;
    thisP->padNo = GwPlayerConf[idx].padNo;
    return thisP;
}


/* Human input: the pad's stick and buttons. */
void fn_1_10C(M701HUMAN *thisP, M701INPUT *in)
{
    s32 pad = thisP->padNo;
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadStkYf[pad];
    f64 mag = sqrt(x * x + y * y);
    M701STATE *a;
    M701STATE *b;
    M701STATE *st;

    in->x = x;
    in->y = y;
    in->mag = mag;
    in->btnDown = HuPadBtnDown[pad];
    in->btn = HuPadBtn[pad];
    a = lbl_1_bss_8;
    b = a;
    st = b;
}


M701COM *fn_1_394(M701COM *thisP, M701PLAYER *owner, s32 gameId, s32 level)
{
    M701CTRL *base = &thisP->base;
    M701LIST *list;
    s32 timer;
    M701LIST *l;
    s32 idx;
    f64 x;
    f64 z;

    base->vtbl = (M701CTRLVTBL *)lbl_1_data_130;
    base->owner = owner;
    fn_1_12578(&base->vpad, 1, 0.0f);
    fn_1_16C14(&thisP->lsn);
    thisP->base.vtbl = (M701CTRLVTBL *)lbl_1_data_F4;
    thisP->lsn = (u8 *)lbl_1_data_F4 + 0x14;
    thisP->unk64 = 1;
    thisP->level = level;
    thisP->timer = 0;
    list = &thisP->list;
    l = list;
    fn_1_250C(l);
    fn_1_16D1C(&thisP->lsn, 0);
    printf("game_id = %d, com_level = %d\n", gameId, level);
    idx = owner->idx;
    thisP->padNo = GwPlayerConf[idx].padNo;
    thisP->gameId = gameId;
    thisP->base.mgp = owner->mgp;
    thisP->dir.x = 0.0f;
    thisP->dir.y = 0.0f;
    thisP->dir.z = 0.0f;
    thisP->unk60 = 0;
    thisP->range = lbl_1_data_0[level];
    thisP->delay = lbl_1_data_10[level];
    timer = thisP->delay;
    thisP->timer = timer;
    thisP->chance = lbl_1_rodata_10[thisP->level];
    thisP->boosted = 0;
    fn_1_768(thisP);
    z = fn_1_21E54(-400.0f, 250.0f);
    x = fn_1_21E54(-500.0f, 500.0f);
    thisP->goal.x = x;
    thisP->goal.y = 0.0f;
    thisP->goal.z = z;
    M701_SET_CB(thisP->cb, lbl_1_data_20);
    return thisP;
}

#pragma dont_inline on
/* Scalar deleting destructors of an owner whose list sits at +0 (clears the list, optionally frees). */
#pragma dont_inline off
#pragma auto_inline reset
void * fn_1_5F4(M753LIST *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                M753LISTNODE *h;
                M753LISTNODE *b;
                M753LISTNODE *n1;
                M753LISTNODE *n0;
                M753LISTNODE *end;
                M753LISTNODE **pe;
                M753LISTNODE *begin;
                M753LISTNODE **pb;
                M753LISTNODE *out;

                n0 = &thisP->head;
                n1 = n0;
                end = n1;
                pe = &end;
                h = &thisP->head;
                b = h->next;
                begin = b;
                pb = &begin;

                fn_1_2430((M701LISTNODE * *)(&out), (M701LIST *)thisP, (M701LISTNODE * *)pb, (M701LISTNODE * *)pe);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma auto_inline off
#pragma dont_inline on
#pragma dont_inline reset

#pragma dont_inline on

#pragma dont_inline off
#pragma auto_inline reset


#pragma dont_inline on
#pragma auto_inline off
M701LIST *fn_1_68C(M701LIST *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            M701LISTNODE *b;
            M701LISTNODE *n1;
            M701LISTNODE *n0;
            M701LISTNODE **pe;
            M701LISTNODE **pb;
            M701LISTNODE *h;
            M701LISTNODE *end;
            M701LISTNODE *begin;
            M701LISTNODE *out;

            n0 = &thisP->head;
            n1 = n0;
            end = n1;
            pe = &end;
            h = &thisP->head;
            b = h->next;
            begin = b;
            pb = &begin;

            fn_1_2430(&out, thisP, pb, pe);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
#pragma auto_inline reset

#pragma auto_inline off
#pragma dont_inline reset
#pragma dont_inline reset


/* COM getInput slot. */
void fn_1_71C(M701COM *thisP, M701INPUT *in)
{
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;

    fn_1_794(thisP);
}


void fn_1_768(M701COM *thisP)
{
    thisP->unkA4[0] = 0;
    thisP->unkA4[1] = 0;
    thisP->unkA4[2] = 0;
    thisP->unkA4[3] = 0;
    thisP->unkA4[4] = 0;
}


/* COM frame: send last frame's pad, run the state, maybe jump, then steer along dir. */
#pragma cplusplus on
extern "C" void fn_1_794(M701COM *this_)
{
    M701STATE *st;
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701PLAYER *volatile pl;

    st = b;
    pl = fn_1_8914(st, this_->gameId);

    fn_1_12940(&this_->base.vpad, this_->base.mgp);
    (((M701PtmfObj *)this_)->*(*(M701PTMFN0 *)&this_->cb))();
    if (fn_1_1E4C(this_)) {
        fn_1_126F0(&this_->base.vpad);
    }
    if (!this_->boosted) {
        fn_1_2144(this_);
    }
    fn_1_12710(&this_->base.vpad, &this_->dir, 0.1f);
}
#pragma cplusplus reset

#pragma dont_inline on
void fn_1_85C(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_860(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_864(void)
{
}
#pragma dont_inline reset


M701DELEGATE lbl_1_data_4C = { 0, -1, fn_1_8E8 };

/* State: wait out the timer, then pick a target. */
void fn_1_868(M701COM *thisP)
{
    u8 done = 0;

    if (thisP->timer > 0 && --thisP->timer == 0) {
        done = 1;
    }
    if (done) {
        M701_SET_CB(thisP->cb, lbl_1_data_4C);
    }
}


M701DELEGATE lbl_1_data_58 = { 0, -1, fn_1_1158 };
M701DELEGATE lbl_1_data_64 = { 0, -1, fn_1_D40 };

/* State: pick the nearest free instrument it still needs (roll against chance), else wander to a random spot. */
void fn_1_8E8(M701COM *thisP)
{
    s32 idx = thisP->gameId;
    Vec zero = { 0.0f, 0.0f, 0.0f };
    f32 best = 100000.0f;
    f32 roll = fn_1_21D70() % 100;
    s32 bestIdx = -1;
    M701STATE *st;
    M701PREC *rec;
    s32 i;
    s32 timer;
    M701STATE *a;
    M701STATE *b;

    a = lbl_1_bss_8;
    b = a;
    st = b;
    rec = &st->rec[idx];
    for (i = 0; i < 10; i++) {
        M701ITEM *it = &st->item[i];
        f32 d = sqrt(PSVECSquareDistance(&rec->pos, &it->pos));

        if (!(thisP->level > 1 || it->taken != 1) || d >= thisP->range || d > best || roll >= thisP->chance
            || it->pos.y >= 1000.0 || (rec->mask & it->bit)) {
            continue;
        }
        best = d;
        bestIdx = i;
    }
    timer = fn_1_2658(3.0);
    thisP->timer = timer;
    if (bestIdx != -1) {
        Vec *dest;

        rec->item = bestIdx;
        st->item[rec->item].taken = 1;
        dest = &st->item[rec->item].dest;
        thisP->goal.x = dest->x;
        thisP->goal.y = dest->y;
        thisP->goal.z = dest->z;
        M701_SET_CB(thisP->cb, lbl_1_data_58);
    } else {
        f64 x;
        f64 z;

        z = fn_1_21E54(-450.0f, 250.0f);
        x = fn_1_21E54(-500.0f, 500.0f);

        thisP->goal.x = x;
        thisP->goal.y = 0.0f;
        thisP->goal.z = z;
        M701_SET_CB(thisP->cb, lbl_1_data_64);
    }
}


M701DELEGATE lbl_1_data_70 = { 0, -1, fn_1_868 };
M701DELEGATE lbl_1_data_7C = { 0, -1, fn_1_868 };
M701DELEGATE lbl_1_data_88 = { 0, -1, fn_1_868 };

/* State: wander to goal; stop when near, on a hit, or when the timer runs out. */
void fn_1_D40(M701COM *thisP)
{
    s32 timer;
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;
    s32 idx = thisP->gameId;
    Vec goal = thisP->goal;
    Vec pos = st->rec[idx].pos;
    Vec dir = { 0.0f, 0.0f, 0.0f };
    f32 dist = 0.0f;
    u8 done;

    goal.y = 0.0f;
    pos.y = 0.0f;
    dist = sqrt(PSVECSquareDistance(&goal, &pos));
    PSVECSubtract(&goal, &pos, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECScale(&dir, &thisP->dir, 9.333333f);
    if (dist <= 120.0f) {
        thisP->dir.x = 0.0f;
        thisP->dir.y = 0.0f;
        thisP->dir.z = 0.0f;
        M701_SET_CB(thisP->cb, lbl_1_data_70);
    }
    if (st->rec[idx].hit) {
        thisP->dir.x = 0.0f;
        thisP->dir.y = 0.0f;
        thisP->dir.z = 0.0f;
        M701_SET_CB(thisP->cb, lbl_1_data_7C);
    }
    done = 0;
    if (thisP->timer > 0 && --thisP->timer == 0) {
        done = 1;
    }
    if (done) {
        M701_SET_CB(thisP->cb, lbl_1_data_88);
    }
    timer = thisP->delay + fn_1_21E54(0.0f, 1.0f);
    thisP->timer = timer;
}


M701DELEGATE lbl_1_data_94 = { 0, -1, fn_1_182C };
M701DELEGATE lbl_1_data_A0 = { 0, -1, fn_1_868 };
M701DELEGATE lbl_1_data_AC = { 0, -1, fn_1_868 };
M701DELEGATE lbl_1_data_B8 = { 0, -1, fn_1_868 };

/* State: walk to the chosen instrument's delivery spot (goal); jump near it, then wait or carry on. */
void fn_1_1158(M701COM *thisP)
{
    s32 waitTaken;
    s32 waitDone;
    s32 waitHit;
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;
    s32 idx = thisP->gameId;
    Vec goal = thisP->goal;
    Vec itemPos = st->item[st->rec[idx].item].pos;
    Vec pos = st->rec[idx].pos;
    Vec dir = { 0.0f, 0.0f, 0.0f };
    f32 dItem = sqrt(PSVECSquareDistance(&itemPos, &pos));
    f32 dist = 0.0f;
    u8 done;

    goal.y = 0.0f;
    pos.y = 0.0f;
    dist = sqrt(PSVECSquareDistance(&goal, &pos));
    PSVECSubtract(&goal, &pos, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECScale(&dir, &thisP->dir, 9.333333f);
    if (dist <= 120.0f) {
        if (dItem <= thisP->level * 100) {
            fn_1_126F0(&thisP->base.vpad);
        }
        thisP->dir.x = 0.0f;
        thisP->dir.y = 0.0f;
        thisP->dir.z = 0.0f;
        if (thisP->level >= 2) {
            M701_SET_CB(thisP->cb, lbl_1_data_94);
        } else if (!st->item[st->rec[idx].item].taken) {
            waitTaken = thisP->delay - fn_1_21E54(-0.4f, 0.4f);
            thisP->timer = waitTaken;
            M701_SET_CB(thisP->cb, lbl_1_data_A0);
        }
    } else {
        done = 0;
        if (thisP->timer > 0 && --thisP->timer == 0) {
            done = 1;
        }
        if (done) {
            M701_SET_CB(thisP->cb, lbl_1_data_AC);
            waitDone = thisP->delay - fn_1_21E54(-0.4f, 0.4f);
            thisP->timer = waitDone;
        }
    }
    if (st->rec[idx].hit) {
        thisP->dir.x = 0.0f;
        thisP->dir.y = 0.0f;
        thisP->dir.z = 0.0f;
        waitHit = thisP->delay - fn_1_21E54(-0.4f, 0.4f);
        thisP->timer = waitHit;
        M701_SET_CB(thisP->cb, lbl_1_data_B8);
    }
}


M701DELEGATE lbl_1_data_C4 = { 0, -1, fn_1_868 };
M701DELEGATE lbl_1_data_D0 = { 0, -1, fn_1_868 };
M701DELEGATE lbl_1_data_DC = { 0, -1, fn_1_868 };
M701DELEGATE lbl_1_data_E8 = { 0, -1, fn_1_868 };

/* Controller vtables: COM (with its listener's secondary table at +0x14), human, base. */
void *lbl_1_data_F4[10] = { 0, 0, fn_1_21D4, fn_1_71C, fn_1_232C, 0, 0, fn_1_2690, fn_1_2688, fn_1_2130 };
void *lbl_1_data_11C[5] = { 0, 0, fn_1_2330, fn_1_10C, fn_1_232C };
void *lbl_1_data_130[6] = { 0, 0, fn_1_22C8, 0, fn_1_232C, 0 };

/* State (level 2+): chase the instrument itself and jump for it when close. */
void fn_1_182C(M701COM *thisP)
{
    s32 waitTaken;
    s32 waitDone;
    s32 waitHit;
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;
    s32 idx = thisP->gameId;
    Vec goal = thisP->goal;
    Vec itemPos = st->item[st->rec[idx].item].pos;
    Vec pos = st->rec[idx].pos;
    Vec dir = { 0.0f, 0.0f, 0.0f };
    f32 dItem = sqrt(PSVECSquareDistance(&itemPos, &pos));
    f32 dist = 0.0f;
    u8 done;

    goal.y = 0.0f;
    pos.y = 0.0f;
    dist = sqrt(PSVECSquareDistance(&itemPos, &pos));
    PSVECSubtract(&itemPos, &pos, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECScale(&dir, &thisP->dir, 9.333333f);
    if (dItem <= 300.0) {
        fn_1_126F0(&thisP->base.vpad);
    }
    if (!st->item[st->rec[idx].item].taken) {
        waitTaken = thisP->delay - fn_1_21E54(-0.4f, 0.4f);
        thisP->timer = waitTaken;
        M701_SET_CB(thisP->cb, lbl_1_data_C4);
    }
    done = 0;
    if (thisP->timer > 0 && --thisP->timer == 0) {
        done = 1;
    }
    if (done) {
        M701_SET_CB(thisP->cb, lbl_1_data_D0);
        waitDone = thisP->delay - fn_1_21E54(-0.4f, 0.4f);
        thisP->timer = waitDone;
    }
    if (st->rec[idx].hit) {
        thisP->dir.x = 0.0f;
        thisP->dir.y = 0.0f;
        thisP->dir.z = 0.0f;
        waitHit = thisP->delay - fn_1_21E54(-0.4f, 0.4f);
        thisP->timer = waitHit;
        M701_SET_CB(thisP->cb, lbl_1_data_DC);
    }
}


/* Jump check: on a slope steeper than 30 degrees, or near the instrument when it is at least 200 above. */
/* Height above the COM at which the target instrument counts as out of reach. */
static inline f32 M701Com_ReachH(void)
{
    return 200.0f;
}

u8 fn_1_1E4C(M701COM *thisP)
{
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;
    Vec normal = { 0.0f, 0.0f, 0.0f };
    Vec itemPos = st->item[st->rec[thisP->gameId].item].pos;
    Vec pos = st->rec[thisP->gameId].pos;
    f32 dist = sqrt(PSVECSquareDistance(&itemPos, &pos));

    MgActorColNormalSet(thisP->base.mgp->actor, &normal);
    if (normal.y < cos(0.5235987755982988)) {
        return 1;
    }
    if (dist <= 400.0f && pos.y + M701Com_ReachH() <= itemPos.y) {
        return 1;
    }
    if (!fn_1_11F54(&thisP->cb, &lbl_1_data_E8)) {
        return 0;
    }
    return 0;
}


/* Event handler of the COM listener (nothing handled). */
void fn_1_2130(M701COM *thisP, M701MSG *msg)
{
    switch (msg->type) {
    case 3:
        break;
    }
}


/* Late game boost: always go for instruments, from twice as far. */
void fn_1_2144(M701COM *thisP)
{
    M701STATE *a;
    M701STATE *b;
    M701STATE *st;

    a = lbl_1_bss_8;
    b = a;
    st = b;

    if (lbl_1_rodata_20[thisP->level] <= st->time) {
        thisP->chance = 100.0f;
        thisP->range *= 2.0f;
        thisP->boosted = 1;
    }
}


M701COM *fn_1_21D4(M701COM *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M701CTRLVTBL *)lbl_1_data_F4;
        thisP->lsn = (u8 *)lbl_1_data_F4 + 0x14;
        if (&thisP->list != 0) {
            if (&thisP->list != 0) {
                if (&thisP->list != 0) {
                    M701LISTNODE *b;
                    M701LISTNODE *n1;
                    M701LISTNODE *n0;
                    M701LISTNODE **pe;
                    M701LISTNODE **pb;
                    M701LISTNODE *h;
                    M701LISTNODE *end;
                    M701LISTNODE *begin;
                    M701LISTNODE *out;

                    n0 = &thisP->list.head;
                    n1 = n0;
                    end = n1;
                    pe = &end;
                    h = &thisP->list.head;
                    b = h->next;
                    begin = b;
                    pb = &begin;

                    fn_1_2430(&out, &thisP->list, pb, pe);
                }
            }
        }
        fn_1_16C30(&thisP->lsn, 0);
        if (thisP != 0) {
            thisP->base.vtbl = (M701CTRLVTBL *)lbl_1_data_130;
            fn_1_1260C(&thisP->base.vpad, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


M701CTRL *fn_1_22C8(M701CTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (M701CTRLVTBL *)lbl_1_data_130;
        fn_1_1260C(&thisP->vpad, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_232C(void)
{
}
#pragma dont_inline reset


M701HUMAN *fn_1_2330(M701HUMAN *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (M701CTRLVTBL *)lbl_1_data_11C;
        if (thisP != 0) {
            thisP->base.vtbl = (M701CTRLVTBL *)lbl_1_data_130;
            fn_1_1260C(&thisP->base.vpad, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
#pragma dont_inline off
#pragma auto_inline reset

#pragma dont_inline on
#pragma auto_inline off
M701LIST *fn_1_23A8(M701LIST *thisP, s16 del)
{
    if (thisP != 0) {
        M701LISTNODE *b;
        M701LISTNODE *n1;
        M701LISTNODE *n0;
        M701LISTNODE **pe;
        M701LISTNODE **pb;
        M701LISTNODE *h;
        M701LISTNODE *out;
        M701LISTNODE *begin;
        M701LISTNODE *end;

        n0 = &thisP->head;
        n1 = n0;
        end = n1;
        pe = &end;
        h = &thisP->head;
        b = h->next;
        begin = b;
        pb = &begin;

        fn_1_2430(&out, thisP, pb, pe);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
#pragma auto_inline reset

#pragma auto_inline off
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
/* list<T>::erase(first, last) on the intrusive list: unlinks the range, then frees each node and drops the count. */
#pragma dont_inline off
#pragma auto_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_2430 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __list_iterator begin() { return tail().next; }
    __list_iterator end() { return &tail(); }
};
inline void *&__value_of(const __list_iterator &p) { return static_cast<__pointer_list::node *>(p.position)->value; }
inline void **__value_at(const __list_iterator &p) { return &static_cast<__pointer_list::node *>(p.position)->value; }
extern "C" __list_iterator fn_1_2430(__pointer_list *self, __list_iterator first, __list_iterator last)
{
    if (first.position == last.position) {
        return last;
    }
    __link *front;
    __link *back = last.position->prev;
    front = first.position;
    front->prev->next = back->next;
    back->next->prev = front->prev;
    while (first.position != last.position) {
        self->destroy(&__value_of(first));
        __link *old = first.position;
        first.position = first.position->next;
        STD_DELETE(old);
        --self->sz();
    }
    return last;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma auto_inline off
#pragma dont_inline reset
#pragma dont_inline reset


/* Hand-written small functions (no twin in m784DLL). */
void fn_1_250C(M701LIST *list)
{
    M701LISTNODE *node;
    M701LISTNODE *self;

    list->count = 0;
    node = &list->head;
    self = node;
    self->next = self;
    self->prev = self;
}


/* Static init: COM tuning tables. */
void fn_1_2540(void)
{
    lbl_1_bss_0 = SecToFrames(30);
    lbl_1_bss_4 = 0.27240694f;
    lbl_1_data_0[0] = 600.0f;
    lbl_1_data_0[1] = 800.0f;
    lbl_1_data_0[2] = 1000.0f;
    lbl_1_data_0[3] = 2000.0f;
    lbl_1_data_10[0] = SecToFramesF32(1.0f);
    lbl_1_data_10[1] = SecToFramesF32(0.75f);
    lbl_1_data_10[2] = SecToFramesF32(0.5f);
    lbl_1_data_10[3] = SecToFramesF32(0.1f);
}

#pragma dont_inline on
f64 fn_1_2658(f64 sec)
{
    return 60.0 * sec;
}
#pragma dont_inline reset

#pragma dont_inline on
f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 SecToFrames(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset


/* Secondary-base (listener) thunks of the COM controller. */
asm void fn_1_2688(void)
{
    nofralloc
    subi r3, r3, 0x48
    b fn_1_2130
}


asm void fn_1_2690(void)
{
    nofralloc
    subi r3, r3, 0x48
    b fn_1_21D4
}


/* Effect base constructor: creates the particle model on layer 4, camera 1, at pos. */
static inline M701EFFECT *M701Effect_ctor(M701EFFECT *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt)
{
    s32 model;

    fn_1_1B4D0(&thisP->base, 0);
    thisP->base.vtbl = lbl_1_data_16C;
    thisP->unk28 = 0;
    model = Hu3DParticleCreate(anim, (s16)maxCnt);
    thisP->part = (HU3D_PARTICLE *)Hu3DData[(s16)model].hookData;
    thisP->part->work = thisP;
    Hu3DParticleBlendModeSet(model, 1);
    Hu3DModelLayerSet(model, 4);
    Hu3DModelCameraSet(model, 1);
    Hu3DModelPosSet(model, pos->x, pos->y, pos->z);
    thisP->model = model;
    thisP->unk2C = 0.0f;
    thisP->unk30 = 0;
    thisP->frame = 0;
    return thisP;
}

M701EFFECT *fn_1_2698(M701EFFECT *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt)
{
    s32 model;

    fn_1_1B4D0(&thisP->base, 0);
    thisP->base.vtbl = lbl_1_data_16C;
    thisP->unk28 = 0;
    model = Hu3DParticleCreate(anim, (s16)maxCnt);
    thisP->part = (HU3D_PARTICLE *)Hu3DData[(s16)model].hookData;
    thisP->part->work = thisP;
    Hu3DParticleBlendModeSet(model, 1);
    Hu3DModelLayerSet(model, 4);
    Hu3DModelCameraSet(model, 1);
    Hu3DModelPosSet(model, pos->x, pos->y, pos->z);
    thisP->model = model;
    thisP->unk2C = 0.0f;
    thisP->unk30 = 0;
    thisP->frame = 0;
    return thisP;
}


M701EFFECT *fn_1_279C(M701EFFECT *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_16C;
        thisP->part->work = 0;
        Hu3DModelKill(thisP->model);
        fn_1_1B5AC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_2814(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_2818(void)
{
}
#pragma dont_inline reset


M701DELEGATE lbl_1_data_148 = { 0, -1, fn_1_2814 };
void *lbl_1_data_154[6] = { 0, 0, fn_1_2EA0, fn_1_2F2C, fn_1_34EC, fn_1_3058 };
void *lbl_1_data_16C[7] = { 0, 0, fn_1_279C, fn_1_34F0, fn_1_34EC, fn_1_34F4, 0 };

/* Ring burst constructor. */
M701RING *fn_1_281C(M701RING *thisP, ANIMDATA *anim, Vec *pos, s32 maxCnt, s32 layer, s32 unk7C, f32 life,
    s32 colorIdx, s32 mode)
{
    M701EFFECT *eff = &thisP->eff;
    s32 model;
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *end;
    s32 i;
    f32 r;

    M701Effect_ctor(eff, anim, pos, maxCnt);
    thisP->eff.base.vtbl = lbl_1_data_154;
    thisP->time = 0.0f;
    thisP->life = life;
    thisP->unk7C = unk7C;
    thisP->count = maxCnt;
    thisP->colorIdx = colorIdx;
    thisP->mode = mode;
    thisP->fading = 0;
    model = (s16)thisP->eff.model; // MATCH HACK
    thisP->eff.part = (HU3D_PARTICLE *)Hu3DData[(s16)model].hookData;
    thisP->eff.part->work = thisP;
    Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_2FFC);
    Hu3DParticleBlendModeSet(model, 1);
    Hu3DModelAttrSet(model, 1);
    Hu3DModelLayerSet(model, layer);
    Hu3DModelPosSet(model, pos->x, pos->y, pos->z);
    r = fn_1_21E54(0.0f, 360.0f);
    Hu3DModelCameraSet(model, 1);
    p = thisP->eff.part->data;
    end = &thisP->eff.part->data[thisP->eff.part->maxCnt];
    for (i = 0; p != end;) {
        fn_1_2AF4(thisP, p, model, i, thisP->colorIdx);
        p += 1;
        i += 1;
    }
    thisP->eff.unk1C.x = 0.0f;
    thisP->eff.unk1C.y = 0.0f;
    thisP->eff.unk1C.z = 0.0f;
    thisP->eff.unk2C = 0.0f;
    thisP->eff.unk30 = 0;
    thisP->eff.frame = 0;
    M701_SET_CB(thisP->cb, lbl_1_data_148);
    return thisP;
}


/* Ring / cone particle colours per instrument (colorIdx 1-5), and the white ring. */
const GXColor lbl_1_rodata_128[5][2] = {
    { { 0xCC, 0x00, 0x00, 0x16 }, { 0xCC, 0x00, 0x00, 0x08 } },
    { { 0x00, 0x22, 0xCC, 0x16 }, { 0x00, 0x22, 0xCC, 0x08 } },
    { { 0x00, 0xCC, 0x22, 0x16 }, { 0x00, 0xCC, 0x22, 0x08 } },
    { { 0x00, 0xCC, 0xCC, 0x16 }, { 0x00, 0xCC, 0xCC, 0x08 } },
    { { 0xCC, 0xCC, 0x22, 0x16 }, { 0xCC, 0xCC, 0x88, 0x08 } },
};
const GXColor lbl_1_rodata_150 = { 0xFF, 0xFF, 0xFF, 0x16 };
/* Channel reads go through a non-const view: a const u8 read adds a clrlwi before each store. */
#define M701_RING_COLOR(idx, i) (((GXColor *)lbl_1_rodata_128[(idx) - 1])[i])

/* Particle init: the first 36 sit on a radius-20 ring (10 degrees apart), the other 12 on a cone (30 degrees apart). */
void fn_1_2AF4(M701RING *thisP, HU3D_PARTICLE_DATA *p, s16 model, s32 idx, s32 colorIdx)
{
    u8 n = idx;

    Hu3DModelAttrReset(model, 1);
    p->time = n;
    p->parManId = 0;
    if (p->time <= 35) {
        p->accel.y = n * 10;
        p->accel.x = 20.0f;
        p->pos.x = p->accel.x * cos(M_PI * p->accel.y / 180.0);
        p->pos.y = 0.0f;
        p->pos.z = p->accel.x * sin(M_PI * p->accel.y / 180.0);
        if (thisP->mode == 0) {
            p->color.r = M701_RING_COLOR(colorIdx, 0).r;
            p->color.g = M701_RING_COLOR(colorIdx, 0).g;
            p->color.b = M701_RING_COLOR(colorIdx, 0).b;
            p->color.a = M701_RING_COLOR(colorIdx, 0).a;
        } else {
            p->color.r = ((GXColor *)&lbl_1_rodata_150)->r;
            p->color.g = ((GXColor *)&lbl_1_rodata_150)->g;
            p->color.b = ((GXColor *)&lbl_1_rodata_150)->b;
            p->color.a = ((GXColor *)&lbl_1_rodata_150)->a;
        }
        p->scale = 50.0f;
        p->zRot = 0.0f;
    } else {
        p->vel.x = 68.0f;
        p->vel.y = 0.0f;
        p->accel.x = 10.0f;
        p->accel.y = (n - 36) * 30;
        p->pos.x = p->accel.x * cos(M_PI * p->accel.y / 180.0);
        p->pos.y = 0.0f;
        p->pos.z = p->accel.x * sin(M_PI * p->accel.y / 180.0);
        p->color.r = M701_RING_COLOR(colorIdx, 1).r;
        p->color.g = M701_RING_COLOR(colorIdx, 1).g;
        p->color.b = M701_RING_COLOR(colorIdx, 1).b;
        p->color.a = M701_RING_COLOR(colorIdx, 1).a;
        p->scale = 50.0f;
    }
    p->vel.z = 0.0f;
    n++;
    if (n >= 48) {
        n = 0;
    }
}


M701RING *fn_1_2EA0(M701RING *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->eff.base.vtbl = lbl_1_data_154;
        if (thisP != 0) {
            thisP->eff.base.vtbl = lbl_1_data_16C;
            thisP->eff.part->work = 0;
            Hu3DModelKill(thisP->eff.model);
            fn_1_1B5AC(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Ring update: run the delegate, delete when no particle is left, start fading after life seconds. */
#pragma cplusplus on
extern "C" void fn_1_2F2C(M701RING *this_)
{
    if (fn_1_11F24(&this_->cb)) {
        (((M701PtmfObj *)this_)->*(*(M701PTMFN0 *)&this_->cb))();
    }
    if (this_->count == 0) {
        M701Obj_Delete(&this_->eff.base);
    }
    this_->eff.frame++;
    this_->time += 1.0 / 60.0;
    if (!(this_->life > this_->time)) {
        this_->fading = 1;
        Hu3DModelAttrReset(this_->eff.model, 1);
    }
}
#pragma cplusplus reset


/* Particle hook: forwards to the owner's virtual draw (slot 5). */
#pragma cplusplus on
/* C++ view of M701OBJ for its particle callback, the fourth virtual. */
class M701ParticleV {
public:
    void *link[2];
    virtual ~M701ParticleV() = 0;
    virtual void unk0C() = 0;
    virtual void unk10() = 0;
    virtual void updateParticles(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx) = 0;
};

extern "C" void fn_1_2FFC(HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    M701ParticleV *obj = (M701ParticleV *)part->work;

    obj->updateParticles(model, part, mtx);
}
#pragma cplusplus reset


void fn_1_3058(M701RING *thisP, HU3D_MODEL *model, HU3D_PARTICLE *part, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p = part->data;
    HU3D_PARTICLE_DATA *end = &part->data[part->maxCnt];

    if (thisP->fading == 1) {
        for (; p != end; p++) {
            if (p->time <= 35) {
                fn_1_3104(thisP, p);
            } else {
                fn_1_32AC(thisP, p);
            }
        }
    }
    DCStoreRangeNoSync(part->data, part->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}


/* Ring particle: spread out to radius 100 (mode 0, +5 a frame) or 200 (+10), fading the alpha. */
void fn_1_3104(M701RING *thisP, HU3D_PARTICLE_DATA *p)
{
    f32 maxR = 0.0f;
    f32 step = 0.0f;

    if (p->vel.z != 1.0f) {
        if (thisP->mode == 0) {
            maxR = 100.0f;
            step = 5.0f;
        } else {
            maxR = 200.0f;
            step = 10.0f;
        }
        if (p->color.a >= 1) {
            p->color.a--;
        }
        if (p->accel.x <= maxR) {
            p->accel.x += step;
        } else if (p->vel.z == 0.0f) {
            p->color.a = 0;
            p->vel.z = 1.0f;
            thisP->count--;
        }
        p->pos.x = p->accel.x * cos(M_PI * p->accel.y / 180.0);
        p->pos.z = p->accel.x * sin(M_PI * p->accel.y / 180.0);
    }
}


/* Cone particle: fade in to vel.x alpha, then out; radius grows to 400 and the size pulses 50..100. */
void fn_1_32AC(M701RING *thisP, HU3D_PARTICLE_DATA *p)
{
    if (p->vel.z != 1.0f) {
        if (p->vel.y == 0.0f) {
            p->color.a += 8;
            if (p->color.a >= p->vel.x) {
                p->vel.y = 1.0f;
            }
        } else if (p->vel.y == 1.0f) {
            p->color.a -= 2;
            if (p->color.a <= 2) {
                p->vel.z = 1.0f;
                p->color.a = 0;
                thisP->count--;
            }
        }
        if (p->accel.x <= 400.0f) {
            p->accel.x += 5.0f;
        }
        if (p->parManId == 0) {
            p->scale += 20.0f;
            if (p->scale >= 100.0f) {
                p->parManId = 1;
            }
        }
        if (p->parManId == 1) {
            p->scale -= 20.0f;
            if (p->scale <= 50.0f) {
                p->parManId = 0;
            }
        }
        p->pos.x = p->accel.x * cos(M_PI * p->accel.y / 180.0);
        p->pos.z = p->accel.x * sin(M_PI * p->accel.y / 180.0);
    }
}

#pragma dont_inline on

void fn_1_34EC(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_34F0(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_34F4(void)
{
}
#pragma dont_inline reset


/* Static init of this source file's copy of the shared header constants. */
void fn_1_34F8(void)
{
    lbl_1_bss_18 = SecToFrames(30);
    lbl_1_bss_1C = 0.27240694f;
}


/* Loads and locks a sprite animation from the minigame data directory. */
static inline ANIMDATA *M701_AnimLoad(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(*(s32 volatile *)&dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

ANIMDATA *fn_1_3540(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(*(s32 volatile *)&dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}


/* Effect animation data numbers. */
const s32 lbl_1_rodata_1B0[6] = { 0x50001B, 0x50001F, 0x50001D, 0x50001E, 0x50001C, 0x500020 };

/* Loads the effect animations. */
M701ANIMBANK *fn_1_358C(M701ANIMBANK *thisP)
{
    M701INTVEC *self;
    M701INTVEC *vec;
    s32 i;

    lbl_1_bss_20 = thisP;
    self = &thisP->anims;
    vec = self;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    for (i = 0; i < 6; i++) {
        s32 dataNum = lbl_1_rodata_1B0[i];
        ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
        ANIMDATA *val;
        ANIMDATA *val1;
        ANIMDATA *val2;
        s32 **dp;
        s32 *at;

        HuSprAnimLock(anim);
        val = anim;
        val1 = val;
        val2 = val1;
        dp = &thisP->anims.data;
        at = *dp + thisP->anims.count;
        VecInsert(&thisP->anims, at, 1, (s32 *)&val2);
    }
    return thisP;
}

#pragma dont_inline on

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_3668(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_36FC(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset


M701ANIMBANK *fn_1_3788(M701ANIMBANK *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                if (thisP != 0) {
                    {
                        s32 **p = &thisP->anims.data;

                        if (*p != 0) {
                            s32 **q = &thisP->anims.data;
                            s32 *data = *q;

                            OpDelete(data);
                        }
                    }
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_20 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Spawns a ring burst using effect animation 5. */
/* Element i of the bank's animation vector, as an ANIMDATA slot. */
static inline ANIMDATA **M701Bank_AnimAt(M701INTVEC *v, s32 i)
{
    s32 **p = &v->data;

    return (ANIMDATA **)(*p + i);
}

void fn_1_383C(M701ANIMBANK *bank, Vec *pos, s32 maxCnt, s32 layer, s32 unk7C, f32 life, s32 colorIdx, s32 mode)
{
    M701RING *ring = OpNew(sizeof(M701RING));

    if (ring != 0) {
        ring = fn_1_281C(ring, *M701Bank_AnimAt(&bank->anims, 5), pos, maxCnt, layer, unk7C, life, colorIdx, mode);
    }
}

#pragma dont_inline on

M701INTVEC *fn_1_38EC(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
#pragma dont_inline off
#pragma auto_inline reset
void VecInsert(M701INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M701INTVEC *volatile av;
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
        M701INTVEC *volatile vt = vec;
        volatile u32 m1 = 0x3FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        max = m3;
    }
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], (void *)("vector::insert length error\n"));
        fn_800F6464();
    }
    {
        M701INTVEC *volatile cv = vec;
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
        M701INTVEC *volatile ca = vec;
        M701INTVEC *volatile cb;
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
        M701INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = OpNew(cap * 4);
    if (ap == 0) {
        fprintf(&__files[2], (void *)("Memory allocation failure"));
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
        OpDelete(old);
    }
    vec->count = newCount;
    {
        M701INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}
#pragma auto_inline off
#pragma dont_inline on
#pragma dont_inline reset

#pragma dont_inline on

GAMESHELL *fn_1_3D28(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset


ANIMDATA *fn_1_3D84(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(*(s32 volatile *)&dataNum, 0x10000000, 2));

    return anim;
}


M701STAGE *fn_1_3DC8(M701STAGE *thisP)
{
    lbl_1_bss_3C = thisP;
    M701_VEC_INIT(&thisP->a);
    M701_VEC_INIT(&thisP->b);
    return thisP;
}

#pragma dont_inline on

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_3E40(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_3ED4(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_3F60(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_3FF4(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset


M701STAGE *fn_1_4080(M701STAGE *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->b != 0) {
            if (&thisP->b != 0) {
                if (&thisP->b != 0) {
                    s32 *const *p = &thisP->b.data;

                    if (*p != 0) {
                        s32 **q = &thisP->b.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                if (thisP != 0) {
                    s32 *const *p = &thisP->a.data;

                    if (*p != 0) {
                        s32 **q = &thisP->a.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_3C = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


void fn_1_4168(M701STAGE *thisP)
{
    void *p = OpNew(0x9C);

    if (p != 0) {
        p = fn_1_C9E4(p);
    }
}


/* Stage model data numbers of the twelve note pads. */
const s32 lbl_1_rodata_1C8[12] = { 0x50000F, 0x500010, 0x500011, 0x500012, 0x500013, 0x500014, 0x500015, 0x500016,
    0x500017, 0x500018, 0x500019, 0x50001A };
const Vec lbl_1_rodata_1F8 = { 0.0f, 4500.0f, 0.0f };
const Vec lbl_1_rodata_204 = { 0.0f, 0.0f, -300.0f };
/* Collision model pair for MgActorColMapInit. */
typedef struct M701ColPair_s {
    /* 0x00 */ s16 model[2];
} M701COLPAIR;
const M701COLPAIR lbl_1_rodata_210 = { { 0, 0 } };

static inline s16 M701Mdl_Model(M701MODELREC *m)
{
    return (s32)m->model; // MATCH HACK
}

/* Stage: four models (0x500003 field, 0x500004, 0x500001 and 0x500002 collision), shadow and collision map. */
void fn_1_41AC(M701STAGE *thisP)
{
    M701MODELREC *m0;
    M701MODELREC *m1;
    M701MODELREC *m2;
    M701MODELREC *m3;
    M701MODELREC *p0;
    M701MODELREC *p1;
    M701MODELREC *p2;
    M701MODELREC *p3;
    Vec target;
    Vec pos;
    Vec dir;
    Vec shadowPos;
    Vec up;
    M701COLPAIR col;
    COL_ATTRPARAM param;

    p0 = OpNew(sizeof(M701MODELREC));
    if (p0 != 0) {
        p0 = fn_1_1F1A0(p0, 0x500003);
    }
    m0 = p0;
    p1 = OpNew(sizeof(M701MODELREC));
    if (p1 != 0) {
        p1 = fn_1_1F1A0(p1, 0x500004);
    }
    m1 = p1;
    p2 = OpNew(sizeof(M701MODELREC));
    if (p2 != 0) {
        p2 = fn_1_1F1A0(p2, 0x500001);
    }
    m2 = p2;
    p3 = OpNew(sizeof(M701MODELREC));
    if (p3 != 0) {
        p3 = fn_1_1F1A0(p3, 0x500002);
    }
    m3 = p3;
    M701_VecPush(&thisP->b, (s32 *)&m0);
    M701_VecPush(&thisP->b, (s32 *)&m1);
    M701_VecPush(&thisP->b, (s32 *)&m2);
    M701_VecPush(&thisP->b, (s32 *)&m3);
    fn_1_1F9E0(m0, 1);
    fn_1_1FA18(m0, 1);
    fn_1_201CC(m0);
    fn_1_1FB04(m0, 0);
    fn_1_1F9E0(m1, 1);
    fn_1_1FA18(m1, 1);
    fn_1_1FB04(m1, 0);
    fn_1_1F64C(m0, 0x40000041);
    fn_1_1F64C(m1, 0x40000041);
    fn_1_1F64C(m2, 1);
    fn_1_1F64C(m3, 1);
    fn_1_1F9A8(m2, 0.5f);
    fn_1_1F9E0(m2, 1);
    fn_1_1FA18(m2, 1);
    fn_1_1F9E0(m3, 3);
    target = lbl_1_rodata_1F8;
    pos = lbl_1_rodata_204;
    PSVECSubtract(&pos, &target, &dir);
    PSVECNormalize(&dir, &dir);
    Hu3DShadowCreate(30.0f, 1000.0f, 8000.0f);
    PSVECScale(&dir, &shadowPos, -2500.0f);
    PSVECAdd(&shadowPos, &pos, &shadowPos);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    Hu3DShadowPosSet(&shadowPos, &up, &pos);
    Hu3DShadowColSet(0, 0, 0x40);
    Hu3DShadowSizeSet(0x100);
    Hu3DShadowTPLvlSet(0.3f);
    col = lbl_1_rodata_210;
    col.model[0] = M701Mdl_Model(m2);
    col.model[1] = M701Mdl_Model(m3);
    MgActorColMapInit(col.model, 2, 0x28);
    MgActorColMapMaskSet(0, 0x1111);
    MgActorColMapMaskSet(1, 0x11110000);
    param.type = 1;
    param.speed = 1.0f;
    param.yDeviate = 0.0f;
    param.maxDot = 1.0f;
    param.attr = 0;
    MgActorColMapAttrParamSet(&param, 1);
}


/* Spawns the four players. */
void fn_1_45CC(M701STAGE *thisP)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        void *p = OpNew(sizeof(M701PLAYER));

        if (p != 0) {
            p = fn_1_B564(p, i);
        }
    }
}


#pragma dont_inline on
void fn_1_4630(M701STAGE *thisP)
{
    M701ANIMBANK *p = OpNew(sizeof(M701ANIMBANK));

    if (p != 0) {
        p = fn_1_358C(p);
    }
}
#pragma dont_inline reset


/* Spawns the ten instruments: two sets of five kinds (bits 0x1, 0x10, 0x100, 0x1000, 0x10000). */
void fn_1_4674(M701STAGE *thisP)
{
    s32 i;
    void *p1;
    void *p2;
    void *p3;
    void *p4;
    void *p5;

    for (i = 0; i < 2; i++) {
        p1 = OpNew(0x98);
        if (p1 != 0) {
            p1 = fn_1_6F64(p1, i * 5, 1, 0x1);
        }
        p2 = OpNew(0x98);
        if (p2 != 0) {
            p2 = fn_1_6F64(p2, i * 5 + 1, 2, 0x10);
        }
        p3 = OpNew(0x98);
        if (p3 != 0) {
            p3 = fn_1_6F64(p3, i * 5 + 2, 3, 0x100);
        }
        p4 = OpNew(0x98);
        if (p4 != 0) {
            p4 = fn_1_6F64(p4, i * 5 + 3, 4, 0x1000);
        }
        p5 = OpNew(0x98);
        if (p5 != 0) {
            p5 = fn_1_6F64(p5, i * 5 + 4, 5, 0x10000);
        }
    }
}


void fn_1_47A0(M701STAGE *thisP)
{
    void *p1;
    void *p2;

    p1 = OpNew(0xC);
    if (p1 != 0) {
        p1 = fn_1_CFC0(p1);
    }
    p2 = OpNew(0x74);
    if (p2 != 0) {
        p2 = fn_1_D224(p2);
    }
}


void fn_1_480C(M701STAGE *thisP)
{
    s32 i;
    void *p1;
    void *p2;
    void *p3;
    void *p4;

    for (i = 0; i < 12; i++) {
        p1 = OpNew(0x5C);
        if (p1 != 0) {
            p1 = fn_1_9410(p1, i, lbl_1_rodata_1C8[i]);
        }
    }
    p2 = OpNew(0x48);
    if (p2 != 0) {
        p2 = fn_1_9F54(p2, 0, 0x50000D);
    }
    p3 = OpNew(0x48);
    if (p3 != 0) {
        p3 = fn_1_9F54(p3, 1, 0x50000E);
    }
    p4 = OpNew(0x154);
    if (p4 != 0) {
        p4 = fn_1_A744(p4, 0x50000A);
    }
}


void fn_1_4904(void)
{
    lbl_1_bss_28 = SecToFrames(30);
    lbl_1_bss_2C = 0.27240694f;
}

#pragma dont_inline on

GAMESHELL *fn_1_494C(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_3C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset


ANIMDATA *fn_1_49A8(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(*(s32 volatile *)&dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}


/* Sound ids of a shared header (unreferenced copy in this source file). */
const s32 lbl_1_rodata_238[31] = { 0x4D5, 0x4D6, 0x4D7, 0x4D8, 0x4D9, 0x4DA, 0x4E6, 0x4E7, 0x4E9, 0x4EA, 0x4EB, 0x4EC,
    0x4ED, 0x4EE, 0x4F4, 0x4F3, 0x4F2, 0x4F1, 0x4F0, 0x4EF, 0x4DB, 0x4DD, 0x4DF, 0x4E1, 0x4E3, 0x4E5, 0x4DC, 0x4DE,
    0x4E0, 0x4E2, 0x4E4 };
/* Start positions of the instruments (slots 6-9 unused). */
const Vec lbl_1_rodata_2B4[10] = {
    { 540.0f, 700.0f, 0.0f },
    { 520.0f, 1450.0f, -100.0f },
    { 520.0f, 1800.0f, -220.0f },
    { 480.0f, 2550.0f, -275.0f },
    { 440.0f, 2900.0f, -355.0f },
    { 380.0f, 3250.0f, -415.0f },
};
/* Glow colour and model data number per instrument kind. */
const GXColor lbl_1_rodata_32C[5] = {
    { 0xCC, 0x00, 0x00, 0x88 },
    { 0x66, 0x22, 0xCC, 0x88 },
    { 0x00, 0xCC, 0x22, 0x88 },
    { 0x00, 0xCC, 0xCC, 0x88 },
    { 0xCC, 0xCC, 0x22, 0x88 },
};
const s32 lbl_1_rodata_340[5] = { 0x500005, 0x500006, 0x500007, 0x500008, 0x500009 };
const Vec lbl_1_rodata_354 = { 0.5f, 0.5f, 0.5f };
const Vec lbl_1_rodata_360 = { -45.0f, 0.0f, 0.0f };
const GXColor lbl_1_rodata_36C = { 0x88, 0x88, 0x88, 0xAA };

M701DELEGATE lbl_1_data_1F8 = { 0, -1, fn_1_5198 };

/* The instrument's model record. */
static inline M701MODELREC *M701Note_Mdl(M701NOTE *thisP)
{
    return thisP->mdl;
}

static inline ANIMDATA *M701Note_AnimLoad(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

/* Instrument base constructor: model dataNum, glow particle (0x500021), kind and mask bit. */
static inline void M701_VecInit(M701INTVEC *vec)
{
    M701INTVEC *vt = vec;
    M701INTVEC *v = vt;

    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}

M701NOTE *fn_1_49F4(M701NOTE *thisP, s32 dataNum, s32 kind, u32 bit)
{
    s32 waitAir;
    s32 waitGround;
    Vec scale;
    Vec rot;
    M701MODELREC *p;
    M701MODELREC *nw;
    M701MODELREC *old;
    s32 glow;

    fn_1_1B4D0(&thisP->base, 3);
    fn_1_16C14(&thisP->lsn);
    thisP->base.vtbl = lbl_1_data_294;
    thisP->lsn = (u8 *)lbl_1_data_294 + 0x10;
    thisP->mdl = 0;
    thisP->speed = 4.0f;
    waitAir = SecToFramesF32(fn_1_21E54(0.2f, 0.5f));
    thisP->waitAir = waitAir;
    waitGround = SecToFramesF32(1.5f);
    thisP->waitGround = waitGround;
    thisP->radius = 80.0f;
    thisP->alpha = 0.0f;
    thisP->startY = 0.0f;
    thisP->catchable = 0;
    thisP->unk69 = 0;
    thisP->grounded = 0;
    M701_VecInit(&thisP->vec);
    fn_1_16D1C(&thisP->lsn, 0);
    scale = lbl_1_rodata_354;
    rot = lbl_1_rodata_360;
    if ((p = OpNew(sizeof(M701MODELREC))) != 0) {
        p = fn_1_1F1A0(p, *(s32 volatile *)&dataNum);
    }
    nw = p;
    if (thisP->mdl != nw) {
        old = thisP->mdl;
        if (old != 0) {
            if (old != 0) {
                fn_1_1F604(old, -1);
            }
            OpDelete(old);
        }
        thisP->mdl = nw;
    }
    thisP->bit = bit;
    fn_1_200A4(M701Note_Mdl(thisP));
    fn_1_1FA18(M701Note_Mdl(thisP), 1);
    fn_1_1F9E0(M701Note_Mdl(thisP), 5);
    thisP->kind = kind;
    thisP->slot = 0;
    thisP->ground.x = 0.0f;
    thisP->ground.y = 0.0f;
    thisP->ground.z = 0.0f;
    M701_SET_CB(thisP->cb, lbl_1_data_1F8);
    thisP->vel.x = 0.0f;
    thisP->vel.y = -3.0f;
    thisP->vel.z = 0.0f;
    fn_1_1F918(M701Note_Mdl(thisP), &scale);
    fn_1_1F76C(M701Note_Mdl(thisP), &thisP->pos);
    fn_1_1F7FC(M701Note_Mdl(thisP), &rot);
    fn_1_1F9A8(M701Note_Mdl(thisP), thisP->alpha);
    thisP->prevPos.x = thisP->pos.x;
    thisP->prevPos.y = thisP->pos.y;
    thisP->prevPos.z = thisP->pos.z;
    fn_1_1F64C(M701Note_Mdl(thisP), 1);
    thisP->glowAnim = M701Note_AnimLoad(0x500021);
    glow = Hu3DParticleCreate(thisP->glowAnim, 1);
    Hu3DParticleBlendModeSet(glow, 1);
    Hu3DModelLayerSet(glow, 4);
    Hu3DModelCameraSet(glow, 1);
    Hu3DModelPosSet(glow, 0.0f, 0.0f, 0.0f);
    thisP->glowPart = (HU3D_PARTICLE *)Hu3DData[(s16)glow].hookData;
    thisP->glow = glow;
    {
        Vec *v = &thisP->glowPart->data->pos;

        v->x = 0.0f;
        v->y = 0.0f;
        v->z = 0.0f;
    }
    {
        Vec *v = &thisP->glowPart->data->vel;

        v->x = 0.0f;
        v->y = 0.0f;
        v->z = 0.0f;
    }
    {
        GXColor *c = &thisP->glowPart->data->color;

        c->r = ((GXColor *)&lbl_1_rodata_36C)->r;
        c->g = ((GXColor *)&lbl_1_rodata_36C)->g;
        c->b = ((GXColor *)&lbl_1_rodata_36C)->b;
        c->a = ((GXColor *)&lbl_1_rodata_36C)->a;
    }
    thisP->glowPart->data->scale = 150.0f;
    thisP->glowPart->data->zRot = 0.017453292f * fn_1_21E1C(360.0f);
    thisP->blink = 0;
    return thisP;
}

#pragma dont_inline on

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_4F0C(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_4FA0(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset


M701NOTE *fn_1_502C(M701NOTE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_294;
        thisP->lsn = (u8 *)lbl_1_data_294 + 0x10;
        if (&thisP->vec != 0) {
            if (&thisP->vec != 0) {
                if (&thisP->vec != 0) {
                    s32 **p = &thisP->vec.data;

                    if (*p != 0) {
                        s32 **q = &thisP->vec.data;
                        s32 *data = *q;

                        OpDelete(data);
                    }
                }
            }
        }
        if (&thisP->mdl != 0) {
            M701MODELREC *m = thisP->mdl;

            if (m != 0) {
                if (m != 0) {
                    fn_1_1F604(m, -1);
                }
                OpDelete(m);
            }
        }
        fn_1_16C30(&thisP->lsn, 0);
        fn_1_1B5AC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Instrument update: run the state, place the model, fade it by height and check pick-ups. */
void fn_1_512C(register M701NOTE *thisP)
{
    M701MODELREC *mdl;

    asm {
        mr r3, thisP
        addi r12, thisP, 0x7C
        bl __ptmf_scall
        nop
    }
    mdl = thisP->mdl;
    fn_1_1F76C(mdl, &thisP->pos);
    fn_1_519C(thisP);
    if (thisP->catchable) {
        fn_1_63C0(thisP);
    }
}

#pragma dont_inline on

void fn_1_5198(void)
{
}
#pragma dont_inline reset


/* Fades the model in over the last 500 units above the landing point. */
/* Height above the ground where an instrument starts to fade in. */
static inline f32 M701_NoteFadeH(void)
{
    return 500.0f;
}

void fn_1_519C(M701NOTE *thisP)
{
    f32 above = thisP->pos.y - thisP->ground.y;
    f32 fallen = thisP->startY - thisP->pos.y;
    f32 span = thisP->startY - (thisP->ground.y + M701_NoteFadeH());

    if (above <= 500.0f) {
        thisP->alpha = 1.0f;
    } else if (span != 0.0f) {
        thisP->alpha = fallen / span;
    } else {
        thisP->alpha = 1.0f;
    }
    fn_1_1F9A8(M701Note_Mdl(thisP), thisP->alpha);
}


M701DELEGATE lbl_1_data_204 = { 0, -1, fn_1_5198 };

/* Glow pulse: alpha 2..0x88 and back. */
#define M701_NOTE_BLINK(thisP)                              \
    switch ((thisP)->blink) {                               \
    case 0:                                                \
        (thisP)->glowPart->data->color.a -= 2;              \
        if ((thisP)->glowPart->data->color.a <= 2) {        \
            (thisP)->blink = 1;                             \
        }                                                  \
        break;                                             \
    case 1:                                                \
        (thisP)->glowPart->data->color.a += 2;              \
        if ((thisP)->glowPart->data->color.a >= 0x88) {     \
            (thisP)->blink = 0;                             \
        }                                                  \
        break;                                             \
    }

/* State: falling (first drop); on landing burst three rings, respawn and idle. */
void fn_1_529C(M701NOTE *thisP)
{
    M701ANIMBANK *bank;
    M701ANIMBANK *a = lbl_1_bss_20;
    M701ANIMBANK *b = a;

    bank = b;
    {
        Vec pos = thisP->pos;
        Vec step = { 0.0f, 0.0f, 0.0f };
        s32 i;

        thisP->prevPos.x = thisP->pos.x;
        thisP->prevPos.y = thisP->pos.y;
        thisP->prevPos.z = thisP->pos.z;
        PSVECScale(&thisP->vel, &step, thisP->speed);
        PSVECAdd(&thisP->pos, &step, &thisP->pos);
        M701_NOTE_BLINK(thisP);
        Hu3DModelPosSet(thisP->glow, thisP->pos.x, thisP->pos.y, thisP->pos.z);
        if (thisP->pos.y <= thisP->ground.y) {
            for (i = 0; i < 3; i++) {
                fn_1_383C(bank, &thisP->pos, 36, 7, i, 2.0 * (0.016666666666666666 * i), thisP->kind, 0);
            }
            fn_1_580C(thisP);
            fn_1_1F64C(M701Note_Mdl(thisP), 1);
            M701_SET_CB(thisP->cb, lbl_1_data_204);
        }
    }
}


M701DELEGATE lbl_1_data_210 = { 0, -1, fn_1_55D8 };

/* State: waiting. In the air: respawn when waitAir runs out. On the ground: fall again after waitGround. */
void fn_1_54C4(M701NOTE *thisP)
{
    if (!thisP->grounded) {
        u8 done = 0;

        if (thisP->waitAir > 0 && --thisP->waitAir == 0) {
            done = 1;
        }
        if (done) {
            fn_1_580C(thisP);
        }
        return;
    } else {
        u8 done = 0;

        if (thisP->waitGround > 0 && --thisP->waitGround == 0) {
            done = 1;
        }
        if (done) {
            fn_1_1F684(M701Note_Mdl(thisP), 1);
            Hu3DModelAttrReset(thisP->glow, 1);
            M701_SET_CB(thisP->cb, lbl_1_data_210);
        }
    }
}


M701DELEGATE lbl_1_data_21C = { 0, -1, fn_1_54C4 };
const Vec lbl_1_rodata_3C8 = { 0.0f, 0.0f, 0.0f };

/* State: falling; on landing burst three rings, respawn hidden and wait. */
void fn_1_55D8(M701NOTE *thisP)
{
    M701ANIMBANK *bank;
    M701ANIMBANK *a = lbl_1_bss_20;
    M701ANIMBANK *b = a;

    bank = b;
    {
        Vec pos = thisP->pos;
        Vec step = { 0.0f, 0.0f, 0.0f };
        s32 i;

        thisP->prevPos.x = thisP->pos.x;
        thisP->prevPos.y = thisP->pos.y;
        thisP->prevPos.z = thisP->pos.z;
        PSVECScale(&thisP->vel, &step, thisP->speed);
        PSVECAdd(&thisP->pos, &step, &thisP->pos);
        M701_NOTE_BLINK(thisP);
        Hu3DModelPosSet(thisP->glow, thisP->pos.x, thisP->pos.y, thisP->pos.z);
        if (thisP->pos.y <= thisP->ground.y) {
            for (i = 0; i < 3; i++) {
                fn_1_383C(bank, &thisP->pos, 36, 7, i, 2.0 * (0.016666666666666666 * i), thisP->kind, 0);
            }
            fn_1_580C(thisP);
            fn_1_1F64C(M701Note_Mdl(thisP), 1);
            Hu3DModelAttrSet(thisP->glow, 1);
            M701_SET_CB(thisP->cb, lbl_1_data_21C);
        }
    }
}


/* Respawn: random spot above the stage, random slanted fall direction; ray-casts the landing point. */
static inline void M701Note_Respawn(M701NOTE *thisP)
{
    Vec pos = thisP->pos;
    Vec end = { 0.0f, 0.0f, 0.0f };
    Vec dir = { 0.0f, 0.0f, 0.0f };
    Vec start = { 0.0f, 0.0f, 0.0f };
    Vec ray;
    s32 waitAir;
    s32 waitGround;

    thisP->pos.x = fn_1_21E54(-800.0f, 800.0f);
    thisP->pos.y = fn_1_21E54(1200.0f, 1500.0f);
    thisP->pos.z = fn_1_21E54(-500.0f, 300.0f);
    thisP->vel.x = fn_1_21E54(-3.0f, 3.0f);
    thisP->vel.y = fn_1_21E54(-1.5f, -1.0f);
    thisP->vel.z = fn_1_21E54(-1.0f, 1.0f);
    if (thisP->vel.x != 0.0f && thisP->vel.y != 0.0f && thisP->vel.z != 0.0f) {
        PSVECNormalize(&thisP->vel, &dir);
    }
    dir.x = thisP->vel.x;
    dir.y = thisP->vel.y;
    dir.z = thisP->vel.z;
    end.x = thisP->vel.x;
    end.y = thisP->vel.y;
    end.z = thisP->vel.z;
    thisP->startY = thisP->pos.y;
    Hu3DModelPosSet(thisP->glow, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    ray = fn_1_6E6C(thisP, thisP->pos);
    start.x = ray.x;
    start.y = ray.y;
    start.z = ray.z;
    PSVECScale(&dir, &dir, 500.0f);
    PSVECAdd(&start, &dir, &end);
    waitGround = SecToFramesF32(1.0f);
    thisP->waitGround = waitGround;
    waitAir = SecToFramesF32(fn_1_21E54(0.1f, 0.3f));
    thisP->waitAir = waitAir;
    if (ColMapPolyGet(&start, &end, 0x11110000, &thisP->ground, NULL, NULL, NULL, NULL)) {
        thisP->grounded = 1;
        thisP->ground.y += 50.0f;
    } else {
        thisP->grounded = 0;
        thisP->ground.x = 0.0f;
        thisP->ground.y = 300.0f;
        thisP->ground.z = 0.0f;
    }
}

void fn_1_580C(M701NOTE *thisP)
{
    Vec pos = thisP->pos;
    Vec end = { 0.0f, 0.0f, 0.0f };
    Vec dir = { 0.0f, 0.0f, 0.0f };
    Vec start = { 0.0f, 0.0f, 0.0f };
    Vec ray;
    s32 waitGround;
    s32 waitAir;

    thisP->pos.x = fn_1_21E54(-800.0f, 800.0f);
    thisP->pos.y = fn_1_21E54(1200.0f, 1500.0f);
    thisP->pos.z = fn_1_21E54(-500.0f, 300.0f);
    thisP->vel.x = fn_1_21E54(-3.0f, 3.0f);
    thisP->vel.y = fn_1_21E54(-1.5f, -1.0f);
    thisP->vel.z = fn_1_21E54(-1.0f, 1.0f);
    if (thisP->vel.x != 0.0f && thisP->vel.y != 0.0f && thisP->vel.z != 0.0f) {
        PSVECNormalize(&thisP->vel, &dir);
    }
    dir.x = thisP->vel.x;
    dir.y = thisP->vel.y;
    dir.z = thisP->vel.z;
    end.x = thisP->vel.x;
    end.y = thisP->vel.y;
    end.z = thisP->vel.z;
    thisP->startY = thisP->pos.y;
    Hu3DModelPosSet(thisP->glow, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    ray = fn_1_6E6C(thisP, thisP->pos);
    start.x = ray.x;
    start.y = ray.y;
    start.z = ray.z;
    PSVECScale(&dir, &dir, 500.0f);
    PSVECAdd(&start, &dir, &end);
    waitGround = SecToFramesF32(1.0f);
    thisP->waitGround = waitGround;
    waitAir = SecToFramesF32(fn_1_21E54(0.1f, 0.3f));
    thisP->waitAir = waitAir;
    if (ColMapPolyGet(&start, &end, 0x11110000, &thisP->ground, NULL, NULL, NULL, NULL)) {
        thisP->grounded = 1;
        thisP->ground.y += 50.0f;
    } else {
        thisP->grounded = 0;
        thisP->ground.x = 0.0f;
        thisP->ground.y = 300.0f;
        thisP->ground.z = 0.0f;
    }
}


M701DELEGATE lbl_1_data_228 = { 0, -1, fn_1_5198 };
M701DELEGATE lbl_1_data_234 = { 0, -1, fn_1_529C };
M701DELEGATE lbl_1_data_240 = { 0, -1, fn_1_5198 };
M701DELEGATE lbl_1_data_24C = { 0, -1, fn_1_54C4 };
M701DELEGATE lbl_1_data_258 = { 0, -1, fn_1_5198 };

/* Instrument event handler: 0 start (first six drop now, the rest respawn), 1 hide and respawn, 3 start falling
   after slot seconds (catchable from now on), 4 burst and respawn. */
void fn_1_5B68(M701NOTE *thisP, M701MSG *msg)
{
    switch (msg->type) {
    case 0:
        if (thisP->slot >= 6) {
            M701Note_Respawn(thisP);
            M701_SET_CB(thisP->cb, lbl_1_data_228);
        } else {
            fn_1_1F684(M701Note_Mdl(thisP), 1);
            M701_SET_CB(thisP->cb, lbl_1_data_234);
        }
        break;
    case 1:
        fn_1_1F64C(M701Note_Mdl(thisP), 1);
        Hu3DModelAttrSet(thisP->glow, 1);
        M701Note_Respawn(thisP);
        M701_SET_CB(thisP->cb, lbl_1_data_240);
        break;
    case 3: {
        s32 wait = fn_1_2658(thisP->slot);

        thisP->waitGround = wait;
        M701_SET_CB(thisP->cb, lbl_1_data_24C);
        thisP->catchable = 1;
        break;
    }
    case 4:
        fn_1_6A50(thisP);
        fn_1_1F64C(M701Note_Mdl(thisP), 1);
        M701_SET_CB(thisP->cb, lbl_1_data_258);
        break;
    }
}


M701DELEGATE lbl_1_data_264 = { 0, -1, fn_1_54C4 };
/* Instrument and base vtables (listener sub-table at +0x10). */
void *lbl_1_data_270[9] = { 0, 0, fn_1_739C, fn_1_512C, 0, 0, fn_1_75E0, fn_1_75D8, fn_1_5B68 };
void *lbl_1_data_294[9] = { 0, 0, fn_1_502C, fn_1_512C, 0, 0, fn_1_75D0, fn_1_75D8, fn_1_5B68 };

/* Pick-up check against the four players: burst, add the bit to the mask (sound 0x4E8, rumble for humans), light the
   score icon, respawn hidden and wait. Returns 1 if someone touched it. */
/* Singleton getters: the original reads each singleton through an untyped instance accessor and a
 * typed wrapper, which is what gives the -O0 copy chain `lwz rA,g. */
static inline void *M701_StateInst(void)
{
    return lbl_1_bss_8;
}
static inline M701STATE *M701_State(void)
{
    return (M701STATE *)M701_StateInst();
}
static inline void *M701_HudInst(void)
{
    return lbl_1_bss_30;
}
static inline M701HUD *M701_Hud(void)
{
    return (M701HUD *)M701_HudInst();
}
static inline void *M701_BankInst(void)
{
    return lbl_1_bss_20;
}
static inline M701ANIMBANK *M701_Bank(void)
{
    return (M701ANIMBANK *)M701_BankInst();
}

s32 fn_1_63C0(M701NOTE *thisP)
{
    M701STATE *st = M701_State();
    M701HUD *boxes = M701_Hud();
    M701ANIMBANK *bank = M701_Bank();
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        f32 reach = 60.000004f + thisP->radius;
        s32 all = 0x11111111;
        M701PREC *rec = &st->rec[i];

        if (sqrt(PSVECSquareDistance(&rec->pos, &thisP->pos)) <= reach) {
            for (j = 0; j < 3; j++) {
                fn_1_383C(bank, &thisP->pos, 48, 7, j, 2.0 * (0.016666666666666666 * j), thisP->kind, 1);
            }
            all = rec->mask & thisP->bit;
            if (all == 0) {
                fn_1_F2DC(1, 0x4E8, &thisP->pos);
                rec->mask |= thisP->bit;
                if (!rec->iscom) {
                    omVibrate(i, 30, 4, 4);
                }
            }
            fn_1_DA44(boxes, i, thisP->kind + 5);
            M701Note_Respawn(thisP);
            fn_1_1F64C(M701Note_Mdl(thisP), 1);
            Hu3DModelAttrSet(thisP->glow, 1);
            M701_SET_CB(thisP->cb, lbl_1_data_264);
            return 1;
        }
    }
    return 0;
}


/* Burst (48 particles) and respawn. */
void fn_1_6A50(M701NOTE *thisP)
{
    M701ANIMBANK *bank = M701_Bank();

    fn_1_383C(bank, &thisP->pos, 48, 7, 2, 0.06666667f, thisP->kind, 0);
    M701Note_Respawn(thisP);
}


const Vec lbl_1_rodata_44C = { 0.0f, 0.0f, 0.0f };

/* Ground height under the segment start-end (raised by 50), or 0. */
static inline f32 M701Note_GroundY(M701NOTE *thisP, Vec start, Vec end)
{
    Vec hit = lbl_1_rodata_44C;

    if (ColMapPolyGet(&start, &end, 0x11110000, &hit, NULL, NULL, NULL, NULL)) {
        return hit.y += 50.0f;
    }
    return hit.y;
}

f32 fn_1_6DDC(M701NOTE *thisP, Vec *start, Vec *end)
{
    Vec hit = lbl_1_rodata_44C;

    if (ColMapPolyGet(*(Vec *volatile *)&start, *(Vec *volatile *)&end, 0x11110000, &hit, NULL, NULL, NULL, NULL)) {
        return hit.y += 50.0f;
    }
    return hit.y;
}


const Vec lbl_1_rodata_458 = { 0.0f, 0.0f, 0.0f };

/* Point on the fall line at height 500 (the ray start for the landing test). */
static inline Vec M701Note_FallStart(M701NOTE *thisP)
{
    Vec r = lbl_1_rodata_458;
    Vec v = thisP->vel;
    f32 dy = 0.0f;
    f32 t = 0.0f;

    dy = thisP->pos.y - 500.0f;
    t = dy / v.y;
    {
        f32 s = t;

        PSVECScale(&v, &v, s);
    }
    PSVECSubtract(&thisP->pos, &v, &r);
    return r;
}

Vec fn_1_6E6C(M701NOTE *thisP, Vec pos)
{
    Vec r = lbl_1_rodata_458;
    Vec v = thisP->vel;
    f32 dy = 0.0f;
    f32 t = 0.0f;

    dy = thisP->pos.y - 500.0f;
    t = dy / v.y;
    PSVECScale(&v, &v, t);
    PSVECSubtract(&thisP->pos, &v, &r);
    return r;
}


const Vec lbl_1_rodata_464 = { 0.0f, 0.0f, 0.0f };
const Vec lbl_1_rodata_470 = { 0.0f, 0.0f, 0.0f };

/* Instrument constructor: kind 1-5 picks the model and glow colour; starts at its slot position. */
/* Ray start for a note at pos (unused: FallStart reads this->pos). */
static inline Vec M701Note_RayStart(M701NOTE *thisP, Vec pos)
{
    return M701Note_FallStart(thisP);
}

M701NOTE *fn_1_6F64(M701NOTE *thisP, s32 slot, s32 kind, u32 bit)
{
    Vec pos;
    Vec end;
    Vec dir;
    Vec start;
    Vec ray;

    fn_1_49F4(thisP, lbl_1_rodata_340[kind - 1], kind, bit);
    thisP->base.vtbl = lbl_1_data_270;
    thisP->lsn = (u8 *)lbl_1_data_270 + 0x10;
    thisP->slot = slot;
    pos = thisP->pos;
    end = lbl_1_rodata_464;
    dir = thisP->vel;
    start = lbl_1_rodata_470;
    fn_1_1F960(M701Note_Mdl(thisP), 0.6f);
    thisP->pos.x = lbl_1_rodata_2B4[slot].x;
    thisP->pos.y = lbl_1_rodata_2B4[slot].y;
    thisP->pos.z = lbl_1_rodata_2B4[slot].z;
    if (thisP->vel.x != 0.0f && thisP->vel.y != 0.0f && thisP->vel.z != 0.0f) {
        PSVECNormalize(&thisP->vel, &dir);
    }
    end.x = thisP->vel.x;
    end.y = thisP->vel.y;
    end.z = thisP->vel.z;
    dir.x = thisP->vel.x;
    dir.y = thisP->vel.y;
    dir.z = thisP->vel.z;
    ray = M701Note_RayStart(thisP, thisP->pos);
    start.x = ray.x;
    start.y = ray.y;
    start.z = ray.z;
    PSVECScale(&dir, &dir, 500.0f);
    PSVECAdd(&start, &dir, &end);
    thisP->ground.y = M701Note_GroundY(thisP, start, end);

    {
        GXColor *c = &thisP->glowPart->data->color;

        c->r = ((GXColor *)&lbl_1_rodata_32C[kind - 1])->r;
        c->g = ((GXColor *)&lbl_1_rodata_32C[kind - 1])->g;
        c->b = ((GXColor *)&lbl_1_rodata_32C[kind - 1])->b;
        c->a = ((GXColor *)&lbl_1_rodata_32C[kind - 1])->a;
    }
    return thisP;
}


M701NOTE *fn_1_739C(M701NOTE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_270;
        thisP->lsn = (u8 *)lbl_1_data_270 + 0x10;
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_294;
            thisP->lsn = (u8 *)lbl_1_data_294 + 0x10;
            if (&thisP->vec != 0) {
                if (&thisP->vec != 0) {
                    if (&thisP->vec != 0) {
                        s32 **p = &thisP->vec.data;

                        if (*p != 0) {
                            s32 **q = &thisP->vec.data;
                            s32 *data = *q;

                            OpDelete(data);
                        }
                    }
                }
            }
            if (&thisP->mdl != 0) {
                M701MODELREC *m = thisP->mdl;

                if (m != 0) {
                    if (m != 0) {
                        fn_1_1F604(m, -1);
                    }
                    OpDelete(m);
                }
            }
            fn_1_16C30(&thisP->lsn, 0);
            fn_1_1B5AC(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on

M701MODELHOLDER *fn_1_74C0(M701MODELHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        M701MODELREC *m = thisP->mdl;

        if (m != 0) {
            if (m != 0) {
                fn_1_1F604(m, -1);
            }
            OpDelete(m);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset


/* Static init: header constants of this source file, then the game timing (2 s, 210 frames). */
void fn_1_753C(void)
{
    lbl_1_bss_40 = SecToFrames(30);
    lbl_1_bss_44 = 0.27240694f;
    lbl_1_bss_48 = SecToFrames(2);
    lbl_1_bss_4C = 210;
    lbl_1_bss_50 = 210;
    lbl_1_bss_54 = 500.0f;
}

#pragma dont_inline on

asm void fn_1_75D0(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_502C
}
#pragma dont_inline reset

#pragma dont_inline on

asm void fn_1_75D8(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_5B68
}
#pragma dont_inline reset

#pragma dont_inline on

asm void fn_1_75E0(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_739C
}
#pragma dont_inline reset


/* Game object constructor: shell, game thread (stack 0x8000), listener, world (object list, registry, stage) and the
   camera range / sound view. */
M701GAMEOBJ *fn_1_75E8(M701GAMEOBJ *thisP)
{
    M701WORLD *w;
    M701WORLD *p;
    M701WORLD *w2;
    M701WORLD *t;

    GameShell_ctor(&thisP->shell);
    fn_1_23338(&thisP->thread, 0x8000);
    fn_1_16C14(&thisP->lsn);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_2B8;
    thisP->thread.vtbl = (void **)((u8 *)lbl_1_data_2B8 + 0x18);
    thisP->lsn = (u8 *)lbl_1_data_2B8 + 0x28;
    thisP->unk36C = 0;
    p = OpNew(sizeof(M701WORLD));
    if (p != 0) {
        w = p;
        fn_1_164E8(w->objList);
        fn_1_1B618((M701REG *)w->reg);
        fn_1_3DC8((M701STAGE *)w->stage);
        t = w;
        p = t;
    }
    w2 = p;
    thisP->world = w2;
    fn_1_16D1C(&thisP->lsn, 0);
    fn_1_E0D0(1, 0x30, 0x50, 1.2f);
    fn_1_E0A0(0x68, 0x7F, 6000.0f, 1.0f);
    return thisP;
}


M701GAMEOBJ *fn_1_76FC(M701GAMEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_2B8;
        thisP->thread.vtbl = (void **)((u8 *)lbl_1_data_2B8 + 0x18);
        thisP->lsn = (u8 *)lbl_1_data_2B8 + 0x28;
        if (&thisP->world != 0) {
            M701WORLD *w = thisP->world;

            if (w != 0) {
                fn_1_4080((M701STAGE *)w->stage, -1);
                fn_1_1B728((M701REG *)w->reg, -1);
                fn_1_165BC(w->objList, -1);
                OpDelete(w);
            }
        }
        fn_1_16C30(&thisP->lsn, 0);
        fn_1_233B4(&thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Setup: seed the RNG, build the stage and its objects, then the game state. */
void fn_1_77E4(M701GAMEOBJ *thisP, OMOBJMAN *objMan)
{
    M701STAGE *stage;
    M701STATE *st;

    RandSeed(OSGetTick());
    {
        M701STAGE *s = lbl_1_bss_3C;
        M701STAGE *s2 = s;

        stage = s2;
    }
    fn_1_4168(stage);
    fn_1_4630(stage);
    fn_1_41AC(stage);
    fn_1_480C(stage);
    fn_1_47A0(stage);
    fn_1_45CC(stage);
    fn_1_4674(stage);
    st = OpNew(sizeof(M701STATE));
    if (st != 0) {
        st = fn_1_7D80(st);
    }
}


/* Per frame: resume the game thread, run the engine and the actors. */
void fn_1_7894(M701GAMEOBJ *thisP)
{
    ThreadResume(&(*(M701GAMEOBJ *volatile *)&thisP)->thread, 0);
    EngineUpdateA();
    EngineUpdateB();
    MgActorExec();
}


/* The game thread: fades, START message, play until fn_1_7B7C says it is over, FINISH message, result jingle and
   winner display, then GameShell_Finish (which ends the minigame) and park. */
void fn_1_78D0(M701GAMEOBJ *game)
{
    s32 bgm;
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;
    s32 i;
    s32 j;

    WipeFadeIn();
    while ((u8)WipeStatGet()) {
        ThreadYield(&game->thread, 0);
    }
    SeqLog(0, 0, 0.0f);
    for (i = 0; i < fn_1_2658(4.5); i++) {
        ThreadYield(&game->thread, 0);
    }
    {
        THREADOBJ *t = (THREADOBJ *)game;

        if (t != 0) {
            t = &((M701GAMEOBJ *)t)->thread;
        }
        GameShell_FadeOutWait(t);
    }
    SeqLog(0, 1, 0.0f);
    {
        THREADOBJ *t = (THREADOBJ *)game;

        if (t != 0) {
            t = &((M701GAMEOBJ *)t)->thread;
        }
        GameShell_FadeInWait(t);
    }
    SeqLog(0, 2, 0.0f);
    GameShell_MesStart();
    bgm = HuAudBGMPlay(0x33);
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(&game->thread, 0);
    }
    SeqLog(0, 3, 0.0f);
    while (!fn_1_7B7C(game)) {
        ThreadYield(&game->thread, 0);
    }
    SeqLog(0, 4, 0.0f);
    SeqLog(0, 5, 0.0f);
    HuAudSStreamFadeOut(bgm, 1000);
    GameShell_MesFinish();
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(&game->thread, 0);
    }
    {
        THREADOBJ *t = (THREADOBJ *)game;

        if (t != 0) {
            t = &((M701GAMEOBJ *)t)->thread;
        }
        GameShell_FadeOutWait(t);
    }
    SeqLog(0, 6, 0.0f);
    {
        THREADOBJ *t = (THREADOBJ *)game;

        if (t != 0) {
            t = &((M701GAMEOBJ *)t)->thread;
        }
        GameShell_FadeInWait(t);
    }
    SeqLog(0, 7, 0.0f);
    if (st->winCount >= 1) {
        HuAudJinglePlay(0x68);
    } else {
        HuAudJinglePlay(0x6A);
    }
    GameShell_ShowResult();
    for (j = 0; j < lbl_1_bss_68; j++) {
        ThreadYield(&game->thread, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield(&game->thread, -1);
    }
}


/* End check: a player holding all five instruments (mask 0x11111) wins at once; otherwise the game ends when the timer
   runs out (no winner). */
u8 fn_1_7B7C(M701GAMEOBJ *game)
{
    M701STATE *st;
    M701TIMEROBJ *timer;
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    u8 won;
    s32 i;

    st = b;
    {
        M701TIMEROBJ *t = lbl_1_bss_34;
        M701TIMEROBJ *t2 = t;

        timer = t2;
    }
    won = 0;
    for (i = 0; i < 4; i++) {
        if (st->rec[i].mask == 0x11111) {
            st->ended = 1;
            st->winner = i;
            st->winCount++;
            st->rec[i].done = 1;
            won = 1;
            GameShell_WinnerAdd(i);
        }
    }
    if (won) {
        return 1;
    }
    return fn_1_D128(timer);
}

#pragma dont_inline on

void fn_1_7C50(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_7C54(void)
{
}
#pragma dont_inline reset


M701WORLD **fn_1_7C58(M701WORLD **thisP, s16 del)
{
    if (thisP != 0) {
        M701WORLD *w = *thisP;

        if (w != 0) {
            fn_1_4080((M701STAGE *)w->stage, -1);
            fn_1_1B728((M701REG *)w->reg, -1);
            fn_1_165BC(w->objList, -1);
            OpDelete(w);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Static init: game timing (2 s, 210 frames, result wait 210 frames) and this file's header constants. */
void fn_1_7CE4(void)
{
    lbl_1_bss_60 = SecToFrames(2);
    lbl_1_bss_64 = 210;
    lbl_1_bss_68 = 210;
    lbl_1_bss_6C = SecToFrames(30);
    lbl_1_bss_70 = 0.27240694f;
}

#pragma dont_inline on

asm void Game_RunThunk(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_78D0
}
#pragma dont_inline reset

#pragma dont_inline on

asm void Game_dtorThunk(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_76FC
}
#pragma dont_inline reset


/* Listener thunks of the game object. */
asm void fn_1_7D70(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_7C54
}


asm void fn_1_7D78(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_76FC
}


/* Game vtable: shell slots, then the thread's (+0x18) and the listener's (+0x28) tables. */
void *lbl_1_data_2B8[16] = { 0, 0, fn_1_76FC, fn_1_77E4, fn_1_7894, fn_1_7C50, 0, 0, Game_dtorThunk, Game_RunThunk, 0, 0,
    fn_1_7D78, fn_1_7D70, fn_1_7C54, fn_1_78D0 };
M701DELEGATE lbl_1_data_2F8 = { 0, -1, fn_1_8960 };

/* Game state constructor (type 5): registers as lbl_1_bss_8, fills the player and instrument records. */
M701STATE *fn_1_7D80(M701STATE *thisP)
{
    fn_1_1B4D0(&thisP->base, 5);
    {
        u8 *base = (u8 *)&thisP->lsn;

        if (base != 0) {
            base -= 0x10;
        }
        lbl_1_bss_8 = (M701STATE *)base;
    }
    fn_1_16C14(&thisP->lsn);
    thisP->base.vtbl = lbl_1_data_31C;
    thisP->lsn = (u8 *)lbl_1_data_31C + 0x10;
    M701_VEC_INIT(&thisP->vecA);
    M701_VEC_INIT(&thisP->vecB);
    fn_1_16D1C(&thisP->lsn, 0);
    fn_1_8168(thisP);
    fn_1_83DC(thisP);
    thisP->winner = 99;
    thisP->winner = 0;
    thisP->winCount = 0;
    thisP->time = 0.0f;
    thisP->ended = 0;
    M701_SET_CB(thisP->cb, lbl_1_data_2F8);
    return thisP;
}

#pragma dont_inline on

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_7EC4(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_7F58(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset


M701STATE *fn_1_7FE4(M701STATE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_31C;
        thisP->lsn = (u8 *)lbl_1_data_31C + 0x10;
        if (&thisP->vecB != 0) {
            if (&thisP->vecB != 0) {
                if (&thisP->vecB != 0) {
                    {
                        s32 **p = &thisP->vecB.data;

                        if (*p != 0) {
                            s32 **q = &thisP->vecB.data;
                            s32 *data = *q;

                            OpDelete(data);
                        }
                    }
                }
            }
        }
        if (&thisP->vecA != 0) {
            if (&thisP->vecA != 0) {
                if (&thisP->vecA != 0) {
                    {
                        s32 **p = &thisP->vecA.data;

                        if (*p != 0) {
                            s32 **q = &thisP->vecA.data;
                            s32 *data = *q;

                            OpDelete(data);
                        }
                    }
                }
            }
        }
        fn_1_16C30(&thisP->lsn, 0);
        if (&thisP->lsn != 0) {
            lbl_1_bss_8 = 0;
        }
        fn_1_1B5AC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* State update: run the state delegate, then copy the player and instrument positions. */
void fn_1_8110(register M701STATE *thisP)
{
    if (fn_1_11F24(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x28C
            bl __ptmf_scall
            nop
        }
    }
    fn_1_8558(thisP);
    fn_1_8644(thisP);
}


static inline void M701Player_PosGet(M701PLAYER *p, Vec *out)
{
    *out = p->pos;
}

static inline u8 M701Player_IsCom(M701PLAYER *p)
{
    (void)p; // MATCH HACK
    return p->iscom;
}

/* Player records from the four player objects (type 1). */
static inline M701PLAYER **M701_PlayerAt(M701INTVEC *v, s32 i)
{
    return (M701PLAYER **)M701_VecIdx(v, i);
}

void fn_1_8168(M701STATE *thisP)
{
    M701INTVEC list;
    s32 i;
    M701PREC *rec;
    M701PLAYER *pl;
    Vec pos;

    M701_VEC_INIT(&list);
    fn_1_1C11C(1, &list);
    for (i = 0; i < 4; i++) {
        rec = &thisP->rec[i];
        pl = *M701_PlayerAt(&list, i);
        M701Player_PosGet(pl, &pos);
        M701_VecCopy(&rec->pos, &pos);
        rec->mask = 0;
        rec->unk14 = 3000.0f;
        rec->item = 0;
        rec->unk18 = 0;
        rec->hit = pl->unk34;
        rec->done = 0;
        rec->iscom = M701Player_IsCom(pl);
        M701_VecPush(&thisP->vecA, (s32 *)&pl);
    }
    if (list.data != 0) {
        s32 *data = list.data;

        OpDelete(data);
    }
}

#pragma dont_inline on

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_82BC(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_8350(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset


static inline s32 M701Note_Kind(M701NOTE *note)
{
    return note->kind;
}

static inline void M701Note_PosGet(M701NOTE *note, Vec *out)
{
    *out = note->pos;
}

static inline u8 M701Note_Grounded(M701NOTE *note)
{
    return note->grounded;
}

/* Instrument records from the ten instruments (type 3). */
/* Typed element of an object-pointer vector; the converting return keeps the -O0 copy of the element pointer. */
static inline M701NOTE **M701_NoteAt(M701INTVEC *v, s32 i)
{
    return (M701NOTE **)M701_VecIdx(v, i);
}

void fn_1_83DC(M701STATE *thisP)
{
    M701INTVEC list;
    s32 i;
    M701ITEM *it;
    M701NOTE *note;
    Vec pos;

    M701_VEC_INIT(&list);
    fn_1_1C11C(3, &list);
    for (i = 0; i < 10; i++) {
        it = &thisP->item[i];
        note = *M701_NoteAt(&list, i);
        it->kind = M701Note_Kind(note);
        M701Note_PosGet(note, &pos);
        M701_VecCopy(&it->pos, &pos);
        M701_VecCopy(&it->prevPos, &it->pos);
        it->taken = 0;
        it->grounded = 0;
        it->bit = note->bit;
        it->dest.x = 0.0f;
        it->dest.y = 0.0f;
        it->dest.z = 0.0f;
        M701_VecPush(&thisP->vecB, (s32 *)&note);
    }
    if (list.data != 0) {
        s32 *data = list.data;

        OpDelete(data);
    }
}


/* Per frame: player positions and knock-down flags (the flag is consumed). */
void fn_1_8558(M701STATE *thisP)
{
    M701INTVEC list;
    s32 i;
    M701PREC *rec;
    s32 *ref;
    M701PLAYER *pl;
    Vec pos;

    M701_VEC_INIT(&list);
    fn_1_1C11C(1, &list);
    for (i = 0; i < 4; i++) {
        rec = &(*(M701STATE *volatile *)&thisP)->rec[i];
        ref = M701_VecIdx(&list, i);
        pl = *(M701PLAYER **)ref;
        pos = pl->pos;
        M701_VecCopy(&rec->pos, &pos);
        rec->hit = pl->unk34;
        pl->unk34 = 0;
    }
    if (list.data != 0) {
        s32 *data = list.data;

        OpDelete(data);
    }
}


/* Per frame: instrument positions and landing points; an instrument that moved 1000 or more (respawned) is free
   again. */
void fn_1_8644(M701STATE *thisP)
{
    M701INTVEC list;
    s32 i;
    s32 *ref;
    M701NOTE *note;
    M701ITEM *it;
    Vec pos;
    Vec prev;
    Vec ground;

    M701_VEC_INIT(&list);
    fn_1_1C11C(3, &list);
    for (i = 0; i < 10; i++) {
        ref = M701_VecIdx(&list, i);
        note = *(M701NOTE **)ref;
        it = &(*(M701STATE *volatile *)&thisP)->item[i];
        it->kind = M701Note_Kind(note);
        pos = note->pos;
        M701_VecCopy(&it->pos, &pos);
        prev = note->prevPos;
        M701_VecCopy(&it->prevPos, &prev);
        it->grounded = M701Note_Grounded(note);
        ground = note->ground;
        M701_VecCopy(&it->dest, &ground);
        if (sqrt(PSVECSquareDistance(&it->pos, &it->prevPos)) >= 1000.0) {
            it->taken = 0;
        }
    }
    if (list.data != 0) {
        s32 *data = list.data;

        OpDelete(data);
    }
}


/* Player object idx. */
M701PLAYER *fn_1_8914(M701STATE *thisP, s32 idx)
{
    s32 *p = fn_1_8AEC(&thisP->vecA, idx);

    return *(M701PLAYER **)p;
}

#pragma dont_inline on

void fn_1_8958(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_895C(void)
{
}
#pragma dont_inline reset


M701DELEGATE lbl_1_data_304 = { 0, -1, fn_1_895C };
M701DELEGATE lbl_1_data_310 = { 0, -1, fn_1_8A70 };
void *lbl_1_data_31C[9] = { 0, 0, fn_1_7FE4, fn_1_8110, 0, 0, fn_1_8C10, fn_1_8C08, fn_1_8A90 };

/* First state: rebuild the player list, then idle until the start event. */
void fn_1_8960(M701STATE *thisP)
{
    M701INTVEC list;
    s32 i;
    M701PLAYER **e;

    M701_VEC_INIT(&list);
    fn_1_1C11C(1, &list);
    for (i = 0; i < 4; i++) {
        M701PREC *volatile rec = &thisP->rec[i];
        M701PLAYER *pl;

        e = (M701PLAYER **)M701_VecIdx(&list, i);
        pl = *e;

        M701_VecPush(&thisP->vecA, (s32 *)&pl);
    }
    M701_SET_CB(thisP->cb, lbl_1_data_304);
    if (list.data != 0) {
        s32 *data = list.data;

        OpDelete(data);
    }
}


/* Playing: count the game time. */
void fn_1_8A70(M701STATE *thisP)
{
    thisP->time += 1.0 / 60.0;
}


/* State event handler: 3 = game started. */
void fn_1_8A90(M701STATE *thisP, M701MSG *msg)
{
    switch (msg->type) {
    case 3:
        M701_SET_CB(thisP->cb, lbl_1_data_310);
        break;
    case 1:
    case 2:
        break;
    }
}


/* vector::at. */
s32 *fn_1_8AEC(M701INTVEC *vec, u32 idx)
{
    if (idx >= vec->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    return M701_VecAt(vec, idx);
}


void fn_1_8B64(void)
{
    lbl_1_bss_78 = SecToFrames(30);
    lbl_1_bss_7C = 0.27240694f;
}

#pragma dont_inline on

void *fn_1_8BAC(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_8 = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset


asm void fn_1_8C08(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8A90
}


asm void fn_1_8C10(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_7FE4
}


/* Model holder object: copies model src. */
M701MODELOBJ *fn_1_8C18(M701MODELOBJ *thisP, M701MODELREC *src)
{
    M701MODELREC *p;

    fn_1_1B4D0(&thisP->base, 4);
    thisP->base.vtbl = lbl_1_data_398;
    p = OpNew(sizeof(M701MODELREC));
    if (p != 0) {
        p = fn_1_1F4A0(p, *(M701MODELREC *volatile *)&src);
    }
    thisP->mdl = p;
    return thisP;
}


void *lbl_1_data_398[4] = { 0, 0, fn_1_8C90, fn_1_8CF4 };

M701MODELOBJ *fn_1_8C90(M701MODELOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_398;
        fn_1_1B5AC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Update: runs the delegate at +0x14. */
asm void fn_1_8CF4(register M701MODELOBJ *thisP)
{
    nofralloc
    stwu r1, -0x10(r1)
    mflr r0
    stw r0, 0x14(r1)
    stw r31, 0xc(r1)
    mr r31, r3
    mr r3, r31
    addi r12, r31, 0x14
    bl __ptmf_scall
    nop
    lwz r31, 0xc(r1)
    lwz r0, 0x14(r1)
    mtlr r0
    addi r1, r1, 0x10
    blr
}

#pragma dont_inline on

void fn_1_8D2C(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_8D30(void)
{
}
#pragma dont_inline reset


void fn_1_8D34(void)
{
    lbl_1_bss_80 = SecToFrames(30);
    lbl_1_bss_84 = 0.27240694f;
}


/* Entry: creates the game object and starts the minigame shell. */
void ObjectSetup(void)
{
    M701GAMEOBJ *game = OpNew(0x378);

    if (game != 0) {
        game = fn_1_75E8(game);
    }
    {
        M701GAMEOBJ *g = game;

        fn_1_1E75C(&g->shell);
    }
}

#pragma dont_inline on
/* Static initializer: result message timings. */
void fn_1_8DD4(void)
{
    lbl_1_bss_88 = SecToFrames(2);
    lbl_1_bss_8C = (s32)fn_1_2658(3.5);
    lbl_1_bss_90[0] = (s32)fn_1_2658(3.5);
}
#pragma dont_inline reset


/* Stage model 0x500003 as a singleton (lbl_1_bss_38). */
M701MODELREC *fn_1_8E54(M701MODELREC *thisP)
{
    lbl_1_bss_38 = thisP;
    fn_1_1F1A0(thisP, 0x500003);
    fn_1_1F9E0(thisP, 1);
    fn_1_1FB04(thisP, 0);
    return thisP;
}

M701MODELREC *fn_1_8EB4(M701MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_1F604((M701MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}


M701MODELREC *fn_1_8F14(M701MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_1F604(thisP, -1);
            }
        }
        if (thisP != 0) {
            lbl_1_bss_38 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on

GAMESHELL *fn_1_8F94(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_38 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset


void fn_1_8FF0(void)
{
    lbl_1_bss_98 = SecToFrames(30);
    lbl_1_bss_9C = 0.27240694f;
}


M701PAD *fn_1_9038(M701PAD *thisP, s32 dataNum)
{
    s32 i;
    Vec zero;
    M701DELEGATE cb;

    {
        M701PAD *base = thisP;

        M701PadBase_ctor(base);
    }
    fn_1_16C14(&thisP->lsn);
    thisP->base.vtbl = (void **)lbl_1_data_610;
    thisP->hook.vtbl = (void **)((u8 *)lbl_1_data_610 + 0x10);
    thisP->lsn = (u8 *)lbl_1_data_610 + 0x20;
    fn_1_1F1A0(&thisP->mdl, dataNum);
    thisP->active = 0;
    fn_1_16D1C(&thisP->lsn, 0);
    fn_1_1FA18(&thisP->mdl, 1);
    fn_1_1F64C(&thisP->mdl, 0x40000082);
    fn_1_1F9E0(&thisP->mdl, 3);
    fn_1_201CC(&thisP->mdl);
    fn_1_1F9E0((M701MODELREC *)&thisP->hook, 3);
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    fn_1_1F76C((M701MODELREC *)&thisP->hook, &zero);
    for (i = 0; i < 4; i++) {
        thisP->touched[i] = 0;
    }
    cb = lbl_1_data_434;
    thisP->cb = cb;
    fn_1_1F64C((M701MODELREC *)&thisP->hook, 1);
    return thisP;
}


/* Plays a drum (state 0) or xylophone (state 1) sound for player i unless it is already on the pad. Unused. */
void fn_1_91DC(M701PAD *thisP, s32 i, s32 volatile kind, s32 n) // MATCH HACK
{
    if (thisP->touched[i] != 1) {
        switch (kind) {
        case 0:
            fn_1_E050(lbl_1_rodata_5C0[n]);
            break;
        case 1:
            fn_1_E050(lbl_1_rodata_5C8[n]);
            break;
        }
        M701Pad_Strike(thisP);
        thisP->touched[i] = 1;
    }
}


void fn_1_92CC(M701PAD *thisP, s32 i)
{
    thisP->touched[i] = 0;
}


/* Update: runs the per-frame delegate. */
void fn_1_92DC(register M701PAD *thisP)
{
    if (fn_1_11F24(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x24
            bl __ptmf_scall
            nop
        }
    }
}


/* Delegate target: calls the pad's check (vtbl +0x34). */
#pragma cplusplus on
/* C++ view of M701PAD's virtuals: check() sits at vtbl +0x34. */
class M701PadV {
public:
    void *link[2];
    virtual ~M701PadV() = 0;
    virtual void v0C() = 0;
    virtual void v10() = 0;
    virtual void v14() = 0;
    virtual void v18() = 0;
    virtual void v1C() = 0;
    virtual void v20() = 0;
    virtual void v24() = 0;
    virtual void v28() = 0;
    virtual void v2C() = 0;
    virtual void demo() = 0;
    virtual void check() = 0;
};

extern "C" void fn_1_9324(M701PAD *pad)
{
    ((M701PadV *)pad)->check();
}
#pragma cplusplus reset


/* Message handler: 0 = demo, 1 = check players, 3 = activate. */
void fn_1_9358(M701PAD *thisP, M701MSG *msg)
{
    switch (msg->type) {
    case 0:
        M701_SET_CB(thisP->cb, lbl_1_data_440);
        break;
    case 1:
        M701_SET_CB(thisP->cb, lbl_1_data_44C);
        break;
    case 2:
        break;
    case 3:
        thisP->active = 1;
        break;
    }
}


M701DELEGATE lbl_1_data_4CC = { 0, 0x30, (void *)8 };

static inline void M701_VecSet(Vec *v, f64 x, f64 y, f64 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

M701MOKKIN *fn_1_9410(M701MOKKIN *thisP, s32 volatile idx, s32 volatile dataNum) // MATCH HACK
{
    M701JOINT *j;

    M701Pad_ctor(&thisP->pad, dataNum);
    thisP->pad.base.vtbl = (void **)lbl_1_data_5D0;
    thisP->pad.hook.vtbl = (void **)((u8 *)lbl_1_data_5D0 + 0x10);
    thisP->pad.lsn = (u8 *)lbl_1_data_5D0 + 0x20;
    thisP->idx = idx;
    thisP->time = 0.0f;
    thisP->step = 0;
    {
        const char *names[12] = { "mokkin_a", "mokkin_b", "mokkin_c", "mokkin_d", "mokkin_e", "mokkin_f",
            "mokkin_xa", "mokkin_xb", "mokkin_xc", "mokkin_xd", "mokkin_xe", "mokkin_xf" };

        j = (M701JOINT *)fn_1_1FC78(&thisP->pad.mdl, names[thisP->idx]);
    }
    M701_VecSet(&thisP->pos, j->pos.x, j->pos.y, j->pos.z);
    M701_SET_CB(thisP->cb2, lbl_1_data_4CC);
    thisP->rotY = j->rot.y;
    return thisP;
}


M701MOKKIN *fn_1_9718(M701MOKKIN *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->pad.base.vtbl = (void **)lbl_1_data_5D0;
        thisP->pad.hook.vtbl = (void **)((u8 *)lbl_1_data_5D0 + 0x10);
        thisP->pad.lsn = (u8 *)lbl_1_data_5D0 + 0x20;
        if (thisP != 0) {
            M701Pad_dtor(&thisP->pad);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on

void fn_1_9830(void)
{
}
#pragma dont_inline reset


M701DELEGATE lbl_1_data_4D8 = { 0, -1, fn_1_9324 };

/* Demo: plays the six-note tune on bars 6-11 at lbl_1_data_3AC times. */
void fn_1_9834(M701MOKKIN *thisP)
{
    if (thisP->step < lbl_1_data_3A8 && thisP->time >= lbl_1_data_3AC[thisP->step]) {
        if (thisP->idx == lbl_1_data_3C4[thisP->step]) {
            fn_1_E050(lbl_1_rodata_5A8[thisP->step]);
            M701Pad_Strike(&thisP->pad);
        }
        thisP->step++;
    }
    if (thisP->time >= lbl_1_data_3AC[lbl_1_data_3A8 - 1]) {
        M701_SET_CB(thisP->cb2, lbl_1_data_4D8);
    }
    thisP->time += 1.0 / 60.0;
}


/* Check: a player standing on the bar (within 40 vertically, inside the 97.5 x 35.5 box) plays its note once. */
void fn_1_99C8(M701MOKKIN *thisP)
{
    s32 idx;
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;
    s32 i;
    Vec p;
    Vec d;
    Mtx rot;
    Mtx inv;
    f32 dy;
    f32 dz;
    f32 dx;

    for (i = 0; i < 4; i++) {
        p = st->rec[i].pos;
        PSVECSubtract(&thisP->pos, &p, &d);
        dy = d.y;
        if ((dy < 0.0f ? -dy : dy) <= 40.0f) {
            PSMTXRotRad(rot, 'Y', 0.017453292f * thisP->rotY);
            PSMTXTranspose(rot, inv);
            PSMTXMultVec(inv, &d, &d);
            dz = d.z;
            if ((dz < 0.0f ? -dz : dz) <= 35.5f && ((dx = d.x) < 0.0f ? -dx : dx) <= 97.5f) {
                idx = thisP->idx;
                if (thisP->pad.touched[i] != 1) {
                    fn_1_E050(lbl_1_rodata_5C8[idx]);
                    M701Pad_Strike(&thisP->pad);
                    thisP->pad.touched[i] = 1;
                }
            }
            else {
                thisP->pad.touched[i] = 0;
            }
        }
        else {
            thisP->pad.touched[i] = 0;
        }
    }
}


const GXColor lbl_1_rodata_670 = { 0xFF, 0x00, 0x00, 0x00 };

/* Debug draw: the bar's hit box as a line loop. */
void fn_1_9C44(M701MOKKIN *thisP, Mtx view)
{
    Mtx trans;
    Mtx m;

    PSMTXTrans(trans, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    PSMTXRotRad(m, 'y', 0.017453292f * thisP->rotY);
    PSMTXConcat(trans, m, m);
    PSMTXConcat(view, m, m);
    GXLoadPosMtxImm(m, GX_PNMTX0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetTevColor(GX_TEVREG0, lbl_1_rodata_670);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXBegin(GX_LINESTRIP, GX_VTXFMT0, 5);
    GXPosition3f32(-97.5f, 0.0f, -35.5f);
    GXPosition3f32(97.5f, 0.0f, -35.5f);
    GXPosition3f32(97.5f, 0.0f, 35.5f);
    GXPosition3f32(-97.5f, 0.0f, 35.5f);
    GXPosition3f32(-97.5f, 0.0f, -35.5f);
    GXEnd();
}


M701DRUM *fn_1_9F54(M701DRUM *thisP, s32 volatile idx, s32 volatile dataNum) // MATCH HACK
{
    M701JOINT *j;

    M701Pad_ctor(&thisP->pad, dataNum);
    thisP->pad.base.vtbl = (void **)lbl_1_data_590;
    thisP->pad.hook.vtbl = (void **)((u8 *)lbl_1_data_590 + 0x10);
    thisP->pad.lsn = (u8 *)lbl_1_data_590 + 0x20;
    thisP->radius = 100.0f;
    thisP->idx = idx;
    {
        const char *names[2] = { "drum_a", "drum_b" };

        j = (M701JOINT *)fn_1_1FC78(&thisP->pad.mdl, names[thisP->idx]);
    }
    M701_VecSet(&thisP->pos, j->pos.x, 100.0f + j->pos.y, j->pos.z);
    return thisP;
}


M701DRUM *fn_1_A1D4(M701DRUM *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->pad.base.vtbl = (void **)lbl_1_data_590;
        thisP->pad.hook.vtbl = (void **)((u8 *)lbl_1_data_590 + 0x10);
        thisP->pad.lsn = (u8 *)lbl_1_data_590 + 0x20;
        if (thisP != 0) {
            M701Pad_dtor(&thisP->pad);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Check: a player within radius (and 100 vertically) of the drum plays it once. */
void fn_1_A2EC(M701DRUM *thisP)
{
    f32 radius = thisP->radius;
    s32 idx;
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;
    s32 i;
    Vec p;
    Vec d;
    f32 dy;
    f32 dist;

    for (i = 0; i < 4; i++) {
        p = st->rec[i].pos;
        PSVECSubtract(&thisP->pos, &p, &d);
        dy = d.y;
        if ((dy < 0.0f ? -dy : dy) <= 100.0f) {
            dist = PSVECMag(&d);
            if (dist <= radius) {
                idx = thisP->idx;
                if (thisP->pad.touched[i] != 1) {
                    fn_1_E050(lbl_1_rodata_5C0[idx]);
                    M701Pad_Strike(&thisP->pad);
                    thisP->pad.touched[i] = 1;
                }
            }
            else {
                thisP->pad.touched[i] = 0;
            }
        }
        else {
            thisP->pad.touched[i] = 0;
        }
    }
}


const GXColor lbl_1_rodata_688 = { 0xFF, 0x00, 0x00, 0x00 };

/* Debug draw: the drum's hit square. */
void fn_1_A4B0(M701DRUM *thisP, Mtx view)
{
    f32 r = thisP->radius;
    Mtx m;

    PSMTXTrans(m, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    PSMTXConcat(view, m, m);
    GXLoadPosMtxImm(m, GX_PNMTX0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetTevColor(GX_TEVREG0, lbl_1_rodata_688);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXBegin(GX_LINESTRIP, GX_VTXFMT0, 5);
    GXPosition3f32(-r, 0.0f, -r);
    GXPosition3f32(r, 0.0f, -r);
    GXPosition3f32(r, 0.0f, r);
    GXPosition3f32(-r, 0.0f, r);
    GXPosition3f32(-r, 0.0f, -r);
    GXEnd();
}


M701PIANO *fn_1_A744(M701PIANO *thisP, s32 dataNum)
{
    s32 i;

    M701Pad_ctor(&thisP->pad, dataNum);
    thisP->pad.base.vtbl = (void **)lbl_1_data_550;
    thisP->pad.hook.vtbl = (void **)((u8 *)lbl_1_data_550 + 0x10);
    thisP->pad.lsn = (u8 *)lbl_1_data_550 + 0x20;
    {
        const char *names[11] = { "piano_a", "piano_b", "piano_c", "piano_d", "piano_e", "piano_f", "piano_xa",
            "piano_xb", "piano_xc", "piano_xd", "piano_xe" };

        for (i = 0; i < 11; i++) {
            thisP->key[i] = (M701JOINT *)fn_1_1FC78(&thisP->pad.mdl, names[i]);
            M701_VecSet(&thisP->pos[i], thisP->key[i]->pos.x, thisP->key[i]->pos.y, thisP->key[i]->pos.z);
            thisP->rotY[i] = thisP->key[i]->rot.y;
            thisP->up[i] = 1;
            thisP->pressed[i] = 0;
        }
    }
    return thisP;
}


/* Pad vtables: piano, drum, xylophone, base, and the pad's root class. */
void *lbl_1_data_550[16] = { 0, 0, fn_1_AA74, fn_1_92DC, 0, 0, fn_1_B54C, fn_1_B544, 0, 0, fn_1_B55C, fn_1_B554,
    fn_1_B4B0, fn_1_AB8C, fn_1_9358, fn_1_AFF0 };
void *lbl_1_data_590[16] = { 0, 0, fn_1_A1D4, fn_1_92DC, 0, 0, fn_1_B534, fn_1_B52C, 0, 0, fn_1_B53C, fn_1_B554,
    fn_1_B4B0, fn_1_A2EC, fn_1_9358, fn_1_A4B0 };
void *lbl_1_data_5D0[16] = { 0, 0, fn_1_9718, fn_1_92DC, 0, 0, fn_1_B51C, fn_1_B514, 0, 0, fn_1_B524, fn_1_B554,
    fn_1_9834, fn_1_99C8, fn_1_9358, fn_1_9C44 };
void *lbl_1_data_610[15] = { 0, 0, fn_1_B3CC, fn_1_92DC, 0, 0, fn_1_B504, 0, 0, 0, fn_1_B50C, fn_1_B554, fn_1_B4B0,
    fn_1_B3C8, fn_1_9358 };
/* Root class vtable (dtor fn_1_B348), followed by four unreferenced words. */
void *lbl_1_data_64C[13] = { 0, 0, fn_1_B348, 0, 0, 0, fn_1_B4FC, 0, 0, (void *)0xB00000, (void *)0xB00001,
    (void *)0xB0001F, (void *)0xAA0031 };

M701PIANO *fn_1_AA74(M701PIANO *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->pad.base.vtbl = (void **)lbl_1_data_550;
        thisP->pad.hook.vtbl = (void **)((u8 *)lbl_1_data_550 + 0x10);
        thisP->pad.lsn = (u8 *)lbl_1_data_550 + 0x20;
        if (thisP != 0) {
            M701Pad_dtor(&thisP->pad);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


const Vec lbl_1_rodata_6B8 = { 0.0f, 0.0f, 0.0f };

/* Check: a player over a key (inside its box, within 40 vertically) holds it down; the first press plays it once
   the game is active. */
void fn_1_AB8C(M701PIANO *thisP)
{
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;
    s32 i;
    s32 i2;
    s32 j;
    s32 k;
    Vec d;
    u8 held[11];
    f32 x0;
    f32 x1;
    f32 z0;
    f32 z1;
    f32 dy;

    d = lbl_1_rodata_6B8;
    for (i = 0; i < 11; i++) {
        held[i] = 0;
        thisP->up[i] = 1;
    }
    for (i2 = 0; i2 < 11; i2++) {
        for (j = 0; j < 4; j++) {
            if (thisP->up[i2] == 0) {
                continue;
            }
            x0 = thisP->pos[i2].x - lbl_1_data_3DC[i2][0];
            x1 = thisP->pos[i2].x + lbl_1_data_3DC[i2][0];
            z0 = thisP->pos[i2].z;
            z1 = thisP->pos[i2].z + 2.0f * lbl_1_data_3DC[i2][1];
            PSVECSubtract(&thisP->pos[i2], &st->rec[j].pos, &d);
            dy = d.y;
            if ((dy < 0.0f ? -dy : dy) > 40.0) {
                continue;
            }
            if (st->rec[j].pos.x < x0 || st->rec[j].pos.x >= x1) {
                continue;
            }
            if (st->rec[j].pos.z < z0 || st->rec[j].pos.z >= z1) {
                continue;
            }
            held[i2] = 1;
            thisP->up[i2] = 0;
            if (thisP->pad.active && !thisP->pressed[i2]) {
                fn_1_E050(lbl_1_rodata_5F8[i2]);
            }
            thisP->pressed[i2] = 1;
        }
    }
    for (k = 0; k < 11; k++) {
        if (!held[k]) {
            thisP->pressed[k] = 0;
        }
    }
    fn_1_AE88(thisP);
}


/* Animates the keys: held keys tilt down to 10 degrees, released ones come back to 0, 1 degree per frame. */
void fn_1_AE88(M701PIANO *thisP)
{
    s32 i;

    for (i = 0; i < 11; i++) {
        switch (thisP->up[i]) {
        case 0:
            if (thisP->key[i]->rot.x < 10.0f) {
                thisP->key[i]->rot.x += 1.0f;
                if (thisP->key[i]->rot.x >= 10.0f) {
                    thisP->key[i]->rot.x = 10.0f;
                }
            }
            break;
        case 1:
            if (thisP->key[i]->rot.x > 0.0f) {
                thisP->key[i]->rot.x -= 1.0f;
                if (thisP->key[i]->rot.x <= 0.0f) {
                    thisP->key[i]->rot.x = 0.0f;
                }
            }
            break;
        }
    }
}


const GXColor lbl_1_rodata_6D8 = { 0xFF, 0x00, 0x00, 0x00 };

/* Debug draw: each key's hit box. */
void fn_1_AFF0(M701PIANO *thisP, Mtx view)
{
    s32 i;
    Mtx trans;
    Mtx m;
    f32 w;
    f32 h;

    for (i = 0; i < 11; i++) {
        PSMTXTrans(trans, thisP->key[i]->pos.x, thisP->key[i]->pos.y, thisP->key[i]->pos.z + lbl_1_data_3DC[i][1]);
        PSMTXRotRad(m, 'y', 0.017453292f * thisP->rotY[i]);
        PSMTXConcat(trans, m, m);
        PSMTXConcat(view, m, m);
        GXLoadPosMtxImm(m, GX_PNMTX0);
        GXSetCullMode(GX_CULL_NONE);
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetNumTexGens(0);
        GXSetTevColor(GX_TEVREG0, lbl_1_rodata_6D8);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        w = lbl_1_data_3DC[i][0];
        h = lbl_1_data_3DC[i][1];
        GXBegin(GX_LINESTRIP, GX_VTXFMT0, 5);
        GXPosition3f32(-w, 0.0f, -h);
        GXPosition3f32(w, 0.0f, -h);
        GXPosition3f32(w, 0.0f, h);
        GXPosition3f32(-w, 0.0f, h);
        GXPosition3f32(-w, 0.0f, -h);
        GXEnd();
    }
}

#pragma dont_inline on

M701LISTOWNER *fn_1_B348(M701LISTOWNER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_64C;
        thisP->vtbl14 = (u8 *)lbl_1_data_64C + 0x10;
        fn_1_1DAB8((M701HOOK *)thisP->hook, 0);
        fn_1_1B5AC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_B3C8(void)
{
}
#pragma dont_inline reset


M701PAD *fn_1_B3CC(M701PAD *thisP, s16 del)
{
    if (thisP != 0) {
        M701Pad_dtor(thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on

void fn_1_B4B0(void)
{
}
#pragma dont_inline reset


void fn_1_B4B4(void)
{
    lbl_1_bss_A0 = SecToFrames(30);
    lbl_1_bss_A4 = 0.27240694f;
}

asm void fn_1_B4FC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_B348
}


asm void fn_1_B504(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_B3CC
}


asm void fn_1_B50C(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_B3CC
}


asm void fn_1_B514(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_9C44
}


asm void fn_1_B51C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_9718
}


asm void fn_1_B524(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_9718
}


asm void fn_1_B52C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A4B0
}


asm void fn_1_B534(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A1D4
}


asm void fn_1_B53C(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_A1D4
}


asm void fn_1_B544(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_AFF0
}


asm void fn_1_B54C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_AA74
}


asm void fn_1_B554(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_9358
}


asm void fn_1_B55C(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_AA74
}


/* Start positions of the four players. */
const Vec lbl_1_rodata_6E0[4] = { { -250.0f, 200.0f, -250.0f }, { 250.0f, 200.0f, -250.0f },
    { -250.0f, 70.0f, 250.0f }, { 250.0f, 70.0f, 250.0f } };
/* Podium spots and, per winner count, which spot each winner takes. */
const Vec lbl_1_rodata_710[5] = { { -320.0f, 200.0f, -30.0f }, { -165.0f, 200.0f, -110.0f },
    { 0.0f, 200.0f, -130.0f }, { 165.0f, 200.0f, -110.0f }, { 320.0f, 200.0f, -30.0f } };
const s32 lbl_1_rodata_74C[5][4] = { { 0, 0, 0, 0 }, { 2, 0, 0, 0 }, { 1, 3, 0, 0 }, { 1, 2, 3, 0 }, { 0, 1, 3, 4 } };

M701DELEGATE lbl_1_data_680 = { 0, -1, fn_1_BC10 };
M701DELEGATE lbl_1_data_68C = { 0, -1, fn_1_BDCC };

#pragma cplusplus on
extern "C" M701PLAYER *fn_1_B564(M701PLAYER *self, s32 idx)
{
    MGACTOR_PARAM param;
    M701CTRL *ctrl;

    fn_1_1B4D0(&self->base, 1);
    fn_1_16C14(&self->lsn);
    self->base.vtbl = (void **)lbl_1_data_6C4;
    self->lsn = (u8 *)lbl_1_data_6C4 + 0x10;
    self->idx = idx;
    self->unk24 = 10;
    self->unk34 = 0;
    self->ctrl = 0;
    self->mot = -1;
    {
        M701S16VEC *vt = &self->motions;
        M701S16VEC *v = vt;

        v->unk0 = 0;
        v->count = 0;
        v->data = 0;
    }
    self->unk74 = 0;
    self->counter = 0;
    self->grp = GwPlayerConf[self->idx].grp;
    fn_1_16D1C(&self->lsn, 0);
    M701_SET_CB(self->cb, lbl_1_data_680);
    param.height = 150.0f;
    param.radius = 60.000004f;
    param.param = self->grp;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_BB3C;
    param.correctHook = 0;
    self->mgp = MgPlayerCreate(idx, &param, 2, 1, 0x23, 0);
    self->model = self->mgp->actor->mdlId;
    self->charNo = self->mgp->charNo;
    Hu3DModelShadowSet(self->model);
    Hu3DModelLayerSet(self->model, 2);
    CharEffectLayerSet(2);
    self->unk44.x = 0.0f;
    self->unk44.y = 0.0f;
    self->unk44.z = 0.0f;
    self->pos.x = 0.0f;
    self->pos.y = 0.0f;
    self->pos.z = 0.0f;
    self->unk44.x = 0.0f;
    self->unk44.y = 0.0f;
    self->unk44.z = 0.0f;
    self->pos.x = lbl_1_rodata_6E0[idx].x;
    self->pos.y = lbl_1_rodata_6E0[idx].y;
    self->pos.z = lbl_1_rodata_6E0[idx].z;
    self->rotY = 0.0f;
    MgActorPosSetHit(self->mgp, &self->pos);
    Hu3DModelPosSetV(self->model, &self->pos);
    MgActorRotYSet(self->mgp->actor, self->rotY);
    MgPlayerVibrateCreate(self->mgp);
    MgPlayerAttrSet(self->mgp, 1);
    MgActorColMaskSet(self->mgp->actor, 0x1111);
    {
        M701HUD *hudA = (M701HUD *)lbl_1_bss_30;
        M701HUD *hudB = hudA;

        fn_1_D824(hudB, self->idx, self->charNo);
    }
    ctrl = fn_1_BA70(self, idx);
    if (self->ctrl != ctrl) {
        delete (M701CtrlV *)self->ctrl;
        self->ctrl = ctrl;
    }
    Hu3DModelAttrSet(self->model, 1);
    self->motions.count = 0;
    fn_1_C26C(self, 0xB00000);
    fn_1_C26C(self, 0xB00001);
    fn_1_C26C(self, 0xB0001F);
    fn_1_C26C(self, 0xAA0031);
    CharMotionDataClose(self->charNo);
    MgPlayerDespawnSet(self->mgp->actor);
    if (GwPlayerConf[self->idx].iscom) {
        self->iscom = 1;
    }
    else {
        self->iscom = 0;
    }
    return self;
}

#pragma cplusplus reset


#pragma cplusplus on
extern "C" M701PLAYER *fn_1_B964(M701PLAYER *self, s16 del)
{
    if (self != 0) {
        self->base.vtbl = (void **)lbl_1_data_6C4;
        self->lsn = (u8 *)lbl_1_data_6C4 + 0x10;
        MgPlayerColDisable(self->mgp->actor);
        if (&self->motions != 0) {
            if (&self->motions != 0) {
                if (&self->motions != 0) {
                    {
                        u16 **p = &self->motions.data;

                        if (*p != 0) {
                            u16 **q = &self->motions.data;
                            u16 *data = *q;

                            OpDelete(data);
                        }
                    }
                }
            }
        }
        if (&self->ctrl != 0) {
            delete (M701CtrlV *)self->ctrl;
        }
        fn_1_16C30(&self->lsn, 0);
        fn_1_1B5AC(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset


/* Controller for player idx: COM (GwPlayerConf iscom, with its difficulty) or human pad. */
M701CTRL *fn_1_BA70(M701PLAYER *thisP, s32 idx)
{
    if (GwPlayerConf[idx].iscom) {
        M701COM *com = OpNew(sizeof(M701COM));

        if (com != 0) {
            com = fn_1_394(com, thisP, idx, GwPlayerConf[idx].dif);
        }
        return &com->base;
    }
    else {
        M701HUMAN *hum = OpNew(sizeof(M701HUMAN));

        if (hum != 0) {
            hum = fn_1_70(hum, thisP);
        }
        return &hum->base;
    }
}


/* Collision hook: another player bumping into this one (type 0) counts towards its idle fidget. */
s32 fn_1_BB3C(COL_NARROW_PARAM *self, COL_NARROW_PARAM *other)
{
    M701STATE *c;
    M701PLAYER *p;
    M701STATE *a;
    M701STATE *b;

    if (other->type != 0) {
        return 0;
    }
    a = lbl_1_bss_8;
    b = a;
    c = b;
    p = fn_1_8914(c, other->paramB);
    fn_1_BBB0(p);
    return 1;
}


void fn_1_BBB0(M701PLAYER *thisP)
{
    thisP->counter++;
    if (thisP->counter >= thisP->unk24) {
        thisP->unk24 = RandMod(100);
        thisP->counter = 0;
        thisP->unk34 = 1;
    }
}

#pragma dont_inline on

void fn_1_BC10(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_BC14(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_BC18(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_BC1C(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_BC20(void)
{
}
#pragma dont_inline reset


/* Update: controller, per-state delegate, then read back the actor position. */
#pragma cplusplus on
extern "C" void fn_1_BC24(M701PLAYER *this_)
{
    M701CTRL *c;
    M701CTRL *ctrl = this_->ctrl;

    c = ctrl;
    fn_1_0(c);
    (((M701PtmfObj *)this_)->*(*(M701PTMFN0 *)&this_->cb))();
    MgActorPosGet(this_->mgp->actor, &this_->pos);
}
#pragma cplusplus reset


/* Message handler: 1 spawn, 3/4 release/freeze, 6 go to the podium, 7 final pose (win or lose). */
void fn_1_BC8C(M701PLAYER *thisP, M701MSG *msg)
{
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;

    switch (msg->type) {
    case 1:
        Hu3DModelAttrReset(thisP->model, 1);
        MgPlayerSpawn(thisP->mgp, &thisP->pos);
        break;
    case 3:
        MgPlayerAttrReset(thisP->mgp, 1);
        break;
    case 4:
        MgPlayerAttrSet(thisP->mgp, 1);
        break;
    case 6:
        M701_SET_CB(thisP->cb, lbl_1_data_68C);
        break;
    case 7:
        if (!st->rec[thisP->idx].done) {
            fn_1_C180(thisP, 3, 0, 1, 8.0f);
        }
        else {
            fn_1_C180(thisP, 2, 0, 1, 8.0f);
        }
        break;
    }
}


const Vec lbl_1_rodata_7AC = { 0.0f, 0.0f, 0.0f };
const Vec lbl_1_rodata_7B8 = { 0.0f, 0.0f, 0.0f };
M701DELEGATE lbl_1_data_6B8 = { 0, -1, fn_1_BC10 };
void *lbl_1_data_6C4[9] = { 0, 0, fn_1_B964, fn_1_BC24, 0, 0, fn_1_C9DC, fn_1_C9D4, fn_1_BC8C };

/* Result placement (one shot): winners go to podium spots, the rest line up behind; reset the actor and idle. */
void fn_1_BDCC(M701PLAYER *thisP)
{
    s32 losers;
    M701STATE *a = lbl_1_bss_8;
    M701STATE *b = a;
    M701STATE *st = b;
    M701PREC *rec = &st->rec[thisP->idx];
    Vec rot;
    Vec zero;

    losers = 3 - st->winCount;
    rot = lbl_1_rodata_7AC;
    zero = lbl_1_rodata_7B8;
    if (rec->done) {
        const Vec *spot = &lbl_1_rodata_710[lbl_1_rodata_74C[st->winCount][lbl_1_bss_BC]];

        thisP->pos.x = spot->x;
        thisP->pos.y = spot->y;
        thisP->pos.z = spot->z;
        lbl_1_bss_BC++;
    }
    else {
        M701_VecSet(&thisP->pos, -90.0 * losers + 180.0 * lbl_1_bss_C0, 210.0f, -300.0f);
        lbl_1_bss_C0++;
    }
    MgPlayerDespawnSet(thisP->mgp->actor);
    MgActorPosSetHit(thisP->mgp, &thisP->pos);
    MgActorRotYSet(thisP->mgp->actor, 0.0f);
    Hu3DModelPosSetV(thisP->model, &thisP->pos);
    Hu3DModelRotSetV(thisP->model, &rot);
    MgPlayerModeAttrReset(thisP->mgp, 0x1F);
    MgPlayerAttrReset(thisP->mgp, 0x304);
    Hu3DModelScaleSet(thisP->model, 1.0f, 1.0f, 1.0f);
    Hu3DModelAttrReset(thisP->model, 1);
    thisP->mgp->stunType = 0;
    thisP->mgp->stunAngle = 0.0f;
    thisP->mgp->stunTime = 0.0f;
    thisP->mgp->actor->rotY = 0.0f;
    thisP->mgp->actor->velY = 0.0f;
    thisP->mgp->actor->terminalVelY = 0.0f;
    M701_VecCopy(&thisP->mgp->actor->forceA, &zero);
    M701_VecCopy(&thisP->mgp->actor->forceB, &zero);
    thisP->mgp->actor->terminalVelY = 0.0f;
    fn_1_C180(thisP, 0, 1, 0, 0.0f);
    M701_SET_CB(thisP->cb, lbl_1_data_6B8);
}


/* Plays motion slot mot (force restarts it): set directly, or shifted in over `shift` frames, looping or not. */
static inline s16 *M701_MotAt(M701S16VEC *vec, u32 i)
{
    return (s16 *)fn_1_C484(vec, i);
}

void fn_1_C180(M701PLAYER *thisP, u32 mot, u8 force, u8 loop, f32 shift)
{
    if (thisP->mot != mot || force != 0) {
        s16 motId;

        motId = *M701_MotAt(&thisP->motions, mot);
        CharModelAttrSet(thisP->charNo, 0x40000002);
        if (force == 1) {
            CharMotionSet(thisP->charNo, motId);
        } else {
            CharMotionShiftSet(thisP->charNo, motId, 0.0f, shift, loop == 0 ? 0x40000001 : 0);
        }
        CharMotionSpeedSet(thisP->charNo, 1.0f);
        thisP->mot = mot;
    }
}


/* Loads a character motion and appends it to the motion list. */
void fn_1_C26C(M701PLAYER *thisP, u32 dataNum)
{
    s16 motId = CharMotionCreate(thisP->charNo, *(u32 volatile *)&dataNum);
    u16 **pdata = &thisP->motions.data;
    u16 *end = *pdata + thisP->motions.count;

    fn_1_C4FC(&thisP->motions, end, 1, (u16 *)&motId);
}

#pragma dont_inline on

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_C2E0(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_C374(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_C400(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset


/* vector<s16>::at */
u16 *fn_1_C484(M701S16VEC *v, u32 i)
{
    if (i >= v->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    {
        u16 **dp = &v->data;

        return &(*dp)[i];
    }
}

#pragma auto_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_C4FC {
extern "C" char lbl_1_data_723[];
extern "C" char lbl_1_data_706[];
extern "C" void fn_1_C4FC(__vector<u16, lbl_1_data_723> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_706);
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

#pragma auto_inline off


/* Static init of the player source file. */
void fn_1_C8AC(void)
{
    lbl_1_bss_A8 = SecToFrames(30);
    lbl_1_bss_AC = 0.27240694f;
    lbl_1_bss_B0 = SecToFrames(2);
    lbl_1_bss_B4 = fn_1_2658(3.5);
    lbl_1_bss_B8 = fn_1_2658(3.5);
}

/* Stick to character: eases the velocity and tilt toward the stick and plays the walk motion. */
#pragma cplusplus on
extern "C" M701CTRLHOLDER *fn_1_C958(M701CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M701CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset


asm void fn_1_C9D4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_BC8C
}


asm void fn_1_C9DC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_B964
}


/* Camera delegates: start, idle, idle, idle, wait for the intro motion, idle, fixed view. */
M701DELEGATE lbl_1_data_740 = { 0, -1, fn_1_CBDC };
M701DELEGATE lbl_1_data_74C = { 0, -1, fn_1_CBD8 };
M701DELEGATE lbl_1_data_758 = { 0, -1, fn_1_CBD8 };
M701DELEGATE lbl_1_data_764 = { 0, -1, fn_1_CBD8 };
M701DELEGATE lbl_1_data_770 = { 0, -1, fn_1_CC20 };
M701DELEGATE lbl_1_data_77C = { 0, -1, fn_1_CCF4 };
M701DELEGATE lbl_1_data_788 = { 0, -1, fn_1_CCF8 };
/* Vtables: camera, HUD, game timer. */
void *lbl_1_data_794[9] = { 0, 0, fn_1_CB14, fn_1_CB94, 0, 0, fn_1_CF74, fn_1_CF6C, fn_1_CD6C };
void *lbl_1_data_7B8[4] = { 0, 0, fn_1_D754, fn_1_D9B8 };
void *lbl_1_data_7C8[4] = { 0, 0, fn_1_D044, fn_1_D184 };
/* Camera poses: start view and the fixed game view (position + orientation). */
const M701POSE lbl_1_rodata_808[3] = {
    { { 326.91626f, 895.2289f, 615.03156f }, { -0.30044922f, -0.11456729f, -0.036379106f, 0.94619304f } },
    { { 13.27001f, 793.1819f, 736.4451f }, { -0.22864325f, 0.009393083f, 0.0022062121f, 0.9734625f } },
    { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } },
};

M701CAMOBJ *fn_1_C9E4(M701CAMOBJ *thisP)
{
    fn_1_1B4D0(&thisP->base, 6);
    fn_1_16C14(&thisP->lsn);
    thisP->base.vtbl = (void **)lbl_1_data_794;
    thisP->lsn = (u8 *)lbl_1_data_794 + 0x10;
    fn_1_15D94(&thisP->look2);
    thisP->unk84 = 0;
    thisP->camModel = -1;
    M701_SET_CB(thisP->cb, lbl_1_data_740);
    fn_1_16D1C(&thisP->lsn, 0);
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 1.0f, 8000.0f, 1.2f);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_135D0(&thisP->look);
    fn_1_15630(&thisP->look, (M701POSE *)&lbl_1_rodata_808[0]);
    fn_1_15630(&thisP->look2.look, (M701POSE *)&lbl_1_rodata_808[0]);
    return thisP;
}


M701CAMOBJ *fn_1_CB14(M701CAMOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_794;
        thisP->lsn = (u8 *)lbl_1_data_794 + 0x10;
        fn_1_16C30(&thisP->lsn, 0);
        fn_1_1B5AC(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Update: state delegate, then apply the view to camera bit 1. */
void fn_1_CB94(register M701CAMOBJ *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x90
        bl __ptmf_scall
        nop
    }
    fn_1_13788((M701CAMENT *)&thisP->look, 1);
}

#pragma dont_inline on

void fn_1_CBD8(void)
{
}
#pragma dont_inline reset


void fn_1_CBDC(M701CAMOBJ *thisP)
{
    M701_SET_CB(thisP->cb, lbl_1_data_74C);
}


/* Waits for the intro camera motion to end, keeps its last view and removes the motion model. */
void fn_1_CC20(M701CAMOBJ *thisP)
{
    if (Hu3DMotionEndCheck(thisP->camModel)) {
        HU3D_CAMERA *cam = &Hu3DCamera[0];

        thisP->look.pos.x = cam->pos.x;
        thisP->look.pos.y = cam->pos.y;
        thisP->look.pos.z = cam->pos.z;
        thisP->look.up.x = cam->up.x;
        thisP->look.up.y = cam->up.y;
        thisP->look.up.z = cam->up.z;
        thisP->look.target.x = cam->target.x;
        thisP->look.target.y = cam->target.y;
        thisP->look.target.z = cam->target.z;
        fn_1_CEF0(thisP);
        M701_SET_CB(thisP->cb, lbl_1_data_758);
    }
}

#pragma dont_inline on

void fn_1_CCF4(void)
{
}
#pragma dont_inline reset


/* Snaps to the fixed game view. */
void fn_1_CCF8(M701CAMOBJ *thisP)
{
    fn_1_15630(&thisP->look, (M701POSE *)&lbl_1_rodata_808[1]);
    M701_SET_CB(thisP->cb, lbl_1_data_764);
}


/* Message handler: 1 play the intro camera motion (0x500000), 5 idle, 6 fixed game view. */
#pragma cplusplus on
/* This file saw Hu3DMotionCreate returning int (no extsh on the result). */
namespace M701IntView {
extern "C" s32 Hu3DMotionCreate(void *data);
}

extern "C" void fn_1_CD6C(M701CAMOBJ *self, M701MSG *msg)
{
    switch (msg->type) {
    case 1: {
        s32 mot = M701IntView::Hu3DMotionCreate(HuDataSelHeapReadNum(0x500000, 0x10000000, 2));

        self->camModel = Hu3DModelCameraCreate(mot, 1);
        Hu3DCameraMotionOn(self->camModel, 1);
        Hu3DCameraMotionStart(self->camModel, 1);
        Hu3DModelLayerSet(self->camModel, 0);
        M701_SET_CB(self->cb, lbl_1_data_770);
        break;
    }
    case 5:
        M701_SET_CB(self->cb, lbl_1_data_77C);
        break;
    case 6:
        M701_SET_CB(self->cb, lbl_1_data_788);
        break;
    case 0:
    case 2:
        break;
    }
}
#pragma cplusplus reset

#pragma dont_inline on

void fn_1_CEEC(void)
{
}
#pragma dont_inline reset


void fn_1_CEF0(M701CAMOBJ *thisP)
{
    Hu3DModelKill(thisP->camModel);
}


void fn_1_CF24(void)
{
    lbl_1_bss_C8 = SecToFrames(30);
    lbl_1_bss_CC = 0.27240694f;
}

asm void fn_1_CF6C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_CD6C
}


asm void fn_1_CF74(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_CB14
}


ANIMDATA *fn_1_CF7C(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(*(s32 volatile *)&dataNum, 0x10000000, 2));

    return anim;
}


/* Game timer: registers itself as lbl_1_bss_34. */
M701TIMEROBJ *fn_1_CFC0(M701TIMEROBJ *thisP)
{
    fn_1_16C14(thisP);
    {
        /* singleton base at +4 stores the full object: C++ base-to-derived cast with its null check */
        u8 *base = (u8 *)&thisP->timer;

        if (base != 0) {
            base -= 4;
        }
        lbl_1_bss_34 = base;
    }
    thisP->lsn = lbl_1_data_7C8;
    fn_1_239E0(&thisP->timer, 0);
    thisP->started = 0;
    fn_1_16D1C(thisP, 0);
    return thisP;
}


M701TIMEROBJ *fn_1_D044(M701TIMEROBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->lsn = lbl_1_data_7C8;
        fn_1_23A78(&thisP->timer, -1);
        if (&thisP->timer != 0) {
            lbl_1_bss_34 = NULL;
        }
        fn_1_16C30(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on

void fn_1_D0D0(void)
{
}
#pragma dont_inline reset


/* Starts the countdown (lbl_1_bss_D0 frames). Unused. */
void fn_1_D0D4(M701TIMEROBJ *thisP)
{
    fn_1_23ACC(&thisP->timer, lbl_1_bss_D0, 0, 0);
    fn_1_23D54(&thisP->timer);
    thisP->started = 1;
}


/* Time is up: the timer finished after it was started. */
u8 fn_1_D128(M701TIMEROBJ *thisP)
{
    u8 done = 0;

    if (fn_1_23DC0(&thisP->timer) && thisP->started) {
        done = 1;
    }
    return done;
}


/* Message handler: 3 start and show the timer, 4 stop it. */
void fn_1_D184(M701TIMEROBJ *thisP, M701MSG *msg)
{
    switch (msg->type) {
    case 3:
        fn_1_23ACC(&thisP->timer, lbl_1_bss_D0, 0, 0);
        fn_1_23D54(&thisP->timer);
        thisP->started = 1;
        fn_1_23C74(&thisP->timer, 1);
        break;
    case 4:
        fn_1_23D28(&thisP->timer);
        break;
    case 2:
    case 5:
        break;
    }
}


/* HUD corners (x, y) of the four score boxes. */
const f32 lbl_1_rodata_870[4][2] = { { 0.0f, 0.0f }, { 576.0f, 0.0f }, { 0.0f, 480.0f }, { 576.0f, 480.0f } };

static inline ANIMDATA *M701Hud_AnimLoad(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

M701HUD *fn_1_D224(M701HUD *thisP)
{
    s16 grp;
    ANIMDATA *lit[5];
    ANIMDATA *dim[5];
    s32 i;
    s32 j;
    s32 l;
    s32 k;

    fn_1_16C14(thisP);
    {
        /* singleton base at +4 stores the full object: C++ base-to-derived cast with its null check */
        u8 *base = (u8 *)thisP + 4;

        if (base != 0) {
            base -= 4;
        }
        lbl_1_bss_30 = base;
    }
    thisP->lsn = lbl_1_data_7B8;
    __construct_array(thisP->ent, fn_1_D748, fn_1_D6C4, sizeof(M701HUDENT), 4);
    fn_1_16D1C(thisP, 0);
    lit[0] = M701Hud_AnimLoad(0x500027);
    lit[1] = M701Hud_AnimLoad(0x500029);
    lit[2] = M701Hud_AnimLoad(0x50002B);
    lit[3] = M701Hud_AnimLoad(0x50002D);
    lit[4] = M701Hud_AnimLoad(0x50002F);
    dim[0] = M701Hud_AnimLoad(0x500026);
    dim[1] = M701Hud_AnimLoad(0x500028);
    dim[2] = M701Hud_AnimLoad(0x50002A);
    dim[3] = M701Hud_AnimLoad(0x50002C);
    dim[4] = M701Hud_AnimLoad(0x50002E);
    for (i = 0; i < 4; i++) {
        M701HUDENT *ent = &thisP->ent[i];

        ent->x = lbl_1_rodata_870[i][0];
        ent->y = lbl_1_rodata_870[i][1];
        grp = ent->grp = HuSprGrpCreate(11);
        for (j = 0; j < 5; j++) {
            HuSprGrpMemberSet(grp, j + 1, HuSprCreate(dim[j], 3, 0));
            HuSprScaleSet(grp, j + 1, 0.5f, 0.5f);
            HuSprPosSet(grp, j + 1, 25.0f * (0.5f + j), 0.0f);
        }
        for (l = 0; l < 5; l++) {
            HuSprGrpMemberSet(grp, l + 6, HuSprCreate(lit[l], 1, 0));
            HuSprScaleSet(grp, l + 6, 0.5f, 0.5f);
            HuSprPosSet(grp, l + 6, 25.0f * (0.5f + l), 0.0f);
        }
        for (k = 0; k < 11; k++) {
            HuSprAttrSet(grp, k, HUSPR_ATTR_NOANIM);
            HuSprAttrSet(grp, k, HUSPR_ATTR_DISPOFF);
        }
    }
    return thisP;
}


#pragma cplusplus on
extern "C" M701HUDENT *fn_1_D6C4(M701HUDENT *self, s16 del)
{
    if (self != 0) {
        if (self != 0) {
            delete (M701ScoreBoxV *)self->box;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset


M701HUDENT *fn_1_D748(M701HUDENT *thisP)
{
    thisP->box = 0;
    return thisP;
}


M701HUD *fn_1_D754(M701HUD *thisP, s16 del)
{
    s32 i;

    if (thisP != 0) {
        thisP->lsn = lbl_1_data_7B8;
        for (i = 0; i < 4; i++) {
            M701HUDENT *ent = &thisP->ent[i];

            HuSprGrpKill(ent->grp);
        }
        __destroy_arr(thisP->ent, fn_1_D6C4, sizeof(M701HUDENT), 4);
        if (thisP->ent != 0) {
            lbl_1_bss_30 = NULL;
        }
        fn_1_16C30(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Builds player idx's score box (face of charNo, team colour idx) and places the icon row next to it. */
#pragma cplusplus on

/* The HUD entry's owning box pointer (an auto_ptr-like holder): get and reset. */
static inline M701SCOREBOX *M701Box_Get(M701SCOREBOX **slot)
{
    return *slot;
}

static inline void M701Box_Reset(M701SCOREBOX **slot, M701SCOREBOX *p)
{
    M701SCOREBOX *np = p;

    if (*slot != np) {
        delete (M701ScoreBoxV *)*slot;
        *slot = np;
    }
}

extern "C" void fn_1_D824(M701HUD *self, s32 idx, s32 charNo)
{
    M701HUDENT *ent = &self->ent[idx];
    M701SCOREBOX **slot = &ent->box;
    M701SCOREBOX *p;

    p = (M701SCOREBOX *)OpNew(0x2C);
    if (p != 0) {
        p = fn_1_229D0(p, 0x7D, 0x30, charNo);
    }
    M701Box_Reset(slot, p);
    fn_1_231B8(M701Box_Get(slot), idx);
    fn_1_231F8(M701Box_Get(slot), 0.0f);
    fn_1_22E00(M701Box_Get(slot), ent->x, ent->y);
    ent->idx = idx;
    ent->charNo = charNo;
    ent->unk10 = 0;
    HuSprPosSet(ent->grp, 0, -42.0f, 0.0f);
    HuSprAttrSet(ent->grp, 0, HUSPR_ATTR_DISPOFF);
    HuSprGrpPosSet(ent->grp, fn_1_22C6C(M701Box_Get(slot)), fn_1_22C64(M701Box_Get(slot)));
}
#pragma cplusplus reset


void fn_1_D990(M701HUD *thisP)
{
    fn_1_DAD0(thisP);
}


/* Message handler: 3 shows every player's box and dim icons. */
void fn_1_D9B8(M701HUD *thisP, M701MSG *msg)
{
    s32 i;
    s32 j;

    switch (msg->type) {
    case 3:
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 6; j++) {
                fn_1_DA44(thisP, i, j);
            }
        }
        break;
    case 2:
        break;
    }
}


/* Shows player idx's box and icon member. */
void fn_1_DA44(M701HUD *thisP, s32 idx, s32 member)
{
    M701HUDENT *ent;
    M701SCOREBOX *box;

    ent = &thisP->ent[idx];
    box = ent->box;
    fn_1_231F8(box, 1.0f);
    HuSprAttrReset(ent->grp, member, HUSPR_ATTR_NOANIM);
    HuSprAttrReset(ent->grp, member, HUSPR_ATTR_DISPOFF);
}

#pragma dont_inline on

void fn_1_DAD0(M701HUD *thisP)
{
}
#pragma dont_inline reset

#pragma dont_inline on

GAMESHELL *fn_1_DAD4(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on

GAMESHELL *fn_1_DB30(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_30 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
#pragma auto_inline reset


void fn_1_DB8C(void)
{
    lbl_1_bss_D0 = SecToFrames(30);
    lbl_1_bss_D4 = 0.27240694f;
}

/* Stick to character: eases the velocity and tilt toward the stick and plays the walk motion. */
#pragma auto_inline off

#pragma cplusplus on
extern "C" M701CTRLHOLDER *fn_1_DBD4(M701CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M701CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma auto_inline reset


HU3D_CAMERA *fn_1_DC50(u16 mask)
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


M701SNDVIEW *fn_1_DCB4(u16 mask)
{
    s32 i;
    M701SNDVIEW *v;

    v = lbl_1_data_7D8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_7D8;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_DD18(Vec *pos, Vec *out, HU3D_CAMERA *cam, M701SNDVIEW *view)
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
s32 fn_1_DE6C(f32 dist)
{
    M701RANGE *r = &lbl_1_data_898;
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
s16 fn_1_DF60(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

#pragma dont_inline on
s32 fn_1_E050(s32 id)
{
    return HuAudFXPlay(id);
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_E078(s32 id)
{
    HuAudFXStop(id);
}
#pragma dont_inline reset


void fn_1_E0A0(s32 lo, s32 hi, f32 far, f32 near)
{
    M701RANGE *r = &lbl_1_data_898;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

#pragma dont_inline on

void fn_1_E0CC(void)
{
}
#pragma dont_inline reset


void fn_1_E0D0(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M701SNDVIEW *v;
    s32 i;

    v = lbl_1_data_7D8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}


/* View layouts by player count / split mode. */
void fn_1_E130(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_E0D0(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_E0D0(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_E0D0(1, 0x30, 0x40, 0.59999996f);
        fn_1_E0D0(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_E0D0(5, 0x30, 0x40, 1.2f);
        fn_1_E0D0(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_E0D0(1, 0x30, 0x38, 0.29999998f);
        fn_1_E0D0(2, 0x38, 0x40, 0.29999998f);
        fn_1_E0D0(4, 0x40, 0x48, 0.29999998f);
        fn_1_E0D0(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}


/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_E558(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_DC50(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_DE6C(PSVECMag(&d));
}


s16 fn_1_E6DC(u16 mask, Vec *pos)
{
    M701SNDVIEW *view = fn_1_DCB4(mask);
    Vec out;

    M701_Proj(pos, &out, fn_1_DC50(mask), view);
    return fn_1_DF60(&out.x, (s32 *)view);
}


/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_E974(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M701SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_DCB4(mask);
    dist = M701_Proj(pos, &out, fn_1_DC50(mask), view);
    *vol = (s16)fn_1_DE6C(dist);
    *pan = fn_1_DF60(&out.x, (s32 *)view);
}


void fn_1_ED54(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_E6DC(mask, pos));
}


void fn_1_F014(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_E6DC(mask, pos), delay);
}


#pragma cplusplus on
namespace std {
namespace __fn_1_F2DC {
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
extern "C" CameraSoundParam lbl_1_data_7D8[16];
extern "C" SoundVolumeCurve lbl_1_data_898;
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
    CameraSoundParam *param = lbl_1_data_7D8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_7D8;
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
    SoundVolumeCurve *param = &lbl_1_data_898;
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
extern "C" void fn_1_F2DC(u16 mask, s32 id, const Vec *source)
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
namespace __fn_1_F6D4 {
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
extern "C" CameraSoundParam lbl_1_data_7D8[16];
extern "C" SoundVolumeCurve lbl_1_data_898;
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
    CameraSoundParam *param = lbl_1_data_7D8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_7D8;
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
    SoundVolumeCurve *param = &lbl_1_data_898;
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
extern "C" void fn_1_F6D4(u16 mask, s32 id, const Vec *source, u16 delay)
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


s16 fn_1_FAD4(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_E6DC(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_FDA4(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_E6DC(mask, pos));
}

s32 fn_1_10064(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_DC50(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_DE6C(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}


void fn_1_10204(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_DC50(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_DE6C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}


#pragma cplusplus on
namespace std {
namespace __fn_1_1039C {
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
extern "C" CameraSoundParam lbl_1_data_7D8[16];
extern "C" SoundVolumeCurve lbl_1_data_898;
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
    CameraSoundParam *param = lbl_1_data_7D8;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_7D8;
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
    SoundVolumeCurve *param = &lbl_1_data_898;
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
extern "C" void fn_1_1039C(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* ---- r1p6 end ---- */

s32 fn_1_107E8(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

#pragma dont_inline on

/* Sprite cache: lazily creates the map. */
void fn_1_10820(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *m;

    m = lbl_1_bss_D8;
    if (m == 0) {
        u8 cmp[2];

        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_D8 = self;
            base = self;
            fn_1_115CC(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline reset

SPRCACHE *fn_1_108A0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_11160(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_10924(void)
{
    SPRCACHE *t = lbl_1_bss_D8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_11160(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_D8 = NULL;
        }
        OpDelete(m);
    }
}


/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_109C0(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_D8;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_11054(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(REGPAIR *)fn_1_10F2C((SPRCACHE *)((REGMAP *)m), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on

/* Sprite cache: lazily creates the map. */
void fn_1_10A80(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *m;

    m = lbl_1_bss_D8;
    if (m == 0) {
        u8 cmp[2];

        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_D8 = self;
            base = self;
            fn_1_115CC(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline reset

void fn_1_10B00(void)
{
    SPRCACHE *t = lbl_1_bss_D8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_11160(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_D8 = NULL;
        }
        OpDelete(m);
    }
}

typedef struct M783TIter_s {
    SPRNODE *n;
} M701TIT;

void fn_1_10B9C(s32 *ids, s32 count)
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
        a = lbl_1_bss_D8;
        b = a;
        m = b;
        m2 = m;
        fn_1_11054(&it.n, m2, &k);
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
            vp = &fn_1_10F2C(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_10C8C(s32 id)
{
    M701TIT end;
    M701TIT it;
    M701TIT cur;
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
        SPRCACHE *a = lbl_1_bss_D8;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    (struct M783TNode_s *)fn_1_11054((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_10F2C((SPRCACHE *)m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_10D68 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_11054(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_10F2C(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_11054(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_10F2C(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_D8;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_D8;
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
extern "C" void fn_1_10D68(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


SPRCACHE *fn_1_10EB0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_11160(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_10F2C {
extern "C" __int_map::node *fn_1_1160C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_10F2C(__int_map *self, const s32 &key)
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
        return fn_1_1160C(self, parent, left, first, __int_pair(key, 0))->value;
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
namespace __fn_1_11054 {
extern "C" __iterator fn_1_11054(__int_map *self, const s32 &key)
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


#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_11160
#define TREE_A fn_1_115C8
#define TREE_P fn_1_11DD0
#define TREE_R fn_1_115C0
#define TREE_D fn_1_11DA8
#define TREE_X1 fn_1_11DA4
#define TREE_X2 fn_1_11DA0
/* Frees a sprite-cache subtree. */
#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_11160 {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_115C8(Tree *self);
extern "C" void *fn_1_115C0(Tree *self);
extern "C" void fn_1_11DD0(void *allocator, Element *element);
extern "C" void fn_1_11DA8(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_11DA4(Tree *self);
extern "C" void *fn_1_11DA0(TreeNode **root);
extern "C" void fn_1_11160(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_11160(self, node->left);
    }
    if (node->right) {
        fn_1_11160(self, node->right);
    }
    fn_1_11DD0(fn_1_115C8(self), &node->value);
    fn_1_11DA8(fn_1_115C0(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_115C8(self), &node->value);
    deallocateNode(fn_1_115C0(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_11DA4(self), &node->value);
    deallocateNode(fn_1_11DA0(&self->root), node, 1);
}
extern "C" void fn_1_11160(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
#pragma dont_inline off

void *fn_1_115C0(SPRCACHE *m)
{
    return &m->root;
}

#pragma dont_inline on

void *fn_1_115C8(void *p)
{
    return p;
}
#pragma dont_inline reset


void fn_1_115CC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma dont_inline on
/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1160C {
extern "C" char lbl_1_data_8C3[];
extern "C" void fn_1_11774(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_8A8[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_8C3> __map_lbl_1_data_8C3;
extern "C" __map_lbl_1_data_8C3::node *fn_1_1160C(__map_lbl_1_data_8C3 *self, __map_lbl_1_data_8C3::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_8A8);
    }
    __map_lbl_1_data_8C3::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_11774(added, self->root());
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
#pragma dont_inline reset


#pragma cplusplus on
namespace std {
namespace __fn_1_11774 {
extern "C" void fn_1_11C7C(__node_base *p, __node_base *&root);
extern "C" void fn_1_11BB4(__node_base *p, __node_base *&root);
extern "C" void fn_1_11774(__node_base *p, __node_base *root)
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
                    fn_1_11C7C(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_11BB4(p->parent->parent, root);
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
                    fn_1_11BB4(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_11C7C(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Right rotation: the left child moves up. */
void fn_1_11BB4(SPRNODE *x, SPRNODE **root)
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


/* Left rotation: the right child moves up. */
void fn_1_11C7C(SPRNODE *x, SPRNODE **root)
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


GAMESHELL *fn_1_11D44(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_D8 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on

void fn_1_11DA0(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_11DA4(void *p)
{
}
#pragma dont_inline reset


void fn_1_11DA8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

#pragma dont_inline on

void fn_1_11DD0(void *a, void *pair)
{
}
#pragma dont_inline reset


/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_11DD4(s32 size)
{
    void *p;

    switch (lbl_1_rodata_938) {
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

#pragma dont_inline on
void fn_1_11E58(void)
{
    if (lbl_1_bss_E0 == 0) {
        s32 size = lbl_1_rodata_588;
        void *mem;

        switch (lbl_1_rodata_938) {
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
            lbl_1_bss_E0 = fn_1_122C8(m2, size);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on

/* Delegate is-set test. */
asm s32 fn_1_11F24(M701DELEGATE *m)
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
#pragma dont_inline reset

#pragma dont_inline on

/* Delegate inequality test (returns 0 when adj, vidx and fn all match). C equivalent: return
 * !(a->adj == b->adj && a->vidx == b->vidx && a->fn == b->fn). */
asm s32 fn_1_11F54(M701DELEGATE *a, M701DELEGATE *b)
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
#pragma dont_inline reset

#pragma dont_inline on

asm void fn_1_11F90(void)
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
#pragma dont_inline reset

#pragma dont_inline on

asm void fn_1_11FC4(void)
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
#pragma dont_inline reset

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
#pragma dont_inline reset

#pragma dont_inline on

asm void fn_1_12020(void)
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
#pragma dont_inline reset

#pragma dont_inline on

M701DELEGATE *fn_1_12048(s32 adj, M701DELEGATE *src, M701DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_E0 == 0) {
        fn_1_11E58();
    }
    p = fn_1_124B8(lbl_1_bss_E0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_8E0, lbl_1_data_8EC, 0x20);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_120EC(u32 size)
{
    void *p;

    if (lbl_1_bss_E0 == 0) {
        fn_1_11E58();
    }
    p = fn_1_124B8(lbl_1_bss_E0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_8E0, lbl_1_data_8EC, 0x20);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on

void OpDelete(void *ptr)
{
    lbl_1_bss_E0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_8F4, lbl_1_data_8EC, 0x26);
    fn_1_12318(lbl_1_bss_E0, ptr);
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_121D0(void *ptr)
{
    lbl_1_bss_E0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_8F4, lbl_1_data_8EC, 0x26);
    fn_1_12318(lbl_1_bss_E0, ptr);
}
#pragma dont_inline reset


void *fn_1_12234(OPHEAP *h, HEAPBLK *blk, s32 size)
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


OPHEAP *fn_1_122C8(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_12440(h, (u8 *)h + 0xC, size);
    return h;
}


void fn_1_12318(OPHEAP *h, void *p)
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
        fn_1_123FC(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_123FC(h, blk);
    }
}


void fn_1_123FC(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}


void fn_1_12440(OPHEAP *h, void *base0, s32 size)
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

#pragma dont_inline on

void *fn_1_124B8(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_12234(h, fn_1_12520(h, n), n);
}
#pragma dont_inline reset


HEAPBLK *fn_1_12520(OPHEAP *h, s32 size)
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


M701VPAD *fn_1_12578(M701VPAD *vp, u16 camBit, f32 angle)
{
    vp->camBit = (u16)camBit;
    fn_1_12CB8(&vp->angle, -3.1415927f, 3.1415927f, angle);
    vp->stickX = 0.0f;
    vp->stickY = 0.0f;
    vp->btnDown = 0;
    vp->btn = 0;
    return vp;
}


void *fn_1_1260C(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}


/* Resets the pad to a heading with no input. */
void fn_1_12658(M701VPAD *vp, f32 angle)
{
    fn_1_12B28(&vp->angle, angle);
    vp->stickX = 0.0f;
    vp->stickY = 0.0f;
    vp->btnDown = 0;
    vp->btn = 0;
}


void fn_1_126C0(M701VPAD *vp, u32 bits)
{
    vp->btn |= bits;
}


void fn_1_126D0(M701VPAD *vp, u32 bits)
{
    vp->btnDown |= bits;
}


/* Press B (PAD_BUTTON_B) this frame. */
void fn_1_126E0(M701VPAD *vp)
{
    vp->btnDown |= PAD_BUTTON_B;
}


/* Press A this frame. */
void fn_1_126F0(M701VPAD *vp)
{
    vp->btnDown |= PAD_BUTTON_A;
}


/* Hold A. */
void fn_1_12700(M701VPAD *vp)
{
    vp->btn |= PAD_BUTTON_A;
}


/* Steers toward the world direction dir (seen from camera camBit), turning by at most rate (0.1 .. 1) of the
   angle difference; the stick is scaled down when the turn is large. */
#pragma cplusplus on
namespace std {
namespace __fn_1_12710 {
struct Vec {
    f32 x, y, z;
};
extern "C" double atan2(double y, double x);
extern "C" double sin(double x);
extern "C" double cos(double x);
extern "C" void Hu3DCameraPosGet(u16 camera, Vec *position, Vec *up, Vec *target);
extern "C" void C_MTXLookAt(f32 (*matrix)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVecSR(f32 (*matrix)[4], const Vec *in, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
struct Heading;
extern "C" f32 fn_1_12B64(Heading *self, f32 angle);
extern "C" void fn_1_12BA0(Heading *self, f32 angle, f32 rate);
extern "C" f32 fn_1_12CB0(Heading *self);
struct Heading {
    f32 angle;
};
struct PadControl {
    u16 camera;
    Heading heading;
    f32 pad[3];
    f32 stickX;
    f32 stickY;
};
inline double magnitude(double value) { return __fabs(value); }
inline f32 clampRate(f32 rate)
{
    if (rate < 0.1f) {
        return 0.1f;
    }
    if (rate > 1.0f) {
        return 1.0f;
    }
    return rate;
}
extern "C" void fn_1_12710(PadControl *self, const Vec *direction, f32 rate)
{
    Vec movement = {0.0f, 0.0f, 0.0f};
    movement.x = direction->x;
    movement.z = direction->z;
    f32 view[3][4];
    Vec position;
    Vec up;
    Vec target;
    f32 angle;
    f32 angleFactor;
    f32 radius;
    f32 adjustedAmount;
    f32 halfAngle;
    f32 absoluteAngle;
    f64 absoluteAngleDouble;
    f32 movementLength;
    Hu3DCameraPosGet(self->camera, &position, &up, &target);
    target.y = position.y;
    C_MTXLookAt(view, &position, &up, &target);
    PSMTXMultVecSR(view, &movement, &movement);
    angle = atan2(movement.x, movement.z);
    halfAngle = fn_1_12B64(&self->heading, angle) / 2.0f;
    absoluteAngle = __fabsf(halfAngle);
    absoluteAngleDouble = absoluteAngle;
    angleFactor = 1.0 - (absoluteAngleDouble / 3.141592653589793);
    movementLength = PSVECMag(&movement);
    radius = angleFactor * movementLength;
    if (rate < 0.1f) {
        adjustedAmount = 0.1f;
    } else if (rate > 1.0f) {
        adjustedAmount = 1.0f;
    } else {
        adjustedAmount = rate;
    }
    fn_1_12BA0(&self->heading, angle, adjustedAmount);
    self->stickX = radius * sin(fn_1_12CB0(&self->heading));
    self->stickY = -radius * cos(fn_1_12CB0(&self->heading));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Sends the pad state to the player (stick scaled to +-56) and decays it for the next frame. */
void fn_1_12940(M701VPAD *vp, MGPLAYER *player)
{
    f32 x;
    f32 tx;
    f32 y;
    f32 ty;
    s32 sx;
    s32 sy;

    tx = vp->stickX / 10.0f;
    if (tx < -1.0f) {
        x = -1.0f;
    } else if (tx > 1.0f) {
        x = 1.0f;
    } else {
        x = tx;
    }
    sx = 56.0f * x;
    ty = vp->stickY / 10.0f;
    if (ty < -1.0f) {
        y = -1.0f;
    } else if (ty > 1.0f) {
        y = 1.0f;
    } else {
        y = ty;
    }
    sy = 56.0f * y;
    MgPlayerPadSet(player, sx, sy, vp->btnDown, vp->btn | vp->btnDown);
    fn_1_12ADC(vp);
}


void fn_1_12ADC(M701VPAD *vp)
{
    vp->stickX *= 0.9;
    vp->stickY *= 0.9;
    vp->btnDown = 0;
    vp->btn = 0;
}


void fn_1_12B28(M701WRAP *w, f32 t)
{
    w->val = fn_1_12C14(w, t);
}


/* Signed shortest difference from the current value to d. */
f32 fn_1_12B64(M701WRAP *w, f32 d)
{
    return fn_1_12E1C(w, w->val, d);
}


/* Moves the value toward target by rate times the shortest difference. */
void fn_1_12BA0(M701WRAP *w, f32 target, f64 rate)
{
    f32 d = fn_1_12E1C(w, w->val, target);

    w->val = fn_1_12C14(w, w->val + rate * d);
}


f32 fn_1_12C14(M701WRAP *w, f32 t)
{
    if (t < w->min) {
        return w->max - (f32)fmod(w->min - t, w->len);
    } else if (t >= w->max) {
        return w->min + (f32)fmod(t - w->max, w->len);
    }
    return t;
}


f32 fn_1_12CB0(M701WRAP *w)
{
    return w->val;
}


M701WRAP *fn_1_12CB8(M701WRAP *w, f32 a, f32 b, f32 v)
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
    w->min = lo;
    {
        f32 t;

        if (a > b) {
            t = a;
        } else {
            t = b;
        }
        hi = t;
    }
    w->max = hi;
    w->len = w->max - w->min;
    if (v < w->min) {
        r = w->max - (f32)fmod(w->min - v, w->len);
    } else if (v >= w->max) {
        r = w->min + (f32)fmod(v - w->max, w->len);
    } else {
        r = v;
    }
    w->val = r;
    return w;
}


#define M701_WRAP(out, w, v)                                          \
    if ((v) < (w)->min) {                                             \
        out = (w)->max - (f32)fmod((w)->min - (v), (w)->len);         \
    } else if ((v) >= (w)->max) {                                     \
        out = (w)->min + (f32)fmod((v) - (w)->max, (w)->len);         \
    } else {                                                          \
        out = (v);                                                    \
    }

/* Signed shortest difference b - a on the wrapped range. */
extern f32 lbl_1_rodata_990;
extern f32 lbl_1_rodata_980;
#pragma dont_inline on
f32 fn_1_12E1C(M701WRAP *w, f32 a, f32 b)
{
    f32 d;
    f32 x;
    f32 y;
    f32 ad;
    f32 t;
    f32 r;

    do {          if ((b) < (w)->min) {              (x) = (w)->max - (f32)fmod((w)->min - (b), (w)->len);          } else if ((b) >= (w)->max) {              (x) = (w)->min + (f32)fmod((b) - (w)->max, (w)->len);          } else {              (x) = (b);          }      } while (0);
    do {          if ((a) < (w)->min) {              (y) = (w)->max - (f32)fmod((w)->min - (a), (w)->len);          } else if ((a) >= (w)->max) {              (y) = (w)->min + (f32)fmod((a) - (w)->max, (w)->len);          } else {              (y) = (a);          }      } while (0);
    d = x - y;
    if (d < lbl_1_rodata_980) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->len * lbl_1_rodata_990) {
        r = d;
    } else {
        r = (w->len - ad) * ((d < lbl_1_rodata_980) ? 1 : -1);
    }
    return r;
}
#pragma dont_inline off

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_13034(M701LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_13418(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

void fn_1_130F8(M701LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_13418(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}


void fn_1_13350(M701LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}


void fn_1_133BC(M701LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_13418(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}


/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_13418(M701LOOK *look, Vec *x, Vec *y, Vec *z)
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

#pragma dont_inline on
void fn_1_134C0(M701LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}
#pragma dont_inline reset


void fn_1_13514(M701LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_1357C(look, &d);
}


void fn_1_1357C(M701LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}


/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_135D0(void *p)
{
#define LK ((M701LOOK *)p)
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


void fn_1_13664(M701LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}


/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_136D0(M701LOOK *look, Vec *a, Vec *b, f32 t)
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


void fn_1_13788(M701CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}


void fn_1_137C8(M701CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}


void fn_1_13808(M701LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

#pragma inline_depth(0)
f32 fn_1_13840(M701LOOK *look, void *b, M701VEC *list)
{
    M701SOLVE s;
    M701SOLVE *sp = &s;
    M701VEC *va = &sp->a;
    M701VEC *va2 = va;
    M701VEC *vb;
    M701VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_13D54(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_1558C(&s.a, 0);
    return res;
}
#pragma inline_depth(smart)

#pragma inline_depth(0)
M701SOLVE *fn_1_1390C(M701SOLVE *s, s16 del)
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
                fn_1_1558C(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}
#pragma inline_depth(smart)

#pragma dont_inline on

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_139D8(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_13A6C(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on
/* Single target version of fn_1_11FB4. */
f32 fn_1_13AF8(M701LOOK *look, void *b, void *target)
{
    M701SOLVE s;
    M701VEC list;
    M701VEC *lp = &list;
    M701VEC *lp2;
    M701SOLVE *sp;
    M701VEC *va;
    M701VEC *va2;
    M701VEC *vb;
    M701VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_14AEC(lp2, 1, (s32 *)&target);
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
    fn_1_13D54(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_1558C(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}
#pragma dont_inline reset

#pragma dont_inline on

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_13C34(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_13CC8(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset


/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_13D54(M701SOLVE *s, M701LOOK *look, void *b, M701VEC *arr)
{
    if (fn_1_13DE4(s, look, arr) > 0) {
        fn_1_13FAC(s, b);
        fn_1_1414C(s);
        fn_1_14424(s);
        fn_1_144F8(s, b);
        fn_1_14808(s, look);
    }
}


/* Collects the sphere centers and radii into the solver and moves them into view space. */
extern f32 lbl_1_rodata_A74;
s32 fn_1_13DE4(M701SOLVE *s, M701LOOK *look, M701VEC *arr)
{
    f32 r;
    M701SPHERE **volatile ptmp;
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
    M701SPHERE *sp;
    M701SPHERE ***pd;
    M701SPHERE **pp;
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
    fn_1_15530(&s->a);
    s->b.count = 0;
    fn_1_1530C(&s->a, cnt);
    fn_1_14BE4(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M701SPHERE ***)&arr->data;
        ptmp = (M701SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_A74) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_14D18(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M701INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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


/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_13FAC {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_A78; /* one half */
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
extern "C" void fn_1_13FAC(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_A78);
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
#pragma cplusplus on
/* C++ views for the fitter: its sphere centers and radii are std::vectors, and the extents use min/max templates. */
template <class T> class FitVector {
public:
    s32 cap;
    s32 count;
    T *items;
    T *&ptr() { return items; }
    s32 len() { return count; }
    s32 size() { return len(); }
    T &operator[](s32 i) { return ptr()[i]; }
    T &at(s32 i) { return ptr()[i]; }
};
class FitRadii : public FitVector<u32> {
public:
    f32 &operator[](s32 i) { return (f32 &)this->at(i); }
};
template <class T> inline T FitMin(T a, T b)
{
    return a < b ? a : b;
}
template <class T> inline T FitMax(T a, T b)
{
    return a > b ? a : b;
}
extern "C" void fn_1_1414C(M701SOLVE *s)
{
    int cnt = ((FitVector<Vec> &)s->a).size();
    s->xmin = ((FitVector<Vec> &)s->a)[0].x;
    s->xmax = ((FitVector<Vec> &)s->a)[0].x;
    s->ymax = ((FitVector<Vec> &)s->a)[0].y;
    s->ymin = ((FitVector<Vec> &)s->a)[0].y;
    for (int i = 0; i < cnt; ++i) {
        Vec &p = ((FitVector<Vec> &)s->a)[i];
        f32 dz = p.z - s->zmin;
        if (!(dz < 0.0f)) {
            f32 ex = s->halfW * dz + ((FitRadii &)s->b)[i];
            f32 ey = s->halfH * dz + ((FitRadii &)s->b)[i];
            s->xmin = FitMin(s->xmin, p.x - ex);
            s->xmax = FitMax(s->xmax, p.x + ex);
            s->ymax = FitMax(s->ymax, p.y + ey);
            s->ymin = FitMin(s->ymin, p.y - ey);
        }
    }
}
#pragma cplusplus reset


/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_14424(M701SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M701_Max2(s->sx, s->sy);
}


/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_144F8(M701SOLVE *s, void *b)
{
#define vp ((M701VPORT *)b)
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
        k = M701_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M701_Clamp01(vp->biasX);
        s->xmin = s->xmin - k * extra;
        s->xmax = s->xmax + (1.0 - k) * extra;
    }
    s->xmin = s->xmin - s->sx * (*ml / mx);
    s->xmax = s->xmax + s->sx * (*mr / mx);
    s->ymax = s->ymax + s->sy * (*mt / my);
    s->ymin = s->ymin - s->sy * (*mb / my);
#undef vp
}


/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_14808(M701SOLVE *s, M701LOOK *look)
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


/* Default viewport: 576x480 area, margins 16/16/40/40, 45 degree fov, 0.5 bias. */
void fn_1_148D0(M701VPORT *v)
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


void fn_1_14964(M701VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_A9C * v->fov, near, far, v->w / v->h);
}


void fn_1_149DC(M701VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_AA0 * v->fov;
}


void *fn_1_14A34(M701VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1558C(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}


void *fn_1_14A94(M701VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1558C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_14AEC {
extern "C" char lbl_1_data_91D[];
extern "C" char lbl_1_data_908[];
extern "C" void fn_1_14AEC(__vector<u32, lbl_1_data_91D> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_908);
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
#pragma dont_inline reset

#pragma dont_inline on

/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_14BE4 {
extern "C" char lbl_1_data_91D[];
extern "C" char lbl_1_data_954[];
extern "C" void fn_1_14BE4(__vector<u32, lbl_1_data_91D> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_954);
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
#pragma dont_inline reset


/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_14D18 {
extern "C" char lbl_1_data_91D[];
extern "C" char lbl_1_data_937[];
extern "C" void fn_1_14D18(__vector<__vec3, lbl_1_data_91D> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_937);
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
            __vector<__vec3, lbl_1_data_91D> temporary(self->allocator_ref());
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


/* vector<Vec>::reserve(n). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1530C {
extern "C" char lbl_1_data_91D[];
extern "C" char lbl_1_data_954[];
extern "C" void fn_1_1530C(__vector<__vec3, lbl_1_data_91D> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_954);
        }
        __vector<__vec3, lbl_1_data_91D> temporary(self->allocator_ref());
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


#pragma cplusplus on
namespace std {
namespace __fn_1_15530 {
extern "C" void fn_1_15530(__vector<__vec3> *self)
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
namespace __fn_1_1558C {
extern "C" __vector<__vec3> *fn_1_1558C(__vector<__vec3> *self, s16 flags)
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


/* Sets the look from a pose: up = view Y axis, target = pos minus the view Z axis. */
void fn_1_15630(M701LOOK *look, M701POSE *pose)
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


void fn_1_156D0(M701LOOK *look, M701POSE *pose)
{
    Mtx m;

    fn_1_134C0(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}


void fn_1_15734(M701LOOK *out, M701POSE *a, M701POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_AE4 - t);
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


/* Blends two looks. */
static void M708_PoseOfLook(M701LOOK *look, M701POSE *pose)
{
    Mtx m;

    fn_1_134C0(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}
static void M708_BlendLook(M701LOOK *out, M701POSE *a, M701POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_AE4 - t);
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
void fn_1_15844(M701LOOK *out, M701LOOK *a, M701LOOK *b, f32 t)
{
    M701POSE pa;
    M701POSE pb;

    M708_PoseOfLook(a, &pa);
    M708_PoseOfLook(b, &pb);
    M708_BlendLook(out, &pa, &pb, t);
}

#pragma inline_depth(0)
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M701CAMMOTION *fn_1_159B4(M701CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1B4D0((struct M701Obj_s *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_978;
    thisP->vtbl = lbl_1_data_978 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_15ADC(thisP, bit);
    fn_1_1F64C((M701MODELREC *)thisP, 0x40000002);
    return thisP;
}
#pragma inline_depth(smart)

#pragma inline_depth(0)
M701CAMMOTION *fn_1_15A4C(M701CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_978;
        thisP->vtbl = lbl_1_data_978 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1B5AC(thisP->base, 0);
        if (thisP != 0) {
            fn_1_1F604((M701MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma inline_depth(smart)

#pragma inline_depth(0)
void fn_1_15ADC(M701CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_1F604((M701MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_1F9E0((M701MODELREC *)thisP, 0);
    fn_1_207A8((M701MODELREC *)thisP, lbl_1_rodata_AE8, 1);
}
#pragma inline_depth(smart)


#pragma dont_inline on
void fn_1_15B68(M701CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_15C18(thisP)) {
        m = (s16)(s32)((M701MODELREC *)thisP)->model;
        Hu3DCameraMotionOn(m, bit);
    }
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_15BC4(M701CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_15C18(thisP)) {
        m = (s16)(s32)((M701MODELREC *)thisP)->model;
        Hu3DCameraMotionOff(m);
    }
}
#pragma dont_inline reset


s32 fn_1_15C18(M701CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}


f32 fn_1_15C4C(M701CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_AEC;
    }
    return fn_1_20620((M701MODELREC *)thisP) / fn_1_2070C((M701MODELREC *)thisP);
}


void fn_1_15CC4(M701CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_20950((M701MODELREC *)thisP)) {
        fn_1_1F604((M701MODELREC *)thisP, -1);
    }
}


asm void fn_1_15D24(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_15CC4
}


asm void fn_1_15D2C(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_15A4C
}


M701MODELREC *fn_1_15D34(M701MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1F604((M701MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on

void fn_1_15D8C(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_15D90(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void *fn_1_15D94(void *p)
{
#define P ((M701LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_135D0(p);
    return p;
#undef P
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_15DF8(void)
{
}
#pragma dont_inline reset


void fn_1_15DFC(M701LOOK *dst, M701LOOK *src)
{
    M701LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

#pragma dont_inline on

/* World/event class ctor: base, two temporaries, registers itself in bss_118, clears +0x20/+0x24. */
void * fn_1_15E5C(M702EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M702VEC vec;
    M702EVHUB *self = p;
    M702VEC *v1;
    M702VEC *v2;

    fn_1_17F78((SPRCACHE *)&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1AEE8((M701PQ *)(&p->queue), &t2, (M701PQ *)(&vec));
    (M702VEC *)fn_1_1A464((M701VEC *)(&vec), 0);
    lbl_1_bss_E8 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_B60;
    return p;
}
#pragma dont_inline reset


void *fn_1_15F14(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1A464(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}


void *fn_1_15F7C(M701VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1A464(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}


void *fn_1_15FDC(M701VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1A464(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

SPRCACHE *fn_1_16034(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_17644((EVMAP *)m, (EVNODE *)*q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
u8 *fn_1_160B8(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_E8 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1A464((M701VEC *)(p + 0x10), 0);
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

                    fn_1_17644((struct M701EvMap_s *)p, (struct M701EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16184 {
extern "C" void fn_1_17FB8(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_18658(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_18554(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_18418(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_18658(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_18554(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_17FB8(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_18418(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_1A0B4(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_17480(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_17E24(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_17480(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_17E24(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_16184(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_1A0B4(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_16330(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_17FB8((SPRCACHE *)&p->set, (SPRNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_163C4(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_17FB8((SPRCACHE *)&p->set, (SPRNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on

/* Remove a listener functor from every key's set. */
void fn_1_16458(EVMAP *m, M701FUNCTOR *f)
{
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;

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
        fn_1_173E4(s, &f);
        fn_1_1758C(&it);
    }
}
#pragma dont_inline reset

#pragma dont_inline on

/* Hub holder ctor: registers itself in bss_11C and news the event hub (bss_118). */
void *fn_1_164E8(void *self)
{
    M701EVHUB *hub;

    lbl_1_bss_10 = self;
    hub = OpNew(sizeof(M701EVHUB));
    if (hub != 0) {
        M701EVHUB *h = hub;
        M701VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M701EVHUB *h3;
        M701EVHUB *h2;
        M701VEC *v;
        M701VEC *v2;

        h2 = h;
        fn_1_17F78((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1AEE8((M701PQ *)&h->queue, &t2, (M701PQ *)&vec);
        fn_1_1A464(&vec, 0);
        lbl_1_bss_E8 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_B60;
        h3 = h;
        hub = h3;
    }
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on

/* Hub holder dtor. */
void *fn_1_165BC(void *self, s16 del)
{
    if (self != 0) {
        M701EVHUB *tmp = lbl_1_bss_E8;
        M701EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_E8 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1A464(&hub->queue, 0);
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

                        fn_1_17644((struct M701EvMap_s *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_10 = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on

void EngineUpdateA(void)
{
    M701EVHUB *tmp = lbl_1_bss_E8;
    M701EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M701VEC *q;

        t = fn_1_1A244((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M701QENT *e1 = (M701QENT *)*dp;
            M701QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_16790(hub, (M701EVMSG *)e);
            fn_1_1ADD0(q);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16790 {
extern "C" void fn_1_1758C(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16958(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_998[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1758C(cursor.position);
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
extern "C" __iterator fn_1_17480(__channel_map *self, const s32 &key);
extern "C" void fn_1_16790(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17480(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16958), packet));
            return;
        }
    }
    printf(lbl_1_data_998, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
#pragma dont_inline reset


#pragma cplusplus on
/* C++ view of M701FUNCTOR: an event receiver whose second virtual takes the packet. */
class M701FunctorV {
public:
    virtual ~M701FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};

extern "C" s32 fn_1_16958(M701FUNCTOR *f, void *arg)
{
    ((M701FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus reset

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16998 {
extern "C" void fn_1_1758C(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16958(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_998[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1AE54(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_E8;
extern "C" const f32 lbl_1_rodata_B60;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1758C(cursor.position);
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
extern "C" __iterator fn_1_17480(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17480(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16958), packet));
            return;
        }
    }
    printf(lbl_1_data_998, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_E8; }
extern "C" void fn_1_16998(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_B60) {
            fn_1_1AE54(&owner->queue, EventEntry(packet, owner->current_time + delay));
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
#pragma dont_inline reset


void fn_1_16C14(void *p)
{
    *(void **)p = &lbl_1_data_9E0;
    *(void **)p = &lbl_1_data_9D0;
}

#pragma dont_inline on

void *fn_1_16C30(void *p, s16 del)
{
#define self ((M701FUNCTOR *)p)
    M701EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M701EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {

        self->vtbl = (void *)&lbl_1_data_9D0;
        tmp = lbl_1_bss_E8;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M701FUNCTOR *fp;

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
                fn_1_173E4(s, &fp);
                fn_1_1758C(&it);
            }
        }
        if (self != 0) {
            self->vtbl = (void *)&lbl_1_data_9E0;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}
#pragma dont_inline reset


void (*M720AnimVec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_16D1C(void *f, s32 key)
{
    M701EVHUB *hub;
    M701EVHUB *tmp = lbl_1_bss_E8;

    hub = tmp;
    fn_1_16184(&hub->map, key, (M701FUNCTOR *)f);
}

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16D70 {
extern "C" void fn_1_1758C(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16958(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_998[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1AE54(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_E8;
extern "C" const f32 lbl_1_rodata_B60;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1758C(cursor.position);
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
extern "C" __iterator fn_1_17480(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17480(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16958), packet));
            return;
        }
    }
    printf(lbl_1_data_998, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_E8; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_B60) {
            fn_1_1AE54(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_16D70(s32 channel, u32 value, void *context, f32 delay)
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
#pragma dont_inline reset

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __SeqLog {
extern "C" void fn_1_1758C(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16958(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_998[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1AE54(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_E8;
extern "C" const f32 lbl_1_rodata_B60;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1758C(cursor.position);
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
extern "C" __iterator fn_1_17480(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17480(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16958), packet));
            return;
        }
    }
    printf(lbl_1_data_998, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_E8; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_B60) {
            fn_1_1AE54(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void SeqLog(s32 channel, u32 value, f32 delay)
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
#pragma dont_inline reset


SPRCACHE *fn_1_172EC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_17644((EVMAP *)m, (EVNODE *)*q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


SPRCACHE *fn_1_17368(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_17FB8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on

/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_173E4(FNSET *s, M701FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_18698(&tmp, s, key);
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

        fn_1_19198(s, px);
    }
    return 1;
}
#pragma dont_inline reset

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_17480 {
extern "C" __iterator fn_1_17480(__int_map *self, const s32 &key)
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


#define IT ((FNNODE **)itp)
/* Tree iterator ++ (works for both node types). */
void fn_1_1758C(void *itp)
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

        while (pq = &(*IT)->parent, g = (FNNODE *)(*pq & ~1), h = g, *IT != h->left) {
            pp = &(*IT)->parent;
            a = (FNNODE *)(*pp & ~1);
            b = a;
            *IT = b;
        }
        pe = &(*IT)->parent;
        e = (FNNODE *)(*pe & ~1);
        f = e;
        *IT = f;
    }
}
#undef IT

#pragma dont_inline on
#pragma dont_inline off
#pragma optimization_level 0
void fn_1_17644(EVMAP *m, EVNODE *n)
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
        if ((a)->left != 0) {
        lb0 = (a)->left;
        if (lb0->left != 0) {
        lc0 = lb0->left;
        if ((lc0)->left != 0) {
        fn_1_17644(m, (lc0)->left);
        }
        if ((lc0)->right != 0) {
        fn_1_17644(m, (lc0)->right);
        }
        fn_1_1A2C4(fn_1_17E20(m), &(lc0)->pair);
        fn_1_1A29C(fn_1_17E18((SPRCACHE *)m), (lc0), 1);
        }
        if (lb0->right != 0) {
        lc1 = lb0->right;
        if ((lc1)->left != 0) {
        fn_1_17644(m, (lc1)->left);
        }
        if ((lc1)->right != 0) {
        fn_1_17644(m, (lc1)->right);
        }
        fn_1_1A2C4(fn_1_17E20(m), &(lc1)->pair);
        fn_1_1A29C(fn_1_17E18((SPRCACHE *)m), (lc1), 1);
        }
        fn_1_17E20(m);
        fn_1_16330(&lb0->pair, -1);
        fn_1_17E18((SPRCACHE *)m);
        OpDelete(lb0);
        }
        if ((a)->right != 0) {
        lb1 = (a)->right;
        if (lb1->left != 0) {
        lc2 = lb1->left;
        if ((lc2)->left != 0) {
        fn_1_17644(m, (lc2)->left);
        }
        if ((lc2)->right != 0) {
        fn_1_17644(m, (lc2)->right);
        }
        fn_1_1A2C4(fn_1_17E20(m), &(lc2)->pair);
        fn_1_1A29C(fn_1_17E18((SPRCACHE *)m), (lc2), 1);
        }
        if (lb1->right != 0) {
        lc3 = lb1->right;
        if ((lc3)->left != 0) {
        fn_1_17644(m, (lc3)->left);
        }
        if ((lc3)->right != 0) {
        fn_1_17644(m, (lc3)->right);
        }
        fn_1_1A2C4(fn_1_17E20(m), &(lc3)->pair);
        fn_1_1A29C(fn_1_17E18((SPRCACHE *)m), (lc3), 1);
        }
        fn_1_17E20(m);
        fn_1_16330(&lb1->pair, -1);
        fn_1_17E18((SPRCACHE *)m);
        OpDelete(lb1);
        }
        fn_1_1A26C(m);
        if (&(a)->pair != 0) {
        (FNSET *)fn_1_1A10C((SPRCACHE *)(&(a)->pair.set), -1);
        }
        fn_1_1A268(&m->root);
        OpDelete(a);
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        if ((a)->left != 0) {
        rb0 = (a)->left;
        if (rb0->left != 0) {
        rc0 = rb0->left;
        if ((rc0)->left != 0) {
        fn_1_17644(m, (rc0)->left);
        }
        if ((rc0)->right != 0) {
        fn_1_17644(m, (rc0)->right);
        }
        fn_1_1A2C4(fn_1_17E20(m), &(rc0)->pair);
        fn_1_1A29C(fn_1_17E18((SPRCACHE *)m), (rc0), 1);
        }
        if (rb0->right != 0) {
        rc1 = rb0->right;
        if ((rc1)->left != 0) {
        fn_1_17644(m, (rc1)->left);
        }
        if ((rc1)->right != 0) {
        fn_1_17644(m, (rc1)->right);
        }
        fn_1_1A2C4(fn_1_17E20(m), &(rc1)->pair);
        fn_1_1A29C(fn_1_17E18((SPRCACHE *)m), (rc1), 1);
        }
        fn_1_17E20(m);
        fn_1_16330(&rb0->pair, -1);
        fn_1_17E18((SPRCACHE *)m);
        OpDelete(rb0);
        }
        if ((a)->right != 0) {
        rb1 = (a)->right;
        if (rb1->left != 0) {
        rc2 = rb1->left;
        if ((rc2)->left != 0) {
        fn_1_17644(m, (rc2)->left);
        }
        if ((rc2)->right != 0) {
        fn_1_17644(m, (rc2)->right);
        }
        fn_1_1A2C4(fn_1_17E20(m), &(rc2)->pair);
        fn_1_1A29C(fn_1_17E18((SPRCACHE *)m), (rc2), 1);
        }
        if (rb1->right != 0) {
        rc3 = rb1->right;
        if ((rc3)->left != 0) {
        fn_1_17644(m, (rc3)->left);
        }
        if ((rc3)->right != 0) {
        fn_1_17644(m, (rc3)->right);
        }
        fn_1_1A2C4(fn_1_17E20(m), &(rc3)->pair);
        fn_1_1A29C(fn_1_17E18((SPRCACHE *)m), (rc3), 1);
        }
        fn_1_17E20(m);
        fn_1_16330(&rb1->pair, -1);
        fn_1_17E18((SPRCACHE *)m);
        OpDelete(rb1);
        }
        fn_1_1A26C(m);
        if (&(a)->pair != 0) {
        (FNSET *)fn_1_1A10C((SPRCACHE *)(&(a)->pair.set), -1);
        }
        fn_1_1A268(&m->root);
        OpDelete(a);
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_1A264(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    if ((root)->left != 0) {
                    fb0 = (root)->left;
                    if (fb0->left != 0) {
                    fc0 = fb0->left;
                    if ((fc0)->left != 0) {
                    fn_1_17FB8((SPRCACHE *)((&n->pair.set)), (SPRNODE *)((fc0)->left));
                    }
                    if ((fc0)->right != 0) {
                    fn_1_17FB8((SPRCACHE *)((&n->pair.set)), (SPRNODE *)((fc0)->right));
                    }
                    fn_1_1A298(fn_1_17E14((&n->pair.set)), &(fc0)->key);
                    fn_1_1A270(fn_1_17E0C((SPRCACHE *)((&n->pair.set))), (fc0), 1);
                    }
                    if (fb0->right != 0) {
                    fc1 = fb0->right;
                    if ((fc1)->left != 0) {
                    fn_1_17FB8((SPRCACHE *)((&n->pair.set)), (SPRNODE *)((fc1)->left));
                    }
                    if ((fc1)->right != 0) {
                    fn_1_17FB8((SPRCACHE *)((&n->pair.set)), (SPRNODE *)((fc1)->right));
                    }
                    fn_1_1A298(fn_1_17E14((&n->pair.set)), &(fc1)->key);
                    fn_1_1A270(fn_1_17E0C((SPRCACHE *)((&n->pair.set))), (fc1), 1);
                    }
                    fn_1_17E14((&n->pair.set));
                    (void)(fb0); /* MATCH HACK */
                    fn_1_17E0C((SPRCACHE *)((&n->pair.set)));
                    OpDelete(fb0);
                    }
                    if ((root)->right != 0) {
                    fb1 = (root)->right;
                    if (fb1->left != 0) {
                    fc2 = fb1->left;
                    if ((fc2)->left != 0) {
                    fn_1_17FB8((SPRCACHE *)((&n->pair.set)), (SPRNODE *)((fc2)->left));
                    }
                    if ((fc2)->right != 0) {
                    fn_1_17FB8((SPRCACHE *)((&n->pair.set)), (SPRNODE *)((fc2)->right));
                    }
                    fn_1_1A298(fn_1_17E14((&n->pair.set)), &(fc2)->key);
                    fn_1_1A270(fn_1_17E0C((SPRCACHE *)((&n->pair.set))), (fc2), 1);
                    }
                    if (fb1->right != 0) {
                    fc3 = fb1->right;
                    if ((fc3)->left != 0) {
                    fn_1_17FB8((SPRCACHE *)((&n->pair.set)), (SPRNODE *)((fc3)->left));
                    }
                    if ((fc3)->right != 0) {
                    fn_1_17FB8((SPRCACHE *)((&n->pair.set)), (SPRNODE *)((fc3)->right));
                    }
                    fn_1_1A298(fn_1_17E14((&n->pair.set)), &(fc3)->key);
                    fn_1_1A270(fn_1_17E0C((SPRCACHE *)((&n->pair.set))), (fc3), 1);
                    }
                    fn_1_17E14((&n->pair.set));
                    (void)(fb1); /* MATCH HACK */
                    fn_1_17E0C((SPRCACHE *)((&n->pair.set)));
                    OpDelete(fb1);
                    }
                    fn_1_1A260((&n->pair.set));
                    (void)(root); /* MATCH HACK */
                    fn_1_1A25C(&(&n->pair.set)->root);
                    OpDelete(root);
                }
            }
        }
    }
    OpDelete(n);
}
#pragma optimization_level reset
#pragma dont_inline reset
#pragma dont_inline reset


void *fn_1_17E0C(SPRCACHE *m)
{
    return &m->root;
}


void *fn_1_17E14(void *a)
{
    return a;
}


void *fn_1_17E18(SPRCACHE *m)
{
    return &m->root;
}


void *fn_1_17E20(void *m)
{
    return m;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_17E24 {
extern "C" const bool lbl_1_data_9F2;
extern "C" const bool lbl_1_data_9F3;
extern "C" __int_map::node *fn_1_18780(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_17E24(__int_map *self, const __int_pair &value)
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
        p = fn_1_18780(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_9F2);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_9F3);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_17F78(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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


#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2
#undef PAIRF
#undef NODE

#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_17FB8
#define TREE_A fn_1_17E14
#define TREE_P fn_1_1A298
#define TREE_R fn_1_17E0C
#define TREE_D fn_1_1A270
#define TREE_X1 fn_1_1A260
#define TREE_X2 fn_1_1A25C
#pragma dont_inline on
/* Frees a listener-set subtree (FNSET / FNNODE share the map layout). */
void fn_1_17FB8(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17FB8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17FB8(m, (c)->right);      }      fn_1_1A298(fn_1_17E14(m), &(c)->pair);      fn_1_1A270(fn_1_17E0C((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17FB8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17FB8(m, (c)->right);      }      fn_1_1A298(fn_1_17E14(m), &(c)->pair);      fn_1_1A270(fn_1_17E0C((SPRCACHE *)m), (c), 1);      }      fn_1_17E14(m);      fn_1_17E0C((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17FB8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17FB8(m, (c)->right);      }      fn_1_1A298(fn_1_17E14(m), &(c)->pair);      fn_1_1A270(fn_1_17E0C((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17FB8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17FB8(m, (c)->right);      }      fn_1_1A298(fn_1_17E14(m), &(c)->pair);      fn_1_1A270(fn_1_17E0C((SPRCACHE *)m), (c), 1);      }      fn_1_17E14(m);      fn_1_17E0C((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1A260(m);      fn_1_1A25C(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17FB8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17FB8(m, (c)->right);      }      fn_1_1A298(fn_1_17E14(m), &(c)->pair);      fn_1_1A270(fn_1_17E0C((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17FB8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17FB8(m, (c)->right);      }      fn_1_1A298(fn_1_17E14(m), &(c)->pair);      fn_1_1A270(fn_1_17E0C((SPRCACHE *)m), (c), 1);      }      fn_1_17E14(m);      fn_1_17E0C((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_17FB8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17FB8(m, (c)->right);      }      fn_1_1A298(fn_1_17E14(m), &(c)->pair);      fn_1_1A270(fn_1_17E0C((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_17FB8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_17FB8(m, (c)->right);      }      fn_1_1A298(fn_1_17E14(m), &(c)->pair);      fn_1_1A270(fn_1_17E0C((SPRCACHE *)m), (c), 1);      }      fn_1_17E14(m);      fn_1_17E0C((SPRCACHE *)m);      OpDelete(b);      }      fn_1_1A260(m);      fn_1_1A25C(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_18418 {
extern "C" const bool lbl_1_data_9F0;
extern "C" const bool lbl_1_data_9F1;
extern "C" __ptr_set::node *fn_1_188C0(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_18418(__ptr_set *self, const u32 &value)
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
        p = fn_1_188C0(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_9F0);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_9F1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on


#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_18554 {
extern "C" __ptr_set::node *fn_1_18A0C(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_18554(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_18A0C(self, other.root());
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
#pragma dont_inline reset


void fn_1_18658(FNSET *s, u8 *a, u8 *b)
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


#pragma cplusplus on
namespace std {
namespace __fn_1_18698 {
extern "C" __iterator fn_1_18698(__ptr_set *self, const u32 &key)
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
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_18780 {
extern "C" char lbl_1_data_A09[];
extern "C" void fn_1_11774(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_A23[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1A2F0(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_A09> __map_lbl_1_data_A09;
extern "C" __map_lbl_1_data_A09::node *fn_1_18780(__map_lbl_1_data_A09 *self, __map_lbl_1_data_A09::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_A23);
    }
    __map_lbl_1_data_A09::node *added = self->node_alloc().allocate(1);
    fn_1_1A2F0(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_11774(added, self->root());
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
#pragma dont_inline reset

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_188C0 {
extern "C" char lbl_1_data_A09[];
extern "C" void fn_1_11774(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_A23[];
typedef __tree<u32, less<u32>, lbl_1_data_A09> __set_lbl_1_data_A09;
extern "C" __set_lbl_1_data_A09::node *fn_1_188C0(__set_lbl_1_data_A09 *self, __set_lbl_1_data_A09::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_A23);
    }
    __set_lbl_1_data_A09::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_11774(added, self->root());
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
#pragma dont_inline reset

#pragma dont_inline on

FNNODE *fn_1_18A0C(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M701FUNCTOR **volatile vb0;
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
    M701FUNCTOR **volatile v80;
    M701FUNCTOR **volatile v7c;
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
    M701FUNCTOR **volatile v50;
    M701FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M701FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M701FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M701FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_A09);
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
            fn_1_1B494(lbl_1_data_A09);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1A400(fn_1_17E0C((SPRCACHE *)dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_18A0C(dst, ls1->left);
                fn_1_19184(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_18A0C(dst, ls1->right);
                fn_1_19184(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1A3CC(fn_1_17E14(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_19128(c3a, fn_1_19154(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1A400(fn_1_17E0C((SPRCACHE *)dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_18A0C(dst, ls2->left);
                fn_1_19184(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_18A0C(dst, ls2->right);
                fn_1_19184(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1A3CC(fn_1_17E14(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_19128(c3b, fn_1_19154(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_17E14(dst);
        if ((v80 = fn_1_1B48C(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M701FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_19154(s2a);
        v2c = v78 = p2a;
        fn_1_190FC(&v78->parent, v0b != 0);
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
            fn_1_1B494(lbl_1_data_A09);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1A400(fn_1_17E0C((SPRCACHE *)dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_18A0C(dst, ls3->left);
                fn_1_19184(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_18A0C(dst, ls3->right);
                fn_1_19184(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1A3CC(fn_1_17E14(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_19128(c3c, fn_1_19154(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1A400(fn_1_17E0C((SPRCACHE *)dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_18A0C(dst, ls4->left);
                fn_1_19184(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_18A0C(dst, ls4->right);
                fn_1_19184(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1A3CC(fn_1_17E14(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_19128(c3d, fn_1_19154(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_17E14(dst);
        if ((v50 = fn_1_1B48C(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M701FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_19154(s2b);
        v14 = v48 = p2b;
        fn_1_190FC(&v48->parent, v0a != 0);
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
#pragma dont_inline reset


void fn_1_190FC(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}


void fn_1_19128(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}


u8 fn_1_19154(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}


void fn_1_19184(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

#pragma dont_inline on

#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_19198 {
extern "C" void fn_1_192D4(__node_base *removed, __node_base *root);
extern "C" void fn_1_19198(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_192D4(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline reset


#pragma cplusplus on
namespace std {
namespace __fn_1_192D4 {
extern "C" void fn_1_192D4(__node_base *removed, __node_base *root)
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


EVPAIR *fn_1_1A0B4(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_18554(dst, set);
    return self;
}


SPRCACHE *fn_1_1A10C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_17FB8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


GAMESHELL *fn_1_1A190(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on

void *fn_1_1A1EC(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_9E0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset


f32 fn_1_1A244(f32 x)
{
    return lbl_1_rodata_B88 * x;
}


void fn_1_1A25C(void *a)
{
}


void fn_1_1A260(void *a)
{
}


void *fn_1_1A264(void *p)
{
    return p;
}


void fn_1_1A268(void *p)
{
}


void fn_1_1A26C(void *p)
{
}


void fn_1_1A270(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}


void fn_1_1A298(void *m, void *pair)
{
}


void fn_1_1A29C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}


void fn_1_1A2C4(void *alloc, void *elem)
{
    fn_1_16330(elem, -1);
}


void fn_1_1A2F0(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1A344(p, srcv);
    }
}


EVPAIR *fn_1_1A344(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1A390(&dst->set, &src->set);
    return dst;
}


FNSET *fn_1_1A390(FNSET *dst, FNSET *src)
{
    fn_1_18554(dst, src);
    return dst;
}


void fn_1_1A3CC(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}


void *fn_1_1A400(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_A09);
        fn_800F6464();
    }
    return p;
}

#pragma dont_inline on
/* vector<M701MOTENT> dtor shape: clear, free the buffer, free the object. */
M701VEC *fn_1_1A464(M701VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1A4F0(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset


#pragma cplusplus on
namespace std {
namespace __fn_1_1A4F0 {
extern "C" void fn_1_1A4F0(__vector<__words<4> > *self)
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

/* vector<M701QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A54C {
extern "C" char lbl_1_data_9F4[];
extern "C" char lbl_1_data_A09[];
extern "C" void fn_1_1A54C(__vector<EventEntry, lbl_1_data_A09> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_9F4);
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
#pragma dont_inline reset


/* vector<M701QENT>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A6CC {
extern "C" char lbl_1_data_A09[];
extern "C" char lbl_1_data_A3E[];
extern "C" void fn_1_1A6CC(__vector<EventEntry, lbl_1_data_A09> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_A3E);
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
            __vector<EventEntry, lbl_1_data_A09> temporary(self->allocator_ref());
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
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1ADD0 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1B0F4(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1ADD0(__queue *self)
{
    fn_1_1B0F4(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1AE54(M701VEC *qv, M701QENT *ent)
{
#define Q ((M701PQ *)qv)
    M701QENT **pd = &Q->data;
    M701QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M701QENT **pd2;
    M701QENT *last;
    M701QENT **pd3;
    M701QENT *first;

    fn_1_1A6CC(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_1AFCC(first, last, pc);
#undef Q
}
#pragma dont_inline reset

#pragma dont_inline on

/* priority_queue ctor from a vector: copy the elements, then make_heap. */
M701PQ *fn_1_1AEE8(M701PQ *v, u8 *volatile cmp, M701PQ *src) // MATCH HACK
{
    M701QENT **pd1;
    M701QENT **pd2;
    M701QENT **pd3;
    M701QENT **pd4;
    M701PQ *self = v;
    M701PQ *self2 = self;
    M701PQ *srcv = src;
    M701PQ *volatile src2 = srcv; // MATCH HACK
    u8 *pc1;
    M701QENT *last;
    M701QENT *first;
    u8 *pc2;
    M701QENT *mlast;
    M701QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1; // MATCH HACK
    pc1 = &c1;
    pd1 = &src->data;
    last = *pd1 + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_1A54C((M701VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1B218(mfirst, mlast, pc2);
    return v;
}
#pragma dont_inline reset


void fn_1_1AFCC(M701QENT *first, M701QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M701QENT *pp;
    M701QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M701QENT tmp;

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

#pragma dont_inline on
void fn_1_1B0F4(M701QENT *first, M701QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M701QENT t2;
    M701QENT t1;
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
            fn_1_1B3A0(first, n, 0, &t2, pc);
        }
    }
}
#pragma dont_inline reset

/* make_heap. */
static inline void M701HeapAdjust(M701QENT *first, s32 len, s32 hole, M701QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1B3A0(first, len, hole, val, pc);
}

void fn_1_1B218(M701QENT *first, M701QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M701QENT *pp;
    M701QENT *cr;
    M701QENT *cl;
    s32 ci;
    s32 child;
    M701QENT *cp;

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
                M701QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M701HeapAdjust(first, n, child, &tmp, *cmp);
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


/* adjust_heap (sift down), the comparator is unused. */
static u8 QEntGt_783(M701QENT *a, M701QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}


/* adjust_heap (sift down), the comparator is unused. */
void fn_1_1B3A0(M701QENT *first, s32 len, s32 hole, M701QENT *val, u8 *cmp)
{
    M701QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M701QENT *cp;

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


void *fn_1_1B48C(s32 size, void *p)
{
    return p;
}


void fn_1_1B494(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}


/* Base object ctor: list node, vtable (data_1270), type; registers itself under its type. */
void *fn_1_1B4D0(M701OBJ *thisP, s32 type)
{
    M701OBJ *base = thisP;
    M701REG *tmp;
    M701REG *reg;

    fn_1_1DB70((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_A60;
    thisP->type = type;
    tmp = lbl_1_bss_C;
    reg = tmp;
    fn_1_1B954(reg, thisP);
    return thisP;
}


void *fn_1_1B554(M701VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DB7C((LNODE *)v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}


void *fn_1_1B5AC(void *obj, s16 del)
{
    if (obj != 0) {
        ((M701OBJ *)obj)->vtbl = (void **)lbl_1_data_A60;
        if (obj != 0) {
            fn_1_1DB7C((LNODE *)((LNODE *)obj), 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline on

/* Registry singleton (bss_64): type -> list head, type -> pre hook, type -> post hook. */
M701REG *fn_1_1B618(M701REG *thisP)
{
    M701REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_C = thisP;
    self = thisP;
    fn_1_1CE0C((SPRCACHE *)&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1D40C((SPRCACHE *)pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1D40C((SPRCACHE *)post, &postCmp[0], &postCmp[1]);
    return thisP;
}
#pragma dont_inline reset


SPRCACHE *fn_1_1B6A4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1CE4C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on

/* Registry destructor: destroys every object list of the type map, then the three maps. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1B728 {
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
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_1758C(const __node_base *&position);
extern "C" void fn_1_1DB7C(Node *self, s16 mode);
extern "C" void fn_1_1CE4C(__hook_map *self, void *node);
extern "C" void fn_1_1C84C(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1B728(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_1758C(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1DB7C(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1CE4C(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1CE4C(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1C84C(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_C = 0;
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
#pragma dont_inline reset


/* Registers an object in the list of its type, creating the list on first use. */
typedef struct M751RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

void fn_1_1B954(M701REG *reg, M701OBJ *obj)
{
    REGINS ins;
    REGPAIR pair;
    REGITER it;
    REGITER found;
    s32 key;
    REGNODE *volatile end; // MATCH HACK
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
    fn_1_1C3C8((SPRNODE **)&found.n, (SPRCACHE *)&reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_1DB70(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1CCB8(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_1DC34((LNODE *)obj, lst);
}


#pragma cplusplus on

extern "C" void fn_1_1BA3C(void *obj)
{
    ((M701ObjV *)obj)->update();
}
#pragma cplusplus reset

#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1BA70 {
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
extern "C" s32 fn_1_1C028(s32 category);
extern "C" void fn_1_1BA3C(GameObject *object);
extern "C" void fn_1_1D8B4(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_1BA70(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1C028(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1D8B4(entry.second, fn_1_1BA3C);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on

/* Per-frame engine tick: calls the manager's per-group update (lbl_1_data_A70 = fn_1_1BA70) for every group. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
/* mem_fun / bind1st for a one-argument member function (MSL <functional>). */
template <class Result, class T, class Arg> class mem_fun1_t {
public:
    Result (T::*call_target_)(Arg);
    explicit mem_fun1_t(Result (T::*function)(Arg)) : call_target_(function) {}
    Result operator()(T *object, Arg argument) const { return (object->*call_target_)(argument); }
};
template <class Result, class T, class Arg>
inline mem_fun1_t<Result, T, Arg> mem_fun(Result (T::*function)(Arg))
{
    return mem_fun1_t<Result, T, Arg>(function);
}
template <class Result, class T, class Arg> class __mem_binder1st {
public:
    mem_fun1_t<Result, T, Arg> op;
    T *value;
    __mem_binder1st(const mem_fun1_t<Result, T, Arg> &operation, T *const first) : op(operation), value(first) {}
    Result operator()(Arg second) const { return op(value, second); }
};
template <class Result, class T, class Arg, class U>
inline __mem_binder1st<Result, T, Arg> bind1st(const mem_fun1_t<Result, T, Arg> &operation, const U &first)
{
    return __mem_binder1st<Result, T, Arg>(operation, first);
}
namespace __EngineUpdateB {
extern "C" void fn_1_1758C(const __node_base *&position); /* tree iterator increment */
struct GameObjectGroup;
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
struct __group_iterator {
    const __node_base *position;
    __group_iterator(const __node_base *p) : position(p) {}
    __group_entry &operator*() const
    {
        return static_cast<__group_map::node *>(const_cast<__node_base *>(position))->value;
    }
    __group_iterator &operator++()
    {
        fn_1_1758C(position);
        return *this;
    }
    bool operator!=(const __group_iterator &other) const { return position != other.position; }
};
/* The tree with the map's own iterator type (the iterator is built inside the tree's begin()/end()). */
struct __group_tree : __group_map {
    __group_iterator begin() { return front(); }
    __group_iterator end() { return reinterpret_cast<__node_base *>(&node_root.second()); }
};
struct GroupMap {
    __group_tree entries;
    __group_iterator begin() { return entries.begin(); }
    __group_iterator end() { return entries.end(); }
};
struct GameObjectManager {
    GroupMap groups;
    static GameObjectManager *instance();
    void updateGroup(__group_entry &entry);
};
extern "C" GameObjectManager *lbl_1_bss_C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_C;
}
typedef void (GameObjectManager::*GroupFn)(__group_entry &);
extern "C" s32 lbl_1_data_A70[3];

extern "C" void EngineUpdateB(void)
{
    GameObjectManager *manager = GameObjectManager::instance();

    for_each(manager->groups.begin(), manager->groups.end(),
        bind1st(mem_fun(*(GroupFn *)lbl_1_data_A70), manager));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on

/* Set (fn != 0) or clear (fn == 0) the pre hook of a type. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1BD8C {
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
extern "C" void fn_1_1BD8C(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1C5FC(&manager->preUpdate, category);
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
#pragma dont_inline reset


/* Sets (fn != 0) or clears the pre hook of a type. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1BE94 {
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
extern "C" void fn_1_1BE94(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1C5FC(&manager->postUpdate, category);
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

#pragma dont_inline on

/* Object list of a type, or NULL. */
LNODE *fn_1_1BF9C(s32 key)
{
    M701REG *reg;
    REGPAIR *pp;
    REGNODE *e1;
    M701REG *tmp;
    M701REG *tmp2;
    REGNODE *e0;
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;

    tmp = lbl_1_bss_C;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_1C3C8((SPRNODE **)&found, (SPRCACHE *)&reg->types, &key);
    it = found;
    e0 = (REGNODE *)&reg->types.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        return NULL;
    }
    pp = &it->pair;
    return (LNODE *)pp->val;
}
#pragma dont_inline reset

#pragma dont_inline on

/* ---- type registry (M701REG): per-type object lists with pre/post hooks ---- */

/* Count of objects registered for a type. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1C028 {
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
inline GameObjectGroup *findGameObjectGroup(s32 category)
{
    GameObjectManager *manager = GameObjectManager::instance();
    __iterator position = manager->groups.find(category);
    if (position == manager->groups.end()) {
        return 0;
    }
    return __group_of(position).second;
}
extern "C" s32 fn_1_1C028(s32 category)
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
#pragma dont_inline reset


/* Copies the objects registered under `key` into the vector `out`. */
#pragma dont_inline on
void fn_1_1C11C(s32 key, M701INTVEC *out)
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
    M701REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M701REG *reg;
    M701REG *r23;
    REGNODE *e2;
    M701REG *tmp;
    M701REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_C;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1C3C8((SPRNODE * *)(&found), (SPRCACHE *)(&reg->types), &keyc);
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
            VecInsert(out, pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}
#pragma dont_inline off


SPRCACHE *fn_1_1C24C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1CE4C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


SPRCACHE *fn_1_1C2C8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1C84C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


SPRCACHE *fn_1_1C34C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1C84C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


/* lower_bound-style find: *out = the node with key, or end() (= &m->root). Returns out. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1C3C8 {
extern "C" __iterator fn_1_1C3C8(__int_map *self, const s32 &key)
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
namespace __fn_1_1C4D4 {
extern "C" __int_map::node *fn_1_1D5B4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1C4D4(__int_map *self, const s32 &key)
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
        return fn_1_1D5B4(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Removes the entry for `key` from a registry map; returns whether it existed. */

u8 fn_1_1C5FC(REGMAP *m, s32 *key)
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
    fn_1_1D71C(m, &pit->n);
    return 1;
}


/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1C740 {
extern "C" __iterator fn_1_1C740(__int_map *self, const s32 &key)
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


#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2
#undef PAIRF
#undef NODE

#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_1C84C
#define TREE_A fn_1_1CCB4
#define TREE_P fn_1_1DA34
#define TREE_R fn_1_1CCAC
#define TREE_D fn_1_1DA0C
#define TREE_X1 fn_1_1DA00
#define TREE_X2 fn_1_1D9FC
/* Frees a subtree of a (key, value) map. */
#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1C84C {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_1CCB4(Tree *self);
extern "C" void *fn_1_1CCAC(Tree *self);
extern "C" void fn_1_1DA34(void *allocator, Element *element);
extern "C" void fn_1_1DA0C(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_1DA00(Tree *self);
extern "C" void *fn_1_1D9FC(TreeNode **root);
extern "C" void fn_1_1C84C(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_1C84C(self, node->left);
    }
    if (node->right) {
        fn_1_1C84C(self, node->right);
    }
    fn_1_1DA34(fn_1_1CCB4(self), &node->value);
    fn_1_1DA0C(fn_1_1CCAC(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_1CCB4(self), &node->value);
    deallocateNode(fn_1_1CCAC(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_1DA00(self), &node->value);
    deallocateNode(fn_1_1D9FC(&self->root), node, 1);
}
extern "C" void fn_1_1C84C(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
#pragma dont_inline off

void *fn_1_1CCAC(SPRCACHE *m)
{
    return &m->root;
}

#pragma dont_inline on

void *fn_1_1CCB4(void *p)
{
    return p;
}
#pragma dont_inline reset


/* map<s32, T>::insert(pair): finds the slot, links a node when the key is new. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1CCB8 {
extern "C" const bool lbl_1_data_A7E;
extern "C" const bool lbl_1_data_A7F;
extern "C" __int_map::node *fn_1_1D44C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__int_map *self, const __int_pair &value)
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
        p = fn_1_1D44C(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_A7E);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_A7F);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_1CE0C(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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


#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2
#undef PAIRF
#undef NODE

#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_1CE4C
#define TREE_A fn_1_1D2B4
#define TREE_P fn_1_1DA60
#define TREE_R fn_1_1D2AC
#define TREE_D fn_1_1DA38
#define TREE_X1 fn_1_1DA08
#define TREE_X2 fn_1_1DA04
/* Frees a subtree of a second (key, value) map. */
#pragma dont_inline on
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1CE4C {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_1D2B4(Tree *self);
extern "C" void *fn_1_1D2AC(Tree *self);
extern "C" void fn_1_1DA60(void *allocator, Element *element);
extern "C" void fn_1_1DA38(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_1DA08(Tree *self);
extern "C" void *fn_1_1DA04(TreeNode **root);
extern "C" void fn_1_1CE4C(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_1CE4C(self, node->left);
    }
    if (node->right) {
        fn_1_1CE4C(self, node->right);
    }
    fn_1_1DA60(fn_1_1D2B4(self), &node->value);
    fn_1_1DA38(fn_1_1D2AC(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_1D2B4(self), &node->value);
    deallocateNode(fn_1_1D2AC(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_1DA08(self), &node->value);
    deallocateNode(fn_1_1DA04(&self->root), node, 1);
}
extern "C" void fn_1_1CE4C(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
#pragma dont_inline off
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2
#undef PAIRF
#undef NODE

void *fn_1_1D2AC(SPRCACHE *m)
{
    return &m->root;
}

#pragma dont_inline on

void *fn_1_1D2B4(void *p)
{
    return p;
}
#pragma dont_inline reset


/* map<s32, T>::insert(pair) for the pre-hook map. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D2B8 {
extern "C" const bool lbl_1_data_A7C;
extern "C" const bool lbl_1_data_A7D;
extern "C" __int_map::node *fn_1_1D5B4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__int_map *self, const __int_pair &value)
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
        p = fn_1_1D5B4(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_A7C);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_A7D);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_1D40C(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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


/* Allocates a node under `parent`, links it and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D44C {
extern "C" char lbl_1_data_A9D[];
extern "C" void fn_1_11774(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_AB7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_A9D> __map_lbl_1_data_A9D;
extern "C" __map_lbl_1_data_A9D::node *fn_1_1D44C(__map_lbl_1_data_A9D *self, __map_lbl_1_data_A9D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_AB7);
    }
    __map_lbl_1_data_A9D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_11774(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Creates a tree node for `pair` (0x14 bytes), links it under `parent` and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D5B4 {
extern "C" char lbl_1_data_A9D[];
extern "C" void fn_1_11774(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_AB7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_A9D> __map_lbl_1_data_A9D;
extern "C" __map_lbl_1_data_A9D::node *fn_1_1D5B4(__map_lbl_1_data_A9D *self, __map_lbl_1_data_A9D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_AB7);
    }
    __map_lbl_1_data_A9D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_11774(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Erases the node at *it from the map, moving *it and the begin pointer off it first. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D71C {
extern "C" void fn_1_192D4(__node_base *removed, __node_base *root);
extern "C" void fn_1_1D71C(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_192D4(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


GAMESHELL *fn_1_1D858(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
void fn_1_1D8B4(LNODE *list, void (*fn)(void *obj))
{
    u8 e1 = 0;
    u8 e2;

    if (list->next == list && list->next == list->prev) {
        e1 = 1;
    }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1DB70(t);
        fn_1_1DC64(list, &tmp);
        goto check;
    body: {
        LNODE *a = tmp.next;
        LNODE *b = a;
        LNODE *n = b;

        fn_1_1DBE0(n);
        fn_1_1DC34(n, list);
        fn(n);
    }
    check:
        e2 = 0;
        if (tmp.next == &tmp && tmp.next == tmp.prev) {
            e2 = 1;
        }
        if (e2 == 0) {
            goto body;
        }
        fn_1_1DB7C(&tmp, 0);
    }
}


void *fn_1_1D9A4(M701VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1DB7C((LNODE *)v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on

void fn_1_1D9FC(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_1DA00(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_1DA04(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_1DA08(void *p)
{
}
#pragma dont_inline reset


void fn_1_1DA0C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

#pragma dont_inline on

void fn_1_1DA34(void *a, void *pair)
{
}
#pragma dont_inline reset


void fn_1_1DA38(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

#pragma dont_inline on

void fn_1_1DA60(void *a, void *pair)
{
}
#pragma dont_inline reset


void *fn_1_1DA64(M701HOOK *thisP)
{

    fn_1_1F284((M701MODELREC *)thisP, fn_1_1DB2C);
    thisP->vtbl = lbl_1_data_AD8;
    fn_1_1FB8C((M701MODELREC *)thisP, thisP);
    return thisP;
}


void *fn_1_1DAB8(M701HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_AD8;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_1F604((M701MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


#pragma cplusplus on
namespace std {
namespace __fn_1_1DB2C {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_1DB2C(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
void fn_1_1DB70(LNODE *n)
{

    n->next = n;
    n->prev = n;
}
#pragma dont_inline reset

#pragma dont_inline on

void *fn_1_1DB7C(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            OpDelete(n);
        }
    }
    return n;
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_1DBE0(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_1DC04(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}
#pragma dont_inline reset

#pragma dont_inline on

void fn_1_1DC34(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}
#pragma dont_inline reset


/* Splice the whole list `this` in front of `other` (leaves `this` empty). */
void fn_1_1DC64(LNODE *thisP, LNODE *other)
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


void fn_1_1DCEC(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1DDA4(cmp, (LSN *)thisP->next);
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


/* Recursive merge sort of a singly linked chain (split in half, sort both, merge). */
LSN *fn_1_1DDA4(LSNCMP cmp, LSN *head)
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
    second = fn_1_1E44C(first);
    first = fn_1_1DDA4(cmp, first);
    second = fn_1_1DDA4(cmp, second);
    return fn_1_1E4A0(cmp, first, second);
}

#pragma dont_inline on
LSN *fn_1_1E44C(LSN *a)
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
#pragma dont_inline reset

#pragma dont_inline on

/* Merge two sorted singly linked lists. */
LSN *fn_1_1E4A0(LSNCMP cmp, LSN *a, LSN *b)
{
    struct {
        LSN *next;
        LSN *prev;
    } head; /* sentinel node */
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

#pragma dont_inline on

GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_5C = thisP;
    thisP->vtbl = (GAMESHELLVTBL *)lbl_1_data_AE8;
    thisP->mode = 0;
    thisP->retHis = 1;
    fn_1_23310();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}
#pragma dont_inline reset


/* Shell destructor: outside battle minigames, every winner slot gets the base coin bonus (10) unless flag 0x10010 is set. */
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (GAMESHELLVTBL *)lbl_1_data_AE8;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *s = lbl_1_bss_5C;
            GAMESHELL *s2 = s;
            GAMESHELL *shell = s2;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = shell->winner[i];

                if (player >= 0 && !_CheckFlag(0x10010)) {
                    GwPlayer[player].mgCoinBonus = 10;
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_5C = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Starts the shell with its own object manager: setup hook, then the per-frame object. Unused here. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E6D8 {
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
extern "C" void fn_1_1E7D8(OMOBJ *object);
extern "C" void fn_1_1E6D8(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, fn_1_1E7D8);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Starts the shell on the actor object manager: setup hook, then the per-frame object. */
#pragma cplusplus on
/* C++ view of GAMESHELL: the original class registers its objects through a virtual. */
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
    virtual void update() = 0;
    virtual void onExit() = 0;
};

extern "C" void fn_1_1E75C(GAMESHELL *shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, fn_1_1E7D8);
}
#pragma cplusplus reset

void fn_1_1E7C4(void)
{
    lbl_1_bss_FD = 1;
}


void fn_1_1E7D8(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (lbl_1_bss_FD == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = GameShell_ExitObjFunc;
    } else {
        GAMESHELL *shell = ShellGet();

        GameShell_IsFinal(shell);
    }
}


#pragma cplusplus on
extern "C" void GameShell_IsFinal(GAMESHELL *shell)
{
    s32 done;

    ((GameShellV *)shell)->update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
    (void)done; // MATCH HACK
}
#pragma cplusplus reset


#pragma cplusplus on
extern "C" void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();

    if (WipeCheckEnd()) {
        GameShell_IsFinal(shell);
        return;
    }
    ((GameShellV *)shell)->onExit();
    delete (GameShellV *)shell;
    CharModelKill(-1);
    omOvlReturnEx(lbl_1_bss_FC == 0 ? 1 : shell->retHis, 1);
}
#pragma cplusplus reset


void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_5C;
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
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_5C;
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


void GameShell_MesStart(void)
{
    GAMESHELL *s = lbl_1_bss_5C;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;

    shell->mesId = GMesCreate(2, 0);
}


void GameShell_MesFinish(void)
{
    GAMESHELL *s = lbl_1_bss_5C;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;

    shell->mesId = GMesCreate(2, 1);
}


static u8 ShellIdle(GAMESHELL *shell)
{
    u32 r = shell->mode <= 0;

    return r;
}
s32 GameShell_MesDone(void)
{
    GAMESHELL *s = lbl_1_bss_5C;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;
    s32 done = 0;

    if (!GMesStatGet(-1)) {
        if (ShellIdle(shell)) {
            done = 1;
        }
    }
    return done;
}


void GameShell_ShowResult(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = lbl_1_bss_5C;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_F4;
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


void GameShell_ShowRecord(s32 record)
{
    if (!_CheckFlag(0x10010)) {
        GAMESHELL *s = lbl_1_bss_5C;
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
    lbl_1_bss_FC = 1;
    omSysExitReq = 1;
}

#pragma dont_inline on

void fn_1_1EEE4(void)
{
}
#pragma dont_inline reset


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


GAMESHELL *fn_1_1EFA8(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_5C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


void fn_1_1F004(void)
{
    lbl_1_bss_F0 = SecToFrames(2);
    lbl_1_bss_F4 = (s32)fn_1_2658(3.5);
    lbl_1_bss_F8 = (s32)fn_1_2658(3.5);
}

#pragma dont_inline on

void fn_1_1F084(void)
{
}
#pragma dont_inline reset


void fn_1_1F088(M701MODELREC *thisP)
{
    if (lbl_1_bss_100 != 0) {
        fn_1_1F64C(thisP, 0x4000);
    }
    if (lbl_1_bss_101 != 0) {
        fn_1_1F64C(thisP, 0x40000040);
        fn_1_1F64C(thisP, 0x40000001);
    }
}


M701MODELREC *fn_1_1F104(M701MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_1F088(thisP);
    return thisP;
}


M701MODELREC *fn_1_1F1A0(M701MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_1F1E4(thisP, dataNum);
    return thisP;
}


void fn_1_1F1E4(M701MODELREC *thisP, s32 dataNum)
{
    fn_1_1F604(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1F088(thisP);
}


void *fn_1_1F284(M701MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_1F088(thisP);
    return thisP;
}


s32 fn_1_1F320(s32 n)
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


M701MODELREC *fn_1_1F38C(M701MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_1F320(kind));

    thisP->model = id;
    fn_1_1F088(thisP);
    return thisP;
}


M701MODELREC *fn_1_1F4A0(M701MODELREC *thisP, M701MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1F088(thisP);
    return thisP;
}


M701MODELREC *fn_1_1F550(M701MODELREC *thisP, M701MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1F088(thisP);
    return thisP;
}


s16 fn_1_1F604(M701MODELREC *thisP, s16 id)
{
    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}


#pragma dont_inline on
void fn_1_1F64C(M701MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}
#pragma dont_inline reset


void fn_1_1F684(M701MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}


u32 fn_1_1F6BC(M701MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}


void fn_1_1F6F0(M701MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}


void fn_1_1F76C(M701MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}


Vec *fn_1_1F7B4(M701MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}


void fn_1_1F7FC(M701MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}


Vec *fn_1_1F844(M701MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}


void fn_1_1F88C(M701MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}


f32 fn_1_1F8DC(M701MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}


void fn_1_1F918(M701MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}


void fn_1_1F960(M701MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}


void fn_1_1F9A8(M701MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}


void fn_1_1F9E0(M701MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}


void fn_1_1FA18(M701MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}


u8 fn_1_1FA50(M701MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}


void fn_1_1FA9C(M701MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}


s32 fn_1_1FB04(M701MODELREC *thisP, u8 dynamicF)
{

    return Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}


void fn_1_1FB48(M701MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}


void fn_1_1FB8C(M701MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}


Mtx *fn_1_1FBAC(M701MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}


void fn_1_1FBCC(M701MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}


void fn_1_1FC34(M701MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}


M701NODE *fn_1_1FC78(M701MODELREC *thisP, const char *name)
{
    M701NODE *obj = (M701NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}


void fn_1_1FCC4(M701MODELREC *thisP, M701VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M701INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}


void fn_1_1FD70(M701MODELREC *thisP, M701VEC *out, char *name)
{
    M701VEC tmp;
    M701VEC *a = &tmp;
    M701VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_14AEC(b, 1, (s32 *)&name);
    fn_1_1FF28(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

#pragma dont_inline on

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_1FE08(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset

#pragma dont_inline on

M701INTVEC *fn_1_1FE9C(M701INTVEC *thisP, s16 del)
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
#pragma dont_inline reset


#pragma cplusplus on
namespace std {
namespace __fn_1_1FF28 {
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
extern "C" void VecInsert(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_20CB0(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { VecInsert(this, end(), 1, value); }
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
        VecInsert(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_20CB0(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_1FF28(s16 *model, NameList *found, NameList *names)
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


void fn_1_200A4(M701MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}


void fn_1_200D4(M701MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}


void fn_1_20138(M701MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}


void fn_1_2019C(M701MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}


void fn_1_201CC(M701MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}


void fn_1_201FC(M701MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}


void fn_1_20234(M701MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}


void fn_1_20264(M701MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}


void fn_1_202C8(M701MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}


void fn_1_20328(M701MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}


void fn_1_20388(M701MODELREC *thisP, char *objName)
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


void fn_1_2041C(M701MODELREC *thisP, char *objName)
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


Vec *fn_1_204B0(M701MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}


void fn_1_20500(M701MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}


void fn_1_20538(M701MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}


void fn_1_20570(M701MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}


void fn_1_205A8(M701MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}


f32 fn_1_20620(M701MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}


f32 fn_1_206A4(M701MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}


f32 fn_1_206D8(M701MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}


f32 fn_1_2070C(M701MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}


f32 fn_1_20740(M701MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}


f32 fn_1_20774(M701MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}


void fn_1_207A8(M701MODELREC *thisP, f32 speed, u8 inFrames)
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


void fn_1_208B0(M701MODELREC *thisP, f32 speed, u8 inFrames)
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


u8 fn_1_20950(M701MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}


s32 fn_1_209B8(M701MODELREC *thisP)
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


u8 fn_1_20AE0(M701MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}


void fn_1_20B24(M701MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}


void fn_1_20B54(M701MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}


void fn_1_20B84(M701MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}


void fn_1_20BC4(M701MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}


void fn_1_20C04(M701MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}


void fn_1_20C34(M701MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}


void fn_1_20C88(void)
{
    lbl_1_bss_100 = 1;
}


void fn_1_20C9C(void)
{
    lbl_1_bss_101 = 1;
}

void **fn_1_20CB0(M701VEC *v, void **it)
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


void fn_1_20D40(M701MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

#pragma dont_inline on
void fn_1_20DB4(M701MT *r, u32 *key, u32 len)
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
#pragma dont_inline reset

u32 fn_1_20F78(M701MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_CF0[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_CF0[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_CF0[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* Mersenne Twister outputs: top 31 bits as an int, and a float in [0, 1) from 23 bits. */
u32 fn_1_21104(M701MT *r)
{
    return fn_1_20F78(r) >> 1;
}


f32 fn_1_2129C(M701MT *r)
{
    return fn_1_20F78(r) * 2.3283064e-10f;
}


f32 fn_1_21460(M701MT *r)
{
    return fn_1_20F78(r) * 2.3283064e-10f;
}


f32 fn_1_21624(M701MT *r)
{
    return (0.5f + fn_1_20F78(r)) * 2.3283064e-10f;
}


f64 fn_1_217F8(M701MT *r)
{
    u32 a = fn_1_20F78(r) >> 5;
    u32 b = fn_1_20F78(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}


f32 fn_1_21B70(M701MT *r)
{
    u32 v = fn_1_20F78(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
void RandSeed(u32 seed)
{
    fn_1_20D40(&lbl_1_bss_108, seed);
}
#pragma dont_inline reset

#pragma dont_inline on

s32 fn_1_21D70(void)
{
    return fn_1_21104(&lbl_1_bss_108);
}
#pragma dont_inline reset

#pragma dont_inline on

s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_21104(&lbl_1_bss_108) % n;
    }
    return r;
}
#pragma dont_inline reset

#pragma dont_inline on

f32 fn_1_21DF4(void)
{
    return fn_1_21B70(&lbl_1_bss_108);
}
#pragma dont_inline reset


f32 fn_1_21E1C(f32 scale)
{
    return scale * fn_1_217F8(&lbl_1_bss_108);
}

#pragma dont_inline on

f32 fn_1_21E54(f32 a, f32 b)
{
    return a + (b - a) * fn_1_2129C(&lbl_1_bss_108);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_21EA4(void)
{
    fn_1_20D40(&lbl_1_bss_108, 5489);
}
#pragma dont_inline reset
