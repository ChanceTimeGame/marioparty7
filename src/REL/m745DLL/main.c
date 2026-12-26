#define M745DLL_IMPL /* sound helpers see the wide (m725-style) audio and voice prototypes */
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
/* The original used C++ new-expressions: operator new and these constructors keep their mangled names
   (config symbols.txt) so `new T(..)` in the C++ regions resolves to the C functions below. */
#define OpNew __nw__FUl
#define fn_1_29D68 __ct__13M745ModelRecCFl /* M745ModelRecC(s32 dataNum) */
#define fn_1_146C8 __ct__9M745ItemCFP14M745ModelRec_slllPstructPstruct /* M745ItemC(src, side, owner, kind, color, goal) */
#define fn_1_6A10 __ct__11M745MotObjCFllPstructPstruct /* M745MotObjC(unk4, key, pos, rot) */
#define fn_1_93B4 __ct__13M745ModelObjCFv /* M745ModelObjC() */
#define fn_1_27AC __ct__12M745PartObjCFP10AnimData_sPstruct /* M745PartObjC(anim, pos) */
#define fn_1_3840 __ct__9M745DustCFP10AnimData_sPstruct /* M745DustC(anim, pos) */
#define fn_1_1C484 __ptmf_test
#define fn_1_1C558 __ptmf_scall
#define fn_1_330 __ct__8M745ComCFP10M745Unit_sl /* M745ComC(owner, level) */
#define fn_1_80 __ct__11M745PadCtlCFP10M745Unit_s /* M745PadCtlC(owner) */
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"
void fn_1_31F90(void);
void fn_1_310B8(void);

/* ---- types (from twin modules) ---- */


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
/* Virtual-call view of GAMESHELL (vptr at +0; slots dtor, setup, update, onExit). */
class M745VShell {
public:
    virtual M745VShell *vdtor(s16 del);
    virtual void setup(OMOBJMAN *objMan);
    virtual void update();
    virtual void onExit();
};
#pragma cplusplus reset
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))
typedef struct M745IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M745INTVEC;
typedef struct M745Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M745DELEGATE;
/* MgTimer holder with a small state machine (state at +0x14, counter at +0x18). */
typedef struct M745TimerHolder_s {
    /* 0x00 */ MGTIMER *timer;
    /* 0x04 */ u8 base[8]; /* listener base (fn_1_26280 dtor) */
    /* 0x0C */ void *vtbl2;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ s32 state;
    /* 0x18 */ s32 count;
    /* 0x1C */ void *vtbl;
} M745TIMERHOLDER;

typedef struct M745Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M745MSG;
typedef struct M745Row_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 active; /* the sequencer clears this on a pick */
    /* 0x14 */ s32 timer;
    /* 0x18 */ u32 button; /* pad button that hits this row */
    /* 0x1C */ s32 rowId;
    /* 0x20 */ u8 unk20[4];
} M745ROW; /* size 0x24 */
typedef struct M745ModelRec_s {
    /* 0x00 */ s16 model;
} M745MODELREC;
typedef struct M745Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M745NODE;
typedef struct M745Mark_s {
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
    /* 0x6C */ M745DELEGATE cb;
} M745MARK;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
typedef struct M745CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M745Ctrl_s *(*dtor)(struct M745Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M745Ctrl_s *ctrl, M745MSG *msg);
    /* 0x10 */ void (*update)(struct M745Ctrl_s *ctrl, struct M745Player_s *player);
} M745CTRLVTBL;
typedef struct M745Ctrl_s {
    /* 0x00 */ M745CTRLVTBL *vtbl;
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
    /* 0x44 */ M745DELEGATE cb;
} M745CTRL;
typedef struct M745Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 inp[4];
    /* 0x14 */ M745MODELREC chr; /* character model handle: first field is the Hu3D id */
    /* 0x16 */ u8 pad16[0x28 - 0x16];
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M745CTRL *ctrl; /* AI (0x50) or human (0x2C) controller with a virtual destructor */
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
    /* 0x6C */ M745MODELREC *mdl;
    /* 0x70 */ char *hookA;
    /* 0x74 */ char *hookB;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M745DELEGATE cb;
} M745PLAYER;
typedef struct M745CtrlHolder_s {
    M745CTRL *ctrl;
} M745CTRLHOLDER;
typedef struct M745SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M745SNDVIEW;
typedef struct M745Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M745RANGE;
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
typedef struct M745Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M745LOOK;
typedef struct M745Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M745VEC;
typedef struct M745CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M745CAMENT;
typedef struct M745Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M745VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M745VEC b; /* f32[] sphere radii */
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
} M745SOLVE;
/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M745Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M745SPHERE;
typedef struct M745Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M745VPORT;
typedef struct M745Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M745POSE;
typedef struct M745CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M745CAMMOTION;
typedef struct M745Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M745VEC motions;
} M745CHAR;
typedef struct M745Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M745PTMF;
typedef struct M745Bound_s {
    /* 0x0 */ M745PTMF mfn;
    /* 0xC */ void *obj;
} M745BOUND;
typedef struct M745Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M745BOUND bound;
} M745FUNCTOR;
typedef struct M745MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M745MOTENT;
typedef struct M745KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M745KILLFN;
typedef struct M745LookEx_s {
    /* 0x00 */ M745LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M745LOOKEX;
typedef struct M745FnNode_s {
    /* 0x0 */ struct M745FnNode_s *left;
    /* 0x4 */ struct M745FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M745FUNCTOR *key;
} FNNODE;
typedef struct M745FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;
typedef struct M745EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;
typedef struct M745EvNode_s {
    /* 0x0 */ struct M745EvNode_s *left;
    /* 0x4 */ struct M745EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;
typedef struct M745EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;
typedef struct M745EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M745EVMSG;
typedef struct M745QEnt_s {
    /* 0x0 */ M745EVMSG msg;
    /* 0xC */ f32 time;
} M745QENT;
typedef struct M745EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M745VEC queue; /* heap of M745QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M745EVHUB;
typedef struct M745RegIns_s {
    struct M745RegNode_s *it;
    u8 ok;
} REGINS;
typedef struct M745FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;
typedef struct M745EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;
typedef struct M745LNode_s {
    /* 0x0 */ struct M745LNode_s *next;
    /* 0x4 */ struct M745LNode_s *prev;
} LNODE;
typedef struct M745Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M745OBJ;
#pragma cplusplus on
class M745VDel {
public:
    LNODE node;
    virtual M745VDel *vdtor(s16 del);
    virtual void call3();
};
#pragma cplusplus reset
typedef struct M745RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;
typedef struct M745RegNode_s {
    /* 0x0 */ struct M745RegNode_s *left;
    /* 0x4 */ struct M745RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;
typedef struct M745RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;
typedef struct M745Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M745REG;
typedef struct M745Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M745HOOK;
typedef struct M745Lsn_s {
    struct M745Lsn_s *next;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);
typedef struct M745MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M745MT;
typedef struct M745CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M745CHAR ch;
} M745CHROBJ;
typedef struct M745S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M745S16VEC;
#define CHROBJ ((M745CHROBJ *)p)
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;
/* Derived game object (size 0x370): shell base, thread sub-object at +0x30, state holder at +0x368. */
typedef struct M745GameObj_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* thread wrapper: vtable at +0x30, OSThread at +0x38 */
    /* 0x368 */ void *state; /* 0x38 byte holder: MgTimer id at +0x30, vector at +0x34 */
    /* 0x36C */ u8 pad36C[4];
} M745GAMEOBJ;

/* intrusive list header: count, then a sentinel node whose links point at itself */
typedef struct M745ListNode_s {
    /* 0x0 */ struct M745ListNode_s *prev;
    /* 0x4 */ struct M745ListNode_s *next;
} M745LISTNODE;
typedef struct M745List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M745LISTNODE head;
} M745LIST;
typedef struct M745FKey_s {
    /* 0x0 */ f32 unk0;
    /* 0x4 */ f32 unk4;
    /* 0x8 */ f32 key;
} M745FKEY;
/* stack node pushed on the list at lbl_1_bss_110 */
typedef struct M745PNode_s {
    /* 0x0 */ struct M745PNode_s *next;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 a;
} M745PNODE;
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);
extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const void *fmt, ...);
typedef struct M745Ramp_s {
    /* 0x00 */ s32 total; /* frames */
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M745RAMP;
typedef struct M745VtblObj_s {
    /* 0x00 */ void *vtbl;
} M745VTBLOBJ;
typedef struct M745VtblObj8_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
} M745VTBLOBJ8;
typedef struct M745Blend_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M745LOOK look; /* camera position / up / target written to the Hu3D camera */
    /* 0x34 */ M745RAMP ramp; /* eased 0..1 time */
    /* 0x48 */ M745POSE from;
    /* 0x64 */ M745POSE to;
    /* 0x80 */ M745LOOKEX cam; /* camera state pushed to Hu3D camera 3 */
} M745BLEND;
typedef struct M745Pchr_s {
    /* 0x00 */ s32 slot; /* GwPlayerConf index */
    /* 0x04 */ M745CHAR ch;
    /* 0x18 */ M745OBJ obj; /* registered object (vtbl at +0x20) */
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M745DELEGATE cb2C; /* initial state: lbl_1_data_240 */
    /* 0x38 */ M745DELEGATE cb;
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
    /* 0x88 */ M745RAMP ramp;
    /* 0x9C */ f32 f9C;
    /* 0xA0 */ f32 fA0;
    /* 0xA4 */ void *ctrl; /* human input (0x8 B) or AI (0x20 B) controller */
} M745PCHR; /* size 0xA8 */
typedef struct M745Input_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M745PCHR *chr;
} M745INPUT;
typedef struct M745Tmr_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ void *chr; /* owning character object */
    /* 0x08 */ s32 idx; /* difficulty / level index into the time table */
    /* 0x0C */ M745DELEGATE cb;
    /* 0x18 */ s32 src;
    /* 0x1C */ s32 timer; /* frames */
} M745TMR;
typedef struct M745AiVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*done)(struct M745Ai_s *ai);
} M745AIVTBL;
typedef struct M745Ai_s {
    /* 0x00 */ M745AIVTBL *vtbl;
    /* 0x04 */ M745PCHR *chr;
    /* 0x08 */ s32 level; /* skill, index into lbl_1_data_10 (hit distances) */
    /* 0x0C */ M745DELEGATE cb;
    /* 0x18 */ s32 target; /* player index of the row to walk to, -1 = none */
    /* 0x1C */ s32 timer; /* frames until the next retarget */
} M745AI;
typedef struct M745CbObj_s {
    /* 0x00 */ u8 base[0xC];
    /* 0x0C */ M745DELEGATE cb;
} M745CBOBJ;
typedef u8 (*M745CMP)(f32 *, f32 *);
typedef void (*VoidFunc)(void);

/* Particle: position at +0, velocity at +0xC. Steps one frame with a random velocity jitter, returns 1 once it is
   farther than bss_30 from (0, bss_30 + bss_34, 0). */
typedef struct M745Part_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ f32 scale;
} M745PART;

/* Marker owner: base object at +0 (vtbl +8, second vtbl +0x14), hook at +0x10, list at +0x18. */
typedef struct M745ListOwner_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ M745LIST list;
} M745LISTOWNER;

/* Screen-capture effect (0x4C bytes): list-owner base, 640x480 texture buffer + GX texture object, a sprite, and the
   overlay object built by fn_1_79E8. */
typedef struct M745Capture_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ M745VEC buf; /* texture buffer */
    /* 0x24 */ GXTexObj tex;
    /* 0x44 */ ANIMDATA *anim;
    /* 0x48 */ f32 f48;
} M745CAPTURE;

/* Screen-capture buffer: a byte vector plus the GX texture object that points at it. */
typedef struct M745CapBuf_s {
    /* 0x00 */ M745VEC buf;
    /* 0x0C */ GXTexObj tex;
} M745CAPBUF; /* size 0x2C */

/* Falling particle (0x2C bytes). */
typedef struct M745Flake_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 f0C;
    /* 0x10 */ Vec pos2;
    /* 0x1C */ Vec d;
    /* 0x28 */ f32 phase;
} M745FLAKE;

/* Particle effect (0xAC bytes): 720 flakes plus two low-resolution capture textures. */
typedef struct M745Flakes_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ s32 s18;
    /* 0x1C */ M745RAMP ramp;
    /* 0x30 */ s32 frames;
    /* 0x34 */ s32 s34;
    /* 0x38 */ f32 f38;
    /* 0x3C */ f32 f3C;
    /* 0x40 */ f32 f40;
    /* 0x44 */ f32 f44;
    /* 0x48 */ M745VEC flakes; /* vector of M745FLAKE * */
    /* 0x54 */ M745CAPBUF capA;
    /* 0x80 */ M745CAPBUF capB;
} M745FLAKES; /* size 0xAC */

/* Particle node: intrusive list links, then the particle. */
typedef struct M745PartNode_s {
    /* 0x00 */ struct M745PartNode_s *prev;
    /* 0x04 */ struct M745PartNode_s *next;
    /* 0x08 */ M745PART part;
} M745PARTNODE;
typedef M745LIST M745PARTLIST;

/* Owner of a heap buffer at +4. */
typedef struct M745BufOwner_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ void *buf;
} M745BUFOWNER;

/* Holder of a model record pointer: kills the model, then frees the record and optionally itself. */
typedef struct M745ModelHolder_s {
    M745MODELREC *mdl;
} M745MODELHOLDER;

/* Backdrop object (singleton bss_40): three models whose handles are held by smart-pointer-like holders. */
typedef struct M745Backdrop_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ M745MODELHOLDER mdl[3];
    /* 0x1C */ u8 pad1C[0xC];
} M745BACKDROP; /* size 0x28 */

#define BD_NEWMODEL(slot, num, p, nw, old)                        p = OpNew(2);                                                 if (p != 0) {                                                     p = fn_1_29D68(p, num);                                   }                                                             nw = p;                                                       if (thisP->mdl[slot].mdl != nw) {                                  old = thisP->mdl[slot].mdl;                                    if (old != 0) {                                                   if (old != 0) {                                                   fn_1_2A1CC(old, -1);                                      }                                                             OpDelete(old);                                            }                                                             thisP->mdl[slot].mdl = nw;                                 }

extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

/* Calls f->fn(a, b) for every unordered pair of elements of the pointer vector (a before b). */
typedef struct M745Pair_s {
    void (*fn)(void *a, void *b);
} M745PAIRFN;

#define M745_SWAP(a, b)      \
    {                        \
        f32 *swapTmp = *(a); \
        *(a) = *(b);         \
        *(b) = swapTmp;      \
    }
#define SPR_PAR(n) SprParentOf(n)
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M745Bind_s {
    /* 0x0 */ u8 (*fn)(M745MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M745BIND;

/* The tree erase is a recursive template. Each instantiation uses its own (empty) allocator
 * helper functions: ID = identity, DESTROY = pair destructor, ROOT = &root, DEALLOC(alloc, p, n),
 * FREE4/FREE0 = empty node-free hooks. */
#define SPR_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     if ((c)->left != 0) {         NAME(m, (c)->left);     }     if ((c)->right != 0) {         NAME(m, (c)->right);     }     ID(m);     DESTROY(m, &(c)->pair);     DEALLOC(ROOT(m), (c), 1);

#define SPR_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     if ((b)->left != 0) {         SPRNODE *c = (b)->left;         SPR_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     if ((b)->right != 0) {         SPRNODE *c = (b)->right;         SPR_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     ID(m);     ROOT(m);     OpDelete(b);

#define SPR_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)     if ((a)->left != 0) {         SPRNODE *b = (a)->left;         SPR_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     if ((a)->right != 0) {         SPRNODE *b = (a)->right;         SPR_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     FREE4(m);     FREE0(&m->root);     OpDelete(a);

#define SPR_ERASE(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0)     void NAME(SPRCACHE *m, SPRNODE *n)     {         if (n->left != 0) {             SPRNODE *a = n->left;             SPR_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         if (n->right != 0) {             SPRNODE *a = n->right;             SPR_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         OpDelete(n);     }

/* Same erase template, but the pair destructor takes the (identity) result of ID(m) as its first argument. */
/* MATCH HACK */
#define SPRX_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     if ((c)->left != 0) {         NAME(m, (c)->left);     }     if ((c)->right != 0) {         NAME(m, (c)->right);     }     DESTROY(ID(m), &(c)->pair);     DEALLOC(ROOT(m), (c), 1);
#define SPRX_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     (b); (b);     if ((b)->left != 0) {         SPRNODE *c = (b)->left;         SPRX_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     if ((b)->right != 0) {         SPRNODE *c = (b)->right;         SPRX_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     ID(m);     ROOT(m);     OpDelete(b);
#define SPRX_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)     (a); (a); (a);     if ((a)->left != 0) {         SPRNODE *b = (a)->left;         SPRX_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     if ((a)->right != 0) {         SPRNODE *b = (a)->right;         SPRX_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     FREE4(m);     FREE0(&m->root);     OpDelete(a);
#define SPRX_ERASE(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0)     void NAME(SPRCACHE *m, SPRNODE *volatile n)     {         if (n->left != 0) {             SPRNODE *a = n->left;             SPRX_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         if (n->right != 0) {             SPRNODE *a = n->right;             SPRX_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         (void)n;         OpDelete(n);     }

/* Delayed event queue: vector<M745QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M745PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M745QENT *data;
    /* 0xC */ u8 cmp;
} M745PQ;

#define QENT_COPY(d, s)     (d)->msg.key = (s)->msg.key;     (d)->msg.b = (s)->msg.b;     (d)->msg.c = (s)->msg.c;     (d)->time = (s)->time;
/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s) (t).msg = (s)->msg; (t).time = (s)->time;

/* for_each functor: calls fn(element, arg). */
typedef struct M745Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M745CALLER;

/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_214DC((SPRNODE **)&tmp, (SPRCACHE *)&(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M745CALLER f; \
            M745CALLER g; \
            M745CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_209B4; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_215E8(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1760, (mp)->key); \
        } \
    }

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_24404(fn_1_21E68((SPRCACHE *)dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_22A68(dst, (s)->left); \
        fn_1_231E0(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_22A68(dst, (s)->right); \
        fn_1_231E0(&c->right->parent, (u32)c); \
    } \
    fn_1_243D0(fn_1_21E70(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_23184(c, fn_1_231B0(s)); \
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
            fn_1_25498(lbl_1_data_17C1); \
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
        M745FUNCTOR **kp = &p->key; \
        fn_1_21E70(dst); \
        kp = fn_1_25490(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_231B0(s); \
        fn_1_23158(&p->parent, red != 0); \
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

/* Quicksort comparator functor: compares against the pivot the pointer refers to. */
typedef struct M745Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M745CMPF;
#define M745_ISWAP(a, b) { s32 swapTmp = *(a); *(a) = *(b); *(b) = swapTmp; }
extern s32 lbl_1_bss_78; /* quicksort pivot jitter (-4..4) */
extern s32 lbl_1_bss_7C; /* jitter initialised */

extern void *lbl_1_bss_4;
extern M745REG *lbl_1_bss_8;
extern void *lbl_1_bss_C;
extern void *lbl_1_bss_14;
extern void *lbl_1_bss_18;
extern void *lbl_1_bss_20;
extern GAMESHELL *lbl_1_bss_34;
extern s32 lbl_1_bss_38;
extern s32 lbl_1_bss_3C;
extern s32 lbl_1_bss_40[2];
extern SPRCACHE *lbl_1_bss_80;
extern OPHEAP *lbl_1_bss_88;
extern s32 lbl_1_bss_90[2];
extern void *lbl_1_bss_98;
extern s32 lbl_1_bss_A0;
extern s32 lbl_1_bss_A4;
extern s32 lbl_1_bss_A8[2];
extern u8 lbl_1_bss_AC;
extern u8 lbl_1_bss_AD;
extern u8 lbl_1_bss_B0;
extern u8 lbl_1_bss_B1;
extern M745MT lbl_1_bss_B8;
extern u8 lbl_1_data_F0[0x14];
extern u8 lbl_1_data_100;
extern u8 lbl_1_data_124;
extern u8 lbl_1_data_154[0x21];
extern char lbl_1_data_171[26];
extern u8 lbl_1_data_2C0[0x14];
extern u8 lbl_1_data_3C0[0x14];
extern u8 lbl_1_data_570[0x14];
extern u8 lbl_1_data_6E0[0x14];
extern u8 lbl_1_data_9AC[0x14];
extern M745SNDVIEW lbl_1_data_9C0[16];
extern M745RANGE lbl_1_data_A80;
extern char lbl_1_data_A90[27];
extern u8 lbl_1_data_AAB[0x1D];
extern char lbl_1_data_AC8[12];
extern char lbl_1_data_AD4[8];
extern char lbl_1_data_ADC[0x29];
extern char lbl_1_data_AF0[21];
extern char lbl_1_data_B05[26];
extern u8 lbl_1_data_B3C[0x20];
extern u8 lbl_1_data_B60[0x20];
extern char *lbl_1_data_13EC[0xC4];
extern char lbl_1_data_16FC[40];
extern char lbl_1_data_1724[29];
extern u8 lbl_1_data_1741[0x1F];
extern char lbl_1_data_1760[56];
extern void *lbl_1_data_1798;
extern u8 lbl_1_data_17A8;
extern u8 lbl_1_data_17A9;
extern u8 lbl_1_data_17AA;
extern u8 lbl_1_data_17AB;
extern char lbl_1_data_17AC[21];
extern char lbl_1_data_17C1[];
extern char lbl_1_data_17DB[27];
extern u8 lbl_1_data_17F6[0x22];
extern char lbl_1_data_1828[27];
extern u8 lbl_1_data_1843[0x1D];
extern u8 lbl_1_data_1860[];
extern s32 lbl_1_data_1870[3];
extern u8 lbl_1_data_187C;
extern u8 lbl_1_data_187D;
extern u8 lbl_1_data_187E;
extern u8 lbl_1_data_187F[0x1E];
extern char lbl_1_data_189D[26];
extern char lbl_1_data_18B7[0x21];
extern u8 lbl_1_data_18D8[0x68];
extern char lbl_1_data_1940[29];
extern u8 lbl_1_data_195D[0x1F];
extern u8 lbl_1_data_1978;
extern u8 lbl_1_data_197A[0x2];
extern char lbl_1_data_197C[21];
extern char lbl_1_data_1991[26];
extern char lbl_1_data_19AB[29];
extern s32 lbl_1_rodata_570;
extern s32 lbl_1_rodata_D60;
extern f32 lbl_1_rodata_E6C;
extern f32 lbl_1_rodata_E70;
extern f32 lbl_1_rodata_E78;
extern f32 lbl_1_rodata_E7C;
extern f32 lbl_1_rodata_EC0;
extern f32 lbl_1_rodata_F00;
extern f64 lbl_1_rodata_F28;
extern u32 lbl_1_rodata_10D8[2];
extern u32 lbl_1_rodata_1150[4];

/* Event broadcaster (8 bytes): vtable data_1818, pointer to a std::map<s32, M745FUNCTOR *>. */
typedef struct M745Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M745BCAST;
typedef struct M745BcPair_s {
    s32 key;
    M745FUNCTOR *f;
} BCPAIR;
/* Broadcaster map node 0x14: left, right, parent|red, pair. */
typedef struct M745BcNode_s {
    /* 0x0 */ struct M745BcNode_s *left;
    /* 0x4 */ struct M745BcNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ BCPAIR pair;
} BCNODE;
typedef struct M745BcMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ BCNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ BCNODE *begin;
} BCMAP;
typedef struct M745FVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M745FUNCTOR *(*dtor)(M745FUNCTOR *f, s16 del);
    /* 0xC */ void (*call)(M745FUNCTOR *f, s32 *ev);
} M745FVTBL;
extern u8 lbl_1_data_1818[];

/* Model handle plus its motion list (motions at +4, unlike M745CHAR). */
typedef struct M745Model2_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ M745VEC motions; /* M745MOTENT[] */
} M745MODEL2;
/* Model with a motion list, character index and a timer. */
typedef struct M745MotModel_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ M745VEC motions; /* M745MOTENT[] */
    /* 0x10 */ s32 chr;
    /* 0x14 */ u8 flag14 : 1;
    u8 flag14b : 1;
    u8 f14c : 6;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ s32 timer;
} M745MOTMODEL;

/* Particle model wrapper: Hu3D particle model id and the per-frame update callback. */
typedef struct M745Particle_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ HU3D_PARTICLE_HOOK cb;
    /* 0x8 */ void *owner;
} M745PARTICLE;


/* Pad state handed to a player each frame by its controller. */
typedef struct M745PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len; /* stick length 0..1 */
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} M745PADIN;

struct M745Unit_s;
struct M745Ctl_s;
typedef struct M745CtlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M745Ctl_s *(*dtor)(struct M745Ctl_s *c, s16 del);
    /* 0x0C */ void (*poll)(struct M745Ctl_s *c, M745PADIN *in);
    /* 0x10 */ void (*reset)(struct M745Ctl_s *c);
} M745CTLVTBL;

/* Controller base (vtbl data_DC): fills a M745PADIN for its unit every frame. */
typedef struct M745Ctl_s {
    /* 0x00 */ M745CTLVTBL *vtbl;
    /* 0x04 */ M745PADIN in;
    /* 0x18 */ struct M745Unit_s *owner;
} M745CTL; /* size 0x1C */

/* Human controller (vtbl data_C8). */
typedef struct M745PadCtl_s {
    /* 0x00 */ M745CTL base;
    /* 0x1C */ s32 pad;
} M745PADCTL; /* size 0x20 */

/* COM controller (vtbl data_B4): a small state machine of member-function states. */
typedef struct M745Com_s {
    /* 0x00 */ M745CTL base;
    /* 0x1C */ s32 level; /* COM difficulty 0..3 */
    /* 0x20 */ s32 target; /* item it walks to, -1 = none */
    /* 0x24 */ Vec targetPos;
    /* 0x30 */ f32 time; /* seconds since the round (re)started */
    /* 0x34 */ f32 waitTime;
    /* 0x38 */ f32 waitLimit;
    /* 0x3C */ s32 tried[16]; /* items already handled this round */
    /* 0x7C */ s32 triedCount;
    /* 0x80 */ f32 f80;
    /* 0x84 */ s32 mode; /* what to do on arrival: 0 wait, 1 pick again, 2 press A; -1 = press A */
    /* 0x88 */ M745DELEGATE state;
    /* 0x94 */ s32 stateNo;
    /* 0x98 */ M745BCAST bcast;
} M745COM;

/* Candidate items of one side, filled by fn_1_87E8. */
typedef struct M745Cands_s {
    /* 0x000 */ s32 unk0;
    /* 0x004 */ s32 nFree;
    /* 0x008 */ s32 free[32]; /* items owned by nobody */
    /* 0x088 */ s32 nTaken;
    /* 0x08C */ s32 taken[32]; /* items owned by a player */
    /* 0x10C */ s32 nMatch;
    /* 0x110 */ s32 match[32]; /* owned items whose kind matches the wanted one */
} M745CANDS; /* size 0x190 */

/* Game unit (player character); only the fields the controllers use are named so far. */
typedef struct M745Unit_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ u8 chr[4]; /* built by fn_1_2DC04 */
    /* 0x14 */ M745MODELREC model; /* char model, passed to fn_1_2A214 and fn_1_1F20C */
    /* 0x16 */ u8 pad16[0x12];
    /* 0x28 */ s16 charNo;
    /* 0x2A */ u8 pad2A[2];
    /* 0x2C */ s32 player;
    /* 0x30 */ M745CTL *ctl; /* input controller, polled by fn_1_0 */
    /* 0x34 */ Vec pos;
    /* 0x40 */ f32 f40;
    /* 0x44 */ f32 f44;
    /* 0x48 */ f32 f48;
    /* 0x4C */ f32 rotY; /* model Y rotation, set through fn_1_2A454 */
    /* 0x50 */ u8 f50;
    /* 0x51 */ u8 pad51[3];
    /* 0x54 */ s32 stuck; /* frames spent without reaching the target */
    /* 0x58 */ u8 active;
    /* 0x59 */ u8 pressed; /* claim button pressed */
    /* 0x5A */ u8 pad5A[2];
    /* 0x5C */ s32 holding; /* carried item, -1 = none */
    /* 0x60 */ u8 mode60; /* 1 = claim the item in reach (fn_1_A754) */
    /* 0x61 */ u8 pad61[3];
    /* 0x64 */ struct M745Actor_s *cell; /* panel being claimed */
    /* 0x68 */ s32 slot;
    /* 0x6C */ s32 side;
    /* 0x70 */ M745BCAST bcast;
    /* 0x78 */ M745DELEGATE delegate; /* per-frame callback, run through fn_1_1C484 / fn_1_1C558 */
    /* 0x84 */ s32 state;
    /* 0x88 */ u32 mot; /* current char motion (M745MOTACTOR.mot, written by fn_1_DD18) */
} M745UNIT;

/* Field item (engine object). */
typedef struct M745Item_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ s16 model;
    /* 0x12 */ u8 pad12[0x2];
    /* 0x14 */ Vec goal; /* landing point for the throw in fn_1_165E8 */
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec center; /* pos plus the rotated offset */
    /* 0x38 */ Vec offset;
    /* 0x44 */ f32 ease; /* eased toward lbl_1_rodata_CD0 by fn_1_167B8 */
    /* 0x48 */ f32 f48; /* first float argument of fn_1_167B8 */
    /* 0x4C */ u8 pad4C[0x4];
    /* 0x50 */ Vec vel; /* launch velocity set by fn_1_165E8 */
    /* 0x5C */ Vec spot; /* offset read by fn_1_B1A4 */
    /* 0x68 */ f32 radius;
    /* 0x6C */ f32 f6C; /* lbl_1_rodata_BD4 set by fn_1_146C8 */
    /* 0x70 */ s32 owner;
    /* 0x74 */ s32 side; /* side argument of fn_1_8710 in fn_1_161DC */
    /* 0x78 */ s32 kind;
    /* 0x7C */ u8 held;
    /* 0x7D */ u8 pad7D[0x3];
    /* 0x80 */ f32 f80; /* rises by C28 each tick; fn_1_1578C runs the landing once it reaches f84 */
    /* 0x84 */ f32 f84;
    /* 0x88 */ f32 f88; /* eased toward lbl_1_rodata_BF4 by fn_1_1578C */
    /* 0x8C */ u8 skip8C; /* nonzero skips the item in the claim scan (fn_1_A754) */
    /* 0x8D */ u8 f8D; /* set to 1 when fn_1_161DC starts a claim */
    /* 0x8E */ u8 pad8E[0x2];
    /* 0x90 */ s32 f90; /* 0 at spawn (fn_1_146C8) */
    /* 0x94 */ s32 f94; /* gate of fn_1_16A2C (nonzero passes) */
    /* 0x98 */ s32 slot98; /* slot argument of fn_1_161DC (claim path) */
    /* 0x9C */ s32 r9C; /* fn_1_8218 result for the claim slot / 2 */
    /* 0xA0 */ u8 alive;
    /* 0xA1 */ u8 padA1[0x3];
    /* 0xA4 */ s32 fA4; /* value set by fn_1_16A2C (argument, xor side) */
    /* 0xA8 */ f32 fA8; /* lbl_1_rodata_AF4 after fn_1_16A2C */
    /* 0xAC */ Vec target; /* goal that fn_1_167B8 steps toward */
    /* 0xB8 */ u8 stepping; /* set to 1 by fn_1_167B8 */
    /* 0xB9 */ u8 ready;
    /* 0xBA */ u8 flagBA; /* set once fn_1_1578C plays its landing cue (fn_1_18528 0x65A) */
    /* 0xBB */ u8 padBB[0x11];
    /* 0xCC */ struct M745Puff_s *puff; /* puff effect made by fn_1_146C8 */
    /* 0xD0 */ void *fx; /* effect holder (M745FX), set up by fn_1_2C24 on landing */
    /* 0xD4 */ M745BCAST bc; /* broadcaster, bound by fn_1_146C8 */
    /* 0xDC */ M745BCAST bc2; /* second broadcaster */
    /* 0xE4 */ M745DELEGATE busy; /* idle test delegate polled by fn_1_16170 */
} M745ITEM;

/* std::vector<T *>. */
typedef struct M745PtrVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M745PTRVEC;

/* Field: two sides with 32 item slots each, and per-player bookkeeping. */
typedef struct M745Field_s {
    /* 0x000 */ u8 pad0[0x10];
    /* 0x010 */ s32 wantKind;
    /* 0x014 */ s32 ownerBase;
    /* 0x018 */ M745PTRVEC vec18;
    /* 0x024 */ s32 f24[4];
    /* 0x034 */ u8 flag34[4];
    /* 0x038 */ s32 playerSide[4];
    /* 0x048 */ s32 f48[4];
    /* 0x058 */ s32 f58[4];
    /* 0x068 */ s32 playerTarget[4];
    /* 0x078 */ M745ITEM *items[2][32];
    /* 0x178 */ u8 itemOn[2][32];
    /* 0x1B8 */ s32 count[2];
    /* 0x1C0 */ Vec vec[4];
} M745FIELD;

extern s8 lbl_1_bss_0; /* guard of the COM state table */
extern M745DELEGATE lbl_1_data_0;
extern M745DELEGATE lbl_1_data_C;
extern M745DELEGATE lbl_1_data_18;
extern M745DELEGATE lbl_1_data_24; /* COM states 0..5 */
extern M745DELEGATE lbl_1_data_30;
extern M745DELEGATE lbl_1_data_3C;
extern M745DELEGATE lbl_1_data_48;
extern M745DELEGATE lbl_1_data_54;
extern M745DELEGATE lbl_1_data_60;
extern M745DELEGATE lbl_1_data_6C[6];
extern M745CTLVTBL lbl_1_data_B4;
extern M745CTLVTBL lbl_1_data_C8;
extern M745CTLVTBL lbl_1_data_DC;
extern Vec lbl_1_rodata_40[2]; /* goal position of each side */
extern f32 lbl_1_rodata_DC[4]; /* per COM level: seconds it keeps going for owned items */
extern s32 lbl_1_data_2D4[16];
extern f32 lbl_1_data_2D0; /* lowest item height */
extern char lbl_1_data_324[];
extern void fn_800F6464(void);
u8 fn_1_14F84(M745ITEM *it);
void fn_1_15208(M745ITEM *it, Vec *pos);

/* ---- functions ---- */

/* Places the item at pos; its center is pos plus the offset rotated by the model's current rotation. */
#pragma dont_inline on
#pragma push
#pragma dont_inline reset
#pragma cplusplus on
/* Model id of a model record: the raw getter and the s16 form the callers pass on. */
inline s16 M745RecModelId(M745MODELREC *rec) { return (s16)rec->model; }
inline s16 M745RecModelNo(M745MODELREC *rec) { return (s16)M745RecModelId(rec); }
/* The item as the original class saw it: the model record is its second base, at +0x10, so passing the item as a
   model record is a null-guarded upcast. */
struct M745ItemHead {
    u8 head[0x10];
};
struct M745RecBase {
    s16 model;
};
struct M745ItemBases : M745ItemHead, M745RecBase { };

extern "C" void fn_1_15208(M745ITEM *it, Vec *pos)
{
    Vec off;
    Vec rot;
    Mtx m;

    it->pos.x = pos->x;
    it->pos.y = pos->y;
    it->pos.z = pos->z;
    it->center.x = pos->x;
    it->center.y = pos->y;
    it->center.z = pos->z;
    off = it->offset;
    Hu3DModelRotGet(M745RecModelId((M745MODELREC *)(M745RecBase *)(M745ItemBases *)it), &rot);
    mtxRot(m, rot.x, rot.y, rot.z);
    PSMTXMultVec(m, &off, &off);
    PSVECAdd(&it->pos, &off, &it->center);
}
#pragma cplusplus reset
#pragma pop
#pragma dont_inline reset

/* Tints the model: ambient r/g/b set to the three factors, and every material colour scaled by them. */
#pragma dont_inline on
#pragma push
#pragma dont_inline reset
void fn_1_14F8C(M745ITEM *it, f32 r, f32 g, f32 b)
{
    M745PARTICLE *pp;
    M745PARTICLE *pq;
    s32 n;
    s16 id1;
    s16 id;
    HU3D_MODEL *m;
    HSF_MATERIAL *mat;
    s32 i;

    pp = (M745PARTICLE *)it;
    if (pp != 0) {
        pp = (M745PARTICLE *)((u8 *)pp + 0x10);
    }
    pq = pp;
    id1 = (s16)pq->model;
    id = id1;
    m = &Hu3DData[id];
    mat = m->hsf->material;
    n = m->hsf->materialNum;
    for (i = 0; i < n; i++, mat++) {
        mat->color[0] *= r;
        mat->color[1] *= g;
        mat->color[2] *= b;
    }
    m->ambR = r;
    m->ambG = g;
    m->ambB = b;
}
#pragma pop
#pragma dont_inline reset
void fn_1_0(M745CTL *thisP);
M745PADCTL *fn_1_80(M745PADCTL *thisP, M745UNIT *owner);
void fn_1_CC(M745PADCTL *thisP, M745PADIN *out);
M745COM *fn_1_330(M745COM *thisP, M745UNIT *owner, s32 level);
M745COM *fn_1_5E4(M745COM *thisP, s16 del);
void fn_1_65C(M745COM *thisP, s32 no);
void fn_1_7A4(M745COM *thisP, M745PADIN *in);
void fn_1_810(void);
void fn_1_814(M745COM *thisP);
void fn_1_9F8(M745COM *thisP);
void fn_1_B3C(M745COM *thisP, M745PADIN *in);
void fn_1_F6C(M745COM *thisP);
void fn_1_10B0(M745COM *thisP);
void fn_1_1234(M745COM *thisP);
void fn_1_1524(M745COM *thisP, M745PADIN *in);
void fn_1_1814(void *p);
void fn_1_183C(M745COM *thisP);
M745PADCTL *fn_1_2524(M745PADCTL *thisP, s16 del);
M745CTL *fn_1_2590(M745CTL *thisP, s16 del);
void fn_1_25E8(M745CTL *thisP);
void fn_1_25EC(M745BCAST *bc, M745BOUND *src, s32 key);
void *fn_1_269C(void **thisP, s16 del);
M745VTBLOBJ *fn_1_26F4(M745VTBLOBJ *thisP, s16 del);
s32 fn_1_4610(s32 id);
void *fn_1_4FE4(M745VEC *v, s16 del);
void *fn_1_5044(M745VEC *v, s16 del);
void fn_1_509C(struct M745Res_s *res);
void fn_1_50A0(struct M745Res_s *res);
void fn_1_5194(struct M745Res_s *thisP, M745EVMSG *msg);
void fn_1_5198(struct M745Res_s *thisP, M745EVMSG *msg);
M745INTVEC *fn_1_52C4(M745INTVEC *thisP, s16 del);
M745INTVEC *fn_1_5358(M745INTVEC *thisP, s16 del);
M745INTVEC *fn_1_53E4(M745INTVEC *thisP, s16 del);
M745INTVEC *fn_1_5478(M745INTVEC *thisP, s16 del);
M745INTVEC *fn_1_5504(M745INTVEC *thisP, s16 del);
void VecInsert(M745INTVEC *vec, s32 *pos, u32 n, s32 *val);
void fn_1_5940(M745VEC *v, Vec *pos, u32 n, Vec *val);
M745VEC *fn_1_5EF0(M745VEC *v, s16 del);
void fn_1_5F7C(M745VEC *v);
GAMESHELL *fn_1_5FD8(GAMESHELL *thisP, s16 del);
M745GAMEOBJ *Game_ctor(M745GAMEOBJ *thisP);
M745GAMEOBJ *fn_1_61BC(M745GAMEOBJ *thisP, s16 del);
void Game_Run(M745GAMEOBJ *game);
M745INTVEC *fn_1_6774(M745INTVEC *thisP, s16 del);
M745INTVEC *fn_1_6808(M745INTVEC *thisP, s16 del);
void fn_1_68D0(void);
f64 fn_1_69B0(f64 sec);
s32 SecToFrames(s32 sec);
asm void Game_RunThunk(void);
asm void fn_1_6A08(void);
M745VTBLOBJ *fn_1_7B40(M745VTBLOBJ *thisP, s16 del);
s32 fn_1_7BF8(s32 id);
M745INTVEC *fn_1_7F50(M745INTVEC *thisP, s16 del);
M745INTVEC *fn_1_7FE4(M745INTVEC *thisP, s16 del);
void fn_1_814C(void);
void fn_1_8150(M745FIELD *f, s32 v);
s32 fn_1_8158(M745FIELD *f);
void fn_1_8160(M745FIELD *f, s32 v);
s32 fn_1_8168(M745FIELD *f);
void *fn_1_8170(M745FIELD *f, s32 i);
void fn_1_81C8(M745FIELD *f, s32 side);
void fn_1_81E0(M745FIELD *f);
s32 fn_1_8218(M745FIELD *f, s32 side);
void fn_1_8228(M745FIELD *f, s32 i, s32 v);
s32 fn_1_8238(M745FIELD *f, s32 i);
void fn_1_8248(M745FIELD *f, s32 i, s32 v);
u8 fn_1_8258(M745FIELD *f, s32 i);
void fn_1_8264(M745FIELD *f, s32 player, s32 side);
s32 fn_1_8274(M745FIELD *f, s32 player);
void fn_1_8284(M745FIELD *f, s32 i, s32 v);
s32 fn_1_8294(M745FIELD *f, s32 i);
void fn_1_82A4(M745FIELD *f, s32 i, s32 v);
s32 fn_1_82B4(M745FIELD *f, s32 i);
void fn_1_82C4(M745FIELD *f, s32 player, s32 item);
s32 fn_1_82D4(M745FIELD *f, s32 player);
void fn_1_82E4(M745FIELD *f);
void fn_1_831C(M745FIELD *f, s32 side, s32 i, M745ITEM *it);
M745ITEM *fn_1_8334(M745FIELD *f, s32 side, s32 i);
void fn_1_834C(M745FIELD *f, s32 side, s32 idx);
void fn_1_8710(M745FIELD *f, s32 side, s32 i, u8 on);
u8 fn_1_8724(M745FIELD *f, s32 side, s32 i);
void fn_1_8738(M745FIELD *f, s32 side, s32 i, Vec *pos);
Vec *fn_1_8790(Vec *out, M745FIELD *f, s32 side, s32 i);
void fn_1_87E8(M745FIELD *f, s32 side, s32 want, s32 base, M745CANDS *c, s32 *skip, s32 nSkip);
u8 fn_1_89BC(M745FIELD *f, s32 item, s32 p);
void fn_1_8A00(M745FIELD *f, s32 i, Vec *v);
void fn_1_8A3C(Vec *out, M745FIELD *f, s32 i);
void **fn_1_8A64(M745PTRVEC *v, u32 i);
GAMESHELL *fn_1_8ADC(GAMESHELL *thisP, s16 del);
void ObjectSetup(void);
void fn_1_8B98(void);
void fn_1_906C(void);
M745VTBLOBJ *fn_1_92FC(M745VTBLOBJ *thisP, s16 del);
M745MODELREC *fn_1_94BC(M745MODELREC *r, s16 del);
void fn_1_AA5C(void);
void fn_1_DD14(void);
M745CTRLHOLDER *fn_1_EE7C(M745CTRLHOLDER *thisP, s16 del);
M745VTBLOBJ *fn_1_EFA8(M745VTBLOBJ *thisP, s16 del);
void fn_1_F7D0(void);
void fn_1_11CC4(void);
GAMESHELL *fn_1_128EC(GAMESHELL *thisP, s16 del);
M745VTBLOBJ *fn_1_129F8(M745VTBLOBJ *thisP, s16 del);
void fn_1_12CB4(void *data);
M745TIMERHOLDER *fn_1_12DC0(M745TIMERHOLDER *thisP, s16 del);
void fn_1_12E40(M745CAMMOTION *thisP);
u8 fn_1_12F44(M745TIMERHOLDER *t);
void fn_1_13274(void);
void fn_1_13F18(void);
void fn_1_144BC(void *p);
void fn_1_144E8(M745CHROBJ *o, s32 slot);
GAMESHELL *fn_1_144F0(GAMESHELL *thisP, s16 del);
f32 SecToFramesF32(f32 sec);
asm void fn_1_14560(void);
asm void fn_1_14568(void);
void fn_1_15698(void);
void fn_1_15A28(void);
M745VTBLOBJ *fn_1_170FC(M745VTBLOBJ *thisP, s16 del);
void fn_1_1721C(s32 *arr, s32 n);
void fn_1_172D0(s32 *out);
void fn_1_173AC(s32 *out);
void fn_1_17488(s32 *out);
void fn_1_17564(u32 *out);
void fn_1_17620(s32 *first, s32 *last);
void fn_1_17884(s32 *a, s32 *b, s32 *c);
s32 *fn_1_17974(s32 *first, s32 *last, M745CMPF *cmp);
s32 *fn_1_17CA0(s32 *first, s32 *last, M745CMPF *cmp);
void fn_1_18088(s32 *first, s32 *last);
HU3D_CAMERA *fn_1_18128(u16 mask);
M745SNDVIEW *fn_1_1818C(u16 mask);
f32 fn_1_181F0(Vec *pos, Vec *out, HU3D_CAMERA *cam, M745SNDVIEW *view);
s32 fn_1_18344(f32 dist);
s16 fn_1_18438(f32 *x, s32 *range);
s32 fn_1_18528(s32 id);
void fn_1_18550(s32 id);
void fn_1_18578(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_185A4(void);
void fn_1_185A8(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_18608(s32 layout);
s32 fn_1_18A30(u16 mask, Vec *pos);
s16 fn_1_18BB4(u16 mask, Vec *pos);
void fn_1_18E4C(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_1922C(u16 mask, s32 id, Vec *pos);
void fn_1_194EC(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_197B4(u16 mask, s32 id, Vec *pos);
void fn_1_19BAC(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_19FAC(u16 mask, s32 id, Vec *pos);
void fn_1_1A27C(u16 mask, s32 id, Vec *pos);
s32 fn_1_1A53C(u16 mask, s32 id, Vec *pos);
void fn_1_1A6DC(u16 mask, s32 charNo, Vec *pos);
void fn_1_1A874(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_1ACC0(s32 id, s16 pitch);
void fn_1_1ACF8(void);
SPRCACHE *fn_1_1AD78(SPRCACHE *m, s16 del);
void fn_1_1ADFC(void);
ANIMDATA *fn_1_1AE98(s32 id);
void fn_1_1AF58(void);
void fn_1_1AFD8(void);
void fn_1_1B074(s32 *ids, s32 volatile count);
ANIMDATA *fn_1_1B164(s32 id);
void fn_1_1B240(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_1B388(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_1B404(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_1B52C(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1B638(SPRCACHE *m, SPRNODE *n);
void *fn_1_1BA98(SPRCACHE *m);
SPRCACHE *fn_1_1BAA0(SPRCACHE *m);
void fn_1_1BAA4(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1BAE4(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_1BC4C(SPRNODE *x, SPRNODE *root);
void fn_1_1C08C(SPRNODE *x, SPRNODE **root);
void fn_1_1C154(SPRNODE *x, SPRNODE **root);
GAMESHELL *fn_1_1C21C(GAMESHELL *thisP, s16 del);
void fn_1_1C278(void *a);
void fn_1_1C27C(SPRCACHE *m);
void fn_1_1C280(void *alloc, void *p, s32 n);
void fn_1_1C2A8(SPRCACHE *m, SPRPAIR *p);
void *fn_1_1C2AC(s32 size);
void fn_1_1C330(void);
void fn_1_1C3FC(s32 a, s32 b, M745PNODE *node);
void fn_1_1C424(void);
asm s32 fn_1_1C484(M745DELEGATE *m);
asm s32 fn_1_1C4B4(M745DELEGATE *a, M745DELEGATE *b);
asm void fn_1_1C4F0(void);
asm void fn_1_1C524(void);
asm void fn_1_1C558(void);
asm void fn_1_1C580(void);
M745DELEGATE *fn_1_1C5A8(s32 adj, M745DELEGATE *src, M745DELEGATE *dst);
void *OpNew(u32 size);
void *fn_1_1C64C(u32 size);
void OpDelete(void *ptr);
void fn_1_1C730(void *ptr);
void *fn_1_1C794(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_1C828(void *mem, s32 size);
void fn_1_1C878(OPHEAP *h, void *p);
void fn_1_1C95C(OPHEAP *h, HEAPBLK *blk);
void fn_1_1C9A0(OPHEAP *h, void *base0, s32 size);
void *fn_1_1CA18(OPHEAP *h, u32 n);
HEAPBLK *fn_1_1CA80(OPHEAP *h, s32 size);
void fn_1_1CAD8(M745LOOK *look, f32 pitch, f32 yaw);
void fn_1_1CB9C(M745LOOK *look, f32 pitch);
void fn_1_1CDF4(M745LOOK *look, f32 roll);
void fn_1_1CE60(M745LOOK *look);
void fn_1_1CEBC(M745LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_1CF64(M745LOOK *look, Mtx m);
void fn_1_1CFB8(M745LOOK *look, Vec *v);
void fn_1_1D020(M745LOOK *look, Vec *d);
void fn_1_1D074(void *p);
void fn_1_1D108(M745LOOK *look, Vec *pos);
void fn_1_1D174(M745LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_1D22C(M745CAMENT *e, u16 bit);
void fn_1_1D26C(M745CAMENT *e, u16 bit);
void fn_1_1D2AC(M745LOOK *look);
f32 fn_1_1D2E4(M745LOOK *look, void *b, M745VEC *list);
M745SOLVE *fn_1_1D3B0(M745SOLVE *s, s16 del);
M745INTVEC *fn_1_1D47C(M745INTVEC *thisP, s16 del);
M745INTVEC *fn_1_1D510(M745INTVEC *thisP, s16 del);
f32 fn_1_1D59C(M745LOOK *look, void *b, void *target);
M745INTVEC *fn_1_1D6D8(M745INTVEC *thisP, s16 del);
M745INTVEC *fn_1_1D76C(M745INTVEC *thisP, s16 del);
void fn_1_1D7F8(M745SOLVE *s, M745LOOK *look, void *b, M745VEC *arr);
s32 fn_1_1D888(M745SOLVE *s, M745LOOK *look, M745VEC *arr);
void fn_1_1DA50(M745SOLVE *s, void *b);
void fn_1_1DBF0(M745SOLVE *s);
void fn_1_1DEC8(M745SOLVE *s);
void fn_1_1DF9C(M745SOLVE *s, void *b);
void fn_1_1E2AC(M745SOLVE *s, M745LOOK *look);
void fn_1_1E374(M745VPORT *v);
void fn_1_1E408(M745VPORT *v, u16 bit);
void fn_1_1E480(M745VPORT *v, u16 bit);
void fn_1_1E4D8(M745VEC *v, u32 n, s32 *valp);
void fn_1_1E5D0(M745VEC *v, u32 n);
void fn_1_1E704(M745VEC *v, u32 n);
M745CAMMOTION *fn_1_1E928(M745CAMMOTION *thisP, s32 dataNum, u16 bit);
M745CAMMOTION *fn_1_1E9C0(M745CAMMOTION *thisP, s16 del);
void fn_1_1EA50(M745CAMMOTION *thisP, u16 bit);
void fn_1_1EADC(M745CAMMOTION *thisP, u16 bit);
void fn_1_1EB38(M745CAMMOTION *thisP);
s32 fn_1_1EB8C(M745CAMMOTION *thisP);
f32 fn_1_1EBC0(M745CAMMOTION *thisP);
void fn_1_1EC38(M745CAMMOTION *thisP);
asm void fn_1_1EC98(void);
asm void fn_1_1ECA0(void);
M745MODELREC *fn_1_1ECA8(M745MODELREC *thisP, s16 del);
M745CHAR *fn_1_1ED00(M745CHAR *c, s32 id, s32 arg);
void *fn_1_1ED8C(M745VEC *v, s16 del);
void *fn_1_1EDEC(M745VEC *v, s16 del);
M745CHAR *fn_1_1EE44(M745CHAR *c);
M745CHAR *fn_1_1EE9C(M745CHAR *c, s16 del);
void fn_1_1EFB0(M745CHAR *c, s16 del, s32 id);
void fn_1_1EFF4(M745CHAR *c, u32 key);
typedef struct MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} MOTENT;

typedef struct MotVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ MOTENT *data;
} MOTVEC;

typedef struct Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ MOTVEC motions;
} CHAR;

void fn_1_1F084(CHAR *c, u32 *keys, s32 n);
void fn_1_1F13C(M745CHAR *c, u32 key, u32 attr);
void fn_1_1F20C(void *model, s32 anim, f32 a, f32 b, s32 flags);
void fn_1_1F2FC(M745CHAR *c, u32 key, u16 attr);
void fn_1_1F338(M745CHAR *c, f32 time);
f32 fn_1_1F374(M745CHAR *c);
f32 fn_1_1F3E0(M745CHAR *c);
u8 fn_1_1F414(M745CHAR *c);
s32 fn_1_1F458(M745CHAR *c);
void fn_1_1F494(M745CHAR *c, u32 key);
void fn_1_1F4E8(M745CHAR *c);
void fn_1_1F530(M745CHAR *c);
u32 fn_1_1F578(M745MOTENT *e, u32 key);
s16 fn_1_1F58C(M745CHAR *c, u32 key);
void fn_1_1F720(M745MOTENT *it, M745MOTENT *last, M745KILLFN *f);
void fn_1_1F798(M745VEC *v, M745MOTENT *pos, u32 n, M745MOTENT *val);
M745VEC *fn_1_1FDD0(M745VEC *v, s16 del);
void fn_1_1FE5C(M745VEC *v);
void *fn_1_1FEB8(M745EVHUB *p);
void *fn_1_1FF70(void *p, s16 del);
void *fn_1_1FFD8(M745VEC *v, s16 del);
void *fn_1_20038(M745VEC *v, s16 del);
SPRCACHE *fn_1_20090(SPRCACHE *m, s16 del);
u8 *fn_1_20114(u8 *p, s16 del);
void fn_1_201E0(EVMAP *m, s32 key, M745FUNCTOR *f);
EVPAIR *fn_1_2038C(EVPAIR *p, s16 del);
EVPAIR *fn_1_20420(EVPAIR *p, s16 del);
void fn_1_204B4(EVMAP *m, M745FUNCTOR *f);
void *fn_1_20544(void *self);
void *fn_1_20618(void *self, s16 del);
void EngineUpdateA(void);
void fn_1_207EC(M745EVHUB *hub, M745EVMSG *msg);
s32 fn_1_209B4(M745FUNCTOR *f, void *arg);
void fn_1_209F4(M745EVMSG *msg, f32 delay);
void fn_1_20C70(void *p);
void *fn_1_20C8C(void *p, s16 del);
void fn_1_20D78(void *f, s32 key);
void fn_1_20DCC(s32 a, s32 b, s32 *c, f32 delay);
void SeqLog(s32 a, s32 b, f32 delay);
SPRCACHE *fn_1_21348(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_213C4(SPRCACHE *m, s16 del);
u8 fn_1_21440(FNSET *s, M745FUNCTOR **key);
SPRNODE *fn_1_214DC(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_215E8(void *itp);
void fn_1_216A0(EVMAP *m, EVNODE *n);
void *fn_1_21E68(SPRCACHE *m);
void *fn_1_21E70(void *a);
void *fn_1_21E74(SPRCACHE *m);
void *fn_1_21E7C(void *m);
EVINS *fn_1_21E80(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_21FD4(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_22014(SPRCACHE *m, SPRNODE *n);
FNINS *fn_1_22474(FNINS *out, FNSET *s, M745FUNCTOR **key);
FNSET *fn_1_225B0(FNSET *dst, FNSET *src);
void fn_1_226B4(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_226F4(FNNODE **out, FNSET *s, M745FUNCTOR **key);
EVNODE *fn_1_227DC(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_2291C(FNSET *s, FNNODE *parent, u8 left, u8 upd, M745FUNCTOR **key);
FNNODE *fn_1_22A68(FNSET *dst, FNNODE *src);
void fn_1_23158(u32 *p, u8 red);
void fn_1_23184(FNNODE *n, u8 red);
u8 fn_1_231B0(FNNODE *n);
void fn_1_231E0(u32 *p, u32 v);
void fn_1_231F4(FNSET *s, FNNODE **it);
void fn_1_23330(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_24110(EVPAIR *out, s32 key, FNSET *set);
SPRCACHE *fn_1_24168(SPRCACHE *m, s16 del);
GAMESHELL *fn_1_241EC(GAMESHELL *thisP, s16 del);
f32 fn_1_24248(f32 x);
void fn_1_24260(void *a);
void fn_1_24264(SPRCACHE *m);
void *fn_1_24268(void *p);
void fn_1_2426C(void *p);
void fn_1_24270(void *p);
void fn_1_24274(void *alloc, void *p, s32 n);
void fn_1_2429C(SPRCACHE *m, SPRPAIR *p);
void fn_1_242A0(void *alloc, void *p, s32 n);
void fn_1_242C8(void *alloc, void *elem);
void fn_1_242F4(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_24348(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_24394(FNSET *dst, FNSET *src);
void fn_1_243D0(void *alloc, s32 *dst, s32 *src);
void *fn_1_24404(void *alloc, u32 n, void *hint);
M745VEC *fn_1_24468(M745VEC *v, s16 del);
void fn_1_244F4(M745VEC *vp);
void fn_1_24550(M745VEC *qv, M745QENT *first, M745QENT *last, u8 *a);
void fn_1_246D0(M745VEC *v, M745QENT *pos, u32 n, M745QENT *val);
void fn_1_24DD4(M745VEC *qv);
void fn_1_24E58(M745VEC *qv, M745QENT *ent);
void *fn_1_24EEC(M745PQ *v, u8 *cmp, M745PQ *src);
void fn_1_24FD0(M745QENT *first, M745QENT *last, u8 *cmp);
void fn_1_250F8(M745QENT *first, M745QENT *last, u8 *cmp);
void fn_1_2521C(M745QENT *first, M745QENT *last, u8 *cmp);
void fn_1_253A4(M745QENT *first, s32 len, s32 hole, M745QENT *val, u8 *cmp);
void *fn_1_25490(s32 size, void *p);
void fn_1_25498(char *msg);
M745BCAST *fn_1_254D4(M745BCAST *b, s32 arg);
M745BCAST *fn_1_25568(M745BCAST *b, s16 del);
void fn_1_256A8(M745BCAST *b, M745FUNCTOR *f, s32 key);
void fn_1_25710(M745BCAST *b, s32 *ev);
void *fn_1_257B8(void **pp, s16 del);
SPRCACHE *fn_1_25858(SPRCACHE *m, s16 del);
void fn_1_258DC(void *alloc, void *p, s32 n);
void fn_1_25904(SPRCACHE *m, SPRPAIR *p);
SPRCACHE *fn_1_25908(SPRCACHE *m, s16 del);
void fn_1_25984(BCNODE **out, BCMAP *m, s32 *key);
void fn_1_25A1C(BCNODE **out, BCMAP *m, s32 *key);
void fn_1_25AB4(SPRCACHE *m, SPRNODE *n);
void *fn_1_25F14(SPRCACHE *m);
SPRCACHE *fn_1_25F1C(SPRCACHE *m);
void fn_1_25F20(BCNODE **out, BCMAP *m, BCPAIR *pair);
void fn_1_25FF4(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_26034(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_2619C(void *a);
void fn_1_261A0(SPRCACHE *m);
void *fn_1_261A4(struct M745Obj_s *thisP, s32 type);
void *fn_1_26228(M745VEC *v, s16 del);
void *fn_1_26280(void *obj, s16 del);
M745REG *fn_1_262EC(M745REG *thisP);
SPRCACHE *fn_1_26378(SPRCACHE *m, s16 del);
void *fn_1_263FC(M745REG *thisP, s16 del);
void fn_1_26628(M745REG *reg, M745OBJ *obj);
void fn_1_26710(void *obj);
void fn_1_26744(M745REG *reg, REGPAIR *pair);
void EngineUpdateB(void);
void fn_1_26A60(s32 key, void (*fn)(void));
void fn_1_26B68(s32 key, void (*fn)(void));
LNODE *fn_1_26C70(s32 key);
s32 fn_1_26CFC(s32 key);
void fn_1_26DF0(s32 key, M745INTVEC *out);
SPRCACHE *fn_1_26F20(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_26F9C(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_27020(SPRCACHE *m, s16 del);
SPRNODE **fn_1_2709C(SPRNODE **out, SPRCACHE *m, s32 *key);
SPRPAIR *fn_1_271A8(SPRCACHE *m, s32 *key);
u8 fn_1_272D0(REGMAP *m, s32 *key);
SPRNODE *fn_1_27414(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_27520(SPRCACHE *m, SPRNODE *n);
void *fn_1_27980(SPRCACHE *m);
SPRCACHE *fn_1_27988(SPRCACHE *m);
REGINS *fn_1_2798C(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_27AE0(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_27B20(SPRCACHE *m, SPRNODE *n);
void *fn_1_27F80(SPRCACHE *m);
SPRCACHE *fn_1_27F88(SPRCACHE *m);
REGINS *fn_1_27F8C(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_280E0(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_28120(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
SPRNODE *fn_1_28288(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_283F0(REGMAP *m, REGNODE **it);
GAMESHELL *fn_1_2852C(GAMESHELL *thisP, s16 del);
void fn_1_28588(LNODE *list, void (*fn)(void *obj));
void *fn_1_28678(M745VEC *v, s16 del);
void fn_1_286D0(void *a);
void fn_1_286D4(SPRCACHE *m);
void fn_1_286D8(void *a);
void fn_1_286DC(SPRCACHE *m);
void fn_1_286E0(void *alloc, void *p, s32 n);
void fn_1_28708(SPRCACHE *m, SPRPAIR *p);
void fn_1_2870C(void *alloc, void *p, s32 n);
void fn_1_28734(SPRCACHE *m, SPRPAIR *p);
void fn_1_28738(LNODE *n);
void *fn_1_28744(LNODE *n, s16 del);
void fn_1_287A8(LNODE *n);
void fn_1_287CC(LNODE *n, LNODE *pos);
void fn_1_287FC(LNODE *n, LNODE *pos);
void fn_1_2882C(LNODE *thisP, LNODE *other);
void fn_1_288B4(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_2896C(LSNCMP cmp, LSN *volatile head);
LSN *fn_1_29014(LSN *a);
LSN *fn_1_29068(LSNCMP cmp, LSN *a, LSN *b);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *shell, s32 objMax, s32 prio);
void GameShell_StartActor(GAMESHELL *shell);
void fn_1_2938C(void);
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
void fn_1_29AAC(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
GAMESHELL *fn_1_29B70(GAMESHELL *thisP, s16 del);
void fn_1_29BCC(void);
void fn_1_29C4C(void);
void fn_1_29C50(M745MODELREC *thisP);
M745MODELREC *fn_1_29CCC(M745MODELREC *thisP, void *data);
M745MODELREC *fn_1_29D68(M745MODELREC *thisP, s32 dataNum);
void fn_1_29DAC(M745MODELREC *thisP, s32 dataNum);
M745MODELREC *fn_1_29E4C(M745MODELREC *thisP, void *data);
s32 fn_1_29EE8(s32 n);
M745MODELREC *fn_1_29F54(M745MODELREC *thisP, s32 charNo, s32 kind);
M745MODELREC *fn_1_2A068(M745MODELREC *thisP, M745MODELREC *volatile src);
M745MODELREC *fn_1_2A118(M745MODELREC *thisP, M745MODELREC *src);
s16 fn_1_2A1CC(M745MODELREC *thisP, s16 id);
void fn_1_2A214(M745MODELREC *thisP, s32 attr);
void fn_1_2A24C(M745MODELREC *thisP, s32 attr);
u32 fn_1_2A284(M745MODELREC *thisP);
void fn_1_2A2B8(M745MODELREC *thisP, f32 *src);
void fn_1_2A334(M745MODELREC *thisP, Vec *v);
Vec *fn_1_2A37C(M745MODELREC *thisP, Vec *v);
void fn_1_2A3C4(M745MODELREC *thisP, Vec *v);
Vec *fn_1_2A40C(M745MODELREC *thisP, Vec *v);
void fn_1_2A454(M745MODELREC *thisP, f32 y);
f32 fn_1_2A4A4(M745MODELREC *thisP);
void fn_1_2A4E0(M745MODELREC *thisP, Vec *v);
void fn_1_2A528(M745MODELREC *thisP, f32 s);
void fn_1_2A570(M745MODELREC *thisP, f32 lvl);
void fn_1_2A5A8(M745MODELREC *thisP, s16 layer);
void fn_1_2A5E0(M745MODELREC *thisP, u16 bit);
u8 fn_1_2A618(M745MODELREC *thisP, u16 bit);
void fn_1_2A664(M745MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
s32 fn_1_2A6CC(M745MODELREC *thisP, u8 dynamicF);
void fn_1_2A710(M745MODELREC *thisP, Vec *v);
void fn_1_2A754(M745MODELREC *thisP, void *p);
Mtx *fn_1_2A774(M745MODELREC *thisP);
void fn_1_2A794(M745MODELREC *thisP, Mtx src);
void fn_1_2A7FC(M745MODELREC *thisP, char *objName, Mtx mtx);
M745NODE *fn_1_2A840(M745MODELREC *thisP, const char *name);
void fn_1_2A88C(M745MODELREC *thisP, M745VEC *out);
void fn_1_2A938(M745MODELREC *thisP, M745VEC *out, char *name);
M745INTVEC *fn_1_2A9D0(M745INTVEC *thisP, s16 del);
M745INTVEC *fn_1_2AA64(M745INTVEC *thisP, s16 del);
void fn_1_2AAF0(M745MODELREC *thisP, M745VEC *out, M745VEC *names);
void fn_1_2AC6C(M745MODELREC *thisP);
void fn_1_2AC9C(M745MODELREC *thisP, char *objName);
void fn_1_2AD00(M745MODELREC *thisP, char *objName);
void fn_1_2AD64(M745MODELREC *thisP);
void fn_1_2AD94(M745MODELREC *thisP);
void fn_1_2ADC4(M745MODELREC *thisP, char *name);
void fn_1_2ADFC(M745MODELREC *thisP);
void fn_1_2AE2C(M745MODELREC *thisP, char *objName);
void fn_1_2AE90(M745MODELREC *thisP, char *objName);
void fn_1_2AEF0(M745MODELREC *thisP, char *objName);
void fn_1_2AF50(M745MODELREC *thisP, char *objName);
void fn_1_2AFE4(M745MODELREC *thisP, char *objName);
Vec *fn_1_2B078(M745MODELREC *thisP, char *objName, Vec *out);
void fn_1_2B0C8(M745MODELREC *thisP, f32 lvl);
void fn_1_2B100(M745MODELREC *thisP, f32 lvl);
void fn_1_2B138(M745MODELREC *thisP, f32 lvl);
void fn_1_2B170(M745MODELREC *thisP, f32 start, f32 end);
f32 fn_1_2B1E8(M745MODELREC *thisP);
f32 fn_1_2B26C(M745MODELREC *thisP);
f32 fn_1_2B2A0(M745MODELREC *thisP);
f32 fn_1_2B2D4(M745MODELREC *thisP);
f32 fn_1_2B308(M745MODELREC *thisP);
f32 fn_1_2B33C(M745MODELREC *thisP);
void fn_1_2B370(M745MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_2B478(M745MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_2B518(M745MODELREC *thisP);
s32 fn_1_2B580(M745MODELREC *thisP);
u8 fn_1_2B6A8(M745MODELREC *thisP);
void fn_1_2B6EC(M745MODELREC *thisP);
void fn_1_2B71C(M745MODELREC *thisP);
void fn_1_2B74C(M745MODELREC *thisP, char *objName, u32 attr);
void fn_1_2B78C(M745MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_2B7CC(M745MODELREC *thisP);
void fn_1_2B7FC(M745MODELREC *thisP, char *objName, s16 dst);
void fn_1_2B850(void);
void fn_1_2B864(void);
void **fn_1_2B878(M745VEC *v, void **it);
M745MODEL2 *fn_1_2B908(M745MODEL2 *m, s32 key);
void *fn_1_2B974(M745VEC *v, s16 del);
void *fn_1_2B9D4(M745VEC *v, s16 del);
M745MODEL2 *fn_1_2BA2C(M745MODEL2 *m, s32 key);
M745MOTMODEL *fn_1_2BA98(M745MOTMODEL *m, s16 del);
void fn_1_2BB24(M745MOTMODEL *c, u32 key);
void fn_1_2BBC0(M745MODEL2 *c, const u32 *keys, s32 n);
void fn_1_2BC84(M745MOTMODEL *c, u32 key, s32 attr);
void fn_1_2BD78(M745MOTMODEL *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_2BE8C(M745MOTMODEL *c, u32 key);
void fn_1_2BF04(M745MOTMODEL *c, u32 key, u32 attr);
void fn_1_2BFD4(M745CHAR *c, u32 key, u16 attr);
s32 fn_1_2C010(M745MOTMODEL *c);
u32 fn_1_2C054(M745MOTENT *e, u32 key);
s16 fn_1_2C068(M745MOTMODEL *c, u32 volatile key);
void fn_1_2C1E4(M745VEC *v, M745MOTENT *pos, u32 n, M745MOTENT *val);
M745VEC *fn_1_2C81C(M745VEC *v, s16 del);
void fn_1_2C8A8(M745VEC *v);
void fn_1_2C904(M745MT *r, u32 seed);
void fn_1_2C978(M745MT *r, u32 *key, u32 len);
u32 fn_1_2CB3C(M745MT *r);
u32 fn_1_2CCC8(M745MT *r);
f32 fn_1_2CE60(M745MT *r);
f32 fn_1_2D024(M745MT *r);
f32 fn_1_2D1E8(M745MT *r);
f64 fn_1_2D3BC(M745MT *r);
f32 fn_1_2D734(M745MT *r);
M745PARTICLE *fn_1_2D904(M745PARTICLE *p, HU3D_PARTICLE_HOOK cb, ANIMDATA *anim, s32 maxCnt);
M745PARTICLE *fn_1_2D9A0(M745PARTICLE *thisP, s16 del);
void *fn_1_2DA18(M745PARTICLE *p);
HU3D_PARTICLE_DATA *fn_1_2DA50(M745PARTICLE *p);
HU3D_PARTICLE_DATA *fn_1_2DAA0(M745PARTICLE *p);
void fn_1_2DAFC(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_2DB60(M745PARTICLE *p, f32 v);
void fn_1_2DBA4(M745PARTICLE *p, f32 v);
void *fn_1_2DBE8(HU3D_PARTICLE *particle);
void *fn_1_2DC04(void *p, s32 slot, s32 arg);
void *fn_1_2DC6C(void *p, s16 del);
void fn_1_2DCC4(M745CHROBJ *o, s32 slot);
s32 fn_1_2DCCC(void *p);
s32 fn_1_2DD34(void *p);
s16 fn_1_2DD50(void *p);
s32 fn_1_2DD6C(void *p);
s32 fn_1_2DD98(void *p);
void fn_1_2DDB4(s32 *self, s32 type, s32 time);
s32 fn_1_2DE84(void);
M745INTVEC *fn_1_2E03C(M745INTVEC *thisP, s16 del);
M745INTVEC *fn_1_2E0D0(M745INTVEC *thisP, s16 del);
u16 fn_1_2E15C(void *p);
u16 fn_1_2E20C(void *p);
u16 fn_1_2E2BC(void *p);
f32 fn_1_2E36C(void *p);
f32 fn_1_2E434(void *p);
f32 fn_1_2E4FC(void *p);
f32 fn_1_2E5C4(void *p);
f32 fn_1_2E68C(void *p);
f32 fn_1_2E754(void *p);
u8 fn_1_2E81C(void *p);
u8 fn_1_2E8C8(void *p);
u8 fn_1_2E974(void *p);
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
} M745CHR;

s32 fn_1_2EA20(M745CHR *p);
s32 fn_1_2EACC(M745CHR *p);
f32 fn_1_2EB78(M745CHROBJ *o);
void fn_1_2EBC8(u8 v);
M745INTVEC *fn_1_2EBD8(M745INTVEC *thisP, s16 del);
void fn_1_2EC5C(M745S16VEC *v, u32 n, u16 *valp);
void fn_1_2ED58(M745S16VEC *v, u16 *pos, u32 n, u16 *val);
void RandSeed(u32 seed);
s32 fn_1_2F138(void);
s32 RandMod(s32 n);
f32 fn_1_2F1BC(void);
f32 fn_1_2F1E4(f32 scale);
f32 fn_1_2F21C(f32 a, f32 b);
void fn_1_2F26C(void);
void fn_1_193C(M745COM *thisP);
BOOL fn_1_21BC(M745COM *thisP, s32 id);
void fn_1_2208(M745COM *thisP);
void fn_1_229C(M745COM *thisP);
void fn_1_23E0(M745COM *thisP);
/* signatures not known yet: fn_1_2760 fn_1_27AC fn_1_2A0C fn_1_2A7C fn_1_2AE4 fn_1_2C24 fn_1_2DD4 fn_1_2DE0 fn_1_2E24 fn_1_2FE0 fn_1_3040 fn_1_3160 fn_1_338C fn_1_33F4 fn_1_3410 fn_1_35A4 fn_1_35B0 fn_1_3840 fn_1_3BD8 fn_1_3C48 fn_1_3CD8 fn_1_3D28 fn_1_3EF4 fn_1_3F34 fn_1_3F80 fn_1_410C fn_1_4308 fn_1_434C fn_1_4390 fn_1_45A0 fn_1_4638 fn_1_50A4 fn_1_511C fn_1_5198 fn_1_526C fn_1_6034 fn_1_6288 fn_1_6338 fn_1_6894 fn_1_68D4 fn_1_6924 fn_1_69CC fn_1_6A10 fn_1_6E54 fn_1_6F0C fn_1_6F94 fn_1_6FDC fn_1_6FE8 fn_1_70C4 fn_1_71A0 fn_1_727C fn_1_763C fn_1_771C fn_1_77C8 fn_1_7874 fn_1_7920 fn_1_79D4 fn_1_7A90 fn_1_7BAC fn_1_7C20 fn_1_8070 fn_1_8C18 fn_1_8E8C fn_1_8EFC fn_1_8F44 fn_1_9070 fn_1_90B8 fn_1_9174 fn_1_924C fn_1_9368 fn_1_93B4 fn_1_951C fn_1_95A4 fn_1_9630 fn_1_96BC fn_1_982C fn_1_9930 fn_1_9988 fn_1_9A50 fn_1_A2BC fn_1_A374 fn_1_A384 fn_1_A64C fn_1_A690 fn_1_A754 fn_1_A9D8 fn_1_AA50 fn_1_AA60 fn_1_AC94 fn_1_ACA0 fn_1_B1A4 fn_1_B748 fn_1_BCF8 fn_1_BFC4 fn_1_C2F8 fn_1_C5CC fn_1_C6C0 fn_1_CA78 fn_1_CC3C fn_1_CD0C fn_1_CF48 fn_1_D1AC fn_1_D308 fn_1_D444 fn_1_D9BC fn_1_DC40 fn_1_DD18 fn_1_DDB8 fn_1_DFEC fn_1_E220 fn_1_E4E4 fn_1_E7C4 fn_1_E9F8 fn_1_ED04 fn_1_ED88 fn_1_EEF8 fn_1_F014 fn_1_F060 fn_1_F11C fn_1_F4C4 fn_1_F550 fn_1_F788 fn_1_F7D4 fn_1_FC18 fn_1_FF04 fn_1_10020 fn_1_10334 fn_1_10734 fn_1_10F78 fn_1_11254 fn_1_11568 fn_1_116EC fn_1_11A18 fn_1_11CC8 fn_1_11FC0 fn_1_121F4 fn_1_124B4 fn_1_12714 fn_1_12948 fn_1_12A64 fn_1_12AB0 fn_1_12C38 fn_1_12CD4 fn_1_12D24 fn_1_12E5C fn_1_12EC4 fn_1_12F04 fn_1_12F6C fn_1_12F88 fn_1_12F90 fn_1_13198 fn_1_1322C fn_1_13278 fn_1_1338C fn_1_1350C fn_1_13878 fn_1_138C4 fn_1_13928 fn_1_1395C fn_1_139A8 fn_1_13B40 fn_1_13B94 fn_1_13E3C fn_1_13ED0 fn_1_13F1C fn_1_140A4 fn_1_14180 fn_1_14210 fn_1_1430C fn_1_143CC fn_1_14440 fn_1_14570 fn_1_146C8 fn_1_14E48 fn_1_14F24 fn_1_14F84 fn_1_14F8C fn_1_150CC fn_1_15208 fn_1_152E4 fn_1_15318 fn_1_15538 fn_1_1569C fn_1_1578C fn_1_15A18 fn_1_15A20 fn_1_15A2C fn_1_15ABC fn_1_15CC4 fn_1_16054 fn_1_16118 fn_1_16170 fn_1_161B0 fn_1_161DC fn_1_16454 fn_1_165E8 fn_1_167B8 fn_1_16928 fn_1_16A2C fn_1_16B04 fn_1_16B4C fn_1_16D04 fn_1_16D80 fn_1_16DEC fn_1_1704C fn_1_17168 fn_1_171B4 */

/* ---- helpers ---- */
#pragma dont_inline off
static u8 CmpLt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 CmpLt1(M745CMPF *c, s32 *a)
{
    s32 *volatile p = c->piv;

    return CmpLt0(a, p);
}

static u8 CmpGt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 CmpGt1(M745CMPF *c, s32 *a)
{
    s32 *volatile p = c->piv;

    return CmpGt0(p, a);
}
#pragma dont_inline reset

#pragma dont_inline off
static BCNODE **BcRoot(BCMAP *m)
{
    return &m->root;
}
/* std::less through a spilled `this`. */
static u8 MapLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}
#pragma dont_inline reset

GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_34;
}
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}
static Vec *M745_VecDtor(Vec *x)
{
    return x;
}
static M745MOTENT *M745_MotDtor(M745MOTENT *x)
{
    return x;
}
static M745QENT *M745_QEntDtor(M745QENT *x)
{
    return x;
}

static u32 VecAllocMax(M745INTVEC *vec)
{
    return 0x3FFFFFFF;
}

static u32 VecMaxSize2(M745INTVEC *vec)
{
    u32 r = VecAllocMax(vec);

    return r;
}

static u32 VecMaxSize(M745INTVEC *vec)
{
    u32 r = VecMaxSize2(vec);

    return r;
}

static u32 VecCapacity(M745INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M745INTVEC *vec)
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

static u32 VecAllocMaxA(void)
{
    return 0x3FFFFFFF;
}

static u32 VecMaxSize2A(M745VEC *vec)
{
    return VecAllocMaxA();
}

static u32 VecMaxSizeA(M745VEC *vec)
{
    u32 r = VecMaxSize2A(vec);

    return r;
}
static u32 SphVec_MaxC(M745VEC *v)
{
    return 0x0FFFFFFF;
}
static u32 SphVec_MaxB(M745VEC *v)
{
    return SphVec_MaxC(v);
}
static u32 SphVec_MaxA(M745VEC *v)
{
    return SphVec_MaxB(v);
}
static u32 SphVec_Max(M745VEC *v)
{
    return SphVec_MaxA(v);
}
static s32 SphVec_Cap(M745VEC *v)
{
    return v->unk0;
}
static M745SPHERE *SphVec_End(M745VEC *v)
{
    M745SPHERE **pd = (M745SPHERE **)&v->data;
    return *pd + v->count;
}
static void *SphVec_PlNew(void *p)
{
    return p;
}
static M745SPHERE *SphVec_Ctor(M745SPHERE *t, M745SPHERE *val)
{
    t->pos = val->pos;
    t->radius = val->radius;
    return t;
}
static M745SPHERE *SphVec_Ctor2(M745SPHERE *t, M745SPHERE *val)
{
    return SphVec_Ctor(t, val);
}
static M745SPHERE *SphVec_Cons(void *p, M745SPHERE *val)
{
    M745SPHERE *q = SphVec_PlNew(p);
    if (q != 0) {
        q = SphVec_Ctor2(q, val);
    }
    return q;
}

f32 M745_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M745SNDVIEW *view)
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
static M745SPHERE *M745_SphereDtor(M745SPHERE *x)
{
    return x;
}
static f32 M745_Max0(f32 x)
{
    f32 r;

    if (x > 0.0f) {
        r = x;
    } else {
        r = 0.0f;
    }
    return r;
}

static f32 M745_Sat01(f32 x)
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
static f64 M745_Lerp(f64 a, f64 b, f64 t)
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
static f32 M745_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M745_Min2(f32 a, f32 b)
{
    return M745_Min1(a, b);
}

static f32 M745_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M745_Max2(f32 a, f32 b)
{
    return M745_Max1(a, b);
}
static f32 M745_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}
static u32 MotVec_MaxC(M745VEC *v)
{
    return 0x1FFFFFFF;
}
static u32 MotVec_MaxB(M745VEC *v)
{
    return MotVec_MaxC(v);
}
static u32 MotVec_Max(M745VEC *v)
{
    return MotVec_MaxB(v);
}
static s32 MotVec_Cap(M745VEC *v)
{
    return v->unk0;
}
static M745MOTENT *MotVec_End(M745VEC *v)
{
    M745MOTENT **pd = (M745MOTENT **)&v->data;
    return *pd + v->count;
}
static void *M745_PlNew(void *p)
{
    return p;
}
static M745MOTENT *M745_MotCtor(M745MOTENT *t, M745MOTENT *val)
{
    t->key = val->key;
    t->mot = val->mot;
    return t;
}
static M745MOTENT *M745_MotCtor2(M745MOTENT *t, M745MOTENT *val)
{
    return M745_MotCtor(t, val);
}
static M745MOTENT *M745_MotCons(void *p, M745MOTENT *val)
{
    M745MOTENT *q = M745_PlNew(p);
    if (q != 0) {
        q = M745_MotCtor2(q, val);
    }
    return q;
}

/* Per-frame engine tick: calls the registry's per-type handler (fn_1_26744) for every registered type. */
/* Calls the member-function pointer *mp on obj with one argument. */
asm void EvCall(void *obj, void *arg, M745PTMF *mp)
{
    nofralloc
    mr r12, r5
    b fn_1_1C558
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
static void **M745Vec_Begin(M745VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd;
}

static void **M745Vec_End(M745VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd + v->count;
}
void fn_1_6034(M745VEC *v)
{
    void **it;
    void **end;

    it = M745Vec_Begin(v);
    end = M745Vec_End(v);
    (void)v; // MATCH HACK

    while (it != end) {
        void *p = *it;

        it++;
        if (p != 0) {
            if (p != 0) {
                fn_1_2A1CC(p, -1);
            }
            (void)p; // MATCH HACK
            (void)p;
            OpDelete(p);
        }
    }
    v->count = 0;
}
static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}
static u8 QEntGt(M745QENT *a, M745QENT *b)
{
    s32 r = a->time > b->time;

    return r;
}
static u32 QVec_MaxC(M745VEC *v)
{
    return 0x0FFFFFFF;
}
static u32 QVec_MaxB(M745VEC *v)
{
    return QVec_MaxC(v);
}
static u32 QVec_MaxA(M745VEC *v)
{
    return QVec_MaxB(v);
}
static u32 QVec_Max(M745VEC *v)
{
    return QVec_MaxA(v);
}
static s32 QVec_Cap(M745VEC *v)
{
    return v->unk0;
}
static M745QENT *QVec_End(M745VEC *v)
{
    M745QENT **pd = (M745QENT **)&v->data;
    return *pd + v->count;
}
static void *QVec_PlNew(void *p)
{
    return p;
}
static M745QENT *QVec_Ctor(M745QENT *t, M745QENT *val)
{
    QENT_COPY(t, val)
    return t;
}
static M745QENT *QVec_Ctor2(M745QENT *t, M745QENT *val)
{
    return QVec_Ctor(t, val);
}
static M745QENT *QVec_Cons(void *p, M745QENT *val)
{
    M745QENT *q = QVec_PlNew(p);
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

static u8 FnLessR(u8 *self, M745FUNCTOR **a, M745FUNCTOR **b)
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
static u16 *S16V_Begin(M745S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* Asks the controller for this frame's input. */
#pragma cplusplus on
class M745VObj {
public:
    virtual M745VObj *vdtor(s16 del);
    virtual void v0C(void *arg);
    virtual void v10(void);
    virtual void v14(void);
};
#pragma cplusplus reset

extern f32 lbl_1_rodata_98;
#pragma cplusplus on
extern "C" void fn_1_0(M745CTL *self)
{
    self->in.x = lbl_1_rodata_98;
    self->in.y = lbl_1_rodata_98;
    self->in.len = lbl_1_rodata_98;
    self->in.btnDown = 0;
    self->in.btn = 0;
    ((M745VObj *)self)->v0C(&self->in); /* poll */
}
#pragma cplusplus reset

#pragma push
#pragma dont_inline on
M745PADCTL *fn_1_80(M745PADCTL *thisP, M745UNIT *owner)
{
    s32 player;

    thisP->base.vtbl = &lbl_1_data_DC;
    thisP->base.owner = owner;
    thisP->base.vtbl = &lbl_1_data_C8;
    player = owner->player;
    thisP->pad = GwPlayerConf[player].padNo;
    return thisP;
}
#pragma pop

/* Human input: stick, its length, buttons. */
void fn_1_CC(M745PADCTL *thisP, M745PADIN *out)
{
    s32 pad = thisP->pad;
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadStkYf[pad];
    f64 len = sqrt(x * x + y * y);

    out->x = x;
    out->y = y;
    out->len = len;
    out->btnDown = HuPadBtnDown[pad];
    out->btn = HuPadBtn[pad];
}

#pragma cplusplus on
/* Each returns the object it worked on; the bind discards the first three results and passes the
 * fourth on. What the original did with them is not known. */
inline M745PTMF *M745BindFn(M745PTMF *dst, M745PTMF f)
{
    *dst = f;
    return dst;
}
inline M745BOUND &M745BindSetFn(M745BOUND &b, const M745PTMF &f)
{
    b.mfn = f;
    return b;
}
inline M745BOUND *M745BindSetObj(M745BOUND *b, void *obj)
{
    b->obj = obj;
    return b;
}
inline M745BOUND *M745BindArg(M745BOUND *b)
{
    (void)b; /* MATCH HACK */
    return b;
}
#pragma cplusplus reset

/* Binds a member function of this to a broadcaster key. */
#define M745_BIND(bc, tbl, k) M745_BIND_TO(fn_1_EEF8, bc, tbl, k)
/* MATCH HACK */
#define M745_BIND_TO(add, bc, tbl, k) \
    { \
        M745BOUND bd; \
        M745PTMF c; \
        M745PTMF a = (tbl); \
        (void)M745BindFn(&c, a); \
        (void)M745BindSetFn(bd, c); \
        (void)M745BindSetObj(&bd, self); \
        add((bc), M745BindArg(&bd), (k)); \
    }

#pragma dont_inline off
#pragma cplusplus on
extern "C" M745COM *fn_1_330(M745COM *self, M745UNIT *owner, s32 level)
{
    self->base.vtbl = &lbl_1_data_DC;
    self->base.owner = owner;
    self->base.vtbl = &lbl_1_data_B4;
    self->level = level;
    self->target = -1;
    self->time = 0.0f;
    self->f80 = 0.0f;
    self->mode = -1;
    fn_1_254D4(&self->bcast, 0);
    M745_BIND_TO(fn_1_25EC, &self->bcast, *(M745PTMF *)&lbl_1_data_0, 4)
    M745_BIND_TO(fn_1_25EC, &self->bcast, *(M745PTMF *)&lbl_1_data_C, 5)
    M745_BIND_TO(fn_1_25EC, &self->bcast, *(M745PTMF *)&lbl_1_data_18, 8)
    self->targetPos.x = 0.0f;
    self->targetPos.y = 0.0f;
    self->targetPos.z = 0.0f;
    self->waitTime = 0.0f;
    self->waitLimit = 0.1f + fn_1_2F1E4(0.2f);
    fn_1_65C(self, 0);
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

M745COM *fn_1_5E4(M745COM *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = &lbl_1_data_B4;
        fn_1_25568(&thisP->bcast, -1);
        if (thisP != 0) {
            thisP->base.vtbl = &lbl_1_data_DC;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Switches the COM to state no (the table is built on first use). */
void fn_1_65C(M745COM *thisP, s32 no)
{
    if (lbl_1_bss_0 == 0) {
        lbl_1_data_6C[0] = lbl_1_data_24;
        lbl_1_data_6C[1] = lbl_1_data_30;
        lbl_1_data_6C[2] = lbl_1_data_3C;
        lbl_1_data_6C[3] = lbl_1_data_48;
        lbl_1_data_6C[4] = lbl_1_data_54;
        lbl_1_data_6C[5] = lbl_1_data_60;
        lbl_1_bss_0 = 1;
    }
    thisP->state = lbl_1_data_6C[no];
    thisP->stateNo = no;
}

#pragma cplusplus on
/* Member-function pointer views of a delegate slot, for real `(obj->*fn)()` calls. */
struct M745MemObj { };
typedef void (M745MemObj::*M745MemFn)();
typedef void (M745MemObj::*M745MemFnIn)(M745PADIN *in);

/* COM poll: runs the current state, advances the clock. */
extern "C" void fn_1_7A4(M745COM *self, M745PADIN *in)
{
    if (*(M745MemFnIn *)&self->state) {
        (((M745MemObj *)self)->**(M745MemFnIn *)&self->state)(in);
    }
    self->time += 1.0 / 60.0;
}
#pragma cplusplus reset


/* ---- code ---- */
#pragma dont_inline on
void fn_1_810(void)
{
}
#pragma dont_inline reset

/* State 4: wait a moment at the target, then pick another one. */
void fn_1_814(M745COM *thisP)
{
    M745UNIT *owner;

    thisP->waitTime += 1.0 / 60.0;
    if (!(thisP->waitTime < thisP->waitLimit)) {
        thisP->waitTime = 0.0f;
        thisP->waitLimit = 0.1f + fn_1_2F1E4(0.2f);
        fn_1_193C(thisP);
        owner = thisP->base.owner;
        owner->stuck = 0;
        fn_1_65C(thisP, 1);
    }
}

/* State 5: back to walking. */
void fn_1_9F8(M745COM *thisP)
{
    fn_1_65C(thisP, 1);
}

#pragma dont_inline off
#pragma cplusplus on
inline void *M745FieldInst() { return lbl_1_bss_4; }
inline M745FIELD *M745FieldGet() { return (M745FIELD *)M745FieldInst(); }
inline s32 M745UnitSide(M745UNIT *u) { return u->side; }
inline s32 M745UnitPlayer(M745UNIT *u) { return u->player; }
inline s32 M745UnitStuck(M745UNIT *u) { return u->stuck; }
inline Vec M745UnitPos(M745UNIT *u) { return u->pos; }
inline f32 M745VecMag(Vec *v) { return PSVECMag(v); }
inline s32 M745ComSideOf(M745COM *c)
{
    M745UNIT *u = c->base.owner;

    return u->side;
}
inline s32 M745ComPlayerOf(M745COM *c)
{
    M745UNIT *u = c->base.owner;

    return u->player;
}
inline Vec M745ComPos(M745COM *c)
{
    M745UNIT *u = c->base.owner;

    return u->pos;
}

/* State 1: walk to the target item; on arrival do what mode says. */
extern "C" void fn_1_B3C(M745COM *self, M745PADIN *in)
{
    M745UNIT *owner = self->base.owner;

    if (owner->active) {
        Vec d;
        Vec from = M745UnitPos(owner);

        from.y = self->targetPos.y;
        PSVECSubtract(&self->targetPos, &from, &d);
        f32 dist = M745VecMag(&d);
        PSVECNormalize(&d, &d);
        in->x = d.x;
        in->y = -d.z;
        in->len = 1.0f;
        if (dist < 100.0f) {
            in->len = dist / 100.0f;
            if (in->len > 1.0f) {
                in->len = 1.0f;
            }
            if (in->len < 0.0f) {
                in->len = 0.0f;
            }
        }
        M745FIELD *field = M745FieldGet();
        s32 me = M745UnitPlayer(owner);
        s32 stuck = M745UnitStuck(owner);

        if (stuck > me * 8 + 8) {
            fn_1_193C(self);
            owner->stuck = 0;
            return;
        }
        s32 side = M745ComSideOf(self);
        s32 player = M745ComPlayerOf(self);
        s32 k;

        for (k = 0; k < 4; k++) {
            if (k != player && side == fn_1_8274(field, k)) {
                break;
            }
        }
        if (fn_1_89BC(field, self->target, k)) {
            fn_1_193C(self);
            owner->stuck = 0;
            return;
        }
        if (dist > 70.0f) {
            return;
        }
        if (self->mode == -1) {
            in->btnDown |= PAD_BUTTON_A;
            fn_1_F6C(self);
            return;
        }
        self->tried[self->triedCount] = self->target;
        self->triedCount++;
        switch (self->mode) {
            case 0:
                fn_1_65C(self, 4);
                break;
            case 1:
                fn_1_193C(self);
                owner->stuck = 0;
                break;
            case 2:
                in->btnDown |= PAD_BUTTON_A;
                fn_1_F6C(self);
                break;
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* -> state 2 (wait for the pick-up). */
void fn_1_F6C(M745COM *thisP)
{
    fn_1_65C(thisP, 2);
}

/* Give up on the target: pick another, then pause one frame (state 5). */
void fn_1_10B0(M745COM *thisP)
{
    M745UNIT *owner;

    fn_1_193C(thisP);
    owner = thisP->base.owner;
    owner->stuck = 0;
    fn_1_65C(thisP, 5);
}

static inline s32 M745UnitState(M745UNIT *unit)
{
    return unit->state;
}

/* State 2: once the unit carries something go to state 3, otherwise pick again. */
void fn_1_1234(M745COM *thisP)
{
    M745UNIT *owner = thisP->base.owner;
    M745UNIT *o2;

    if (M745UnitState(owner) == 7 || M745UnitState(owner) == 8) {
        if (owner->holding != -1) {
            fn_1_65C(thisP, 3);
        }
    } else {
        fn_1_193C(thisP);
        o2 = thisP->base.owner;
        o2->stuck = 0;
        fn_1_65C(thisP, 1);
    }
}

#pragma dont_inline off
#pragma cplusplus on

/* State 3: carry the item to the own side's goal. */
extern "C" void fn_1_1524(M745COM *self, M745PADIN *in)
{
    M745UNIT *owner = self->base.owner;
    Vec goal = lbl_1_rodata_40[M745UnitSide(owner)];

    if (M745UnitState(owner) == 7 || M745UnitState(owner) == 8) {
        Vec d;
        Vec from = M745UnitPos(owner);

        PSVECSubtract(&goal, &from, &d);
        f32 dist = M745VecMag(&d);
        PSVECNormalize(&d, &d);
        in->x = d.x;
        in->y = -d.z;
        in->len = 1.0f;
        if (dist < 100.0f) {
            in->len = dist / 100.0f;
            if (in->len > 1.0f) {
                in->len = 1.0f;
            }
            if (in->len < 0.0f) {
                in->len = 0.0f;
            }
        }
        return;
    } else {
        fn_1_193C(self);
        M745UNIT *o = self->base.owner;

        o->stuck = 0;
        fn_1_65C(self, 1);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_1814(void *p)
{
    fn_1_193C(p);
}
#pragma dont_inline reset

/* Rolls what to do at the next target (levels 2+ never just wait). */
void fn_1_183C(M745COM *thisP)
{
    thisP->mode = (fn_1_2F138() < 0 ? -fn_1_2F138() : fn_1_2F138()) % 3;
    if ((fn_1_2F138() & 1) == 0) {
        thisP->f80 = 250.0f + fn_1_2F1E4(200.0f);
    } else {
        thisP->f80 = 0.0f;
    }
    if (thisP->level >= 2) {
        thisP->mode = (fn_1_2F138() < 0 ? -fn_1_2F138() : fn_1_2F138()) % 2;
    }
}

#pragma cplusplus on
/* Shared C++ helpers: a Vec with field-wise assignment, the field singleton getter. */
struct M745Xyz {
    f32 x;
    f32 y;
    f32 z;
};
struct M745Vec3 : M745Xyz {
    M745Vec3(double x, double y, double z)
    {
        this->x = x;
        this->y = y;
        this->z = z;
    }
    M745Vec3(const M745Vec3 &o) : M745Xyz(o) { }
    M745Vec3(const Vec &o) : M745Xyz(*(const M745Xyz *)&o) { }
    M745Vec3 &operator=(const M745Vec3 &o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
};

inline u8 M745ItemHeld(M745ITEM *it) { return it->held; }
inline u8 M745ItemSkip(M745ITEM *it) { return it->skip8C; }
inline Vec M745ItemPos(M745ITEM *it) { return it->pos; }
inline Vec M745ItemCenter(M745ITEM *it) { return it->center; }
inline f32 M745ItemRadius(M745ITEM *it) { return it->radius; }
inline s32 M745ItemOwnerRaw(M745ITEM *it) { return it->owner; }
inline s32 M745ItemOwner(M745ITEM *it) { return M745ItemOwnerRaw(it); }
inline s32 M745ItemKindRaw(M745ITEM *it) { return it->kind; }
inline s32 M745ItemKind(M745ITEM *it) { return M745ItemKindRaw(it); }

inline void M745VecFree(void *p) { OpDelete(p); }
struct M745ItemListData {
    s32 unk0;
    s32 count;
    void **data;
    M745ItemListData() : unk0(0), count(0), data(0) { }
    ~M745ItemListData()
    {
        if (data != 0) {
            M745VecFree(data);
        }
    }
};
struct M745ItemListBase : M745ItemListData {
    M745ItemListBase() : M745ItemListData() { }
    ~M745ItemListBase() { }
};
struct M745ItemList : M745ItemListBase {
    M745ItemList() : M745ItemListBase() { }
    ~M745ItemList() { }
    s32 size() { return count; }
    void *&ref(s32 i) { return data[i]; }
    M745ITEM *&operator[](s32 i) { return (M745ITEM *&)ref(i); }
};

struct M745IntListData {
    s32 unk0;
    s32 count;
    s32 *data;
    M745IntListData() : unk0(0), count(0), data(0) { }
    ~M745IntListData()
    {
        if (data != 0) {
            M745VecFree(data);
        }
    }
};
struct M745IntListBase : M745IntListData {
    M745IntListBase() : M745IntListData() { }
    ~M745IntListBase() { }
};
struct M745IntList : M745IntListBase {
    M745IntList() : M745IntListBase() { }
    ~M745IntList() { }
    s32 *&ptr() { return data; }
    s32 *first() { return ptr(); }
    s32 *last() { return ptr() + count; }
    s32 *at(s32 i) { return ptr() + i; }
    /* MATCH HACK */
    s32 *begin() { return (s32 *)first(); }
    s32 *end() { return (s32 *)last(); }
    s32 &operator[](s32 i) { return *(s32 *)at(i); } // MATCH HACK
    void push_back(const s32 &val) { VecInsert((M745INTVEC *)this, last(), 1, (s32 *)&val); }
};
inline void M745IntSwap(s32 &a, s32 &b)
{
    s32 t = a;

    a = b;
    b = t;
}
inline void M745IntIterSwap(s32 *a, s32 *b) { M745IntSwap(*a, *b); }
inline s32 M745IntRandIndex(s32 n) { return RandMod(n); }
inline void M745IntShuffle(s32 *first, s32 *last)
{
    s32 n = last - first;

    if (n > 1) {
        for (--last; first < last; ++first, --n) {
            M745IntIterSwap(first, first + M745IntRandIndex(n));
        }
    }
}
#pragma cplusplus reset

/* Picks the next target item: early in the round prefer owned items, else the free ones. */
#pragma cplusplus on
/* fn_1_8790 returns the item position by value; its definition below spells the hidden result pointer out, so the
   C++ callers see the by-value prototype through this view. */
namespace M745SpotView {
extern "C" M745Vec3 fn_1_8790(M745FIELD *f, s32 side, s32 i);
}
#define M745Spot M745SpotView::fn_1_8790
inline void M745VecSet(Vec *dst, const Vec &src)
{
    dst->x = src.x;
    dst->y = src.y;
    dst->z = src.z;
}

extern "C" void fn_1_193C(M745COM *self)
{
    self->mode = -1;
    M745FIELD *field = M745FieldGet();
    s32 side = M745ComSideOf(self);
    s32 me = M745ComPlayerOf(self);
    s32 want = fn_1_8158(field);
    s32 base = fn_1_8168(field);
    M745CANDS c;

    fn_1_87E8(field, side, want, base, &c, self->tried, self->triedCount);
    u8 early = 0;

    if (self->time < lbl_1_rodata_DC[self->level]) {
        early = 1;
    }
    s32 k;

    for (k = 0; k < 4; k++) {
        if (k != me && side == fn_1_8274(field, k)) {
            break;
        }
    }
    s32 mate = fn_1_82D4(field, k);
    s32 t = 0;

    if ((c.nTaken != 0 || c.nMatch != 0) && early == 1) {
        if (c.nMatch != 0) {
            for (s32 i = 0; i < c.nMatch; i++) {
                t = c.match[i];
                if (mate != t) {
                    break;
                }
            }
            self->target = t;
        } else {
            for (s32 i = 0; i < c.nTaken; i++) {
                t = c.taken[i];
                if (mate != t) {
                    break;
                }
            }
            self->target = t;
        }
        fn_1_82C4(field, me, self->target);
        *(M745Vec3 *)&self->targetPos = M745Spot(field, side, self->target);
        fn_1_183C(self);
        fn_1_65C(self, 1);
    } else {
        f32 dmin = 10000.0f;
        s32 best = -1;
        Vec from = M745ComPos(self);
        Vec d;

        if (c.nFree != 0) {
            for (s32 i = 0; i < c.nFree; i++) {
                s32 id = c.free[i];
    
                if (mate != id) {
                    M745Vec3 p = M745Spot(field, side, id);
    
                    p.y = from.y;
                    PSVECSubtract((Vec *)&p, &from, &d);
                    f32 dist = M745VecMag(&d);
    
                    if (!(dist > dmin)) {
                        best = id;
                    }
                }
            }
        }
        if (best != -1 || (c.nTaken == 0 && c.nMatch == 0)) {
            for (s32 i = 0; i < c.nFree; i++) {
                t = c.free[i];
                if (mate != t) {
                    break;
                }
            }
            self->target = t;
        } else {
            fn_1_183C(self);
            if (c.nMatch != 0) {
                for (s32 i = 0; i < c.nMatch; i++) {
                    t = c.match[i];
                    if (mate != t) {
                        break;
                    }
                }
                self->target = t;
            } else {
                for (s32 i = 0; i < c.nTaken; i++) {
                    t = c.taken[i];
                    if (mate != t) {
                        break;
                    }
                }
                self->target = t;
            }
        }
        fn_1_82C4(field, me, self->target);
        *(M745Vec3 *)&self->targetPos = M745Spot(field, side, self->target);
        fn_1_65C(self, 1);
    }
}
#pragma cplusplus reset

/* Has the COM already handled item id this round? */
BOOL fn_1_21BC(M745COM *thisP, s32 id)
{
    s32 i;

    for (i = 0; i < thisP->triedCount; i++) {
        if (thisP->tried[i] == id) {
            return TRUE;
        }
    }
    return FALSE;
}

/* Event 5 (round restart): forget everything and pick a target. */
void fn_1_2208(M745COM *thisP)
{
    M745FIELD *field;
    s32 me;
    M745FIELD *f0;
    M745FIELD *f1;
    M745UNIT *owner;
    s32 p0;
    s32 p1;

    thisP->time = 0.0f;
    thisP->triedCount = 0;
    thisP->waitTime = 0.0f;
    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    owner = thisP->base.owner;
    p0 = owner->player;
    p1 = p0;
    me = p1;
    fn_1_82C4(field, me, -1);
    fn_1_193C(thisP);
}

/* Event 4: back to walking. */
void fn_1_229C(M745COM *thisP)
{
    fn_1_65C(thisP, 1);
}

/* Event 8: back to walking. */
void fn_1_23E0(M745COM *thisP)
{
    fn_1_65C(thisP, 1);
}

M745PADCTL *fn_1_2524(M745PADCTL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = &lbl_1_data_C8;
        if (thisP != 0) {
            thisP->base.vtbl = &lbl_1_data_DC;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M745CTL *fn_1_2590(M745CTL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_DC;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_25E8(M745CTL *thisP)
{
}

/* Wraps a bound member function in a functor (vtbl data_F0) and registers it for event key. */
void fn_1_25EC(M745BCAST *bc, M745BOUND *src, s32 key)
{
    M745FUNCTOR *o = OpNew(sizeof(M745FUNCTOR));

    if (o != 0) {
        M745FUNCTOR *a = o;
        M745FUNCTOR *b;

        a->vtbl = &lbl_1_data_100;
        a->vtbl = lbl_1_data_F0;
        a->bound.mfn = src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_256A8(bc, o, key);
}


#pragma dont_inline on
void *fn_1_269C(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_100;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
M745VTBLOBJ *fn_1_26F4(M745VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_F0;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_100;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* Object with a vtable at 0x8 and an embedded particle at 0x14 (fields before 0x8 and 0x10 not yet identified). */
typedef struct M745PartObj_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ void *vtbl;
    /* 0xC */ s32 unkC;
    /* 0x10 */ u8 f10;
    /* 0x11 */ u8 f11;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ M745PARTICLE part;
} M745PARTOBJ;

extern GXColor lbl_1_rodata_178;
void fn_1_2AE4(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);

/* Burst ctor: 32 particles fly outward in the XZ plane around pos (hook fn_1_2AE4). */
M745PARTOBJ *fn_1_27AC(M745PARTOBJ *thisP, ANIMDATA *anim, Vec *pos)
{
    HU3D_PARTICLE *p;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *end;
    f32 ang;
    s16 model;

    fn_1_261A4((struct M745Obj_s *)thisP, 6);
    thisP->vtbl = &lbl_1_data_124;
    thisP->f10 = 0;
    thisP->f11 = 0;
    fn_1_2D904(&thisP->part, (HU3D_PARTICLE_HOOK)fn_1_2AE4, anim, 0x20);
    fn_1_2A334((M745MODELREC *)&thisP->part, pos);
    fn_1_2A5E0((M745MODELREC *)&thisP->part, 1);
    fn_1_2A5A8((M745MODELREC *)&thisP->part, 4);
    fn_1_2DB60(&thisP->part, 0.0f);
    fn_1_2DBA4(&thisP->part, 0.0f);
    model = (s16)thisP->part.model; // MATCH HACK
    Hu3DParticleBlendModeSet(model, 0);
    p = fn_1_2DA18(&thisP->part);
    d = p->data;
    end = p->data + p->maxCnt;
    for (; d != end; d++) {
        ang = fn_1_2F21C(-3.1415927f, 3.1415927f);
        d->vel.x = 7.0 * cos(ang);
        d->vel.y = 0.33333334f;
        d->vel.z = 7.0 * sin(ang);
        d->pos.x = 3.0f * d->vel.x;
        d->pos.y = 100.0f * fn_1_2F21C(0.0f, 0.5f);
        d->pos.z = 2.5f * d->vel.z;
        d->color.r = lbl_1_rodata_178.r;
        d->color.g = lbl_1_rodata_178.g;
        d->color.b = lbl_1_rodata_178.b;
        d->color.a = lbl_1_rodata_178.a;
        d->time = 0;
        d->parManId = (fn_1_2F138() & 3) + 2;
        d->scale = 75.0f;
    }
    p->dataCnt = 1;
    return thisP;
}

#pragma dont_inline on
M745PARTOBJ *fn_1_2A0C(M745PARTOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_124;
        fn_1_2D9A0(&thisP->part, -1);
        fn_1_26280(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* Latches the particle model's attribute reset once its data count reaches 0 (the particles are spent). */
void fn_1_2A7C(M745PARTOBJ *thisP)
{
    HU3D_PARTICLE *hp;

    if (thisP->f11 == 1) {
        return;
    }
    hp = fn_1_2DA18(&thisP->part);
    if (hp->dataCnt == 0) {
        thisP->f11 = 1;
        fn_1_2A24C((M745MODELREC *)&thisP->part, 1);
    }
}

#pragma dont_inline on
/* fn_1_2AE4 <- m737DLL:fn_1_2014 */
/* Dust particle hook: move, slow down, grow and fade in/out; counts live particles into dataCnt. */
void fn_1_2AE4(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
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
#pragma dont_inline reset

typedef struct M745Puff_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *pt;
    /* 0x0C */ Vec pos; /* emitter position */
    /* 0x18 */ Vec rot;
    /* 0x24 */ u8 on;
    /* 0x25 */ u8 done;
} M745PUFF;

void fn_1_3160(M745PUFF *thisP, Mtx mtx);
void fn_1_338C(M745PUFF *thisP, Vec *pos);

void fn_1_2DE0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    void *fx = particle->work;

    fn_1_3160(fx, mtx);
}

/* Resource holder (bss_14): sprite anims plus two vectors and a sub-object. */
typedef struct M745Res_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ M745VEC anims; /* ANIMDATA * */
    /* 0x14 */ M745VEC v14;
    /* 0x20 */ M745VEC v20;
    /* 0x2C */ void *p2C;
} M745RES;

/* fn_1_2E24 <- m737DLL:fn_1_2198 */
/* Sparkle emitter ctor. */
#pragma dont_inline off
#pragma cplusplus on
/* Resource singleton and its vector<ANIMDATA *> element access. */
inline void *M745ResInst() { return lbl_1_bss_14; }
inline M745RES *M745ResGet() { return (M745RES *)M745ResInst(); }
inline void **&M745PtrData(M745VEC *v) { return (void **&)v->data; }
inline void *&M745PtrRef(M745VEC *v, s32 i) { return M745PtrData(v)[i]; }
inline ANIMDATA *&M745AnimRef(M745VEC *v, s32 i) { return (ANIMDATA *&)M745PtrRef(v, i); }
inline ANIMDATA *M745AnimAt(M745VEC *v, s32 i) { return M745AnimRef(v, i); }

/* The puff source saw the particle id as int (no extsh on the result, one on every use): the header's s16 view
   is right for fn_1_2D904 in the same unit, so the int view lives in a namespace here. */
namespace M745PuffView {
extern "C" s32 Hu3DParticleCreate(ANIMDATA *anim, s16 maxCnt);
}

extern "C" M745PUFF *fn_1_2E24(M745PUFF *self, Vec *pos)
{
    self->on = 0;
    self->done = 0;

    M745RES *res = M745ResGet();

    self->anim = M745AnimAt(&res->anims, 0);

    s32 mdl = M745PuffView::Hu3DParticleCreate(self->anim, 0x40);

    self->pt = (HU3D_PARTICLE *)Hu3DData[(s16)mdl].hookData;
    self->pt->work = self;
    Hu3DParticleHookSet(mdl, (HU3D_PARTICLE_HOOK)fn_1_2DE0);
    Hu3DParticleColSet(mdl, 0xFF, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet(mdl, 0.0f);
    Hu3DParticleBlendModeSet(mdl, 1);
    Hu3DParticleHookSet(mdl, (HU3D_PARTICLE_HOOK)fn_1_2DE0);
    Hu3DModelLayerSet(mdl, 6);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    self->pos.x = pos->x;
    self->pos.y = pos->y;
    self->pos.z = pos->z;
    self->rot.x = 0.0f;
    self->rot.y = 0.0f;
    self->rot.z = 0.0f;
    self->model = mdl;
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

typedef struct M745Spray_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ u8 pad04[4]; /* unused here */
    /* 0x08 */ HU3D_PARTICLE *particle;
} M745SPRAY;

/* fn_1_2FE0 <- m751DLL:fn_1_4214 (100%) */
M745SPRAY *fn_1_2FE0(M745SPRAY *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->particle->work = 0;
        Hu3DModelKill(thisP->model);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern f32 lbl_1_bss_10;

#pragma dont_inline on
/* Sparks: fly under gravity until y < -300, then fade out; counts live sparks into dataCnt. */
void fn_1_3D28(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d = pt->data;
    HU3D_PARTICLE_DATA *end = &pt->data[pt->maxCnt];
    s32 a;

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
            a = d->color.a;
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
#pragma dont_inline reset

/* Fire spark spawn: random upward burst with a random colour. */
s32 fn_1_35B0(HU3D_PARTICLE_DATA *d)
{
    f32 a = fn_1_2F21C(-3.1415927f, 3.1415927f);
    u32 c;

    d->vel.x = (1.0 / 60.0) * (100.0 * (2.0 * cos(a)));
    d->vel.y = (1.0 / 60.0) * (100.0f * (1.0f + fn_1_2F1E4(5.0f)));
    d->vel.z = (1.0 / 60.0) * (100.0 * (2.0 * sin(a)));
    d->pos.x = 0.0f;
    d->pos.y = 100.0f * fn_1_2F21C(0.0f, 0.5f);
    d->pos.z = 0.0f;
    d->scale = 100.0f * (0.3f + fn_1_2F1E4(0.4f));
    d->zRot = 0.017453292f * fn_1_2F1E4(360.0f);
    d->pos.x = 0.0f;
    d->pos.y = 0.0f;
    d->pos.z = 0.0f;
    d->time = 0;
    d->parManId = 0.5f * (7.0f + fn_1_2F1E4(15.0f));
    d->zRot = fn_1_2F1E4(6.2831855f);
    c = fn_1_2F138();
    d->color.r = c;
    d->color.g = (c >> 8) & 0xFF;
    d->color.b = (c >> 16) & 0xFF;
    d->color.a = 0xFF;
    return 0;
}


/* Burst of sparks that removes itself when all particles are gone (type 6). */
typedef struct M745Dust_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ M745PARTICLE part;
} M745DUST;

static inline M745PARTICLE *M745PartOf(M745DUST *o)
{
    M745PARTICLE *p = (M745PARTICLE *)o;

    if (p != 0) {
        p = &o->part;
    }
    return p;
}
#define M745_PART_OF(o) M745PartOf(o)

void fn_1_3CD8(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
void fn_1_3D28(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
extern u8 lbl_1_data_114;

#pragma dont_inline off
/* Fire burst ctor (type 6, 32 sparks). */
M745DUST *fn_1_3840(M745DUST *thisP, ANIMDATA *anim, Vec *pos)
{
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *end;
    HU3D_PARTICLE *hp;

    fn_1_261A4(&thisP->base, 6);
    fn_1_2D904(&thisP->part, (HU3D_PARTICLE_HOOK)fn_1_3CD8, anim, 0x40);
    thisP->base.vtbl = (void **)&lbl_1_data_114;
    {
        M745PARTICLE *p0 = (M745PARTICLE *)thisP;
        M745PARTICLE *p;
        s16 m0;
        s16 m;

        if (p0 != 0) {
            p0 = (M745PARTICLE *)((u8 *)p0 + 0x10);
        }
        p = p0;
        m0 = (s16)p->model; // MATCH HACK
        m = m0;

        Hu3DParticleColSet(m, 0xE0, 0x60, 0x30);
    }
    {
        M745PARTICLE *p0 = (M745PARTICLE *)thisP;
        M745PARTICLE *p;
        s16 m0;
        s16 m;

        if (p0 != 0) {
            p0 = (M745PARTICLE *)((u8 *)p0 + 0x10);
        }
        p = p0;
        m0 = (s16)p->model; // MATCH HACK
        m = m0;

        Hu3DParticleBlendModeSet(m, 1);
    }
    fn_1_2A5A8((M745MODELREC *)&thisP->part, 6);
    fn_1_2A5E0((M745MODELREC *)&thisP->part, 1);
    fn_1_2A334((M745MODELREC *)&thisP->part, pos);
    d = fn_1_2DA50(&thisP->part);
    end = fn_1_2DAA0(&thisP->part);
    for (; d != end; d++) {
        fn_1_35B0(d);
    }
    {
        M745PARTICLE *tp = (M745PARTICLE *)thisP;

        if (tp != 0) {
            tp = (M745PARTICLE *)((u8 *)tp + 0x10);
        }
        hp = fn_1_2DA18(tp);
        hp->dataCnt = 1;
    }
    return thisP;
}
#pragma dont_inline reset


#pragma dont_inline on
/* Spark particle hook. */
void fn_1_3CD8(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    void *w = pt->work;

    fn_1_3D28(w, model, pt, mtx);
}
#pragma dont_inline reset


#pragma dont_inline on
/* Deletes the spark burst once its particles are gone. */
#pragma cplusplus on
extern "C" void fn_1_3C48(M745DUST *self)
{
    M745PARTICLE *p;
    M745VDel *o;
    HU3D_PARTICLE *hp;

    p = (M745PARTICLE *)self;
    if (p != 0) {
        p = (M745PARTICLE *)((u8 *)p + 0x10);
    }
    hp = (HU3D_PARTICLE *)fn_1_2DA18(p);
    if (hp->dataCnt == 0) {
        o = (M745VDel *)self;
        if (o != 0) {
            o = o->vdtor(1);
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset


/* fn_1_3040 <- m749DLL:fn_1_1858 */
/* Respawns one puff particle around the emitter position. */
void fn_1_3040(M745PUFF *thisP, HU3D_PARTICLE_DATA *d)
{
    u32 c;

    d->time = 0;
    d->parManId = (fn_1_2F138() & 15) + 15;
    d->pos.x = thisP->pos.x + fn_1_2F1E4(50.0f);
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z + fn_1_2F1E4(50.0f);
    d->scale = 100.0f * (0.2f + fn_1_2F1E4(0.2f));
    d->zRot = 0.017453292f * fn_1_2F1E4(360.0f);
    c = fn_1_2F138();
    d->color.r = c & 0xFF;
    d->color.g = (c >> 8) & 0xFF;
    d->color.b = (c >> 16) & 0xFF;
    d->color.a = 0;
}

/* fn_1_3160 <- m737DLL:fn_1_24D8 */
/* Sparkle hook body: fade sparkles in/out and float them down; hides the model once all are spent. */
void fn_1_3160(M745PUFF *thisP, Mtx mtx)
{
    HU3D_MODEL *volatile model;
    HU3D_PARTICLE *pt;
    HU3D_PARTICLE_DATA *d;
    u8 allDone;
    s32 i;
    s32 a;
    u32 c;

    if (thisP->on != 0) {
        model = &Hu3DData[thisP->model];
        pt = thisP->pt;
        allDone = 1;
        i = 0;
        d = pt->data;
        for (; i < pt->maxCnt; i++, d++) {
            if (d->time == 0xFF) {
                if (thisP->done != 0) {
                    continue;
                }
                d->time = 0;
                d->parManId = (fn_1_2F138() & 15) + 15;
                d->pos.x = thisP->pos.x + fn_1_2F1E4(50.0f);
                d->pos.y = thisP->pos.y;
                d->pos.z = thisP->pos.z + fn_1_2F1E4(50.0f);
                d->scale = 100.0f * (0.2f + fn_1_2F1E4(0.2f));
                d->zRot = 0.017453292f * fn_1_2F1E4(360.0f);
                c = fn_1_2F138();
                d->color.r = c & 0xFF;
                d->color.g = (c >> 8) & 0xFF;
                d->color.b = (c >> 16) & 0xFF;
                d->color.a = 0;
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
            Hu3DModelAttrSet(thisP->model, 1);
        }
    }
}

/* fn_1_338C <- m761DLL:fn_1_5154 */
/* Sparkle start: move to pos, turn the sparkles on and show the model. */
void fn_1_338C(M745PUFF *thisP, Vec *pos)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->on = 1;
    thisP->done = 0;
    Hu3DModelAttrReset(thisP->model, 1);
}


#pragma dont_inline on
void fn_1_2DD4(void *thisP)
{
    ((u8 *)thisP)[0x11] = 1;
}

void fn_1_33F4(M745LOOK *thisP, Vec *v)
{
    thisP->target.x = v->x;
    thisP->target.y = v->y;
    thisP->target.z = v->z;
}

#pragma dont_inline off
#define M745_ABS(x) ((x) < 0 ? -(x) : (x))
/* fn_1_3410 <- m737DLL:fn_1_2788 */
/* Turn the sparkles on at pos and respawn every particle with a random phase. */
void fn_1_3410(M745PUFF *thisP, Vec *pos)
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
        fn_1_3040(thisP, d);
        d->color.a = M745_ABS((s32)(u8)fn_1_2F138()); // MATCH HACK
    }
}
#pragma dont_inline on

void fn_1_35A4(void *thisP)
{
    ((u8 *)thisP)[0x25] = 1;
}

s32 fn_1_4610(s32 id)
{
    return RandMod(id);
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_4FE4(M745VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_5EF0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_5044(M745VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_5EF0(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_509C(M745RES *res)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_50A0(M745RES *res)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_5194(struct M745Res_s *thisP, M745EVMSG *msg)
{
}
#pragma dont_inline reset

#pragma dont_inline on
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M745INTVEC *fn_1_52C4(M745INTVEC *thisP, s16 del)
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
M745INTVEC *fn_1_5358(M745INTVEC *thisP, s16 del)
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
M745INTVEC *fn_1_53E4(M745INTVEC *thisP, s16 del)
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
M745INTVEC *fn_1_5478(M745INTVEC *thisP, s16 del)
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
M745INTVEC *fn_1_5504(M745INTVEC *thisP, s16 del)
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
void VecInsert(M745INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M745INTVEC *volatile av;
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
        M745INTVEC *volatile vt = vec;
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
        M745INTVEC *volatile cv = vec;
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
        M745INTVEC *volatile ca = vec;
        M745INTVEC *volatile cb;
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
        M745INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = OpNew(cap * 4);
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
        OpDelete(old);
    }
    vec->count = newCount;
    {
        M745INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}
#pragma dont_inline on
#pragma dont_inline reset

#pragma dont_inline on
/* vector<Vec>::insert(pos, n, value). */
void fn_1_5940(M745VEC *v, Vec *pos, u32 n, Vec *volatile val) // MATCH HACK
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
    M745VEC *volatile owner;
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
    M745VEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M745VEC *volatile v54;
    u32 volatile cap50;
    Vec **volatile p4c;
    Vec *volatile p48;
    Vec *volatile a44;
    Vec *volatile a40;
    Vec *volatile a3c;
    M745VEC *volatile o38;
    M745VEC *volatile v34;
    M745VEC *volatile v30;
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
        fprintf(&__files[2], lbl_1_data_154);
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
        n98 = OpNew(cap * 12);
        if (n98 == 0) {
            fprintf(&__files[2], lbl_1_data_171);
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
        if ((M745VEC *)&tmp != v) {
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
        fn_1_5F7C((M745VEC *)&tmp);
        if (tmp.data != 0) {
            d78 = tmp.data;
            OpDelete(d78);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* vector<M745MOTENT> dtor shape: clear, free the buffer, free the object. */
M745VEC *fn_1_5EF0(M745VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_5F7C(v);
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_5F7C {
extern "C" void fn_1_5F7C(__vector<__vec3> *self)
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
#pragma dont_inline reset

#pragma dont_inline on
GAMESHELL *fn_1_5FD8(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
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
M745INTVEC *fn_1_6774(M745INTVEC *thisP, s16 del)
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
M745INTVEC *fn_1_6808(M745INTVEC *thisP, s16 del)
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
void fn_1_68D0(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on
f64 fn_1_69B0(f64 sec)
{
    return 60.0 * sec;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 SecToFrames(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_69CC(void)
{
    extern s32 lbl_1_bss_28;
    extern s32 lbl_1_bss_2C;
    extern s32 lbl_1_bss_30;

    lbl_1_bss_28 = 0x78;
    lbl_1_bss_2C = 0xd2;
    lbl_1_bss_30 = 0xd2;
}

asm void Game_RunThunk(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_Run
}
#pragma dont_inline reset

#pragma dont_inline on
asm void fn_1_6A08(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_61BC
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_6FDC(void *thisP)
{
    *(u8 *)((u8 *)thisP + 0x44) = 1;
}

M745VTBLOBJ *fn_1_7B40(M745VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2C0;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_100;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset


#pragma dont_inline on
s32 fn_1_7BF8(s32 id)
{
    return RandMod(id);
}
#pragma dont_inline reset

#pragma dont_inline on
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M745INTVEC *fn_1_7F50(M745INTVEC *thisP, s16 del)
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
M745INTVEC *fn_1_7FE4(M745INTVEC *thisP, s16 del)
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
void fn_1_814C(void)
{
}
#pragma dont_inline reset

/* Type-less state machine owner: current state delegate and its number. */
typedef struct M745Stm_s {
    /* 0x00 */ u8 pad0[0x58];
    /* 0x58 */ u8 flag58; /* set when the state is entered through fn_1_CD0C */
    /* 0x59 */ u8 pad59[0x1F];
    /* 0x78 */ M745DELEGATE state;
    /* 0x84 */ s32 stateNo;
} M745STM;

typedef struct M745Stm2_s {
    /* 0x00 */ u8 pad0[0x48];
    /* 0x48 */ M745DELEGATE state;
    /* 0x54 */ s32 stateNo;
} M745STM2;

extern s8 lbl_1_bss_58;
extern M745DELEGATE lbl_1_data_4D0[12];
extern M745DELEGATE lbl_1_data_440;
extern M745DELEGATE lbl_1_data_44C;
extern M745DELEGATE lbl_1_data_458;
extern M745DELEGATE lbl_1_data_464;
extern M745DELEGATE lbl_1_data_470;
extern M745DELEGATE lbl_1_data_47C;
extern M745DELEGATE lbl_1_data_488;
extern M745DELEGATE lbl_1_data_494;
extern M745DELEGATE lbl_1_data_4A0;
extern M745DELEGATE lbl_1_data_4AC;
extern M745DELEGATE lbl_1_data_4B8;
extern M745DELEGATE lbl_1_data_4C4;

#define M745_STM_INIT() \
    if (!lbl_1_bss_58) { \
        lbl_1_data_4D0[0] = lbl_1_data_440; \
        lbl_1_data_4D0[1] = lbl_1_data_44C; \
        lbl_1_data_4D0[2] = lbl_1_data_458; \
        lbl_1_data_4D0[3] = lbl_1_data_464; \
        lbl_1_data_4D0[4] = lbl_1_data_470; \
        lbl_1_data_4D0[5] = lbl_1_data_47C; \
        lbl_1_data_4D0[6] = lbl_1_data_488; \
        lbl_1_data_4D0[7] = lbl_1_data_494; \
        lbl_1_data_4D0[8] = lbl_1_data_4A0; \
        lbl_1_data_4D0[9] = lbl_1_data_4AC; \
        lbl_1_data_4D0[10] = lbl_1_data_4B8; \
        lbl_1_data_4D0[11] = lbl_1_data_4C4; \
        lbl_1_bss_58 = 1; \
    }

#pragma dont_inline on
/* Switch to state st (0..11); the delegate table is filled on first use. */
void fn_1_A384(M745STM *thisP, s32 st)
{
    M745_STM_INIT()
    thisP->state = lbl_1_data_4D0[st];
    thisP->stateNo = st;
}

void fn_1_AA60(M745STM *thisP)
{
    M745_STM_INIT()
    thisP->state = lbl_1_data_4D0[1];
    thisP->stateNo = 1;
}

void fn_1_CD0C(M745STM *thisP)
{
    thisP->flag58 = 1;
    M745_STM_INIT()
    thisP->state = lbl_1_data_4D0[1];
    thisP->stateNo = 1;
}

/* fn_1_D1AC <- m737DLL:fn_1_9524 */
/* Push this and other apart (half each) when closer than 120; counts a bump. */
void fn_1_D1AC(M745UNIT *thisP, M745UNIT *other)
{
    Vec o2;
    Vec d;
    Vec a;
    Vec b;
    Vec op;
    Vec *opp;
    f32 m;
    f32 dist;

    op = other->pos;
    opp = &op;
    o2 = *opp;
    PSVECSubtract(&thisP->pos, &o2, &d);
    m = PSVECMag(&d);
    dist = m;
    if (!(dist >= 120.00001f)) {
        PSVECScale(&d, &d, (120.00001f - dist) / dist);
        PSVECScale(&d, &a, 0.5f);
        PSVECScale(&d, &b, -0.5f);
        PSVECAdd(&a, &thisP->pos, &thisP->pos);
        PSVECAdd(&b, &o2, &o2);
        other->pos.x = o2.x;
        other->pos.y = o2.y;
        other->pos.z = o2.z;
        thisP->stuck++;
    }
}

/* fn_1_D308 <- m737DLL:fn_1_9524 */
/* Push this away from an item's center (same height) when closer than 80; counts a bump. */
void fn_1_D308(M745UNIT *thisP, s32 unused, M745ITEM *item)
{
    Vec p;
    Vec o2;
    Vec d;
    Vec a;
    Vec op;
    Vec *opp;
    f32 m;
    f32 dist;

    p = thisP->pos;
    op = item->center;
    opp = &op;
    o2 = *opp;
    p.y = o2.y;
    PSVECSubtract(&p, &o2, &d);
    m = PSVECMag(&d);
    dist = m;
    if (!(dist >= 80.0f)) {
        PSVECScale(&d, &d, (80.0f - dist) / dist);
        PSVECScale(&d, &a, 1.0f);
        PSVECAdd(&a, &thisP->pos, &thisP->pos);
        thisP->stuck++;
    }
}

void fn_1_DDB8(M745STM *thisP)
{
    M745_STM_INIT()
    thisP->state = lbl_1_data_4D0[2];
    thisP->stateNo = 2;
}

void fn_1_DFEC(M745STM *thisP)
{
    M745_STM_INIT()
    thisP->state = lbl_1_data_4D0[3];
    thisP->stateNo = 3;
}

void fn_1_E7C4(M745STM *thisP)
{
    M745_STM_INIT()
    thisP->state = lbl_1_data_4D0[0];
    thisP->stateNo = 0;
}

extern s8 lbl_1_bss_60;
extern M745DELEGATE lbl_1_data_640[12];
extern M745DELEGATE lbl_1_data_5B0;
extern M745DELEGATE lbl_1_data_5BC;
extern M745DELEGATE lbl_1_data_5C8;
extern M745DELEGATE lbl_1_data_5D4;
extern M745DELEGATE lbl_1_data_5E0;
extern M745DELEGATE lbl_1_data_5EC;
extern M745DELEGATE lbl_1_data_5F8;
extern M745DELEGATE lbl_1_data_604;
extern M745DELEGATE lbl_1_data_610;
extern M745DELEGATE lbl_1_data_61C;
extern M745DELEGATE lbl_1_data_628;
extern M745DELEGATE lbl_1_data_634;

/* Fills the second state table (scene states) on first use. */
#define M745_STM2_INIT() \
    if (!lbl_1_bss_60) { \
        lbl_1_data_640[0] = lbl_1_data_5B0; \
        lbl_1_data_640[1] = lbl_1_data_5BC; \
        lbl_1_data_640[2] = lbl_1_data_5C8; \
        lbl_1_data_640[3] = lbl_1_data_5D4; \
        lbl_1_data_640[4] = lbl_1_data_5E0; \
        lbl_1_data_640[5] = lbl_1_data_5EC; \
        lbl_1_data_640[6] = lbl_1_data_5F8; \
        lbl_1_data_640[7] = lbl_1_data_604; \
        lbl_1_data_640[8] = lbl_1_data_610; \
        lbl_1_data_640[9] = lbl_1_data_61C; \
        lbl_1_data_640[10] = lbl_1_data_628; \
        lbl_1_data_640[11] = lbl_1_data_634; \
        lbl_1_bss_60 = 1; \
    }

void fn_1_F550(M745STM2 *thisP, s32 st)
{
    M745_STM2_INIT()
    thisP->state = lbl_1_data_640[st];
    thisP->stateNo = st;
}

void fn_1_11FC0(M745STM2 *thisP)
{
    M745_STM2_INIT()
    thisP->state = lbl_1_data_640[1];
    thisP->stateNo = 1;
}

/* Scene board: object header, model record, anim bank and four anim ids, a Vec, and a ready flag at 0x30. */
typedef struct M745Board_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ M745MODELREC *rec;
    /* 0x14 */ void *bank;
    /* 0x18 */ s16 anim[4];
    /* 0x20 */ s32 f20;
    /* 0x24 */ s32 n24;
    /* 0x28 */ s32 f28;
    /* 0x2C */ s32 f2C;
    /* 0x30 */ u8 ready;
    /* 0x31 */ u8 pad31[0x3];
    /* 0x34 */ Vec pos;
} M745BOARD;

/* Scene/round state machine owner (state delegate at 0x48). */
typedef struct M745Scene_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ M745TIMERHOLDER *timer;
    /* 0x14 */ M745BOARD *board;
    /* 0x18 */ void *units[2]; /* fn_1_13B94 objects, one per side */
    /* 0x20 */ u8 timeUp;
    /* 0x21 */ u8 over; /* game finished */
    /* 0x22 */ u8 pad22[2];
    /* 0x24 */ s32 rounds;
    /* 0x28 */ s32 kind;
    /* 0x2C */ s32 points[2]; /* round wins per team */
    /* 0x34 */ u8 won[2]; /* team reached 3 round wins */
    /* 0x36 */ u8 pad36[2];
    /* 0x38 */ s32 roundWin; /* team that won the last round, -1 none */
    /* 0x3C */ u8 ended; /* round play finished */
    /* 0x3D */ u8 pad3D[3];
    /* 0x40 */ M745BCAST bcast;
    /* 0x48 */ M745DELEGATE state;
    /* 0x54 */ s32 stateNo;
} M745SCENE;

#define M745_VEC_FREE(v)              \
    if ((v).data != 0) {              \
        void *d_ = (v).data;          \
                                      \
        OpDelete(d_);                 \
    }

#define M745_VEC_FREE_V(v)            \
    if ((v).data != 0) {              \
        void *volatile d_ = (v).data; \
                                      \
        OpDelete(d_);                 \
    }

/* Switch to state st (0..11); the delegate table is filled on first use. */
static inline void M745SceneSet(M745SCENE *thisP, s32 st)
{
    if (!lbl_1_bss_60) {
        lbl_1_data_640[0] = lbl_1_data_5B0;
        lbl_1_data_640[1] = lbl_1_data_5BC;
        lbl_1_data_640[2] = lbl_1_data_5C8;
        lbl_1_data_640[3] = lbl_1_data_5D4;
        lbl_1_data_640[4] = lbl_1_data_5E0;
        lbl_1_data_640[5] = lbl_1_data_5EC;
        lbl_1_data_640[6] = lbl_1_data_5F8;
        lbl_1_data_640[7] = lbl_1_data_604;
        lbl_1_data_640[8] = lbl_1_data_610;
        lbl_1_data_640[9] = lbl_1_data_61C;
        lbl_1_data_640[10] = lbl_1_data_628;
        lbl_1_data_640[11] = lbl_1_data_634;
        lbl_1_bss_60 = 1;
    }
    thisP->state = lbl_1_data_640[st];
    thisP->stateNo = st;
}

extern u8 lbl_1_data_6D0;
extern u8 lbl_1_data_580;
extern u8 lbl_1_data_58C;
extern u8 lbl_1_data_598;
extern u8 lbl_1_data_5A4;
void fn_1_12948(M745BCAST *b, M745BOUND *bound, s32 key);
M745TIMERHOLDER *fn_1_12D24(M745TIMERHOLDER *thisP);
extern u8 lbl_1_data_854;
extern u8 lbl_1_data_7AC;
extern char *lbl_1_rodata_A2C[4];

/* Board ctor: model 0x7B0003 with layers, four anims from the bank 0x7B0004 with bmp names from lbl_1_rodata_A2C, and the pos Vec. */
typedef struct M745BoardNames_s {
    char *v[4];
} M745BOARDNAMES;

#pragma dont_inline off
#pragma cplusplus on
/* C++ views for the new-expressions: the ctors are the C functions fn_1_29D68, fn_1_146C8, fn_1_6A10, fn_1_93B4. */
struct M745ModelRecC {
    u8 body[2];
    M745ModelRecC(s32 dataNum);
};
struct M745ItemC {
    u8 body[0xF0];
    M745ItemC(M745MODELREC *src, s32 side, s32 owner, s32 kind, Vec *color, Vec *goal);
};
struct M745MotObjC {
    u8 body[0x64];
    M745MotObjC(s32 unk4, s32 key, Vec *pos, Vec *rot);
};
struct M745ModelObjC {
    u8 body[0x14];
    M745ModelObjC();
};


extern "C" M745BOARD *fn_1_12F90(M745BOARD *self)
{
    fn_1_261A4((struct M745Obj_s *)self, 0);
    self->base.vtbl = (void **)&lbl_1_data_854;
    self->f28 = 0;
    self->f2C = 0;
    self->n24 = 8;
    self->ready = 0;

    M745MODELREC *rec = (M745MODELREC *)new M745ModelRecC(0x7B0003);

    fn_1_2A5E0(rec, 1);
    fn_1_2A5A8(rec, 3);
    fn_1_2A214(rec, 0x40000002);
    self->rec = rec;
    self->f20 = 0;

    M745BOARDNAMES names = *(M745BOARDNAMES *)lbl_1_rodata_A2C;

    self->bank = HuDataSelHeapReadNum(0x7B0004, 0x10000000, HEAP_DATA);
    for (s32 i = 0; i < 4; i++) {
        self->anim[i] = Hu3DAnimCreate(self->bank, M745RecModelId(self->rec), names.v[i]);
        Hu3DAnimAttrSet(self->anim[i], 1);
        Hu3DAnimBankSet(self->anim[i], 0);
    }

    s32 modes[4];

    modes[0] = 8;
    modes[1] = 0x11;
    modes[2] = 1;
    modes[3] = 0xa;

    for (s32 i = 0; i < 4; i++) {
        Hu3DAnimBankSet(self->anim[i], (u16)modes[i]);
    }

    Vec pos = *(Vec *)&lbl_1_data_7AC;

    self->pos = pos;
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset
extern char *lbl_1_data_75C[9];

/* When this->state (+0x18) is 1, negates the float at +0x1C of nine named objects of the model at this->model (+0x14). */
typedef struct M745Pair_pad_s {
    s32 v[2];
} M745PAIR;

typedef struct M745Side_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ M745MODELREC *mdl; /* model of this side: data id lbl_1_rodata_A4C[side] */
    /* 0x14 */ M745MODELREC *chr; /* second model: data id 0x7B0007 */
    /* 0x18 */ s32 side; /* 0 or 1; fn_1_14180 treats 1 as "flip" */
    /* 0x1C */ f32 f1C; /* A40 for side 0, A54 for side 1 */
    /* 0x20 */ f32 f20; /* A40 */
    /* 0x24 */ s32 flag24; /* copy of side */
    /* 0x28 */ s32 f28; /* 0 */
    /* 0x2C */ s32 f2C; /* 8 */
    /* 0x30 */ Vec pos;
} M745SIDE;

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_14180(M745SIDE *self)
{
    if (self->side == 1) {
        s16 id = M745RecModelId(self->chr);

        for (s32 i = 0; i < 9; i++) {
            HSF_OBJECT *o = Hu3DModelObjPtrGet(id, lbl_1_data_75C[i]);

            o->mesh.base.pos.x = -o->mesh.base.pos.x;
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

extern Vec lbl_1_rodata_A3C;
extern Vec lbl_1_rodata_A40;

/* Sets the Vec at +0x34 of the nine named objects of the model at this->model (+0x14): the A3C value for
   the two indices a and b, the A40 value for the rest. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_14210(M745SIDE *self, s32 a, s32 b)
{
    s16 id = M745RecModelId(self->chr);

    for (s32 i = 0; i < 9; i++) {
        HSF_OBJECT *o = Hu3DModelObjPtrGet(id, lbl_1_data_75C[i]);

        if (i == a || i == b) {
            o->mesh.base.scale.x = lbl_1_rodata_A3C.x;
            o->mesh.base.scale.y = lbl_1_rodata_A3C.x;
            o->mesh.base.scale.z = lbl_1_rodata_A3C.x;
        } else {
            o->mesh.base.scale.x = lbl_1_rodata_A40.x;
            o->mesh.base.scale.y = lbl_1_rodata_A40.x;
            o->mesh.base.scale.z = lbl_1_rodata_A40.x;
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

extern f32 lbl_1_rodata_A54;

/* Sets the float at +0x2C of the named object a to x and of object b to A54 + x (model at this->model). */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_1430C(M745SIDE *self, s32 a, s32 b, f32 x)
{
    s16 id = M745RecModelId(self->chr);
    HSF_OBJECT *o = Hu3DModelObjPtrGet(id, lbl_1_data_75C[a]);

    o->mesh.base.rot.y = x;
    o = Hu3DModelObjPtrGet(id, lbl_1_data_75C[b]);
    o->mesh.base.rot.y = lbl_1_rodata_A54 + x;
}
#pragma cplusplus reset
#pragma dont_inline reset

extern u8 lbl_1_data_844;
extern char *lbl_1_data_810[2];
extern Vec lbl_1_data_818;
extern s32 lbl_1_rodata_A4C[2];
extern f32 lbl_1_rodata_A54;

M745SIDE *fn_1_13B94(M745SIDE *thisP, s32 side);
extern char *lbl_1_data_83C[2];

/* Sets the float at +0x2C of the side's model object (picked by the side's name from lbl_1_data_83C) to v. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_143CC(M745SIDE *self, f32 v)
{
    s16 id = M745RecModelId(self->mdl);
    HSF_OBJECT *o = Hu3DModelObjPtrGet(id, lbl_1_data_83C[self->side]);

    o->mesh.base.rot.y = v;
}
#pragma cplusplus reset
#pragma dont_inline reset

extern f64 lbl_1_rodata_A58;
extern Vec lbl_1_data_824;

/* Object with an embedded model record (+0x10), a spray (+0xCC), a child object with a virtual dtor (+0xD0) and two
   broadcasters (+0xD4, +0xDC). Role not established: only the dtor below reads it. */
typedef struct M745Group_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ M745MODELREC rec; /* embedded: only its address is taken */
    /* 0x12 */ u8 pad12[0xBA];
    /* 0xCC */ M745SPRAY *spray;
    /* 0xD0 */ M745OBJ *child;
    /* 0xD4 */ u8 padD4[0x8]; /* broadcasters at 0xD4 and 0xDC, taken by address */
} M745GROUP;

extern u8 lbl_1_data_99C;

/* Group dtor: vtable, spray, child (its virtual dtor, slot 2), the two broadcasters, the model record and the base
   dtor, then frees the group when del is positive. Returns the group. */
#pragma cplusplus on
extern "C" M745GROUP *fn_1_14E48(M745GROUP *self, s16 del)
{
    M745VDel *c;

    if (self != 0) {
        self->base.vtbl = (void **)&lbl_1_data_99C;
        fn_1_2FE0(self->spray, 1);
        c = (M745VDel *)self->child;
        if (c != 0) {
            c = c->vdtor(1);
        }
        fn_1_25568((M745BCAST *)((u8 *)self + 0xDC), -1);
        fn_1_25568((M745BCAST *)((u8 *)self + 0xD4), -1);
        if (&self->rec != 0) {
            if (&self->rec != 0) {
                fn_1_2A1CC(&self->rec, -1);
            }
        }
        fn_1_26280(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* One range row (0x18 bytes) of lbl_1_rodata_A68, picked by the range index. */
typedef struct M745RangeRow_s {
    /* 0x00 */ f32 lo;
    /* 0x04 */ f32 f04;
    /* 0x08 */ f32 f08;
    /* 0x0C */ f32 hi;
    /* 0x10 */ f32 f10;
    /* 0x14 */ f32 top;
} M745RANGEROW;

extern M745RANGEROW lbl_1_rodata_A68[];
extern Vec lbl_1_rodata_A98[];
extern f32 lbl_1_rodata_C10;
extern f32 lbl_1_rodata_C14;
extern f32 lbl_1_rodata_C18;
extern f32 lbl_1_rodata_AF4;

/* Clamps the base point into the range row (x into [lo + margin, hi - margin], z under top - C10). When z is under C14
   and the x distance to the row's point is at least C18, z is set to C14 and the offset moves by the difference. */
void fn_1_15318(M745ITEM *thisP)
{
    Vec pt;
    Vec v;
    Vec d;
    f32 margin;
    f32 lo;
    f32 top;
    f32 hi;
    f32 volatile f8;

    f8 = lbl_1_rodata_A68[thisP->side].f08;
    lo = lbl_1_rodata_A68[thisP->side].lo;
    top = lbl_1_rodata_A68[thisP->side].top;
    hi = lbl_1_rodata_A68[thisP->side].hi;
    pt = lbl_1_rodata_A98[thisP->side];
    margin = thisP->radius;
    v = thisP->center;
    if (v.x < lo + margin) {
        v.x = lo + margin;
    }
    if (v.x > hi - margin) {
        v.x = hi - margin;
    }
    if (v.z > top - lbl_1_rodata_C10) {
        v.z = top - lbl_1_rodata_C10;
    }
    if (v.z < lbl_1_rodata_C14) {
        if (((v.x - pt.x) < lbl_1_rodata_AF4 ? -(v.x - pt.x) : (v.x - pt.x)) < lbl_1_rodata_C18) {
            return;
        }
        v.z = lbl_1_rodata_C14;
    }
    PSVECSubtract(&v, &thisP->center, &d);
    PSVECAdd(&thisP->pos, &d, &thisP->pos);
}

extern f32 lbl_1_bss_6C;
extern f32 lbl_1_rodata_AF0;
extern f32 lbl_1_rodata_AF4;
extern f32 lbl_1_rodata_AF8;

extern s8 lbl_1_bss_74;
extern f32 lbl_1_bss_70;

/* Pull on the limit point: once (flag lbl_1_bss_74) sets lbl_1_bss_70 to C18 + margin. The acc vector, lifted to
   lbl_1_rodata_AF4 in y, is compared with the row point A98[idx]; when its length is not above lbl_1_bss_70 it is
   pushed back by (limit - len) / len, scaled by lbl_1_rodata_AF8 and added into acc. */
void fn_1_15538(M745ITEM *thisP)
{
    Vec pt;
    Vec dd;
    Vec v;
    Vec tmp;
    f32 len;
    f32 mag;

    pt = lbl_1_rodata_A98[thisP->side];
    if (lbl_1_bss_74 == 0) {
        lbl_1_bss_70 = lbl_1_rodata_C18 + thisP->radius;
        lbl_1_bss_74 = 1;
    }
    v = thisP->pos;
    v.y = lbl_1_rodata_AF4;
    PSVECSubtract(&v, &pt, &dd);
    len = PSVECMag(&dd);
    mag = len;
    if (mag > lbl_1_bss_70) {
        return;
    }
    PSVECScale(&dd, &dd, (lbl_1_bss_70 - mag) / mag);
    PSVECScale(&dd, &tmp, lbl_1_rodata_AF8);
    PSVECAdd(&tmp, &thisP->pos, &thisP->pos);
}

extern f32 lbl_1_rodata_C08;
extern f32 lbl_1_rodata_C0C;

/* Item update: while alive, runs the item's delegate (busy), clears held, and when the item is above C08 with no
   f94 gate and not stepping, pulls it through the field (fn_1_834C) and the two limit passes. Then the model is
   set to the falling or landed motion by the height against C0C, the model's position follows the item, and
   fn_1_15208 runs with the position. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_150CC(M745ITEM *self)
{
    extern void fn_1_15208(M745ITEM *it, Vec *pos); /* defined after this function in the original file: a call */
    if (self->alive != 0) {
        if (*(M745MemFn *)&self->busy) {
            (((M745MemObj *)self)->**(M745MemFn *)&self->busy)();
        }
        *((u8 *)self + 0x7D) = 0; /* held byte (the struct's held field sits at 0x7C; this writes 0x7D) */
        if (self->pos.y <= lbl_1_rodata_C08 && self->f94 == 0 && self->stepping == 0) {
            M745FIELD *field = M745FieldGet();

            fn_1_834C(field, self->side, self->owner);
            fn_1_15318(self);
            fn_1_15538(self);
        }
        if (self->pos.y > lbl_1_rodata_C0C) {
            fn_1_2ADFC((M745MODELREC *)&self->model);
            fn_1_2AC6C((M745MODELREC *)&self->model);
        } else {
            fn_1_2AD64((M745MODELREC *)&self->model);
            fn_1_2AD94((M745MODELREC *)&self->model);
        }
        fn_1_2A334((M745MODELREC *)&self->model, &self->pos);
        fn_1_2A3C4((M745MODELREC *)&self->model, (Vec *)&self->ease);
        fn_1_15208(self, &self->pos);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* One emitter segment (0x48 bytes): a state, a frame index, a position-like pair from a random angle, and offsets. */
typedef struct M745Seg_s {
    /* 0x00 */ s16 st;
    /* 0x02 */ s16 k;
    /* 0x04 */ u8 pad04[4];
    /* 0x08 */ f32 f08;
    /* 0x0C */ f32 f0C;
    /* 0x10 */ f32 f10;
    /* 0x14 */ u8 pad14[0x18];
    /* 0x2C */ f32 f2C;
    /* 0x30 */ u8 pad30[0x8];
    /* 0x38 */ f32 f38;
    /* 0x3C */ f32 f3C;
    /* 0x40 */ f32 f40;
    /* 0x44 */ u8 pad44[0x4];
} M745SEG;

/* Segment table of an emitter: done flag (+0x0), segment count (+0x30) and the segment array (+0x48). */
typedef struct M745Emit_s {
    /* 0x00 */ s16 done;
    /* 0x02 */ u8 pad02[0x2E];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 pad32[0x16];
    /* 0x48 */ M745SEG *segs;
} M745EMIT;

/* Effect holder: two flags (+0x10, +0x11) and the particle model (+0x14). */
typedef struct M745Fx_s {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ u8 flagA;
    /* 0x11 */ u8 flagB;
    /* 0x12 */ u8 pad12[0x2];
    /* 0x14 */ M745PARTICLE part;
} M745FX;

extern f64 lbl_1_rodata_188;
extern f32 lbl_1_rodata_180;
extern f32 lbl_1_rodata_184;
extern f32 lbl_1_rodata_190;
extern f32 lbl_1_rodata_194;
extern f32 lbl_1_rodata_17C;
extern f32 lbl_1_rodata_19C;
extern f32 lbl_1_rodata_198;
extern f32 lbl_1_rodata_1A0;
extern f32 lbl_1_rodata_1A4;

/* Effect setup: clears the flags, places the particle model at at (fn_1_2A334), sets attr 1 (fn_1_2A24C), then
   gives every segment of the emitter a random angle a in [C180, C184]: a circle of radius C188 (cos, sin), a
   fixed C190, a fixed C194 times the cos part, a random offset from [C17C, C19C] times C198, the sin part times C1A0,
   and a random frame index 2..5. The emitter is marked done at the end. */
void fn_1_2C24(M745FX *thisP, Vec *at)
{
    M745EMIT *emit;
    M745SEG *seg;
    M745SEG *end;
    f32 a;
    f32 b;

    thisP->flagA = 1;
    thisP->flagB = 0;
    fn_1_2A334((M745MODELREC *)&thisP->part, at);
    fn_1_2A24C((M745MODELREC *)&thisP->part, 1);
    emit = fn_1_2DA18(&thisP->part);
    seg = emit->segs;
    end = (M745SEG *)((u8 *)emit->segs + emit->count * sizeof(M745SEG));
    for (; seg != end; seg++) {
        a = fn_1_2F21C(lbl_1_rodata_180, lbl_1_rodata_184);
        seg->f08 = (f32)(lbl_1_rodata_188 * cos(a));
        seg->f0C = lbl_1_rodata_190;
        seg->f10 = (f32)(lbl_1_rodata_188 * sin(a));
        seg->f38 = lbl_1_rodata_194 * seg->f08;
        seg->f3C = lbl_1_rodata_198 * fn_1_2F21C(lbl_1_rodata_17C, lbl_1_rodata_19C);
        seg->f40 = lbl_1_rodata_1A0 * seg->f10;
        seg->st = 0;
        seg->k = (s16)((fn_1_2F138() & 3) + 2);
        seg->f2C = lbl_1_rodata_1A4;
    }
    emit->done = 1;
}

extern f32 lbl_1_data_88C;
extern M745DELEGATE lbl_1_data_8CC;
extern f64 lbl_1_rodata_C20;
extern f64 lbl_1_rodata_C28;
extern f64 lbl_1_rodata_C30;
extern f32 lbl_1_rodata_C38;
extern f32 lbl_1_rodata_BF4;

/* Item tick near its landing: eases f88 toward lbl_1_rodata_BF4 and feeds it to fn_1_2A528; f80 counts up by C28,
   and once it reaches f84 the item falls (gravity, displacement), eases ease toward C38, and when it lands
   (pos.y under lbl_1_data_88C) it takes the landing vel and pos, copies pos to goal, runs the effect (fn_1_2C24),
   marks ready and sets the busy delegate. The landing cue 0x65A plays once on side 0. */
void fn_1_1578C(M745ITEM *thisP)
{
    Vec start;
    Vec disp;

    thisP->f88 = (f32)(thisP->f88 + lbl_1_rodata_C20 * (lbl_1_rodata_C28 * (lbl_1_rodata_BF4 - thisP->f88)));
    if (thisP->f88 > lbl_1_rodata_BF4) {
        thisP->f88 = lbl_1_rodata_BF4;
    }
    fn_1_2A528((M745MODELREC *)&thisP->model, thisP->f88);
    thisP->f80 = (f32)(thisP->f80 + lbl_1_rodata_C28);
    if (!(thisP->f80 < thisP->f84)) {
        start = thisP->pos;
        disp = thisP->vel;
        thisP->vel.y = thisP->vel.y + -lbl_1_bss_6C;
        disp.y = lbl_1_rodata_AF0 * (disp.y + thisP->vel.y);
        PSVECAdd(&disp, &thisP->pos, &thisP->pos);
        thisP->ease = (f32)(thisP->ease + lbl_1_rodata_C30 * (lbl_1_rodata_C28 * (lbl_1_rodata_C38 - thisP->ease)));
        if (thisP->pos.y < lbl_1_data_88C) {
            thisP->vel.x = lbl_1_rodata_AF4;
            thisP->vel.y = lbl_1_rodata_AF4;
            thisP->vel.z = lbl_1_rodata_AF4;
            thisP->pos.y = lbl_1_data_88C;
            thisP->goal.x = thisP->pos.x;
            thisP->goal.y = thisP->pos.y;
            thisP->goal.z = thisP->pos.z;
            fn_1_2C24((M745FX *)thisP->fx, &thisP->pos);
            thisP->ready = 1;
            if (thisP->side == 0) {
                fn_1_197B4(1, 0x65D, &thisP->pos);
            }
            {
                M745DELEGATE dl = lbl_1_data_8CC;

                thisP->busy = dl;
            }
        }
        if (thisP->side == 0 && thisP->flagBA == 0) {
            fn_1_18528(0x65A);
            thisP->flagBA = 1;
        }
    }
}

/* Item fall step (unless stepping): gravity lbl_1_bss_6C on vel.y, the trapezoid of old and new vel.y scaled by
   lbl_1_rodata_AF0 moves pos; below lbl_1_data_88C the item lands: vel is set to lbl_1_rodata_AF4 and pos.y to the
   floor. */
void fn_1_1569C(M745ITEM *thisP)
{
    Vec tmp;

    if (thisP->stepping != 1) {
        tmp = thisP->vel;
        thisP->vel.y = thisP->vel.y + -lbl_1_bss_6C;
        tmp.y = lbl_1_rodata_AF0 * (tmp.y + thisP->vel.y);
        PSVECAdd(&tmp, &thisP->pos, &thisP->pos);
        if (thisP->pos.y < lbl_1_data_88C) {
            thisP->vel.x = lbl_1_rodata_AF4;
            thisP->vel.y = lbl_1_rodata_AF4;
            thisP->vel.z = lbl_1_rodata_AF4;
            thisP->pos.y = lbl_1_data_88C;
        }
    }
}

/* Vector from a point towards src: walks a height from h down by lbl_1_bss_6C in steps weighted by lbl_1_rodata_AF0
   until the running y passes lbl_1_rodata_AF4, counts the steps, and scales (a - src) by lbl_1_rodata_AF8 / steps.
   The result's y is h. */
void fn_1_14570(Vec *out, Vec *a, Vec *src, f32 h)
{
    Vec acc;
    Vec d;
    f32 step;
    f32 prev;
    s32 i;

    step = h;
    acc = *src;
    i = 0;
    while (acc.y > lbl_1_rodata_AF4) {
        prev = step;
        step = step + -lbl_1_bss_6C;
        prev = lbl_1_rodata_AF0 * (step + prev);
        acc.y = acc.y + prev;
        i++;
    }
    PSVECSubtract(a, src, &d);
    PSVECScale(&d, &d, lbl_1_rodata_AF8 / (f32)i);
    d.y = h;
    *out = d;
}

/* Then it updates the side's view. */
void fn_1_13F1C(M745SIDE *thisP)
{
    u8 hit;
    Vec p;

    hit = 0;
    if (thisP->flag24 == 0) {
        thisP->f1C = thisP->f1C + thisP->f20;
        thisP->f20 = (f32)((f64)thisP->f20 + lbl_1_rodata_A58);
        if (thisP->f1C > lbl_1_rodata_A54) {
            thisP->f1C = lbl_1_rodata_A54;
            hit = 1;
        }
    } else {
        thisP->f1C = thisP->f1C + thisP->f20;
        thisP->f20 = (f32)((f64)thisP->f20 - lbl_1_rodata_A58);
        if (thisP->f1C < lbl_1_rodata_A40.x) {
            thisP->f1C = lbl_1_rodata_A40.x;
            hit = 1;
        }
    }
    if (thisP->flag24 == 0) {
        fn_1_1430C(thisP, thisP->f28, thisP->f2C, thisP->f1C);
    } else {
        fn_1_1430C(thisP, thisP->f2C, thisP->f28, thisP->f1C);
    }
    fn_1_143CC(thisP, thisP->f1C);
    if (hit != 0) {
        thisP->flag24 = thisP->flag24 ^ 1;
        p = lbl_1_data_824;
        thisP->pos = p;
    }
}

/* Side unit ctor (one per side of the scene): two models, the side's offsets and the start position. */
M745SIDE *fn_1_13B94(M745SIDE *thisP, s32 side)
{
    M745PAIR tbl;
    HSF_OBJECT *o;
    M745MODELREC *mdl;
    M745MODELREC *chr;
    M745MODELREC *rec;
    M745FIELD *field;
    s16 id2;
    M745FIELD *f0;
    M745FIELD *f1;
    s16 id0;
    s16 id1;
    Vec v;
    Vec pos;
    f64 fx;
    f64 fy;
    f64 fz;

    fn_1_261A4(&thisP->base, 1);
    thisP->base.vtbl = (void **)&lbl_1_data_844;
    thisP->side = side;
    tbl = *(M745PAIR *)lbl_1_rodata_A4C;
    if ((mdl = OpNew(2)) != 0) {
        mdl = fn_1_29D68(mdl, tbl.v[side]);
    }
    thisP->mdl = mdl;
    fn_1_2A5E0(thisP->mdl, 1);
    fn_1_2A5A8(thisP->mdl, 3);
    thisP->f20 = lbl_1_rodata_A40.x;
    if ((chr = OpNew(2)) != 0) {
        chr = fn_1_29D68(chr, 0x7B0007);
    }
    thisP->chr = chr;
    fn_1_2A5E0(thisP->chr, 1);
    fn_1_2A5A8(thisP->chr, 3);
    fn_1_14180(thisP);
    if (thisP->side == 0) {
        thisP->flag24 = 0;
        fn_1_14210(thisP, 8, 1);
        fn_1_1430C(thisP, 8, 1, lbl_1_rodata_A40.x);
        thisP->f1C = lbl_1_rodata_A40.x;
        thisP->f2C = 8;
    } else {
        thisP->flag24 = 1;
        fn_1_14210(thisP, 8, 1);
        fn_1_1430C(thisP, 1, 8, lbl_1_rodata_A54);
        thisP->f1C = lbl_1_rodata_A54;
        thisP->f2C = 8;
    }
    thisP->f28 = 0;
    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    rec = thisP->mdl;
    id0 = (s16)(s32)rec->model;
    id1 = id0;
    id2 = id1;
    o = Hu3DModelObjPtrGet(id2, lbl_1_data_810[thisP->side]);
    fz = *(f32 *)((u8 *)o + 0x24);
    fy = *(f32 *)((u8 *)o + 0x20);
    fx = *(f32 *)((u8 *)o + 0x1C);
    v.x = fx;
    v.y = fy;
    v.z = fz;
    fn_1_8A00(field, thisP->side, &v);
    pos = lbl_1_data_818;
    thisP->pos = pos;
    return thisP;
}

extern Vec lbl_1_data_830;

void fn_1_140A4(M745SIDE *thisP, s32 v)
{
    Vec pos;

    thisP->f28 = thisP->f2C;
    thisP->f2C = v;
    thisP->f20 = lbl_1_rodata_A40.x;
    if (thisP->flag24 == 0) {
        fn_1_14210(thisP, thisP->f28, thisP->f2C);
        fn_1_1430C(thisP, thisP->f28, thisP->f2C, thisP->f1C);
    } else {
        fn_1_14210(thisP, thisP->f28, thisP->f2C);
        fn_1_1430C(thisP, thisP->f2C, thisP->f28, thisP->f1C);
    }
    pos = lbl_1_data_830;
    thisP->pos = pos;
}
void fn_1_F550(M745STM2 *thisP, s32 st);

static inline void M745PtmfSet(M745PTMF *dst, M745PTMF f)
{
    *dst = f;
}


/* fn_1_F11C <- m737DLL:fn_1_C5C8 */
/* Scene ctor: registers as bss_20, listens for events 0, 7, 8, 9, creates the round timer, the board and the two side objects. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" M745SCENE *fn_1_F11C(M745SCENE *self)
{
    s32 i;
    s32 j;
    u8 *s;
    M745TIMERHOLDER *t;
    M745BOARD *b;

    fn_1_261A4(&self->base, 0);
    s = (u8 *)&self->timer;
    if (s != 0) {
        s -= 0x10;
    }
    lbl_1_bss_20 = s;
    self->base.vtbl = (void **)&lbl_1_data_6D0;
    self->timeUp = 0;
    self->over = 0;
    self->rounds = 0;
    self->kind = -1;
    self->ended = 0;
    fn_1_254D4(&self->bcast, 0);
    M745_BIND_TO(fn_1_12948, &self->bcast, *(M745PTMF *)&lbl_1_data_580, 0)
    M745_BIND_TO(fn_1_12948, &self->bcast, *(M745PTMF *)&lbl_1_data_58C, 7)
    M745_BIND_TO(fn_1_12948, &self->bcast, *(M745PTMF *)&lbl_1_data_598, 8)
    M745_BIND_TO(fn_1_12948, &self->bcast, *(M745PTMF *)&lbl_1_data_5A4, 9)
    for (i = 0; i < 2; i++) {
        self->points[i] = 0;
    }
    t = (M745TIMERHOLDER *)OpNew(0x20);
    if (t != 0) {
        t = fn_1_12D24(t);
    }
    self->timer = t;
    b = (M745BOARD *)OpNew(0x40);
    if (b != 0) {
        b = fn_1_12F90(b);
    }
    self->board = b;
    for (j = 0; j < 2; j++) {
        M745SIDE *u = (M745SIDE *)OpNew(0x3C);

        if (u != 0) {
            u = fn_1_13B94(u, j);
        }
        self->units[j] = u;
    }
    fn_1_F550((M745STM2 *)self, 0);
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Scene dtor: resets the bss_20 scene pointer, drops the broadcaster and listener base, frees the scene when del > 0. */
M745SCENE *fn_1_F4C4(M745SCENE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)&lbl_1_data_6D0;
        fn_1_25568(&thisP->bcast, -1);
        if (&thisP->timer != 0) {
            lbl_1_bss_20 = 0;
        }
        fn_1_26280(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
void fn_1_1395C(struct M745Shot_s *thisP);
/* fn_1_10F78 <- m737DLL:fn_1_F438 family */
/* State 7: wait until both sides' items are ready, then stop the board and go to state 8. */
void fn_1_10F78(M745SCENE *thisP)
{
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;
    s32 base;
    s32 i;

    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    base = fn_1_8168(field) + 4;
    for (i = 0; i < 2; i++) {
        M745ITEM *a = fn_1_8334(field, i, base);
        M745ITEM *b;

        if (!a->ready) {
            return;
        }
        b = fn_1_8334(field, i, base + 0x10);
        if (!b->ready) {
            return;
        }
    }
    fn_1_1395C((struct M745Shot_s *)thisP->board);
    M745SceneSet(thisP, 8);
}

/* State 8: wait for the board and all players. */
void fn_1_11254(M745SCENE *thisP)
{
    M745VEC list;
    M745VEC *lp;
    s32 i;
    M745UNIT *p;
    M745BOARD *b = thisP->board;
    M745UNIT **pp;
    s32 n;
    M745VEC *l0;
    void *d1;
    void *d2;
    u8 r0 = b->ready;
    u8 ready = r0;
    s32 c0;
    M745UNIT **p0;

    if (ready) {
        l0 = &list;
        lp = l0;
        lp->unk0 = 0;
        lp->count = 0;
        lp->data = 0;
        fn_1_26DF0(2, (M745INTVEC *)&list);
        c0 = list.count;
        n = c0;
        for (i = 0; i < n; i++) {
            p0 = (M745UNIT **)list.data + i;
            pp = p0;
            p = *pp;
            if (p->active == 0) {
                if (list.data != 0) {
                    d1 = list.data;
                    OpDelete(d1);
                }
                return;
            }
        }
        M745SceneSet(thisP, 4);
        if (list.data != 0) {
            d2 = list.data;
            OpDelete(d2);
        }
    }
}
#pragma dont_inline reset

void fn_1_12EC4(M745TIMERHOLDER *timer);
u8 fn_1_348AC(MGTIMER **t);
void fn_1_139A8(M745BOARD *board);
void fn_1_12CD4(void **thisP, s32 idx, s32 n);
extern Vec lbl_1_data_7B8;

/* Dtor of the second board-like object: same shape as fn_1_13198 with the vtable at lbl_1_data_844. */
M745BOARD *fn_1_13E3C(M745BOARD *thisP, s16 del)
{
    M745MODELREC *rec;

    if (thisP != 0) {
        thisP->base.vtbl = (void **)&lbl_1_data_844;
        rec = thisP->rec;
        if (rec != 0) {
            if (rec != 0) {
                fn_1_2A1CC(rec, -1);
            }
            OpDelete(rec);
        }
        fn_1_26280(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Board anims for two rounds: anim banks 0 and 1 take a % 9 and a % 9 + 9, banks 2 and 3 take b % 9 and b % 9 + 9. */
#pragma dont_inline off
void fn_1_13278(M745BOARD *board, s32 a, s32 b)
{
    s32 tbl[4];
    s32 i;

    tbl[0] = a % 9;
    tbl[1] = a % 9 + 9;
    tbl[2] = b % 9;
    tbl[3] = b % 9 + 9;
    for (i = 0; i < 4; i++) {
        Hu3DAnimBankSet(board->anim[i], (u16)tbl[i]);
    }
}
#pragma dont_inline reset

/* Board dtor: sets the board vtable, frees the model record (killing its model), runs the base dtor and frees the
   board when del is positive. Returns the board. */
M745BOARD *fn_1_13198(M745BOARD *thisP, s16 del)
{
    M745MODELREC *rec;

    if (thisP != 0) {
        thisP->base.vtbl = (void **)&lbl_1_data_854;
        rec = thisP->rec;
        if (rec != 0) {
            if (rec != 0) {
                fn_1_2A1CC(rec, -1);
            }
            OpDelete(rec);
        }
        fn_1_26280(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Board init: clears the ready flag and the field value, takes the field value for this board (fn_1_8170) and steps
   the round counter, sets the two model rates, then sets the four anim banks from the rounds mod 9 and the start pos. */
void fn_1_1338C(M745BOARD *board)
{
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;
    Vec pos;
    s32 tbl[4];
    s32 i;
    s32 n;

    board->f28 = 0;
    board->f2C = -1;
    board->ready = 0;
    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    board->f2C = (s32)fn_1_8170(field, board->f20);
    board->f20++;
    fn_1_2A24C((M745MODELREC *)board->rec, 0x40000002);
    fn_1_2B370((M745MODELREC *)board->rec, lbl_1_rodata_A3C.x, 1);
    fn_1_2B0C8((M745MODELREC *)board->rec, lbl_1_rodata_A40.x);
    n = board->n24;
    tbl[0] = n % 9;
    tbl[1] = n % 9 + 9;
    tbl[2] = 1;
    tbl[3] = 0xa;
    for (i = 0; i < 4; i++) {
        Hu3DAnimBankSet(board->anim[i], (u16)tbl[i]);
    }
    pos = lbl_1_data_7B8;
    board->pos = pos;
}

/* Board reset and init: clears the ready flag and field value twice, then the same init as fn_1_1338C. */
void fn_1_139A8(M745BOARD *board)
{
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;
    Vec pos;
    s32 tbl[4];
    s32 i;
    s32 n;

    board->f28 = 0;
    board->f2C = -1;
    board->ready = 0;
    board->f28 = 0;
    board->f2C = -1;
    board->ready = 0;
    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    board->f2C = (s32)fn_1_8170(field, board->f20);
    board->f20++;
    fn_1_2A24C((M745MODELREC *)board->rec, 0x40000002);
    fn_1_2B370((M745MODELREC *)board->rec, lbl_1_rodata_A3C.x, 1);
    fn_1_2B0C8((M745MODELREC *)board->rec, lbl_1_rodata_A40.x);
    n = board->n24;
    tbl[0] = n % 9;
    tbl[1] = n % 9 + 9;
    tbl[2] = 1;
    tbl[3] = 0xa;
    for (i = 0; i < 4; i++) {
        Hu3DAnimBankSet(board->anim[i], (u16)tbl[i]);
    }
    pos = lbl_1_data_7B8;
    board->pos = pos;
}

extern f64 lbl_1_rodata_A20;
extern f32 lbl_1_rodata_A44;
extern f32 lbl_1_rodata_A48;
extern Vec lbl_1_data_7C4;

/* Board round tick: when the model motion ends (fn_1_2B518), moves the motion speed along the
 * rounds, sets the anim banks for the next rounds (fn_1_13278) and plays fn_1_18528(0x65b). After
 * round 9 it copies the stored count to n24. Once round 9 is reached the board is ready and takes
 * lbl_1_data_7C4 as its pos. */
#pragma dont_inline off
void fn_1_1350C(M745BOARD *board)
{
    f32 span;
    f32 t;
    Vec pos;

    if (fn_1_2B518((M745MODELREC *)board->rec) != 0) {
        fn_1_2B0C8((M745MODELREC *)board->rec, lbl_1_rodata_A40.x);
        span = lbl_1_rodata_A44;
        /* speed ramp over the nine rounds: up for rounds 0..4, down after */
        t = board->f28 < 5 ? ((f32)board->f28) / span : lbl_1_rodata_A48 - ((f32)board->f28) / span;
        fn_1_2B370((M745MODELREC *)board->rec, lbl_1_rodata_A3C.x + lbl_1_rodata_A48 * t, 1);
        board->f28++;
        if (board->f28 < 9) {
            fn_1_13278(board, board->f28 & 7, (board->f28 + 1) & 7);
        } else {
            fn_1_13278(board, board->f28 & 7, board->f2C);
            board->n24 = board->f2C;
        }
        fn_1_18528(0x65b);
    }
    if (board->f28 >= 9) {
        board->ready = 1;
        pos = lbl_1_data_7C4;
        board->pos = pos;
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_121F4 <- m737DLL:fn_1_F438 */
/* Event 7 (start): reset the score display, start the board and field, begin the first round. */
void fn_1_121F4(M745SCENE *thisP)
{
    void *score;
    M745FIELD *field;
    void *s0;
    void *s1;
    M745FIELD *f0;
    M745FIELD *f1;

    s0 = lbl_1_bss_18;
    s1 = s0;
    score = s1;
    fn_1_12CB4(score);
    fn_1_12CD4(score, 0, 0);
    fn_1_12CD4(score, 1, 0);
    fn_1_139A8(thisP->board);
    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    fn_1_82E4(field);
    M745SceneSet(thisP, 3);
}

/* State 6: board picks the next kind. */
void fn_1_124B4(M745SCENE *thisP)
{
    fn_1_12EC4(thisP->timer);
    M745SceneSet(thisP, 7);
}

/* State 5: next round (event 4), board and field reset. */
void fn_1_11A18(M745SCENE *thisP)
{
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;

    SeqLog(0, 4, 0.0f);
    fn_1_1338C(thisP->board);
    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    fn_1_82E4(field);
    M745SceneSet(thisP, 3);
}

/* fn_1_11CC8 <- m737DLL:fn_1_F438 family */
/* State 10: wait until every live item is ready and the board is ready, then mark the round over. */
void fn_1_11CC8(M745SCENE *thisP)
{
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;
    s32 i;
    s32 j;

    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 0x20; j++) {
            M745ITEM *it = fn_1_8334(field, i, j);

            if (!fn_1_8724(field, i, j) && !it->ready) {
                return;
            }
        }
    }
    {
        M745BOARD *b = thisP->board;
        u8 r0 = b->ready;
        u8 ready = r0;

        if (!ready) {
            return;
        }
    }
    thisP->ended = 1;
    M745SceneSet(thisP, 0);
}
#pragma dont_inline reset

typedef struct M745Panel_s {
    /* 0x00 */ u8 pad0[0x70];
    /* 0x70 */ s32 kind;
    /* 0x74 */ u8 pad74[0x18];
    /* 0x8C */ u8 hidden;
} M745PANEL;

extern M745DELEGATE lbl_1_data_948;
extern M745DELEGATE lbl_1_data_954;

/* Item release step: a live item is hidden (skip8C), marked stepping, its owner cell is updated in the field
   (fn_1_8710), and its busy delegate is set from lbl_1_data_948 or lbl_1_data_954 by the gate at +0x94. */
void fn_1_16928(M745ITEM *cell)
{
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;
    M745DELEGATE d;
    M745DELEGATE d2;

    if (cell->alive != 0) {
        cell->skip8C = 1;
        cell->stepping = 1;
        f0 = lbl_1_bss_4;
        f1 = f0;
        field = f1;
        fn_1_8710(field, cell->side, cell->owner, 0);
        if (cell->f94 == 0) {
            d = lbl_1_data_948;
            cell->busy = d;
        } else {
            d2 = lbl_1_data_954;
            cell->busy = d2;
        }
    }
}

#pragma dont_inline off
extern f32 lbl_1_rodata_984;
void fn_1_16B04(u8 *thisP);

/* Release pass for the current kind: items of the kind (or kind + 0x10) that are not skipped are released (fn_1_16B04),
   and so is every listed item whose centre z is not above lbl_1_rodata_984. The list is freed at the end. */
#pragma cplusplus on
extern "C" void fn_1_11568(void)
{
    M745ItemList list;

    fn_1_26DF0(3, (M745INTVEC *)&list);
    s32 n = list.size();
    M745FIELD *field = M745FieldGet();
    s32 kind = fn_1_8168(field) - 1;
    for (s32 i = 0; i < n; i++) {
        M745ITEM *item = list[i];

        if (!M745ItemSkip(item)) {
            if (kind == M745ItemOwnerRaw(item) || kind + 0x10 == M745ItemOwnerRaw(item)) {
                fn_1_16B04((u8 *)item);
            }
        }
    }
    for (s32 j = 0; j < n; j++) {
        M745ITEM *item = list[j];
        Vec c = M745ItemCenter(item);

        if (!(c.z > lbl_1_rodata_984)) {
            fn_1_16B04((u8 *)item);
        }
    }
}

/* The same release pass, reached from the scene state table. */
extern "C" void fn_1_12714(void)
{
    fn_1_11568();
}
#pragma cplusplus reset

/* State 4: flash the cells of the current kind. */
void fn_1_116EC(M745SCENE *thisP)
{
    M745VEC list;
    M745VEC *lp;
    s32 i;
    s32 kind;
    s32 n;
    M745FIELD *field;
    M745VEC *l0;
    void *d_;
    s32 c0;
    M745FIELD *f0;
    M745FIELD *f1;
    M745PANEL **p0;
    s32 k;
    s32 volatile k2;
    M745PANEL **pp;
    M745PANEL *cell;

    l0 = &list;
    lp = l0;
    lp->unk0 = 0;
    lp->count = 0;
    lp->data = 0;
    fn_1_26DF0(3, (M745INTVEC *)&list);
    c0 = list.count;
    n = c0;
    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    kind = fn_1_8168(field) - 1;
    for (i = 0; i < n; i++) {
        p0 = (M745PANEL **)list.data + i;
        pp = p0;
        cell = *pp;

        if (cell->hidden == 0) {
            k = cell->kind;

            if (kind == k || (k2 = cell->kind, kind + 0x10 == k2)) {
                fn_1_16928((M745ITEM *)cell);
            }
        }
    }
    M745SceneSet(thisP, 5);
    if (list.data != 0) {
        d_ = list.data;
        OpDelete(d_);
    }
}
#pragma dont_inline reset

typedef struct M745Int2_s {
    s32 v[2];
} M745INT2;

extern M745INT2 lbl_1_rodata_97C;
u8 fn_1_FF04(M745SCENE *thisP);

void fn_1_12E5C(M745TIMERHOLDER *thisP);
BOOL fn_1_12F6C(void *p);
void *fn_1_12F88(M745LISTOWNER *thisP);
void fn_1_16A2C(M745ITEM *thisP, s32 arg);
extern f32 lbl_1_rodata_978;

#pragma dont_inline off
/* State 1 (round start): once the board is ready, restart the timer if it is not running, take the new kind from
   the board, reset the sides, and for an old kind (not -1) reset the items of the old kind, then clear the won flags,
   set the round to -1 and go to state 2. */
#pragma cplusplus on
inline u8 M745BoardReadyRaw(M745BOARD *b) { return b->ready; }
inline u8 M745BoardReady(M745BOARD *b) { return M745BoardReadyRaw(b); }
inline s32 M745BoardKindRaw(M745BOARD *b) { return b->f2C; }
inline s32 M745BoardKind(M745BOARD *b) { return M745BoardKindRaw(b); }

extern "C" void fn_1_F7D4(M745SCENE *self)
{
    if (M745BoardReady(self->board) == 0) {
        return;
    }
    self->timeUp = 0;
    if ((s32)fn_1_12F88((M745LISTOWNER *)self->timer) != 2) {
        fn_1_12E5C(self->timer);
    }
    if (!(u8)fn_1_12F6C(self->timer)) {
        return;
    }
    M745FIELD *field = M745FieldGet();
    s32 oldKind = self->kind;

    self->kind = M745BoardKind(self->board);
    for (s32 j = 0; j < 2; j++) {
        fn_1_140A4((M745SIDE *)self->units[j], self->kind);
        fn_1_18528(0x65C);
    }
    if (oldKind != -1) {
        s32 kind = fn_1_8168(field) - 1;
        s32 par = kind & 1;
        M745ItemList list;

        fn_1_26DF0(3, (M745INTVEC *)&list);
        s32 n = list.size();
        for (s32 k = 0; k < n; k++) {
            M745ITEM *item = list[k];

            if (kind == M745ItemOwnerRaw(item) || kind + 0x10 == M745ItemOwnerRaw(item)) {
                fn_1_16A2C(item, par);
            }
        }
    }
    fn_1_8150(field, self->kind);
    fn_1_81E0(field);
    for (s32 i = 0; i < 2; i++) {
        self->won[i] = 0;
    }
    self->roundWin = -1;
    M745SceneSet(self, 2);
    SeqLog(0, 5, lbl_1_rodata_978);
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_FC18(M745SCENE *thisP)
{
    u8 done;
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;

    if (fn_1_12F44(thisP->timer)) {
        thisP->timeUp = 1;
    }
    done = fn_1_FF04(thisP);
    if (thisP->timeUp || done == 1) {
        fn_1_12EC4(thisP->timer);
        SeqLog(0, 6, 0.0f);
        M745SceneSet(thisP, 10);
        thisP->rounds++;
        f0 = lbl_1_bss_4;
        f1 = f0;
        field = f1;
        fn_1_8160(field, thisP->rounds);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Returns TRUE if decided. */
u8 fn_1_FF04(M745SCENE *thisP)
{
    u8 ret = 0;
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;
    M745INT2 n;
    s32 t;

    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    n = lbl_1_rodata_97C;
    for (t = 0; t < 2; t++) {
        n.v[t] = fn_1_8218(field, t);
    }
    if (n.v[0] >= 2 && n.v[1] >= 2) {
        thisP->roundWin = fn_1_2F138() & 1;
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
#pragma dont_inline reset


extern u8 lbl_1_data_144;
void *fn_1_12C38(void *p, s16 del);

#pragma dont_inline on
/* Deletes every model record in the vector and empties it. */
#pragma dont_inline reset

#pragma dont_inline on
/* pointer_to_unary_function<ANIMDATA *. */
typedef struct M745AnimFn_s {
    void (*fn)(ANIMDATA *);
} M745ANIMFN;
/* Resources dtor. */
M745RES *fn_1_410C(M745RES *thisP, s16 del)
{
    /* stack objects, highest slot first */
    M745ANIMFN ret;
    M745ANIMFN f;
    M745ANIMFN kill;
    void *volatile d3;
    ANIMDATA **volatile e1;
    ANIMDATA **volatile e2;
    ANIMDATA **volatile b1;
    ANIMDATA **volatile b2;
    ANIMDATA **first;
    M745ANIMFN *kp;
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
        thisP->vtbl = ((void **)&lbl_1_data_144);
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
        fn_1_6034(&thisP->v14);
        fn_1_6034(&thisP->v20);
        if (&thisP->p2C != 0) {
            fn_1_12C38(thisP->p2C, 1);
        }
        if (&thisP->v20 != 0) {
            if (&thisP->v20 != 0) {
                if (&thisP->v20 != 0) {
                    p1 = &thisP->v20.data;
                    if (*p1 != 0) {
                        q1 = &thisP->v20.data;
                        d1 = *q1;
                        OpDelete(d1);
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
                        OpDelete(d2);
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
                        OpDelete(d3);
                    }
                }
            }
        }
        fn_1_20C8C(thisP, 0);
        if (thisP != 0) {
            (*(M745RES **)&lbl_1_bss_14) = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

extern u8 lbl_1_data_190;
THREADOBJ *fn_1_31FB8(THREADOBJ *obj, s32 stackSize);
/* Resource holder setup (called from Game_ctor on the state holder at +0x34): records itself in bss_14, zeroes the
   anim and vector slots, loads two sprite anims (0x7B000E, 0x7B000F), pushes each into anims, then fn_1_20D78 twice. */
#pragma dont_inline off
/* Loads sprite data num and locks it. */
ANIMDATA *fn_1_3F34(s32 num)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(num, 0x10000000, HEAP_DATA));

    HuSprAnimLock(anim);
    return anim;
}

#pragma cplusplus on
inline void M745VecInitData(M745VEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}
inline void M745VecInit(M745VEC *v)
{
    M745VEC *base = v;

    M745VecInitData(base);
}
inline void **M745PtrEnd(M745VEC *v) { return M745PtrData(v) + v->count; }
inline void M745AnimPush(M745VEC *v, ANIMDATA *const &val)
{
    VecInsert((M745INTVEC *)v, (s32 *)M745PtrEnd(v), 1, (s32 *)&val);
}

extern "C" M745RES *fn_1_3F80(M745RES *self)
{
    lbl_1_bss_14 = self;
    fn_1_20C70(self);
    self->vtbl = &lbl_1_data_144;
    M745VecInit(&self->anims);
    M745VecInit(&self->v14);
    M745VecInit(&self->v20);
    self->p2C = 0;
    M745AnimPush(&self->anims, fn_1_3F34(0x7B000E));
    M745AnimPush(&self->anims, fn_1_3F34(0x7B000F));
    fn_1_20D78(self, 0);
    fn_1_20D78(self, 2);
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* Derived game object ctor: shell, thread wrapper at +0x30, 0x64 byte state holder. */
M745GAMEOBJ *Game_ctor(M745GAMEOBJ *thisP)
{
    void *p;
    void *obj;
    void *st;
    void *q;

    GameShell_ctor(&thisP->shell);
    fn_1_31FB8((THREADOBJ *)&thisP->thread, 0x10000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)&lbl_1_data_190;
    *(void **)thisP->thread = &lbl_1_data_190 + 0x18;
    obj = OpNew(0x64);
    if (obj != 0) {
        p = obj;
        fn_1_20544(p);
        fn_1_262EC((M745REG *)((u8 *)p + 4));
        fn_1_3F80((M745RES *)((u8 *)p + 0x34));
        q = p;
        obj = q;
    }
    st = obj;
    thisP->state = st;
    RandSeed(OSGetTick());
    fn_1_185A8(1, 0x30, 0x50, 1.2f);
    fn_1_18578(0x68, 0x7F, 3000.0f, 1.0f);
    return thisP;
}
#pragma dont_inline reset

THREADOBJ *fn_1_32034(THREADOBJ *obj, s16 del);
void fn_1_4308(M745RES *res);
void fn_1_434C(M745RES *res);
extern Vec lbl_1_rodata_298;
extern Vec lbl_1_rodata_2A4;
extern Vec lbl_1_rodata_2B0;
extern f32 lbl_1_rodata_2BC;
extern f32 lbl_1_rodata_2C0;
extern f32 lbl_1_rodata_2C4;
extern f32 lbl_1_rodata_2C8;
extern u8 lbl_1_data_138;

/* Two model records (ids 0x7B0000 and 0x7B0001) pushed to the res list, plus the shadow light setup. */
void fn_1_4390(M745RES *thisP)
{
    M745MODELREC *stage;
    M745MODELREC *col;
    M745MODELREC *t;
    M745MODELREC *u;
    s32 **pd1;
    s32 **pd2;
    s32 *pe1;
    s32 *pe2;
    Vec pos;
    Vec target;
    Vec up;

    Hu3DBGColorSet(0, 0, 0);
    t = OpNew(2);
    if (t != 0) {
        t = fn_1_29D68(t, 0x7B0000);
    }
    stage = t;
    u = OpNew(2);
    if (u != 0) {
        u = fn_1_29D68(u, 0x7B0001);
    }
    col = u;
    fn_1_2A6CC(stage, 0);
    fn_1_2A5A8(stage, 3);
    fn_1_2A214(stage, 0x40000001);
    fn_1_2A5E0(stage, 1);
    fn_1_2AD94(stage);
    fn_1_2AE2C(stage, ((char *)&lbl_1_data_138));
    fn_1_2A5A8(col, 7);
    pd1 = (s32 **)&thisP->v14.data;
    pe1 = *pd1 + thisP->v14.count;
    VecInsert((M745INTVEC *)&thisP->v14, pe1, 1, (s32 *)&stage);
    pd2 = (s32 **)&thisP->v14.data;
    pe2 = *pd2 + thisP->v14.count;
    VecInsert((M745INTVEC *)&thisP->v14, pe2, 1, (s32 *)&col);
    pos = lbl_1_rodata_298;
    target = lbl_1_rodata_2A4;
    up = lbl_1_rodata_2B0;
    Hu3DShadowMultiCreate(20.0f, 1.0f, 10000.0f, 1);
    Hu3DShadowMultiPosSet(&pos, &up, &target, 1);
    Hu3DShadowMultiColSet(0, 0, 0x40, 1);
    Hu3DShadowMultiTPLvlSet(0.5f, 1);
    Hu3DShadowMultiSizeSet(0x1E0, 1);
}
void fn_1_4638(M745RES *res);
void fn_1_45A0(M745RES *res);
void fn_1_50A4(M745RES *thisP);
struct M745Scene_s *fn_1_F11C(struct M745Scene_s *thisP);

#pragma dont_inline on
/* fn_1_61BC <- m737DLL:fn_1_5A74 */
/* Derived game object dtor. */
M745GAMEOBJ *fn_1_61BC(M745GAMEOBJ *thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)&lbl_1_data_190;
        *(void **)thisP->thread = &lbl_1_data_190 + 0x18;
        if (&thisP->state != 0) {
            holder = thisP->state;
            if (holder != 0) {
                fn_1_410C((M745RES *)(holder + 0x34), -1);
                fn_1_263FC((M745REG *)(holder + 4), -1);
                fn_1_20618(holder, -1);
                OpDelete(holder);
            }
        }
        fn_1_32034((THREADOBJ *)thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_6288 <- m737DLL:fn_1_5B40 */
/* Game setup (vtbl slot 3): builds everything off the resources object, then the scene. */
void fn_1_6288(M745GAMEOBJ *thisP)
{
    M745RES *r0 = lbl_1_bss_14;
    M745RES *r1 = r0;
    M745RES *res = r1;
    void *scene;

    fn_1_4308(res);
    fn_1_434C(res);
    fn_1_4390(res);
    fn_1_4638(res);
    fn_1_45A0(res);
    fn_1_509C(res);
    fn_1_50A0(res);
    fn_1_50A4(res);
    scene = OpNew(0x58);
    if (scene != 0) {
        scene = fn_1_F11C(scene);
    }
}
#pragma dont_inline reset

void fn_1_347E4(MGTIMER **t);
void fn_1_34814(MGTIMER **t);
s32 ThreadResume(THREADOBJ *obj, s32 arg);
extern M745DELEGATE lbl_1_data_904;
extern f32 lbl_1_data_110;

#pragma dont_inline on
void fn_1_12EC4(M745TIMERHOLDER *thisP)
{
    fn_1_34814((MGTIMER **)thisP);
    thisP->state = 3;
    thisP->count = 0;
}

void fn_1_12F04(M745TIMERHOLDER *thisP)
{
    fn_1_347E4((MGTIMER **)thisP);
    thisP->state = 2;
    thisP->count = 0;
}

void fn_1_3EF4(void)
{
    lbl_1_bss_10 = (1.0 / 60.0) * ((1.0 / 60.0) * lbl_1_data_110);
}

u8 fn_1_6894(void *game)
{
    u8 *p0 = lbl_1_bss_20;
    u8 *p1 = p0;
    u8 *p = p1;

    return p[0x21];
}

u8 fn_1_16170(void *thisP)
{
    return fn_1_1C4B4((M745DELEGATE *)((u8 *)thisP + 0xE4), &lbl_1_data_904) == 0;
}

void fn_1_6338(M745GAMEOBJ *thisP)
{
    ThreadResume((THREADOBJ *)&thisP->thread, 0);
    EngineUpdateA();
    EngineUpdateB();
}
#pragma dont_inline reset

/* Shot/projectile: active flag at +0x30, state delegate at +0x34. */
typedef struct M745Shot_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ s32 count;
    /* 0x2C */ u8 pad2C[4];
    /* 0x30 */ u8 active;
    /* 0x31 */ u8 pad31[3];
    /* 0x34 */ M745DELEGATE state;
} M745SHOT;

extern M745DELEGATE lbl_1_data_7D0;
extern M745DELEGATE lbl_1_data_7E8;
s32 fn_1_30B6C(void *thisP, s32 v);

#pragma dont_inline on
/* Starts the shot: active, flying state. */
void fn_1_13878(M745SHOT *thisP)
{
    M745DELEGATE d;

    thisP->active = 1;
    d = lbl_1_data_7D0;
    thisP->state = d;
}

/* Stops the shot: inactive, idle state. */
void fn_1_1395C(M745SHOT *thisP)
{
    M745DELEGATE d;

    thisP->active = 0;
    d = lbl_1_data_7E8;
    thisP->state = d;
}

/* Update: runs the per-frame delegate. */
void fn_1_1322C(register M745SHOT *thisP)
{
    if (fn_1_1C484(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x34
            bl fn_1_1C558
            nop
        }
    }
}

void fn_1_13ED0(register M745SHOT *thisP)
{
    if (fn_1_1C484((M745DELEGATE *)((u8 *)thisP + 0x30))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x30
            bl fn_1_1C558
            nop
        }
    }
}

/* Calls the bound member function of a functor with one argument. */
void fn_1_12A64(register M745FUNCTOR *fp, register void *ap)
{
    register M745FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl fn_1_1C558
        nop
    }
}

void fn_1_17168(register M745FUNCTOR *fp, register void *ap)
{
    register M745FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl fn_1_1C558
        nop
    }
}

void fn_1_2760(register M745FUNCTOR *fp, register void *ap)
{
    register M745FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl fn_1_1C558
        nop
    }
}

/* Set the filled marks of entry idx. */
void fn_1_12CD4(void **thisP, s32 idx, s32 n)
{
    void *m = thisP[idx];

    fn_1_30B6C(m, n);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Registers a member function listener (copied into a new functor) under event key. */
void fn_1_12948(M745BCAST *b, M745BOUND *bound, s32 key)
{
    M745FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M745FUNCTOR *f2 = f;
        M745FUNCTOR *f3;

        f2->vtbl = &lbl_1_data_100;
        f2->vtbl = &lbl_1_data_6E0;
        f2->bound.mfn = bound->mfn;
        f2->bound.obj = bound->obj;
        f3 = f2;
        f = f3;
    }
    fn_1_256A8(b, f, key);
}

void fn_1_1704C(M745BCAST *b, M745BOUND *bound, s32 key)
{
    M745FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M745FUNCTOR *f2 = f;
        M745FUNCTOR *f3;

        f2->vtbl = &lbl_1_data_100;
        f2->vtbl = &lbl_1_data_9AC;
        f2->bound.mfn = bound->mfn;
        f2->bound.obj = bound->obj;
        f3 = f2;
        f = f3;
    }
    fn_1_256A8(b, f, key);
}

#pragma dont_inline reset

struct M745CamObj_s;
void *fn_1_8C18(struct M745CamObj_s *self);
extern u8 lbl_1_data_314;

/* Pick-order object (size 0x1D8): a shuffled order of 8 slots, plus per-side tables. */
typedef struct M745Order_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ s32 cur; /* -1 until a pick is made */
    /* 0x14 */ s32 unk14;
    /* 0x18 */ M745INTVEC order; /* shuffled slot indices */
    /* 0x24 */ u8 pad24[0x10];
    /* 0x34 */ u8 flag34[4];
    /* 0x38 */ s32 a38[4];
    /* 0x48 */ u8 pad48[0x10];
    /* 0x58 */ s32 a58[4];
    /* 0x68 */ s32 a68[4];
    /* 0x78 */ s32 grid[2][0x20];
    /* 0x178 */ u8 mask[2][0x20];
    /* 0x198 */ u8 pad198[0x20];
    /* 0x1B8 */ s32 tail[2];
    /* 0x1C0 */ u8 pad1C0[0x18];
} M745ORDER;

/* Pick-order ctor: zeroes the tables, shuffles 0..7 with RandMod (Fisher-Yates), then pushes (flag + v) % 8 for each. */
#pragma dont_inline off
#pragma cplusplus on
/* The field as the original class saw it: the singleton base sits at +0x10, and registering the instance is the
   null-guarded downcast from it. */
struct M745FieldHead {
    u8 head[0x10];
};
struct M745FieldSingle {
    u8 tag[4];
};
struct M745FieldBases : M745FieldHead, M745FieldSingle { };

extern "C" M745FIELD *fn_1_7C20(M745FIELD *self)
{
    fn_1_261A4((M745OBJ *)self, 8);
    lbl_1_bss_4 = (M745FieldBases *)(M745FieldSingle *)((u8 *)self + 0x10);
    ((M745OBJ *)self)->vtbl = ((void **)&lbl_1_data_314);
    M745VecInit((M745VEC *)&self->vec18);
    self->wantKind = -1;
    self->ownerBase = 0;
    for (s32 i = 0; i < 4; i++) {
        self->flag34[i] = 0;
        self->playerSide[i] = 0;
        self->f58[i] = -1;
        self->playerTarget[i] = -1;
    }
    for (s32 k = 0; k < 2; k++) {
        for (s32 j = 0; j < 32; j++) {
            self->items[k][j] = 0;
            self->itemOn[k][j] = 1;
        }
    }
    for (s32 l = 0; l < 2; l++) {
        self->count[l] = 0;
    }
    {
        M745IntList order;

        for (s32 v = 0; v < 8; v++) {
            order.push_back(v);
        }
        M745IntShuffle(order.begin(), order.end());
        s32 off = 0;

        if (order[0] == 0) {
            off = 1;
        }
        for (s32 m = 0; m < 8; m++) {
            ((M745IntList *)&self->vec18)->push_back((off + order[m]) % 8);
        }
    }
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset
extern Vec lbl_1_rodata_760[];
extern f32 lbl_1_rodata_7C0;
extern f32 lbl_1_rodata_858;
extern f32 lbl_1_rodata_86C;
extern f32 lbl_1_rodata_88C;
extern f32 lbl_1_rodata_888;
extern f32 lbl_1_rodata_890;
extern f32 lbl_1_rodata_894;
extern f32 lbl_1_rodata_898;

/* Self version of fn_1_CF48's push: sets this unit's height from its distance to its side point, then pushes it
   out along the side offset when it is close to the band edge. */
void fn_1_CA78(M745UNIT *thisP)
{
    Vec dir;
    Vec d;
    Vec p;
    Vec t;
    f32 f30;
    f32 f31;

    dir = lbl_1_rodata_760[thisP->side];
    p = thisP->pos;
    p.y = lbl_1_rodata_7C0;
    PSVECSubtract(&p, &dir, &d);
    f30 = PSVECMag(&d);
    f31 = f30;
    if (f31 < lbl_1_rodata_888) {
        /* literal subtrahend and divisor, the multiplier read from rodata: the product is then computed
           quotient first (all-literal or all-label forms load the multiplier first) */
        thisP->pos.y = 50.0f - ((f31 - 120.0f) / 30.000002f) * lbl_1_rodata_890;
        if (f31 < lbl_1_rodata_86C) {
            thisP->pos.y = lbl_1_rodata_88C;
        }
    } else {
        thisP->pos.y = lbl_1_rodata_858;
    }
    if (!(d.z >= lbl_1_rodata_7C0)) {
        if (!(f31 < lbl_1_rodata_894)) {
            PSVECScale(&d, &d, ((lbl_1_rodata_894 - f31) / f31));
            PSVECScale(&d, &t, lbl_1_rodata_898);
            PSVECAdd(&t, &thisP->pos, &thisP->pos);
        }
    }
}
void fn_1_C6C0(M745UNIT *thisP);
struct M745CamObj_s;
void fn_1_9174(struct M745CamObj_s *thisP, f32 t);

#pragma dont_inline on
void fn_1_4308(M745RES *res)
{
    void *o = OpNew(0x74);

    if (o != 0) {
        o = fn_1_8C18(o);
    }
}

void fn_1_434C(M745RES *res)
{
    void *o = OpNew(0x1D8);

    if (o != 0) {
        o = fn_1_7C20(o);
    }
}

u8 fn_1_68D4(void *game)
{
    u8 *p0 = lbl_1_bss_20;
    u8 *p1 = p0;
    u8 *p = p1;

    if (p[0x3C] == 0) {
        return 0;
    }
    return 1;
}

void fn_1_7BAC(register M745FUNCTOR *fp, register void *ap)
{
    register M745FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl fn_1_1C558
        nop
    }
}

void fn_1_9368(register M745FUNCTOR *fp, register void *ap)
{
    register M745FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl fn_1_1C558
        nop
    }
}

void fn_1_F014(register M745FUNCTOR *fp, register void *ap)
{
    register M745FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl fn_1_1C558
        nop
    }
}

extern s32 lbl_1_bss_48;
extern s32 lbl_1_bss_4C;
extern s32 lbl_1_bss_50;
extern f32 lbl_1_bss_54;
extern f32 lbl_1_data_3E8;

/* fn_1_F060 <- m737DLL:fn_1_C50C */
/* Static init: frame constants and gravity per frame^2. */
void fn_1_F060(void)
{
    lbl_1_bss_48 = SecToFrames(2);
    lbl_1_bss_4C = fn_1_69B0(3.5);
    lbl_1_bss_50 = fn_1_69B0(3.5);
    lbl_1_bss_54 = 1.0 / 60.0 * (1.0 / 60.0 * lbl_1_data_3E8);
}

void fn_1_6F94(register void *thisP)
{
    if (fn_1_1C484((M745DELEGATE *)((u8 *)thisP + 0x48))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x48
            bl fn_1_1C558
            nop
        }
    }
}

void fn_1_8EFC(register void *thisP)
{
    if (fn_1_1C484((M745DELEGATE *)((u8 *)thisP + 0x68))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x68
            bl fn_1_1C558
            nop
        }
    }
}

void fn_1_F788(register void *thisP)
{
    if (fn_1_1C484((M745DELEGATE *)((u8 *)thisP + 0x48))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x48
            bl fn_1_1C558
            nop
        }
    }
}

extern M745DELEGATE lbl_1_data_7F4;
extern M745DELEGATE lbl_1_data_7DC;

void fn_1_13B40(M745SHOT *thisP)
{
    M745DELEGATE d;

    thisP->count = 0;
    thisP->active = 0;
    d = lbl_1_data_7F4;
    thisP->state = d;
}

extern M745DELEGATE lbl_1_data_960;
extern f32 lbl_1_rodata_AF4;

/* Item claim setup: when the gate fields pass, stores arg (xor side for side != 0), resets the model and installs busy. */
void fn_1_16A2C(M745ITEM *thisP, s32 arg)
{
    M745DELEGATE d;
    s32 v;

    if (!thisP->alive) {
        return;
    }
    if (!thisP->skip8C) {
        return;
    }
    if (!thisP->f94) {
        return;
    }
    if (thisP->side == 0) {
        v = arg;
    } else {
        v = arg ^ thisP->side;
    }
    thisP->fA4 = v;
    thisP->fA8 = lbl_1_rodata_AF4;
    fn_1_2ADFC((M745MODELREC *)&thisP->model);
    fn_1_2AD64((M745MODELREC *)&thisP->model);
    d = lbl_1_data_960;
    thisP->busy = d;
}

void fn_1_16B04(u8 *thisP)
{
    if (thisP[0xA0] != 0) {
        thisP[0xA0] = 0;
        fn_1_2A214((M745MODELREC *)(thisP + 0x10), 1);
    }
}

extern f32 lbl_1_rodata_840;
void fn_1_15A18(M745ITEM *it, u8 held, s32 side);
void fn_1_15A20(M745ITEM *it, u8 v, s32 side);
u8 fn_1_A9D8(struct M745Actor_s *thisP);

#pragma dont_inline off
/* Distance test: TRUE when the 3D distance from the unit's pos to the point v is under the radius lbl_1_rodata_840. */
static inline f32 M745A690Mag(Vec *v)
{
    return PSVECMag(v);
}

u8 fn_1_A690(M745UNIT *thisP, Vec *v)
{
    Vec d;
    Vec p;
    f32 dist;

    p = thisP->pos;
    p.y = v->y;
    PSVECSubtract(&thisP->pos, v, &d);
    dist = M745A690Mag(&d);
    if (M745A690Mag(&d) >= lbl_1_rodata_840) {
        return 0;
    }
    return 1;
}

#pragma cplusplus on
/* Claim scan: lists the items (fn_1_26DF0(3)), takes the first idle, free item within the radius of the unit and
   marks it for the player. A unit with mode60 == 1 claims it (holding, pressed, cell) and the scan returns 1;
   otherwise the item is released and the scan returns 0. */
extern "C" s32 fn_1_A754(M745UNIT *self)
{
    M745FIELD *field0 = M745FieldGet();
    M745ItemList list;

    fn_1_26DF0(3, (M745INTVEC *)&list);
    s32 n = list.size();
    for (s32 i = 0; i < n; i++) {
        M745ITEM *item = list[i];

        if (item->skip8C != 0) {
            continue;
        }
        Vec c = M745ItemCenter(item);
        if (M745ItemHeld(item) == 1) {
            continue;
        }
        if (!fn_1_16170(item)) {
            continue;
        }
        if (fn_1_A690(self, &c)) {
            M745FIELD *field = M745FieldGet();

            fn_1_82A4(field, self->player, i);
            if (self->mode60 == 1) {
                self->holding = M745ItemKindRaw(item);
                self->pressed = fn_1_A9D8((struct M745Actor_s *)self);
                fn_1_15A18(item, 1, self->side);
                fn_1_8248(field, self->player, (u8)self->pressed); // MATCH HACK
                self->cell = (struct M745Actor_s *)item;
                return 1;
            }
            fn_1_15A20(item, 1, self->side);
            break;
        }
    }
    return 0;
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_CF48(M745UNIT *thisP);
void fn_1_A64C(void *thisP);

extern f32 lbl_1_rodata_844;
extern f32 lbl_1_rodata_848;
extern f32 lbl_1_rodata_84C;
extern f32 lbl_1_rodata_850;
extern f32 lbl_1_rodata_854;
extern f32 lbl_1_rodata_7C4;
extern f32 lbl_1_rodata_7C8;
extern f64 lbl_1_rodata_7B8;
extern f64 lbl_1_rodata_7D0;
extern f64 lbl_1_rodata_7D8;
void fn_1_DD18(struct M745MotActor_s *thisP, u32 mot, u8 loop, f32 blend);

/* Unit AI step: turns the unit toward the stick heading and walks it (motion 0xB00001 / 0xB00002 by stick length,
   idle 0xB00000 otherwise); a pressed button (0x100 in btnDown) claims an item and enters state 7. */
#pragma dont_inline off
/* Heading of a ground vector, in degrees. */
static inline f32 M745VecYaw(Vec *v)
{
    return lbl_1_rodata_7D0 * atan2(v->x, v->z) / lbl_1_rodata_7D8;
}

/* Turn `from` a fraction of the way toward `to` (degrees, result in 0..360). */
static inline f32 M745AngleApproach(f32 from, f32 to)
{
    f32 delta;
    f32 turn;

    delta = fmod(to - from, lbl_1_rodata_7B8);
    if (delta < lbl_1_rodata_7C0) {
        delta += lbl_1_rodata_7C4;
    }
    if (delta > lbl_1_rodata_7C8) {
        delta -= lbl_1_rodata_7C4;
    }
    turn = fmod(from + lbl_1_rodata_854 * delta, lbl_1_rodata_7B8);
    if (turn < lbl_1_rodata_7C0) {
        turn += lbl_1_rodata_7C4;
    }
    return turn;
}

void fn_1_ACA0(M745UNIT *thisP)
{
    u32 btn;
    M745CTL *c0;
    M745CTL *ctl;
    Vec v;
    f32 len;
    f32 sc;
    f32 ang;
    u32 mot;

    c0 = thisP->ctl;
    ctl = c0;
    v.x = lbl_1_rodata_7C0;
    v.y = lbl_1_rodata_7C0;
    v.z = lbl_1_rodata_7C0;
    v.x = ctl->in.x;
    v.z = -ctl->in.y;
    btn = ctl->in.btnDown;
    len = ctl->in.len;
    sc = lbl_1_rodata_844;
    mot = 0xB00000;
    if (len > lbl_1_rodata_848) {
        if (len < lbl_1_rodata_84C) {
            mot = 0xB00001;
        } else {
            mot = 0xB00002;
        }
        fn_1_DD18((struct M745MotActor_s *)thisP, mot, 1, lbl_1_rodata_850);
        PSVECScale(&v, &v, sc * len);
        PSVECAdd(&thisP->pos, &v, &thisP->pos);
        ang = M745VecYaw(&v);
        thisP->rotY = M745AngleApproach(thisP->rotY, ang);
    } else {
        fn_1_DD18((struct M745MotActor_s *)thisP, mot, 1, lbl_1_rodata_850);
    }
    if (btn & 0x100) {
        thisP->mode60 = 1;
        fn_1_DD18((struct M745MotActor_s *)thisP, 0xAA002A, 0, lbl_1_rodata_850);
        fn_1_A754(thisP);
        M745_STM_INIT()
        thisP->delegate = lbl_1_data_4D0[7];
        thisP->state = 7;
    }
}
#pragma dont_inline reset

extern f32 lbl_1_rodata_89C;
extern f32 lbl_1_rodata_CD0;

/* Steps the item toward target by fraction t: moves pos, eases ease toward lbl_1_rodata_CD0, stores a48 in f48, then
   re-centres the item (pos plus the offset rotated by the model's rotation). */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_167B8(M745ITEM *self, Vec *target, f32 a48, f32 t)
{
    Vec d;

    self->stepping = 1;
    self->target.x = target->x;
    self->target.y = target->y;
    self->target.z = target->z;
    PSVECSubtract(&self->target, &self->pos, &d);
    PSVECScale(&d, &d, t);
    PSVECAdd(&self->pos, &d, &self->pos);
    self->ease = self->ease + (15.0f - self->ease) * t; /* literal, not the extern label: operand order */
    self->f48 = a48;
    fn_1_15208(self, &self->pos);
}
#pragma cplusplus reset
#pragma dont_inline reset

/* World point for a unit-relative offset: rotates offset about Y by the unit's rotY (scaled by lbl_1_rodata_89C),
   adds the unit's pos and keeps the height at or above lbl_1_rodata_840. */
void fn_1_CC3C(Vec *out, M745UNIT *unit, Vec *offset)
{
    Mtx m;
    Vec pos;
    Vec r;

    pos = unit->pos;
    PSMTXRotRad(m, 0x79, lbl_1_rodata_89C * unit->rotY);
    PSMTXMultVec(m, offset, &r);
    PSVECAdd(&pos, &r, &pos);
    if (pos.y < lbl_1_rodata_840) {
        pos.y = lbl_1_rodata_840;
    }
    *out = pos;
}

extern f32 lbl_1_rodata_AF0;
extern f32 lbl_1_rodata_AF4;
extern f32 lbl_1_rodata_AF8;
extern f32 lbl_1_bss_6C;
extern M745DELEGATE lbl_1_data_93C;

/* Throw: counts the frames until the item's height falls to lbl_1_rodata_AF4 under gravity lbl_1_bss_6C (starting
   vertical speed lbl_1_rodata_AF8), then sets the launch velocity so it covers goal - pos in that many frames. */
void fn_1_165E8(M745ITEM *thisP, Vec *goal)
{
    Vec vv;
    M745DELEGATE dl;
    Vec d;
    Vec tmp;
    f32 v;
    f32 prev;
    f32 scale;
    s32 count;

    thisP->goal.x = goal->x;
    thisP->goal.y = goal->y;
    thisP->goal.z = goal->z;
    v = lbl_1_rodata_AF8;
    tmp = thisP->pos;
    count = 0;
    while (tmp.y > lbl_1_rodata_AF4) {
        prev = v;
        v = v + (-lbl_1_bss_6C);
        prev = lbl_1_rodata_AF0 * (v + prev);
        tmp.y = tmp.y + prev;
        count++;
    }
    PSVECSubtract(&thisP->goal, &thisP->pos, &d);
    scale = lbl_1_rodata_AF8 / (f32)count;
    PSVECScale(&d, &d, scale);
    d.y = lbl_1_rodata_AF8;
    vv = d;
    thisP->vel.x = vv.x;
    thisP->vel.y = vv.y;
    thisP->vel.z = vv.z;
    dl = lbl_1_data_93C;
    thisP->busy = dl;
}

/* Radius test on the ground plane: TRUE when the distance from p (height dropped) to the unit's side point is under
   radius. */
u8 fn_1_C5CC(M745UNIT *thisP, Vec *p, f32 radius)
{
    Vec dir;
    Vec d;
    Vec q;
    f32 t;
    f32 dist;
    f32 m;

    dir = lbl_1_rodata_760[thisP->side];
    q = *p;
    q.y = lbl_1_rodata_7C0;
    PSVECSubtract(&q, &dir, &d);
    t = PSVECMag(&d);
    dist = t;
    m = PSVECMag(&d);
    if (m >= radius) {
        return 0;
    }
    return 1;
}

extern f32 lbl_1_rodata_858;
extern f32 lbl_1_rodata_85C;
void fn_1_82C4(M745FIELD *f, s32 i, s32 v);
BOOL CharMotionEndCheck(s16 charNo);
float CharMotionTimeGet(s16 charNo);

/* Motion state step: while the claim motion 0xAA002A plays, goes idle when it ends and, while a cell is held, steers
   that cell toward the unit and records its owner for the player; otherwise it switches the delegate to state 8 (cell
   held) or state 4 (no cell). */

void fn_1_161B0(void *thisP);

/* Unit setup: sets the char model and claim motion 0xAA002A, and when a cell is held throws it (fn_1_165E8) and clears
   the cell, records the owner for the player with no item (-1); then installs the delegate table and state 11. */
void fn_1_BFC4(M745UNIT *thisP)
{
    M745ITEM *cell;
    Vec *ap;
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;
    Vec wq;
    Vec at;
    Vec wp;

    fn_1_2A214(&thisP->model, 0x40000002);
    fn_1_1F20C(&thisP->model, 0xAA002A, lbl_1_rodata_850, lbl_1_rodata_7C0, 0x40000004);
    if (thisP->cell != 0) {
        cell = (M745ITEM *)thisP->cell;
        at = cell->spot;
        ap = &at;
        wq = *ap;
        fn_1_CC3C(&wp, thisP, &wq);
        fn_1_165E8((M745ITEM *)thisP->cell, &wp);
        fn_1_161B0(thisP->cell);
        thisP->cell = 0;
        f0 = lbl_1_bss_4;
        f1 = f0;
        field = f1;
        fn_1_82C4(field, thisP->player, -1);
    }
    M745_STM_INIT()
    thisP->delegate = lbl_1_data_4D0[11];
    thisP->state = 11;
}

void fn_1_161DC(M745ITEM *thisP, s32 volatile slot, u8 volatile claim);

/* Unit reset: clears the active flag, drops the held cell (releases its claim), sets the idle motion 0xB00000 when it
   is not already playing, then installs the delegate table and state 10. */
void fn_1_E4E4(M745UNIT *thisP)
{
    thisP->active = 0;
    if (thisP->cell != 0) {
        fn_1_161DC((M745ITEM *)thisP->cell, thisP->slot, 0);
        fn_1_161B0(thisP->cell);
        thisP->cell = 0;
    }
    if (thisP->mot != 0xB00000) {
        fn_1_2A214(&thisP->model, 0x40000002);
        fn_1_1F20C(&thisP->model, 0xB00000, lbl_1_rodata_850, lbl_1_rodata_7C0, 0x40000001);
        thisP->mot = 0xB00000;
    }
    M745_STM_INIT()
    thisP->delegate = lbl_1_data_4D0[10];
    thisP->state = 10;
}

/* Start positions (by slot) and the char motion key list of a unit. */
typedef struct M745StartPos_s {
    /* 0x00 */ Vec v[4];
} M745STARTPOS;

/* Unit placement: moves the unit to its start spot for slot, faces it along rodata 7C0, then installs delegate 1. */
void fn_1_E9F8(M745UNIT *thisP)
{
    M745STARTPOS spots = { {
        { -350.0f, 0.0f, 150.0f },
        { -150.0f, 0.0f, 150.0f },
        { 150.0f, 0.0f, 150.0f },
        { 350.0f, 0.0f, 150.0f },
    } };

    Vec *sp = &spots.v[thisP->slot];

    thisP->pos.x = sp->x;
    thisP->pos.y = sp->y;
    thisP->pos.z = sp->z;
    thisP->rotY = lbl_1_rodata_7C0;
    fn_1_2A454(&thisP->model, thisP->rotY);
    M745_STM_INIT()
    thisP->delegate = lbl_1_data_4D0[1];
    thisP->state = 1;
}

extern f32 lbl_1_rodata_860;
extern f32 lbl_1_rodata_864;
extern f32 lbl_1_rodata_868;

/* Carried-item step: moves the held cell (fn_1_167B8) to the hand point, runs the walk or idle motion from the stick
   (0xAA0089 idle, 0xAA008A / 0xAA008B by stick length) and turns rotY toward the stick heading. When the hand point is
   near the unit's centre, switches to state 9 with motion 0xAA007A; when it is not, a pressed 0x100 button calls
   fn_1_BFC4. */
#pragma dont_inline off
void fn_1_B748(M745UNIT *thisP)
{
    extern void fn_1_167B8(M745ITEM *thisP, Vec *target, f32 a48, f32 t); /* the item code is a later source file: calls */
    u32 btn;
    M745CTL *c0;
    M745CTL *ctl;
    M745ITEM *cell;
    Vec wq;
    Vec v;
    Vec wp;
    Vec at;
    Vec *ap;
    f32 len;
    f32 sc;
    f32 ang;
    u32 mot;

    c0 = thisP->ctl;
    ctl = c0;
    cell = (M745ITEM *)thisP->cell;
    at = cell->spot;
    ap = &at;
    fn_1_CC3C(&wp, thisP, ap);
    wq = wp;
    fn_1_167B8((M745ITEM *)thisP->cell, &wq, thisP->rotY, lbl_1_rodata_84C);
    v.x = lbl_1_rodata_7C0;
    v.y = lbl_1_rodata_7C0;
    v.z = lbl_1_rodata_7C0;
    v.x = ctl->in.x;
    v.z = -ctl->in.y;
    btn = ctl->in.btnDown;
    len = ctl->in.len;
    sc = lbl_1_rodata_860;
    mot = 0xAA0089;
    if (len > lbl_1_rodata_864) {
        if (len < lbl_1_rodata_84C) {
            mot = 0xAA008A;
        } else {
            mot = 0xAA008B;
        }
        fn_1_DD18((struct M745MotActor_s *)thisP, mot, 1, lbl_1_rodata_850);
        PSVECScale(&v, &v, sc * len);
        PSVECAdd(&thisP->pos, &v, &thisP->pos);
        ang = M745VecYaw(&v);
        thisP->rotY = M745AngleApproach(thisP->rotY, ang);
    } else {
        fn_1_DD18((struct M745MotActor_s *)thisP, mot, 1, lbl_1_rodata_850);
    }
    if (!fn_1_C5CC(thisP, &wq, lbl_1_rodata_868)) {
        if (btn & 0x100) {
            fn_1_BFC4(thisP);
        }
        return;
    } else if (fn_1_C5CC(thisP, &thisP->pos, lbl_1_rodata_86C)) {
        fn_1_DD18((struct M745MotActor_s *)thisP, 0xAA007A, 0, lbl_1_rodata_850);
        M745_STM_INIT()
        thisP->delegate = lbl_1_data_4D0[9];
        thisP->state = 9;
    }
}
#pragma dont_inline reset

void fn_1_DC40(M745UNIT *thisP);

/* Claim motion ends: when the char motion has finished, plays the idle motion 0xB00000, releases the panel (fn_1_DC40),
   resets the controller, clears the holding slot and the claim flags and installs delegate state 4. */
#pragma cplusplus on
extern "C" void fn_1_BCF8(M745UNIT *self)
{
    M745CTL *ctl;

    if (CharMotionEndCheck(*(s16 *)((u8 *)self + 0x28))) {
        fn_1_DD18((struct M745MotActor_s *)self, 0xB00000, 1, lbl_1_rodata_850);
        fn_1_DC40(self);
        ctl = self->ctl;
        ((M745VObj *)ctl)->v10();
        self->holding = -1;
        self->pressed = 0;
        self->active = 1;
        self->mode60 = 0;
        M745_STM_INIT()
        self->delegate = lbl_1_data_4D0[4];
        self->state = 4;
    }
}
#pragma cplusplus reset

/* Claim motion ends (variant): when the char motion has finished, attaches model attribute 0x40000004 to the unit's model
   and plays the idle motion 0xB00000. Then resets the controller, clears the holding slot and the claim flags and
   installs delegate state 4. */
#pragma cplusplus on
extern "C" void fn_1_C2F8(M745UNIT *self)
{
    M745CTL *ctl;

    if (CharMotionEndCheck(*(s16 *)((u8 *)self + 0x28))) {
        fn_1_2A24C(&self->model, 0x40000004);
        fn_1_DD18((struct M745MotActor_s *)self, 0xB00000, 1, lbl_1_rodata_850);
    }
    self->holding = -1;
    self->pressed = 0;
    self->active = 1;
    self->mode60 = 0;
    ctl = self->ctl;
    ((M745VObj *)ctl)->v10();
    M745_STM_INIT()
    self->delegate = lbl_1_data_4D0[4];
    self->state = 4;
}
#pragma cplusplus reset

/* Idle wait: when the char motion has finished, plays the idle motion 0xB00000 and installs delegate state 1. */
void fn_1_D9BC(M745UNIT *thisP)
{
    if (CharMotionEndCheck(*(s16 *)((u8 *)thisP + 0x28))) {
        fn_1_DD18((struct M745MotActor_s *)thisP, 0xB00000, 1, lbl_1_rodata_850);
        M745_STM_INIT()
        thisP->delegate = lbl_1_data_4D0[1];
        thisP->state = 1;
    }
}

/* Unit reset: clears the player's field entry, marks the unit as not holding (-1), clears the claim flags, clears the
   player's item slot (fn_1_82C4 with -1) and installs delegate state 4. */
void fn_1_E220(M745UNIT *thisP)
{
    M745FIELD *f0;
    M745FIELD *f1;
    M745FIELD *field;

    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    fn_1_8248(field, thisP->player, 0);
    thisP->holding = -1;
    thisP->pressed = 0;
    thisP->active = 1;
    thisP->mode60 = 0;
    fn_1_82C4(field, thisP->player, -1);
    M745_STM_INIT()
    thisP->delegate = lbl_1_data_4D0[4];
    thisP->state = 4;
}

/* Per-frame unit update: polls the controller, runs the delegate if set, then pushes and places the model. */
void fn_1_A5BC(register M745UNIT *thisP)
{
    M745CTL *ctl;
    M745CTL *c;

    c = thisP->ctl;
    ctl = c;
    fn_1_0(ctl);
    if (fn_1_1C484(&thisP->delegate)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x78
            bl fn_1_1C558
            nop
        }
    }
    fn_1_CF48(thisP);
    fn_1_A64C(thisP);
    fn_1_2A334((M745MODELREC *)((u8 *)thisP + 0x14), &thisP->pos);
    fn_1_2A454((M745MODELREC *)((u8 *)thisP + 0x14), thisP->rotY);
}

void fn_1_A64C(void *thisP)
{
    fn_1_CA78(thisP);
    fn_1_C6C0(thisP);
    fn_1_2A334((M745MODELREC *)((u8 *)thisP + 0x14), (Vec *)((u8 *)thisP + 0x34));
}

void fn_1_9070(void *thisP)
{
    fn_1_9174(thisP, 1.0f);
    fn_1_1D22C((M745CAMENT *)((u8 *)thisP + 0x10), 1);
}

/* Camera object: object header (vtable at 0x8), a camera entry, the motion camera id, a broadcaster and a Vec. */
typedef struct M745CamObj_s {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 pad0C[0x4];
    /* 0x10 */ M745CAMENT cam;
    /* 0x4C */ u8 pad4C[0x10];
    /* 0x5C */ s16 cameraModel;
    /* 0x5E */ u8 pad5E[0x2];
    /* 0x60 */ M745BCAST bcast;
    /* 0x68 */ Vec v68;
} M745CAMOBJ;

void fn_1_924C(M745BCAST *b, M745BOUND *bound, s32 key);
extern f32 lbl_1_rodata_610;
extern f32 lbl_1_rodata_614;
extern f32 lbl_1_rodata_618;
extern f32 lbl_1_rodata_61C;
extern u8 lbl_1_data_380;
extern u8 lbl_1_data_38C;
extern u8 lbl_1_data_3B0;

/* Camera object ctor: camera 1 setup, motion camera, cam entry from Hu3DCamera[0], and the bound broadcaster. */
#pragma dont_inline off
#pragma cplusplus on
/* Camera entry with field-wise vector assignment (C++ view of M745CAMENT). */
struct M745CamVec {
    f32 x;
    f32 y;
    f32 z;
    M745CamVec &operator=(const M745CamVec &o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
    M745CamVec &operator=(const Vec &o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
};
struct M745CamEntC {
    /* 0x00 */ M745CamVec a;
    /* 0x0C */ M745CamVec b;
    /* 0x18 */ M745CamVec c;
    /* 0x24 */ M745CamVec d;
    /* 0x30 */ M745CamVec e;
};
/* Takes position, up and target from a camera; the current values start at the goals. */
inline void M745CamEntInit(HU3D_CAMERA *cam, M745CamEntC *ent)
{
    ent->a = ent->d = cam->pos;
    ent->b = cam->up;
    ent->c = ent->e = cam->target;
}

extern "C" void *fn_1_8C18(M745CAMOBJ *self)
{
    fn_1_261A4((struct M745Obj_s *)self, 8);
    self->vtbl = &lbl_1_data_3B0;
    fn_1_254D4(&self->bcast, 0);
    Hu3DCameraCreate(1);
    Hu3DCameraViewportSet(1, lbl_1_rodata_610, lbl_1_rodata_610, lbl_1_rodata_614, lbl_1_rodata_618,
                          lbl_1_rodata_610, lbl_1_rodata_61C);
    Hu3DCameraScissorSet(1, 0, 0, 0x280, 0x1E0);
    s16 motion = Hu3DMotionCreate(HuDataSelHeapReadNum(0x7B0002, 0x10000000, HEAP_DATA));
    self->cameraModel = Hu3DModelCameraCreate(motion, 1);
    Hu3DCameraMotionStart(self->cameraModel, 1);
    fn_1_1D074(&self->cam);
    {
        HU3D_CAMERA *cam = &Hu3DCamera[0];
        M745CamEntC *ent = (M745CamEntC *)&self->cam;

        M745CamEntInit(cam, ent);
    }
    fn_1_1D22C(&self->cam, 1);
    M745_BIND_TO(fn_1_924C, &self->bcast, *(M745PTMF *)&lbl_1_data_380, 9)
    Vec v = *(Vec *)&lbl_1_data_38C;
    self->v68 = v;
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Move position and target a fraction t toward their goals. */
void fn_1_9174(M745CAMOBJ *thisP, f32 t)
{
    M745CAMENT *e = (M745CAMENT *)&thisP->cam;
    Vec *a = &e->a;
    Vec *c = &e->c;

    a->x += t * (e->d.x - a->x);
    a->y += t * (e->d.y - a->y);
    a->z += t * (e->d.z - a->z);
    c->x += t * (e->e.x - c->x);
    c->y += t * (e->e.y - c->y);
    c->z += t * (e->e.z - c->z);
}

/* Controller factory: COM players get the AI pad at their difficulty, humans the real pad. */
#pragma push
#pragma dont_inline off
#pragma cplusplus on
/* C++ views of the two controllers for the new-expressions (ctors fn_1_330 and fn_1_80). */
struct M745ComC {
    u8 body[0xA0];
    M745ComC(M745UNIT *owner, s32 level);
};
struct M745PadCtlC {
    u8 body[0x20];
    M745PadCtlC(M745UNIT *owner);
};
extern "C" void *fn_1_9988(M745UNIT *owner, s32 player)
{
    if (GwPlayerConf[player].iscom != 0) {
        return new M745ComC(owner, GwPlayerConf[player].dif);
    } else {
        return new M745PadCtlC(owner);
    }
}
#pragma cplusplus reset
#pragma pop

extern void *lbl_1_data_560[];
typedef struct M745MotKeys_s {
    /* 0x00 */ u32 key[12];
} M745MOTKEYS;

extern M745STARTPOS lbl_1_rodata_7E0;
extern M745MOTKEYS lbl_1_rodata_810;
extern M745PTMF lbl_1_data_3EC;
extern M745PTMF lbl_1_data_3F8;
extern M745PTMF lbl_1_data_404;
extern M745PTMF lbl_1_data_410;
extern M745PTMF lbl_1_data_41C;
extern M745PTMF lbl_1_data_428;
extern M745PTMF lbl_1_data_434;

void fn_1_EEF8(M745BCAST *b, M745BOUND *bound, s32 key);

static inline void M745BoundSetObj(M745BOUND *b, void *obj)
{
    b->obj = obj;
}

/* Unit ctor: char, side/slot from the order list, event listeners, controller, model and start position. */
#pragma dont_inline off
#pragma cplusplus on
/* Owning-pointer reset: replaces the unit's controller, destroying the old one. */
inline void M745CtlReset(M745CTL **slot, M745CTL *c)
{
    if (*slot != c) {
        M745CTL *old = *slot;

        if (old != 0) {
            old = (M745CTL *)((M745VObj *)old)->vdtor(1);
        }
        *slot = c;
    }
}
/* The unit as the original class saw it: the model record is its second base, at +0x14, so
 * passing the unit as a model record is a null-guarded upcast. */
struct M745UnitHead {
    u8 head[0x14];
};
struct M745UnitRec {
    s16 model;
};
struct M745UnitC : M745UnitHead, M745UnitRec { };

extern "C" M745UNIT *fn_1_9A50(M745UNIT *self, s32 pno, s32 *order)
{
    M745STARTPOS start;
    s32 slot;
    M745FIELD *volatile f0;
    M745FIELD *volatile f1;
    M745FIELD *field;
    Vec *sp;
    M745MOTKEYS keys;

    fn_1_261A4(&self->base, 2);
    fn_1_2DC04(&self->chr, pno, 1);
    self->base.vtbl = lbl_1_data_560;
    self->charNo = GwPlayerConf[pno].charNo;
    self->player = pno;
    self->ctl = 0;
    self->f50 = 0;
    self->stuck = 0;
    self->active = 1;
    self->pressed = 0;
    self->holding = -1;
    self->mode60 = 0;
    self->cell = 0;
    fn_1_254D4(&self->bcast, 0);
    self->mot = -1;
    start = lbl_1_rodata_7E0;
    for (slot = 0; slot < 4; slot++) {
        if (pno == order[slot]) {
            break;
        }
    }
    self->slot = slot;
    if (slot < 2) {
        self->side = 0;
    } else {
        self->side = 1;
    }
    f0 = (M745FIELD *)lbl_1_bss_4;
    f1 = f0;
    field = f1;
    fn_1_8264(field, pno, self->side);
    fn_1_8284(field, pno, self->slot);
    sp = &start.v[self->slot];
    self->pos.x = sp->x;
    self->pos.y = sp->y;
    self->pos.z = sp->z;
    M745_BIND(&self->bcast, lbl_1_data_3EC, 2)
    M745_BIND(&self->bcast, lbl_1_data_3F8, 4)
    M745_BIND(&self->bcast, lbl_1_data_404, 5)
    M745_BIND(&self->bcast, lbl_1_data_410, 6)
    M745_BIND(&self->bcast, lbl_1_data_41C, 8)
    M745_BIND(&self->bcast, lbl_1_data_428, 9)
    M745_BIND(&self->bcast, lbl_1_data_434, 10)
    M745CtlReset(&self->ctl, (M745CTL *)fn_1_9988(self, pno));
    keys = lbl_1_rodata_810;
    if (self->charNo == 6) {
        keys.key[9] = 0xAA003F;
    }
    fn_1_1F084((CHAR *)&self->model, keys.key, 12);
    fn_1_2A5A8(&self->model, 4);
    fn_1_2A5E0(&self->model, 1);
    CharEffectLayerSet(6);
    CharModelVoiceFlagSet(self->charNo, 1);
    self->rotY = lbl_1_rodata_7C0;
    self->f40 = lbl_1_rodata_7C0;
    self->f44 = lbl_1_rodata_7C0;
    self->f48 = lbl_1_rodata_7C0;
    fn_1_2A334(&self->model, &self->pos);
    fn_1_2A454(&self->model, self->rotY);
    fn_1_DD18((struct M745MotActor_s *)self, 0xB00000, 1, lbl_1_rodata_7C0);
    fn_1_A384((M745STM *)self, 1);
    Hu3DModelShadowSet(M745RecModelId((M745MODELREC *)(M745UnitRec *)(M745UnitC *)self));
    fn_1_8228(field, self->player, (s32)self);
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset


/* Actor playing char motions: model record at +0x14, current motion at +0x88. */
typedef struct M745MotActor_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ u8 rec[0x74]; /* M745MODELREC */
    /* 0x88 */ u32 mot;
} M745MOTACTOR;
void fn_1_B1A4(M745UNIT *thisP)
{
    M745ITEM *cell;
    M745ITEM *cell2;
    M745FIELD *field;
    Vec *ap;
    M745FIELD *f0;
    M745FIELD *f1;
    s32 own;
    s32 owner;
    Vec wq;
    Vec wp;
    Vec at;

    if (thisP->mot == 0xAA002A) {
        if (CharMotionEndCheck(*(s16 *)((u8 *)thisP + 0x28))) {
            fn_1_DD18((struct M745MotActor_s *)thisP, 0xB00000, 1, lbl_1_rodata_850);
        }
        if (thisP->cell != 0) {
            if (CharMotionTimeGet(*(s16 *)((u8 *)thisP + 0x28)) > lbl_1_rodata_858) {
                cell = (M745ITEM *)thisP->cell;
                at = cell->spot;
                ap = &at;
                fn_1_CC3C(&wp, thisP, ap);
                wq = wp;
                fn_1_167B8((M745ITEM *)thisP->cell, &wq, thisP->rotY, lbl_1_rodata_85C);
            }
            f0 = lbl_1_bss_4;
            f1 = f0;
            field = f1;
            cell2 = (M745ITEM *)thisP->cell;
            own = cell2->owner;
            owner = own;
            fn_1_82C4(field, thisP->player, owner);
        }
        return;
    } else {
        if (thisP->cell != 0) {
            M745_STM_INIT()
            thisP->delegate = lbl_1_data_4D0[8];
            thisP->state = 8;
            thisP->active = 0;
        } else {
            M745_STM_INIT()
            thisP->delegate = lbl_1_data_4D0[4];
            thisP->state = 4;
        }
    }
}

/* Play a char motion unless it is already playing. */
void fn_1_DD18(M745MOTACTOR *thisP, u32 mot, u8 loop, f32 blend)
{
    if (thisP->mot != mot) {
        fn_1_2A214((M745MODELREC *)&thisP->rec, 0x40000002);
        fn_1_1F20C(&thisP->rec, mot, blend, 0.0f, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

extern void *lbl_1_data_560[];

/* Player slot object: char at +0x10, controller at +0x30, broadcaster at +0x70. */
typedef struct M745ChrSlot_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ u8 player[0x20];
    /* 0x30 */ M745VTBLOBJ *ctrl;
    /* 0x34 */ u8 pad34[0x3C];
    /* 0x70 */ M745BCAST reg;
} M745CHRSLOT;

/* Player slot object dtor. */
#pragma dont_inline reset

/* Actor with a motion model at +0x10 and a state delegate at +0x48. */
typedef struct M745Mover_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u8 model[0x28]; /* M745MOTMODEL */
    /* 0x38 */ s32 motKey;
    /* 0x3C */ u8 pad3C[4];
    /* 0x40 */ f32 timer;
    /* 0x44 */ u8 flag44;
    /* 0x45 */ u8 pad45[3];
    /* 0x48 */ M745DELEGATE state;
} M745MOVER;

extern M745DELEGATE lbl_1_data_208;
extern M745DELEGATE lbl_1_data_214;
extern M745DELEGATE lbl_1_data_220;

#pragma dont_inline on
/* Waits 30 ticks, then plays motion 0x7B0009 and hands over to the next state. */
void fn_1_6FE8(M745MOVER *thisP)
{
    thisP->timer += 0.26f;
    if (!(thisP->timer < 30.0f)) {
        if (thisP->motKey != 0x7B0009) {
            fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B0009, 8.0f, 0.0f, 0x40000001);
            thisP->motKey = 0x7B0009;
        }
        {
            M745DELEGATE d = lbl_1_data_208;

            thisP->state = d;
        }
    }
}

void fn_1_70C4(M745MOVER *thisP)
{
    thisP->timer += 1.0f;
    if (!(thisP->timer < 102.0f)) {
        if (thisP->motKey != 0x7B0009) {
            fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B0009, 8.0f, 0.0f, 0x40000001);
            thisP->motKey = 0x7B0009;
        }
        {
            M745DELEGATE d = lbl_1_data_214;

            thisP->state = d;
        }
    }
}

void fn_1_71A0(M745MOVER *thisP)
{
    thisP->timer += 1.0f;
    if (!(thisP->timer < 72.0f)) {
        if (thisP->motKey != 0x7B0009) {
            fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B0009, 8.0f, 0.0f, 0x40000001);
            thisP->motKey = 0x7B0009;
        }
        {
            M745DELEGATE d = lbl_1_data_220;

            thisP->state = d;
        }
    }
}
#pragma dont_inline reset

/* Field object (engine object with a vector at +0x18); clears the global field pointer. */
typedef struct M745FieldObj_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ u8 f10[8];
    /* 0x18 */ M745VEC v18;
} M745FIELDOBJ;

extern u8 lbl_1_data_314;

#pragma dont_inline on
M745FIELDOBJ *fn_1_8070(M745FIELDOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)&lbl_1_data_314;
        if (&thisP->v18 != 0) {
            if (&thisP->v18 != 0) {
                if (&thisP->v18 != 0) {
                    void **p = &thisP->v18.data;

                    if (*p != 0) {
                        void **q = &thisP->v18.data;
                        void *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&thisP->f10 != 0) {
            lbl_1_bss_4 = 0;
        }
        fn_1_26280(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

extern M745DELEGATE lbl_1_data_274;
extern M745DELEGATE lbl_1_data_280;
extern M745DELEGATE lbl_1_data_298;
extern M745DELEGATE lbl_1_data_28C;
extern M745DELEGATE lbl_1_data_2A4;

#pragma dont_inline on
void fn_1_771C(M745MOVER *thisP)
{
    if (thisP->motKey != 0x7B000C) {
        fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B000C, 8.0f, 0.0f, 0x40000001);
        thisP->motKey = 0x7B000C;
    }
    {
        M745DELEGATE d = lbl_1_data_274;

        thisP->state = d;
    }
}

void fn_1_77C8(M745MOVER *thisP)
{
    if (thisP->motKey != 0x7B0009) {
        fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B0009, 8.0f, 0.0f, 0x40000001);
        thisP->motKey = 0x7B0009;
    }
    {
        M745DELEGATE d = lbl_1_data_280;

        thisP->state = d;
    }
}

void fn_1_79D4(M745MOVER *thisP)
{
    thisP->timer = 0.0f;
    if (thisP->motKey != 0x7B000C) {
        fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B000C, 8.0f, 0.0f, 0x40000001);
        thisP->motKey = 0x7B000C;
    }
    {
        M745DELEGATE d = lbl_1_data_2A4;

        thisP->state = d;
    }
}

void fn_1_7920(M745MOVER *thisP)
{
    thisP->flag44 = 0;
    if (thisP->motKey != 0x7B000A) {
        fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B000A, 8.0f, 0.0f, 0x40000001);
        thisP->motKey = 0x7B000A;
    }
    {
        M745DELEGATE d = lbl_1_data_298;

        thisP->state = d;
    }
}

void fn_1_7A90(M745BCAST *b, M745BOUND *bound, s32 key)
{
    M745FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M745FUNCTOR *f2 = f;
        M745FUNCTOR *f3;

        f2->vtbl = &lbl_1_data_100;
        f2->vtbl = &lbl_1_data_2C0;
        f2->bound.mfn = bound->mfn;
        f2->bound.obj = bound->obj;
        f3 = f2;
        f = f3;
    }
    fn_1_256A8(b, f, key);
}

/* Adds a functor (member function bound to an object) to a broadcaster under key. */
void fn_1_EEF8(M745BCAST *b, M745BOUND *bound, s32 key)
{
    M745FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M745FUNCTOR *f2 = f;
        M745FUNCTOR *f3;

        f2->vtbl = &lbl_1_data_100;
        f2->vtbl = &lbl_1_data_570;
        f2->bound.mfn = bound->mfn;
        f2->bound.obj = bound->obj;
        f3 = f2;
        f = f3;
    }
    fn_1_256A8(b, f, key);
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_95A4(void)
{
    HU3D_CAMERA *cam = Hu3DCamera;
    static const GXColor color = { 0xFF, 0xFF, 0xFF, 0x00 };

    GXSetFog(GX_FOG_PERSP_EXP, 2000.0f, 6000.0f, cam->near, cam->far, color);
}

void fn_1_9630(void)
{
    static const GXColor color = { 0, 0, 0, 0 };

    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, color);
}

void fn_1_7874(M745MOVER *thisP)
{
    if (thisP->motKey != 0x7B0009) {
        fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B0009, 8.0f, 0.0f, 0x40000001);
        thisP->motKey = 0x7B0009;
    }
    {
        M745DELEGATE d = lbl_1_data_28C;

        thisP->state = d;
    }
}

void fn_1_924C(M745BCAST *b, M745BOUND *bound, s32 key)
{
    M745FUNCTOR *f = OpNew(0x14);

    if (f != 0) {
        M745FUNCTOR *f2 = f;
        M745FUNCTOR *f3;

        f2->vtbl = &lbl_1_data_100;
        f2->vtbl = &lbl_1_data_3C0;
        f2->bound.mfn = bound->mfn;
        f2->bound.obj = bound->obj;
        f3 = f2;
        f = f3;
    }
    fn_1_256A8(b, f, key);
}
#pragma dont_inline reset

/* Engine object holding a model record at +0x10. */
typedef struct M745ModelObj_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ M745MODELREC rec;
    /* 0x12 */ s16 f12; /* model id of the first record in the resource list (fn_1_93B4) */
} M745MODELOBJ;

/* Engine object with a motion model at +0x10 and two broadcasters. Fields from +0x20 to +0x48 lie inside the
   model view (fn_1_2B908 / fn_1_2BC84 use it as M745MODEL2 / M745MOTMODEL); their meaning here is provisional. */
typedef struct M745MotObj_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ u8 model[0x10]; /* M745MODEL2 / M745MOTMODEL view */
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 motKey; /* -1 until set to 0x7B0009 */
    /* 0x3C */ f32 f3C;
    /* 0x40 */ f32 f40; /* reset to 0.0 by the result reaction (fn_1_727C) */
    /* 0x44 */ u8 f44;
    /* 0x45 */ u8 pad45[0x3];
    /* 0x48 */ Vec v48;
    /* 0x54 */ M745BCAST bc54;
    /* 0x5C */ M745BCAST bc5C;
} M745MOTOBJ;

/* Holder of the 0x64 byte state object (dispatcher, registry at +4, resources at +0x34). */
typedef struct M745StateHolder_s {
    /* 0x00 */ u8 *obj;
} M745STATEHOLDER;

extern u8 lbl_1_data_3D8;
extern u8 lbl_1_data_2B0;
extern f32 lbl_1_rodata_6B8;
extern f32 lbl_1_rodata_6BC;
extern f32 lbl_1_rodata_6C0;

/* Scene ctor: model 0x7B000D, fog, and the two layer hooks. */
#pragma dont_inline off
#pragma cplusplus on
inline M745MODELREC *M745RecFront(M745MODELREC **first) { return *first; }

extern "C" M745MODELOBJ *fn_1_93B4(M745MODELOBJ *self)
{
    M745RES *res;
    M745RES *r0;
    M745RES *r1;
    M745MODELREC *first;
    void **pd;
    void *d0;
    M745MODELREC **e0;

    fn_1_261A4((struct M745Obj_s *)self, 1);
    fn_1_29D68(&self->rec, 0x7B000D);
    self->base.vtbl = (void **)&lbl_1_data_3D8;
    fn_1_2A5A8(&self->rec, 1);
    fn_1_2A5E0(&self->rec, 1);
    fn_1_2A528(&self->rec, lbl_1_rodata_6B8);
    r0 = (M745RES *)lbl_1_bss_14;
    r1 = r0;
    res = r1;
    pd = &res->v14.data;
    d0 = *pd;
    e0 = (M745MODELREC **)d0;
    first = M745RecFront(e0);
    self->f12 = M745RecModelNo(first);
    Hu3DFogSet(lbl_1_rodata_6BC, lbl_1_rodata_6C0, 0xFF, 0xFF, 0xFF);
    Hu3DLayerHookSet(0, (HU3D_LAYER_HOOK)fn_1_95A4);
    Hu3DLayerHookSet(2, (HU3D_LAYER_HOOK)fn_1_9630);
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
M745MODELOBJ *fn_1_951C(M745MODELOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)&lbl_1_data_3D8;
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_2A1CC(&thisP->rec, -1);
            }
        }
        fn_1_26280(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M745STATEHOLDER *fn_1_6924(M745STATEHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        u8 *o = thisP->obj;

        if (o != 0) {
            fn_1_410C((M745RES *)(o + 0x34), -1);
            fn_1_263FC((M745REG *)(o + 4), -1);
            fn_1_20618(o, -1);
            OpDelete(o);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M745MOTOBJ *fn_1_6F0C(M745MOTOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)&lbl_1_data_2B0;
        fn_1_25568(&thisP->bc5C, -1);
        fn_1_25568(&thisP->bc54, -1);
        fn_1_2BA98((M745MOTMODEL *)thisP->model, 0);
        fn_1_26280(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

extern u8 lbl_1_data_1C0;
extern u8 lbl_1_data_1CC;
extern u8 lbl_1_data_1D8;
extern u8 lbl_1_data_1E4;
extern u8 lbl_1_data_1F0;
extern u8 lbl_1_data_1FC;
extern f32 lbl_1_rodata_4B0;
extern u32 lbl_1_rodata_4A0[4];

/* Motion object ctor: model setup, pos/rot copies, the four bc54 listeners and one bc5C listener. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" M745MOTOBJ *fn_1_6A10(M745MOTOBJ *self, s32 unk4, s32 key, Vec *pos, Vec *rot)
{
    fn_1_261A4((struct M745Obj_s *)self, 5);
    fn_1_2B908((M745MODEL2 *)&self->model, key);
    self->base.vtbl = (void **)&lbl_1_data_2B0;
    self->pos = *pos;
    self->rot = *rot;
    self->motKey = -1;
    self->f3C = lbl_1_rodata_4B0;
    self->f44 = 0;
    fn_1_254D4(&self->bc54, 0);
    fn_1_254D4(&self->bc5C, 1);
    M745_BIND_TO(fn_1_7A90, &self->bc54, *(M745PTMF *)&lbl_1_data_1C0, 1)
    M745_BIND_TO(fn_1_7A90, &self->bc54, *(M745PTMF *)&lbl_1_data_1CC, 3)
    M745_BIND_TO(fn_1_7A90, &self->bc54, *(M745PTMF *)&lbl_1_data_1D8, 8)
    M745_BIND_TO(fn_1_7A90, &self->bc54, *(M745PTMF *)&lbl_1_data_1E4, 10)
    M745_BIND_TO(fn_1_7A90, &self->bc5C, *(M745PTMF *)&lbl_1_data_1F0, 0)
    fn_1_2A5A8((M745MODELREC *)&self->model, 2);
    fn_1_2A334((M745MODELREC *)&self->model, &self->pos);
    fn_1_2A3C4((M745MODELREC *)&self->model, &self->rot);
    fn_1_2A5E0((M745MODELREC *)&self->model, 1);
    fn_1_2BBC0((M745MODEL2 *)&self->model, lbl_1_rodata_4A0, 4);
    fn_1_2BC84((M745MOTMODEL *)&self->model, 0x7B0009, 0);
    self->motKey = 0x7B0009;

    Vec v48 = *(Vec *)&lbl_1_data_1FC;

    self->v48 = v48;
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Controllable actor: flags at +0x7C/+0x7D/+0x8C/+0x8D/+0xA0/+0xB9, state delegate at +0xE4. */
typedef struct M745Actor_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ u8 pad10[0x4];
    /* 0x14 */ Vec home;
    /* 0x20 */ HuVecF pos;
    /* 0x2C */ u8 pad2C[0x18];
    /* 0x44 */ f32 f44;
    /* 0x48 */ f32 f48;
    /* 0x4C */ u8 pad4C[0x4];
    /* 0x50 */ Vec vel;
    /* 0x5C */ s32 want;
    /* 0x60 */ u8 pad60[0x10];
    /* 0x70 */ s32 f70;
    /* 0x74 */ s32 f74;
    /* 0x78 */ u8 pad78[0x4];
    /* 0x7C */ u8 f7C;
    /* 0x7D */ u8 f7D;
    /* 0x7E */ u8 pad7E[0x2];
    /* 0x80 */ f32 f80;
    /* 0x84 */ f32 f84;
    /* 0x88 */ f32 f88;
    /* 0x8C */ u8 f8C;
    /* 0x8D */ u8 f8D;
    /* 0x8E */ u8 pad8E[0x6];
    /* 0x94 */ s32 phase;
    /* 0x98 */ u32 flags;
    /* 0x9C */ s32 base;
    /* 0xA0 */ u8 fA0;
    /* 0xA1 */ u8 padA1[0x3];
    /* 0xA4 */ s32 fA4;
    /* 0xA8 */ f32 fA8;
    /* 0xAC */ u8 padAC[0xD];
    /* 0xB9 */ u8 fB9;
    /* 0xBA */ u8 padBA[0x2];
    /* 0xBC */ f32 fBC;
    /* 0xC0 */ Vec vC0;
    /* 0xCC */ M745PUFF *puff;
    /* 0xD0 */ void *fx; /* effect holder (M745FX), set up by fn_1_2C24 on landing */
    /* 0xD4 */ u8 padD4[0x10];
    /* 0xE4 */ M745DELEGATE state;
} M745ACTOR;

extern M745DELEGATE lbl_1_data_978;
extern M745DELEGATE lbl_1_data_984;
extern u8 lbl_1_data_114;
extern u8 lbl_1_data_3B0;

#pragma dont_inline on
void fn_1_16D04(M745ACTOR *thisP)
{
    if (thisP->fA0 != 0 && thisP->f8C != 1) {
        M745DELEGATE d;

        thisP->f7C = 0;
        thisP->f7D = 0;
        thisP->fB9 = 0;
        thisP->f8D = 0;
        d = lbl_1_data_978;
        thisP->state = d;
    }
}

void fn_1_16D80(M745ACTOR *thisP)
{
    if (thisP->fA0 != 0 && thisP->f8C != 1) {
        M745DELEGATE d;

        thisP->f7C = 0;
        thisP->f7D = 0;
        d = lbl_1_data_984;
        thisP->state = d;
    }
}

M745PARTICLE *fn_1_3BD8(M745DUST *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)&lbl_1_data_114;
        fn_1_2D9A0(&thisP->part, 0);
        fn_1_26280(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return (M745PARTICLE *)thisP;
}

M745MOTOBJ *fn_1_8E8C(M745MOTOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)&lbl_1_data_3B0;
        fn_1_25568((M745BCAST *)((u8 *)thisP + 0x60), -1);
        fn_1_26280(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_45A0(M745RES *res)
{
    s32 arr[4];
    s32 i;

    fn_1_17488(arr);
    for (i = 0; i < 4; i++) {
        void *o = OpNew(0x8C);

        if (o != 0) {
            o = fn_1_9A50(o, i, arr);
        }
    }
}

u8 fn_1_A9D8(M745ACTOR *thisP)
{
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;
    s32 kind;
    u8 ret;

    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    kind = fn_1_8158(field);
    ret = 0;
    if (kind == thisP->want || kind + 8 == thisP->want) {
        ret = 1;
    }
    return ret;
}
#pragma dont_inline reset

extern s32 lbl_1_rodata_A10[4];
typedef struct M745Int4_s {
    s32 v[2][2];
} M745INT4;
void *fn_1_14440(M745OBJ **thisP, s16 del);
void *fn_1_30634(void *thisP, s32 n, s32 *ids);
void fn_1_30EF8(void *thisP, f32 x, f32 y);
void fn_1_30580(void *thisP, s32 color);

/* Holder ctor: registers the array in lbl_1_bss_18, constructs its two slots, and fills each with a meter
   (fn_1_30634), its layout values from lbl_1_rodata_A10 and its colour index. */
#pragma cplusplus on
extern "C" void __construct_array(void *p, void *ctor, void *dtor, u32 size, u32 n);
extern "C" void *fn_1_12AB0(void *p)
{
    M745OBJ **slot;
    M745OBJ *obj;
    M745OBJ *nv;
    M745OBJ *o2;
    M745OBJ *o3;
    M745VDel *old;
    s32 i;
    M745INT4 tbl;

    lbl_1_bss_18 = p;
    __construct_array(p, (void *)fn_1_144BC, (void *)fn_1_14440, 4, 2);
    tbl = *(M745INT4 *)lbl_1_rodata_A10;
    for (i = 0; i < 2; i++) {
        slot = (M745OBJ **)p + i;
        obj = (M745OBJ *)OpNew(0x50);
        if (obj != 0) {
            obj = (M745OBJ *)fn_1_30634(obj, 3, 0);
        }
        nv = obj;
        if (*slot != nv) {
            old = (M745VDel *)*slot;
            if (old != 0) {
                old = old->vdtor(1);
            }
            *slot = nv;
        }
        o2 = *slot;
        fn_1_30EF8(o2, (f32)tbl.v[i][0], (f32)tbl.v[i][1]);
        o3 = *slot;
        fn_1_30580((u8 *)o3 + 0x10, i);
    }
    return p;
}
#pragma cplusplus reset

#pragma dont_inline on
void *fn_1_526C(void **thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_12C38(*thisP, 1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_14F24(M745ACTOR *thisP, u8 v)
{
    thisP->fA0 = v;
    if (v == 1) {
        fn_1_2A24C((M745MODELREC *)((u8 *)thisP + 0x10), 1);
    } else {
        fn_1_2A214((M745MODELREC *)((u8 *)thisP + 0x10), 1);
    }
}

extern M745PTMF lbl_1_data_890;
extern M745PTMF lbl_1_data_89C;
extern M745PTMF lbl_1_data_8A8;
extern M745PTMF lbl_1_data_8B4;
extern M745DELEGATE lbl_1_data_8C0;
extern f32 lbl_1_rodata_AB0[];
extern f32 lbl_1_rodata_BC8[];
extern Vec lbl_1_rodata_B08[];
extern f32 lbl_1_rodata_BD4;
extern f32 lbl_1_rodata_BD8;
extern f32 lbl_1_rodata_BDC;
extern f32 lbl_1_rodata_BE0;
extern f32 lbl_1_rodata_BE4;
extern f32 lbl_1_rodata_BE8;
extern f32 lbl_1_rodata_BEC;
extern f32 lbl_1_rodata_BF0;
extern f32 lbl_1_rodata_BF8;

/* Item ctor: model record from src, owner/side/kind, goal, the three broadcasters' bounds, spot and offset tables,
   the start position and the puff and particle effects. Tints the model with color. */
#pragma dont_inline off
#pragma cplusplus on
inline void M745VecSet3(Vec *dst, f64 x, f64 y, f64 z)
{
    dst->x = x;
    dst->y = y;
    dst->z = z;
}

extern "C" {
M745ITEM *fn_1_146C8(M745ITEM *self, M745MODELREC *src, s32 side, s32 owner, s32 kind, Vec *color, Vec *goal)
{
    /* defined in other source files of the original */
    extern void fn_1_15208(M745ITEM *it, Vec *pos);
    extern void fn_1_14F8C(M745ITEM *it, f32 r, f32 g, f32 b);
    extern M745PUFF *fn_1_2E24(M745PUFF *self, Vec *pos);
    M745FIELD *field;
    M745RES *res;
    ANIMDATA *anim;

    fn_1_261A4((struct M745Obj_s *)self, 3);
    fn_1_2A068((M745MODELREC *)&self->model, src);
    self->base.vtbl = (void **)&lbl_1_data_99C;
    self->goal = *goal;
    self->owner = owner;
    self->side = side;
    self->kind = kind;
    self->held = 0;
    self->pad7D[0] = 0;
    self->f80 = 0.0f;
    self->f88 = 1.0f;
    self->skip8C = 0;
    self->f8D = 0;
    self->f90 = 0;
    self->f94 = 0;
    self->fA4 = -1;
    self->fA8 = 0.0f;
    self->stepping = 0;
    self->ready = 0;
    self->flagBA = 0;
    fn_1_254D4(&self->bc, 0);
    fn_1_254D4(&self->bc2, 1);
    self->radius = lbl_1_rodata_AB0[kind];
    fn_1_2AD94((M745MODELREC *)&self->model);
    fn_1_2A5A8((M745MODELREC *)&self->model, 5);
    fn_1_2A5E0((M745MODELREC *)&self->model, 1);
    self->f6C = -6.6666665f;

    M745_BIND_TO(fn_1_1704C, &self->bc, lbl_1_data_890, 1)
    M745_BIND_TO(fn_1_1704C, &self->bc, lbl_1_data_89C, 4)
    M745_BIND_TO(fn_1_1704C, &self->bc, lbl_1_data_8A8, 5)
    M745_BIND_TO(fn_1_1704C, &self->bc2, lbl_1_data_8B4, 0)

    field = M745FieldGet();
    fn_1_831C(field, side, owner, self);

    self->spot.x = lbl_1_rodata_BC8[0];
    self->spot.y = lbl_1_rodata_BC8[1];
    self->spot.z = lbl_1_rodata_BC8[2];
    self->spot.x = self->kind < 8 ? 45.0f : -45.0f;
    M745VecSet(&self->offset, lbl_1_rodata_B08[self->kind]);

    M745VecSet3(&self->pos, self->side == 0 ? -900.0f : 900.0f, 400.0f, -200.0f);
    fn_1_15208(self, &self->pos);
    fn_1_2A334((M745MODELREC *)&self->model, &self->pos);

    M745VecSet3((Vec *)&self->ease, fn_1_2F1E4(360.0f), fn_1_2F1E4(360.0f), 0.0f);
    fn_1_2A3C4((M745MODELREC *)&self->model, (Vec *)&self->ease);
    fn_1_2A528((M745MODELREC *)&self->model, 1.3f);

    M745PUFF *puff = (M745PUFF *)OpNew(sizeof(M745PUFF));

    if (puff != 0) {
        puff = fn_1_2E24(puff, &self->goal);
    }
    self->puff = puff;

    res = M745ResGet();
    anim = M745AnimAt(&res->anims, 1);

    M745PARTOBJ *part = (M745PARTOBJ *)OpNew(sizeof(M745PARTOBJ));

    if (part != 0) {
        part = fn_1_27AC(part, anim, &self->pos);
    }
    self->fx = part;

    fn_1_14F8C(self, color->x, color->y, color->z);
    if (self->owner % 16 < 5) {
        fn_1_14F24((M745ACTOR *)self, 1);
    } else {
        fn_1_14F24((M745ACTOR *)self, 0);
    }

    self->f84 = self->owner < 16 ? 0.2f * (f32)self->owner : 1.0f + 0.2f * (f32)(self->owner - 16);

    M745DELEGATE busy = lbl_1_data_8C0;

    self->busy = busy;
    return self;
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Item set builder: 16 model records, shuffled colour and goal lists, one item per side/owner/kind slot, then two motion objects and the model object. */
#pragma dont_inline off
#pragma cplusplus on
struct M745Vec3Data {
    s32 unk0;
    s32 count;
    M745Vec3 *data;
    M745Vec3Data() : unk0(0), count(0), data(0) { }
    ~M745Vec3Data() { fn_1_5EF0((M745VEC *)this, 0); }
};
struct M745Vec3Base : M745Vec3Data {
    M745Vec3Base() : M745Vec3Data() { }
    ~M745Vec3Base() { }
};
struct M745Vec3List : M745Vec3Base {
    M745Vec3List() : M745Vec3Base() { }
    ~M745Vec3List() { }
    M745Vec3 *begin() { return data; }
    M745Vec3 *end() { return data + count; }
    M745Vec3 &operator[](u32 i) { return data[i]; }
    void push_back(const M745Vec3 &val) { fn_1_5940((M745VEC *)this, (Vec *)end(), 1, (Vec *)&val); }
};
inline void M745VecSwap(M745Vec3 &a, M745Vec3 &b)
{
    M745Vec3 t = a;

    a = b;
    b = t;
}
inline void M745VecIterSwap(M745Vec3 *a, M745Vec3 *b) { M745VecSwap(*a, *b); }
inline s32 M745RandIndex(s32 n) { return RandMod(n); }
inline void M745VecShuffle(M745Vec3 *first, M745Vec3 *last)
{
    s32 n = last - first;

    if (n > 1) {
        for (--last; first < last; ++first, --n) {
            M745VecIterSwap(first, first + M745RandIndex(n));
        }
    }
}
inline s32 *&M745IntData(M745INTVEC *v) { return v->data; }
inline s32 *M745IntEnd(M745INTVEC *v) { return M745IntData(v) + v->count; }
inline void M745IntPush(M745INTVEC *v, s32 *val) { VecInsert(v, M745IntEnd(v), 1, val); }
inline s32 &M745IntRef(M745INTVEC *v, s32 i) { return M745IntData(v)[i]; }
inline M745MODELREC *&M745RecAt(M745INTVEC *v, s32 i) { return (M745MODELREC *&)M745IntRef(v, i); }

extern "C" void fn_1_4638(M745RES *res)
{
    for (s32 i = 0; i < 16; i++) {
        M745MODELREC *m = (M745MODELREC *)new M745ModelRecC(0x7B0010 + i);

        fn_1_2A214(m, 1);
        M745IntPush((M745INTVEC *)&res->v20, (s32 *)&m);
    }

    u8 col[12][4] = {
        {0x43, 0xE1, 0x82, 0x00}, {0x56, 0xD3, 0x67, 0x00}, {0x53, 0xCD, 0x4B, 0x00},
        {0x13, 0xC4, 0xE8, 0x00}, {0x2F, 0xA6, 0xFF, 0x00}, {0x79, 0x7B, 0xD3, 0x00},
        {0xCE, 0x63, 0xCB, 0x00}, {0xF5, 0x6D, 0xCE, 0x00}, {0xF4, 0x6D, 0xA3, 0x00},
        {0xEE, 0x6B, 0x71, 0x00}, {0xF9, 0x8F, 0x33, 0x00}, {0xF5, 0x71, 0x34, 0x00}
    };
    M745Vec3List cols;

    for (s32 i = 0; i < 12; i++) {
        M745Vec3 c(col[i][0] / 255.0f, col[i][1] / 255.0f, col[i][2] / 255.0f);

        cols.push_back(c);
    }
    M745VecShuffle(cols.begin(), cols.end());

    M745Vec3List goals;

    for (s32 i = 0; i < 10; i++) {
        s32 k = i + 2;

        M745Vec3 g((f32)(k % 3 - 1) * 175.0f, 0.0f, 150.0f + (f32)(k / 3) * 100.0f);

        goals.push_back(g);
    }
    M745VecShuffle(goals.begin(), goals.end());

    M745FIELD *field = M745FieldGet();

    for (s32 side = 0; side < 2; side++) {
        s32 idx = 0;

        for (s32 i = 0; i < 16; i++) {
            s32 base = (s32)fn_1_8170(field, i);

            for (s32 j = 0; j < 2; j++, idx++) {
                s32 kind = base + j * 8;
                s32 gi = idx % 10;
                M745Xyz goal = goals[gi];

                goal.x += (side == 0) ? -350.0f : 350.0f;
                s32 ci = idx % 12;
                M745Xyz color = cols[ci];

                new M745ItemC(M745RecAt((M745INTVEC *)&res->v20, kind), side, i + j * 16, kind,
                              (Vec *)&color, (Vec *)&goal);
            }
        }
    }

    Vec pa[2] = {{-704.0f, 302.0f, -122.0f}, {704.0f, 302.0f, -122.0f}};
    Vec pb[2] = {{0.0f, 45.0f, 0.0f}, {0.0f, -45.0f, 0.0f}};

    for (s32 j = 0; j < 2; j++) {
        new M745MotObjC(j, 0x7B0008, &pa[j], &pb[j]);
    }

    new M745ModelObjC();
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_138C4(M745SHOT *thisP)
{
    M745DELEGATE d;

    thisP->count++;
    if (thisP->count > 60) {
        thisP->active = 1;
        d = lbl_1_data_7DC;
        thisP->state = d;
    }
}

u8 fn_1_16118(M745ACTOR *thisP)
{
    u8 ret = 1;

    fn_1_2A528((M745MODELREC *)((u8 *)thisP + 0x10), *(f32 *)((u8 *)thisP + 0x88));
    thisP->fA0 = 1;
    fn_1_2A24C((M745MODELREC *)((u8 *)thisP + 0x10), 1);
    return ret;
}

/* Replaces the sub-object at +0x2C with a fresh one. */
void fn_1_50A4(M745RES *thisP)
{
    void *o = OpNew(8);
    void *n;

    if (o != 0) {
        o = fn_1_12AB0(o);
    }
    n = o;
    if (thisP->p2C != n) {
        fn_1_12C38(thisP->p2C, 1);
        thisP->p2C = n;
    }
}
#pragma dont_inline reset

struct M745PartObj_s *fn_1_27AC(struct M745PartObj_s *thisP, ANIMDATA *anim, Vec *pos);

#pragma dont_inline on
/* Event dispatcher: key 0 goes to the empty fn_1_5194, key 2 to fn_1_5198; keys 1 and 3 do nothing. */
void fn_1_511C(struct M745Res_s *thisP, M745EVMSG *msg)
{
    switch (msg->key) {
        case 0:
            fn_1_5194(thisP, msg);
            break;
        case 1:
            break;
        case 2:
            fn_1_5198(thisP, msg);
            break;
    }
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
/* C++ views of the two effects for the new-expressions (ctors fn_1_27AC and fn_1_3840). */
struct M745PartObjC {
    u8 body[0x20];
    M745PartObjC(ANIMDATA *anim, Vec *pos);
};
struct M745DustC {
    u8 body[0x1C];
    M745DustC(ANIMDATA *anim, Vec *pos);
};

/* fn_1_5198 <- m737DLL:fn_1_50C8 */
/* Key 2: b = 0 spawns a smoke burst, b = 2 a dust burst at the Vec in c. */
extern "C" void fn_1_5198(M745RES *self, M745EVMSG *msg)
{
    switch (msg->b) {
        case 0: {
            Vec *pos = (Vec *)msg->c;

            new M745PartObjC(M745AnimRef(&self->anims, 1), pos);
            break;
        }
        case 1:
            break;
        case 2: {
            Vec *pos = (Vec *)msg->c;

            new M745DustC(M745AnimRef(&self->anims, 0), pos);
            break;
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

void *fn_1_14440(M745OBJ **thisP, s16 del);

#pragma dont_inline on
/* Score holder dtor: destroys its two owners. */
void *fn_1_12C38(void *thisP, s16 del)
{
    if (thisP != 0) {
        __destroy_arr(thisP, fn_1_14440, 4, 2);
        if (thisP != 0) {
            lbl_1_bss_18 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Holder of one engine object: deletes it through its virtual dtor. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_14440 {
struct ScoreDisplay {
    void *link[2];
    virtual ~ScoreDisplay();
};
struct ScoreDisplaySlot {
    ScoreDisplay *display;
};
extern "C" ScoreDisplaySlot *fn_1_14440(ScoreDisplaySlot *self, s16 mode)
{
    if (self) {
        delete self->display;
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

void fn_1_8150(M745FIELD *f, s32 v)
{
    f->wantKind = v;
}

s32 fn_1_8158(M745FIELD *f)
{
    return f->wantKind;
}

void fn_1_8160(M745FIELD *f, s32 v)
{
    f->ownerBase = v;
}

s32 fn_1_8168(M745FIELD *f)
{
    return f->ownerBase;
}

/* Element i % 8 of the vector at +0x18. */
void *fn_1_8170(M745FIELD *f, s32 i)
{
    void **r = fn_1_8A64(&f->vec18, i % 8);

    return *r;
}

void fn_1_81C8(M745FIELD *f, s32 side)
{
    f->count[side]++;
}

void fn_1_81E0(M745FIELD *f)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        f->count[i] = 0;
    }
}

s32 fn_1_8218(M745FIELD *f, s32 side)
{
    return f->count[side];
}

void fn_1_8228(M745FIELD *f, s32 i, s32 v)
{
    f->f24[i] = v;
}

s32 fn_1_8238(M745FIELD *f, s32 i)
{
    return f->f24[i];
}

void fn_1_8248(M745FIELD *f, s32 i, s32 v)
{
    f->flag34[i] = (u8)v;
}

u8 fn_1_8258(M745FIELD *f, s32 i)
{
    return f->flag34[i];
}

void fn_1_8264(M745FIELD *f, s32 player, s32 side)
{
    f->playerSide[player] = side;
}

s32 fn_1_8274(M745FIELD *f, s32 player)
{
    return f->playerSide[player];
}

void fn_1_8284(M745FIELD *f, s32 i, s32 v)
{
    f->f48[i] = v;
}

s32 fn_1_8294(M745FIELD *f, s32 i)
{
    return f->f48[i];
}

void fn_1_82A4(M745FIELD *f, s32 i, s32 v)
{
    f->f58[i] = v;
}

s32 fn_1_82B4(M745FIELD *f, s32 i)
{
    return f->f58[i];
}

void fn_1_82C4(M745FIELD *f, s32 player, s32 item)
{
    f->playerTarget[player] = item;
}

s32 fn_1_82D4(M745FIELD *f, s32 player)
{
    return f->playerTarget[player];
}

#pragma dont_inline on
void fn_1_82E4(M745FIELD *f)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        f->f58[i] = -1;
    }
}
#pragma dont_inline reset

void fn_1_831C(M745FIELD *f, s32 side, s32 i, M745ITEM *it)
{
    f->items[side][i] = it;
}

M745ITEM *fn_1_8334(M745FIELD *f, s32 side, s32 i)
{
    return f->items[side][i];
}

#pragma dont_inline off
#pragma cplusplus on
/* Floating point classification (the MSL fpclassify of a float): 1 NaN, 2 infinite, 3 zero, 4 normal, 5 subnormal. */
#define M745_HI(x) (*(int *)&(x))
inline s32 M745FpClassify(f32 value)
{
    switch (M745_HI(value) & 0x7F800000) {
        case 0x7F800000:
            if ((M745_HI(value) & 0x007FFFFF) != 0) {
                return 1;
            }
            return 2;
        case 0:
            if ((M745_HI(value) & 0x007FFFFF) != 0) {
                return 5;
            }
            return 3;
    }
    return 4;
}
#define M745_ISNAN(x) (M745FpClassify(x) == 1)
#define M745_ISINF(x) (M745FpClassify(x) == 2)

/* Pushes overlapping items of one side apart (half the overlap each), keeping them above the floor. */
extern "C" void fn_1_834C(M745FIELD *f, s32 side, s32 idx)
{
    extern void fn_1_15208(M745ITEM *it, Vec *pos); /* another source file in the original */
    u8 unused = 0;
    M745ITEM *a = f->items[side][idx];

    if (M745ItemHeld(a) == 1) {
        return;
    }
    for (s32 i = 0; i < 32; i++) {
        if (idx == i) {
            continue;
        }
        M745ITEM *b = f->items[side][i];
        if (!fn_1_14F84(b) || M745ItemHeld(b) == 1) {
            continue;
        }
        Vec pa = M745ItemPos(a);
        Vec ca = M745ItemCenter(a);
        Vec pb = M745ItemPos(b);
        Vec cb = M745ItemCenter(b);
        Vec d;
        PSVECSubtract(&ca, &cb, &d);
        f32 r = M745ItemRadius(a) + M745ItemRadius(b);
        f32 dist = M745VecMag(&d);
        if (dist >= r) {
            continue;
        }
        if (M745_ISNAN(dist) || M745_ISINF(dist)) {
            continue;
        }
        PSVECScale(&d, &d, (r - dist) / dist);
        Vec da;
        Vec db;
        PSVECScale(&d, &da, 0.5f);
        PSVECScale(&d, &db, -0.5f);
        PSVECAdd(&da, &pa, &pa);
        if (pa.y < lbl_1_data_2D0) {
            pa.y = lbl_1_data_2D0;
        }
        fn_1_15208(a, &pa);
        PSVECAdd(&db, &pb, &pb);
        if (pb.y < lbl_1_data_2D0) {
            pb.y = lbl_1_data_2D0;
        }
        fn_1_15208(b, &pb);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

void fn_1_8710(M745FIELD *f, s32 side, s32 i, u8 on)
{
    f->itemOn[side][i] = on;
}

u8 fn_1_8724(M745FIELD *f, s32 side, s32 i)
{
    return f->itemOn[side][i];
}

void fn_1_8738(M745FIELD *f, s32 side, s32 i, Vec *pos)
{
    fn_1_15208(f->items[side][i], pos);
}

/* Position of item i of a side (returned by value). */
Vec *fn_1_8790(Vec *out, M745FIELD *f, s32 side, s32 i)
{
    M745ITEM *it = f->items[side][i];
    Vec **po;

    *out = it->pos;
    po = &out;
    return *po;
}

#pragma dont_inline off
#pragma cplusplus on

extern "C" void fn_1_87E8(M745FIELD *f, s32 side, s32 want, s32 base, M745CANDS *c, s32 *skip, s32 nSkip)
{
    s32 kind = lbl_1_data_2D4[want];
    M745CANDS *cc = c;

    cc->nFree = 0;
    cc->nTaken = 0;
    cc->nMatch = 0;
    for (s32 i = 0; i < 32; i++) {
        u8 skipped = 0;

        if (nSkip < 8) {
            for (s32 k = 0; k < nSkip; k++) {
                if (i == skip[k]) {
                    skipped = 1;
                }
            }
        }
        if (skipped == 1) {
            continue;
        }
        if (f->itemOn[side][i] == 1 && fn_1_14F84(f->items[side][i]) == 1) {
            s32 owner = M745ItemOwner(f->items[side][i]);
            s32 k2 = M745ItemKind(f->items[side][i]);

            if (owner == base || owner == base + 0x10) {
                cc->free[cc->nFree] = i;
                cc->nFree++;
            } else {
                cc->taken[cc->nTaken] = i;
                cc->nTaken++;
                if (k2 == kind) {
                    cc->match[cc->nMatch] = i;
                    cc->nMatch++;
                }
            }
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Does player p already go for item (a valid one)? */
u8 fn_1_89BC(M745FIELD *f, s32 item, s32 p)
{
    s32 v = f->f58[p];

    if (v != item || v == -1 || item == -1) {
        return FALSE;
    }
    return TRUE;
}

void fn_1_8A00(M745FIELD *f, s32 i, Vec *v)
{
    f->vec[i].x = v->x;
    *(f32 *)((u8 *)&f->vec[i] + 4) = v->y;
    *(f32 *)((u8 *)&f->vec[i] + 8) = v->z;
}

void fn_1_8A3C(Vec *out, M745FIELD *f, s32 i)
{
    *out = f->vec[i];
}

/* vector::at with range check. */
void **fn_1_8A64(M745PTRVEC *v, u32 i)
{
    void ***pd;

    if (i >= v->count) {
        fprintf(&__files[2], lbl_1_data_324);
        fn_800F6464();
    }
    pd = &v->data;
    return *pd + i;
}


#pragma dont_inline on
GAMESHELL *fn_1_8ADC(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
void ObjectSetup(void)
{
    M745GAMEOBJ *game = OpNew(sizeof(M745GAMEOBJ));
    GAMESHELL *shell;

    if (game != 0) {
        game = Game_ctor(game);
    }
    shell = &game->shell;
    GameShell_Start(shell, 1, 0x2000);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Static initializer: result message timings. */
void fn_1_8B98(void)
{
    lbl_1_bss_38 = SecToFrames(2);
    lbl_1_bss_3C = (s32)fn_1_69B0(3.5);
    lbl_1_bss_40[0] = (s32)fn_1_69B0(3.5);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_906C(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on
M745VTBLOBJ *fn_1_92FC(M745VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_3C0;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_100;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
M745MODELREC *fn_1_94BC(M745MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_2A1CC((M745MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_A374(M745MARK *thisP)
{
    thisP->slot++;
}

void fn_1_AA50(void *thisP)
{
    ((u8 *)thisP)[0x50] = 1;
}

void fn_1_AA5C(void)
{
}


extern f32 lbl_1_rodata_4B4;
extern f32 lbl_1_rodata_4B8;
extern u8 lbl_1_data_22C;
extern u8 lbl_1_data_238;
extern u8 lbl_1_data_244;
extern u8 lbl_1_data_250;
extern u8 lbl_1_data_25C;

/* Result reaction of a motion object: win = winning team (-1 draw), pos.x picks the side. Sets
 * the win or lose motion (0x7B000A / 0x7B000B) and. */
void fn_1_727C(M745MOTOBJ *thisP, s32 win, u8 noState)
{
    thisP->f44 = 0;
    thisP->f40 = lbl_1_rodata_4B0;
    if (win == -1) {
        if (thisP->motKey != 0x7B000B) {
            fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B000B, lbl_1_rodata_4B4, lbl_1_rodata_4B0, 0x40000001);
            fn_1_2B370((M745MODELREC *)thisP->model, lbl_1_rodata_4B8, 1);
            thisP->motKey = 0x7B000B;
        }
        if (!noState) {
            Vec cb = *(Vec *)&lbl_1_data_22C;
            thisP->v48 = cb;
        }
        return;
    } else if (win == 0) {
        if (thisP->pos.x < lbl_1_rodata_4B0) {
            if (thisP->motKey != 0x7B000A) {
                fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B000A, lbl_1_rodata_4B4, lbl_1_rodata_4B0, 0x40000001);
                thisP->motKey = 0x7B000A;
            }
            if (!noState) {
                Vec cb = *(Vec *)&lbl_1_data_238;
                thisP->v48 = cb;
            }
        } else {
            if (thisP->motKey != 0x7B000B) {
                fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B000B, lbl_1_rodata_4B4, lbl_1_rodata_4B0, 0x40000001);
                fn_1_2B370((M745MODELREC *)thisP->model, lbl_1_rodata_4B8, 1);
                thisP->motKey = 0x7B000B;
            }
            if (!noState) {
                Vec cb = *(Vec *)&lbl_1_data_244;
                thisP->v48 = cb;
            }
        }
    } else {
        if (thisP->pos.x > lbl_1_rodata_4B0) {
            if (thisP->motKey != 0x7B000A) {
                fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B000A, lbl_1_rodata_4B4, lbl_1_rodata_4B0, 0x40000001);
                thisP->motKey = 0x7B000A;
            }
            if (!noState) {
                Vec cb = *(Vec *)&lbl_1_data_250;
                thisP->v48 = cb;
            }
        } else {
            if (thisP->motKey != 0x7B000B) {
                fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B000B, lbl_1_rodata_4B4, lbl_1_rodata_4B0, 0x40000001);
                fn_1_2B370((M745MODELREC *)thisP->model, lbl_1_rodata_4B8, 1);
                thisP->motKey = 0x7B000B;
            }
            if (!noState) {
                Vec cb = *(Vec *)&lbl_1_data_25C;
                thisP->v48 = cb;
            }
        }
    }
}
extern f32 lbl_1_rodata_3EC;
extern f64 lbl_1_rodata_3F0;
extern f64 lbl_1_rodata_3F8;
extern f64 lbl_1_rodata_400;
extern f64 lbl_1_rodata_408;
u8 fn_1_6894(void *game);
u8 fn_1_68D4(void *game);
void fn_1_727C(struct M745MotObj_s *mascot, s32 win, u8 noState);
s32 ThreadYield(THREADOBJ *obj, s32 arg);

/* Game thread body: intro waits, the round-end message and jingle, the result reaction of every mascot, then idles
   forever in ThreadYield(-1) after GameShell_Finish. The winner is the last team with won[i] == 1 at scene +0x34. */
#pragma dont_inline off
#pragma cplusplus on
/* Scene singleton and the round-won flag getter. */
inline void *M745SceneInst() { return lbl_1_bss_20; }
inline M745SCENE *M745SceneGet() { return (M745SCENE *)M745SceneInst(); }
inline u8 M745SceneWon(M745SCENE *s, s32 i) { return s->won[i]; }
/* The game object as the original class saw it: the thread wrapper is its second base, at +0x30. */
struct M745GameHead {
    u8 head[0x30];
};
struct M745GameThread {
    u8 thread[4];
};
struct M745GameBases : M745GameHead, M745GameThread { };

extern "C" void Game_Run(M745GAMEOBJ *game)
{
    WipeFadeIn();
    SeqLog(0, 0, lbl_1_rodata_3EC);
    for (s32 i = 0; (f64)i < fn_1_69B0(lbl_1_rodata_3F0); i++) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    SeqLog(0, 1, lbl_1_rodata_3EC);
    for (s32 i = 0; (f64)i < fn_1_69B0(lbl_1_rodata_3F8); i++) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    SeqLog(0, 2, lbl_1_rodata_3EC);
    for (s32 i = 0; (f64)i < fn_1_69B0(lbl_1_rodata_400); i++) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    s32 bgm = HuAudBGMPlay(0x33);

    GameShell_MesStart();
    SeqLog(0, 3, lbl_1_rodata_3EC);
    while (!GameShell_MesDone()) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    SeqLog(0, 7, lbl_1_rodata_3EC);
    while (!fn_1_6894(game)) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    HuAudSStreamFadeOut(bgm, 1000);
    SeqLog(0, 8, lbl_1_rodata_3EC);
    GameShell_MesFinish();
    for (s32 k = 0; k < SecToFrames(2); k++) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    while (!fn_1_68D4(game)) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    M745SCENE *scene = M745SceneGet();
    s32 nWon = 0;
    s32 win = -1;

    for (s32 w = 0; w < 2; w++) {
        if (M745SceneWon(scene, w) == 1) {
            nWon++;
            win = w;
        }
    }
    if (nWon == 0) {
        win = -1;
    }
    GameShell_FadeOutWait((M745GameThread *)(M745GameBases *)game);
    SeqLog(0, 9, lbl_1_rodata_3EC);
    GameShell_FadeInWait((M745GameThread *)(M745GameBases *)game);
    HuAudJinglePlay(win != -1 ? 0x68 : 0x6A);
    fn_1_20DCC(0, 10, &win, lbl_1_rodata_3EC);
    M745ItemList list;

    fn_1_26DF0(5, (M745INTVEC *)&list);
    s32 n = list.size();
    for (s32 q = 0; q < n; q++) {
        M745MOTOBJ *m = (M745MOTOBJ *)list[q];

        fn_1_727C(m, win, 1);
    }
    GameShell_ShowResult();
    while (!GameShell_MesDone()) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    GameShell_Finish();
    for (;;) {
        ThreadYield((THREADOBJ *)game->thread, -1);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Sets the motion key of a motion object (blend flag 0x40000001 when set); the key 0x7B000B also starts the 0x7B000B blend. */
void fn_1_6E54(M745MOTOBJ *thisP, u32 key, u8 blend)
{
    u32 flags;

    if (thisP->motKey != key) {
        if (!blend) {
            flags = 0;
        } else {
            flags = 0x40000001;
        }
        fn_1_2BD78((M745MOTMODEL *)thisP->model, key, lbl_1_rodata_4B4, lbl_1_rodata_4B0, flags);
        if (key == 0x7B000B) {
            fn_1_2B370((M745MODELREC *)thisP->model, lbl_1_rodata_4B8, 1);
        }
        thisP->motKey = key;
    }
}
extern f64 lbl_1_rodata_4D0;
extern f32 lbl_1_rodata_4D8;
extern u8 lbl_1_data_268;

/* Advances the motion timer (f3C) and, once it reaches 4D8, starts the 0x7B0009 motion and its callback (+0x48). */
void fn_1_763C(M745MOTOBJ *thisP)
{
    thisP->f3C = thisP->f3C + lbl_1_rodata_4D0;
    if (thisP->f3C < lbl_1_rodata_4D8) {
        return;
    }
    if (thisP->motKey != 0x7B0009) {
        fn_1_2BD78((M745MOTMODEL *)thisP->model, 0x7B0009, lbl_1_rodata_4B4, lbl_1_rodata_4B0, 0x40000001);
        thisP->motKey = 0x7B0009;
    }
    {
        Vec cb = *(Vec *)&lbl_1_data_268;
        thisP->v48 = cb;
    }
}
extern Vec lbl_1_data_398;

/* Motion camera end: when its motion has ended, resets the camera entry to Hu3DCamera[0], kills the motion model and sets the Vec at +0x68. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_8F44(M745CAMOBJ *self)
{
    if (Hu3DMotionEndCheck(self->cameraModel)) {
        HU3D_CAMERA *cam = &Hu3DCamera[0];
        M745CamEntC *ent = (M745CamEntC *)&self->cam;

        M745CamEntInit(cam, ent);
        Hu3DModelKill(self->cameraModel);
        fn_1_1D22C(&self->cam, 1);
        Vec v = lbl_1_data_398;
        self->v68 = v;
    }
}
#pragma cplusplus reset
#pragma dont_inline reset
extern f32 lbl_1_rodata_620;
extern f32 lbl_1_rodata_624;
extern f32 lbl_1_rodata_628;
extern f32 lbl_1_rodata_62C;
extern Vec lbl_1_data_3A4;

/* Camera object preset: sets the two camera entry Vecs (d and e) to constants and the Vec at +0x68. */
void fn_1_90B8(M745CAMOBJ *thisP)
{
    Vec *d = &thisP->cam.d;
    Vec *e = &thisP->cam.e;

    d->x = lbl_1_rodata_610;
    d->y = lbl_1_rodata_620;
    d->z = lbl_1_rodata_624;
    e->x = lbl_1_rodata_610;
    e->y = lbl_1_rodata_628;
    e->z = lbl_1_rodata_62C;
    {
        Vec cb = lbl_1_data_3A4;
        thisP->v68 = cb;
    }
}
extern f32 lbl_1_rodata_6D0;
extern f32 lbl_1_rodata_6D4[4][2];
extern Vec lbl_1_rodata_6F4[4];
extern f32 lbl_1_rodata_724;
extern f32 lbl_1_rodata_728;
extern char lbl_1_data_3D0;

/* Model-object time sync: picks the band of the motion time (lo/hi pairs in 6D4), copies the model position of the
   band into the rec at +0x10 and sets its band Vec; a time outside the band uses 6B8, inside uses 6D0. */
void fn_1_96BC(M745MODELOBJ *thisP)
{
    s32 i;
    s32 sel;
    f32 t;
    Vec pos;
    Vec unused;

    unused.x = lbl_1_rodata_6D0;
    unused.y = lbl_1_rodata_6D0;
    unused.z = lbl_1_rodata_6D0;
    sel = 0;
    t = Hu3DMotionTimeGet(thisP->f12);
    for (i = 0; i < 4; i++) {
        if (t < lbl_1_rodata_6D4[i][0]) {
            continue;
        }
        if (t > lbl_1_rodata_6D4[i][1]) {
            continue;
        }
        sel = i;
        break;
    }
    Hu3DModelObjPosGet(thisP->f12, &lbl_1_data_3D0, (HuVecF *)&pos);
    fn_1_2A334(&thisP->rec, &pos);
    fn_1_2A3C4(&thisP->rec, &lbl_1_rodata_6F4[sel]);
    if (t >= lbl_1_rodata_724 && t <= lbl_1_rodata_728) {
        fn_1_2A528(&thisP->rec, lbl_1_rodata_6D0);
    } else {
        fn_1_2A528(&thisP->rec, lbl_1_rodata_6B8);
    }
}
extern f64 lbl_1_rodata_7B8;
extern f32 lbl_1_rodata_7C0;
extern f32 lbl_1_rodata_7C4;
extern f32 lbl_1_rodata_7C8;

/* Angle blend: wraps p - a into the band [0, 7C4) (shifted by 7C4 when the difference is outside it), then returns
   a + q * that, wrapped into [0, 7C4) (period 7B8). */
f32 fn_1_982C(f32 a, f32 p, f32 q)
{
    f32 v;
    f32 r;

    v = (f32)fmod(p - a, lbl_1_rodata_7B8);
    if (v < lbl_1_rodata_7C0) {
        v = v + lbl_1_rodata_7C4;
    }
    if (v > lbl_1_rodata_7C8) {
        v = v - lbl_1_rodata_7C4;
    }
    r = (f32)fmod(a + q * v, lbl_1_rodata_7B8);
    if (r < lbl_1_rodata_7C0) {
        r = r + lbl_1_rodata_7C4;
    }
    return r;
}
extern f64 lbl_1_rodata_7D0;
extern f64 lbl_1_rodata_7D8;

/* Heading of a Vec in the x-z plane, scaled by 7D0 / 7D8 (angle unit conversion). */
f32 fn_1_9930(Vec *v)
{
    return (f32)((lbl_1_rodata_7D0 * atan2(v->x, v->z)) / lbl_1_rodata_7D8);
}
typedef struct M745Band_s {
    /* 0x0 */ f32 lo0;
    /* 0x4 */ f32 f4;
    /* 0x8 */ f32 f8;
    /* 0xC */ f32 fC;
    /* 0x10 */ f32 f10;
    /* 0x14 */ f32 f14;
} M745BAND;
extern M745BAND lbl_1_rodata_730[];
extern Vec lbl_1_rodata_760[];
extern f32 lbl_1_rodata_840;
extern f32 lbl_1_rodata_870;
extern f32 lbl_1_rodata_874;
extern f32 lbl_1_rodata_878;
extern f32 lbl_1_rodata_87C;
extern f32 lbl_1_rodata_880;
extern f32 lbl_1_rodata_884;

/* Keeps the unit (or its target cell) inside a side band (lbl_730 per side, lbl_760 is the side offset): the x and z
   excess beyond the band is pulled back by a scaled step, and z is pinned when the offset is large. */
void fn_1_C6C0(M745UNIT *thisP)
{
    Vec dir;
    Vec v;
    Vec box;
    struct M745Actor_s *cell;
    f32 x8;
    f32 f29;
    f32 f28;
    f32 f27;
    f32 f31;
    f32 f30;
    f32 f26;
    f32 f25;

    x8 = lbl_1_rodata_730[thisP->side].f8;
    f29 = lbl_1_rodata_730[thisP->side].lo0;
    f28 = lbl_1_rodata_730[thisP->side].f14;
    f27 = lbl_1_rodata_730[thisP->side].fC;
    dir = lbl_1_rodata_760[thisP->side];
    box.x = lbl_1_rodata_7C0;
    box.y = lbl_1_rodata_7C0;
    box.z = lbl_1_rodata_7C0;
    if (thisP->cell != 0) {
        Vec tmp;

        cell = thisP->cell;
        tmp = *(Vec *)((u8 *)cell + 0x2C);
        v.x = tmp.x;
        v.y = tmp.y;
        v.z = tmp.z;
        f31 = lbl_1_rodata_870;
        f30 = lbl_1_rodata_874;
        if (v.x < f29 + f31) {
            box.x = v.x - (f29 + f31);
        }
        if (v.x > f27 - f31) {
            box.x = v.x - (f27 - f31);
        }
        if (v.z > f28 - f30) {
            box.z = v.z - (f28 - f30);
        }
        PSVECScale(&box, &box, lbl_1_rodata_878);
        PSVECAdd(&thisP->pos, &box, &thisP->pos);
    }
    f31 = lbl_1_rodata_840;
    f30 = lbl_1_rodata_840;
    v.x = thisP->pos.x;
    v.y = thisP->pos.y;
    v.z = thisP->pos.z;
    box.x = lbl_1_rodata_7C0;
    box.y = lbl_1_rodata_7C0;
    box.z = lbl_1_rodata_7C0;
    if (v.x < f29 + f31) {
        box.x = v.x - (f29 + f31);
    }
    if (v.x > f27 - f31) {
        box.x = v.x - (f27 - f31);
    }
    if (v.z > f28 - f30) {
        box.z = v.z - (f28 - f30);
    }
    PSVECScale(&box, &box, lbl_1_rodata_878);
    PSVECAdd(&thisP->pos, &box, &thisP->pos);
    f26 = lbl_1_rodata_87C;
    if (thisP->pos.z < lbl_1_rodata_880 + f26) {
        if (thisP->pos.x - dir.x < lbl_1_rodata_7C0) {
            f25 = -(thisP->pos.x - dir.x);
        } else {
            f25 = thisP->pos.x - dir.x;
        }
        if (!(f25 < lbl_1_rodata_884)) {
            thisP->pos.z = lbl_1_rodata_880 + f26;
        }
    }
}
extern f32 lbl_1_rodata_858;
extern f32 lbl_1_rodata_86C;
extern f32 lbl_1_rodata_88C;
extern f32 lbl_1_rodata_888;
extern f32 lbl_1_rodata_890;
extern f32 lbl_1_rodata_894;
extern f32 lbl_1_rodata_898;

/* Pushes each other unit (not this->player) away from this unit with the side offset, and sets its height from its
   distance; fn_1_C6C0 then clamps it to the band. */
void fn_1_CF48(M745UNIT *thisP)
{
    M745FIELD *field;
    M745FIELD *f0;
    M745FIELD *f1;
    s32 k;
    M745UNIT *m;
    struct M745Actor_s *c0;
    struct M745Actor_s *cell;
    Vec t;
    Vec p;
    Vec d;
    Vec dir;
    f32 f30;
    f32 f31;
    f32 f29;

    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    for (k = 0; k < 4; k++) {
        if (thisP->player == k) {
            continue;
        }
        m = (M745UNIT *)fn_1_8238(field, k);
        fn_1_D1AC(thisP, m);
        c0 = m->cell;
        cell = c0;
        if (cell != 0) {
            fn_1_D308(thisP, (s32)m, (M745ITEM *)cell);
        }
        dir = lbl_1_rodata_760[m->side];
        p = m->pos;
        p.y = lbl_1_rodata_7C0;
        PSVECSubtract(&p, &dir, &d);
        f29 = PSVECMag(&d);
        f31 = f29;
        if (f31 < lbl_1_rodata_888) {
            m->pos.y = 50.0f - ((f31 - 120.0f) / 30.000002f) * lbl_1_rodata_890; /* see fn_1_CA78 */
            if (f31 < lbl_1_rodata_86C) {
                m->pos.y = lbl_1_rodata_88C;
            }
        } else {
            m->pos.y = lbl_1_rodata_858;
        }
        if (!(d.z >= lbl_1_rodata_7C0)) {
            if (!(f31 < lbl_1_rodata_894)) {
                f30 = (lbl_1_rodata_894 - f31) / f31;
                PSVECScale(&d, &d, f30);
                PSVECScale(&d, &t, lbl_1_rodata_898);
                PSVECAdd(&t, &m->pos, &m->pos);
            }
        }
        fn_1_C6C0(m);
        fn_1_2A334((M745MODELREC *)((u8 *)m + 0x14), &m->pos);
    }
}
/* Unit round-end pose: the winner side (win == side) gets pose 0xB0001D; every other unit gets 0xAA003F for char 6
   and 0xB0001E otherwise (win -1 always takes that path). Then installs delegate 6. */
void fn_1_D444(M745UNIT *thisP, s32 win)
{
    thisP->mot = -1;
    if (win == -1) {
        if (*(s16 *)((u8 *)thisP + 0x28) == 6) {
            fn_1_DD18((struct M745MotActor_s *)thisP, 0xAA003F, 0, lbl_1_rodata_850);
        } else {
            fn_1_DD18((struct M745MotActor_s *)thisP, 0xB0001E, 0, lbl_1_rodata_850);
        }
        M745_STM_INIT()
        thisP->delegate = lbl_1_data_4D0[6];
        thisP->state = 6;
        return;
    }
    if (win == thisP->side) {
        fn_1_DD18((struct M745MotActor_s *)thisP, 0xB0001D, 0, lbl_1_rodata_850);
    } else {
        if (*(s16 *)((u8 *)thisP + 0x28) == 6) {
            fn_1_DD18((struct M745MotActor_s *)thisP, 0xAA003F, 0, lbl_1_rodata_850);
        } else {
            fn_1_DD18((struct M745MotActor_s *)thisP, 0xB0001E, 0, lbl_1_rodata_850);
        }
    }
    M745_STM_INIT()
    thisP->delegate = lbl_1_data_4D0[6];
    thisP->state = 6;
}

#pragma dont_inline off
/* fn_1_10020 <- m737DLL:fn_1_F438 family */
/* State 8 end: wait until every live item is ready, show the round winner's points, go to state 9. */
void fn_1_10020(M745SCENE *thisP)
{
    M745FIELD *field;
    void *score;
    M745FIELD *f0;
    M745FIELD *f1;
    s32 i;
    s32 j;

    f0 = lbl_1_bss_4;
    f1 = f0;
    field = f1;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 0x20; j++) {
            M745ITEM *it = fn_1_8334(field, i, j);

            if (!fn_1_8724(field, i, j) && !it->ready) {
                return;
            }
        }
    }
    if (thisP->roundWin != -1) {
        void *s0 = lbl_1_bss_18;
        void *s1 = s0;

        score = s1;
        fn_1_12CD4(score, thisP->roundWin, thisP->points[thisP->roundWin]);
    }
    M745SceneSet(thisP, 9);
}

/* State 9: once all players are active, mascots and players react to the round result. */
void fn_1_10334(M745SCENE *thisP)
{
    /* stack objects, highest slot first (the temporaries below the two lists found no register) */
    M745VEC plys;
    M745VEC mas;
    M745VEC *volatile ml0;
    void *volatile d1;
    void *volatile d2;
    void *volatile d3;
    s32 volatile pc0;
    M745UNIT **volatile p0;
    s32 volatile mc0;
    void **volatile m0;
    M745UNIT **volatile p0b;
    M745VEC *pl;
    M745VEC *ml;
    s32 i;
    s32 j;
    s32 k;
    s32 np;
    M745UNIT *p;
    M745UNIT **pp;
    void **mp;
    M745UNIT **ppb;
    s32 nm;
    void *m;
    M745UNIT *pb;
    M745VEC *pl0;

    pl0 = &plys;
    pl = pl0;
    pl->unk0 = 0;
    pl->count = 0;
    pl->data = 0;
    fn_1_26DF0(2, (M745INTVEC *)&plys);
    pc0 = plys.count;
    np = pc0;
    for (i = 0; i < np; i++) {
        p0 = (M745UNIT **)plys.data + i;
        pp = p0;
        p = *pp;
        if (p->active == 0) {
            if (plys.data != 0) {
                d1 = plys.data;
                OpDelete(d1);
            }
            return;
        }
    }
    ml0 = &mas;
    ml = ml0;
    ml->unk0 = 0;
    ml->count = 0;
    ml->data = 0;
    fn_1_26DF0(5, (M745INTVEC *)&mas);
    mc0 = mas.count;
    nm = mc0;
    for (j = 0; j < nm; j++) {
        m0 = (void **)mas.data + j;
        mp = m0;
        m = *mp;
        fn_1_727C(m, thisP->roundWin, 0);
    }
    for (k = 0; k < np; k++) {
        p0b = (M745UNIT **)plys.data + k;
        ppb = p0b;
        pb = *ppb;
        fn_1_D444(pb, thisP->roundWin);
    }
    if (thisP->roundWin != -1) {
        fn_1_20DCC(2, 1, &thisP->roundWin, 0.0f);
    }
    M745SceneSet(thisP, 11);
    if (mas.data != 0) {
        d2 = mas.data;
        OpDelete(d2);
    }
    if (plys.data != 0) {
        d3 = plys.data;
        OpDelete(d3);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_10734 <- m737DLL:fn_1_DAB0 */
/* State 11: after the mascots finish, end the game (a team at 3 round wins, or 5 rounds) or start the next round. */
#pragma cplusplus on
extern "C" void fn_1_10734(M745SCENE *self)
{
    M745ItemList list;

    fn_1_26DF0(5, (M745INTVEC *)&list);
    s32 n = list.size();
    for (s32 i = 0; i < n; i++) {
        M745MOVER *m = (M745MOVER *)list[i];

        if (m->flag44 == 0) {
            return;
        }
    }
    u8 end = 0;
    for (s32 t = 0; t < 2; t++) {
        if (self->points[t] == 3) {
            self->won[t] = 1;
            end = 1;
        }
    }
    if (end == 1) {
        self->over = 1;
        M745SceneSet(self, 0);
        return;
    }
    if (self->rounds >= 5) {
        self->over = 1;
        M745SceneSet(self, 0);
        return;
    }
    M745FIELD *field = M745FieldGet();
    s32 team = fn_1_8168(field) + 4;

    fn_1_20DCC(1, 0, &team, 0.0f);
    M745SceneSet(self, 6);
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_AC94(M745UNIT *thisP)
{
    thisP->stuck = 0;
}

void fn_1_DD14(void)
{
}
#pragma dont_inline reset

/* Round result pose: winners hold pose 0xB0001F and are logged with GameShell_WinnerAdd; losers take pose 0xAA0031. */
void fn_1_ED88(M745UNIT *thisP, u8 win)
{
    if (win) {
        if (thisP->mot != 0xB0001F) {
            fn_1_2A214(&thisP->model, 0x40000002);
            fn_1_1F20C(&thisP->model, 0xB0001F, lbl_1_rodata_850, lbl_1_rodata_7C0, 0);
            thisP->mot = 0xB0001F;
        }
        GameShell_WinnerAdd(thisP->player);
    } else {
        if (thisP->mot != 0xAA0031) {
            fn_1_2A214(&thisP->model, 0x40000002);
            fn_1_1F20C(&thisP->model, 0xAA0031, lbl_1_rodata_850, lbl_1_rodata_7C0, 0);
            thisP->mot = 0xAA0031;
        }
    }
}

#pragma dont_inline on
/* fn_1_ED04 <- m737DLL:fn_1_BB98 */
/* Event 10 (winner side in msg->c, -1 draw): win or lose pose. */
void fn_1_ED04(M745UNIT *thisP, M745EVMSG *msg)
{
    s32 win = *msg->c;

    if (win != -1) {
        if (win == thisP->side) {
            fn_1_ED88(thisP, 1);
        } else {
            fn_1_ED88(thisP, 0);
        }
    } else {
        fn_1_ED88(thisP, 0);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Stick to character: eases the velocity and tilt toward the stick and plays the walk motion. */
#pragma cplusplus on
class M745CtrlV {
public:
    virtual ~M745CtrlV();
};
#pragma cplusplus reset

#pragma auto_inline off
#pragma cplusplus on
extern "C" M745CTRLHOLDER *fn_1_EE7C(M745CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M745CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline on
M745VTBLOBJ *fn_1_EFA8(M745VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_570;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_100;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_F7D0(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_11CC4(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on
GAMESHELL *fn_1_128EC(GAMESHELL *thisP, s16 del)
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

#pragma dont_inline on
M745VTBLOBJ *fn_1_129F8(M745VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_6E0;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_100;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_12CB4(void *data)
{
    fn_1_310B8();
}
#pragma dont_inline reset


extern void *lbl_1_data_864[];
MGTIMER **fn_1_34564(MGTIMER **thisP, s16 del);


MGTIMER **fn_1_344CC(MGTIMER **t, s32 arg);
void fn_1_345B8(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime);

#pragma dont_inline on
/* fn_1_12D24 <- m737DLL:fn_1_FEEC */
/* Timer holder ctor: timer, listener base, 20 second round time. */
M745TIMERHOLDER *fn_1_12D24(M745TIMERHOLDER *thisP)
{
    fn_1_344CC(&thisP->timer, 0);
    fn_1_261A4((M745OBJ *)thisP->base, 0);
    thisP->vtbl = lbl_1_data_864;
    thisP->vtbl2 = lbl_1_data_864 + 2;
    thisP->state = 0;
    thisP->count = 0;
    fn_1_345B8(&thisP->timer, SecToFramesF32(20.0f), 0, 0);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
/* fn_1_12DC0 <- m784DLL:fn_1_1210 */
/* Timer holder dtor. */
M745TIMERHOLDER *fn_1_12DC0(M745TIMERHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_864;
        thisP->vtbl2 = lbl_1_data_864 + 2;
        fn_1_26280(thisP->base, 0);
        fn_1_34564(&thisP->timer, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

void fn_1_345B8(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime);
void fn_1_34760(MGTIMER **t, s32 onType);

#pragma dont_inline on
/* fn_1_12E5C <- m737DLL:fn_1_FFE8 */
/* Restart the round timer at 20 seconds. */
void fn_1_12E5C(M745TIMERHOLDER *thisP)
{
    fn_1_345B8(&thisP->timer, SecToFramesF32(20.0f), 0, 0);
    fn_1_34760(&thisP->timer, 1);
    thisP->state = 1;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_12E40(M745CAMMOTION *thisP)
{
    if (*(s32 *)((u8 *)thisP + 0x14) == 1) {
        *(s32 *)((u8 *)thisP + 0x18) = *(s32 *)((u8 *)thisP + 0x18) + 1;
    }
}

u8 fn_1_12F44(M745TIMERHOLDER *t)
{
    return fn_1_348AC((MGTIMER **)t);
}
#pragma dont_inline reset

#pragma dont_inline on
BOOL fn_1_12F6C(void *p)
{
    if (*(s32 *)((u8 *)p + 0x18) < 30) {
        return 0;
    }
    return 1;
}

void *fn_1_12F88(M745LISTOWNER *thisP)
{
    return thisP->vtbl14;
}

void fn_1_13274(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_13928(M745BACKDROP *thisP)
{
    fn_1_2A214(thisP->mdl[0].mdl, 1);
}

void fn_1_13F18(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_144BC(void *p)
{
    fn_1_144E8(p, 0);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_144E8(M745CHROBJ *o, s32 slot)
{
    o->slot = slot;
}
#pragma dont_inline reset

#pragma dont_inline on
GAMESHELL *fn_1_144F0(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}
#pragma dont_inline reset

#pragma dont_inline off
asm void fn_1_14560(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_12E40
}
#pragma dont_inline reset

#pragma dont_inline off
asm void fn_1_14568(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_12DC0
}
#pragma dont_inline reset

#pragma dont_inline on
u8 fn_1_14F84(M745ITEM *it)
{
    return it->alive;
}

void fn_1_152E4(M745SOLVE *thisP)
{
    thisP->aspect = 0.0f;
    thisP->tanHalf = 0.0f;
    thisP->halfW = 0.0f;
}

void fn_1_15698(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_15A18(M745ITEM *it, u8 held, s32 side)
{
    it->held = held;
}

void fn_1_15A20(M745ITEM *it, u8 v, s32 side)
{
    it->pad7D[0] = v;
}

void fn_1_15A28(void)
{
}

extern M745DELEGATE lbl_1_data_8D8;
extern f32 lbl_1_rodata_CC4;
extern f32 lbl_1_rodata_CC8;
extern f32 lbl_1_rodata_AF4;
extern HuVecF lbl_1_rodata_CB8;

/* Shrinks f88 each tick; below CC8 it resets to AF4, shows the hit effect at the actor pos, and returns 1. */
u8 fn_1_16054(M745ACTOR *thisP)
{
    HuVecF rot;
    u8 hit = 0;

    thisP->f88 -= lbl_1_rodata_CC4;
    if (thisP->f88 < lbl_1_rodata_CC8) {
        thisP->f88 = lbl_1_rodata_AF4;
        fn_1_2A214((M745MODELREC *)((u8 *)thisP + 0x10), 1);
        rot = lbl_1_rodata_CB8;
        CharEffectHitCreate(1, &thisP->pos, &rot);
        hit = 1;
    }
    fn_1_2A528((M745MODELREC *)((u8 *)thisP + 0x10), thisP->f88);
    return hit;
}

/* fn_1_15A2C <- m737DLL:fn_1_121CC */
/* State: shrink away, then hide the model and mark settled. */
void fn_1_15A2C(M745ACTOR *thisP)
{
    if (fn_1_16054(thisP)) {
        M745DELEGATE d;

        thisP->fA0 = 0;
        fn_1_2A214((M745MODELREC *)((u8 *)thisP + 0x10), 1);
        thisP->fB9 = 1;
        d = lbl_1_data_8D8;
        thisP->state = d;
    }
}

extern void *lbl_1_bss_4;
extern M745DELEGATE lbl_1_data_8E4;
extern Vec lbl_1_rodata_C3C[];
extern f32 lbl_1_rodata_C54;
extern f64 lbl_1_rodata_C58;
extern f32 lbl_1_rodata_C60;
extern f64 lbl_1_rodata_C68;
extern f32 lbl_1_rodata_C70;
extern f32 lbl_1_rodata_AF4;

/* Swings the actor around the field anchor on its Y axis; f48 is the angle, fA8 its rate. Sets the flag when the
   swing reaches its end (fA4 selects which limit), then arms fB9 and loads the state delegate. */
void fn_1_15ABC(M745ACTOR *thisP)
{
    M745FIELD *field;
    void *s0;
    void *s1;
    s32 side;
    Vec o;
    Vec d;
    Vec tmp;
    Mtx m;
    M745DELEGATE dl;
    u8 done;

    s0 = lbl_1_bss_4;
    s1 = s0;
    field = s1;
    side = (thisP->pos.x < lbl_1_rodata_AF4) ? 0 : 1;
    fn_1_8A3C(&tmp, field, side);
    o = tmp;
    PSVECSubtract(&lbl_1_rodata_C3C[side], &o, &d);
    PSMTXRotRad(m, 'y', lbl_1_rodata_C54 * thisP->f48);
    PSMTXMultVec(m, &d, &d);
    PSVECAdd(&d, &o, &thisP->pos);
    done = 0;
    if (thisP->fA4 == 0) {
        thisP->f48 += thisP->fA8;
        thisP->fA8 = thisP->fA8 + lbl_1_rodata_C58;
        if (thisP->f48 < lbl_1_rodata_C60) {
            thisP->f48 = lbl_1_rodata_C60;
            done = 1;
        }
    } else {
        thisP->f48 += thisP->fA8;
        thisP->fA8 = thisP->fA8 + lbl_1_rodata_C68;
        if (thisP->f48 > lbl_1_rodata_C70) {
            thisP->f48 = lbl_1_rodata_C70;
            done = 1;
        }
    }
    if (done) {
        thisP->fB9 = 1;
        fn_1_16B04((u8 *)thisP);
        dl = lbl_1_data_8E4;
        thisP->state = dl;
    }
}

extern Vec lbl_1_rodata_C74[];
extern f32 lbl_1_rodata_CA4;
extern f64 lbl_1_rodata_CA8;
extern f32 lbl_1_rodata_CB0;
extern f32 lbl_1_rodata_CB4;
extern s32 lbl_1_data_8F0[];
extern M745DELEGATE lbl_1_data_8F8;

/* Phase 0 aims the puff home vector and fires the sparkles; phase 1 drifts the actor toward home, decays f44/f48/f88
   and lands it back at the home point once it is close enough; phase 2 hides the puff and arms the state delegate. */
void fn_1_15CC4(M745ACTOR *thisP)
{
    void *s0;
    void *s1;
    Vec dv;
    Vec tmp;
    M745DELEGATE dl;
    void *volatile fld;
    u8 landed = 0;
    s32 idx;
    f32 dist;
    f32 len;
    f32 d;

    s0 = lbl_1_bss_4;
    s1 = s0;
    fld = s1;

    switch (thisP->phase) {
    case 0:
        idx = thisP->base + (thisP->flags & 2);
        thisP->home.x = lbl_1_rodata_C74[idx].x;
        thisP->home.y = lbl_1_rodata_C74[idx].y;
        thisP->home.z = lbl_1_rodata_C74[idx].z;
        PSVECSubtract(&thisP->home, &thisP->pos, &thisP->vC0);
        len = PSVECMag(&thisP->vC0);
        thisP->fBC = len;
        PSVECScale(&thisP->vC0, &thisP->vC0, lbl_1_rodata_CA4);
        fn_1_3410(thisP->puff, &thisP->pos);
        thisP->phase++;
        /* fall through */
    case 1:
        thisP->pos.x = thisP->pos.x + thisP->vC0.x;
        thisP->pos.y = thisP->pos.y + thisP->vC0.y;
        thisP->pos.z = thisP->pos.z + thisP->vC0.z;
        thisP->f44 = (f32)(thisP->f44 + lbl_1_rodata_CA8 * (lbl_1_rodata_C28 * -thisP->f44));
        thisP->f48 = (f32)(thisP->f48 + lbl_1_rodata_CA8 * (lbl_1_rodata_C28 * -thisP->f48));
        thisP->f88 = (f32)(thisP->f88 + lbl_1_rodata_C20 * (lbl_1_rodata_C28 * (lbl_1_rodata_CB0 - thisP->f88)));
        fn_1_2A528((M745MODELREC *)((u8 *)thisP + 0x10), thisP->f88);
        tmp.x = thisP->pos.x;
        tmp.y = thisP->pos.y;
        tmp.z = thisP->pos.z;
        PSVECSubtract(&thisP->home, &tmp, &dv);
        d = PSVECMag(&dv);
        dist = d;
        if (dist < lbl_1_rodata_CB4) {
            idx = thisP->base + (thisP->flags & 2);
            thisP->pos.x = lbl_1_rodata_C74[idx].x;
            thisP->pos.y = lbl_1_rodata_C74[idx].y;
            thisP->pos.z = lbl_1_rodata_C74[idx].z;
            landed = 1;
        }
        fn_1_338C(thisP->puff, &thisP->pos);
        if (!landed) {
            return;
        }
        fn_1_20DCC(2, 2, (s32 *)&thisP->pos, lbl_1_rodata_AF4);
        thisP->fB9 = 1;
        fn_1_18528(lbl_1_data_8F0[thisP->f74]);
        thisP->phase++;
        /* fall through */
    case 2:
        fn_1_35A4(thisP->puff);
        dl = lbl_1_data_8F8;
        thisP->state = dl;
        thisP->phase++;
        break;
    }
}

extern M745DELEGATE lbl_1_data_930;

/* Landing tick: while fA0 is set, falls the actor (vel, gravity on vel.y), and on touching the floor at lbl_1_data_88C
   stops it, runs the landing effect fn_1_2C24 and arms the state delegate. f44 eases toward C38 every tick. */
void fn_1_16454(M745ACTOR *thisP)
{
    Vec start;
    Vec disp;
    M745DELEGATE dl;

    if (thisP->fA0 != 0) {
        start = thisP->pos;
        disp = thisP->vel;
        thisP->vel.y = thisP->vel.y + -lbl_1_bss_6C;
        disp.y = lbl_1_rodata_AF0 * (disp.y + thisP->vel.y);
        PSVECAdd(&disp, &thisP->pos, &thisP->pos);
        thisP->f44 = (f32)(thisP->f44 + lbl_1_rodata_C30 * (lbl_1_rodata_C28 * (lbl_1_rodata_C38 - thisP->f44)));
        if (!(thisP->pos.y >= lbl_1_data_88C)) {
            thisP->pos.y = lbl_1_data_88C;
            thisP->vel.x = lbl_1_rodata_AF4;
            thisP->vel.y = lbl_1_rodata_AF4;
            thisP->vel.z = lbl_1_rodata_AF4;
            fn_1_2C24((M745FX *)thisP->fx, &thisP->pos);
            dl = lbl_1_data_930;
            thisP->state = dl;
        }
    }
}

extern f32 lbl_1_rodata_CCC;
extern M745DELEGATE lbl_1_data_990;
extern f32 lbl_1_rodata_BF8;
extern f32 lbl_1_rodata_CD4;

/* Gated throw: runs only when the key read through src+8 matches the key from f70. Then the same count-and-scale
   launch as fn_1_16B4C, arms fA0 and the model, sets f80/f84/f88, and arms the state delegate. The key is f70 % 16
   (the owner number without the +0x10 side flag). */
void fn_1_16DEC(M745ACTOR *thisP, M745EVMSG *msg)
{
    Vec r;
    M745DELEGATE dl;
    Vec d;
    Vec p;
    f32 vel;
    f32 prev;
    f32 dist;
    s32 n;
    s32 want;

    want = *msg->c;
    if (thisP->f70 % 16 != want) {
        return;
    }
    thisP->fB9 = 0;
    vel = lbl_1_rodata_CCC;
    p = thisP->pos;
    n = 0;
    while (p.y > lbl_1_rodata_AF4) {
        prev = vel;
        vel = vel + -lbl_1_bss_6C;
        prev = lbl_1_rodata_AF0 * (vel + prev);
        p.y = p.y + prev;
        n++;
    }
    PSVECSubtract(&thisP->home, &thisP->pos, &d);
    dist = lbl_1_rodata_AF8 / (f32)n;
    PSVECScale(&d, &d, dist);
    d.y = lbl_1_rodata_CCC;
    r = d;
    thisP->vel.x = r.x;
    thisP->vel.y = r.y;
    thisP->vel.z = r.z;
    thisP->fA0 = 1;
    fn_1_2A24C((M745MODELREC *)((u8 *)thisP + 0x10), 1);
    thisP->f88 = lbl_1_rodata_AF4;
    thisP->f80 = lbl_1_rodata_AF4;
    thisP->f84 = (thisP->f70 < 0x10) ? lbl_1_rodata_BF8 : lbl_1_rodata_CD4;
    dl = lbl_1_data_990;
    thisP->state = dl;
}

extern f32 lbl_1_bss_68;
extern f32 lbl_1_data_888;
extern f32 lbl_1_rodata_CD8;

/* Derives the gravity step lbl_1_bss_6C (a per-frame vel.y drop) from lbl_1_data_888 through lbl_1_bss_68. */
void fn_1_171B4(void)
{
    lbl_1_bss_68 = (f32)(lbl_1_rodata_C28 * (lbl_1_rodata_C28 * lbl_1_data_888));
    lbl_1_bss_6C = lbl_1_rodata_CD8 * lbl_1_bss_68;
}
extern M745DELEGATE lbl_1_data_96C;
extern f32 lbl_1_rodata_AF8;

/* Rise and settle: while the actor is above the floor (pos.y > AF4) the vel.y decays and pos.y gets the summed step;
   the count of steps sets the spread of the vel vector, which is then scaled and written to vel, arming state. */
void fn_1_16B4C(M745ACTOR *thisP)
{
    Vec r;
    M745DELEGATE dl;
    Vec d;
    Vec p;
    f32 vel;
    f32 prev;
    f32 dist;
    s32 n;

    if (thisP->fA0 != 0) {
        vel = lbl_1_rodata_CCC;
        p = thisP->pos;
        n = 0;
        while (p.y > lbl_1_rodata_AF4) {
            prev = vel;
            vel = vel + -lbl_1_bss_6C;
            prev = lbl_1_rodata_AF0 * (vel + prev);
            p.y = p.y + prev;
            n++;
        }
        PSVECSubtract(&thisP->home, &thisP->pos, &d);
        dist = lbl_1_rodata_AF8 / (f32)n;
        PSVECScale(&d, &d, dist);
        d.y = lbl_1_rodata_CCC;
        r = d;
        thisP->vel.x = r.x;
        thisP->vel.y = r.y;
        thisP->vel.z = r.z;
        dl = lbl_1_data_96C;
        thisP->state = dl;
    }
}
extern M745DELEGATE lbl_1_data_918;
extern M745DELEGATE lbl_1_data_924;
extern s32 lbl_1_data_910[];

/* Item step on a claim or a throw: a claim (claim == 1) marks the item, records the slot and the side's field entry
   (fn_1_8218, fn_1_8710) and switches busy to lbl_1_data_918; otherwise the item is launched from its pos toward
   goal, the flight length is counted under gravity as in fn_1_165E8 (starting at lbl_1_rodata_CCC), it sets vel and
   the side's table entry is looked up (fn_1_18528), and busy is set to lbl_1_data_924. Only alive items are stepped. */
void fn_1_161DC(M745ITEM *thisP, s32 volatile slot, u8 volatile claim)
{
    M745DELEGATE dl2;
    Vec vv;
    M745DELEGATE dl;
    M745FIELD *f0;
    M745FIELD *f1;
    M745FIELD *field;
    Vec d;
    Vec tmp;
    f32 v;
    f32 prev;
    f32 scale;
    s32 count;

    if (thisP->alive != 0) {
        if (claim == 1) {
            thisP->f8D = 1;
            thisP->slot98 = slot;
            f0 = lbl_1_bss_4;
            f1 = f0;
            field = f1;
            thisP->r9C = fn_1_8218(field, thisP->slot98 / 2);
            fn_1_8710(field, thisP->side, thisP->owner, 0);
            dl2 = lbl_1_data_918;
            thisP->busy = dl2;
        } else {
            v = lbl_1_rodata_CCC;
            tmp = thisP->pos;
            count = 0;
            while (tmp.y > lbl_1_rodata_AF4) {
                prev = v;
                v = v + (-lbl_1_bss_6C);
                prev = lbl_1_rodata_AF0 * (v + prev);
                tmp.y = tmp.y + prev;
                count++;
            }
            PSVECSubtract(&thisP->goal, &thisP->pos, &d);
            scale = lbl_1_rodata_AF8 / (f32)count;
            PSVECScale(&d, &d, scale);
            d.y = lbl_1_rodata_CCC;
            vv = d;
            thisP->vel.x = vv.x;
            thisP->vel.y = vv.y;
            thisP->vel.z = vv.z;
            fn_1_18528(lbl_1_data_910[thisP->side]);
            dl = lbl_1_data_924;
            thisP->busy = dl;
        }
    }
}

void fn_1_161B0(void *thisP);

/* fn_1_DC40 <- m737DLL:fn_1_AA20 */
/* Release the panel: claim it (rumble, count it for the side) when the button was pressed and it is free. */
void fn_1_DC40(M745UNIT *thisP)
{
    M745ACTOR *cell;
    u8 claimed;
    M745FIELD *field;
    u8 c0;
    u8 c1;
    M745FIELD *f0;
    M745FIELD *f1;

    fn_1_15A18((M745ITEM *)thisP->cell, 0, thisP->side);
    cell = thisP->cell;
    c0 = cell->f8D;
    c1 = c0;
    claimed = c1;
    if (thisP->pressed == 1 && !claimed) {
        fn_1_161DC((M745ITEM *)thisP->cell, thisP->slot, 1);
        omVibrate(thisP->player, 20, 4, 4);
        f0 = lbl_1_bss_4;
        f1 = f0;
        field = f1;
        fn_1_81C8(field, thisP->side);
    } else {
        fn_1_161DC((M745ITEM *)thisP->cell, thisP->slot, 0);
    }
    fn_1_161B0(thisP->cell);
    thisP->cell = 0;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_161B0(void *thisP)
{
    if (((u8 *)thisP)[0xA0] != 0 && ((u8 *)thisP)[0x8D] != 1) {
        ((u8 *)thisP)[0x7C] = 0;
        ((u8 *)thisP)[0xB8] = 0;
    }
}

M745VTBLOBJ *fn_1_170FC(M745VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_9AC;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_100;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
/* fn_1_1721C <- m777DLL fn_1_9330 */
void fn_1_1721C(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_17620(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* fn_1_172D0 <- m777DLL fn_1_93E4 */
/* Same for the 4 players, keeps the first 2. */
void fn_1_172D0(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_17620(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* fn_1_173AC <- m777DLL fn_1_94C0 */
/* Same, keeps all 4 (two identical copies). */
void fn_1_173AC(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_17620(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* fn_1_17488 <- m777DLL fn_1_94C0 */
/* Same, keeps all 4 (two identical copies). */
void fn_1_17488(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_17620(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* fn_1_17564 <- m777DLL fn_1_9678 */
/* Sorts all 8 players in place (the world setup uses it to get the slot order). */
void fn_1_17564(u32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_17620((s32 *)out, (s32 *)out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

/* fn_1_17620 <- m741DLL fn_1_AB80 */
#pragma dont_inline on
/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_C0. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17620 {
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
extern "C" void fn_1_18088(s32 *first, s32 *last);
extern "C" void fn_1_17884(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_17974(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_17CA0(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_78;
extern "C" s8 lbl_1_bss_7C;
extern "C" void fn_1_17620(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_18088(first, last);
            return;
        }
        if (!lbl_1_bss_7C) { /* the static sample offset is set on the first use */
            lbl_1_bss_78 = -4;
            lbl_1_bss_7C = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_78 % 5);
        if (++lbl_1_bss_78 >= 5) {
            lbl_1_bss_78 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_78 % cycle);
        if (++lbl_1_bss_78 >= 5) {
            lbl_1_bss_78 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_17884(left, right, pivot);
        sort_less before;
        left = fn_1_17974(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_17CA0(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_17620(first, left);
            first = left;
        } else {
            fn_1_17620(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

/* fn_1_17884 <- m741DLL fn_1_ADE4 */
/* Median of three: orders *a, *b, *c so the median ends up in *c. */
void fn_1_17884(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M745_ISWAP(a, b);
        } else {
            if (*b < *a) {
                M745_ISWAP(a, b);
            }
            if ((u8)ac) {
                M745_ISWAP(b, c);
            } else {
                M745_ISWAP(a, c);
            }
        }
    }
}

/* fn_1_17974 <- m781DLL fn_1_C91C */
#pragma dont_inline off
/* Partition with the predicate x < *piv. */
#pragma cplusplus on
namespace std {
namespace __fn_1_17974 {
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
extern "C" s32 *fn_1_17974(s32 *first, s32 *last, const before_pivot &pred)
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
#pragma dont_inline reset

/* fn_1_17CA0 <- m781DLL fn_1_CC48 */
#pragma dont_inline off
/* Same partition with the predicate !(*piv < x). */
#pragma cplusplus on
namespace std {
namespace __fn_1_17CA0 {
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
extern "C" s32 *fn_1_17CA0(s32 *first, s32 *last, const not_after_pivot &pred)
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
#pragma dont_inline reset

/* fn_1_18088 <- m741DLL fn_1_B5E8 */
/* Selection sort. */
void fn_1_18088(s32 *first, s32 *last)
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
                M745_ISWAP(m3, first);
            }
            first++;
        }
    }
}


#pragma dont_inline off
HU3D_CAMERA *fn_1_18128(u16 mask)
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
#pragma dont_inline reset

#pragma dont_inline off
M745SNDVIEW *fn_1_1818C(u16 mask)
{
    s32 i;
    M745SNDVIEW *v;

    v = lbl_1_data_9C0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_9C0;
}
#pragma dont_inline reset

#pragma dont_inline off
/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_181F0(Vec *pos, Vec *out, HU3D_CAMERA *cam, M745SNDVIEW *view)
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
#pragma dont_inline reset

#pragma dont_inline off
/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_18344(f32 dist)
{
    M745RANGE *r = &lbl_1_data_A80;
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
#pragma dont_inline reset

#pragma dont_inline off
/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_18438(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_18528(s32 id)
{
    return HuAudFXPlay(id);
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_18550(s32 id)
{
    HuAudFXStop(id);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_18578(s32 lo, s32 hi, f32 far, f32 near)
{
    M745RANGE *r = &lbl_1_data_A80;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_185A4(void)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_185A8(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M745SNDVIEW *v;
    s32 i;

    v = lbl_1_data_9C0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* View layouts by player count / split mode. */
void fn_1_18608(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_185A8(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_185A8(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_185A8(1, 0x30, 0x40, 0.59999996f);
        fn_1_185A8(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_185A8(5, 0x30, 0x40, 1.2f);
        fn_1_185A8(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_185A8(1, 0x30, 0x38, 0.29999998f);
        fn_1_185A8(2, 0x38, 0x40, 0.29999998f);
        fn_1_185A8(4, 0x40, 0x48, 0.29999998f);
        fn_1_185A8(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_18A30(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_18128(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_18344(PSVECMag(&d));
}
#pragma dont_inline reset

#pragma dont_inline off
s16 fn_1_18BB4(u16 mask, Vec *pos)
{
    M745SNDVIEW *view = fn_1_1818C(mask);
    Vec out;

    M745_Proj(pos, &out, fn_1_18128(mask), view);
    return fn_1_18438(&out.x, (s32 *)view);
}
#pragma dont_inline reset

#pragma dont_inline off
/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_18E4C(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M745SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_1818C(mask);
    dist = M745_Proj(pos, &out, fn_1_18128(mask), view);
    *vol = (s16)fn_1_18344(dist);
    *pan = fn_1_18438(&out.x, (s32 *)view);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1922C(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_18BB4(mask, pos));
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_194EC(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_18BB4(mask, pos), delay);
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_197B4 {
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
extern "C" CameraSoundParam lbl_1_data_9C0[16];
extern "C" SoundVolumeCurve lbl_1_data_A80;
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
    CameraSoundParam *param = lbl_1_data_9C0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_9C0;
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
    SoundVolumeCurve *param = &lbl_1_data_A80;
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
extern "C" void fn_1_197B4(u16 mask, s32 id, const Vec *source)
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
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19BAC {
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
extern "C" CameraSoundParam lbl_1_data_9C0[16];
extern "C" SoundVolumeCurve lbl_1_data_A80;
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
    CameraSoundParam *param = lbl_1_data_9C0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_9C0;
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
    SoundVolumeCurve *param = &lbl_1_data_A80;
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
extern "C" void fn_1_19BAC(u16 mask, s32 id, const Vec *source, u16 delay)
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
#pragma dont_inline reset

#pragma dont_inline off
s16 fn_1_19FAC(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_18BB4(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_1A27C(u16 mask, s32 id, Vec *pos)
{
    CharModelVoicePanSet(id, fn_1_18BB4(mask, pos));
}
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_1A53C(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_18128(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_18344(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1A6DC(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_18128(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_18344(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A874 {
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
extern "C" CameraSoundParam lbl_1_data_9C0[16];
extern "C" SoundVolumeCurve lbl_1_data_A80;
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
    CameraSoundParam *param = lbl_1_data_9C0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_9C0;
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
    SoundVolumeCurve *param = &lbl_1_data_A80;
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
extern "C" void fn_1_1A874(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* ---- r1p6 end ---- */

s32 fn_1_1ACC0(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Sprite cache: lazily creates the map. */
void fn_1_1ACF8(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;
    u8 cmp[2];

    m = lbl_1_bss_80;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_80 = self;
            base = self;
            fn_1_1BAA4(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_1AD78(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1B638(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1ADFC(void)
{
    SPRCACHE *t = lbl_1_bss_80;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_1B638(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_80 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_1AE98(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_80;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_1B52C(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(REGPAIR *)fn_1_1B404((SPRCACHE *)((REGMAP *)m), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Sprite cache: lazily creates the map. */
void fn_1_1AF58(void)
{
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;
    u8 cmp[2];

    m = lbl_1_bss_80;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_80 = self;
            base = self;
            fn_1_1BAA4(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1AFD8(void)
{
    SPRCACHE *t = lbl_1_bss_80;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_1B638(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_80 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
typedef struct M783TIter_s {
    SPRNODE *n;
} M745TIT;

void fn_1_1B074(s32 *ids, s32 volatile count)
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
        a = lbl_1_bss_80;
        b = a;
        m = b;
        m2 = m;
        fn_1_1B52C(&it.n, m2, &k);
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
            vp = (ANIMDATA **)&fn_1_1B404(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
ANIMDATA *fn_1_1B164(s32 id)
{
    M745TIT end;
    M745TIT it;
    M745TIT cur;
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
        SPRCACHE *a = lbl_1_bss_80;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    (struct M783TNode_s *)fn_1_1B52C((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_1B404((SPRCACHE *)m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B240 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_1B52C(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_1B404(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_1B52C(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_1B404(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_80;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_80;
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
extern "C" void fn_1_1B240(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_1B388(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1B638(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B404 {
extern "C" __int_map::node *fn_1_1BAE4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1B404(__int_map *self, const s32 &key)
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
        return fn_1_1BAE4(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1B52C {
extern "C" __iterator fn_1_1B52C(__int_map *self, const s32 &key)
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
#pragma dont_inline reset

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
SPRX_ERASE(fn_1_1B638, fn_1_1BAA0, fn_1_1C2A8, fn_1_1BA98, fn_1_1C280, fn_1_1C27C, fn_1_1C278)
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_1BA98(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_1BAA0(SPRCACHE *m)
{
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1BAA4(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
#pragma dont_inline reset

#pragma dont_inline on
/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BAE4 {
extern "C" char lbl_1_data_AAB[];
extern "C" void fn_1_1BC4C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_A90[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_AAB> __map_lbl_1_data_AAB;
extern "C" __map_lbl_1_data_AAB::node *fn_1_1BAE4(__map_lbl_1_data_AAB *self, __map_lbl_1_data_AAB::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_A90);
    }
    __map_lbl_1_data_AAB::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1BC4C(added, self->root());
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BC4C {
extern "C" void fn_1_1C154(__node_base *p, __node_base *&root);
extern "C" void fn_1_1C08C(__node_base *p, __node_base *&root);
extern "C" void fn_1_1BC4C(__node_base *p, __node_base *root)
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
                    fn_1_1C154(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_1C08C(p->parent->parent, root);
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
                    fn_1_1C08C(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_1C154(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* Right rotation: the left child moves up. */
void fn_1_1C08C(SPRNODE *x, SPRNODE **root)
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
#pragma dont_inline reset

#pragma dont_inline off
/* Left rotation: the right child moves up. */
void fn_1_1C154(SPRNODE *x, SPRNODE **root)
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
#pragma dont_inline reset

#pragma dont_inline on
GAMESHELL *fn_1_1C21C(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_80 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1C278(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1C27C(SPRCACHE *m)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1C280(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1C2A8(SPRCACHE *m, SPRPAIR *p)
{
}
#pragma dont_inline reset

#pragma dont_inline off
/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_1C2AC(s32 size)
{
    void *p;

    switch (lbl_1_rodata_D60) {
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
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1C330(void)
{
    if (lbl_1_bss_88 == 0) {
        s32 size = lbl_1_rodata_570;
        void *mem;

        switch (lbl_1_rodata_D60) {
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
            lbl_1_bss_88 = fn_1_1C828(m2, size);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1C3FC(s32 a, s32 b, M745PNODE *node)
{
    node->next = ((M745PNODE **)lbl_1_bss_90)[0];
    node->b = b;
    node->a = a;
    ((M745PNODE **)lbl_1_bss_90)[0] = node;
}
#pragma dont_inline reset

#pragma dont_inline off
/* Runs and clears the deferred destructor list (nodes pushed by fn_1_1C3FC). */
void fn_1_1C424(void)
{
    M745PNODE *n;

    while ((n = ((M745PNODE **)lbl_1_bss_90)[0]) != 0) {
        ((M745PNODE **)lbl_1_bss_90)[0] = n->next;
        ((void (*)(s32, s32))n->b)(n->a, -1);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Delegate is-set test. */
asm s32 fn_1_1C484(M745DELEGATE *m)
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
asm s32 fn_1_1C4B4(M745DELEGATE *a, M745DELEGATE *b)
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
asm void fn_1_1C4F0(void)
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
asm void fn_1_1C524(void)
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
asm void fn_1_1C558(void)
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
asm void fn_1_1C580(void)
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
M745DELEGATE *fn_1_1C5A8(s32 adj, M745DELEGATE *src, M745DELEGATE *dst)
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

    if (lbl_1_bss_88 == 0) {
        fn_1_1C330();
    }
    p = fn_1_1CA18(lbl_1_bss_88, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_AC8, lbl_1_data_AD4, 0x20);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
void *fn_1_1C64C(u32 size)
{
    void *p;

    if (lbl_1_bss_88 == 0) {
        fn_1_1C330();
    }
    p = fn_1_1CA18(lbl_1_bss_88, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_AC8, lbl_1_data_AD4, 0x20);
    return p;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
void OpDelete(void *ptr)
{
    lbl_1_bss_88 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_ADC, lbl_1_data_AD4, 0x26);
    fn_1_1C878(lbl_1_bss_88, ptr);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1C730(void *ptr)
{
    lbl_1_bss_88 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_ADC, lbl_1_data_AD4, 0x26);
    fn_1_1C878(lbl_1_bss_88, ptr);
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_1C794(OPHEAP *h, HEAPBLK *blk, s32 size)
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
#pragma dont_inline reset

#pragma dont_inline off
OPHEAP *fn_1_1C828(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_1C9A0(h, (u8 *)h + 0xC, size);
    return h;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1C878(OPHEAP *h, void *p)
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
        fn_1_1C95C(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_1C95C(h, blk);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1C95C(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1C9A0(OPHEAP *h, void *base0, s32 size)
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
#pragma dont_inline reset
#pragma dont_inline on
/* Allocates n bytes rounded up to 32 plus a 32-byte header from the heap. */
void *fn_1_1CA18(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_1C794(h, fn_1_1CA80(h, n), n);
}
#pragma dont_inline reset

#pragma dont_inline off
HEAPBLK *fn_1_1CA80(OPHEAP *h, s32 size)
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

#pragma dont_inline off
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_1CAD8(M745LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1CEBC(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1CB9C(M745LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1CEBC(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1CDF4(M745LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1CE60(M745LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1CEBC(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}
#pragma dont_inline reset

#pragma dont_inline off
/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_1CEBC(M745LOOK *look, Vec *x, Vec *y, Vec *z)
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
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1CF64(M745LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1CFB8(M745LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_1D020(look, &d);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1D020(M745LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}
#pragma dont_inline reset

#pragma dont_inline off
/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_1D074(void *p)
{
#define LK ((M745LOOK *)p)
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
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1D108(M745LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}
#pragma dont_inline reset

#pragma dont_inline off
/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_1D174(M745LOOK *look, Vec *a, Vec *b, f32 t)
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
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1D22C(M745CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_1D26C(M745CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1D2AC(M745LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (0)
f32 fn_1_1D2E4(M745LOOK *look, void *b, M745VEC *list)
{
    M745SOLVE s;
    M745SOLVE *sp = &s;
    M745VEC *va = &sp->a;
    M745VEC *va2 = va;
    M745VEC *vb;
    M745VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_1D7F8(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_5EF0(&s.a, 0);
    return res;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (0)
M745SOLVE *fn_1_1D3B0(M745SOLVE *s, s16 del)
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
                fn_1_5EF0(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M745INTVEC *fn_1_1D47C(M745INTVEC *thisP, s16 del)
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
M745INTVEC *fn_1_1D510(M745INTVEC *thisP, s16 del)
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
f32 fn_1_1D59C(M745LOOK *look, void *b, void *target)
{
    M745SOLVE s;
    M745VEC list;
    M745VEC *lp = &list;
    M745VEC *lp2;
    M745SOLVE *sp;
    M745VEC *va;
    M745VEC *va2;
    M745VEC *vb;
    M745VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_1E4D8(lp2, 1, (s32 *)&target);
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
    fn_1_1D7F8(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_5EF0(&s.a, 0);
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
M745INTVEC *fn_1_1D6D8(M745INTVEC *thisP, s16 del)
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
M745INTVEC *fn_1_1D76C(M745INTVEC *thisP, s16 del)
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

#pragma dont_inline off
/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_1D7F8(M745SOLVE *s, M745LOOK *look, void *b, M745VEC *arr)
{
    if (fn_1_1D888(s, look, arr) > 0) {
        fn_1_1DA50(s, b);
        fn_1_1DBF0(s);
        fn_1_1DEC8(s);
        fn_1_1DF9C(s, b);
        fn_1_1E2AC(s, look);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Collects the sphere centers and radii into the solver and moves them into view space. */
extern f32 lbl_1_rodata_E44;
s32 fn_1_1D888(M745SOLVE *s, M745LOOK *look, M745VEC *arr)
{
    f32 r;
    M745SPHERE **volatile ptmp;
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
    M745SPHERE *sp;
    M745SPHERE ***pd;
    M745SPHERE **pp;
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
    fn_1_5F7C(&s->a);
    s->b.count = 0;
    fn_1_1E704(&s->a, cnt);
    fn_1_1E5D0(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M745SPHERE ***)&arr->data;
        ptmp = (M745SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_E44) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_5940(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M745INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
#pragma dont_inline reset

#pragma dont_inline off
/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1DA50 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_E48; /* one half */
template <class T> inline T cameraMin(T first, T second) { return first < second ? first : second; }
struct CameraPerspective {
    /* 0x00 */ f32 width;
    /* 0x04 */ f32 height;
    /* 0x08 */ f32 marginLeft;
    /* 0x0C */ f32 marginRight;
    /* 0x10 */ f32 marginTop;
    /* 0x14 */ f32 marginBottom;
    /* 0x18 */ f32 fovRadians;
};
template <class T> struct CameraList {
    /* 0x0 */ u32 capacity;
    /* 0x4 */ u32 count;
    /* 0x8 */ T *data;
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
    /* 0x00 */ f32 distance;
    /* 0x04 */ f32 view[3][4];
    /* 0x34 */ CameraList<__vec3> centers;
    /* 0x40 */ FloatList radii;
    /* 0x4C */ f32 targetDepth;
    /* 0x50 */ f32 aspect;
    /* 0x54 */ f32 halfFovTangent;
    /* 0x58 */ f32 horizontalSlope;
    /* 0x5C */ f32 verticalSlope;
};
extern "C" void fn_1_1DA50(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_E48);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* Bounding box (in view space at the nearest depth) of all spheres. */
#pragma cplusplus on
/* C++ views for the fitter: its sphere centers and radii are std::vectors, and the extents use min/max templates. */
template <class T> class FitVector {
public:
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ T *items;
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
extern "C" void fn_1_1DBF0(M745SOLVE *s)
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
#pragma dont_inline reset

#pragma dont_inline off
/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_1DEC8(M745SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M745_Max2(s->sx, s->sy);
}
#pragma dont_inline reset

#pragma dont_inline off
/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_1DF9C(M745SOLVE *s, void *b)
{
#define vp ((M745VPORT *)b)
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
        k = M745_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M745_Clamp01(vp->biasX);
        s->xmin = s->xmin - k * extra;
        s->xmax = s->xmax + (1.0 - k) * extra;
    }
    s->xmin = s->xmin - s->sx * (*ml / mx);
    s->xmax = s->xmax + s->sx * (*mr / mx);
    s->ymax = s->ymax + s->sy * (*mt / my);
    s->ymin = s->ymin - s->sy * (*mb / my);
#undef vp
}
#pragma dont_inline reset

#pragma dont_inline off
/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_1E2AC(M745SOLVE *s, M745LOOK *look)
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

#pragma dont_inline off
/* Default viewport: 576x480 area, margins 16/16/40/40, 45 degree fov, 0.5 bias. */
void fn_1_1E374(M745VPORT *v)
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
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1E408(M745VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_E6C * v->fov, near, far, v->w / v->h);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1E480(M745VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_E70 * v->fov;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1E4D8 {
extern "C" char lbl_1_data_B05[];
extern "C" char lbl_1_data_AF0[];
extern "C" void fn_1_1E4D8(__vector<u32, lbl_1_data_B05> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_AF0);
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

/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E5D0 {
extern "C" char lbl_1_data_B05[];
extern "C" char lbl_1_data_B3C[];
extern "C" void fn_1_1E5D0(__vector<u32, lbl_1_data_B05> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_B3C);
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

/* vector<Vec>::reserve(n). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E704 {
extern "C" char lbl_1_data_B05[];
extern "C" char lbl_1_data_B3C[];
extern "C" void fn_1_1E704(__vector<__vec3, lbl_1_data_B05> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_B3C);
        }
        __vector<__vec3, lbl_1_data_B05> temporary(self->allocator_ref());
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
#pragma inline_depth (0)
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M745CAMMOTION *fn_1_1E928(M745CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_261A4((struct M745Obj_s *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_B60;
    thisP->vtbl = lbl_1_data_B60 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1EA50(thisP, bit);
    fn_1_2A214((M745MODELREC *)thisP, 0x40000002);
    return thisP;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (0)
M745CAMMOTION *fn_1_1E9C0(M745CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_B60;
        thisP->vtbl = lbl_1_data_B60 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_26280(thisP->base, 0);
        if (thisP != 0) {
            fn_1_2A1CC((M745MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (0)
void fn_1_1EA50(M745CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_2A1CC((M745MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_2A5A8((M745MODELREC *)thisP, 0);
    fn_1_2B370((M745MODELREC *)thisP, lbl_1_rodata_E78, 1);
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma dont_inline on
void fn_1_1EADC(M745CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_1EB8C(thisP)) {
        s16 m = (s16)(s32)((M745MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma dont_inline on
void fn_1_1EB38(M745CAMMOTION *thisP)
{
    if ((u8)fn_1_1EB8C(thisP)) {
        s16 m = (s16)(s32)((M745MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_1EB8C(M745CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}
#pragma dont_inline reset

#pragma dont_inline off
f32 fn_1_1EBC0(M745CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_E7C;
    }
    return fn_1_2B1E8((M745MODELREC *)thisP) / fn_1_2B2D4((M745MODELREC *)thisP);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1EC38(M745CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_2B518((M745MODELREC *)thisP)) {
        fn_1_2A1CC((M745MODELREC *)thisP, -1);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
asm void fn_1_1EC98(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1EC38
}
#pragma dont_inline reset

#pragma dont_inline off
asm void fn_1_1ECA0(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1E9C0
}
#pragma dont_inline reset

#pragma dont_inline off
M745MODELREC *fn_1_1ECA8(M745MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_2A1CC((M745MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
M745CHAR *fn_1_1ED00(M745CHAR *c, s32 id, s32 arg)
{
    fn_1_29F54((M745MODELREC *)c, id, arg);
    c->id = id;
    {
        M745VEC *m1 = &c->motions;
        M745VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_1ED8C(M745VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1FDD0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_1EDEC(M745VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1FDD0(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
M745CHAR *fn_1_1EE44(M745CHAR *c)
{
    M745CHAR *self = c;

    self->model = -1;
    c->id = -1;
    {
        M745VEC *m1 = &c->motions;
        M745VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}
#pragma dont_inline reset

#pragma dont_inline off
/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1EE9C {
typedef pair<u32, s16> MotionRecord;
template <class T> struct RecordList {
    /* 0x0 */ u32 capacity;
    /* 0x4 */ u32 count;
    /* 0x8 */ T *data;
    T *&storage_ref() { return data; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
};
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
extern "C" void fn_1_1F720(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_1FDD0(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_2A1CC(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 charNo;
    /* 0x08 */ RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_1EE9C(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_1F720(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_1FDD0(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_2A1CC(self, -1);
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

#pragma dont_inline off
void fn_1_1EFB0(M745CHAR *c, s16 del, s32 id)
{
    fn_1_2A1CC((M745MODELREC *)c, del);
    c->id = id;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
/* Creates the char motion for key and caches it. */
void fn_1_1EFF4(M745CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M745MOTENT *pos;
    M745MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M745MOTENT *)*pd + c->motions.count;
    fn_1_1F798(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
/* Creates the motion for every key of a list and records it in the character's motion vector. */
#pragma dont_inline on
void fn_1_1F084(CHAR *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        MOTENT *pos;
        MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = (void **)&c->motions.data;
        pos = (MOTENT *)*pd + c->motions.count;
        fn_1_1F798((M745VEC *)(&c->motions), (M745MOTENT *)pos, 1, (M745MOTENT *)(&ent));
        CharMotionDataClose((s16)c->id);
    }
}
#pragma dont_inline off
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1F13C(M745CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_1F58C(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_2A24C((M745MODELREC *)c, resetBits);
        fn_1_2A214((M745MODELREC *)c, setBits);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1F20C(void *model, s32 anim, f32 a, f32 b, s32 flags)
{
#define c ((M745CHAR *)model)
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
    mot = fn_1_1F58C(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1F2FC(M745CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_1F58C(c, key), attr);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1F338(M745CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}
#pragma dont_inline reset

#pragma dont_inline off
f32 fn_1_1F374(M745CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_EC0;
    }
    return CharMotionTimeGet((s16)c->id);
}
#pragma dont_inline reset

#pragma dont_inline off
f32 fn_1_1F3E0(M745CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}
#pragma dont_inline reset

#pragma dont_inline off
u8 fn_1_1F414(M745CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_1F458(M745CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma dont_inline on
void fn_1_1F494(M745CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M745MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_1F58C(c, key));
}
#pragma dont_inline off
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1F4E8(M745CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1F530(M745CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}
#pragma dont_inline reset

#pragma dont_inline off
u32 fn_1_1F578(M745MOTENT *e, u32 key)
{
    return e->key == key;
}
#pragma dont_inline reset

#pragma dont_inline off
/* Motion id for a key; creates and caches the char motion on first use. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1F58C {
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

extern "C" void fn_1_1F798(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_1F578(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_16FC[];
extern "C" const char *lbl_1_data_13EC[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_1F798(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_1F58C(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_1F578), dataNum));
    if (record == last) {
        printf(lbl_1_data_16FC, lbl_1_data_13EC[u16(dataNum)]);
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

#pragma dont_inline off
void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_1F720(M745MOTENT *it, M745MOTENT *last, M745KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
#define M745_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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

/* vector<M745MOTENT>::insert(pos, n, val) */
void fn_1_1F798(M745VEC *v, M745MOTENT *volatile pos, u32 n, M745MOTENT *val) // MATCH HACK
{
    M745MOTENT *val2;
    M745MOTENT *end;
    M745MOTENT *p;
    M745MOTENT *p1;
    M745MOTENT *q1;
    M745MOTENT *q2;
    M745MOTENT *pf;
    M745MOTENT *r19;
    M745MOTENT *r18;
    M745MOTENT *r17;
    M745MOTENT *q;
    M745VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M745MOTENT *volatile pe;
    volatile u32 newCount;
    M745MOTENT *volatile oldEnd;
    volatile u32 kk;
    M745VEC *volatile vp;
    M745VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M745MOTENT *volatile bs;
    M745MOTENT *volatile bd;


    M745MOTENT *volatile rl1;
    M745MOTENT *volatile rl2;
    M745MOTENT *volatile rl3;
    void *volatile dl;
    M745MOTENT *volatile t_c0;
    M745MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M745VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M745VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M745MOTENT *volatile t_90;
    M745MOTENT *volatile t_8c;
    M745MOTENT *volatile t_88;
    M745MOTENT *volatile t_84;
    M745MOTENT *volatile t_80;
    M745MOTENT *volatile t_7c;
    M745MOTENT *volatile t_78;
    M745MOTENT *volatile t_74;
    M745MOTENT *volatile t_70;
    M745MOTENT *volatile t_6c;
    M745MOTENT *volatile t_68;
    M745MOTENT *volatile t_64;
    M745MOTENT *volatile t_60;
    M745VEC *volatile t_5c;
    M745VEC *volatile t_58;
    M745VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M745MOTENT *volatile t_44;
    void **volatile t_40;
    M745MOTENT *volatile t_3c;
    M745MOTENT *volatile t_38;
    M745MOTENT *volatile t_34;
    M745MOTENT *volatile t_30;
    M745MOTENT *volatile t_2c;
    M745MOTENT *volatile t_28;
    M745MOTENT *volatile t_24;
    M745MOTENT *volatile t_20;
    M745MOTENT *volatile t_1c;
    M745MOTENT *volatile t_18;
    M745MOTENT *volatile t_14;
    M745MOTENT *volatile t_10;
    M745MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1724);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M745MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M745_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M745_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M745_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
        nb1 = OpNew(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_1741);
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
        t_3c = (M745MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M745_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M745_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M745_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_1FE5C(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* vector<M745MOTENT> dtor shape: clear, free the buffer, free the object. */
M745VEC *fn_1_1FDD0(M745VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1FE5C(v);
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1FE5C {
extern "C" void fn_1_1FE5C(__vector<__words<2> > *self)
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
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
/* World/event class ctor: base, two temporaries, registers itself in bss_118, clears +0x20/+0x24. */
void *fn_1_1FEB8(M745EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M745VEC vec;
    M745EVHUB *self = p;
    M745VEC *v1;
    M745VEC *v2;

    fn_1_21FD4((SPRCACHE *)&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_24EEC((M745PQ *)&p->queue, &t2, (M745PQ *)&vec);
    fn_1_24468(&vec, 0);
    lbl_1_bss_98 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_F00;
    return p;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
void *fn_1_1FF70(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_24468(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_1FFD8(M745VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_24468(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_20038(M745VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_24468(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_20090(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_216A0((EVMAP *)m, (EVNODE *)*q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
u8 *fn_1_20114(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_98 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_24468((M745VEC *)(p + 0x10), 0);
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

                    fn_1_216A0((struct M745EvMap_s *)p, (struct M745EvNode_s *)*q1);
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
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_201E0 {
extern "C" void fn_1_22014(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_226B4(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_225B0(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_22474(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_226B4(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_225B0(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_22014(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_22474(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_24110(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_214DC(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_21E80(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_214DC(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_21E80(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_201E0(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_24110(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_2038C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_22014((SPRCACHE *)&p->set, (SPRNODE *)*q1);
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
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_20420(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_22014((SPRCACHE *)&p->set, (SPRNODE *)*q1);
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
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
/* Remove a listener functor from every key's set. */
void fn_1_204B4(EVMAP *m, M745FUNCTOR *f)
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

        fn_1_21440(s, &f);
        fn_1_215E8(&it);
    }
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
/* Hub holder ctor: registers itself in bss_11C and news the event hub (bss_118). */
void *fn_1_20544(void *self)
{
    M745EVHUB *hub;

    lbl_1_bss_C = self;
    hub = OpNew(sizeof(M745EVHUB));
    if (hub != 0) {
        M745EVHUB *h = hub;
        M745VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M745EVHUB *h3;
        M745EVHUB *h2;
        M745VEC *v;
        M745VEC *v2;

        h2 = h;
        fn_1_21FD4((SPRCACHE *)((SPRCACHE *)h2), &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_24EEC((M745PQ *)&h->queue, &t2, (M745PQ *)&vec);
        fn_1_24468(&vec, 0);
        lbl_1_bss_98 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_F00;
        h3 = h;
        hub = h3;
    }
    return self;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
/* Hub holder dtor. */
void *fn_1_20618(void *self, s16 del)
{
    if (self != 0) {
        M745EVHUB *tmp = lbl_1_bss_98;
        M745EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_98 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_24468(&hub->queue, 0);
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

                        fn_1_216A0((struct M745EvMap_s *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_C = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
void EngineUpdateA(void)
{
    M745EVHUB *tmp = lbl_1_bss_98;
    M745EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M745VEC *q;

        t = fn_1_24248((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M745QENT *e1 = (M745QENT *)*dp;
            M745QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_207EC(hub, (M745EVMSG *)e);
            fn_1_24DD4(q);
        }
    }
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_207EC {
extern "C" void fn_1_215E8(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_209B4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1760[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_215E8(cursor.position);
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
extern "C" __iterator fn_1_214DC(__channel_map *self, const s32 &key);
extern "C" void fn_1_207EC(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_214DC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_209B4), packet));
            return;
        }
    }
    printf(lbl_1_data_1760, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma cplusplus on
class M745FunctorV {
public:
    virtual ~M745FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" s32 fn_1_209B4(M745FUNCTOR *f, void *arg)
{
    ((M745FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_209F4 {
extern "C" void fn_1_215E8(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_209B4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1760[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_24E58(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_98;
extern "C" const f32 lbl_1_rodata_F00;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_215E8(cursor.position);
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
extern "C" __iterator fn_1_214DC(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_214DC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_209B4), packet));
            return;
        }
    }
    printf(lbl_1_data_1760, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_98; }
extern "C" void fn_1_209F4(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_F00) {
            fn_1_24E58(&owner->queue, EventEntry(packet, owner->current_time + delay));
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
#pragma inline_depth (smart)

#pragma dont_inline off
void fn_1_20C70(void *p)
{
    *(void **)p = &lbl_1_data_100;
    *(void **)p = &lbl_1_data_1798;
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
typedef struct M784EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M745VEC queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB;

void *fn_1_20C8C(void *p, s16 del)
{
    M784EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M784EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;
#define self ((M745FUNCTOR *)p)
    if (self != 0) {
        self->vtbl = &lbl_1_data_1798;
        tmp = lbl_1_bss_98;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M745FUNCTOR *fp;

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

                fn_1_21440(s, &fp);
                fn_1_215E8(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_100;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
void fn_1_20D78(void *f, s32 key)
{
    M745EVHUB *hub;
    M745EVHUB *tmp = lbl_1_bss_98;

    hub = tmp;
    fn_1_201E0(&hub->map, key, f);
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_20DCC {
extern "C" void fn_1_215E8(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_209B4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1760[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_24E58(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_98;
extern "C" const f32 lbl_1_rodata_F00;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_215E8(cursor.position);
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
extern "C" __iterator fn_1_214DC(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_214DC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_209B4), packet));
            return;
        }
    }
    printf(lbl_1_data_1760, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_98; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_F00) {
            fn_1_24E58(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_20DCC(s32 channel, u32 value, void *context, f32 delay)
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
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __SeqLog {
extern "C" void fn_1_215E8(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_209B4(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1760[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_24E58(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_98;
extern "C" const f32 lbl_1_rodata_F00;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_215E8(cursor.position);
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
extern "C" __iterator fn_1_214DC(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_214DC(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_209B4), packet));
            return;
        }
    }
    printf(lbl_1_data_1760, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_98; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_F00) {
            fn_1_24E58(&owner->queue, EventEntry(packet, owner->current_time + delay));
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
#pragma inline_depth (smart)

#pragma dont_inline off
SPRCACHE *fn_1_21348(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_216A0((EVMAP *)m, (EVNODE *)*q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_213C4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_22014(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_21440(FNSET *s, M745FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_226F4(&tmp, s, key);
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

        fn_1_231F4(s, px);
    }
    return 1;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_214DC {
extern "C" __iterator fn_1_214DC(__int_map *self, const s32 &key)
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#define IT ((FNNODE **)itp)
#pragma dont_inline off
/* Tree iterator ++ (works for both node types). */
void fn_1_215E8(void *itp)
{
    if ((*(SPRNODE **)itp)->right != 0) {
        SPRNODE *x = (*(SPRNODE **)itp)->right;
        SPRNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *(SPRNODE **)itp = y;
    } else {
        u32 *pp;
        SPRNODE *a;
        SPRNODE *b;
        u32 *pq;
        SPRNODE *g;
        u32 *pe;
        SPRNODE *h;
        SPRNODE *e;
        SPRNODE *f;

        goto test;
    body:
        pp = &(*(SPRNODE **)itp)->parent;
        a = (SPRNODE *)(*pp & ~1);
        b = a;
        *(SPRNODE **)itp = b;
    test:
        pq = &(*(SPRNODE **)itp)->parent;
        g = (SPRNODE *)(*pq & ~1);
        h = g;
        if (*(SPRNODE **)itp != h->left) {
            goto body;
        }
        pe = &(*(SPRNODE **)itp)->parent;
        e = (SPRNODE *)(*pe & ~1);
        f = e;
        *(SPRNODE **)itp = f;
    }
}
#pragma dont_inline reset

#undef IT
#pragma dont_inline on
#pragma dont_inline off
#pragma optimization_level 0
/* EVMAP subtree erase (post order). */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_22014((SPRCACHE *)s, (SPRNODE *)(c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_22014((SPRCACHE *)s, (SPRNODE *)(c)->right); \
    } \
    fn_1_2429C((SPRCACHE *)fn_1_21E70(s), (SPRPAIR *)&(c)->key); \
    fn_1_24274(fn_1_21E68((SPRCACHE *)s), (c), 1);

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
    fn_1_21E70(s); \
    (void)(b); \
    fn_1_21E68((SPRCACHE *)s); \
    OpDelete(b);

#define FN_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        FN_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        FN_ERASE2(B1, C2, C3) \
    } \
    fn_1_24264((SPRCACHE *)s); \
    (void)(a); \
    fn_1_24260(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_216A0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_216A0(m, (c)->right); \
    } \
    fn_1_242C8(fn_1_21E7C(m), &(c)->pair); \
    fn_1_242A0(fn_1_21E74((SPRCACHE *)m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_21E7C(m); \
    fn_1_2038C(&(b)->pair, -1); \
    fn_1_21E74((SPRCACHE *)m); \
    OpDelete(b);

#define EV_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EV_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EV_ERASE2(B1, C2, C3) \
    } \
    fn_1_24270(m); \
    if (&(a)->pair != 0) { \
        fn_1_24168((SPRCACHE *)&(a)->pair.set, -1); \
    } \
    fn_1_2426C(&m->root); \
    OpDelete(a);

#define s (&n->pair.set)
void fn_1_216A0(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_24268(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    FN_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    OpDelete(n);
}
#undef s
#undef FN_ERASE1
#undef FN_ERASE2
#undef FN_ERASE3
#undef EV_ERASE1
#undef EV_ERASE2
#undef EV_ERASE3
#pragma optimization_level reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_21E68(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_21E70(void *a)
{
    return a;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_21E74(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_21E7C(void *m)
{
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
#pragma cplusplus on
namespace std {
namespace __fn_1_21E80 {
extern "C" const bool lbl_1_data_17AA;
extern "C" const bool lbl_1_data_17AB;
extern "C" __int_map::node *fn_1_227DC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_21E80(__int_map *self, const __int_pair &value)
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
        p = fn_1_227DC(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_17AA);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_17AB);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
void fn_1_21FD4(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
#pragma dont_inline reset

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
SPRX_ERASE(fn_1_22014, fn_1_21E70, fn_1_2429C, fn_1_21E68, fn_1_24274, fn_1_24264, fn_1_24260)
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
#pragma cplusplus on
namespace std {
namespace __fn_1_22474 {
extern "C" const bool lbl_1_data_17A8;
extern "C" const bool lbl_1_data_17A9;
extern "C" __ptr_set::node *fn_1_2291C(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_22474(__ptr_set *self, const u32 &value)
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
        p = fn_1_2291C(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_17A8);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_17A9);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_225B0 {
extern "C" __ptr_set::node *fn_1_22A68(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_225B0(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_22A68(self, other.root());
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
#pragma inline_depth (smart)

#pragma dont_inline off
void fn_1_226B4(FNSET *s, u8 *a, u8 *b)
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
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
#pragma cplusplus on
namespace std {
namespace __fn_1_226F4 {
extern "C" __iterator fn_1_226F4(__ptr_set *self, const u32 &key)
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_227DC {
extern "C" char lbl_1_data_17C1[];
extern "C" void fn_1_1BC4C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_17DB[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_242F4(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_17C1> __map_lbl_1_data_17C1;
extern "C" __map_lbl_1_data_17C1::node *fn_1_227DC(__map_lbl_1_data_17C1 *self, __map_lbl_1_data_17C1::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_17DB);
    }
    __map_lbl_1_data_17C1::node *added = self->node_alloc().allocate(1);
    fn_1_242F4(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1BC4C(added, self->root());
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
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2291C {
extern "C" char lbl_1_data_17C1[];
extern "C" void fn_1_1BC4C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_17DB[];
typedef __tree<u32, less<u32>, lbl_1_data_17C1> __set_lbl_1_data_17C1;
extern "C" __set_lbl_1_data_17C1::node *fn_1_2291C(__set_lbl_1_data_17C1 *self, __set_lbl_1_data_17C1::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_17DB);
    }
    __set_lbl_1_data_17C1::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1BC4C(added, self->root());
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
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
FNNODE *fn_1_22A68(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M745FUNCTOR **volatile vb0;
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
    M745FUNCTOR **volatile v80;
    M745FUNCTOR **volatile v7c;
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
    M745FUNCTOR **volatile v50;
    M745FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M745FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M745FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M745FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_17C1);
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
            fn_1_25498(lbl_1_data_17C1);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_24404(fn_1_21E68((SPRCACHE *)dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_22A68(dst, ls1->left);
                fn_1_231E0(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_22A68(dst, ls1->right);
                fn_1_231E0(&c3a->right->parent, (u32)c3a);
            }
            fn_1_243D0(fn_1_21E70(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_23184(c3a, fn_1_231B0(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_24404(fn_1_21E68((SPRCACHE *)dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_22A68(dst, ls2->left);
                fn_1_231E0(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_22A68(dst, ls2->right);
                fn_1_231E0(&c3b->right->parent, (u32)c3b);
            }
            fn_1_243D0(fn_1_21E70(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_23184(c3b, fn_1_231B0(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_21E70(dst);
        if ((v80 = fn_1_25490(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M745FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_231B0(s2a);
        v2c = v78 = p2a;
        fn_1_23158(&v78->parent, v0b != 0);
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
            fn_1_25498(lbl_1_data_17C1);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_24404(fn_1_21E68((SPRCACHE *)dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_22A68(dst, ls3->left);
                fn_1_231E0(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_22A68(dst, ls3->right);
                fn_1_231E0(&c3c->right->parent, (u32)c3c);
            }
            fn_1_243D0(fn_1_21E70(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_23184(c3c, fn_1_231B0(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_24404(fn_1_21E68((SPRCACHE *)dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_22A68(dst, ls4->left);
                fn_1_231E0(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_22A68(dst, ls4->right);
                fn_1_231E0(&c3d->right->parent, (u32)c3d);
            }
            fn_1_243D0(fn_1_21E70(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_23184(c3d, fn_1_231B0(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_21E70(dst);
        if ((v50 = fn_1_25490(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M745FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_231B0(s2b);
        v14 = v48 = p2b;
        fn_1_23158(&v48->parent, v0a != 0);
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
#pragma inline_depth (smart)

#pragma dont_inline off
void fn_1_23158(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_23184(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}
#pragma dont_inline reset

#pragma dont_inline off
u8 fn_1_231B0(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_231E0(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_231F4 {
extern "C" void fn_1_23330(__node_base *removed, __node_base *root);
extern "C" void fn_1_231F4(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_23330(victim, self->root());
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
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
#pragma cplusplus on
namespace std {
namespace __fn_1_23330 {
extern "C" void fn_1_23330(__node_base *removed, __node_base *root)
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
#pragma inline_depth (smart)

#pragma dont_inline off
EVPAIR *fn_1_24110(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_225B0(dst, set);
    return self;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
SPRCACHE *fn_1_24168(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_22014(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
GAMESHELL *fn_1_241EC(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
f32 fn_1_24248(f32 x)
{
    return lbl_1_rodata_F28 * x;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_24260(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_24264(SPRCACHE *m)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_24268(void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2426C(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_24270(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_24274(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2429C(SPRCACHE *m, SPRPAIR *p)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_242A0(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_242C8(void *alloc, void *elem)
{
    fn_1_2038C(elem, -1);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_242F4(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_24348(p, srcv);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
EVPAIR *fn_1_24348(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_24394(&dst->set, &src->set);
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline off
FNSET *fn_1_24394(FNSET *dst, FNSET *src)
{
    fn_1_225B0(dst, src);
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_243D0(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_24404(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_17C1);
        fn_800F6464();
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
/* vector<M745MOTENT> dtor shape: clear, free the buffer, free the object. */
M745VEC *fn_1_24468(M745VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_244F4(v);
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
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_244F4 {
extern "C" void fn_1_244F4(__vector<__words<4> > *self)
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
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
/* vector<M745QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_24550 {
extern "C" char lbl_1_data_17AC[];
extern "C" char lbl_1_data_17C1[];
extern "C" void fn_1_24550(__vector<EventEntry, lbl_1_data_17C1> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_17AC);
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
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
/* vector<M745QENT>::insert(pos, n, value) from the MSL headers. */
#define M745_QENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
    do {                                             \
        ta = (P);                                    \
        tb = ta;                                     \
        if (tb != 0) {                               \
            R = tb;                                  \
            QENT_COPY(R, (S))                        \
            tc = R;                                  \
            td = tc;                                 \
            tb = td;                                 \
        }                                            \
    } while (0)

#pragma cplusplus on
namespace std {
namespace __fn_1_246D0 {
extern "C" char lbl_1_data_17C1[];
extern "C" char lbl_1_data_17F6[];
extern "C" void fn_1_246D0(__vector<EventEntry, lbl_1_data_17C1> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_17F6);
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
            __vector<EventEntry, lbl_1_data_17C1> temporary(self->allocator_ref());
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
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_24DD4 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_250F8(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_24DD4(__queue *self)
{
    fn_1_250F8(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
void fn_1_24E58(M745VEC *qv, M745QENT *volatile ent) // MATCH HACK
{
#define Q ((M745PQ *)qv)
    M745QENT **pd = &Q->data;
    M745QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M745QENT **pd2;
    M745QENT *last;
    M745QENT **pd3;
    M745QENT *first;

    fn_1_246D0(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_24FD0(first, last, pc);
#undef Q
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
/* priority_queue ctor from a vector: copy the elements, then make_heap. */
void *fn_1_24EEC(M745PQ *v, u8 *volatile cmp, M745PQ *src)
{
    M745QENT **pd1;
    M745QENT **pd2;
    M745QENT **pd3;
    M745QENT **pd4;
    M745PQ *self = v;
    M745PQ *self2 = self;
    M745PQ *srcv = src;
    M745PQ *volatile src2 = srcv;
    u8 *pc1;
    M745QENT *last;
    M745QENT *first;
    u8 *pc2;
    M745QENT *mlast;
    M745QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1; /* MATCH HACK */
    pc1 = &c1;
    pd1 = &src->data;
    last = *pd1 + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_24550((M745VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_2521C(mfirst, mlast, pc2);
    return v;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
#pragma cplusplus on
namespace std {
namespace __fn_1_24FD0 {
struct HeapPacket {
    s32 channel;
    s32 type;
    s32 context;
};
struct HeapEntry : HeapPacket {
    f32 time;
    HeapEntry(const HeapEntry &other) : HeapPacket(other), time(other.time) {}
    HeapEntry &operator=(const HeapEntry &other)
    {
        channel = other.channel;
        type = other.type;
        context = other.context;
        time = other.time;
        return *this;
    }
};
inline bool operator<(const HeapEntry &a, const HeapEntry &b) { return a.time > b.time; }
template <class T> struct heap_less {
    bool operator()(const T &a, const T &b) const { return bool(a < b); }
};
extern "C" void fn_1_24FD0(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
{
    s32 count = last - first;
    if (count < 2) {
        return;
    }
    --count;
    s32 parent = (count - 1) / 2;
    HeapEntry *ancestor = first + parent;
    HeapEntry *position = first + count;
    if (compare(*ancestor, *position)) {
        HeapEntry saved(*position);
        do {
            *position = *ancestor;
            position = ancestor;
            if (position == first) {
                break;
            }
            --parent;
            parent /= 2;
            ancestor = first + parent;
        } while (compare(*ancestor, saved));
        *position = saved;
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
void fn_1_250F8(M745QENT *first, M745QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M745QENT t2;
    M745QENT t1;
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
            fn_1_253A4(first, n, 0, &t2, pc);
        }
    }
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
/* adjust_heap (sift down), the comparator is unused. */
static inline void M745HeapAdjust(M745QENT *first, s32 len, s32 hole, M745QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_253A4(first, len, hole, val, pc);
}

/* make_heap. */
void fn_1_2521C(M745QENT *first, M745QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M745QENT *pp;
    M745QENT *cr;
    M745QENT *cl;
    s32 ci;
    s32 child;
    M745QENT *cp;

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
                M745QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M745HeapAdjust(first, n, child, &tmp, *cmp);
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
/* adjust_heap (sift down), the comparator is unused. */
static u8 QEntGt_783(M745QENT *a, M745QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
void fn_1_253A4(M745QENT *first, s32 len, s32 hole, M745QENT *val, u8 *cmp)
{
    M745QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M745QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt_783(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt_783(val, cp)) {
            (dst)->msg.key = (cp)->msg.key;      (dst)->msg.b = (cp)->msg.b;      (dst)->msg.c = (cp)->msg.c;      (dst)->time = (cp)->time;
            dst = cp;
            child++;
            child *= 2;
        } else {
            break;
        }
    }
    (dst)->msg.key = (val)->msg.key;      (dst)->msg.b = (val)->msg.b;      (dst)->msg.c = (val)->msg.c;      (dst)->time = (val)->time;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
void *fn_1_25490(s32 size, void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_25498(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}
#pragma dont_inline reset

#pragma dont_inline on
/* Broadcaster ctor: listener base, then a new empty map. */
M745BCAST *fn_1_254D4(M745BCAST *b, s32 arg)
{
    BCMAP *m;
    BCMAP *t;
    u8 cmp[2];

    fn_1_20C70(b);
    b->vtbl = &lbl_1_data_1818;
    m = OpNew(0x10);
    if (m != 0) {
        BCMAP *self = m;
        BCMAP *res;
        BCMAP *base;

        base = self;
        fn_1_25FF4((SPRCACHE *)base, &cmp[0], &cmp[1]);
        res = self;
        m = res;
    }
    t = m;
    b->tree = t;
    fn_1_20D78(b, arg);
    return b;
}
#pragma dont_inline reset
#pragma dont_inline on
/* Broadcaster dtor: delete every listener, free the map. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_25568 {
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
extern "C" void fn_1_215E8(const __node_base *&position);
extern "C" void *lbl_1_data_1818[];
extern "C" void fn_1_25AB4(__callback_map *self, void *node);
extern "C" void fn_1_20C8C(Registry *self, s16 mode);
extern "C" Registry *fn_1_25568(Registry *self, s16 mode)
{
    if (self) {
        self->vtable = lbl_1_data_1818;
        __callback_map &map = self->callbacks();
        __iterator position = map.begin();
        __iterator finish = map.end();
        for (; !(position == finish); fn_1_215E8(position.position)) {
            delete __callback_of(position).second;
        }
        if (&self->map) {
            __callback_map *old = self->map;
            if (old) {
                if (old) {
                    if (old) {
                        if (old->root()) {
                            fn_1_25AB4(old, old->root());
                        }
                    }
                }
                STD_DELETE(old);
            }
        }
        fn_1_20C8C(self, 0);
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
#pragma dont_inline on
/* Register functor f under key. */
void fn_1_256A8(M745BCAST *b, M745FUNCTOR *f, s32 key)
{
    BCPAIR pair;
    BCMAP *mp;
    BCMAP *m;
    BCNODE *out;

    pair.key = key;
    pair.f = f;
    m = b->tree;
    mp = m;
    fn_1_25F20(&out, mp, &pair);
}
#pragma dont_inline reset
#pragma dont_inline on
/* Call every listener registered for the event's key. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_25710 {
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
extern "C" void fn_1_215E8(const __node_base *&position);
extern "C" __iterator fn_1_25984(__callback_map *self, const s32 &key);
extern "C" __iterator fn_1_25A1C(__callback_map *self, const s32 &key);
extern "C" void fn_1_25710(Registry *self, const s32 *event)
{
    __callback_map &map = self->callbacks();
    __iterator position = fn_1_25984(&map, event[1]);
    __iterator finish = fn_1_25A1C(&map, event[1]);
    for (; !(position == finish); fn_1_215E8(position.position)) {
        __callback_of(position).second->call(event);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline off
/* Pointer holder dtor: free the map the holder points to. */
void *fn_1_257B8(void **pp, s16 del)
{
    if (pp != 0) {
        SPRCACHE *m = *pp;

        if (m != 0) {
            if (m != 0) {
                if (m != 0) {
                    SPRNODE **p = SprRoot(m);

                    if (*p != 0) {
                        SPRNODE **q = SprRoot(m);

                        fn_1_25AB4(m, *q);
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
#pragma dont_inline reset


#pragma dont_inline off
SPRCACHE *fn_1_25858(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_25AB4(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_258DC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_25904(SPRCACHE *m, SPRPAIR *p)
{
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_25908(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_25AB4(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset
/* lower_bound(key). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_25984 {
extern "C" __iterator fn_1_25984(__int_map *self, const s32 &key)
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
#pragma dont_inline reset
/* upper_bound(key). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_25A1C {
extern "C" __iterator fn_1_25A1C(__int_map *self, const s32 &key)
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
#pragma dont_inline reset


#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
SPRX_ERASE(fn_1_25AB4, fn_1_25F1C, fn_1_25904, fn_1_25F14, fn_1_258DC, fn_1_261A0, fn_1_2619C)
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_25F14(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_25F1C(SPRCACHE *m)
{
    return m;
}
#pragma dont_inline reset
/* Broadcaster map: insert a (key, functor) pair (duplicates allowed); *out = the new node. */
#pragma cplusplus on
namespace std {
namespace __fn_1_25F20 {
extern "C" __int_map::node *fn_1_26034(__int_map *self, __node_base *parent, bool left, bool leftmost, const __int_pair &value);
extern "C" __iterator fn_1_25F20(__int_map *self, const __int_pair &value)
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
    return fn_1_26034(self, parent, left, leftmost, value);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline off
void fn_1_25FF4(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
#pragma dont_inline reset

#pragma dont_inline on
/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_26034 {
extern "C" char lbl_1_data_1843[];
extern "C" void fn_1_1BC4C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1828[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_1843> __map_lbl_1_data_1843;
extern "C" __map_lbl_1_data_1843::node *fn_1_26034(__map_lbl_1_data_1843 *self, __map_lbl_1_data_1843::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1828);
    }
    __map_lbl_1_data_1843::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1BC4C(added, self->root());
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

#pragma dont_inline off
void fn_1_2619C(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_261A0(SPRCACHE *m)
{
}
#pragma dont_inline reset

#pragma dont_inline off
/* Base object ctor: list node, vtable (data_1270), type; registers itself under its type. */
void *fn_1_261A4(M745OBJ *thisP, s32 type)
{
    M745OBJ *base = thisP;
    M745REG *tmp;
    M745REG *reg;

    fn_1_28738((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_1860;
    thisP->type = type;
    tmp = lbl_1_bss_8;
    reg = tmp;
    fn_1_26628(reg, thisP);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_26228(M745VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_28744((LNODE *)v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_26280(void *obj, s16 del)
{
    if (obj != 0) {
        ((M745OBJ *)obj)->vtbl = (void **)lbl_1_data_1860;
        if (obj != 0) {
            fn_1_28744((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
/* Registry singleton (bss_64): type -> list head, type -> pre hook, type -> post hook. */
M745REG *fn_1_262EC(M745REG *thisP)
{
    M745REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_8 = thisP;
    self = thisP;
    fn_1_27AE0((SPRCACHE *)&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_280E0((SPRCACHE *)pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_280E0((SPRCACHE *)post, &postCmp[0], &postCmp[1]);
    return thisP;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
SPRCACHE *fn_1_26378(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_27B20(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
/* Registry destructor: destroys every object list of the type map, then the three maps. */
#pragma cplusplus on
namespace std {
namespace __fn_1_263FC {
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
extern "C" GameObjectManager *lbl_1_bss_8;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_8;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_215E8(const __node_base *&position);
extern "C" void fn_1_28744(Node *self, s16 mode);
extern "C" void fn_1_27B20(__hook_map *self, void *node);
extern "C" void fn_1_27520(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_263FC(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_215E8(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_28744(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_27B20(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_27B20(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_27520(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_8 = 0;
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

#pragma dont_inline off
typedef struct M751RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;
/* Registers an object in the list of its type, creating the list on first use. */
void fn_1_26628(M745REG *reg, M745OBJ *obj)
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
    fn_1_2709C((SPRNODE **)&found.n, (SPRCACHE *)&reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_28738(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_2798C(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_287FC((LNODE *)obj, lst);
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
class M745ObjV {
public:
    void *link[2];
    virtual ~M745ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void fn_1_26710(void *obj)
{
    ((M745ObjV *)obj)->update();
}
#pragma cplusplus off
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_26744 {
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
extern "C" __iterator fn_1_27414(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_271A8(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_27414(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_271A8(this, key).second; }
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
extern "C" s32 fn_1_26CFC(s32 category);
extern "C" void fn_1_26710(GameObject *object);
extern "C" void fn_1_28588(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_26744(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_26CFC(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_28588(entry.second, fn_1_26710);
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
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma dont_inline on
#pragma cplusplus on
typedef void (M745MemObj::*M745MemFnPair)(void *);
/* Per-frame: call the registered per-type handler on every type of the engine registry (m708DLL twin). */
extern "C" void EngineUpdateB(void)
{
    /* stack objects, highest slot first: for_each(types.begin(), types.end(), bind(&Registry::update, reg)) with
       every functor and iterator copy in memory */
    M745BOUND ret;
    M745BOUND bc;
    M745BOUND b;
    M745PTMF m3;
    M745PTMF m1;
    M745PTMF m2;
    REGNODE *i;
    REGNODE *bvar;
    REGNODE *volatile last2;
    REGNODE *last;
    M745REG *volatile t1;
    M745REG *volatile t2;
    M745PTMF *volatile pm3;
    M745BOUND *volatile pb1;
    M745BOUND *volatile pb2;
    REGNODE *volatile e1;
    REGNODE **volatile pl;
    REGNODE **volatile pbv;
    REGPAIR *volatile kp;
    M745REG *reg;
    M745BOUND *rb1;
    M745BOUND *rb3;
    REGNODE **rl1;
    REGNODE **rl2;
    REGNODE **pd;
    REGNODE **rv1;
    REGNODE **rv2;
    M745REG *rg2;
    M745REG *rg3;
    REGPAIR *kr;
    M745REG *rg1;
    void *o;
    REGNODE *e;
    REGNODE *b0;

    t1 = lbl_1_bss_8;
    t2 = t1;
    reg = t2;
    m1 = *(M745PTMF *)lbl_1_data_1870;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rg1 = reg;
    b.mfn = m3;
    pb1 = &b;
    rb1 = pb1;
    b.obj = rg1;
    pb2 = &b;
    rb3 = &b;
    bc = *rb3;
    rg2 = reg;
    e1 = (REGNODE *)&rg2->types.root;
    e = e1;
    last = e;
    rl1 = &last;
    pl = &last;
    rl2 = &last;
    last2 = *rl2;
    rg3 = reg;
    pd = &rg3->types.begin;
    b0 = *pd;
    bvar = b0;
    rv1 = &bvar;
    pbv = &bvar;
    rv2 = &bvar;
    i = *rv2;
    /* MATCH HACK */
    (void)rb1, (void)rb1;
    (void)rl1, (void)rl1;
    (void)rv1, (void)rv1;
    while (i != last2) {
        kp = &i->pair;
        kr = kp;
        o = bc.obj;
        (((M745MemObj *)o)->*(*(M745MemFnPair *)&bc.mfn))(kr);
        fn_1_215E8(&i);
    }
    ret.mfn = bc.mfn;
    ret.obj = bc.obj;
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
/* Set (fn != 0) or clear (fn == 0) the pre hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_26A60 {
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
extern "C" __iterator fn_1_27414(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_271A8(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_272D0(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_27F8C(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_27F8C(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_27414(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_271A8(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_8;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_8;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_26A60(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_272D0(&manager->preUpdate, category);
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
#pragma inline_depth (smart)

#pragma dont_inline off
/* Sets (fn != 0) or clears the pre hook of a type. */
#pragma cplusplus on
namespace std {
namespace __fn_1_26B68 {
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
extern "C" __iterator fn_1_27414(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_271A8(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_272D0(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_27F8C(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_27F8C(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_27414(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_271A8(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_8;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_8;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_26B68(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_272D0(&manager->postUpdate, category);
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

#pragma dont_inline on
#pragma inline_depth (smart)
/* Object list of a type, or NULL. */
LNODE *fn_1_26C70(s32 key)
{
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;
    M745REG *reg;
    REGPAIR *pp;
    REGNODE *e2;
    M745REG *tmp;
    M745REG *tmp2;
    REGNODE *e1;

    tmp = lbl_1_bss_8;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_2709C((SPRNODE **)&found, (SPRCACHE *)&reg->types, &key);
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
/* ---- type registry (M745REG): per-type object lists with pre/post hooks ---- */

/* Count of objects registered for a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_26CFC {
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
extern "C" __iterator fn_1_2709C(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_2709C(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_8;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_8;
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
extern "C" s32 fn_1_26CFC(s32 category)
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
#pragma inline_depth (smart)

#pragma dont_inline off
/* Copies the objects registered under `key` into the vector `out`. */
#pragma dont_inline on
void fn_1_26DF0(s32 key, M745INTVEC *out)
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
    M745REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M745REG *reg;
    M745REG *r23;
    REGNODE *e2;
    M745REG *tmp;
    M745REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_8;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_2709C((SPRNODE * *)(&found), (SPRCACHE *)(&reg->types), &keyc);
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
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_26F20(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_27B20(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_26F9C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_27520(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_27020(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_27520(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). Returns out. */
#pragma cplusplus on
namespace std {
namespace __fn_1_2709C {
extern "C" __iterator fn_1_2709C(__int_map *self, const s32 &key)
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
#pragma dont_inline reset

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_271A8 {
extern "C" __int_map::node *fn_1_28288(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_271A8(__int_map *self, const s32 &key)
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
        return fn_1_28288(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* Removes the entry for `key` from a registry map; returns whether it existed. */

u8 fn_1_272D0(REGMAP *m, s32 *key)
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
    fn_1_283F0(m, &pit->n);
    return 1;
}
#pragma dont_inline reset

#pragma dont_inline off
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_27414 {
extern "C" __iterator fn_1_27414(__int_map *self, const s32 &key)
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
#pragma dont_inline reset

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
SPRX_ERASE(fn_1_27520, fn_1_27988, fn_1_28708, fn_1_27980, fn_1_286E0, fn_1_286D4, fn_1_286D0)
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_27980(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_27988(SPRCACHE *m)
{
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
/* map<s32, T>::insert(pair): finds the slot, links a node when the key is new. */
#pragma cplusplus on
namespace std {
namespace __fn_1_2798C {
extern "C" const bool lbl_1_data_187E;
extern "C" const bool lbl_1_data_187F;
extern "C" __int_map::node *fn_1_28120(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_2798C(__int_map *self, const __int_pair &value)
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
        p = fn_1_28120(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_187E);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_187F);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_27AE0(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
#pragma dont_inline reset

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
SPRX_ERASE(fn_1_27B20, fn_1_27F88, fn_1_28734, fn_1_27F80, fn_1_2870C, fn_1_286DC, fn_1_286D8)
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_27F80(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline off
SPRCACHE *fn_1_27F88(SPRCACHE *m)
{
    return m;
}
#pragma dont_inline reset

#pragma dont_inline off
/* map<s32, T>::insert(pair) for the pre-hook map. */
#pragma cplusplus on
namespace std {
namespace __fn_1_27F8C {
extern "C" const bool lbl_1_data_187C;
extern "C" const bool lbl_1_data_187D;
extern "C" __int_map::node *fn_1_28288(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_27F8C(__int_map *self, const __int_pair &value)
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
        p = fn_1_28288(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_187C);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_187D);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_280E0(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
#pragma dont_inline reset

#pragma dont_inline off
/* Allocates a node under `parent`, links it and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_28120 {
extern "C" char lbl_1_data_189D[];
extern "C" void fn_1_1BC4C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_18B7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_189D> __map_lbl_1_data_189D;
extern "C" __map_lbl_1_data_189D::node *fn_1_28120(__map_lbl_1_data_189D *self, __map_lbl_1_data_189D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_18B7);
    }
    __map_lbl_1_data_189D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1BC4C(added, self->root());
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

#pragma dont_inline off
/* Creates a tree node for `pair` (0x14 bytes), links it under `parent` and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_28288 {
extern "C" char lbl_1_data_189D[];
extern "C" void fn_1_1BC4C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_18B7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_189D> __map_lbl_1_data_189D;
extern "C" __map_lbl_1_data_189D::node *fn_1_28288(__map_lbl_1_data_189D *self, __map_lbl_1_data_189D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_18B7);
    }
    __map_lbl_1_data_189D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_1BC4C(added, self->root());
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

#pragma dont_inline off
/* Erases the node at *it from the map, moving *it and the begin pointer off it first. */
#pragma cplusplus on
namespace std {
namespace __fn_1_283F0 {
extern "C" void fn_1_23330(__node_base *removed, __node_base *root);
extern "C" void fn_1_283F0(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_23330(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
GAMESHELL *fn_1_2852C(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_8 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
static u8 LEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
void fn_1_28588(LNODE *list, void (*fn)(void *obj))
{
    if (!LEmpty(list)) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_28738(t);
        fn_1_2882C(list, &tmp);
        while (!LEmpty(&tmp)) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_287A8(n);
            fn_1_287FC(n, list);
            fn(n);
        }
        fn_1_28744((LNODE *)&tmp, 0);
    }
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
void *fn_1_28678(M745VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_28744((LNODE *)v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_286D0(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_286D4(SPRCACHE *m)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_286D8(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_286DC(SPRCACHE *m)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_286E0(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_28708(SPRCACHE *m, SPRPAIR *p)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2870C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_28734(SPRCACHE *m, SPRPAIR *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_28738(LNODE *n)
{

    n->next = n;
    n->prev = n;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_28744(LNODE *n, s16 del)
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
void fn_1_287A8(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_287CC(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_287FC(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
/* Splice the whole list `this` in front of `other` (leaves `this` empty). */
void fn_1_2882C(LNODE *thisP, LNODE *other)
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
void fn_1_288B4(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_2896C(cmp, (LSN *)thisP->next);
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
/* Recursive merge sort of a singly linked chain (split in half, sort both, merge). */
LSN * fn_1_2896C(LSNCMP cmp, LSN *head)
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
    second = fn_1_29014(first);
    first = fn_1_2896C(cmp, first);
    second = fn_1_2896C(cmp, second);
    return fn_1_29068(cmp, first, second);
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
LSN *fn_1_29014(LSN *a)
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
#pragma inline_depth (smart)
/* Merge two sorted singly linked lists. */
LSN *fn_1_29068(LSNCMP cmp, LSN *a, LSN *b)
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
#pragma inline_depth (smart)
GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_34 = thisP;
    thisP->vtbl = (GAMESHELLVTBL *)lbl_1_data_18D8;
    thisP->mode = 0;
    thisP->retHis = 1;
    fn_1_31F90();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
/* Shell destructor: outside battle minigames, every winner slot gets the base coin bonus (10) unless flag 0x10010 is set. */
#pragma cplusplus on
/* Shell singleton: raw instance pointer, then the typed view. */
inline void *M745ShellInst() { return lbl_1_bss_34; }
inline GAMESHELL *M745ShellGet() { return (GAMESHELL *)M745ShellInst(); }

extern "C" GAMESHELL *GameShell_dtor(GAMESHELL *self, s16 del)
{
    if (self != 0) {
        self->vtbl = (GAMESHELLVTBL *)lbl_1_data_18D8;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *shell = M745ShellGet();
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = shell->winner[i];

                if (player >= 0 && !_CheckFlag(0x10010)) {
                    GwPlayer[player].mgCoinBonus = 10;
                }
            }
        }
        if (self != 0) {
            lbl_1_bss_34 = 0;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __GameShell_Start {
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
extern "C" void GameShell_ObjFunc(OMOBJ *object);
extern "C" void GameShell_Start(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, GameShell_ObjFunc);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma cplusplus on
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void GameShell_StartActor(GAMESHELL *shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus off
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2938C(void)
{
    lbl_1_bss_AD = 1;
}
#pragma dont_inline reset

#pragma dont_inline off
void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (lbl_1_bss_AD == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = GameShell_ExitObjFunc;
    } else {
        GAMESHELL *shell = ShellGet();

        GameShell_IsFinal(shell);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void GameShell_IsFinal(GAMESHELL *shell)
{
    s32 done;

    ((M745VShell *)shell)->update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
    (void)done; // MATCH HACK
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
#pragma cplusplus on
extern "C" void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();
    GAMESHELL *del;

    if (WipeCheckEnd()) {
        GameShell_IsFinal(shell);
        return;
    }
    ((M745VShell *)shell)->onExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((M745VShell *)del)->vdtor(1);
    }
    CharModelKill(-1);
    omOvlReturnEx(lbl_1_bss_AC == 0 ? 1 : shell->retHis, 1);
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_34;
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
#pragma dont_inline reset

#pragma dont_inline off
s32 GameShell_IsWinner(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_34;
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
#pragma dont_inline reset

#pragma dont_inline off
void GameShell_MesStart(void)
{
    GAMESHELL *a = lbl_1_bss_34;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}
#pragma dont_inline reset

#pragma dont_inline off
void GameShell_MesFinish(void)
{
    GAMESHELL *a = lbl_1_bss_34;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}
#pragma dont_inline reset

#pragma dont_inline off
u8 GameShell_MesDone(void)
{
    GAMESHELL *a = lbl_1_bss_34;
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
#pragma dont_inline reset

#pragma dont_inline off
void GameShell_ShowResult(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = lbl_1_bss_34;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_A4;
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
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
void GameShell_ShowRecord(s32 record)
{
    if (!_CheckFlag(0x10010)) {
        GAMESHELL *a = lbl_1_bss_34;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
void WipeFadeIn(void)
{
    WipeCreate(1, 5, 60);
}
#pragma dont_inline reset

#pragma dont_inline off
void WipeFadeOut(void)
{
    WipeCreate(2, 0, 60);
}
#pragma dont_inline reset

#pragma dont_inline off
void GameShell_Finish(void)
{
    lbl_1_bss_AC = 1;
    omSysExitReq = 1;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_29AAC(void)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void GameShell_FadeOutWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
void GameShell_FadeInWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
GAMESHELL *fn_1_29B70(GAMESHELL *thisP, s16 del)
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
/* Static initializer: result message timings. */
void fn_1_29BCC(void)
{
    lbl_1_bss_A0 = SecToFrames(2);
    lbl_1_bss_A4 = (s32)fn_1_69B0(3.5);
    lbl_1_bss_A8[0] = (s32)fn_1_69B0(3.5);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_29C4C(void)
{
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_29C50(M745MODELREC *thisP)
{
    if (lbl_1_bss_B0 != 0) {
        fn_1_2A214(thisP, 0x4000);
    }
    if (lbl_1_bss_B1 != 0) {
        fn_1_2A214(thisP, 0x40000040);
        fn_1_2A214(thisP, 0x40000001);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
M745MODELREC *fn_1_29CCC(M745MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_29C50(thisP);
    return thisP;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
M745MODELREC *fn_1_29D68(M745MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_29DAC(thisP, dataNum);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_29DAC(M745MODELREC *thisP, s32 dataNum)
{
    fn_1_2A1CC(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_29C50(thisP);
}
#pragma dont_inline reset


#pragma dont_inline off
#pragma inline_depth (smart)
M745MODELREC *fn_1_29E4C(M745MODELREC *thisP, void *data)
{
    s16 id = Hu3DHookFuncCreate(data);

    thisP->model = id;
    fn_1_29C50(thisP);
    return thisP;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma inline_depth (smart)

#pragma dont_inline off
s32 fn_1_29EE8(s32 n)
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
#pragma dont_inline reset

#pragma dont_inline off
M745MODELREC *fn_1_29F54(M745MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_29EE8(kind));

    thisP->model = id;
    fn_1_29C50(thisP);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
M745MODELREC *fn_1_2A068(M745MODELREC *thisP, M745MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_29C50(thisP);
    return thisP;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
M745MODELREC *fn_1_2A118(M745MODELREC *thisP, M745MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_29C50(thisP);
    return thisP;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
s16 fn_1_2A1CC(M745MODELREC *thisP, s16 id)
{
    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_2A214(M745MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A24C(M745MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}
#pragma dont_inline reset

#pragma dont_inline off
u32 fn_1_2A284(M745MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A2B8(M745MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A334(M745MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}
#pragma dont_inline reset

#pragma dont_inline off
Vec *fn_1_2A37C(M745MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2A3C4(M745MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}
#pragma dont_inline reset


#pragma dont_inline off
Vec *fn_1_2A40C(M745MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A454(M745MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}
#pragma dont_inline reset

#pragma dont_inline off
f32 fn_1_2A4A4(M745MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2A4E0(M745MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A528(M745MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A570(M745MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A5A8(M745MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A5E0(M745MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}
#pragma dont_inline reset

#pragma dont_inline off
u8 fn_1_2A618(M745MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A664(M745MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_2A6CC(M745MODELREC *thisP, u8 dynamicF)
{

    return Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A710(M745MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A754(M745MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}
#pragma dont_inline reset

#pragma dont_inline off
Mtx *fn_1_2A774(M745MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A794(M745MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2A7FC(M745MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}
#pragma dont_inline reset

#pragma dont_inline off
M745NODE *fn_1_2A840(M745MODELREC *thisP, const char *name)
{
    M745NODE *obj = (M745NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
void fn_1_2A88C(M745MODELREC *thisP, M745VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M745INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
void fn_1_2A938(M745MODELREC *thisP, M745VEC *out, char *name)
{
    M745VEC tmp;
    M745VEC *a = &tmp;
    M745VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_1E4D8(b, 1, (s32 *)&name);
    fn_1_2AAF0(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M745INTVEC *fn_1_2A9D0(M745INTVEC *thisP, s16 del)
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
M745INTVEC *fn_1_2AA64(M745INTVEC *thisP, s16 del)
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

#pragma dont_inline off
#pragma inline_depth (smart)
#pragma cplusplus on
namespace std {
namespace __fn_1_2AAF0 {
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
extern "C" u32 *fn_1_2B878(WordList *self, u32 *position);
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
        return reinterpret_cast<iterator>(fn_1_2B878(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_2AAF0(s16 *model, NameList *found, NameList *names)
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
#pragma inline_depth (smart)

#pragma dont_inline off
void fn_1_2AC6C(M745MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2AC9C(M745MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2AD00(M745MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2AD64(M745MODELREC *thisP)
{

    Hu3DModelShadowReset(thisP->model);
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2AD94(M745MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_2ADC4(M745MODELREC *thisP, char *name)
{

    Hu3DModelShadowMapObjSet(thisP->model, name);
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2ADFC(M745MODELREC *thisP)
{

    Hu3DModelShadowMapReset(thisP->model);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2AE2C(M745MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2AE90(M745MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2AEF0(M745MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
void fn_1_2AF50(M745MODELREC *thisP, char *objName)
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
void fn_1_2AFE4(M745MODELREC *thisP, char *objName)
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
Vec *fn_1_2B078(M745MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2B0C8(M745MODELREC *thisP, f32 lvl)
{
    Hu3DMotionTimeSet(thisP->model, lvl);
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2B100(M745MODELREC *thisP, f32 lvl)
{
    Hu3DMotionOverlayTimeSet(thisP->model, lvl);
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2B138(M745MODELREC *thisP, f32 lvl)
{
    Hu3DMotionShapeTimeSet(thisP->model, lvl);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2B170(M745MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
f32 fn_1_2B1E8(M745MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}
#pragma dont_inline reset
#pragma inline_depth (smart)


#pragma dont_inline off
f32 fn_1_2B26C(M745MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}
#pragma dont_inline reset


#pragma dont_inline off
f32 fn_1_2B2A0(M745MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}
#pragma dont_inline reset

#pragma dont_inline off
f32 fn_1_2B2D4(M745MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}
#pragma dont_inline reset


#pragma dont_inline off
f32 fn_1_2B308(M745MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}
#pragma dont_inline reset


#pragma dont_inline off
f32 fn_1_2B33C(M745MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2B370(M745MODELREC *thisP, f32 speed, u8 inFrames)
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
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
void fn_1_2B478(M745MODELREC *thisP, f32 speed, u8 inFrames)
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
u8 fn_1_2B518(M745MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
s32 fn_1_2B580(M745MODELREC *thisP)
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
u8 fn_1_2B6A8(M745MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2B6EC(M745MODELREC *thisP)
{

    Hu3DMotionCalc(thisP->model);
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2B71C(M745MODELREC *thisP)
{

    Hu3DMotionOverlayReset(thisP->model);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2B74C(M745MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2B78C(M745MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}
#pragma dont_inline reset


#pragma dont_inline off
void fn_1_2B7CC(M745MODELREC *thisP)
{

    Hu3DModelHookReset(thisP->model);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2B7FC(M745MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2B850(void)
{
    lbl_1_bss_B0 = 1;
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2B864(void)
{
    lbl_1_bss_B1 = 1;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
void **fn_1_2B878(M745VEC *v, void **it)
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
#pragma dont_inline reset
#pragma inline_depth (smart)
#pragma dont_inline on
M745MODEL2 *fn_1_2B908(M745MODEL2 *m, s32 key)
{
    fn_1_29D68((M745MODELREC *)m, key);
    {
        M745VEC *m1 = &m->motions;
        M745VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}
#pragma dont_inline reset


#pragma dont_inline off
void *fn_1_2B974(M745VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_2C81C(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_2B9D4(M745VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_2C81C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline on
M745MODEL2 *fn_1_2BA2C(M745MODEL2 *m, s32 key)
{
    fn_1_2A118((M745MODELREC *)m, (M745MODELREC *)key);
    {
        M745VEC *m1 = &m->motions;
        M745VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}
#pragma dont_inline reset

/* Model object dtor: motion cache, then the model wrapper. */
M745MOTMODEL *fn_1_2BA98(M745MOTMODEL *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_2C81C(&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_2A1CC((M745MODELREC *)&m->model, -1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Loads motion file key, attaches it to the model and caches the key and motion pair. */
void fn_1_2BB24(M745MOTMODEL *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M745MOTENT *pos;
    M745MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->model;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M745MOTENT *)*pd + c->motions.count;
    fn_1_2C1E4(&c->motions, pos, 1, &ent);
}


#pragma dont_inline on
void fn_1_2BBC0(M745MODEL2 *c, const u32 *keys, s32 n)
{
    const u32 *end = keys + n;
    const u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        s16 mot;
        M745MOTENT ent;
        void *d;
        u32 k2;
        void **pd;
        s16 m2;
        s16 mid;
        M745MOTENT *pos;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M745MOTENT *)*pd + c->motions.count;
        fn_1_2C1E4(&c->motions, pos, 1, &ent);
    }
}
#pragma dont_inline reset

/* Switches to the cached motion for key; attr bits 0x40000007 are set, the rest reset. */
void fn_1_2BC84(M745MOTMODEL *c, u32 key, s32 attr)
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

    e0 = (s16)(s32)c->model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_2C068(c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->model;
        Hu3DMotionSpeedSet(e2, 1.0f);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_2A24C((M745MODELREC *)&c->model, resetBits);
        fn_1_2A214((M745MODELREC *)&c->model, setBits);
    }
}

/* Blends into the cached motion for key over b frames starting at a. */
extern f32 lbl_1_rodata_1098;
void fn_1_2BD78(M745MOTMODEL *c, u32 key, f32 a, f32 b, u32 flags)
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
    mot = fn_1_2C068(c, key);
    if (mot != target) {
        fn_1_2A214((M745MODELREC *)c, 0x40000002);
        e3 = (s16)(s32)c->model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->model;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_1098);
    }
}

void fn_1_2BE8C(M745MOTMODEL *c, u32 key)
{
    s16 mdl = (s16)(s32)c->model;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_2C068(c, key));
    mdl2 = (s16)(s32)c->model;
    Hu3DMotionOverlaySpeedSet(mdl2, 1.0f);
}

void fn_1_2BF04(M745MOTMODEL *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->model;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_2C068(c, key));
    mdl2 = (s16)(s32)c->model;
    Hu3DMotionShapeSpeedSet(mdl2, 1.0f);
    fn_1_2A24C((M745MODELREC *)&c->model, 0x400001C0);
    fn_1_2A214((M745MODELREC *)&c->model, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_2B138((M745MODELREC *)&c->model, fn_1_2B33C((M745MODELREC *)&c->model));
    }
}


#pragma dont_inline off
void fn_1_2BFD4(M745CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_2C068((M745MOTMODEL *)c, key), attr);
}
#pragma dont_inline reset

/* True while no shift motion is playing. */
s32 fn_1_2C010(M745MOTMODEL *volatile c) // MATCH HACK
{
    s16 mdl = (s16)(s32)c->model;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}


#pragma dont_inline off
u32 fn_1_2C054(M745MOTENT *e, u32 key)
{
    return e->key == key;
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2C068 {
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

extern "C" void fn_1_2C1E4(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_2C054(const MotionRecord &record, u32 dataNum);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" s16 Hu3DJointMotion(s16 model, void *data);
struct MotionModel {
    s16 model;
    s16 modelId() { return s32(model); }
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_2C1E4(this, end(), 1, value); }
inline void createModelMotion(MotionModel *owner, u32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    s16 motionId = Hu3DJointMotion(owner->modelId(), data);
    owner->motions.push_back(make_pair(dataNum, s16(motionId)));
}
extern "C" s16 fn_1_2C068(MotionModel *owner, u32 dataNum)
{
    MotionRecord *record = owner->motions.begin();
    MotionRecord *last = owner->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_2C054), dataNum));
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
#pragma dont_inline reset
#pragma dont_inline reset


#pragma dont_inline off
/* vector<M745MOTENT>::insert(pos, n, val) */
void fn_1_2C1E4(M745VEC *v, M745MOTENT *volatile pos, u32 n, M745MOTENT *val) // MATCH HACK
{
    M745MOTENT *val2;
    M745MOTENT *end;
    M745MOTENT *p;
    M745MOTENT *p1;
    M745MOTENT *q1;
    M745MOTENT *q2;
    M745MOTENT *pf;
    M745MOTENT *r19;
    M745MOTENT *r18;
    M745MOTENT *r17;
    M745MOTENT *q;
    M745VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M745MOTENT *volatile pe;
    volatile u32 newCount;
    M745MOTENT *volatile oldEnd;
    volatile u32 kk;
    M745VEC *volatile vp;
    M745VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M745MOTENT *volatile bs;
    M745MOTENT *volatile bd;


    M745MOTENT *volatile rl1;
    M745MOTENT *volatile rl2;
    M745MOTENT *volatile rl3;
    void *volatile dl;
    M745MOTENT *volatile t_c0;
    M745MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M745VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M745VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M745MOTENT *volatile t_90;
    M745MOTENT *volatile t_8c;
    M745MOTENT *volatile t_88;
    M745MOTENT *volatile t_84;
    M745MOTENT *volatile t_80;
    M745MOTENT *volatile t_7c;
    M745MOTENT *volatile t_78;
    M745MOTENT *volatile t_74;
    M745MOTENT *volatile t_70;
    M745MOTENT *volatile t_6c;
    M745MOTENT *volatile t_68;
    M745MOTENT *volatile t_64;
    M745MOTENT *volatile t_60;
    M745VEC *volatile t_5c;
    M745VEC *volatile t_58;
    M745VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M745MOTENT *volatile t_44;
    void **volatile t_40;
    M745MOTENT *volatile t_3c;
    M745MOTENT *volatile t_38;
    M745MOTENT *volatile t_34;
    M745MOTENT *volatile t_30;
    M745MOTENT *volatile t_2c;
    M745MOTENT *volatile t_28;
    M745MOTENT *volatile t_24;
    M745MOTENT *volatile t_20;
    M745MOTENT *volatile t_1c;
    M745MOTENT *volatile t_18;
    M745MOTENT *volatile t_14;
    M745MOTENT *volatile t_10;
    M745MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1940);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M745MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M745_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M745_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M745_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
        nb1 = OpNew(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_195D);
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
        t_3c = (M745MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M745_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M745_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M745_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_2C8A8(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* vector<M745MOTENT> dtor shape: clear, free the buffer, free the object. */
M745VEC *fn_1_2C81C(M745VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_2C8A8(v);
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2C8A8 {
extern "C" void fn_1_2C8A8(__vector<__words<2> > *self)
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
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2C904(M745MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
void fn_1_2C978(M745MT *r, u32 *key, u32 len)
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
#pragma inline_depth (smart)

#pragma dont_inline off
u32 fn_1_2CB3C(M745MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_10D8[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_10D8[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_10D8[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
/* Mersenne Twister outputs: top 31 bits as an int, and a float in [0, 1) from 23 bits. */
u32 fn_1_2CCC8(M745MT *r)
{
    return fn_1_2CB3C(r) >> 1;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
f32 fn_1_2CE60(M745MT *r)
{
    return fn_1_2CB3C(r) * 2.3283064e-10f;
}
#pragma dont_inline reset

#pragma dont_inline off
f32 fn_1_2D024(M745MT *r)
{
    return fn_1_2CB3C(r) * 2.3283064e-10f;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
f32 fn_1_2D1E8(M745MT *r)
{
    return (0.5f + fn_1_2CB3C(r)) * 2.3283064e-10f;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
f64 fn_1_2D3BC(M745MT *r)
{
    u32 a = fn_1_2CB3C(r) >> 5;
    u32 b = fn_1_2CB3C(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
f32 fn_1_2D734(M745MT *r)
{
    u32 v = fn_1_2CB3C(r) >> 9;

    return v * 1.1920929e-7f;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

M745PARTICLE *fn_1_2D904(M745PARTICLE *p, HU3D_PARTICLE_HOOK cb, ANIMDATA *anim, s32 maxCnt)
{
    s16 id = Hu3DParticleCreate(anim, (s16)maxCnt);
    s16 h1;
    s16 h2;
    HU3D_PARTICLE *pt;

    p->model = id;
    p->cb = cb;
    h1 = (s16)(s32)p->model;
    Hu3DParticleHookSet(h1, fn_1_2DAFC);
    h2 = (s16)(s32)p->model;
    Hu3DParticleBlendModeSet(h2, 0);
    pt = fn_1_2DA18(p);
    pt->work = p;
    return p;
}

/* Particle wrapper dtor: kills the particle model, then the base model wrapper. */
M745PARTICLE *fn_1_2D9A0(M745PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        s16 id = (s16)(s32)thisP->model;

        Hu3DModelKill(id);
        if (thisP != 0) {
            fn_1_2A1CC((M745MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_2DA18(M745PARTICLE *p)
{
    s16 id = (s16)(s32)p->model;

    return Hu3DData[(s16)id].hookData;
}

HU3D_PARTICLE_DATA *fn_1_2DA50(M745PARTICLE *p)
{
    s16 id = (s16)(s32)p->model;
    HU3D_PARTICLE *q = Hu3DData[(s16)id].hookData;
    HU3D_PARTICLE *r = q;

    return r->data;
}

HU3D_PARTICLE_DATA *fn_1_2DAA0(M745PARTICLE *p)
{
    s16 id = (s16)(s32)p->model;
    HU3D_PARTICLE *q = Hu3DData[(s16)id].hookData;
    HU3D_PARTICLE *r = q;

    return r->data + r->maxCnt;
}

/* Particle hook: runs the owner's callback, then flushes the particle data to memory. */
void fn_1_2DAFC(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    M745PARTICLE *p = particleP->work;

    p->cb(modelP, particleP, mtx);
    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_2DB60(M745PARTICLE *p, f32 v)
{
    s16 m = (s16)(s32)(*(M745PARTICLE *volatile *)&p)->model;

    Hu3DParticleScaleSet(m, *(volatile f32 *)&v);
}

void fn_1_2DBA4(M745PARTICLE *p, f32 v)
{
    s16 m = (s16)(s32)(*(M745PARTICLE *volatile *)&p)->model;

    Hu3DParticleTPLvlSet(m, *(volatile f32 *)&v);
}

void *fn_1_2DBE8(HU3D_PARTICLE *particle)
{
    M745PARTICLE *w = particle->work;

    return w->owner;
}


#pragma dont_inline on
void *fn_1_2DC04(void *p, s32 slot, s32 arg)
{
    fn_1_2DCC4(CHROBJ, slot);
    fn_1_1ED00(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}
#pragma dont_inline reset


#pragma dont_inline on
void *fn_1_2DC6C(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_1EE9C(&CHROBJ->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_2DCC4(M745CHROBJ *o, s32 slot)
{
    o->slot = slot;
}
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_2DCCC(void *p)
{
    return (u8)fn_1_2DD6C(p) ? -1 : GwPlayerConf[CHROBJ->slot].padNo;
}
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_2DD34(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}
#pragma dont_inline reset

#pragma dont_inline off
s16 fn_1_2DD50(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_2DD6C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
#pragma dont_inline reset

#pragma dont_inline off
s32 fn_1_2DD98(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}
#pragma dont_inline reset

#pragma dont_inline off
/* Rumble request (type 0..2) for player *self, only when rumble is enabled. */
#pragma dont_inline on
void fn_1_2DDB4(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_1978 != 0) {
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
#pragma dont_inline off
#pragma dont_inline reset

#pragma dont_inline on
#pragma inline_depth (smart)
s32 fn_1_2DE84(void)
{
    M745S16VEC v;
    M745S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s32 ok;
    s32 ok2;
    M745S16VEC *pv;
    u16 *old;
    u16 *old2;
    u16 *at;
    s16 pad;
    s32 t;

    if ((s32)GwCommon.vibrateF == 0) {
        return 0;
    }
    pv = &v;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_2EC5C(pv2, 4, (u16 *)lbl_1_data_197A);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_2ED58(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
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
        s16 *pp = (s16 *)(v.data + j);
        s16 *pp2 = pp;

        pad = (s16)(s32)*pp2;
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_1150[(s16)pad]) != 0) {
            cnt++;
        }
    }
    ok2 = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        OpDelete(old2);
    }
    return ok2;
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M745INTVEC *fn_1_2E03C(M745INTVEC *thisP, s16 del)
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
M745INTVEC *fn_1_2E0D0(M745INTVEC *thisP, s16 del)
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

#pragma dont_inline off
#pragma inline_depth (smart)
u16 fn_1_2E15C(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? (u16)0 : HuPadBtn[pad];
}
#pragma dont_inline reset
#pragma inline_depth (smart)


#pragma dont_inline off
#pragma inline_depth (smart)
u16 fn_1_2E20C(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? (u16)0 : HuPadBtnDown[pad];
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma inline_depth (smart)


#pragma dont_inline off
#pragma inline_depth (smart)
u16 fn_1_2E2BC(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? (u16)0 : HuPadBtnRep[pad];
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma inline_depth (smart)

#pragma dont_inline off
f32 fn_1_2E36C(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? 0.0f : HuPadStkXf[pad];
}
#pragma dont_inline reset


#pragma dont_inline off
f32 fn_1_2E434(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? 0.0f : HuPadStkYf[pad];
}
#pragma dont_inline reset


#pragma dont_inline off
f32 fn_1_2E4FC(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? 0.0f : HuPadSubStkXf[pad];
}
#pragma dont_inline reset


#pragma dont_inline off
f32 fn_1_2E5C4(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? 0.0f : HuPadSubStkYf[pad];
}
#pragma dont_inline reset


#pragma dont_inline off
f32 fn_1_2E68C(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? 0.0f : HuPadTrigLf[pad];
}
#pragma dont_inline reset


#pragma dont_inline off
f32 fn_1_2E754(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? 0.0f : HuPadTrigRf[pad];
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma inline_depth (smart)
/* Character pad: D-stick direction bits (0 for COM). */
u8 fn_1_2E81C(void *p)
{
    s32 pad;
    s32 idx;
    u8 v;
    s32 com;
    s32 tmp;

    com = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)com) {
        idx = -1;
    } else {
        idx = GwPlayerConf[CHROBJ->slot].padNo;
    }
    tmp = idx;
    pad = tmp;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStk[pad];
    }

    return v;
}
#pragma dont_inline reset
#pragma inline_depth (smart)


#pragma dont_inline off
#pragma inline_depth (smart)
/* Character pad: D-stick direction bits (0 for COM). */
u8 fn_1_2E8C8(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? (u8)0 : HuPadDStkRep[pad];
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma inline_depth (smart)


#pragma dont_inline off
#pragma inline_depth (smart)
/* Character pad: D-stick direction bits (0 for COM). */
u8 fn_1_2E974(void *p)
{
    s32 pad = fn_1_2DCCC(p);

    return pad < 0 ? (u8)0 : HuPadDStkDown[pad];
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
static s32 M783_ChrIsCom(M745CHR *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}
static s32 M783_ChrPad(M745CHR *p)
{
    return (u8)M783_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}
s32 fn_1_2EA20(M745CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}
#pragma dont_inline reset
#pragma inline_depth (smart)


#pragma dont_inline off
#pragma inline_depth (smart)
s32 fn_1_2EACC(M745CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma inline_depth (smart)

#pragma dont_inline off
f32 fn_1_2EB78(M745CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_2EBC8(u8 v)
{
    lbl_1_data_1978 = v;
}
#pragma dont_inline reset

#pragma dont_inline on
M745INTVEC *fn_1_2EBD8(M745INTVEC *thisP, s16 del)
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
#pragma inline_depth (smart)
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2EC5C {
extern "C" char lbl_1_data_1991[];
extern "C" char lbl_1_data_197C[];
extern "C" void fn_1_2EC5C(__vector<u16, lbl_1_data_1991> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_197C);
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
#pragma dont_inline reset
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline off
#pragma inline_depth (smart)
#pragma cplusplus on
namespace std {
namespace __fn_1_2ED58 {
extern "C" char lbl_1_data_1991[];
extern "C" char lbl_1_data_19AB[];
extern "C" void fn_1_2ED58(__vector<u16, lbl_1_data_1991> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_19AB);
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
#pragma dont_inline reset
#pragma inline_depth (smart)

#pragma dont_inline on
void RandSeed(u32 seed)
{
    fn_1_2C904(&lbl_1_bss_B8, seed);
}
#pragma dont_inline reset

/* Random 32-bit integer. */
s32 fn_1_2F138(void)
{
    return fn_1_2CCC8(&lbl_1_bss_B8);
}

#pragma dont_inline on
s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_2CCC8(&lbl_1_bss_B8) % n;
    }
    return r;
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_2F1BC(void)
{
    return fn_1_2D734(&lbl_1_bss_B8);
}
#pragma dont_inline reset

#pragma dont_inline off
f32 fn_1_2F1E4(f32 scale)
{
    return scale * fn_1_2D3BC(&lbl_1_bss_B8);
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_2F21C(f32 a, f32 b)
{
    return a + (b - a) * fn_1_2CE60(&lbl_1_bss_B8);
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_2F26C(void)
{
    fn_1_2C904(&lbl_1_bss_B8, 5489);
}
#pragma dont_inline reset

#pragma push
#pragma cplusplus on
extern "C" M745CHRSLOT *fn_1_A2BC(M745CHRSLOT *self, s16 del)
{
    M745VObj *c;

    if (self != 0) {
        self->base.vtbl = lbl_1_data_560;
        fn_1_25568(&self->reg, -1);
        if (&self->ctrl != 0) {
            c = (M745VObj *)self->ctrl;
            if (c != 0) {
                c = c->vdtor(1);
            }
        }
        fn_1_2DC6C(&self->player, 0);
        fn_1_26280(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma pop
