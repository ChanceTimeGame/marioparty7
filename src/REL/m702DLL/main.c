#define M702DLL_IMPL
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
#pragma cplusplus on
/* C++ view of GAMESHELL for its virtual calls (same slots as GAMESHELLVTBL). */
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objMan) = 0;
    virtual void update() = 0;
    virtual void onExit() = 0;
};
#pragma cplusplus reset
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))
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
typedef struct M702Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M702RANGE;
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
/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M702Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M702SPHERE;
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
typedef struct M702LookEx_s {
    /* 0x00 */ M702LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M702LOOKEX;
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
typedef struct M702RegIns_s {
    struct M702RegNode_s *it;
    u8 ok;
} REGINS;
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
#define CHROBJ ((M702CHROBJ *)p)
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;
/* Derived game object (size 0x370): shell base, thread sub-object at +0x30, state holder at +0x368. */
typedef struct M702GameObj_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* thread wrapper: vtable at +0x30, OSThread at +0x38 */
    /* 0x368 */ void *state; /* 0x38 byte holder: MgTimer id at +0x30, vector at +0x34 */
    /* 0x36C */ u8 pad36C[4];
} M702GAMEOBJ;


extern void *lbl_1_bss_10;
extern SPRCACHE *lbl_1_bss_100;
extern void *lbl_1_bss_118;
extern void *lbl_1_bss_11C;
extern u8 lbl_1_bss_12C;
extern u8 lbl_1_bss_12D;
extern u8 lbl_1_bss_130;
extern u8 lbl_1_bss_131;
extern M702MT lbl_1_bss_138;
extern void *lbl_1_bss_3C;
extern void *lbl_1_bss_40;
extern s32 lbl_1_bss_44;
extern M702REG *lbl_1_bss_64;
extern GAMESHELL *lbl_1_bss_68;
extern s32 lbl_1_bss_C4;
extern void *lbl_1_data_11E0;
extern u8 lbl_1_data_11F0;
extern char lbl_1_data_1219[];
extern u8 lbl_1_data_1270[];
extern void *lbl_1_data_12E8[];
extern u8 lbl_1_data_1360; /* rumble enabled */
extern M702SNDVIEW lbl_1_data_408[16];
extern M702RANGE lbl_1_data_4C8;
extern u8 lbl_1_data_50;
extern Vec lbl_1_rodata_E0;
extern GXVtxDescList lbl_1_rodata_128[];
extern GXVtxAttrFmtList lbl_1_rodata_140[];
extern s8 lbl_1_rodata_180[];
extern u8 lbl_1_rodata_1C0[];
extern u8 lbl_1_rodata_1E0[];
extern f32 lbl_1_rodata_9EC;
extern f32 lbl_1_rodata_9F0;
extern f32 lbl_1_rodata_A34;
extern f32 lbl_1_rodata_A3C;
extern f32 lbl_1_rodata_AC[4];
extern M702DELEGATE lbl_1_rodata_8D8;
extern f32 lbl_1_rodata_A80;
extern f64 lbl_1_rodata_B20;
extern u32 lbl_1_rodata_C88[2];

/* intrusive list header: count, then a sentinel node whose links point at itself */
typedef struct M702ListNode_s {
    /* 0x0 */ struct M702ListNode_s *prev;
    /* 0x4 */ struct M702ListNode_s *next;
} M702LISTNODE;
typedef struct M702List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M702LISTNODE head;
} M702LIST;
typedef struct M702FKey_s {
    /* 0x0 */ f32 unk0;
    /* 0x4 */ f32 unk4;
    /* 0x8 */ f32 key;
} M702FKEY;
/* stack node pushed on the list at lbl_1_bss_110 */
typedef struct M702PNode_s {
    /* 0x0 */ struct M702PNode_s *next;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 a;
} M702PNODE;

/* remaining .data/.bss objects, typed from the symbol table */
extern u8 lbl_1_data_0[0x10];
extern f32 lbl_1_data_10[4];
extern s32 lbl_1_data_20[3];
extern u8 lbl_1_data_2C[0x4];
extern s32 lbl_1_data_30[3];
extern u8 lbl_1_data_3C[0x14];
extern u8 lbl_1_data_64[0x14];
extern char lbl_1_data_78[21];
extern char lbl_1_data_8D[26];
extern u8 lbl_1_data_A7[0x21];
extern u8 lbl_1_data_C8[0x24];
extern u8 lbl_1_data_EC[0x20];
extern u8 lbl_1_data_10C[0x1C];
extern u8 lbl_1_data_128[0x30];
extern u8 lbl_1_data_158[0x10];
extern f32 lbl_1_data_168[12];
extern f32 lbl_1_data_198[12];
extern f32 lbl_1_data_1C8[12];
extern f32 lbl_1_data_1F8[3];
extern s32 lbl_1_data_204[3];
extern s32 lbl_1_data_210[3];
extern s32 lbl_1_data_21C[3];
extern s32 lbl_1_data_228[3];
extern s32 lbl_1_data_234[3];
extern s32 lbl_1_data_240[3];
extern s32 lbl_1_data_24C[3];
extern s32 lbl_1_data_258[3];
extern s32 lbl_1_data_264[3];
extern s32 lbl_1_data_270[3];
extern s32 lbl_1_data_27C[3];
extern s32 lbl_1_data_288[3];
extern s32 lbl_1_data_294[3];
extern s32 lbl_1_data_2A0[3];
extern s32 lbl_1_data_2AC[3];
extern s32 lbl_1_data_2B8[3];
extern s32 lbl_1_data_2C4[3];
extern s32 lbl_1_data_2D0[3];
extern u8 lbl_1_data_2DC[0x20];
extern char lbl_1_data_2FC[29];
extern char lbl_1_data_319[0x1F];
extern u8 lbl_1_data_338[0x4];
extern s32 lbl_1_data_33C[3];
extern s32 lbl_1_data_348[3];
extern u8 lbl_1_data_354[0x24];
extern u8 lbl_1_data_378[0x24];
extern char lbl_1_data_39C[21];
extern u8 lbl_1_data_3B1[0x37];
extern u8 lbl_1_data_3E8[0x20];
extern char lbl_1_data_4D8[27];
extern u8 lbl_1_data_4F3[0x1D];
extern char lbl_1_data_510[12];
extern char lbl_1_data_51C[8];
extern char lbl_1_data_524[0x29];
extern char lbl_1_data_54D[26];
extern char lbl_1_data_567[29];
extern u8 lbl_1_data_584[0x24];
extern u8 lbl_1_data_5A8[0x20];
extern char lbl_1_data_5C8[11];
extern char lbl_1_data_5D3[11];
extern char lbl_1_data_5DE[11];
extern char lbl_1_data_5E9[11];
extern char lbl_1_data_5F4[11];
extern char lbl_1_data_5FF[11];
extern char lbl_1_data_60A[11];
extern char lbl_1_data_615[11];
extern char lbl_1_data_620[11];
extern char lbl_1_data_62B[11];
extern char lbl_1_data_636[11];
extern char lbl_1_data_641[11];
extern char lbl_1_data_64C[11];
extern char lbl_1_data_657[11];
extern char lbl_1_data_662[11];
extern char lbl_1_data_66D[11];
extern char lbl_1_data_678[11];
extern char lbl_1_data_683[11];
extern char lbl_1_data_68E[11];
extern char lbl_1_data_699[11];
extern char lbl_1_data_6A4[11];
extern char lbl_1_data_6AF[11];
extern char lbl_1_data_6BA[11];
extern char lbl_1_data_6C5[11];
extern char lbl_1_data_6D0[11];
extern char lbl_1_data_6DB[11];
extern char lbl_1_data_6E6[11];
extern char lbl_1_data_6F1[11];
extern char lbl_1_data_6FC[11];
extern char lbl_1_data_707[11];
extern char lbl_1_data_712[11];
extern char lbl_1_data_71D[11];
extern char lbl_1_data_728[11];
extern char lbl_1_data_733[11];
extern char lbl_1_data_73E[11];
extern char lbl_1_data_749[11];
extern char lbl_1_data_754[11];
extern char lbl_1_data_75F[11];
extern char lbl_1_data_76A[11];
extern char lbl_1_data_775[11];
extern char lbl_1_data_780[11];
extern char lbl_1_data_78B[11];
extern char lbl_1_data_796[11];
extern char lbl_1_data_7A1[11];
extern char lbl_1_data_7AC[11];
extern char lbl_1_data_7B7[11];
extern char lbl_1_data_7C2[11];
extern char lbl_1_data_7CD[11];
extern char lbl_1_data_7D8[11];
extern char lbl_1_data_7E3[11];
extern char lbl_1_data_7EE[11];
extern char lbl_1_data_7F9[11];
extern char lbl_1_data_804[11];
extern char lbl_1_data_80F[11];
extern char lbl_1_data_81A[11];
extern char lbl_1_data_825[11];
extern char lbl_1_data_830[11];
extern char lbl_1_data_83B[11];
extern char lbl_1_data_846[11];
extern char lbl_1_data_851[11];
extern char lbl_1_data_85C[11];
extern char lbl_1_data_867[11];
extern char lbl_1_data_872[11];
extern char lbl_1_data_87D[11];
extern char lbl_1_data_888[11];
extern char lbl_1_data_893[11];
extern char lbl_1_data_89E[11];
extern char lbl_1_data_8A9[11];
extern char lbl_1_data_8B4[11];
extern char lbl_1_data_8BF[11];
extern char lbl_1_data_8CA[11];
extern char lbl_1_data_8D5[11];
extern char lbl_1_data_8E0[11];
extern char lbl_1_data_8EB[11];
extern char lbl_1_data_8F6[11];
extern char lbl_1_data_901[11];
extern char lbl_1_data_90C[11];
extern char lbl_1_data_917[11];
extern char lbl_1_data_922[11];
extern char lbl_1_data_92D[11];
extern char lbl_1_data_938[11];
extern char lbl_1_data_943[11];
extern char lbl_1_data_94E[11];
extern char lbl_1_data_959[11];
extern char lbl_1_data_964[11];
extern char lbl_1_data_96F[11];
extern char lbl_1_data_97A[11];
extern char lbl_1_data_985[11];
extern char lbl_1_data_990[11];
extern char lbl_1_data_99B[11];
extern char lbl_1_data_9A6[11];
extern char lbl_1_data_9B1[11];
extern char lbl_1_data_9BC[11];
extern char lbl_1_data_9C7[11];
extern char lbl_1_data_9D2[11];
extern char lbl_1_data_9DD[11];
extern char lbl_1_data_9E8[11];
extern char lbl_1_data_9F3[11];
extern char lbl_1_data_9FE[11];
extern char lbl_1_data_A09[11];
extern char lbl_1_data_A14[11];
extern char lbl_1_data_A1F[11];
extern char lbl_1_data_A2A[11];
extern char lbl_1_data_A35[11];
extern char lbl_1_data_A40[11];
extern char lbl_1_data_A4B[11];
extern char lbl_1_data_A56[11];
extern char lbl_1_data_A61[11];
extern char lbl_1_data_A6C[11];
extern char lbl_1_data_A77[11];
extern char lbl_1_data_A82[11];
extern char lbl_1_data_A8D[11];
extern char lbl_1_data_A98[11];
extern char lbl_1_data_AA3[11];
extern char lbl_1_data_AAE[11];
extern char lbl_1_data_AB9[11];
extern char lbl_1_data_AC4[11];
extern char lbl_1_data_ACF[11];
extern char lbl_1_data_ADA[11];
extern char lbl_1_data_AE5[11];
extern char lbl_1_data_AF0[11];
extern char lbl_1_data_AFB[11];
extern char lbl_1_data_B06[11];
extern char lbl_1_data_B11[11];
extern char lbl_1_data_B1C[11];
extern char lbl_1_data_B27[11];
extern char lbl_1_data_B32[11];
extern char lbl_1_data_B3D[11];
extern char lbl_1_data_B48[11];
extern char lbl_1_data_B53[11];
extern char lbl_1_data_B5E[11];
extern char lbl_1_data_B69[11];
extern char lbl_1_data_B74[11];
extern char lbl_1_data_B7F[11];
extern char lbl_1_data_B8A[11];
extern char lbl_1_data_B95[11];
extern char lbl_1_data_BA0[11];
extern char lbl_1_data_BAB[11];
extern char lbl_1_data_BB6[11];
extern char lbl_1_data_BC1[11];
extern char lbl_1_data_BCC[11];
extern char lbl_1_data_BD7[11];
extern char lbl_1_data_BE2[11];
extern char lbl_1_data_BED[11];
extern char lbl_1_data_BF8[11];
extern char lbl_1_data_C03[11];
extern char lbl_1_data_C0E[11];
extern char lbl_1_data_C19[11];
extern char lbl_1_data_C24[11];
extern char lbl_1_data_C2F[11];
extern char lbl_1_data_C3A[11];
extern char lbl_1_data_C45[11];
extern char lbl_1_data_C50[11];
extern char lbl_1_data_C5B[11];
extern char lbl_1_data_C66[11];
extern char lbl_1_data_C71[11];
extern char lbl_1_data_C7C[11];
extern char lbl_1_data_C87[11];
extern char lbl_1_data_C92[11];
extern char lbl_1_data_C9D[11];
extern char lbl_1_data_CA8[11];
extern char lbl_1_data_CB3[11];
extern char lbl_1_data_CBE[11];
extern char lbl_1_data_CC9[11];
extern char lbl_1_data_CD4[11];
extern char lbl_1_data_CDF[11];
extern char lbl_1_data_CEA[11];
extern char lbl_1_data_CF5[11];
extern char lbl_1_data_D00[11];
extern char lbl_1_data_D0B[11];
extern char lbl_1_data_D16[11];
extern char lbl_1_data_D21[11];
extern char lbl_1_data_D2C[11];
extern char lbl_1_data_D37[11];
extern char lbl_1_data_D42[11];
extern char lbl_1_data_D4D[11];
extern char lbl_1_data_D58[11];
extern char lbl_1_data_D63[11];
extern char lbl_1_data_D6E[11];
extern char lbl_1_data_D79[11];
extern char lbl_1_data_D84[11];
extern char lbl_1_data_D8F[11];
extern char lbl_1_data_D9A[11];
extern char lbl_1_data_DA5[11];
extern char lbl_1_data_DB0[11];
extern char lbl_1_data_DBB[11];
extern char lbl_1_data_DC6[11];
extern char lbl_1_data_DD1[11];
extern char lbl_1_data_DDC[11];
extern char lbl_1_data_DE7[11];
extern char lbl_1_data_DF2[11];
extern char lbl_1_data_DFD[11];
extern char lbl_1_data_E08[11];
extern char lbl_1_data_E13[11];
extern char lbl_1_data_E1E[11];
extern char lbl_1_data_E29[11];
extern char *lbl_1_data_E34[0xC4]; /* motion key names, .data 0x00000E34 */
extern char lbl_1_data_1144[40];
extern char lbl_1_data_116C[29];
extern u8 lbl_1_data_1189[0x1F];
extern char lbl_1_data_11A8[56];
extern u8 lbl_1_data_1200;
extern u8 lbl_1_data_1201;
extern u8 lbl_1_data_1202;
extern u8 lbl_1_data_1203;
extern char lbl_1_data_1204[21];
extern char lbl_1_data_1233[27];
extern u8 lbl_1_data_124E[0x22];
extern s32 lbl_1_data_1280[3];
extern u8 lbl_1_data_128C;
extern u8 lbl_1_data_128D;
extern u8 lbl_1_data_128E;
extern u8 lbl_1_data_128F[0x1E];
extern char lbl_1_data_12AD[26];
extern char lbl_1_data_12C7[0x21];
extern u8 lbl_1_data_12F8[0x68];
extern u8 lbl_1_data_1362[0x2];
extern char lbl_1_data_1364[21];
extern char lbl_1_data_1379[26];
extern char lbl_1_data_1393[29];
extern u8 lbl_1_data_13B0[0x10];
extern char lbl_1_data_13C0[11];
extern char lbl_1_data_13CB[25];
extern char lbl_1_data_13E4[61];
extern char lbl_1_data_1421[16];
extern s32 lbl_1_bss_0;
extern f32 lbl_1_bss_4;
extern f32 lbl_1_bss_8;
extern f32 lbl_1_bss_C;
extern s32 lbl_1_bss_18;
extern f32 lbl_1_bss_1C;
extern f32 lbl_1_bss_20;
extern f32 lbl_1_bss_24;
extern s32 lbl_1_bss_28;
extern f32 lbl_1_bss_2C;
extern f32 lbl_1_bss_30;
extern f32 lbl_1_bss_34;
extern u8 lbl_1_bss_38;
extern s32 lbl_1_bss_48;
extern s32 lbl_1_bss_4C;
extern s32 lbl_1_bss_50;
extern s32 lbl_1_bss_54;
extern f32 lbl_1_bss_58;
extern f32 lbl_1_bss_5C;
extern f32 lbl_1_bss_60;
extern s32 lbl_1_bss_70;
extern s32 lbl_1_bss_74;
extern s32 lbl_1_bss_78[2];
extern s32 lbl_1_bss_80;
extern f32 lbl_1_bss_84;
extern f32 lbl_1_bss_88;
extern f32 lbl_1_bss_8C;
extern s32 lbl_1_bss_90;
extern f32 lbl_1_bss_94;
extern f32 lbl_1_bss_98;
extern f32 lbl_1_bss_9C;
extern s32 lbl_1_bss_A0;
extern s32 lbl_1_bss_A4;
extern s32 lbl_1_bss_A8;
extern u8 lbl_1_bss_AC[0xC];
extern s32 lbl_1_bss_B8[3];
extern f32 lbl_1_bss_C8;
extern f32 lbl_1_bss_CC;
extern f32 lbl_1_bss_D0[2];
extern s32 lbl_1_bss_D8;
extern f32 lbl_1_bss_DC;
extern const f32 lbl_1_bss_E0; /* .bss 0x000000E0; a C++ `const f32` with a run-time initializer (set once in the static init) */
extern f32 lbl_1_bss_E4;
extern f32 lbl_1_bss_E8;
extern f32 lbl_1_bss_EC;
extern f32 lbl_1_bss_F0;
extern f32 lbl_1_bss_F4;
extern s32 lbl_1_bss_F8;
extern s8 lbl_1_bss_FC;
extern OPHEAP *lbl_1_bss_108;
extern s32 lbl_1_rodata_248;
extern s32 lbl_1_rodata_24C;
extern f32 lbl_1_rodata_A38;
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);
extern s32 lbl_1_bss_110[2];
extern s32 lbl_1_bss_120;
extern s32 lbl_1_bss_124;
extern s32 lbl_1_bss_128;
extern u8 lbl_1_bss_B00;
extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const void *fmt, ...);

GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_68;
}
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}
typedef struct M702Ramp_s {
    /* 0x00 */ s32 total; /* frames */
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M702RAMP;
typedef struct M702VtblObj_s {
    /* 0x00 */ void *vtbl;
} M702VTBLOBJ;
typedef struct M702VtblObj8_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
} M702VTBLOBJ8;
typedef struct M702Blend_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M702LOOK look; /* camera position / up / target written to the Hu3D camera */
    /* 0x34 */ M702RAMP ramp; /* eased 0..1 time */
    /* 0x48 */ M702POSE from;
    /* 0x64 */ M702POSE to;
    /* 0x80 */ M702LOOKEX cam; /* camera state pushed to Hu3D camera 3 */
} M702BLEND;
typedef struct M702Pchr_s {
    /* 0x00 */ s32 slot; /* GwPlayerConf index */
    /* 0x04 */ M702CHAR ch;
    /* 0x18 */ M702OBJ obj; /* registered object (vtbl at +0x20) */
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M702DELEGATE cb2C; /* initial state: lbl_1_data_240 */
    /* 0x38 */ M702DELEGATE cb;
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
    /* 0x88 */ M702RAMP ramp;
    /* 0x9C */ f32 f9C;
    /* 0xA0 */ f32 fA0;
    /* 0xA4 */ void *ctrl; /* human input (0x8 B) or AI (0x20 B) controller */
} M702PCHR; /* size 0xA8 */
typedef struct M702Input_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M702PCHR *chr;
} M702INPUT;
typedef struct M702Tmr_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ void *chr; /* owning character object */
    /* 0x08 */ s32 idx; /* difficulty / level index into the time table */
    /* 0x0C */ M702DELEGATE cb;
    /* 0x18 */ s32 src;
    /* 0x1C */ s32 timer; /* frames */
} M702TMR;
typedef struct M702AiVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*done)(struct M702Ai_s *ai);
} M702AIVTBL;
typedef struct M702Ai_s {
    /* 0x00 */ M702AIVTBL *vtbl;
    /* 0x04 */ M702PCHR *chr;
    /* 0x08 */ s32 level; /* skill, index into lbl_1_data_10 (hit distances) */
    /* 0x0C */ M702DELEGATE cb;
    /* 0x18 */ s32 target; /* player index of the row to walk to, -1 = none */
    /* 0x1C */ s32 timer; /* frames until the next retarget */
} M702AI;
#pragma cplusplus on
/* C++ view of M702AI: done() is its first virtual after the destructor (vtable +0xC). */
class M702AiV {
public:
    virtual ~M702AiV() = 0;
    virtual void done() = 0;
};
#pragma cplusplus reset
#pragma dont_inline off
static Vec *M702_VecDtor(Vec *x)
{
    return x;
}
#pragma dont_inline reset
static M702MOTENT *M702_MotDtor(M702MOTENT *x)
{
    return x;
}
static M702QENT *M702_QEntDtor(M702QENT *x)
{
    return x;
}

M702BLEND *fn_1_0(M702BLEND *thisP);
M702VTBLOBJ8 *fn_1_1C8(M702VTBLOBJ8 *thisP, s16 del);
void fn_1_244(M702BLEND *thisP, f32 sec);
void fn_1_2A0(M702BLEND *thisP, f32 sec);
s32 fn_1_444(M702BLEND *thisP);
void fn_1_464(M702BLEND *thisP, f32 f1);
GAMESHELL *fn_1_51C(GAMESHELL *thisP, s16 del);
f32 fn_1_578(M702RAMP *r);
void fn_1_658(M702RAMP *r, f32 to, s32 total);
void fn_1_69C(M702RAMP *r, f32 a, f32 b, s32 total);
f32 SecToFramesF32(f32 sec);
void fn_1_6E4(void);
s32 SecToFrames(s32 sec);
M702VTBLOBJ *fn_1_764(M702VTBLOBJ *thisP, s16 del);
s32 fn_1_7D0(M702INPUT *thisP, f32 f1);
struct M702Tmr_s *fn_1_84C(struct M702Tmr_s *thisP, void *chr);
M702VTBLOBJ *fn_1_8DC(M702VTBLOBJ *thisP, s16 del);
void fn_1_948(M702TMR *thisP);
typedef struct M702CbObj_s {
    /* 0x00 */ u8 base[0xC];
    /* 0x0C */ M702DELEGATE cb;
} M702CBOBJ;
void fn_1_A20(M702CBOBJ *thisP);
void fn_1_A68(M702AI *thisP);
M702INTVEC *fn_1_C30(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_CC4(M702INTVEC *thisP, s16 del);
void fn_1_D50(M702AI *thisP, f32 f1);
void fn_1_FB8(M702AI *thisP, f32 f1);
void *fn_1_1190(void **thisP, s16 del);
void fn_1_11E8(void);
M702INTVEC *fn_1_11EC(M702INTVEC *thisP, s16 del);
void fn_1_1270(M702VEC *v, u32 n, s32 *valp);
void VecInsert(M702INTVEC *vec, s32 *pos, u32 n, s32 *val);
void fn_1_1720(void);
struct M702Part_s;
s32 fn_1_17F8(struct M702Part_s *p);
void fn_1_1958(struct M702Part_s *obj, Mtx cam, Mtx base);
struct M702ListOwner_s;
void *fn_1_19F4(struct M702ListOwner_s *thisP);
typedef struct M753ListNode_s {
    /* 0x0 */ struct M753ListNode_s *prev;
    /* 0x4 */ struct M753ListNode_s *next;
} M753LISTNODE;

typedef struct M753List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M753LISTNODE head;
} M753LIST;

void * fn_1_1AE0(M753LIST *thisP, s16 del);
M702LIST *fn_1_1B78(M702LIST *thisP, s16 del);
struct M702ListOwner_s;
struct M702ListOwner_s *fn_1_1C08(struct M702ListOwner_s *thisP, s16 del);
void fn_1_1D24(Vec *pos, s32 count);
struct M702ListOwner_s;
void fn_1_1F68(struct M702ListOwner_s *thisP);
void fn_1_2150(struct M702ListOwner_s *thisP, Mtx cam);
void fn_1_2270(void *thisP);
void fn_1_23E4(void *thisP);
M702LIST *fn_1_2410(M702LIST *thisP, s16 del);
void fn_1_2498(M702LISTNODE **out, M702LIST *list, M702LISTNODE **first, M702LISTNODE **last);
struct M702PartNode_s;
void fn_1_2574(struct M702PartNode_s **out, M702LIST *list, struct M702PartNode_s **it);
struct M702PartNode_s;
s32 fn_1_25FC(struct M702PartNode_s **out, M702LIST *list, struct M702PartNode_s **pos, struct M702Part_s *val);
void fn_1_27B8(M702LIST *list);
void fn_1_27EC(void);
struct M702ListOwner_s *fn_1_2864(struct M702ListOwner_s *thisP, s16 del);
GAMESHELL *fn_1_28E4(GAMESHELL *thisP, s16 del);
f32 fn_1_2940(f32 f1);
asm void fn_1_2980(void);
asm void fn_1_2988(void);
asm void fn_1_2990(void);
struct M702BufOwner_s *fn_1_2998(struct M702BufOwner_s *thisP, s16 del);
void fn_1_2A30(s32 v);
void *fn_1_2A40(void *thisP, s16 del);
void fn_1_2AA4(void *data);
void fn_1_2AE8(void *data);
void fn_1_2B2C(void *data);
void fn_1_2B4C(void *data);
void fn_1_2B90(void *data);
void *fn_1_2BD4(void *thisP, s16 del);
M702GAMEOBJ *Game_ctor(M702GAMEOBJ *thisP);
M702GAMEOBJ *Game_dtor(M702GAMEOBJ *thisP, s16 del);
void Game_Setup(M702GAMEOBJ *game);
void Game_Update(M702GAMEOBJ *game);
void Game_Run(M702GAMEOBJ *game);
u8 Game_EndCheck(M702GAMEOBJ *game);
void Game_OnExit(void);
u8 **fn_1_30F4(u8 **thisP, s16 del);
void fn_1_3180(void);
f64 fn_1_3254(f64 sec);
asm void Game_RunThunk(void);
asm void Game_dtorThunk(void);
void ObjectSetup(void);
void fn_1_32D8(void);
void *fn_1_3358(struct M702Backdrop_s *thisP);
struct M702Backdrop_s *fn_1_35EC(struct M702Backdrop_s *thisP, s16 del);
void fn_1_3680(void);
struct M702ModelHolder_s *fn_1_3684(struct M702ModelHolder_s *thisP, s16 del);
void fn_1_3700(void *p);
void fn_1_372C(M702CHROBJ *o, s32 slot);
GAMESHELL *fn_1_3734(GAMESHELL *thisP, s16 del);
void fn_1_3790(void);
void fn_1_37EC(void);
void fn_1_38CC(void);
void fn_1_391C(void);
void fn_1_3A30(void);
void fn_1_3A80(void);
void fn_1_3AD0(M702VEC *vp);
M702PCHR *fn_1_3BC8(s32 index);
s32 fn_1_3C00(Vec *out);
s32 fn_1_3DD0(void);
struct M702Pchr_s *fn_1_3DE0(struct M702Pchr_s *thisP, s32 idx, Vec *pos);
M702PCHR *fn_1_40D0(M702PCHR *thisP, s16 del);
void fn_1_418C(M702PCHR *thisP);
void fn_1_41CC(void);
M702INTVEC *fn_1_428C(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_4320(M702INTVEC *thisP, s16 del);
void fn_1_43AC(M702OBJ *volatile a0, M702OBJ *volatile a1);
void fn_1_445C(M702OBJ *volatile a0, M702OBJ *volatile a1);
void fn_1_4684(void);
void fn_1_4688(M702PCHR *thisP);
void fn_1_475C(M702PCHR *thisP);
void fn_1_4994(M702PCHR *thisP);
void fn_1_4BD4(M702PCHR *thisP);
void fn_1_4CF8(M702PCHR *thisP);
void fn_1_4D40(M702PCHR *thisP);
void fn_1_4DC4(M702PCHR *thisP);
void fn_1_4F0C(M702PCHR *thisP, Vec *volatile src);
void fn_1_5088(M702PCHR *thisP);
void fn_1_51D4(M702PCHR *thisP, f32 sx, f32 sy);
void fn_1_5520(M702PCHR *thisP);
void fn_1_594C(M702PCHR *thisP);
void fn_1_5A4C(M702PCHR *thisP);
void fn_1_5C14(M702PCHR *thisP);
void fn_1_5CA4(M702PCHR *thisP);
void fn_1_5FC8(M702PCHR *thisP);
void fn_1_6020(M702PCHR *thisP);
void fn_1_6104(M702PCHR *thisP);
void fn_1_61E8(M702PCHR *thisP);
M702CTRLHOLDER *fn_1_628C(M702CTRLHOLDER *thisP, s16 del);
void fn_1_6308(M702VEC *v, M702SPHERE *pos, u32 n, M702SPHERE *val);
void fn_1_69B0(M702VEC *vp);
s32 fn_1_6A0C(M702VEC *v, s16 del);
void fn_1_6AB0(void);
f64 fn_1_6F2C(f64 sec);
f64 fn_1_6F40(f64 x);
s32 fn_1_6F74(s32 n);
M702INTVEC *fn_1_6FCC(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_7060(M702INTVEC *thisP, s16 del);
asm void fn_1_70EC(void);
asm void fn_1_70F4(void);
struct M702Pair_s;
void fn_1_70FC(M702VEC *v, struct M702Pair_s *f);
struct M702Flake_s;
struct M702Flake_s *fn_1_71A4(struct M702Flake_s *thisP, Vec *pos);
void fn_1_7260(struct M702Flake_s *thisP, Vec *target);
void fn_1_7350(struct M702Flake_s *thisP, Vec *target);
void fn_1_758C(struct M702Flake_s *obj, Mtx cam, Mtx base);
void fn_1_7648(struct M702Flake_s *fl, MtxPtr cam, M702SPHERE *center, GXColor *neg, GXColor *pos);
struct M702Flakes_s;
void *fn_1_79E8(struct M702Flakes_s *thisP);
M702INTVEC *fn_1_7FAC(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_8048(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_80DC(M702INTVEC *thisP, s16 del);
void fn_1_8168(struct M702Flakes_s *thisP);
void fn_1_8410(struct M702Flakes_s *thisP);
void fn_1_8818(struct M702Flakes_s *thisP);
s32 fn_1_8B5C(M702FKEY *a, M702FKEY *b);
void *fn_1_8B74(M702VEC *v, s16 del);
void *fn_1_8BD4(M702VEC *v, s16 del);
s32 fn_1_8C2C(f32 *a, f32 *b);
void fn_1_8C44(struct M702Flakes_s *thisP, MtxPtr cam);
void fn_1_91C0(void *thisP);
void fn_1_9320(void *unused, GXColor sub, GXColor add);
void fn_1_940C(struct M702Flakes_s *thisP, MtxPtr cam, MtxPtr tr);
struct M702Capture_s;
void *fn_1_96F8(struct M702Capture_s *thisP);
struct M702Capture_s *fn_1_98A0(struct M702Capture_s *thisP, s16 del);
void fn_1_99A0(struct M702Capture_s *thisP);
void fn_1_9A14(struct M702Capture_s *thisP, s32 a1);
void fn_1_9A74(struct M702Capture_s *thisP);
void fn_1_9B78(struct M702Capture_s *thisP, s32 unused);
void fn_1_9C64(struct M702Capture_s *thisP);
void fn_1_9EFC(struct M702Capture_s *thisP);
void fn_1_9F38(struct M702Capture_s *thisP);
void fn_1_9FA8(struct M702Capture_s *thisP);
struct M702Flakes_s *fn_1_A200(struct M702Flakes_s *thisP, s16 del);
M702INTVEC *fn_1_A3F0(M702INTVEC *thisP, s16 del);
void fn_1_A474(M702VEC *v, u32 n, void *valp);
void fn_1_A56C(M702VEC *v, u32 n);
void fn_1_A6A0(void);
asm void fn_1_A73C(void);
asm void fn_1_A744(void);
asm void fn_1_A74C(void);
asm void fn_1_A754(void);
M702VEC *fn_1_A75C(M702VEC *v, s16 del);
M702INTVEC *fn_1_A830(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_A8C4(M702INTVEC *thisP, s16 del);
typedef u8 (*M702CMP)(f32 *, f32 *);
void fn_1_A950(f32 **first, f32 **last, M702CMP cmp);
void fn_1_AD30(f32 **a, f32 **b, f32 **c, M702CMP cmp);
void fn_1_AE50(f32 **first, f32 **last, M702CMP cmp);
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
SPRCACHE *fn_1_E884(SPRCACHE *m);
void fn_1_E888(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_E8C8(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_EA30(SPRNODE *x, SPRNODE *root);
void fn_1_EE70(SPRNODE *x, SPRNODE **root);
void fn_1_EF38(SPRNODE *x, SPRNODE **root);
GAMESHELL *fn_1_F000(GAMESHELL *thisP, s16 del);
void fn_1_F05C(void *a);
void fn_1_F060(SPRCACHE *m);
void fn_1_F064(void *alloc, void *p, s32 n);
void fn_1_F08C(SPRCACHE *m, SPRPAIR *p);
void *fn_1_F090(s32 size);
void fn_1_F114(void);
void fn_1_F1E0(s32 a, s32 b, M702PNODE *node);
void fn_1_F208(void);
asm s32 fn_1_F268(M702DELEGATE *m);
asm u8 fn_1_F298(M702DELEGATE *a, M702DELEGATE *b);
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
void fn_1_127CC(M702CHAR *c, u32 *keys, s32 n);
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
void fn_1_12EE0(M702VEC *v, M702MOTENT *volatile pos, u32 n, M702MOTENT *val);
M702VEC *fn_1_13518(M702VEC *v, s16 del);
void fn_1_135A4(M702VEC *v);
void fn_1_13600(void);
void fn_1_13604(void);
void *fn_1_13608(void *p);
void fn_1_1366C(void *p, s32 a, s32 b);
void fn_1_13670(M702LOOK *dst, M702LOOK *src);
void *fn_1_136D0(M702EVHUB *p);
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
void *fn_1_15688(void *a);
void *fn_1_1568C(SPRCACHE *m);
void *fn_1_15694(void *m);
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
void fn_1_17AD0(void *a);
void fn_1_17AD4(void *a);
void *fn_1_17AD8(void *p);
void fn_1_17ADC(void *p);
void fn_1_17AE0(void *p);
void fn_1_17AE4(void *alloc, void *p, s32 n);
void fn_1_17B0C(void *m, void *pair);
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
struct M702PQ_s *fn_1_1875C(struct M702PQ_s *v, u8 *volatile cmp, M702VEC *src);
void fn_1_18840(M702QENT *first, M702QENT *last, u8 *cmp);
void fn_1_18968(M702QENT *first, M702QENT *last, u8 *cmp);
void fn_1_18A8C(M702QENT *first, M702QENT *last, u8 *cmp);
void fn_1_18C14(M702QENT *first, s32 len, s32 hole, M702QENT *val, u8 *cmp);
void *fn_1_18D00(s32 size, void *p);
void fn_1_18D08(char *msg);
void *fn_1_18D44(struct M702Obj_s *thisP, s32 type);
#pragma dont_inline on
void *fn_1_18DC8(M702VEC *v, s16 del);
void *fn_1_18E20(void *obj, s16 del);
M702REG *fn_1_18E8C(M702REG *thisP);
SPRCACHE *fn_1_18F18(SPRCACHE *m, s16 del);
void *fn_1_18F9C(M702REG *thisP, s16 del);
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
SPRNODE **fn_1_19C3C(SPRNODE **out, SPRCACHE *m, s32 *key);
SPRPAIR *fn_1_19D48(SPRCACHE *m, s32 *key);
u8 fn_1_19E70(REGMAP *m, s32 *key);
SPRNODE *fn_1_19FB4(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1A0C0(SPRCACHE *m, SPRNODE *n);
void *fn_1_1A520(SPRCACHE *m);
void *fn_1_1A528(void *a);
REGINS *fn_1_1A52C(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1A680(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_1A6C0(SPRCACHE *m, SPRNODE *n);
void *fn_1_1AB20(SPRCACHE *m);
void *fn_1_1AB28(void *a);
REGINS *fn_1_1AB2C(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1AC80(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1ACC0(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
SPRNODE *fn_1_1AE28(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_1AF90(REGMAP *m, REGNODE **it);
GAMESHELL *fn_1_1B0CC(GAMESHELL *thisP, s16 del);
void fn_1_1B128(LNODE *list, void (*fn)(void *obj));
void *fn_1_1B218(M702VEC *v, s16 del);
void fn_1_1B270(void *a);
void fn_1_1B274(void *a);
void fn_1_1B278(void *a);
void fn_1_1B27C(void *a);
void fn_1_1B280(void *alloc, void *p, s32 n);
void fn_1_1B2A8(void *alloc, void *p);
void fn_1_1B2AC(void *alloc, void *p, s32 n);
void fn_1_1B2D4(void *alloc, void *p);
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
s16 fn_1_1CE78(M702MODELREC *thisP, s16 id);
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
s32 fn_1_1F748(void *p);
void fn_1_1F764(s32 *self, s32 type, s32 time);
s32 fn_1_1F834(void);
M702INTVEC *fn_1_1F9EC(M702INTVEC *thisP, s16 del);
M702INTVEC *fn_1_1FA80(M702INTVEC *thisP, s16 del);
s32 fn_1_1FB0C(void *p);
u32 fn_1_1FBBC(void *p);
s32 fn_1_1FC6C(void *p);
f32 fn_1_1FD1C(void *p);
f32 fn_1_1FDE4(void *p);
f32 fn_1_1FEAC(void *p);
f32 fn_1_1FF74(void *p);
f32 fn_1_2003C(void *p);
f32 fn_1_20104(void *p);
s32 fn_1_201CC(void *p);
s32 fn_1_20278(void *p);
s32 fn_1_20324(void *p);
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
} M702CHR;

s32 fn_1_203D0(M702CHR *p);
s32 fn_1_2047C(M702CHR *p);
f32 fn_1_20528(M702CHROBJ *o);
void fn_1_20578(u8 v);
M702INTVEC *fn_1_20588(M702INTVEC *thisP, s16 del);
void fn_1_2060C(M702S16VEC *v, u32 n, u16 *valp);
void fn_1_20708(M702S16VEC *v, u16 *pos, u32 n, u16 *val);
void RandSeed(u32 seed);
s32 fn_1_20AE8(void);
s32 RandMod(s32 n);
f32 fn_1_20B6C(void);
f32 fn_1_20B94(f32 scale);
f32 fn_1_20BCC(f32 a, f32 b);
void fn_1_20C1C(void);
s32 fn_1_2168C(Vec *a, Vec *b);
s32 fn_1_21734(Vec *a, Vec *b, f32 bias, f32 k);
s32 fn_1_21904(f32 *out, Vec *p0, Vec *p1, Vec *q0, Vec *q1);
typedef void (*VoidFunc)(void);
void fn_1_21C08(const VoidFunc *list);
void fn_1_21C58(void);
OSPriority ThreadCurrentPriority(void);
THREADOBJ *fn_1_21C80(THREADOBJ *obj, s32 stackSize);
THREADOBJ *fn_1_21CFC(); /* s32 a0, s32 a1 */
u8 ThreadIsTerminated(THREADOBJ *obj);
s32 ThreadResume(THREADOBJ *obj, s32 arg);
s32 ThreadYield(THREADOBJ *obj, s32 arg);
void *ThreadEntry(void *arg);
void *fn_1_21EE8(void *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
void *fn_1_21F70(void *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr);
void fn_1_21FEC(void *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
s32 fn_1_220B0(); /* void *a0, s32 a1 */
s32 fn_1_221C8(); /* s32 a0 */
s32 fn_1_22268(); /* void *a0, s32 a1 */
void fn_1_222DC(u32 *stack, s32 words);
MGTIMER **fn_1_22328(MGTIMER **t, s32 kind);
MGTIMER **fn_1_223C0(); /* s32 a0, s32 a1 */
void fn_1_22414(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime);
s32 fn_1_2245C(MGTIMER **t);
void fn_1_2248C(MGTIMER **t, f32 x, f32 y);
void fn_1_224CC(MGTIMER **t, s32 xIdx, s32 yIdx);
void fn_1_2257C(MGTIMER **t, f32 *x, f32 *y);
void fn_1_225BC(MGTIMER **t, s32 onType);
void fn_1_22640(MGTIMER **t);
void fn_1_22670(MGTIMER **t);
void fn_1_2269C(MGTIMER **t);
void fn_1_226CC(MGTIMER **t);
u8 fn_1_22708(MGTIMER **t);
void fn_1_22748(MGTIMER **t, s32 recordTime);
void fn_1_22794(MGTIMER **t, u8 r, u8 g, u8 b);

extern M702POSE lbl_1_rodata_10[2]; /* camera poses: start, end */

/* Camera blend constructor: registers itself in bss_10, loads the two poses, creates Hu3D camera 3 and sets the viewport. */
M702BLEND *fn_1_0(M702BLEND *thisP)
{
    lbl_1_bss_10 = thisP;
    fn_1_18D44((M702OBJ *)thisP, 1);
    thisP->vtbl = lbl_1_data_0;
    fn_1_658(&thisP->ramp, 0.0f, 0);
    thisP->from = lbl_1_rodata_10[0];
    thisP->to = lbl_1_rodata_10[1];
    fn_1_13608(&thisP->cam);
    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 45.0f, 0.1f, 32768.0f, 1.2f);
    Hu3DBGColorSet(0x80, 0x80, 0);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 320.0f, 240.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 320, 240);
    fn_1_11C8C(&thisP->look, &thisP->from);
    fn_1_11C8C(&thisP->cam.look, &lbl_1_rodata_10[1]);
    return thisP;
}

/* Destructor of the object in lbl_1_bss_10's list (vtbl at +8, clears the singleton). */
M702VTBLOBJ8 *fn_1_1C8(M702VTBLOBJ8 *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_0;
        fn_1_18E20(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_10 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Finish effect: when one character is left, re-aim the camera at it (solver on a 400 radius sphere) and ramp to the new look. */
#pragma dont_inline off
static f32 M702_MaxF(f32 a, f32 b)
{
    return a > b ? a : b;
}

#pragma auto_inline off
void fn_1_2A0(M702BLEND *thisP, f32 sec)
{
    M702SPHERE sph;
    M702VPORT vp;
    f32 lift;
    f32 radius;

    if ((u8)fn_1_3C00(&sph.pos)) {
        fn_1_11D2C(&thisP->look, &thisP->from);
        sph.pos.y = sph.pos.y - 100.0f;
        radius = 400.0f;
        sph.radius = radius;
        fn_1_11158(&vp);
        fn_1_11264(&vp, 2);
        fn_1_10380(&thisP->look, &vp, &sph);
        lift = M702_MaxF(0.0f, 200.0f - thisP->look.pos.y);
        thisP->look.pos.y = thisP->look.pos.y + lift;
        thisP->look.target.y = thisP->look.target.y + lift;
        fn_1_11D2C(&thisP->look, &thisP->to);
        fn_1_11C8C(&thisP->look, &thisP->from);
        fn_1_69C(&thisP->ramp, 0.0f, 1.0f, (s32)SecToFramesF32(sec));
    }
}
#pragma auto_inline reset
#pragma dont_inline on

/* Starts the intro ramp (0 to 1 over `sec` seconds). */
void fn_1_244(M702BLEND *thisP, f32 sec)
{
    fn_1_69C(&thisP->ramp, 0.0f, 1.0f, (s32)SecToFramesF32(sec));
}

/* True once the intro ramp has run out. */
s32 fn_1_444(M702BLEND *thisP)
{
    return thisP->ramp.cur > thisP->ramp.total;
}

/* Camera blend: eases between two poses (1 - cos) / 2 and pushes the result to Hu3D camera 3. */
void fn_1_464(M702BLEND *thisP, f32 f1)
{
    if (thisP->ramp.cur <= thisP->ramp.total) {
        f32 t = (1.0 - cos(3.141592653589793 * fn_1_578(&thisP->ramp))) / 2.0;

        fn_1_11D90(&thisP->look, &thisP->from, &thisP->to, t);
    }
    fn_1_10010((M702CAMENT *)&thisP->look, 3);
    fn_1_1366C(&thisP->cam, 0, 3);
}

GAMESHELL *fn_1_51C(GAMESHELL *thisP, s16 del)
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
/* Linear ramp stepper: advances one frame and returns the current value. */
f32 fn_1_578(M702RAMP *r)
{
    f32 v = r->value;

    if (r->cur <= r->total) {
        f64 num;
        f64 t;

        num = (f64)(r->cur = r->cur + 1);
        t = num / (f64)(r->total + 1);
        v = r->from * (1.0 - t) + r->to * t;
        r->value = v;
    }
    return v;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Restarts the ramp: `total` frames from the current value to `to`. */
void fn_1_658(M702RAMP *r, f32 to, s32 total)
{
    fn_1_69C(r, r->value, to, total);
}

/* Ramp init: `total` steps from a to b (total 0 means b right away). */
void fn_1_69C(M702RAMP *r, f32 a, f32 b, s32 total)
{
    r->total = total;
    r->cur = 0;
    if (total == 0) {
        r->value = b;
        r->from = b;
        r->to = b;
    } else {
        r->value = a;
        r->from = a;
        r->to = b;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
f32 SecToFramesF32(f32 sec)
{
    return 60.0f * sec;
}
#pragma dont_inline reset

void fn_1_6E4(void)
{
    lbl_1_bss_0 = SecToFrames(60);
    lbl_1_bss_4 = 0.27240694f;
    lbl_1_bss_8 = 500.0f;
    lbl_1_bss_C = 180.0f;
}

#pragma dont_inline on
s32 SecToFrames(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset

M702VTBLOBJ *fn_1_764(M702VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_64;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_50;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Player controller update (vtbl slot 4): the stick drives the character, the A-type button hits. */
s32 fn_1_7D0(M702INPUT *thisP, f32 f1)
{
    Vec stick;

    stick.x = fn_1_1FD1C(thisP->chr);
    stick.y = fn_1_1FDE4(thisP->chr);
    stick.z = 0.0f;
    fn_1_51D4(thisP->chr, stick.x, stick.y);
    if (fn_1_1FBBC(thisP->chr) & 0x200) {
        fn_1_4D40(thisP->chr);
    }
}

#pragma dont_inline on
M702TMR *fn_1_84C(M702TMR *thisP, void *chr)
{
    thisP->vtbl = &lbl_1_data_50;
    thisP->chr = chr;
    thisP->vtbl = lbl_1_data_3C;
    thisP->idx = fn_1_1F748(chr);
    thisP->cb = lbl_1_rodata_8D8;
    thisP->src = -1;
    thisP->timer = 0;
    return thisP;
}
#pragma dont_inline reset

M702VTBLOBJ *fn_1_8DC(M702VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_3C;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_50;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_948(M702TMR *thisP)
{
    f32 f;
    s32 t;
    M702DELEGATE tmp;

    if (thisP->src < 0) {
        f = 0.0f;
    } else {
        f = SecToFramesF32(fn_1_20B94(lbl_1_rodata_AC[thisP->idx]));
    }
    t = (s32)(1.0f + f);
    thisP->timer = t;
    tmp = *(M702DELEGATE *)lbl_1_data_20;
    thisP->cb = tmp;
}

void fn_1_A20(register M702CBOBJ *thisP)
{
    if (fn_1_F268(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0xC
            bl __ptmf_scall
            nop
        }
    }
}

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
void fn_1_A68(M702AI *thisP)
{
    M702INTVEC cand;
    Vec d;
    M702INTVEC *c1;
    s32 i;
    s32 j;
    M702PCHR *c;
    M702PCHR *chr;
    M702PCHR **it;
    s32 n;
    Vec *me;
    Vec *cp;
    M702INTVEC *c0;
    s32 *buf;
    s32 slot0;
    s32 slot;
    s32 *at;
    M702PCHR *row;
    s32 n0;
    M702PCHR **it0;
    s32 tgt;
    f32 best;
    f32 dist;
    f32 dist0;

    c0 = &cand;
    c1 = c0;
    c1->unk0 = 0;
    c1->count = 0;
    c1->data = 0;
    fn_1_1270((M702VEC *)c1, 3, (s32 *)lbl_1_data_2C);
    cand.count = 0;
    for (i = 0; i < 4; i++) {
        chr = thisP->chr;
        slot0 = chr->slot;
        slot = slot0;

        if (i == slot) {
            continue;
        }
        row = fn_1_3BC8(i);
        if (row->flag48) {
            continue;
        }
        at = cand.data + cand.count;
        VecInsert(&cand, at, 1, (s32 *)&row);
    }
    n0 = cand.count;
    n = n0;
    best = 2.0f * lbl_1_bss_20;
    me = &thisP->chr->pos;
    thisP->target = -1;
    for (j = 0; j < n; j++) {
        it0 = (M702PCHR **)(cand.data + j);
        it = it0;
        c = *it;
        cp = &c->pos;
        PSVECSubtract(cp, me, &d);
        dist0 = PSVECMag(&d);
        dist = dist0;
        if (dist < best) {
            best = dist;
            tgt = c->slot;
            thisP->target = tgt;
        }
    }
    if (cand.data != 0) {
        buf = cand.data;
        OpDelete(buf);
    }
}

M702INTVEC *fn_1_C30(M702INTVEC *thisP, s16 del)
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

M702INTVEC *fn_1_CC4(M702INTVEC *thisP, s16 del)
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

/* AI retarget timer: when it runs out, pick the nearest unfinished row and go back to the walk state. */
void fn_1_D50(M702AI *thisP, f32 f1)
{
    M702DELEGATE tmp;
    Vec d;
    M702INTVEC cand;
    M702INTVEC *c1;
    s32 i;
    s32 j;
    M702PCHR *c;
    M702PCHR *chr;
    M702PCHR *c2;
    u8 fire;
    M702PCHR **it;
    Vec *cp;
    Vec *me;
    s32 n;
    M702INTVEC *c0;
    s32 jj;
    Vec *cpa;
    M702PCHR *row;
    Vec *me2;
    s32 *buf;
    s32 slot0;
    s32 slot;
    s32 *at;
    s32 n0;
    M702PCHR **it0;
    M702PCHR **it1;
    s32 tgt0;
    s32 tgt;
    f32 dist;
    f32 best;
    f32 dist0;

    fire = 0;
    if (thisP->timer > 0) {
        if (--thisP->timer == 0) {
            fire = 1;
        }
    }
    if (fire) {
        c0 = &cand;
        c1 = c0;
        c1->unk0 = 0;
        c1->count = 0;
        c1->data = 0;
        fn_1_1270((M702VEC *)c1, 3, (s32 *)lbl_1_data_2C);
        cand.count = 0;
        for (i = 0; i < 4; i++) {
            chr = thisP->chr;
            slot0 = chr->slot;
            slot = slot0;
            if (i == slot) {
                continue;
            }
            row = fn_1_3BC8(i);
            if (row->flag48) {
                continue;
            }
            at = cand.data + cand.count;
            VecInsert(&cand, at, 1, (s32 *)&row);
        }
        n0 = cand.count;
        n = n0;
        best = 2.0f * lbl_1_bss_20;
        me = &thisP->chr->pos;
        thisP->target = -1;
        for (j = 0; j < n; j++) {
            jj = j;
            it0 = (M702PCHR **)(cand.data + jj);
            it1 = it0;
            it = it1;
            c = *it;
            cp = &c->pos;
            me2 = me;
            cpa = cp;
            PSVECSubtract(cpa, me2, &d);
            dist0 = PSVECMag(&d);
            dist = dist0;
            if (dist < best) {
                best = dist;
                c2 = c;
                tgt0 = c2->slot;
                tgt = tgt0;
                thisP->target = tgt;
            }
        }
        if (cand.data != 0) {
            buf = cand.data;
            OpDelete(buf);
        }
        tmp = *(M702DELEGATE *)lbl_1_data_30;
        thisP->cb = tmp;
    }
}

/* AI retarget timer: when it runs out, pick the nearest unfinished row and go back to the walk state. */
/* AI update: walks the character toward its target row and hits when close enough. */
#pragma cplusplus on
extern "C" void fn_1_FB8(M702AI *self, f32 f1)
{
    Vec d;
    M702DELEGATE tmp;
    M702DELEGATE tmp2;
    Vec *tp;
    Vec *pp;
    M702PCHR *row;
    f32 reach;
    f32 dist;
    f32 pr;
    f32 tr;
    f32 d0;

    if (self->target < 0) {
        tmp = lbl_1_rodata_8D8;
        self->cb = tmp;
        return;
    }
    row = fn_1_3BC8(self->target);
    if (row->flag48) {
        ((M702AiV *)self)->done();
        return;
    }
    tp = &row->pos;
    pp = &self->chr->pos;
    pr = *(f32 *)((u8 *)pp + 0xC);
    tr = *(f32 *)((u8 *)tp + 0xC);
    reach = tr + pr;
    PSVECSubtract(tp, pp, &d);
    d0 = PSVECMag(&d);
    dist = d0;
    d.z = 0.0f;
    PSVECNormalize(&d, &d);
    fn_1_51D4(self->chr, d.x, d.y);
    if (dist < reach + lbl_1_data_10[self->level]) {
        fn_1_4D40(self->chr);
        tmp2 = lbl_1_rodata_8D8;
        self->cb = tmp2;
    }
}
#pragma cplusplus reset

void *fn_1_1190(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_50;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_11E8(void)
{
}

M702INTVEC *fn_1_11EC(M702INTVEC *thisP, s16 del)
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

#pragma dont_inline off
static u32 VecAllocMax(M702INTVEC *vec)
{
    return 0x3FFFFFFF;
}

static u32 VecMaxSize2(M702INTVEC *vec)
{
    u32 r = VecAllocMax(vec);

    return r;
}

static u32 VecMaxSize(M702INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M702INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M702INTVEC *vec)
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

static u32 VecMaxSize2A(M702VEC *vec)
{
    return VecAllocMaxA();
}

static u32 VecMaxSizeA(M702VEC *vec)
{
    u32 r = VecMaxSize2A(vec);

    return r;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_1270 {
extern "C" char lbl_1_data_8D[];
extern "C" char lbl_1_data_78[];
extern "C" void fn_1_1270(__vector<u32, lbl_1_data_8D> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_78);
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

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void VecInsert(M702INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M702INTVEC *volatile av;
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
        M702INTVEC *volatile vt = vec;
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
        M702INTVEC *volatile cv = vec;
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
        M702INTVEC *volatile ca = vec;
        M702INTVEC *volatile cb;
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
        M702INTVEC *volatile av0 = vec;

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
        M702INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

void fn_1_1720(void)
{
    lbl_1_bss_18 = SecToFrames(60);
    lbl_1_bss_1C = 0.27240694f;
    lbl_1_bss_20 = 500.0f;
    lbl_1_bss_24 = 180.0f;
    lbl_1_data_10[0] = 20.0f;
    lbl_1_data_10[1] = 40.0f;
    lbl_1_data_10[2] = 60.0f;
    lbl_1_data_10[3] = 80.0f;
}

/* Particle: position at +0, velocity at +0xC. Steps one frame with a random velocity jitter, returns 1 once it is
   farther than bss_30 from (0, bss_30 + bss_34, 0). */
typedef struct M702Part_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ f32 scale;
} M702PART;
s32 fn_1_17F8(M702PART *p)
{
    Vec target;
    Vec diff;
    f32 dist;

    p->vel.y = p->vel.y + 0.5 * lbl_1_bss_2C;
    p->vel.x = p->vel.x * fn_1_20BCC(0.8f, 1.2f);
    p->vel.y = p->vel.y * fn_1_20BCC(0.8f, 1.2f);
    p->vel.z = p->vel.z * fn_1_20BCC(0.8f, 1.2f);
    PSVECAdd(&p->vel, &p->pos, &p->pos);
    target = lbl_1_rodata_E0;
    target.y = lbl_1_bss_30 + lbl_1_bss_34;
    PSVECSubtract(&p->pos, &target, &diff);
    dist = PSVECMag(&diff);
    return dist > lbl_1_bss_30;
}

/* Loads the model matrix (translate by obj pos, uniform scale at +0x18, concat with the camera matrix). */
void fn_1_1958(M702PART *obj, Mtx cam, Mtx base)
{
    Mtx m;
    Mtx s;
    f32 scale = ((f32 *)obj)[6];

    PSMTXTransApply(base, m, obj->pos.x, obj->pos.y, obj->pos.z);
    PSMTXScale(s, scale, scale, scale);
    PSMTXConcat(m, s, m);
    PSMTXConcat(cam, m, m);
    GXLoadPosMtxImm(m, 0);
}

/* Scalar deleting destructors of an owner whose list sits at +0 (clears the list, optionally frees). */
void * fn_1_1AE0(M753LIST *thisP, s16 del)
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

                fn_1_2498((M702LISTNODE * *)(&out), (M702LIST *)thisP, (M702LISTNODE * *)pb, (M702LISTNODE * *)pe);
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
namespace __fn_1_1B78 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_2498(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    __link *begin() { return tail().next; }
    __link *end() { return &tail(); }
    void clear() { fn_1_2498(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_2498(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_1B78(__pointer_list *self, s16 mode)
{
    if (self) {
        if (self) {
            self->clear();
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

/* Marker owner: base object at +0 (vtbl +8, second vtbl +0x14), hook at +0x10, list at +0x18. */
typedef struct M702ListOwner_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ M702LIST list;
} M702LISTOWNER;
/* Particle manager constructor (singleton bss_3C): base object, hook, list, then erases the (empty) list. */
void *fn_1_19F4(M702LISTOWNER *thisP)
{
    M702LISTOWNER *b;
    M702LIST *l1;
    M702LIST *l2;

    lbl_1_bss_3C = thisP;
    b = thisP;
    fn_1_18D44((M702OBJ *)b, 5);
    fn_1_1B2D8((M702HOOK *)b->hook);
    b->vtbl = lbl_1_data_EC;
    b->vtbl14 = lbl_1_data_EC + 0x10;
    thisP->vtbl = lbl_1_data_C8;
    thisP->vtbl14 = lbl_1_data_C8 + 0x10;
    l1 = &thisP->list;
    l2 = l1;
    fn_1_27B8(l2);
    fn_1_1D28C((M702MODELREC *)thisP->hook, 2);
    fn_1_1D254((M702MODELREC *)thisP->hook, 3);
    {
        M702LISTNODE *h;
        M702LISTNODE *bb;
        M702LISTNODE *n1;
        M702LISTNODE *n0;
        M702LISTNODE **pe;
        M702LISTNODE **pb;
        M702LISTNODE *end;
        M702LISTNODE *begin;
        M702LISTNODE *out;

        n0 = &thisP->list.head;
        n1 = n0;
        end = n1;
        pe = &end;
        h = &thisP->list.head;
        bb = h->next;
        begin = bb;
        pb = &begin;
        fn_1_2498(&out, &thisP->list, pb, pe);
    }
    return thisP;
}

/* Screen-capture effect (0x4C bytes): list-owner base, 640x480 texture buffer + GX texture object, a sprite, and the
   overlay object built by fn_1_79E8. */
typedef struct M702Capture_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ M702VEC buf; /* texture buffer */
    /* 0x24 */ GXTexObj tex;
    /* 0x44 */ ANIMDATA *anim;
    /* 0x48 */ f32 f48;
} M702CAPTURE;

/* Static initializer: 2 s and 60 s frame counts, two 3.5 s waits and the particle constants. */
void fn_1_3180(void)
{
    lbl_1_bss_48 = 120;
    lbl_1_bss_4C = (s32)fn_1_3254(3.5);
    lbl_1_bss_50 = (s32)fn_1_3254(3.5);
    lbl_1_bss_54 = 3600;
    lbl_1_bss_58 = 0.27240694f;
    lbl_1_bss_5C = 500.0f;
    lbl_1_bss_60 = 180.0f;
}

#pragma dont_inline on
/* Static initializer: result message timings. */
void fn_1_32D8(void)
{
    lbl_1_bss_70 = SecToFrames(2);
    lbl_1_bss_74 = (s32)fn_1_3254(3.5);
    lbl_1_bss_78[0] = (s32)fn_1_3254(3.5);
}
#pragma dont_inline reset

/* Static initializer: 60 s frame count and the backdrop constants. */
void fn_1_3790(void)
{
    lbl_1_bss_80 = 3600;
    lbl_1_bss_84 = 0.27240694f;
    lbl_1_bss_88 = 500.0f;
    lbl_1_bss_8C = 180.0f;
}

void *fn_1_96F8(M702CAPTURE *thisP)
{
    M702CAPTURE *b;
    M702VEC *va;
    M702VEC *vb;
    u32 size;
    void *obj;
    void ***pd;
    void **buf;
    void **buf2;

    b = thisP;
    fn_1_18D44((M702OBJ *)b, 4);
    fn_1_1B2D8((M702HOOK *)b->hook);
    b->vtbl = lbl_1_data_EC;
    b->vtbl14 = lbl_1_data_EC + 0x10;
    thisP->vtbl = lbl_1_data_354;
    thisP->vtbl14 = lbl_1_data_354 + 0x10;
    size = GXGetTexBufferSize(0x280, 0x1E0, 4, 0, 0);
    va = &thisP->buf;
    vb = va;
    vb->unk0 = 0;
    vb->count = 0;
    vb->data = 0;
    fn_1_A474(vb, size, &lbl_1_data_338);
    thisP->anim = HuSprAnimRead(HuDataSelHeapReadNum(0x510003, 0x10000000, 2));
    thisP->f48 = 0.0f;
    obj = OpNew(0xAC);
    if (obj != 0) {
        obj = fn_1_79E8(obj);
    }
    fn_1_1D28C((M702MODELREC *)thisP->hook, 2);
    fn_1_1D254((M702MODELREC *)thisP->hook, 4);
    pd = (void ***)&thisP->buf.data;
    buf = (void **)*pd;
    buf2 = buf;
    GXInitTexObj(&thisP->tex, buf2, 0x280, 0x1E0, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&thisP->tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return thisP;
}

/* Screen-capture buffer: a byte vector plus the GX texture object that points at it. */
typedef struct M702CapBuf_s {
    /* 0x00 */ M702VEC buf;
    /* 0x0C */ GXTexObj tex;
} M702CAPBUF; /* size 0x2C */

/* Falling particle (0x2C bytes). */
typedef struct M702Flake_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 f0C;
    /* 0x10 */ Vec pos2;
    /* 0x1C */ Vec d;
    /* 0x28 */ f32 phase;
} M702FLAKE;

/* Particle effect (0xAC bytes): 720 flakes plus two low-resolution capture textures. */
typedef struct M702Flakes_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ s32 s18;
    /* 0x1C */ M702RAMP ramp;
    /* 0x30 */ s32 frames;
    /* 0x34 */ s32 s34;
    /* 0x38 */ f32 f38;
    /* 0x3C */ f32 f3C;
    /* 0x40 */ f32 f40;
    /* 0x44 */ f32 f44;
    /* 0x48 */ M702VEC flakes; /* vector of M702FLAKE * */
    /* 0x54 */ M702CAPBUF capA;
    /* 0x80 */ M702CAPBUF capB;
} M702FLAKES; /* size 0xAC */

void *fn_1_79E8(M702FLAKES *thisP)
{
    Vec v;
    M702FLAKE *volatile elem;
    s32 volatile frames;
    M702VEC *volatile pa1;
    M702VEC *volatile pa2;
    M702VEC *volatile va1;
    u32 volatile sizeA;
    M702VEC *volatile va2;
    u32 volatile sizeB;
    void *volatile da1;
    void *volatile da2;
    void *volatile db1;
    void *volatile db2;
    M702FLAKE *volatile sf1;
    M702FLAKE *volatile sf2;
    Vec *volatile d1;
    Vec *volatile d2;
    M702FLAKE *volatile n1;
    M702FLAKE *volatile n2;
    s32 *volatile pos;
    M702VEC *vA;
    M702VEC *vB;
    M702FLAKES *b;
    M702VEC *pv;
    s32 i;
    M702CAPBUF *ca;
    M702CAPBUF *cb;
    M702FLAKE *n;
    void **pdA;
    void **pdB;
    M702FLAKE *s3;
    Vec *d3;
    s32 **pdata;

    b = thisP;
    fn_1_18D44((M702OBJ *)b, 3);
    fn_1_1B2D8((M702HOOK *)b->hook);
    b->vtbl = lbl_1_data_EC;
    b->vtbl14 = lbl_1_data_EC + 0x10;
    thisP->vtbl = lbl_1_data_378;
    thisP->vtbl14 = lbl_1_data_378 + 0x10;
    thisP->s18 = 0;
    fn_1_658(&thisP->ramp, 0.0f, 0);
    frames = SecToFrames(3);
    thisP->frames = frames;
    thisP->s34 = -1;
    pa1 = &thisP->flakes;
    pa2 = pa1;
    pv = pa2;
    pv->unk0 = 0;
    pv->count = 0;
    pv->data = 0;
    ca = &thisP->capA;
    sizeA = GXGetTexBufferSize(0x140, 0xF0, 3, 0, 0);
    va1 = &ca->buf;
    vA = va1;
    vA->unk0 = 0;
    vA->count = 0;
    vA->data = 0;
    fn_1_A474(vA, sizeA, &lbl_1_data_338);
    pdA = &ca->buf.data;
    da1 = *pdA;
    da2 = da1;
    GXInitTexObj(&ca->tex, da2, 0x140, 0xF0, 3, 0, 0, 0);
    GXInitTexObjLOD(&ca->tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    cb = &thisP->capB;
    sizeB = GXGetTexBufferSize(0x140, 0xF0, 1, 0, 0);
    va2 = &cb->buf;
    vB = va2;
    vB->unk0 = 0;
    vB->count = 0;
    vB->data = 0;
    fn_1_A474(vB, sizeB, &lbl_1_data_338);
    pdB = &cb->buf.data;
    db1 = *pdB;
    db2 = db1;
    GXInitTexObj(&cb->tex, db2, 0x140, 0xF0, 1, 0, 0, 0);
    GXInitTexObjLOD(&cb->tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    fn_1_1D28C((M702MODELREC *)thisP->hook, 1);
    fn_1_1D254((M702MODELREC *)thisP->hook, 0);
    thisP->f38 = 0.0f;
    thisP->f3C = -(f64)lbl_1_bss_E0;
    thisP->f40 = 0.0f;
    thisP->f44 = 0.0f;
    lbl_1_bss_F0 = 2.0f;
    lbl_1_bss_F4 = lbl_1_bss_E0;
    fn_1_A56C(&thisP->flakes, 0x2D0);
    for (i = 0; i < 0x2D0; i++) {
        f64 x, y1, z;
        f32 r0, r1, a, a1;
        f64 y;
        f32 xx, x1;

        r0 = fn_1_20BCC(-1.0f, 1.0f);
        a = 100.0f * r0;
        a1 = a;
        z = a1;
        y = 100.0 * (10.0 + (20.0 * (f64)i) / 720.0);
        y1 = y;
        r1 = fn_1_20BCC(-8.0f, 8.0f);
        xx = 100.0f * r1;
        x1 = xx;
        x = x1;
        v.x = x;
        v.y = y1;
        v.z = z;
        n = OpNew(sizeof(M702FLAKE));
        if (n != 0) {
            M702FLAKE *nn = n;

            nn->pos = v;
            nn->f0C = lbl_1_bss_E8;
            sf1 = nn;
            sf2 = sf1;
            s3 = sf2;
            (void)s3; (void)s3; // MATCH HACK
            nn->pos2 = nn->pos;
            nn->phase = fn_1_20B94(6.2831855f);
            nn->d.x = 0.0f;
            nn->d.y = 0.0f;
            nn->d.z = 0.0f;
            d1 = &nn->d;
            d2 = d1;
            d3 = d2;
            (void)d3; (void)d3; // MATCH HACK
            n1 = nn;
            n2 = n1;
            n = n2;
        }
        elem = n;
        pdata = (s32 **)&thisP->flakes.data;
        pos = *pdata + thisP->flakes.count;
        VecInsert((M702INTVEC *)&thisP->flakes, pos, 1, (s32 *)&elem);
    }
    return thisP;
}

M702LISTOWNER *fn_1_1C08(M702LISTOWNER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_C8;
        thisP->vtbl14 = lbl_1_data_C8 + 0x10;
        if (&thisP->list != 0) {
            if (&thisP->list != 0) {
                if (&thisP->list != 0) {
                    M702LISTNODE *h;
                    M702LISTNODE *b;
                    M702LISTNODE *n1;
                    M702LISTNODE *n0;
                    M702LISTNODE **pe;
                    M702LISTNODE **pb;
                    M702LISTNODE *end;
                    M702LISTNODE *begin;
                    M702LISTNODE *out;

                    n0 = &thisP->list.head;
                    n1 = n0;
                    end = n1;
                    pe = &end;
                    h = &thisP->list.head;
                    b = h->next;
                    begin = b;
                    pb = &begin;
                    fn_1_2498(&out, &thisP->list, pb, pe);
                }
            }
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_EC;
            thisP->vtbl14 = lbl_1_data_EC + 0x10;
            fn_1_1B32C((M702HOOK *)thisP->hook, 0);
            fn_1_18E20(thisP, 0);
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

/* Particle node: intrusive list links, then the particle. */
typedef struct M702PartNode_s {
    /* 0x00 */ struct M702PartNode_s *prev;
    /* 0x04 */ struct M702PartNode_s *next;
    /* 0x08 */ M702PART part;
} M702PARTNODE;
typedef M702LIST M702PARTLIST;

/* Particle manager update: steps every particle, erasing the ones that reached the limit. */
void fn_1_1F68(M702LISTOWNER *thisP)
{
    u32 *n = (u32 *)&thisP->list.count;
    M702PARTNODE *volatile it;
    M702LISTNODE *volatile t0;
    M702PARTNODE *volatile res;
    M702PARTNODE *volatile tmp;
    M702LISTNODE *volatile t1;
    M702LISTNODE *h0;
    M702LISTNODE *b0;
    M702LISTNODE *e1;
    M702PART *p0;
    M702PARTNODE *volatile *pt;
    M702LISTNODE *h1;
    M702PART *p1;

    if (*n != 0) {
        h0 = &thisP->list.head;
        b0 = h0->next;
        t0 = b0;
        it = (M702PARTNODE *)t0;
        while (h1 = &thisP->list.head, e1 = h1, t1 = e1, it != (M702PARTNODE *)t1) {
            p0 = &it->part;
            p1 = p0;
            if (fn_1_17F8(p1)) {
                tmp = it;
                pt = &tmp;
                fn_1_2574((M702PARTNODE **)&res, (M702LIST *)&thisP->list, (M702PARTNODE **)pt);
                it = res;
            } else {
                it = it->next;
            }
        }
    }
}

/* Particle manager draw: sets up the flat-colour TEV, then draws each particle through a display list. */
void fn_1_2150(M702LISTOWNER *thisP, Mtx cam)
{
    u32 *n = (u32 *)&thisP->list.count;

    if (*n != 0) {
        Mtx base;
        M702PARTNODE *volatile it;
        M702PARTNODE *volatile end;
        M702LISTNODE *h0;
        M702LISTNODE *b0;
        M702LISTNODE *volatile t0;
        M702LISTNODE *e1;
        M702LISTNODE *h1;
        M702LISTNODE *volatile t1;

        fn_1_2270(thisP);
        PSMTXTranspose(cam, base);
        h0 = &thisP->list.head;
        b0 = h0->next;
        t0 = b0;
        it = (M702PARTNODE *)t0;
        h1 = &thisP->list.head;
        e1 = h1;
        t1 = e1;
        end = (M702PARTNODE *)t1;
        while (it != end) {
            M702PART *p0 = &it->part;
            M702PART *p1 = p0;

            fn_1_1958(p1, cam, base);
            fn_1_23E4(thisP);
            it = it->next;
        }
    }
}

/* GX state for the particles: untextured vertex colour, alpha blend, positions and colours from rodata arrays. */
void fn_1_2270(void *thisP)
{
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ONE);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 255);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_128);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_140);
    GXSetArray(GX_VA_POS, lbl_1_rodata_180, 3);
    GXSetArray(GX_VA_CLR0, lbl_1_rodata_1C0, 2);
}

/* Draws one particle quad from the display list. */
void fn_1_23E4(void *thisP)
{
    GXCallDisplayList(lbl_1_rodata_1E0, 32);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_2410 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_2498(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    __link *begin() { return tail().next; }
    __link *end() { return &tail(); }
    void clear() { fn_1_2498(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_2498(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_2410(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_2498(self, self->tail().next, self->end());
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
/* list<T>::erase(first, last) on the intrusive list: unlinks the range, then frees each node and drops the count. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2498 {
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
extern "C" __list_iterator fn_1_2498(__pointer_list *self, __list_iterator first, __list_iterator last)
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
#pragma dont_inline reset

#pragma dont_inline reset


#pragma cplusplus on
namespace std {
namespace __fn_1_2574 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list {
    u32 count;
    __link anchor;
    u32 &sz() { return count; }
};
extern "C" __list_iterator fn_1_2574(__pointer_list *self, __list_iterator position)
{
    __link *old = position.position;
    position.position = position.position->next;
    old->prev->next = old->next;
    old->next->prev = old->prev;
    STD_DELETE(old);
    --self->sz();
    return position;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Static initializer: frame count and the particle constants (gravity, limit height, offset). */
void fn_1_27EC(void)
{
    lbl_1_bss_28 = SecToFrames(60);
    lbl_1_bss_2C = 0.27240694f;
    lbl_1_bss_30 = 500.0f;
    lbl_1_bss_34 = 180.0f;
}

M702LISTOWNER *fn_1_2864(M702LISTOWNER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_EC;
        thisP->vtbl14 = lbl_1_data_EC + 0x10;
        fn_1_1B32C((M702HOOK *)thisP->hook, 0);
        fn_1_18E20(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

GAMESHELL *fn_1_28E4(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_3C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

asm void fn_1_2980(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_2864
}

asm void fn_1_2988(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_2150
}

asm void fn_1_2990(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_1C08
}

/* Owner of a heap buffer at +4. */
typedef struct M702BufOwner_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ void *buf;
} M702BUFOWNER;
M702BUFOWNER *fn_1_2998(M702BUFOWNER *thisP, s16 del)
{
    void **a4;
    void **b4;
    void *v2;
    void **a2;
    void **b2;
    void **a1;
    void **a3;
    void *c;
    void **b00;
    void **b1;
    void **b3;
    void *v;

    if (thisP != 0) {
        a1 = &thisP->buf;
        a2 = a1;
        a3 = a2;
        a4 = a3;
        c = *a4;
        if (c != 0) {
            void **volatile b0;

            b00 = &thisP->buf;
            b0 = b00;
            b1 = &thisP->buf;
            b2 = b1;
            b3 = b2;
            b4 = b3;
            v = *b4;
            v2 = v;
            OpDelete(v2);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_2A30(s32 v)
{
    lbl_1_bss_44 = v;
}

#pragma dont_inline on
/* Releases the singleton held in bss_44. */
void *fn_1_2A40(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            lbl_1_bss_44 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset

/* Game_Setup helpers: allocate and construct the game objects (each registers itself in its singleton). */
#pragma dont_inline on
void fn_1_2AA4(void *data)
{
    void *obj = OpNew(0xA8);

    if (obj != 0) {
        obj = fn_1_0(obj);
    }
}

void fn_1_2AE8(void *data)
{
    void *obj = OpNew(0x28);

    if (obj != 0) {
        obj = fn_1_3358(obj);
    }
}

void fn_1_2B2C(void *data)
{
    fn_1_37EC();
}

void fn_1_2B4C(void *data)
{
    void *obj = OpNew(0x4C);

    if (obj != 0) {
        obj = fn_1_96F8(obj);
    }
}

void fn_1_2B90(void *data)
{
    void *obj = OpNew(0x24);

    if (obj != 0) {
        obj = fn_1_19F4(obj);
    }
}
#pragma dont_inline reset

void *fn_1_2BD4(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_44 = 0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Game destructor: frees the state holder (singleton, timer wrapper, registry), the thread object and the shell. */
M702GAMEOBJ *Game_dtor(M702GAMEOBJ *thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_128;
        *(void **)thisP->thread = lbl_1_data_128 + 0x18;
        if (&thisP->state != 0) {
            holder = thisP->state;
            if (holder != 0) {
                fn_1_2A40(holder + 0x34, -1);
                fn_1_223C0((MGTIMER **)(holder + 0x30), -1);
                fn_1_18F9C((M702REG *)holder, -1);
                OpDelete(holder);
            }
        }
        fn_1_21CFC(thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void Game_OnExit(void)
{
}

#pragma dont_inline on
f64 fn_1_3254(f64 sec)
{
    return 60.0 * sec;
}
#pragma dont_inline reset

asm void Game_RunThunk(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_Run
}

asm void Game_dtorThunk(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_dtor
}

/* Game vtable 0x0C: seed the random number generator, then build the camera, backdrop, effects and characters. */
void Game_Setup(M702GAMEOBJ *game)
{
    void *data;
    void *holder;

    RandSeed(OSGetTick());
    holder = game->state;
    data = (u8 *)holder + 0x34;
    fn_1_2AA4(data);
    fn_1_2AE8(data);
    fn_1_2B4C(data);
    fn_1_2B90(data);
    fn_1_2B2C(data);
    fn_1_B38C(2, 0x30, 0x50, 1.2f);
}

/* Game vtable 0x10: hand control to the game thread until it yields, then run the engine update. */
#pragma dont_inline off
/* The fade controller singleton (lbl_1_bss_10). */
static void *M702_FadeInstance(void)
{
    ((void)0); /* assert(instance != 0), compiled out */
    return lbl_1_bss_10;
}

static void *M702_GameState(M702GAMEOBJ *game)
{
    return game->state;
}

/* Game thread body (reached through Game_RunThunk): the whole round, then it parks forever. */
void Game_Run(M702GAMEOBJ *game)
{
    s32 i;
    MGTIMER **timer;
    s32 j;
    s32 k;
    s32 jingle;
    s32 bgm;

    WipeFadeIn();
    while ((u8)WipeStatGet()) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    for (i = 0; i < SecToFrames(3); i++) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    fn_1_38CC();
    fn_1_244(M702_FadeInstance(), 4.0f);
    while ((u8)fn_1_444(M702_FadeInstance()) == 0) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    bgm = HuAudBGMPlay(0x3C);
    GameShell_MesStart();
    while (!(u8)GameShell_MesDone()) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    timer = (MGTIMER **)((u8 *)M702_GameState(game) + 0x30);
    fn_1_391C();
    fn_1_22414(timer, lbl_1_bss_54, 0, 0);
    fn_1_225BC(timer, 1);
    while (!(u8)Game_EndCheck(game)) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    fn_1_22670(timer);
    fn_1_3A30();
    HuAudSStreamFadeOut(bgm, 1000);
    GameShell_MesFinish();
    while (!(u8)GameShell_MesDone()) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    fn_1_2A0(M702_FadeInstance(), 2.0f);
    for (j = 0; j < SecToFrames(2); j++) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    fn_1_3A80();
    GameShell_ShowResult();
    if (fn_1_3DD0() < 4) {
        jingle = 0x68;
    } else {
        jingle = 0x6A;
    }
    HuAudJinglePlay((s16)jingle);
    for (k = 0; k < lbl_1_bss_50; k++) {
        ThreadYield((THREADOBJ *)game->thread, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield((THREADOBJ *)game->thread, -1);
    }
}

#pragma dont_inline on
/* True when at most one character is left or the MgTimer has finished. */
u8 Game_EndCheck(M702GAMEOBJ *game)
{
    void *st;

    if (fn_1_3DD0() <= 1) {
        return 1;
    }
    st = game->state;
    return fn_1_22708((MGTIMER **)((u8 *)st + 0x30));
}
#pragma dont_inline reset

void Game_Update(M702GAMEOBJ *game)
{
    ThreadResume((THREADOBJ *)game->thread, 0);
    EngineUpdateB();
}

void ObjectSetup(void)
{
    M702GAMEOBJ *game = OpNew(sizeof(M702GAMEOBJ));
    GAMESHELL *shell;

    if (game != 0) {
        game = Game_ctor(game);
    }
    shell = &game->shell;
    GameShell_Start(shell, 1, 0x2000);
}

/* Holder pointer wrapper destructor: tears down the state holder it points to (singleton, timer wrapper, registry). */
u8 **fn_1_30F4(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_2A40(holder + 0x34, -1);
            fn_1_223C0((MGTIMER **)(holder + 0x30), -1);
            fn_1_18F9C((M702REG *)holder, -1);
            OpDelete(holder);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_3680(void)
{
}

/* Holder of a model record pointer: kills the model, then frees the record and optionally itself. */
typedef struct M702ModelHolder_s {
    M702MODELREC *mdl;
} M702MODELHOLDER;

/* Backdrop object (singleton bss_40): three models whose handles are held by smart-pointer-like holders. */
typedef struct M702Backdrop_s {
    /* 0x00 */ M702OBJ base;
    /* 0x10 */ M702MODELHOLDER mdl[3];
    /* 0x1C */ u8 pad1C[0xC];
} M702BACKDROP; /* size 0x28 */

#define BD_NEWMODEL(slot, num, p, nw, old)                        p = OpNew(2);                                                 if (p != 0) {                                                     p = fn_1_1CA14(p, num);                                   }                                                             nw = p;                                                       if (thisP->mdl[slot].mdl != nw) {                                  old = thisP->mdl[slot].mdl;                                    if (old != 0) {                                                   if (old != 0) {                                                   fn_1_1CE78(old, -1);                                      }                                                             OpDelete(old);                                            }                                                             thisP->mdl[slot].mdl = nw;                                 }

extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

/* Backdrop destructor (vtbl lbl_1_data_158): destroys the three model holders, clears the singleton. */
M702BACKDROP *fn_1_35EC(M702BACKDROP *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_158;
        __destroy_arr(thisP->mdl, fn_1_3684, 4, 3);
        fn_1_18E20(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_40 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_3358(M702BACKDROP *thisP)
{
    M702MODELREC *o0, *o1, *o2;
    M702MODELREC *p0, *p1, *p2;
    M702MODELREC *m;
    M702MODELREC *n0, *n1, *n2;
    M702MODELREC *a, *b, *c;
    s32 unused;
    M702MODELREC *volatile tmp;
    M702MODELREC *volatile tmp2;
    f32 speed;
    f32 frames;
    s32 i;

    lbl_1_bss_40 = thisP;
    fn_1_18D44(&thisP->base, 2);
    thisP->base.vtbl = (void **)lbl_1_data_158;
    __construct_array(thisP->mdl, fn_1_3700, fn_1_3684, 4, 3);
    BD_NEWMODEL(0, 0x510000, p0, n0, o0)
    BD_NEWMODEL(1, 0x510001, p1, n1, o1)
    BD_NEWMODEL(2, 0x510002, p2, n2, o2)
    for (i = 0; i < 3; i++) {
        a = thisP->mdl[i].mdl;
        fn_1_1D28C(a, 2);
        b = thisP->mdl[i].mdl;
        fn_1_1D254(b, 1);
    }
    c = thisP->mdl[1].mdl;
    fn_1_1CEC0(c, 0x40000001);
    tmp = thisP->mdl[0].mdl;
    m = tmp;
    frames = lbl_1_bss_80 + SecToFrames(20);
    speed = fn_1_1DF80(m) / frames;
    fn_1_1E01C(m, speed, 0);
    tmp2 = thisP->mdl[2].mdl;
    unused = fn_1_1D378(tmp2, 0);
    return thisP;
}

M702MODELHOLDER *fn_1_3684(M702MODELHOLDER *thisP, s16 del)
{
    if (thisP != 0) {
        M702MODELREC *m = thisP->mdl;

        if (m != 0) {
            if (m != 0) {
                fn_1_1CE78(m, -1);
            }
            OpDelete(m);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_3700(void *p)
{
    fn_1_372C(p, 0);
}

void fn_1_372C(M702CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

GAMESHELL *fn_1_3734(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_40 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern u32 lbl_1_rodata_278[8]; /* character motion keys */

/* Extra collision radius around a character's body. */
static f64 M702_RadiusMargin(void)
{
    return 10.0;
}

/* Character object constructor (0xA8 bytes): slot/motions, object registration, spawn position, ramp, and a
   controller (AI when the slot is a COM, else the human input). */
M702PCHR *fn_1_3DE0(M702PCHR *thisP, s32 idx, Vec *pos)
{
    f32 r;
    void *t;
    void *t2;

    fn_1_1F5B4(thisP, idx, 4);
    fn_1_18D44(&thisP->obj, 0);
    thisP->vtbl28 = lbl_1_data_2DC;
    thisP->obj.vtbl = (void **)(lbl_1_data_2DC + 8);
    thisP->cb2C = *(M702DELEGATE *)lbl_1_data_240;
    thisP->cb = lbl_1_rodata_8D8;
    thisP->hook = CharModelItemHookGet(fn_1_1F6E4(thisP), 0x10, 0);
    thisP->flag48 = 0;
    thisP->flag48b = 1;
    r = fn_1_20528((M702CHROBJ *)thisP) / 2.0f + M702_RadiusMargin();
    thisP->pos = *pos;
    thisP->radius = r;
    thisP->home = *pos;
    thisP->f80 = 0.0f;
    thisP->s84 = 0;
    fn_1_658(&thisP->ramp, 0.0f, 0);
    thisP->f9C = 60.0f;
    thisP->fA0 = 240.0f;
    if ((u8)fn_1_1F71C(thisP)) {
        void *c = OpNew(0x20);

        if (c != 0) {
            c = fn_1_84C(c, thisP);
        }
        t = c;
    } else {
        void *c = OpNew(8);

        if (c != 0) {
            M702INPUT *in = c;
            M702INPUT *in2;

            in->vtbl = &lbl_1_data_50;
            in->chr = thisP;
            in->vtbl = lbl_1_data_64;
            in2 = in;
            c = in2;
        }
        t = c;
    }
    t2 = t;
    thisP->ctrl = t2;
    fn_1_1D28C((M702MODELREC *)&thisP->ch, 2);
    fn_1_1D254((M702MODELREC *)&thisP->ch, 2);
    fn_1_127CC(&thisP->ch, lbl_1_rodata_278, 8);
    thisP->vel.x = 0.0f;
    thisP->vel.y = 0.0f;
    thisP->vel.z = 0.0f;
    thisP->tiltA = 0.0f;
    thisP->tiltB = 0.0f;
    thisP->f70 = 0.0f;
    fn_1_1CFE0((M702MODELREC *)&thisP->ch, &thisP->pos);
    fn_1_1D070((M702MODELREC *)&thisP->ch, (Vec *)&thisP->tiltA);
    fn_1_12884(&thisP->ch, 0xB00000, 0x40000001);
    return thisP;
}

/* Creates the four character objects at the spawn table (data_168) and records how many exist. */
void fn_1_37EC(void)
{
    s32 i;
    M702PCHR *obj;
    Vec *tbl;
    M702PCHR **at;
    s32 cnt;
    M702PCHR *volatile elem;

    tbl = (Vec *)lbl_1_data_168;
    lbl_1_bss_B8[1] = 0;
    for (i = 0; i < 4; i++) {
        obj = OpNew(sizeof(M702PCHR));
        if (obj != 0) {
            obj = fn_1_3DE0(obj, i, tbl++);
        }
        elem = obj;
        at = (M702PCHR **)lbl_1_bss_B8[2] + lbl_1_bss_B8[1];
        VecInsert((M702INTVEC *)lbl_1_bss_B8, (s32 *)at, 1, (s32 *)&elem);
    }
    CharEffectLayerSet(3);
    cnt = lbl_1_bss_B8[1];
    lbl_1_bss_C4 = cnt;
}

/* for_each over every character object: calls the member function pointer `f` on each. */
#pragma dont_inline off
#pragma cplusplus on
/* C++ view of the character for its state delegates (member-function pointers, called through __ptmf_scall). */
class M702PchrV {
public:
    void state();
};
typedef void (M702PchrV::*M702PCHRFN)();
extern "C" void fn_1_3CC0(M702PCHRFN f);

namespace std {
/* mem_fun for a member function without arguments (MSL <functional>). */
template <class Result, class T> class mem_fun_t {
public:
    Result (T::*call_target_)();
    explicit mem_fun_t(Result (T::*function)()) : call_target_(function) {}
    Result operator()(T *object) const { return (object->*call_target_)(); }
};
template <class Result, class T> inline mem_fun_t<Result, T> mem_fun(Result (T::*function)())
{
    return mem_fun_t<Result, T>(function);
}
/* The character vector (lbl_1_bss_B8): a pointer vector, stored as vector<void *>. */
struct __pchr_vector : __vector<void *> {
    M702PchrV **begin() { return (M702PchrV **)__vector<void *>::begin(); }
    M702PchrV **end() { return (M702PchrV **)__vector<void *>::end(); }
};
namespace __fn_1_3CC0 {
extern "C" void fn_1_3CC0(M702PCHRFN f)
{
    for_each(((__pchr_vector *)lbl_1_bss_B8)->begin(), ((__pchr_vector *)lbl_1_bss_B8)->end(),
        mem_fun(f));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Starts the intro on every character object (member function table lbl_1_data_204). */
#pragma cplusplus on
extern "C" void fn_1_38CC(void)
{
    fn_1_3CC0(*(M702PCHRFN *)lbl_1_data_204);
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Start gameplay: re-arm every character (clear the hit flag, start its controller, set the walk/idle states)
   and register fn_1_41CC as the registry pre-hook for type 0. */
#pragma cplusplus on
extern "C" void fn_1_391C(void)
{
    M702DELEGATE d1;
    M702DELEGATE d2;
    M702PCHR *c;
    s32 i;
    M702PCHR **pe2;
    s32 n2;
    s32 n;
    M702PCHR **pe;
    M702AI *ctrl;

    n = lbl_1_bss_B8[1];
    n2 = n;
    for (i = 0; i < n2; i++) {
        pe = (M702PCHR **)lbl_1_bss_B8[2] + i;
        pe2 = pe;
        c = *pe2;
        c->flag48b = 0;
        ctrl = (M702AI *)c->ctrl;
        ((M702AiV *)ctrl)->done();
        d1 = *(M702DELEGATE *)lbl_1_data_210;
        c->cb2C = d1;
        d2 = *(M702DELEGATE *)lbl_1_data_21C;
        c->cb = d2;
    }
    fn_1_19708(0, fn_1_41CC);
}
#pragma cplusplus reset

#pragma dont_inline on
/* Ends the run on every character object (member function table lbl_1_data_228). */
#pragma cplusplus on
extern "C" void fn_1_3A30(void)
{
    fn_1_3CC0(*(M702PCHRFN *)lbl_1_data_228);
}
#pragma cplusplus reset

/* Runs the result step on every character object (member function table lbl_1_data_234). */
#pragma cplusplus on
extern "C" void fn_1_3A80(void)
{
    fn_1_3CC0(*(M702PCHRFN *)lbl_1_data_234);
}
#pragma cplusplus reset
#pragma dont_inline reset

/* When exactly one character is left standing, copies its position to *out and returns 1. */
s32 fn_1_3C00(Vec *out)
{
    s32 i;
    M702PCHR *c;
    M702PCHR **pe2;
    s32 n2;
    s32 n;
    M702PCHR **pe;

    if (lbl_1_bss_C4 != 1) {
        return 0;
    }
    n = lbl_1_bss_B8[1];
    n2 = n;
    for (i = 0; i < n2; i++) {
        pe = (M702PCHR **)lbl_1_bss_B8[2] + i;
        pe2 = pe;
        c = *pe2;
        if (!c->flag48) {
            out->x = c->pos.x;
            out->y = c->pos.y;
            out->z = c->pos.z;
            return 1;
        }
    }
    return 0;
}

s32 fn_1_3DD0(void)
{
    return lbl_1_bss_C4;
}

/* Character body vs body push: when neither is finished, separate the two body spheres. */
void fn_1_43AC(M702OBJ *volatile a0, M702OBJ *volatile a1)
{
    M702PCHR *c0;
    M702PCHR *c1;
    M702PCHR *p0;
    M702PCHR *p1;

    c0 = (M702PCHR *)a0;
    if (c0) {
        c0 = (M702PCHR *)((u8 *)c0 - 0x18);
    }
    p0 = c0;
    c1 = (M702PCHR *)a1;
    if (c1) {
        c1 = (M702PCHR *)((u8 *)c1 - 0x18);
    }
    p1 = c1;
    if (p0->flag48 == p1->flag48) {
        fn_1_21734(&p0->pos, &p1->pos, 0.5f, 1.0f);
    }
}

/* Character pair hit test: when a swinging hitbox (home, radius f80) overlaps the other body, the victim is hit. */
void fn_1_445C(M702OBJ *volatile a0, M702OBJ *volatile a1)
{
    M702PCHR *p0;
    M702PCHR *p1;
    M702PCHR *c0;
    M702PCHR *c1;
    f32 t0;
    f32 t1;
    f32 t2;
    f32 t3;

    c0 = (M702PCHR *)a0;
    if (c0) {
        c0 = (M702PCHR *)((u8 *)c0 - 0x18);
    }
    p0 = c0;
    c1 = (M702PCHR *)a1;
    if (c1) {
        c1 = (M702PCHR *)((u8 *)c1 - 0x18);
    }
    p1 = c1;
    if (p0->flag48 || p1->flag48) {
        return;
    }
    t0 = p0->f80;
    if (t0 <= 0.0f) {
        t1 = p1->f80;
        if (t1 <= 0.0f) {
            return;
        }
    }
    t2 = p0->f80;
    if (t2 > 0.0f) {
        if ((u8)fn_1_21734(&p0->home, &p1->pos, 0.0f, 1.0f)) {
            fn_1_1F764((s32 *)p0, 0, (s32)fn_1_3254(0.1));
            p1->pos.z = 0.0f;
            fn_1_4F0C(p1, &p0->pos);
        }
    }
    t3 = p1->f80;
    if (t3 > 0.0f) {
        if ((u8)fn_1_21734(&p1->home, &p0->pos, 0.0f, 1.0f)) {
            fn_1_1F764((s32 *)p1, 0, (s32)fn_1_3254(0.1));
            p0->pos.z = 0.0f;
            fn_1_4F0C(p0, &p1->pos);
        }
    }
}

/* Calls f->fn(a, b) for every unordered pair of elements of the pointer vector (a before b). */
typedef struct M702Pair_s {
    void (*fn)(void *a, void *b);
} M702PAIRFN;

/* Registry pre-hook: collect every registered character object and run the push and hit passes over all pairs. */
void fn_1_41CC(void)
{
    M702INTVEC v;
    M702PAIRFN b;
    M702PAIRFN a;
    M702PAIRFN d;
    M702PAIRFN c;
    M702INTVEC *pv2;
    M702PAIRFN *pa;
    M702PAIRFN *pc;
    M702INTVEC *pv1;
    void *data;
    M702PAIRFN *pb;
    M702PAIRFN *pd;

    pv1 = &v;
    pv2 = pv1;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_19990(0, &v);
    a.fn = (void (*)(void *, void *))fn_1_43AC;
    pa = &a;
    b = *pa;
    pb = &b;
    fn_1_70FC((M702VEC *)&v, pb);
    c.fn = (void (*)(void *, void *))fn_1_445C;
    pc = &c;
    d = *pc;
    pd = &d;
    fn_1_70FC((M702VEC *)&v, pd);
    if (v.data != 0) {
        data = v.data;
        OpDelete(data);
    }
}

void fn_1_4684(void)
{
}

void fn_1_4D40(M702PCHR *thisP)
{
    M702DELEGATE tmp;

    fn_1_12884(&thisP->ch, 0xAA0077, 0);
    fn_1_C010(2, 0x4F8, &thisP->pos);
    tmp = *(M702DELEGATE *)lbl_1_data_270;
    thisP->cb = tmp;
}

/* Character is hit: tilt away from the source, knock back, play the hit motion and rumble. */
void fn_1_4F0C(M702PCHR *thisP, Vec *volatile src)
{
    Vec dir;
    s32 n;
    M702DELEGATE tmp;

    if (thisP->flag48b == 0) {
        PSVECSubtract(src, &thisP->pos, &dir);
        dir.z = 0.0f;
        PSVECNormalize(&dir, &dir);
        thisP->tiltA = -60.0f * dir.y;
        thisP->tiltB = 90.0f * dir.x;
        PSVECScale(&dir, &thisP->vel, -lbl_1_bss_D0[0]);
        fn_1_12954(&thisP->ch, 0xAA0069, fn_1_3254(0.3), 0.0f, 0);
        thisP->flag48b = 1;
        n = (s32)fn_1_3254(0.6);
        thisP->s84 = n;
        thisP->f80 = 0.0f;
        fn_1_1F764((s32 *)thisP, 2, 0x18);
        tmp = *(M702DELEGATE *)lbl_1_data_288;
        thisP->cb = tmp;
    }
}

/* Stick to character: eases the velocity and tilt toward the stick and plays the walk motion. */
void fn_1_51D4(M702PCHR *thisP, f32 sx, f32 sy)
{
    Vec s;
    Vec d;
    f32 mag;
    f32 bx, ax;
    f32 by, ay;
    f32 bz, az;
    f32 m0;
    f32 n1x, n2x;
    f32 n1y, n2y;
    f32 n1z, n2z;

    s.x = (f64)sx;
    s.y = (f64)sy;
    s.z = 0.0f;
    m0 = PSVECMag(&s);
    mag = m0;
    if (mag < 0.2) {
        if ((u8)fn_1_12BA0(&thisP->ch)) {
            fn_1_12954(&thisP->ch, 0xAA0020, fn_1_3254(0.4), 0.0f, 0x40000001);
        }
        return;
    }
    if (mag > 1.0) {
        mag = 1.0f;
        PSVECNormalize(&s, &s);
    }
    PSVECScale(&s, &d, lbl_1_bss_CC);
    ax = d.x;
    bx = thisP->vel.x;
    n1x = (1.0 - mag) * bx + (f64)mag * ax;
    n2x = n1x;
    thisP->vel.x = n2x;
    ay = d.y;
    by = thisP->vel.y;
    n1y = (1.0 - mag) * by + (f64)mag * ay;
    n2y = n1y;
    thisP->vel.y = n2y;
    az = d.z;
    bz = thisP->vel.z;
    n1z = (1.0 - mag) * bz + (f64)mag * az;
    n2z = n1z;
    thisP->vel.z = n2z;
    thisP->tiltA = thisP->tiltA + 0.2 * (mag * (-60.0f * s.y - thisP->tiltA));
    thisP->tiltB = thisP->tiltB + 0.2 * (mag * (90.0f * s.x - thisP->tiltB));
    if ((u8)fn_1_12BA0(&thisP->ch)) {
        fn_1_12954(&thisP->ch, 0xAA0021, fn_1_3254(0.4), 0.0f, 0x40000001);
    }
}

/* Stick to character: eases the velocity and tilt toward the stick and plays the walk motion. */
#pragma cplusplus on
class M702CtrlV {
public:
    virtual ~M702CtrlV();
};
#pragma cplusplus reset

#pragma auto_inline off
#pragma cplusplus on
extern "C" M702CTRLHOLDER *fn_1_628C(M702CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M702CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off
#pragma auto_inline reset

/* vector<M702SPHERE>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
/* Copy-constructed as a Vec plus radius, assigned field by field. */
struct __sphere {
    Vec pos;
    f32 radius;
    __sphere(const __sphere &other) : pos(other.pos), radius(other.radius) {}
    __sphere &operator=(const __sphere &other)
    {
        pos.x = other.pos.x;
        pos.y = other.pos.y;
        pos.z = other.pos.z;
        radius = other.radius;
        return *this;
    }
};
extern "C" char lbl_1_data_319[];
extern "C" __vector<__sphere, lbl_1_data_319> *fn_1_6A0C(__vector<__sphere, lbl_1_data_319> *self, s16 flags);
/* The sphere vector's destructor is the out-of-line fn_1_6A0C. */
template <> inline __vector<__sphere, lbl_1_data_319>::~__vector() { fn_1_6A0C(this, -1); }
namespace __fn_1_6308 {
extern "C" char lbl_1_data_2FC[];
extern "C" void fn_1_6308(__vector<__sphere, lbl_1_data_319> *self, __sphere *position, u32 count, const __sphere &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_2FC);
        }
        if (self->size_ + count <= self->capacity()) {
            __sphere *last = self->end();
            u32 tail = last - position;
            const __sphere *source = &value;
            if (count > tail) {
                __sphere *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                __sphere *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                __sphere *in = last - count;
                __sphere *out = last;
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
            __vector<__sphere, lbl_1_data_319> temporary(self->allocator_ref());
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
            __sphere *out = temporary.storage_ref();
            __sphere *in = self->begin();
            __sphere *last = self->end();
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

#pragma cplusplus on
namespace std {
namespace __fn_1_69B0 {
extern "C" void fn_1_69B0(__vector<__words<4> > *self)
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

asm void fn_1_70EC(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_418C
}

asm void fn_1_70F4(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_40D0
}

/* Calls f->fn(a, b) for every unordered pair of elements of the pointer vector (a before b). */
void fn_1_70FC(M702VEC *v, M702PAIRFN *f)
{
    void **first;
    void **it;
    void **last;
    void **cur;
    void ***pd0;
    void ***pd1;
    void **lastm1;
    void *y;
    void *x;
    void **t0;
    void **t1;
    void **e0;
    void **e1;

    pd0 = (void ***)&v->data;
    t0 = *pd0;
    t1 = t0;
    first = t1;
    pd1 = (void ***)&v->data;
    e0 = *pd1 + v->count;
    e1 = e0;
    last = e1;
    lastm1 = last - 1;
    while (first != lastm1) {
        cur = first;
        first++;
        it = first;
        while (it != last) {
            x = *it;
            it++;
            y = *cur;
            f->fn(y, x);
        }
    }
}

void *fn_1_8B74(M702VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_6A0C(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_8BD4(M702VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_6A0C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
/* vector<char>(n, val). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_A474 {
extern "C" char lbl_1_data_3B1[];
extern "C" char lbl_1_data_39C[];
extern "C" void fn_1_A474(__vector<s8, lbl_1_data_3B1> *self, u32 count, const s8 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_39C);
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = self->size_ = count;
        s8 *out;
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

/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_A56C {
extern "C" char lbl_1_data_3B1[];
extern "C" char lbl_1_data_3E8[];
extern "C" void fn_1_A56C(__vector<u32, lbl_1_data_3B1> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_3E8);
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

asm void fn_1_A73C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8C44
}

asm void fn_1_A744(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A200
}

asm void fn_1_A74C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_9A14
}

asm void fn_1_A754(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_98A0
}

HU3D_CAMERA *fn_1_AF0C(u16 mask)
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

M702SNDVIEW *fn_1_AF70(u16 mask)
{
    s32 i;
    M702SNDVIEW *v;

    v = lbl_1_data_408;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_408;
}

#pragma dont_inline off
/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_AFD4(Vec *pos, Vec *out, HU3D_CAMERA *cam, M702SNDVIEW *view)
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
s32 fn_1_B128(f32 dist)
{
    M702RANGE *r = &lbl_1_data_4C8;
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
/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_B21C(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

#pragma dont_inline on
s32 fn_1_B30C(s32 id)
{
    return HuAudFXPlay(id);
}

void fn_1_B334(s32 id)
{
    HuAudFXStop(id);
}
#pragma dont_inline reset

void fn_1_B35C(s32 lo, s32 hi, f32 far, f32 near)
{
    M702RANGE *r = &lbl_1_data_4C8;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

void fn_1_B388(void)
{
}

void fn_1_B38C(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M702SNDVIEW *v;
    s32 i;

    v = lbl_1_data_408;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

#pragma dont_inline off

/* View layouts by player count / split mode. */
void fn_1_B3EC(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_B38C(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_B38C(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_B38C(1, 0x30, 0x40, 0.59999996f);
        fn_1_B38C(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_B38C(5, 0x30, 0x40, 1.2f);
        fn_1_B38C(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_B38C(1, 0x30, 0x38, 0.29999998f);
        fn_1_B38C(2, 0x38, 0x40, 0.29999998f);
        fn_1_B38C(4, 0x40, 0x48, 0.29999998f);
        fn_1_B38C(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_B814(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_AF0C(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_B128(PSVECMag(&d));
}

#pragma dont_inline reset

f32 M702_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M702SNDVIEW *view)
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

s16 fn_1_B998(u16 mask, Vec *pos)
{
    M702SNDVIEW *view = fn_1_AF70(mask);
    Vec out;

    M702_Proj(pos, &out, fn_1_AF0C(mask), view);
    return fn_1_B21C(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_BC30(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M702SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_AF70(mask);
    dist = M702_Proj(pos, &out, fn_1_AF0C(mask), view);
    *vol = (s16)fn_1_B128(dist);
    *pan = fn_1_B21C(&out.x, (s32 *)view);
}

#pragma dont_inline reset

void fn_1_C010(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_B998(mask, pos));
}

#pragma dont_inline off

void fn_1_C2D0(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_B998(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_C598 {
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
extern "C" CameraSoundParam lbl_1_data_408[16];
extern "C" SoundVolumeCurve lbl_1_data_4C8;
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
    CameraSoundParam *param = lbl_1_data_408;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_408;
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
    SoundVolumeCurve *param = &lbl_1_data_4C8;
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
extern "C" void fn_1_C598(u16 mask, s32 id, const Vec *source)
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
namespace __fn_1_C990 {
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
extern "C" CameraSoundParam lbl_1_data_408[16];
extern "C" SoundVolumeCurve lbl_1_data_4C8;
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
    CameraSoundParam *param = lbl_1_data_408;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_408;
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
    SoundVolumeCurve *param = &lbl_1_data_4C8;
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
extern "C" void fn_1_C990(u16 mask, s32 id, const Vec *source, u16 delay)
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

s16 fn_1_CD90(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_B998(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}
#pragma dont_inline reset


/* ---- r1p5 begin ---- */
#pragma dont_inline on
/* Voice pan from a world position (copy of the C010 shape, ends in CharModelVoicePanSet). */
#pragma dont_inline off
void fn_1_D060(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_B998(mask, pos));
}
#pragma dont_inline on

#pragma dont_inline off
s32 fn_1_D320(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_AF0C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_B128(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_D4C0(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_AF0C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_B128(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_D658 {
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
extern "C" CameraSoundParam lbl_1_data_408[16];
extern "C" SoundVolumeCurve lbl_1_data_4C8;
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
    CameraSoundParam *param = lbl_1_data_408;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_408;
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
    SoundVolumeCurve *param = &lbl_1_data_4C8;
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
extern "C" void fn_1_D658(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* Character object (0xA8) deleting destructor, vtbl lbl_1_data_2DC slot 24. */
#pragma cplusplus on
extern "C" M702PCHR *fn_1_40D0(M702PCHR *self, s16 del)
{
    if (self != 0) {
        self->vtbl28 = lbl_1_data_2DC;
        self->obj.vtbl = (void **)(lbl_1_data_2DC + 8);
        if (&self->ctrl != 0) {
            delete (M702CtrlV *)self->ctrl;
        }
        fn_1_18E20(&self->obj, 0);
        fn_1_1F61C(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Voice pan for the character's current position. */
void fn_1_5FC8(M702PCHR *thisP)
{
    fn_1_1CFE0((M702MODELREC *)&thisP->ch, &thisP->pos);
    fn_1_1D070((M702MODELREC *)&thisP->ch, (Vec *)&thisP->tiltA);
    fn_1_D060(2, fn_1_1F6E4(thisP), &thisP->pos);
}

/* Character state entry: runs the ptmf in cb2C on the object, then fn_1_5FC8. */
void fn_1_418C(register M702PCHR *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x2c
        bl __ptmf_scall
        nop
    }
    fn_1_5FC8(thisP);
}

/* INTVEC deleting destructor, same shape as fn_1_C30 */
M702INTVEC *fn_1_428C(M702INTVEC *thisP, s16 del)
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

/* INTVEC deleting destructor, same shape as fn_1_CC4 */
M702INTVEC *fn_1_4320(M702INTVEC *thisP, s16 del)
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

/* INTVEC deleting destructor, same shape as fn_1_C30 */
M702INTVEC *fn_1_6FCC(M702INTVEC *thisP, s16 del)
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

/* INTVEC deleting destructor, same shape as fn_1_CC4 */
M702INTVEC *fn_1_7060(M702INTVEC *thisP, s16 del)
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


/* Scales a per-second value to a per-frame speed (100 units, 1/60 s). */
f32 fn_1_2940(f32 f1)
{
    f32 t = 100.0f * f1;

    return (1.0 / 60.0) * t;
}

f64 fn_1_6F40(f64 x)
{
    f64 t = 100.0 * x;

    return (1.0 / 60.0) * t;
}

/* Intro state: plays the walk-in motion 0xAA0020 and starts the 0.5 s ramp, then idles in data_24C. */
void fn_1_4688(M702PCHR *thisP)
{
    M702DELEGATE tmp;

    fn_1_69C(&thisP->ramp, 0.0f, 1.0f, (s32)fn_1_3254(0.5));
    fn_1_12954(&thisP->ch, 0xAA0020, fn_1_3254(0.5), 0.0f, 0x40000001);
    tmp = *(M702DELEGATE *)lbl_1_data_24C;
    thisP->cb2C = tmp;
}

/* Wake state: motion 0xB0000E, random backwards velocity, sound 0x4F7, then state data_2A0. */
void fn_1_594C(M702PCHR *thisP)
{
    M702DELEGATE tmp;
    M702DELEGATE tmp2;

    fn_1_12954(&thisP->ch, 0xB0000E, fn_1_3254(0.5), 0.0f, 0);
    thisP->vel.z = fn_1_2940(fn_1_20BCC(-0.2f, -2.0f));
    fn_1_C010(2, 0x4F7, &thisP->pos);
    tmp = lbl_1_rodata_8D8;
    thisP->cb = tmp;
    tmp2 = *(M702DELEGATE *)lbl_1_data_2A0;
    thisP->cb2C = tmp2;
}


/* Intro move: slides the character from its spawn point (data_168) to the start point (data_198) along the ramp. */
void fn_1_475C(M702PCHR *thisP)
{
    f32 t, fx, tx, fy, ty, fz, tz, x1, x2, y1, y2, z1, z2;
    M702DELEGATE tmp;
    s32 slot = thisP->slot;
    s32 j = slot;
    f32 *a = (f32 *)((u8 *)lbl_1_data_168 + j * 12);
    f32 *b = (f32 *)((u8 *)lbl_1_data_198 + j * 12);

    t = fn_1_578(&thisP->ramp);
    tx = b[0];
    fx = a[0];
    x1 = (1.0 - t) * fx + (f64)t * tx;
    x2 = x1;
    thisP->pos.x = x2;
    ty = b[1];
    fy = a[1];
    y1 = (1.0 - t) * fy + (f64)t * ty;
    y2 = y1;
    thisP->pos.y = y2;
    tz = b[2];
    fz = a[2];
    z1 = (1.0 - t) * fz + (f64)t * tz;
    z2 = z1;
    thisP->pos.z = z2;
    if (thisP->ramp.cur > thisP->ramp.total) {
        fn_1_69C(&thisP->ramp, 0.0f, 1.0f, SecToFrames(3));
        tmp = *(M702DELEGATE *)lbl_1_data_258;
        thisP->cb2C = tmp;
    }
}


/* Intro move, second leg: cosine-eased slide from data_198 to data_1C8, then idle (state data_264). */
void fn_1_4994(M702PCHR *thisP)
{
    f32 t, fx, tx, fy, ty, fz, tz, x1, x2, y1, y2, z1, z2;
    M702DELEGATE tmp;
    s32 slot = thisP->slot;
    s32 j = slot;
    f32 *a = (f32 *)((u8 *)lbl_1_data_198 + j * 12);
    f32 *b = (f32 *)((u8 *)lbl_1_data_1C8 + j * 12);

    t = (1.0 - cos(3.141592653589793 * fn_1_578(&thisP->ramp))) / 2.0;
    tx = b[0];
    fx = a[0];
    x1 = (1.0 - t) * fx + (f64)t * tx;
    x2 = x1;
    thisP->pos.x = x2;
    ty = b[1];
    fy = a[1];
    y1 = (1.0 - t) * fy + (f64)t * ty;
    y2 = y1;
    thisP->pos.y = y2;
    tz = b[2];
    fz = a[2];
    z1 = (1.0 - t) * fz + (f64)t * tz;
    z2 = z1;
    thisP->pos.z = z2;
    if (thisP->ramp.cur > thisP->ramp.total) {
        tmp = *(M702DELEGATE *)lbl_1_data_264;
        thisP->cb2C = tmp;
    }
}


/* list<M702PART>::insert(out, list, pos, val): allocates a node, copies the particle and links it before *pos. */
/* The list's (empty) allocator object. */
typedef struct M702Alloc_s {
    u8 pad;
} M702ALLOC;

/* A freshly allocated node paired with the (empty) allocator that frees it: the allocator shares the pointer's
   storage (empty base). */
typedef union M702NodeGuard_u {
    M702ALLOC alloc;
    M702PARTNODE *node;
} M702NODEGUARD;

/* Holds a node until it is linked in (released by storing 0). */
typedef struct M702NodePtr_s {
    M702PARTNODE *ptr;
} M702NODEPTR;

s32 fn_1_25FC(M702PARTNODE **out, M702LIST *list, M702PARTNODE **pos, M702PART *val)
{
    M702NODEPTR owned;
    M702LISTNODE *owner;
    M702NODEGUARD guard;
    M702PARTNODE *at;
    M702PART *d;
    M702PARTNODE *np;
    M702PART *dst;
    M702PARTNODE *n;
    M702LIST *l2;
    M702PARTNODE *n2;
    M702LISTNODE *h1;
    M702PART *dp;
    M702PARTNODE *rel;
    M702PARTNODE *n1;
    M702PARTNODE *del;
    M702LISTNODE *h0;
    M702LISTNODE *q1;
    M702PARTNODE **pp;
    M702LISTNODE *q0;
    M702PARTNODE *t34;
    M702PART *t30;
    M702PART *t2c;
    M702PART *t28;
    M702PARTNODE *t24;
    M702PARTNODE *t20;
    M702PARTNODE *t1c;
    M702PARTNODE *t18;
    M702PARTNODE *t14;
    M702ALLOC a1;
    M702ALLOC a0;

    a0 = *(M702ALLOC *)&lbl_1_bss_38;
    a1 = a0;
    h0 = &list->head;
    h1 = h0;
    q0 = &list->head;
    q1 = q0;
    n = OpNew(sizeof(M702PARTNODE));
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_10C);
        fn_800F6464();
    }
    n1 = n;
    n2 = n1;
    guard.alloc = a1;
    guard.node = n2;
    owner = h1;
    owned.ptr = guard.node;
    t34 = owned.ptr;
    dp = &t34->part;
    t30 = dp;
    dst = t30;
    if (dst != 0) {
        d = dst;
        d->pos = val->pos;
        d->vel = val->vel;
        d->scale = val->scale;
        t2c = d;
        t28 = t2c;
        dst = t28;
    }
    t24 = owned.ptr;
    rel = t24;
    owned.ptr = 0;
    t20 = rel;
    t1c = t20;
    np = t1c;
    at = *pos;
    at->prev->next = np;
    np->prev = at->prev;
    at->prev = np;
    np->next = at;
    l2 = list;
    l2->count++;
    *out = np;
    t18 = owned.ptr;
    if (t18 != 0) {
        pp = &owned.ptr;
        t14 = owned.ptr;
        del = t14;
        OpDelete(del);
    }
    return 0;
}

/* Spawns `count` (1..count at random) puffs around pos: random direction, speed and size, appended to the particle list. */
void fn_1_1D24(Vec *pos, s32 count)
{
    Mtx m;
    M702PART part;
    Vec dir;
    M702LISTNODE *endp;
    M702PARTNODE *outn;
    M702LISTOWNER *mgr;
    s32 i;
    s32 n;
    Vec *d2;
    M702LISTNODE *h2;
    M702LISTOWNER *mgr2;
    Vec *d1;
    M702LISTNODE *h1;
    M702LISTNODE **endpp;
    f32 speed;
    f32 size;
    f32 size2;
    f32 size3;

    mgr2 = (M702LISTOWNER *)lbl_1_bss_3C;
    mgr = mgr2;
    if (mgr != 0) {
        n = (s32)fn_1_20BCC(1.0f, (f32)count);
        for (i = 0; i < n; i++) {
            part.pos = *pos;
            size = fn_1_20BCC(0.01f, 0.05f);
            size2 = 100.0f * size;
            size3 = size2;
            part.scale = size3;
            dir.x = 1.0f;
            dir.y = 0.0f;
            dir.z = 0.0f;
            PSMTXRotRad(m, 'y', fn_1_20B94(6.2831855f));
            PSMTXMultVecSR(m, &dir, &dir);
            PSMTXRotRad(m, 'x', fn_1_20B94(6.2831855f));
            PSMTXMultVecSR(m, &dir, &dir);
            speed = fn_1_2940(fn_1_20BCC(0.5f, 1.0f));
            PSVECScale(&dir, &part.vel, speed);
            PSVECScale(&dir, &dir, 40.0f);
            d1 = &dir;
            d2 = d1;
            PSVECAdd(d2, &part.pos, &part.pos);
            h1 = (M702LISTNODE *)&mgr->list.head;
            h2 = h1;
            endp = h2;
            endpp = &endp;
            fn_1_25FC(&outn, &mgr->list, (M702PARTNODE **)endpp, &part);
        }
    }
}


/* Alive state (data_210): runs the state delegate, dies when finished, else walks and clamps to the arena circle. */
#pragma cplusplus on
extern "C" void fn_1_4BD4(M702PCHR *self)
{
    Vec d;
    f32 lim;
    f32 dist;
    f32 dist2;

    if (fn_1_F268(&self->cb)) {
        (((M702PchrV *)self)->*(*(M702PCHRFN *)&self->cb))();
        if (self->flag48) {
            fn_1_594C(self);
            return;
        }
    }
    fn_1_5520(self);
    if (self->flag48b == 0) {
        PSVECSubtract(&self->pos, (Vec *)lbl_1_data_1F8, &d);
        lim = lbl_1_bss_98 - 10.0;
        dist = PSVECMag(&d);
        dist2 = dist;
        if (dist2 > lim) {
            PSVECScale(&d, &d, lim / dist2);
            PSVECAdd((Vec *)lbl_1_data_1F8, &d, &self->pos);
        }
    }
}
#pragma cplusplus reset

/* Controller tick: calls the controller's update (vtbl slot 4). */
#pragma cplusplus on
/* C++ view of the controller: update() is the third virtual (vtable +0x10). */
class M702CtrlTickV {
public:
    virtual ~M702CtrlTickV() = 0;
    virtual void unk1() = 0;
    virtual void update() = 0;
};

extern "C" void fn_1_4CF8(M702PCHR *self)
{
    M702CtrlTickV *c = (M702CtrlTickV *)self->ctrl;

    c->update();
}
#pragma cplusplus reset


/* Swing state (data_270): follows the hook with the hitbox, grows its radius with the motion, then returns to idle. */
#pragma cplusplus on
extern "C" void fn_1_4DC4(M702PCHR *self)
{
    f32 prog;
    f32 r;
    M702DELEGATE tmp;
    M702AI *c;

    fn_1_1DD24((M702MODELREC *)&self->ch, self->hook, &self->home);
    prog = fn_1_12ABC(&self->ch) / (0.5 * fn_1_12B28(&self->ch));
    if (prog <= 1.0) {
        r = lbl_1_bss_C8 * prog;
    } else {
        r = 0.0f;
    }
    self->f80 = r;
    if (fn_1_12B5C(&self->ch)) {
        self->f80 = 0.0f;
        c = (M702AI *)self->ctrl;
        ((M702AiV *)c)->done();
        tmp = *(M702DELEGATE *)lbl_1_data_27C;
        self->cb = tmp;
    }
}
#pragma cplusplus reset

/* Knocked-back state (data_288): puffs, falls out of the arena or recovers after s84 frames. */
#pragma cplusplus on
extern "C" void fn_1_5088(M702PCHR *self)
{
    Vec d;
    f32 dist;
    M702DELEGATE tmp;
    u8 done;
    M702AI *c;

    fn_1_1D24(&self->pos, 3);
    PSVECSubtract((Vec *)lbl_1_data_1F8, &self->pos, &d);
    dist = PSVECMag(&d);
    if (dist > lbl_1_bss_98) {
        lbl_1_bss_C4 = lbl_1_bss_C4 - 1;
        self->flag48 = 1;
        return;
    }
    done = 0;
    if (self->s84 > 0) {
        if (--self->s84 == 0) {
            done = 1;
        }
    }
    if (done) {
        self->flag48b = 0;
        c = (M702AI *)self->ctrl;
        ((M702AiV *)c)->done();
        tmp = *(M702DELEGATE *)lbl_1_data_294;
        self->cb = tmp;
    }
}
#pragma cplusplus reset


/* Fall state (data_2A0): gravity, clamp x to the stage, lands at y <= 0 with a hit motion and rumble. */
void fn_1_5A4C(M702PCHR *thisP)
{
    f32 cx;
    f32 x;
    M702DELEGATE tmp;

    thisP->vel.y = thisP->vel.y - lbl_1_bss_94;
    PSVECAdd(&thisP->vel, &thisP->pos, &thisP->pos);
    x = thisP->pos.x;
    if (x < -750.0f) {
        cx = -750.0f;
    } else if (x > 750.0f) {
        cx = 750.0f;
    } else {
        cx = x;
    }
    thisP->pos.x = cx;
    thisP->tiltA *= 0.9;
    if (thisP->pos.y <= 0.0f) {
        thisP->pos.y = 0.0f;
        thisP->vel.x = 0.0f;
        thisP->vel.y = 0.0f;
        thisP->vel.z = 0.0f;
        fn_1_1D254((M702MODELREC *)&thisP->ch, 5);
        fn_1_12954(&thisP->ch, 0xB00015, fn_1_3254(0.4), 0.0f, 0x40000001);
        fn_1_1F764((s32 *)thisP, 1, 0x18);
        tmp = *(M702DELEGATE *)lbl_1_data_2AC;
        thisP->cb2C = tmp;
    }
}

/* Settled state (data_2AC): clamps x to the stage and stays on the ground. */
void fn_1_5C14(M702PCHR *thisP)
{
    f32 cx;
    f32 x;

    x = thisP->pos.x;
    if (x < -750.0f) {
        cx = -750.0f;
    } else if (x > 750.0f) {
        cx = 750.0f;
    } else {
        cx = x;
    }
    thisP->pos.x = cx;
    thisP->pos.y = 0.0f;
}


/* Round-over state (data_228) of a survivor: counts as a winner once someone else is out, plays the cheer motion. */
void fn_1_6020(M702PCHR *thisP)
{
    M702DELEGATE tmp;

    if (thisP->flag48 == 0) {
        if (lbl_1_bss_C4 < 4) {
            s32 slot = thisP->slot;

            GameShell_WinnerAdd(slot);
        }
        thisP->f80 = 0.0f;
        fn_1_12954(&thisP->ch, 0xAA0020, fn_1_3254(0.4), 0.0f, 0x40000001);
        tmp = *(M702DELEGATE *)lbl_1_data_2B8;
        thisP->cb2C = tmp;
    }
}

/* Round-over state (data_234) of a survivor when someone is out: puffs, hop motion, then state data_2C4. */
void fn_1_6104(M702PCHR *thisP)
{
    M702DELEGATE tmp;

    if (thisP->flag48 != 0 || lbl_1_bss_C4 >= 4) {
        return;
    }
    fn_1_1D24(&thisP->pos, 12);
    fn_1_12954(&thisP->ch, 0xAA0022, fn_1_3254(0.2), 0.0f, 0);
    fn_1_1E01C((M702MODELREC *)&thisP->ch, 1.25f, 1);
    tmp = *(M702DELEGATE *)lbl_1_data_2C4;
    thisP->cb2C = tmp;
}

/* Waits for the motion to end, then loops its middle part (data_2D0 afterwards). */
void fn_1_61E8(M702PCHR *thisP)
{
    M702DELEGATE tmp;

    if (fn_1_1E1C4((M702MODELREC *)&thisP->ch)) {
        fn_1_1DE1C((M702MODELREC *)&thisP->ch, 35.0f, 75.0f);
        fn_1_1CEC0((M702MODELREC *)&thisP->ch, 0x40000001);
        tmp = *(M702DELEGATE *)lbl_1_data_2D0;
        thisP->cb2C = tmp;
    }
}


#pragma dont_inline off
static f64 M702_MinD(f64 a, f64 b)
{
    return a < b ? a : b;
}

/* -1, 0 or 1. Takes the address so the caller's lvalue is read in place. */
static f32 M702_Sign(const f32 *x)
{
    if (0.0f == *x) {
        return 0.0f;
    }
    return *x < 0.0f ? -1.0f : 1.0f;
}

/* Moves v toward zero by at most step. */
#define M702_DECAY(v, step) ((v) = (v) - M702_Sign(&(v)) * M702_MinD(step, fabs(v)))

/* Length of a vector. */
static f32 M702_VecLen(const Vec *v)
{
    return PSVECMag(v);
}

/* Recover state (data_2B8) of the knocked-out round-over pose: drifts back toward the arena centre and eases both tilts to 0. */
void fn_1_5CA4(M702PCHR *thisP)
{
    Vec d;
    Vec c;
    f64 lim;
    f32 dist;
    f32 s;

    if (lbl_1_bss_C4 < 4) {
        c = *(Vec *)lbl_1_data_1F8;
        c.y = c.y + lbl_1_bss_98 / 2.0f;
        PSVECSubtract(&c, &thisP->pos, &d);
        dist = M702_VecLen(&d);
        if (dist > 100.0) {
            s = fn_1_6F40(0.1) / dist;
            PSVECScale(&d, &thisP->vel, s);
            PSVECAdd(&thisP->vel, &thisP->pos, &thisP->pos);
        }
    }
    lim = fn_1_6F2C(45.0);
    M702_DECAY(thisP->tiltA, lim);
    M702_DECAY(thisP->tiltB, lim);
}
#pragma dont_inline on


/* Frames for n percent of a second (n * 100 / 60). */
s32 fn_1_6F74(s32 n)
{
    s32 k = n * 100;

    return (s32)((1.0 / 60.0) * (f64)k);
}

/* Flake init: position, wind phase, zero drift. */
M702FLAKE *fn_1_71A4(M702FLAKE *thisP, Vec *pos)
{
    thisP->pos = *pos;
    thisP->f0C = lbl_1_bss_E8;
    thisP->pos2 = thisP->pos;
    thisP->phase = fn_1_20B94(6.2831855f);
    thisP->d.x = 0.0f;
    thisP->d.y = 0.0f;
    thisP->d.z = 0.0f;
    return thisP;
}

/* Loads the model matrix of a flake (translate by pos, uniform scale 2.1 * f0C, concat with the camera matrix). */
void fn_1_758C(M702FLAKE *obj, Mtx cam, Mtx base)
{
    Mtx m;
    Mtx s;
    f32 f = obj->f0C;
    f32 scale = 2.1f * f;

    PSMTXTransApply(base, m, obj->pos.x, obj->pos.y, obj->pos.z);
    PSMTXScale(s, scale, scale, scale);
    PSMTXConcat(m, s, m);
    PSMTXConcat(cam, m, m);
    GXLoadPosMtxImm(m, 0);
}


/* Flake step (delegate data_33C). */
void fn_1_7260(M702FLAKE *thisP, Vec *target)
{
    Vec d;
    f32 len;
    f32 len2;
    Vec *dst;
    M702FLAKE *f2;
    Vec *v2;
    Vec *v1;

    PSVECAdd(&thisP->d, (Vec *)thisP, (Vec *)thisP);
    PSVECSubtract(target, (Vec *)thisP, &d);
    len = PSVECMag(&d);
    len2 = len;
    if (len2 < lbl_1_bss_DC) {
        f2 = thisP;
        dst = (Vec *)f2;
        dst->x = target->x;
        dst->y = target->y;
        dst->z = target->z;
    } else {
        PSVECScale(&d, &d, lbl_1_bss_DC / len2);
        v1 = &d;
        v2 = v1;
        PSVECAdd(v2, (Vec *)thisP, (Vec *)thisP);
    }
}


/* Flake fall state (delegate data_348): floor clamp, keep z near the target, damp the drift and wobble the scale. */
void fn_1_7350(M702FLAKE *thisP, Vec *target)
{
    f32 cz;
    f32 z;
    f32 y;
    f32 lo;
    f32 hi;
    f32 m;
    f32 w;
    f32 sc;
    f32 c1;
    f32 c2;

    y = thisP->pos.y;
    if (y > lbl_1_bss_E8) {
        m = y;
    } else {
        m = lbl_1_bss_E8;
    }
    c1 = m;
    c2 = c1;
    thisP->pos.y = c2;
    hi = target->z + lbl_1_bss_F4;
    lo = target->z - lbl_1_bss_F4;
    z = thisP->pos.z;
    if (z < lo) {
        cz = lo;
    } else if (z > hi) {
        cz = hi;
    } else {
        cz = z;
    }
    thisP->pos.z = cz;
    PSVECSubtract(&thisP->pos, &thisP->pos2, &thisP->d);
    PSVECScale(&thisP->d, &thisP->d, 0.99f);
    thisP->pos2.x = thisP->pos.x;
    thisP->pos2.y = thisP->pos.y;
    thisP->pos2.z = thisP->pos.z;
    thisP->phase = thisP->phase + 6.283185307179586 / SecToFrames(5);
    w = 1.0 + 0.1 * sin(thisP->phase);
    sc = lbl_1_bss_F0 * (w * lbl_1_bss_E8);
    thisP->f0C = sc;
}


#pragma dont_inline off
/* Half width of the start rectangle. */
static f64 M702_StartHalf(void)
{
    return 150.0;
}

/* Static init for the character code: timers, arena constants, spawn and start tables, character vector registration. */
void fn_1_6AB0(void)
{
    s32 *v1;
    s32 *v2;
    s32 *v3;

    lbl_1_bss_90 = 3600;
    lbl_1_bss_94 = 0.27240694f;
    lbl_1_bss_98 = 500.0f;
    lbl_1_bss_9C = 180.0f;
    lbl_1_bss_A0 = 120;
    lbl_1_bss_A4 = 210;
    lbl_1_bss_A8 = 210;
    v1 = lbl_1_bss_B8;
    v2 = v1;
    v2[0] = 0;
    v2[1] = 0;
    v2[2] = 0;
    v3 = v1;
    fn_1_F1E0((s32)v3, (s32)fn_1_6FCC, (M702PNODE *)lbl_1_bss_AC);
    lbl_1_bss_C8 = 80.0f;
    lbl_1_bss_CC = fn_1_6F74(4);
    lbl_1_bss_D0[0] = fn_1_6F74(4);
    lbl_1_data_168[0] = -210.0f;
    lbl_1_data_168[3] = -70.0f;
    lbl_1_data_168[6] = 70.0f;
    lbl_1_data_168[9] = 210.0f;
    lbl_1_data_198[0] = -170.0f;
    lbl_1_data_198[1] = 120.0f;
    lbl_1_data_198[2] = 0.0f;
    lbl_1_data_198[3] = -50.0f;
    lbl_1_data_198[4] = 100.0f;
    lbl_1_data_198[5] = -50.0f;
    lbl_1_data_198[6] = 50.0f;
    lbl_1_data_198[7] = 100.0f;
    lbl_1_data_198[8] = 50.0f;
    lbl_1_data_198[9] = 170.0f;
    lbl_1_data_198[10] = 120.0f;
    lbl_1_data_198[11] = 0.0f;
    lbl_1_data_1C8[0] = -150.0f;
    lbl_1_data_1C8[1] = (lbl_1_bss_98 + lbl_1_bss_9C) + M702_StartHalf();
    lbl_1_data_1C8[3] = 150.0f;
    lbl_1_data_1C8[4] = (lbl_1_bss_98 + lbl_1_bss_9C) + M702_StartHalf();
    lbl_1_data_1C8[6] = -150.0f;
    lbl_1_data_1C8[7] = (lbl_1_bss_98 + lbl_1_bss_9C) - M702_StartHalf();
    lbl_1_data_1C8[9] = 150.0f;
    lbl_1_data_1C8[10] = (lbl_1_bss_98 + lbl_1_bss_9C) - M702_StartHalf();
    lbl_1_data_1F8[1] = lbl_1_bss_98 + lbl_1_bss_9C;
}


#pragma dont_inline off
/* Metres to world units. */
static f32 M702_Meters(f32 m)
{
    return 100.0f * m;
}

/* Walk integration: moves by vel, applies friction and tilt decay, and spawns puffs on two timers. */
void fn_1_5520(M702PCHR *thisP)
{
    f64 len;
    f32 step;
    f64 lim2;

    thisP->vel.z = 0.0f;
    PSVECAdd(&thisP->vel, &thisP->pos, &thisP->pos);
    thisP->pos.z = 0.0f;
    len = M702_VecLen(&thisP->vel);
    if (len > 0.0) {
        step = M702_MinD(len, fn_1_6F40(4.0) / fn_1_3254(1.5));
        PSVECScale(&thisP->vel, &thisP->vel, (len - step) / len);
    }
    lim2 = fn_1_6F2C(9.0);
    M702_DECAY(thisP->tiltA, lim2);
    M702_DECAY(thisP->tiltB, lim2);
    thisP->f70 = 0.0f;
    if ((thisP->f9C -= len) <= 0.0f) {
        fn_1_1D24(&thisP->pos, 3);
        thisP->f9C = M702_Meters(fn_1_20BCC(0.4f, 0.8f));
    }
    if ((thisP->fA0 -= len) <= 0.0f) {
        thisP->fA0 = M702_Meters(fn_1_20BCC(1.6f, 3.2f));
    }
}
#pragma dont_inline on

/* Seconds to frames at 60 fps. */
f64 fn_1_6F2C(f64 sec)
{
    return 0.016666666666666666 * sec;
}

#pragma dont_inline reset
/* ---- r1p5 end ---- */

/* ---- r1p6 begin ---- */
#pragma dont_inline on

/* INTVEC deleting destructor, 4 nested checks, then no singleton */
M702INTVEC *fn_1_7FAC(M702INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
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
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M702INTVEC *fn_1_8048(M702INTVEC *thisP, s16 del)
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

M702INTVEC *fn_1_80DC(M702INTVEC *thisP, s16 del)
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

M702INTVEC *fn_1_A3F0(M702INTVEC *thisP, s16 del)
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


/* vector<M702SPHERE> dtor: clear, free the buffer, free the object. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_6A0C {
extern "C" char lbl_1_data_319[];
extern "C" __vector<__sphere, lbl_1_data_319> *fn_1_6A0C(__vector<__sphere, lbl_1_data_319> *self, s16 flags)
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

#define M702_SWAP(a, b)      \
    {                        \
        f32 *swapTmp = *(a); \
        *(a) = *(b);         \
        *(b) = swapTmp;      \
    }

/* Selection sort. */
void fn_1_AE50(f32 **first, f32 **last, M702CMP cmp)
{
    f32 **end;
    f32 **i;
    f32 **min;
    f32 **m2;
    f32 **m3;

    if (first != last) {
        end = last - 1;
        for (; first < end;) {
            i = first;
            min = i;
            if (i != last) {
                i++;
                for (; i != last;) {
                    if (cmp(*i, *min)) {
                        min = i;
                    }
                    i++;
                }
            }
            m2 = min;
            m3 = m2;
            if (m3 != first) {
                M702_SWAP(m3, first);
            }
            first++;
        }
    }
}


/* Median of three: orders a, b, c around the pivot c. */
void fn_1_AD30(f32 **a, f32 **b, f32 **c, M702CMP cmp)
{
    s32 ac;
    s32 cb;

    ac = !cmp(*c, *a);
    cb = !cmp(*b, *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M702_SWAP(a, b);
        } else {
            if (cmp(*b, *a)) {
                M702_SWAP(a, b);
            }
            if ((u8)ac) {
                M702_SWAP(b, c);
            } else {
                M702_SWAP(a, c);
            }
        }
    }
}


/* Quicksort on an array of f32 pointers (n <= 20: selection sort), pivot offset cycles through bss_28. */
void fn_1_A950(f32 **first, f32 **last, M702CMP cmp)
{
    s32 n;
    f32 **piv;
    f32 **i;
    f32 **j;
    const s32 range = 5;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_AE50(first, last, cmp);
            break;
        }
        if (lbl_1_bss_FC == 0) {
            lbl_1_bss_F8 = -4;
            lbl_1_bss_FC = 1;
        }
        i = first + (n / 4 + lbl_1_bss_F8 % range);
        if ((lbl_1_bss_F8 = lbl_1_bss_F8 + 1) >= 5) {
            lbl_1_bss_F8 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_F8 % range);
        if ((lbl_1_bss_F8 = lbl_1_bss_F8 + 1) >= 5) {
            lbl_1_bss_F8 = -4;
        }
        piv = last - 1;
        fn_1_AD30(i, j, piv, cmp);
        i = first;
        j = piv;
        while (cmp(*i, *piv)) {
            i++;
        }
        do {
            j--;
            if (i == j) {
                break;
            }
        } while (!cmp(*j, *piv));
        if (i < j) {
            M702_SWAP(i, j);
            i++;
            for (;;) {
                while (cmp(*i, *piv)) {
                    i++;
                }
                do {
                    j--;
                } while (!cmp(*j, *piv));
                if (i >= j) {
                    break;
                }
                M702_SWAP(i, j);
                i++;
            }
        }
        if (i == first) {
            M702_SWAP(i, piv);
            i++;
            j = last;
            if (!cmp(*first, *--j)) {
                for (; i != last && !cmp(*first, *i); i++) {
                }
                if (i < j) {
                    M702_SWAP(i, j);
                }
            }
            if (i < j) {
                for (;;) {
                    while (!cmp(*first, *i)) {
                        i++;
                    }
                    while (cmp(*first, *--j)) {
                    }
                    if (i >= j) {
                        break;
                    }
                    M702_SWAP(i, j);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            fn_1_A950(first, i, cmp);
            first = i;
        } else {
            fn_1_A950(i, last, cmp);
            last = i;
        }
    }
}


/* M702CAPTURE deleting dtor (vtbl lbl_1_data_354 slot 8): frees the texture buffer, then the list-owner base. */
M702CAPTURE *fn_1_98A0(M702CAPTURE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_354;
        thisP->vtbl14 = lbl_1_data_354 + 0x10;
        if (&thisP->buf != 0) {
            if (&thisP->buf != 0) {
                if (&thisP->buf != 0) {
                    s32 *const *p = (s32 *const *)&thisP->buf.data;

                    if (*p != 0) {
                        s32 **q = (s32 **)&thisP->buf.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_EC;
            thisP->vtbl14 = lbl_1_data_EC + 0x10;
            fn_1_1B32C((M702HOOK *)thisP->hook, 0);
            fn_1_18E20(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* M702FLAKES deleting dtor (vtbl lbl_1_data_378 slot 8): deletes every flake, frees the vectors, then the base. */
#pragma dont_inline off
static void **M702_PtrEnd(M702VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd + v->count;
}

#pragma cplusplus on
namespace std {
/* The flake vector: MSL stores pointer vectors as vector<void *> and casts in the accessors. */
struct __flake_vector : __vector<void *> {
    M702FLAKE **begin() { return (M702FLAKE **)__vector<void *>::begin(); }
    M702FLAKE **end() { return (M702FLAKE **)__vector<void *>::end(); }
};
namespace __fn_1_A200 {
extern "C" M702FLAKES *fn_1_A200(M702FLAKES *self, s16 del)
{
    if (self != 0) {
        self->vtbl = lbl_1_data_378;
        self->vtbl14 = lbl_1_data_378 + 0x10;
        if (&self->capB.buf != 0) {
            if (&self->capB.buf != 0) {
                if (&self->capB.buf != 0) {
                    if (&self->capB.buf != 0) {
                        s32 *const *p = (s32 *const *)&self->capB.buf.data;

                        if (*p != 0) {
                            s32 **q = (s32 **)&self->capB.buf.data;
                            s32 *d = *q;

                            OpDelete(d);
                        }
                    }
                }
            }
        }
        if (&self->capA.buf != 0) {
            if (&self->capA.buf != 0) {
                if (&self->capA.buf != 0) {
                    if (&self->capA.buf != 0) {
                        s32 *const *p = (s32 *const *)&self->capA.buf.data;

                        if (*p != 0) {
                            s32 **q = (s32 **)&self->capA.buf.data;
                            s32 *d = *q;

                            OpDelete(d);
                        }
                    }
                }
            }
        }
        if (&self->flakes != 0) {
            M702FLAKE **it = ((__flake_vector *)&self->flakes)->begin();
            while (it != ((__flake_vector *)&self->flakes)->end()) {
                OpDelete(*it++);
            }
            self->flakes.count = 0;
            if (&self->flakes != 0) {
                if (&self->flakes != 0) {
                    if (&self->flakes != 0) {
                        if (((__flake_vector *)&self->flakes)->storage_ref() != 0) {
                            void **d = ((__flake_vector *)&self->flakes)->storage_ref();

                            OpDelete(d);
                        }
                    }
                }
            }
        }
        if (self != 0) {
            self->vtbl = lbl_1_data_EC;
            self->vtbl14 = lbl_1_data_EC + 0x10;
            fn_1_1B32C((M702HOOK *)self->hook, 0);
            fn_1_18E20(self, 0);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* M702CAPTURE update (vtbl lbl_1_data_354 slot 12): advance the fade by 1/20 s of frames. */
void fn_1_99A0(M702CAPTURE *thisP)
{
    thisP->f48 = thisP->f48 + 1.0 / SecToFrames(20);
}

/* Capture pass 1: bind the flake effect's two textures, load the sprite, and copy the screen into the capture buffer. */
void fn_1_9A74(M702CAPTURE *thisP)
{
    M702INTVEC v;
    M702INTVEC *pv2;
    M702FLAKES *fl;
    M702FLAKES **list2;
    void ***pd;
    M702INTVEC *pv;
    void *del;
    M702FLAKES **list;
    void **buf;
    void **buf2;

    pv = &v;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_19990(3, &v);
    list = (M702FLAKES **)v.data;
    list2 = list;
    fl = *list2;
    GXLoadTexObj(&fl->capA.tex, GX_TEXMAP0);
    GXLoadTexObj(&fl->capB.tex, GX_TEXMAP1);
    HuSprTexLoad(thisP->anim, 0, 2, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    GXSetTexCopySrc(0, 0, 0x280, 0x1E0);
    GXSetTexCopyDst(0x280, 0x1E0, GX_TF_RGB565, GX_FALSE);
    pd = (void ***)&thisP->buf.data;
    buf = (void **)*pd;
    buf2 = buf;
    GXCopyTex(buf2, GX_FALSE);
    GXPixModeSync();
    GXLoadTexObj(&thisP->tex, GX_TEXMAP3);
    if (v.data != 0) {
        del = v.data;
        OpDelete(del);
    }
}

/* Capture pass 2: three texgens; the third samples through a scale+scroll matrix (scroll = fade value at +0x48). */
void fn_1_9B78(M702CAPTURE *thisP, s32 unused)
{
    Mtx trans;
    Mtx scale;

    GXSetNumTexGens(3);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    PSMTXScale(scale, 0.8f, 0.6f, 1.0f);
    PSMTXTrans(trans, thisP->f48, thisP->f48, 0.0f);
    PSMTXConcat(scale, trans, trans);
    GXLoadTexMtxImm(trans, GX_TEXMTX0, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
}

/* Capture pass 5: no indirect stages. */
void fn_1_9EFC(M702CAPTURE *thisP)
{
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetTevDirect(GX_TEVSTAGE2);
    GXSetNumIndStages(0);
}

/* Capture pass 3: raster state for the full-screen quad. */
void fn_1_9F38(M702CAPTURE *thisP)
{
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 0xFF);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
}

/* Capture pass 4: three TEV stages. Stages 1 and 2 are indirect warps (offset matrix +-0.12) through the flake textures;
   stage 0 compares the sampled texture against a constant and writes the result to TEVREG1. */
void fn_1_9C64(M702CAPTURE *thisP)
{
    static const f32 warp[2][3] = { { 0.0f, -0.12f, 0.0f }, { 0.12f, 0.0f, 0.0f } };

    GXSetNumChans(0);
    GXSetIndTexMtx(GX_ITM_0, (void *)warp, 0);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD0, GX_TEXMAP0);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_2, GX_ITS_2);
    {
        static const GXColor kcolor = { 0, 0, 0, 100 };

        GXSetTevKColor(GX_KCOLOR0, kcolor);
    }
    {
        static const GXColor reg0 = { 2, 73, 255, 80 };

        GXSetTevColor(GX_TEVREG0, reg0);
    }
    GXSetNumTevStages(3);

    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0_A);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVREG1);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_TEXA, GX_CA_ZERO, GX_CA_KONST, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_COMP_RGB8_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVREG1);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);

    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD2, GX_TEXMAP2, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_A0, GX_CC_C0);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG2);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevIndWarp(GX_TEVSTAGE2, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);

    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP3, GX_COLOR_NULL);
    GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_TEXC, GX_CC_C2, GX_CC_C1, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A1);
    GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
}

extern GXVtxDescList lbl_1_rodata_80C[];
extern GXVtxAttrFmtList lbl_1_rodata_824[];

#pragma dont_inline off
/* Capture pass 6: full-screen unit quad (ortho 0..1) with texcoords. */
void fn_1_9FA8(M702CAPTURE *thisP)
{
    Mtx44 proj;
    Mtx ident;
    MtxPtr pm;

    C_MTXOrtho(proj, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f);
    GXSetProjection(proj, GX_ORTHOGRAPHIC);
    PSMTXIdentity(ident);
    pm = ident;
    GXLoadPosMtxImm(pm, 0);
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_80C);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_824);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(0.0f, 0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(1.0f, 0.0f, 0.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(1.0f, 1.0f, 0.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(0.0f, 1.0f, 0.0f);
    GXTexCoord2f32(0.0f, 1.0f);
}
#pragma dont_inline on

/* M702CAPTURE draw (vtbl lbl_1_data_354 slot 32): capture the screen, set up TEV/raster state, draw the warped quad. */
void fn_1_9A14(M702CAPTURE *thisP, s32 a1)
{
    fn_1_9A74(thisP);
    fn_1_9B78(thisP, a1);
    fn_1_9C64(thisP);
    fn_1_9F38(thisP);
    fn_1_9FA8(thisP);
    fn_1_9EFC(thisP);
}

extern GXVtxDescList lbl_1_rodata_494[];
extern GXVtxAttrFmtList lbl_1_rodata_4AC[];
extern s8 lbl_1_rodata_4E0[];
extern u8 lbl_1_rodata_520[];

/* GX state for the flake draw (indirect-free TEV: C0 * RASA, additive, alpha always). */
void fn_1_91C0(void *thisP)
{
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_C0, GX_CC_RASA, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 255);
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_494);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_4AC);
    GXSetArray(GX_VA_POS, lbl_1_rodata_4E0, 3);
    GXSetArray(GX_VA_CLR0, lbl_1_rodata_520, 2);
}

extern u8 lbl_1_rodata_540[];
extern GXVtxAttrFmtList lbl_1_rodata_560[];
extern s8 lbl_1_rodata_5A0[];
extern u8 lbl_1_rodata_620[];
extern u8 lbl_1_rodata_6A0[];
extern u8 lbl_1_rodata_6E0[];
extern u8 lbl_1_rodata_720[];
extern u8 lbl_1_rodata_780[];

/* Flake draw, per-flake pass: subtractive then additive tinted quad (display list at rodata_540). */
void fn_1_9320(void *unused, GXColor sub, GXColor add)
{
    GXSetTevColor(GX_TEVREG0, sub);
    GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
    GXCallDisplayList(lbl_1_rodata_540, 0x20);
    GXSetTevColor(GX_TEVREG0, add);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
    GXCallDisplayList(lbl_1_rodata_540, 0x20);
}

/* Flake draw, final pass: the centre ball and its ground disc at the effect centre (this->f38, f3C, f40), scaled by the ramp. */
void fn_1_940C(M702FLAKES *thisP, MtxPtr cam, MtxPtr tr)
{
    Mtx m;
    Mtx s;
    f32 scale;
    f32 yy;
    f32 ymax;
    f32 ratio;
    f32 f44;
    f32 y2;
    f32 y;

    ratio = (lbl_1_bss_EC + 2.0f * lbl_1_bss_E8) / lbl_1_bss_EC;
    f44 = thisP->f44;
    scale = ratio * f44;
    if (scale <= 0.0f) {
        return;
    }
    {
        yy = thisP->f3C;
        if (yy > 0.0f) {
            ymax = yy;
        } else {
            ymax = 0.0f;
        }
        y2 = ymax;
        y = y2;
        PSMTXTransApply(tr, m, thisP->f38, y, thisP->f40);
        PSMTXScale(s, scale, scale, scale);
        PSMTXConcat(m, s, m);
        PSMTXConcat(cam, m, m);
        GXLoadPosMtxImm(m, 0);
        GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_560);
        GXSetArray(GX_VA_POS, lbl_1_rodata_5A0, 3);
        GXSetArray(GX_VA_CLR0, lbl_1_rodata_620, 4);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_RASA, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, GX_FALSE, GX_TEVPREV);
        GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
        GXCallDisplayList(lbl_1_rodata_6A0, 0x40);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_NOOP);
        GXCallDisplayList(lbl_1_rodata_6E0, 0x40);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        GXCallDisplayList(lbl_1_rodata_720, 0x60);
        PSMTXRotRad(m, 'x', 1.5707964f);
        PSMTXScaleApply(m, m, scale, scale, scale);
        PSMTXTransApply(m, m, thisP->f38, 0.0f, thisP->f40);
        PSMTXConcat(cam, m, m);
        GXLoadPosMtxImm(m, 0);
        GXCallDisplayList(lbl_1_rodata_780, 0x60);
    }
}

#pragma dont_inline off
/* a * (1 - t) + b * t */
static f64 M702_Lerp(f64 a, f64 b, f64 t)
{
    return (1.0 - t) * a + t * b;
}

static s32 M702_LerpI(f64 a, f64 b, f64 t)
{
    return (1.0 - t) * a + t * b;
}

static f32 M702_Max0Sel(f32 x)
{
    return (x > 0.0f) ? x : 0.0f;
}

static f32 M702_Max0(f32 x)
{
    return M702_Max0Sel(x);
}

static void *M702_BufBegin(M702VEC *v)
{
    void **pd = &v->data;

    return *pd;
}

static f32 M702_Sq(f32 x)
{
    return x * x;
}

static f32 M702_SphereRadius(M702SPHERE *s)
{
    return s->radius;
}

static f32 M702_FlakeRadius(M702FLAKE *f)
{
    return f->f0C;
}

/* How far `dist` is past `radius`, as a 0..1 fraction of `band`. */
static f32 M702_Falloff(f32 dist, f32 radius, f32 band)
{
    if ((dist - radius) / band < 0.0f) {
        return 0.0f;
    } else if ((dist - radius) / band > 1.0f) {
        return 1.0f;
    } else {
        return (dist - radius) / band;
    }
}

#define M702_SAT01(x) ((x) < 0.0f ? 0.0f : (x) > 1.0f ? 1.0f : (x))

/* Tint of one flake: the direction from the effect centre to the flake (view space) picks the red/green of the
   subtractive (neg) and additive (pos) layers; the brightness falls off with the distance past the centre radius. */
void fn_1_7648(M702FLAKE *fl, MtxPtr cam, M702SPHERE *center, GXColor *neg, GXColor *pos)
{
    Vec v;
    f32 bright;

    PSVECSubtract(&fl->pos, &center->pos, &v);
    {
        const f32 radius = M702_FlakeRadius(fl) + M702_SphereRadius(center);
        const f32 band = 4.0f * M702_FlakeRadius(fl);

        bright = M702_LerpI(16.0, 48.0, M702_Falloff(M702_VecLen(&v), radius, band));
    }
    PSVECNormalize(&v, &v);
    PSMTXMultVecSR(cam, &v, &v);
    neg->r = (u8)(bright * M702_Max0(-v.x));
    neg->g = (u8)(bright * M702_Max0(-v.y));
    pos->r = (u8)(bright * M702_Max0(v.x));
    pos->g = (u8)(bright * M702_Max0(v.y));
}

/* M702FLAKES draw (vtbl lbl_1_data_378 slot 32): every flake as a lit quad (tint from the direction and distance to the
   effect centre), then the centre ball; finally the 320x240 result is copied into the two capture textures. */
void fn_1_8C44(M702FLAKES *thisP, MtxPtr cam)
{
    Mtx tr;
    Mtx s;
    Mtx m;
    GXColor cc;
    GXColor cb;
    M702FLAKE **it;
    M702FLAKE **end;
    M702FLAKE *fl;
    f32 size;

    fn_1_91C0(thisP);
    PSMTXTranspose(cam, tr);
    cc.b = 0;
    cc.a = 0;
    cb.b = 0xFF;
    cb.a = 0;
    it = (M702FLAKE **)M702_BufBegin(&thisP->flakes);
    end = (M702FLAKE **)M702_PtrEnd(&thisP->flakes);
    while (it != end) {
        fl = *it;
        size = 2.1f * M702_FlakeRadius(fl);
        PSMTXTransApply(tr, m, fl->pos.x, fl->pos.y, fl->pos.z);
        PSMTXScale(s, size, size, size);
        PSMTXConcat(m, s, m);
        PSMTXConcat(cam, m, m);
        GXLoadPosMtxImm(m, 0);
        fn_1_7648(*it, cam, (M702SPHERE *)&thisP->f38, &cc, &cb);
        fn_1_9320(thisP, cc, cb);
        it++;
    }
    fn_1_940C(thisP, cam, tr);
    GXSetTexCopySrc(0, 0, 0x140, 0xF0);
    GXSetTexCopyDst(0x140, 0xF0, (GXTexFmt)0x2B, GX_FALSE);
    GXCopyTex(M702_BufBegin(&thisP->capA.buf), GX_FALSE);
    GXPixModeSync();
    GXSetTexCopyDst(0x140, 0xF0, (GXTexFmt)0x2A, GX_FALSE);
    GXCopyTex(M702_BufBegin(&thisP->capB.buf), GX_FALSE);
    GXPixModeSync();
}
#pragma dont_inline on

/* Rebuilds the sphere list: one sphere (position, radius/3) for every character that is still in play. */
void fn_1_3AD0(M702VEC *vp)
{
    M702SPHERE s;
    s32 i;
    M702PCHR *c;
    M702PCHR **pe2;
    M702SPHERE **pd;
    s32 n2;
    s32 n;
    M702PCHR **pe;
    M702SPHERE *pos;
    f32 r;

    fn_1_69B0(vp);
    n = lbl_1_bss_B8[1];
    n2 = n;
    for (i = 0; i < n2; i++) {
        pe = (M702PCHR **)lbl_1_bss_B8[2] + i;
        pe2 = pe;
        c = *pe2;
        if (!c->flag48) {
            r = fn_1_20528((M702CHROBJ *)c) / 3.0f;
            s.pos = c->pos;
            s.radius = r;
            pd = (M702SPHERE **)&vp->data;
            pos = *pd + vp->count;
            fn_1_6308(vp, pos, 1, &s);
        }
    }
}

#pragma dont_inline off

#pragma cplusplus on
/* a * (1 - t) + b * t */
static f32 M702_LerpF(f32 a, f32 b, f64 t)
{
    return (1.0 - t) * a + t * b;
}

static f32 M702_SqR(const f32 &x)
{
    return x * x;
}
#pragma cplusplus reset

static f32 M702_RampValue(M702RAMP *r)
{
    return r->value;
}

/* M702FLAKES state machine (per frame, from the update fn_1_8168): 0 start the wind sound, 1 wait `frames`, 2 ease the
   centre ball up out of the floor and ramp the flake constants (bss_F0, bss_F4, ball scale f44), 3 done. */
#pragma cplusplus on
extern "C" void fn_1_8410(M702FLAKES *self)
{
    u8 done;
    f32 t;
    f32 lo;
    f32 hi;
    f32 k;
    f32 y;
    f32 maxScale;
    f32 ratio;
    f32 scale;
    f32 f0;
    f32 f4;

    switch (self->s18) {
    case 0:
        self->s34 = fn_1_B30C(0x4F5);
        self->s18 = 1;
        break;
    case 1:
        done = 0;
        if (self->frames > 0) {
            if (--self->frames == 0) {
                done = 1;
            }
        }
        if (done) {
            fn_1_69C(&self->ramp, 0.0f, 1.0f, SecToFrames(4));
            self->s18 = 2;
            fn_1_B334(self->s34);
            self->s34 = -1;
        }
        break;
    case 2:
        fn_1_578(&self->ramp);
        t = M702_RampValue(&self->ramp);
        lo = -lbl_1_bss_E0;
        hi = lbl_1_bss_E0 + lbl_1_bss_E4;
        k = (1.0 - cos(3.141592653589793 * t)) / 2.0;
        y = M702_LerpF(lo, hi, k);
        maxScale = lbl_1_bss_EC;
        ratio = M702_Max0(y) / hi;
        if (self->f3C <= 0.0f && y > 0.0f) {
            self->s34 = fn_1_B30C(0x4F6);
        }
        self->f3C = y;
        scale = M702_LerpF(0.0f, maxScale, ratio);
        self->f44 = scale;
        f0 = M702_Lerp(2.0, 1.0, t);
        lbl_1_bss_F0 = f0;
        f4 = M702_LerpF(lbl_1_bss_E0, M702_Meters(0.6f), M702_SqR(t * t));
        lbl_1_bss_F4 = f4;
        if (self->ramp.cur > self->ramp.total) {
            fn_1_B334(self->s34);
            self->s34 = -1;
            self->s18 = 3;
        }
        break;
    case 3:
        break;
    }
}
#pragma cplusplus reset
#pragma dont_inline on

/* M702FLAKES collision pass (once per update): sort the flakes by x, push every overlapping pair apart (sweep along x,
   then z and y overlap tests), push each flake out of the character spheres and the centre ball, then re-sort by z
   (the draw order). */
#pragma dont_inline off
/* Vector base constructor: empty. */
static void M702_VecCtor(M702VEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}

/* vector<M702SPHERE>(): hands itself to the base constructor. */
static void M702_SphereVecCtor(M702VEC *v)
{
    M702VEC *base = v;

    M702_VecCtor(base);
}

static u32 M702_VecSize(M702VEC *v)
{
    return v->count;
}

static M702SPHERE *M702_SphereAt(M702VEC *v, u32 i)
{
    return (M702SPHERE *)v->data + i;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_8818 {
/* C++ view of M702FLAKES (same layout). */
struct __flakes {
    /* 0x00 */ u8 base[0x38];
    /* 0x38 */ Vec center;
    /* 0x44 */ f32 f44;
    /* 0x48 */ __flake_vector flakes;
};
extern "C" void fn_1_8818(__flakes *self)
{
    M702VEC spheres;
    M702FLAKE **it;
    M702FLAKE **end;
    M702FLAKE **jt;
    M702FLAKE **jpos;
    M702FLAKE *a;
    M702FLAKE *b;
    f32 bxl;
    f32 axh;
    f32 bzh;
    f32 azl;
    f32 bzl;
    f32 azh;
    f32 byh;
    f32 ayl;
    f32 byl;
    f32 ayh;
    u32 k;

    fn_1_A950((f32 **)self->flakes.begin(), (f32 **)self->flakes.end(), (M702CMP)fn_1_8C2C);
    M702_SphereVecCtor(&spheres);
    fn_1_3AD0(&spheres);
    it = self->flakes.begin();
    end = self->flakes.end();
    while (it != end) {
        jpos = it;
        jt = it + 1;
        while (jt != end) {
            a = *jpos;
            b = *jt;
            bxl = b->pos.x - b->f0C;
            axh = a->pos.x + a->f0C;
            if (axh <= bxl) {
                break;
            }
            bzh = b->pos.z + b->f0C;
            azl = a->pos.z - a->f0C;
            if (azl < bzh) {
                bzl = b->pos.z - b->f0C;
                azh = a->pos.z + a->f0C;
                if (azh > bzl) {
                    byh = b->pos.y + b->f0C;
                    ayl = a->pos.y - a->f0C;
                    if (ayl < byh) {
                        byl = b->pos.y - b->f0C;
                        ayh = a->pos.y + a->f0C;
                        if (ayh > byl) {
                            fn_1_21734(&a->pos, &b->pos, 0.5f, 1.0f);
                        }
                    }
                }
            }
            jt++;
        }
        for (k = 0; k < M702_VecSize(&spheres); k++) {
            fn_1_21734(&(*it)->pos, &M702_SphereAt(&spheres, k)->pos, 1.0f, 1.0f);
        }
        fn_1_21734(&(*it)->pos, &self->center, 1.0f, 1.0f);
        it++;
    }
    fn_1_A950((f32 **)self->flakes.begin(), (f32 **)self->flakes.end(), (M702CMP)fn_1_8B5C);
    ::fn_1_6A0C(&spheres, 0);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

/* M702FLAKES update (vtbl lbl_1_data_378 slot 12): advance the state machine, then run the approach delegate
   (lbl_1_data_33C) on every flake with the centre ball as its target, resolve the collisions, then the fall delegate
   (lbl_1_data_348) the same way. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
/* mem_fun / bind2nd for a one-argument member function (MSL <functional>), in the shape of the std_views binder. */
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
template <class Result, class T, class Arg> class __mem_binder2nd {
public:
    mem_fun1_t<Result, T, Arg> op;
    Arg value;
    __mem_binder2nd(const mem_fun1_t<Result, T, Arg> &operation, const Arg second) : op(operation), value(second) {}
    Result operator()(T *const &first) const { return op(first, value); }
};
template <class Result, class T, class Arg>
inline __mem_binder2nd<Result, T, Arg> bind2nd(const mem_fun1_t<Result, T, Arg> &operation, Arg second)
{
    return __mem_binder2nd<Result, T, Arg>(operation, second);
}
/* C++ view of a flake for its per-frame member functions (lbl_1_data_33C, lbl_1_data_348). */
class M702FlakeV {
public:
    void step(Vec *target);
};
typedef void (M702FlakeV::*M702FLAKEFN)(Vec *);

namespace __fn_1_8168 {
extern "C" void fn_1_8168(M702FLAKES *self)
{
    fn_1_8410(self);
    for_each((M702FlakeV **)((__flake_vector *)&self->flakes)->begin(),
        (M702FlakeV **)((__flake_vector *)&self->flakes)->end(),
        bind2nd(mem_fun(*(M702FLAKEFN *)lbl_1_data_33C), (Vec *)&self->f38));
    fn_1_8818(self);
    for_each((M702FlakeV **)((__flake_vector *)&self->flakes)->begin(),
        (M702FlakeV **)((__flake_vector *)&self->flakes)->end(),
        bind2nd(mem_fun(*(M702FLAKEFN *)lbl_1_data_348), (Vec *)&self->f38));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

#pragma dont_inline reset
/* ---- r1p6 end ---- */

s32 fn_1_DAA4(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

SPRCACHE *fn_1_E16C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_E41C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void *fn_1_E87C(SPRCACHE *m)
{
    return &m->root;
}

SPRCACHE *fn_1_E884(SPRCACHE *m)
{
    return m;
}

void fn_1_E888(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma dont_inline off
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}
#pragma dont_inline reset
#define SPR_PAR(n) SprParentOf(n)
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

#pragma dont_inline off
/* Red-black insert fixup. */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_EA30 {
extern "C" void fn_1_EF38(__node_base *p, __node_base *&root);
extern "C" void fn_1_EE70(__node_base *p, __node_base *&root);
extern "C" void fn_1_EA30(__node_base *p, __node_base *root)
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
                    fn_1_EF38(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_EE70(p->parent->parent, root);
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
                    fn_1_EE70(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_EF38(p->parent->parent, root);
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

#pragma dont_inline off
/* Right rotation: the left child moves up. */
void fn_1_EE70(SPRNODE *x, SPRNODE **root)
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
void fn_1_EF38(SPRNODE *x, SPRNODE **root)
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
#pragma dont_inline on
#pragma dont_inline reset

GAMESHELL *fn_1_F000(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_100 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_F05C(void *a)
{
}

void fn_1_F060(SPRCACHE *m)
{
}

void fn_1_F064(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_F08C(SPRCACHE *m, SPRPAIR *p)
{
}

#pragma dont_inline on
void fn_1_F114(void)
{
    if (lbl_1_bss_108 == 0) {
        s32 size = lbl_1_rodata_248;
        void *mem;

        switch (lbl_1_rodata_24C) {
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
            lbl_1_bss_108 = fn_1_F60C(m2, size);
        }
    }
}

/* Delegate is-set test. */
asm s32 fn_1_F268(M702DELEGATE *m)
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

/* Delegate inequality test (returns 0 when adj, vidx and fn all match). C equivalent: return
 * !(a->adj == b->adj && a->vidx == b->vidx && a->fn == b->fn). */
asm u8 fn_1_F298(M702DELEGATE *a, M702DELEGATE *b)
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

asm void fn_1_F2D4(void)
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

asm void fn_1_F308(void)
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

asm void fn_1_F364(void)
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

M702DELEGATE *fn_1_F38C(s32 adj, M702DELEGATE *src, M702DELEGATE *dst)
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

    if (lbl_1_bss_108 == 0) {
        fn_1_F114();
    }
    p = fn_1_F7FC(lbl_1_bss_108, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_510, lbl_1_data_51C, 0x20);
    return p;
}

void OpDelete(void *ptr)
{
    lbl_1_bss_108 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_524, lbl_1_data_51C, 0x26);
    fn_1_F65C(lbl_1_bss_108, ptr);
}

void fn_1_F514(void *ptr)
{
    lbl_1_bss_108 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_524, lbl_1_data_51C, 0x26);
    fn_1_F65C(lbl_1_bss_108, ptr);
}
#pragma dont_inline reset

void *fn_1_F578(OPHEAP *h, HEAPBLK *blk, s32 size)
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

OPHEAP *fn_1_F60C(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_F784(h, (u8 *)h + 0xC, size);
    return h;
}

void fn_1_F65C(OPHEAP *h, void *p)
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
        fn_1_F740(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_F740(h, blk);
    }
}

void fn_1_F740(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_F784(OPHEAP *h, void *base0, s32 size)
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
void *fn_1_F7FC(OPHEAP *h, u32 n)
{
    s32 sz = ((n + 0x1F) & ~0x1F) + 0x20;
    n = sz;

    return fn_1_F578(h, fn_1_F864(h, n), n);
}
#pragma dont_inline reset

HEAPBLK *fn_1_F864(OPHEAP *h, s32 size)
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

void fn_1_FBD8(M702LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

void fn_1_FC44(M702LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_FCA0(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

#pragma dont_inline on
void fn_1_FD48(M702LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}
#pragma dont_inline reset

void fn_1_FD9C(M702LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_FE04(look, &d);
}

void fn_1_FE04(M702LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_FE58(void *p)
{
#define LK ((M702LOOK *)p)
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

void fn_1_FEEC(M702LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_10010(M702CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_10050(M702CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_10090(M702LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

#pragma dont_inline on
/* Single target version of fn_1_11FB4. */
f32 fn_1_10380(M702LOOK *look, void *b, void *target)
{
    M702SOLVE s;
    M702VEC list;
    M702VEC *lp = &list;
    M702VEC *lp2;
    M702SOLVE *sp;
    M702VEC *va;
    M702VEC *va2;
    M702VEC *vb;
    M702VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_1270(lp2, 1, (s32 *)&target);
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
    fn_1_105DC(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_11BE8(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}
#pragma dont_inline reset

/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_105DC(M702SOLVE *s, M702LOOK *look, void *b, M702VEC *arr)
{
    if (fn_1_1066C(s, look, arr) > 0) {
        fn_1_10834(s, b);
        fn_1_109D4(s);
        fn_1_10CAC(s);
        fn_1_10D80(s, b);
        fn_1_11090(s, look);
    }
}

/* Collects the sphere centers and radii into the solver and moves them into view space. */
extern f32 lbl_1_rodata_9C4;
s32 fn_1_1066C(M702SOLVE *s, M702LOOK *look, M702VEC *arr)
{
    f32 r;
    M702SPHERE **volatile ptmp;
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
    M702SPHERE *sp;
    M702SPHERE ***pd;
    M702SPHERE **pp;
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
    fn_1_11B8C(&s->a);
    s->b.count = 0;
    fn_1_11968(&s->a, cnt);
    fn_1_A56C(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M702SPHERE ***)&arr->data;
        ptmp = (M702SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_9C4) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_11374(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M702INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
static f32 M702_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M702_Min2(f32 a, f32 b)
{
    return M702_Min1(a, b);
}

static f32 M702_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M702_Max2(f32 a, f32 b)
{
    return M702_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_10834 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_9C8; /* one half */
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
extern "C" void fn_1_10834(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_9C8);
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
static void **M751_VecBegin(M702VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_109D4(M702SOLVE *s)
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
        if (dz < lbl_1_rodata_9C4) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M702_Min2(s->xmin, p->x - ex);
        s->xmax = M702_Max2(s->xmax, p->x + ex);
        s->ymax = M702_Max2(s->ymax, p->y + ey);
        s->ymin = M702_Min2(s->ymin, p->y - ey);
    }
}
#pragma optimization_level 0
#pragma optimization_level reset
/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_10CAC(M702SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M702_Max2(s->sx, s->sy);
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma dont_inline off
static f32 M702_Clamp01(f32 x)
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
void fn_1_10D80(M702SOLVE *s, void *b)
{
#define vp ((M702VPORT *)b)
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
        k = M702_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M702_Clamp01(vp->biasX);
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

/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_11090(M702SOLVE *s, M702LOOK *look)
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
void fn_1_11158(M702VPORT *v)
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

void fn_1_111EC(M702VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_9EC * v->fov, near, far, v->w / v->h);
}

void fn_1_11264(M702VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_9F0 * v->fov;
}

void *fn_1_112BC(M702VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_11BE8(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_1131C(M702VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_11BE8(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

static u32 VecAllocMaxV(M702VEC *vec)
{
    return 0x15555555;
}

static u32 VecMaxSize2V(M702VEC *vec)
{
    u32 r = VecAllocMaxV(vec);

    return r;
}

static u32 VecMaxSizeV(M702VEC *vec)
{
    return VecMaxSize2V(vec);
}

/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_11374 {
extern "C" char lbl_1_data_54D[];
extern "C" char lbl_1_data_567[];
extern "C" void fn_1_11374(__vector<__vec3, lbl_1_data_54D> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_567);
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
            __vector<__vec3, lbl_1_data_54D> temporary(self->allocator_ref());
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
namespace __fn_1_11968 {
extern "C" char lbl_1_data_54D[];
extern "C" char lbl_1_data_584[];
extern "C" void fn_1_11968(__vector<__vec3, lbl_1_data_54D> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_584);
        }
        __vector<__vec3, lbl_1_data_54D> temporary(self->allocator_ref());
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
namespace __fn_1_11B8C {
extern "C" void fn_1_11B8C(__vector<__vec3> *self)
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
namespace __fn_1_11BE8 {
extern "C" __vector<__vec3> *fn_1_11BE8(__vector<__vec3> *self, s16 flags)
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
void fn_1_11C8C(M702LOOK *look, M702POSE *pose)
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

void fn_1_11D2C(M702LOOK *look, M702POSE *pose)
{
    Mtx m;

    fn_1_FD48(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

void fn_1_11D90(M702LOOK *out, M702POSE *a, M702POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_A34 - t);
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

#pragma dont_inline on
void fn_1_121C4(M702CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_12274(thisP)) {
        m = (s16)(s32)((M702MODELREC *)thisP)->model;
        Hu3DCameraMotionOn(m, bit);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_12220(M702CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_12274(thisP)) {
        m = (s16)(s32)((M702MODELREC *)thisP)->model;
        Hu3DCameraMotionOff(m);
    }
}
#pragma dont_inline reset

s32 fn_1_12274(M702CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

f32 fn_1_122A8(M702CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_A3C;
    }
    return fn_1_1DE94((M702MODELREC *)thisP) / fn_1_1DF80((M702MODELREC *)thisP);
}

void fn_1_12320(M702CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_1E1C4((M702MODELREC *)thisP)) {
        fn_1_1CE78((M702MODELREC *)thisP, -1);
    }
}

asm void fn_1_12380(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_12320
}

asm void fn_1_12388(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_120A8
}

M702MODELREC *fn_1_12390(M702MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1CE78((M702MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_12474(M702VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_13518(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_124D4(M702VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_13518(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

M702MODELREC *fn_1_1252C(M702MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_1CE78((M702MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

M702CHAR *fn_1_1258C(M702CHAR *c)
{
    M702CHAR *self = c;
    M702VEC *m1;
    M702VEC *m2;

    self->model = -1;
    c->id = -1;
    m1 = &c->motions;
    m2 = m1;
    m2->unk0 = 0;
    m2->count = 0;
    m2->data = NULL;
    return c;
}

M702CHAR *fn_1_123E8(M702CHAR *c, s32 id, s32 arg)
{
    fn_1_1CC00((M702MODELREC *)c, id, arg);
    c->id = id;
    {
        M702VEC *m1 = &c->motions;
        M702VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
#pragma cplusplus on
namespace std {
namespace __fn_1_125E4 {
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
extern "C" void fn_1_12E68(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_13518(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_1CE78(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_125E4(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_12E68(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_13518(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_1CE78(self, -1);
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

void fn_1_126F8(M702CHAR *c, s16 del, s32 id)
{
    fn_1_1CE78((M702MODELREC *)c, del);
    c->id = id;
}

/* Creates the motion for every key of a list and records it in the character's motion vector. */
void fn_1_127CC(M702CHAR *c, u32 *keys, s32 n)
{
    u32 *p;
    u32 *end = keys + n;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        M702MOTENT *pos;
        M702MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M702MOTENT *)*pd + c->motions.count;
        fn_1_12EE0(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}

void fn_1_12884(M702CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_12CD4(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1CEF8((M702MODELREC *)c, resetBits);
        fn_1_1CEC0((M702MODELREC *)c, setBits);
    }
}

void fn_1_12954(void *model, s32 anim, f32 a, f32 b, s32 flags)
{
#define c ((M702CHAR *)model)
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
    mot = fn_1_12CD4(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

void fn_1_12A44(M702CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_12CD4(c, key), attr);
}

void fn_1_12A80(M702CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

f32 fn_1_12ABC(M702CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_A80;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_12B28(M702CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_12B5C(M702CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_12BA0(M702CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

#pragma dont_inline on
void fn_1_12BDC(M702CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M702MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_12CD4(c, key));
}
#pragma dont_inline off

void fn_1_12C30(M702CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_12C78(M702CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

u32 fn_1_12CC0(M702MOTENT *e, u32 key)
{
    return e->key == key;
}

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M702Bind_s {
    /* 0x0 */ u8 (*fn)(M702MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M702BIND;

/* Motion id for a key; creates and caches the char motion on first use. */
#pragma cplusplus on
namespace std {
namespace __fn_1_12CD4 {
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

extern "C" void fn_1_12EE0(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_12CC0(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_1144[];
extern "C" const char *lbl_1_data_E34[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_12EE0(this, end(), 1, value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_12CD4(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_12CC0), dataNum));
    if (record == last) {
        printf(lbl_1_data_1144, lbl_1_data_E34[u16(dataNum)]);
        createCharacterMotion(character, dataNum);
        return character->motions.back().second;
    }
    return s32(record->second);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_12E68(M702MOTENT *it, M702MOTENT *last, M702KILLFN *f)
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
static u32 MotVec_MaxC(M702VEC *v)
{
    return 0x1FFFFFFF;
}
static u32 MotVec_MaxB(M702VEC *v)
{
    return MotVec_MaxC(v);
}
static u32 MotVec_Max(M702VEC *v)
{
    return MotVec_MaxB(v);
}
static s32 MotVec_Cap(M702VEC *v)
{
    return v->unk0;
}
static M702MOTENT *MotVec_End(M702VEC *v)
{
    M702MOTENT **pd = (M702MOTENT **)&v->data;
    return *pd + v->count;
}
static void *M702_PlNew(void *p)
{
    return p;
}
static M702MOTENT *M702_MotCtor(M702MOTENT *t, M702MOTENT *val)
{
    t->key = val->key;
    t->mot = val->mot;
    return t;
}
static M702MOTENT *M702_MotCtor2(M702MOTENT *t, M702MOTENT *val)
{
    return M702_MotCtor(t, val);
}
static M702MOTENT *M702_MotCons(void *p, M702MOTENT *val)
{
    M702MOTENT *q = M702_PlNew(p);
    if (q != 0) {
        q = M702_MotCtor2(q, val);
    }
    return q;
}

/* vector<M702MOTENT>::insert(pos, n, val) */
/* MATCH HACK: volatile temp chain ported from m708 fn_1_10338 (every inlined MSL accessor keeps its stack slot). */
#define M702_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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

void fn_1_12EE0(M702VEC *v, M702MOTENT *volatile pos, u32 n, M702MOTENT *val)
{
    M702MOTENT *val2;
    M702MOTENT *end;
    M702MOTENT *p;
    M702MOTENT *p1;
    M702MOTENT *q1;
    M702MOTENT *q2;
    M702MOTENT *pf;
    M702MOTENT *r19;
    M702MOTENT *r18;
    M702MOTENT *r17;
    M702MOTENT *q;
    M702VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M702MOTENT *volatile pe;
    volatile u32 newCount;
    M702MOTENT *volatile oldEnd;
    volatile u32 kk;
    M702VEC *volatile vp;
    M702VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M702MOTENT *volatile bs;
    M702MOTENT *volatile bd;


    M702MOTENT *volatile rl1;
    M702MOTENT *volatile rl2;
    M702MOTENT *volatile rl3;
    void *volatile dl;
    M702MOTENT *volatile t_c0;
    M702MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M702VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M702VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M702MOTENT *volatile t_90;
    M702MOTENT *volatile t_8c;
    M702MOTENT *volatile t_88;
    M702MOTENT *volatile t_84;
    M702MOTENT *volatile t_80;
    M702MOTENT *volatile t_7c;
    M702MOTENT *volatile t_78;
    M702MOTENT *volatile t_74;
    M702MOTENT *volatile t_70;
    M702MOTENT *volatile t_6c;
    M702MOTENT *volatile t_68;
    M702MOTENT *volatile t_64;
    M702MOTENT *volatile t_60;
    M702VEC *volatile t_5c;
    M702VEC *volatile t_58;
    M702VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M702MOTENT *volatile t_44;
    void **volatile t_40;
    M702MOTENT *volatile t_3c;
    M702MOTENT *volatile t_38;
    M702MOTENT *volatile t_34;
    M702MOTENT *volatile t_30;
    M702MOTENT *volatile t_2c;
    M702MOTENT *volatile t_28;
    M702MOTENT *volatile t_24;
    M702MOTENT *volatile t_20;
    M702MOTENT *volatile t_1c;
    M702MOTENT *volatile t_18;
    M702MOTENT *volatile t_14;
    M702MOTENT *volatile t_10;
    M702MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_116C);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M702MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M702_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M702_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M702_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_1189);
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
        t_3c = (M702MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M702_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M702_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M702_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_135A4(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#pragma dont_inline reset

/* vector<M702MOTENT> dtor shape: clear, free the buffer, free the object. */
M702VEC *fn_1_13518(M702VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_135A4(v);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_135A4 {
extern "C" void fn_1_135A4(__vector<__words<2> > *self)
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

void fn_1_13600(void)
{
}

void fn_1_13604(void)
{
}

#pragma dont_inline on
void *fn_1_13608(void *p)
{
#define P ((M702LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_FE58(p);
    return p;
#undef P
}
#pragma dont_inline reset

void fn_1_1366C(void *p, s32 a, s32 b)
{
}

void fn_1_13670(M702LOOK *dst, M702LOOK *src)
{
    M702LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

void *fn_1_13788(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_17CD8(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_137F0(M702VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_17CD8(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_13850(M702VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_17CD8(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma cplusplus on
class M702FunctorV {
public:
    virtual ~M702FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" s32 fn_1_141CC(M702FUNCTOR *volatile f, void *volatile arg) // MATCH HACK
{
    ((M702FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

void fn_1_14488(void *p)
{
    *(void **)p = &lbl_1_data_11F0;
    *(void **)p = &lbl_1_data_11E0;
}

void (*M720AnimVec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_14590(void *f, s32 key)
{
    M702EVHUB *hub;
    M702EVHUB *tmp = lbl_1_bss_118;

    hub = tmp;
    fn_1_139F8(&hub->map, key, (M702FUNCTOR *)f);
}

SPRCACHE *fn_1_14BDC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1582C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void *fn_1_15680(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_15688(void *a)
{
    return a;
}

void *fn_1_1568C(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_15694(void *m)
{
    return m;
}

void fn_1_157EC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

void fn_1_15ECC(FNSET *s, u8 *a, u8 *b)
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

void fn_1_16970(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_1699C(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_169C8(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

void fn_1_169F8(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

EVPAIR *fn_1_17928(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_15DC8(dst, set);
    return self;
}

GAMESHELL *fn_1_17A04(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_11C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_17A60(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_11F0;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

f32 fn_1_17AB8(f32 x)
{
    return lbl_1_rodata_B20 * x;
}

void fn_1_17AD0(void *a)
{
}

void fn_1_17AD4(void *a)
{
}

void *fn_1_17AD8(void *p)
{
    return p;
}

void fn_1_17ADC(void *p)
{
}

void fn_1_17AE0(void *p)
{
}

void fn_1_17AE4(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_17B0C(void *m, void *pair)
{
}

void fn_1_17B10(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_17B38(void *alloc, void *elem)
{
    fn_1_13BA4(elem, -1);
}

void fn_1_17B64(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_17BB8(p, srcv);
    }
}

EVPAIR *fn_1_17BB8(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_17C04(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_17C04(FNSET *dst, FNSET *src)
{
    fn_1_15DC8(dst, src);
    return dst;
}

void fn_1_17C40(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_17C74(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1219);
        fn_800F6464();
    }
    return p;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_17D64 {
extern "C" void fn_1_17D64(__vector<__words<4> > *self)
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

void *fn_1_18D00(s32 size, void *p)
{
    return p;
}

void fn_1_18D08(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

/* Base object ctor: list node, vtable (data_1270), type; registers itself under its type. */
void *fn_1_18D44(M702OBJ *thisP, s32 type)
{
    M702OBJ *base = thisP;
    M702REG *tmp;
    M702REG *reg;

    fn_1_1B3E4((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_1270;
    thisP->type = type;
    tmp = lbl_1_bss_64;
    reg = tmp;
    fn_1_191C8(reg, thisP);
    return thisP;
}

void *fn_1_18E20(void *obj, s16 del)
{
    if (obj != 0) {
        ((M702OBJ *)obj)->vtbl = (void **)lbl_1_data_1270;
        if (obj != 0) {
            fn_1_1B3F0((LNODE *)((LNODE *)obj), 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

/* Registry destructor: destroys every object list of the type map, then the three maps. */
#pragma cplusplus on
namespace std {
namespace __fn_1_18F9C {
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
extern "C" GameObjectManager *lbl_1_bss_64;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_64;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_14E00(const __node_base *&position);
extern "C" void fn_1_1B3F0(Node *self, s16 mode);
extern "C" void fn_1_1A6C0(__hook_map *self, void *node);
extern "C" void fn_1_1A0C0(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_18F9C(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_14E00(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1B3F0(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1A6C0(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1A6C0(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1A0C0(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_64 = 0;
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

/* Defined after its caller 18F9C so the call stays a bl (the original is out of line). */
#pragma dont_inline off
#define IT ((FNNODE **)itp)
/* Tree iterator ++ (works for both node types). */
void fn_1_14E00(void *itp)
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
#undef IT
#pragma dont_inline reset

/* Frees a subtree of the event map (post order). */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1582C((SPRCACHE *)s, (SPRNODE *)(c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1582C((SPRCACHE *)s, (SPRNODE *)(c)->right); \
    } \
    fn_1_17B0C(fn_1_15688(s), &(c)->key); \
    fn_1_17AE4(fn_1_15680((SPRCACHE *)s), (c), 1);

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
    fn_1_15688(s); \
    (void)(b); \
    fn_1_15680((SPRCACHE *)s); \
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
    fn_1_17AD4(s); \
    (void)(a); \
    fn_1_17AD0(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_14EB8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_14EB8(m, (c)->right); \
    } \
    fn_1_17B38(fn_1_15694(m), &(c)->pair); \
    fn_1_17B10(fn_1_1568C((SPRCACHE *)m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_15694(m); \
    fn_1_13BA4(&(b)->pair, -1); \
    fn_1_1568C((SPRCACHE *)m); \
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
    fn_1_17AE0(m); \
    if (&(a)->pair != 0) { \
        fn_1_17980((SPRCACHE *)&(a)->pair.set, -1); \
    } \
    fn_1_17ADC(&m->root); \
    OpDelete(a);

#pragma dont_inline on
#define s (&n->pair.set)
void fn_1_14EB8(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_17AD8(&(&n->pair.set)->root);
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
#pragma dont_inline reset

typedef struct M751RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

/* Registers an object in the list of its type, creating the list on first use. */
void fn_1_191C8(M702REG *reg, M702OBJ *obj)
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
    fn_1_19C3C((SPRNODE **)&found.n, (SPRCACHE *)&reg->types, &key);
    it = found;
    e1 = (REGNODE **)&reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_1B3E4((LNODE *)h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1A52C(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_1B4A8((LNODE *)obj, lst);
}

#pragma cplusplus on
class M702ObjV {
public:
    void *link[2];
    virtual ~M702ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void fn_1_192B0(void *volatile obj) // MATCH HACK
{
    ((M702ObjV *)obj)->update();
}
#pragma cplusplus off

SPRCACHE *fn_1_19AC0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1A6C0(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_19BC0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1A0C0(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Per-frame engine tick: calls the registry's per-type handler (fn_1_192E4) for every registered type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
/* bind1st for a one-argument member function (MSL <functional>): calls (value->*op)(argument). */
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
extern "C" void fn_1_14E00(const __node_base *&position); /* tree iterator increment */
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
        fn_1_14E00(position);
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
extern "C" GameObjectManager *lbl_1_bss_64;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_64;
}
typedef void (GameObjectManager::*GroupFn)(__group_entry &);
extern "C" s32 lbl_1_data_1280[3];

/* Per-frame engine tick: calls the manager's per-group update (lbl_1_data_1280 = fn_1_192E4) for every group. */
extern "C" void EngineUpdateB(void)
{
    GameObjectManager *manager = GameObjectManager::instance();

    for_each(manager->groups.begin(), manager->groups.end(),
        bind1st(mem_fun(*(GroupFn *)lbl_1_data_1280), manager));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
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
#pragma dont_inline reset

/* Sets (fn != 0) or clears the post hook of a type. */
#pragma cplusplus on
namespace std {
namespace __fn_1_19708 {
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
extern "C" __iterator fn_1_19FB4(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_19D48(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_19E70(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1AB2C(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1AB2C(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_19FB4(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_19D48(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_64;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_64;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_19708(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_19E70(&manager->postUpdate, category);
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

/* Copies the objects registered under `key` into the vector `out`. */
#pragma dont_inline on
void fn_1_19990(s32 key, M702INTVEC *out)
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
    M702REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M702REG *reg;
    M702REG *r23;
    REGNODE *e2;
    M702REG *tmp;
    M702REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_64;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_19C3C((SPRNODE * *)(&found), (SPRCACHE *)(&reg->types), &keyc);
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

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). Returns out. */
#pragma cplusplus on
namespace std {
namespace __fn_1_19C3C {
extern "C" __iterator fn_1_19C3C(__int_map *self, const s32 &key)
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
/* The tree erase is a recursive template. Each instantiation uses its own (empty) allocator
 * helper functions: ID = identity, DESTROY = pair destructor, ROOT = &root, DEALLOC(alloc, p, n),
 * FREE4/FREE0 = empty node-free hooks. */
/* MATCH HACK */
#define SPR_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     if ((c)->left != 0) {         NAME(m, (c)->left);     }     if ((c)->right != 0) {         NAME(m, (c)->right);     }     DESTROY(ID(m), &(c)->pair);     DEALLOC(ROOT(m), (c), 1);

#define SPR_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b) (b); (b);     if ((b)->left != 0) {         SPRNODE *c = (b)->left;         SPR_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     if ((b)->right != 0) {         SPRNODE *c = (b)->right;         SPR_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     ID(m);     ROOT(m);     OpDelete(b);

#define SPR_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a) (a); (a); (a);     if ((a)->left != 0) {         SPRNODE *b = (a)->left;         SPR_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     if ((a)->right != 0) {         SPRNODE *b = (a)->right;         SPR_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     FREE4(m);     FREE0(&m->root);     OpDelete(a);

#define SPR_ERASE(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0)     void NAME(SPRCACHE *m, SPRNODE *volatile n)     {         if (n->left != 0) {             SPRNODE *a = n->left;             SPR_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         if (n->right != 0) {             SPRNODE *a = n->right;             SPR_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         (void)n;     OpDelete(n);     }

/* Frees a subtree (post order). The caller checks for null. */
SPR_ERASE(fn_1_1A0C0, fn_1_1A528, fn_1_1B2A8, fn_1_1A520, fn_1_1B280, fn_1_1B274, fn_1_1B270)
#pragma dont_inline reset

void *fn_1_1A520(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_1A528(void *a)
{
    return a;
}

#pragma dont_inline off
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

static u8 RegLessRV(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile keep = self;

    return *a < *b;
}

static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
#pragma dont_inline reset

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_19D48 {
extern "C" __int_map::node *fn_1_1AE28(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_19D48(__int_map *self, const s32 &key)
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
        return fn_1_1AE28(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

static u8 RegLess(u8 *self, s32 a, s32 b)
{
    u8 *volatile keep = self;

    return a < b;
}


/* Removes the entry for `key` from a registry map; returns whether it existed. */

u8 fn_1_19E70(REGMAP *m, s32 *key)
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
    fn_1_1AF90(m, &pit->n);
    return 1;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_19FB4 {
extern "C" __iterator fn_1_19FB4(__int_map *self, const s32 &key)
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

/* map<s32, T>::insert(pair): finds the slot, links a node when the key is new. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A52C {
extern "C" const bool lbl_1_data_128E;
extern "C" const bool lbl_1_data_128F;
extern "C" __int_map::node *fn_1_1ACC0(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1A52C(__int_map *self, const __int_pair &value)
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
        p = fn_1_1ACC0(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_128E);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_128F);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* map<s32, T>::insert(pair) for the pre-hook map. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1AB2C {
extern "C" const bool lbl_1_data_128C;
extern "C" const bool lbl_1_data_128D;
extern "C" __int_map::node *fn_1_1AE28(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1AB2C(__int_map *self, const __int_pair &value)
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
        p = fn_1_1AE28(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_128C);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_128D);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Creates a tree node for `pair` (0x14 bytes), links it under `parent` and rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1AE28 {
extern "C" char lbl_1_data_12AD[];
extern "C" void fn_1_EA30(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_12C7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_12AD> __map_lbl_1_data_12AD;
extern "C" __map_lbl_1_data_12AD::node *fn_1_1AE28(__map_lbl_1_data_12AD *self, __map_lbl_1_data_12AD::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_12C7);
    }
    __map_lbl_1_data_12AD::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_EA30(added, self->root());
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
namespace __fn_1_1AF90 {
extern "C" void fn_1_16B48(__node_base *removed, __node_base *root);
extern "C" void fn_1_1AF90(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_16B48(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_1A680(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
SPR_ERASE(fn_1_1A6C0, fn_1_1AB28, fn_1_1B2D4, fn_1_1AB20, fn_1_1B2AC, fn_1_1B27C, fn_1_1B278)
#pragma dont_inline reset

void *fn_1_1AB20(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_1AB28(void *a)
{
    return a;
}

void fn_1_1AC80(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1ACC0 {
extern "C" char lbl_1_data_12AD[];
extern "C" void fn_1_EA30(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_12C7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_12AD> __map_lbl_1_data_12AD;
extern "C" __map_lbl_1_data_12AD::node *fn_1_1ACC0(__map_lbl_1_data_12AD *self, __map_lbl_1_data_12AD::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_12C7);
    }
    __map_lbl_1_data_12AD::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_EA30(added, self->root());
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

GAMESHELL *fn_1_1B0CC(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_64 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1B270(void *a)
{
}

void fn_1_1B274(void *a)
{
}

void fn_1_1B278(void *a)
{
}

void fn_1_1B27C(void *a)
{
}

void fn_1_1B280(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1B2A8(void *alloc, void *p)
{
}

void fn_1_1B2AC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_1B2D4(void *alloc, void *p)
{
}

void *fn_1_1B2D8(M702HOOK *thisP)
{

    fn_1_1CAF8((M702MODELREC *)thisP, fn_1_1B3A0);
    thisP->vtbl = lbl_1_data_12E8;
    fn_1_1D400((M702MODELREC *)thisP, thisP);
    return thisP;
}

void *fn_1_1B32C(M702HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_12E8;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_1CE78((M702MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B3A0 {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_1B3A0(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1B3E4(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

void *fn_1_1B3F0(LNODE *n, s16 del)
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

void fn_1_1B454(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

void fn_1_1B478(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

void fn_1_1B4A8(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}
#pragma dont_inline reset

#pragma dont_inline on
LSN *fn_1_1BCC0(LSN *a)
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

/* Shell destructor: outside battle minigames, every winner slot gets the base coin bonus (10) unless flag 0x10010 is set. */
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (GAMESHELLVTBL *)lbl_1_data_12F8;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *s = lbl_1_bss_68;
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
            lbl_1_bss_68 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
extern "C" void GameShell_StartActor(GAMESHELL *volatile shell) // MATCH HACK
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus off

void fn_1_1C038(void)
{
    lbl_1_bss_12D = 1;
}

void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (lbl_1_bss_12D == 0) {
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

void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_68;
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

    s = lbl_1_bss_68;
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
    GAMESHELL *s = lbl_1_bss_68;
    GAMESHELL *s2 = s;
    GAMESHELL *shell = s2;

    shell->mesId = GMesCreate(2, 0);
}

void GameShell_MesFinish(void)
{
    GAMESHELL *s = lbl_1_bss_68;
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
    GAMESHELL *s = lbl_1_bss_68;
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

void WipeFadeIn(void)
{
    WipeCreate(1, 5, 60);
}

void WipeFadeOut(void)
{
    WipeCreate(2, 0, 60);
}

void GameShell_ShowResult(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = lbl_1_bss_68;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_124;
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

void GameShell_Finish(void)
{
    lbl_1_bss_12C = 1;
    omSysExitReq = 1;
}

void fn_1_1C758(void)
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

GAMESHELL *fn_1_1C81C(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_68 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1C8F8(void)
{
}

void fn_1_1C8FC(M702MODELREC *thisP)
{
    if (lbl_1_bss_130 != 0) {
        fn_1_1CEC0(thisP, 0x4000);
    }
    if (lbl_1_bss_131 != 0) {
        fn_1_1CEC0(thisP, 0x40000040);
        fn_1_1CEC0(thisP, 0x40000001);
    }
}

M702MODELREC *fn_1_1CA14(M702MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_1CA58(thisP, dataNum);
    return thisP;
}

void fn_1_1CA58(M702MODELREC *thisP, s32 dataNum)
{
    fn_1_1CE78(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1C8FC(thisP);
}

void *fn_1_1CAF8(M702MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_1C8FC(thisP);
    return thisP;
}

s32 fn_1_1CB94(s32 n)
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

M702MODELREC *fn_1_1CC00(M702MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_1CB94(kind));

    thisP->model = id;
    fn_1_1C8FC(thisP);
    return thisP;
}

s16 fn_1_1CE78(M702MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

#pragma dont_inline on
void fn_1_1CEC0(M702MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}
#pragma dont_inline reset

void fn_1_1CEF8(M702MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

u32 fn_1_1CF30(M702MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

void fn_1_1CF64(M702MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_1CFE0(M702MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_1D028(M702MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_1D070(M702MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_1D0B8(M702MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

void fn_1_1D100(M702MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_1D150(M702MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_1D18C(M702MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_1D1D4(M702MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_1D21C(M702MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_1D254(M702MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_1D28C(M702MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_1D2C4(M702MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_1D310(M702MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

s32 fn_1_1D378(M702MODELREC *thisP, u8 dynamicF)
{

    return Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

void fn_1_1D3BC(M702MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_1D400(M702MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_1D420(M702MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_1D440(M702MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_1D4A8(M702MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M702NODE *fn_1_1D4EC(M702MODELREC *thisP, const char *name)
{
    M702NODE *obj = (M702NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

void fn_1_1D918(M702MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

void fn_1_1D948(M702MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_1D9AC(M702MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_1DA10(M702MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_1DA40(M702MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_1DA70(M702MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_1DAA8(M702MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_1DAD8(M702MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

void fn_1_1DB3C(M702MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_1DB9C(M702MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

Vec *fn_1_1DD24(M702MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_1DD74(M702MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

void fn_1_1DDAC(M702MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

void fn_1_1DDE4(M702MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

void fn_1_1DE1C(M702MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_1DF18(M702MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_1DF4C(M702MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_1DF80(M702MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_1DFB4(M702MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_1DFE8(M702MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

void fn_1_1E01C(M702MODELREC *thisP, f32 speed, u8 inFrames)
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

u8 fn_1_1E1C4(M702MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

u8 fn_1_1E354(M702MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_1E398(M702MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void fn_1_1E3C8(M702MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_1E3F8(M702MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_1E438(M702MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_1E478(M702MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

void fn_1_1E4A8(M702MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

void fn_1_1E4FC(void)
{
    lbl_1_bss_130 = 1;
}

void fn_1_1E510(void)
{
    lbl_1_bss_131 = 1;
}

void fn_1_1E5B4(M702MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

#pragma dont_inline off
u32 fn_1_1E7EC(M702MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C88[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C88[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_C88[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

f32 fn_1_1EB10(M702MT *r)
{
    return fn_1_1E7EC(r) * 2.3283064e-10f;
}

f64 fn_1_1F06C(M702MT *r)
{
    u32 a = fn_1_1E7EC(r) >> 5;
    u32 b = fn_1_1E7EC(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

#pragma dont_inline on
void *fn_1_1F5B4(void *p, s32 slot, s32 arg)
{
    fn_1_1F674(CHROBJ, slot);
    fn_1_123E8(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1F61C(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_125E4(&CHROBJ->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

void fn_1_1F674(M702CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

s32 fn_1_1F67C(void *p)
{
    return (u8)fn_1_1F71C(p) ? -1 : GwPlayerConf[CHROBJ->slot].padNo;
}

s32 fn_1_1F6E4(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}

s16 fn_1_1F700(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}

s32 fn_1_1F71C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

s32 fn_1_1F748(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}

/* Rumble request (type 0..2) for player *self, only when rumble is enabled. */
#pragma dont_inline on
void fn_1_1F764(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_1360 != 0) {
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

u32 fn_1_1FBBC(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0 : HuPadBtnDown[pad];
}

f32 fn_1_1FD1C(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0.0f : HuPadStkXf[pad];
}

f32 fn_1_1FDE4(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0.0f : HuPadStkYf[pad];
}

f32 fn_1_20528(M702CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

void fn_1_20578(u8 v)
{
    lbl_1_data_1360 = v;
}

#pragma dont_inline on
void RandSeed(u32 seed)
{
    fn_1_1E5B4(&lbl_1_bss_138, seed);
}
#pragma dont_inline reset

s32 fn_1_20AE8(void)
{
    return fn_1_1E978(&lbl_1_bss_138);
}

s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_1E978(&lbl_1_bss_138) % n;
    }
    return r;
}

f32 fn_1_20B6C(void)
{
    return fn_1_1F3E4(&lbl_1_bss_138);
}

f32 fn_1_20B94(f32 scale)
{
    return scale * fn_1_1F06C(&lbl_1_bss_138);
}

#pragma dont_inline on
f32 fn_1_20BCC(f32 a, f32 b)
{
    return a + (b - a) * fn_1_1EB10(&lbl_1_bss_138);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_20C1C(void)
{
    fn_1_1E5B4(&lbl_1_bss_138, 5489);
}
#pragma dont_inline reset

/* Hand-written small functions (no twin in m784DLL). */
void fn_1_27B8(M702LIST *list)
{
    M702LISTNODE *node;
    M702LISTNODE *self;

    list->count = 0;
    node = &list->head;
    self = node;
    self->next = self;
    self->prev = self;
}

M702PCHR *fn_1_3BC8(s32 index)
{
    M702PCHR **p = ((M702PCHR ***)lbl_1_bss_B8)[2] + index;
    M702PCHR **q = p;

    return *q;
}

s32 fn_1_8B5C(M702FKEY *a, M702FKEY *b)
{
    return a->key < b->key;
}

s32 fn_1_8C2C(f32 *a, f32 *b)
{
    return *a < *b;
}

void fn_1_F1E0(s32 a, s32 b, M702PNODE *node)
{
    node->next = ((M702PNODE **)lbl_1_bss_110)[0];
    node->b = b;
    node->a = a;
    ((M702PNODE **)lbl_1_bss_110)[0] = node;
}

/* ---- r1p7 begin ---- */
/* Static initializer: arena constants. */
void fn_1_A6A0(void)
{
    lbl_1_bss_D8 = 3600;
    lbl_1_bss_DC = 0.27240694f;
    *(f32 *)&lbl_1_bss_E0 = 500.0f;
    lbl_1_bss_E4 = 180.0f;
    lbl_1_bss_E8 = 15.0f;
    lbl_1_bss_EC = lbl_1_bss_E0 - lbl_1_bss_E8;
}

/* vector begin()/end(). */
#pragma dont_inline off
static void **M702Vec_Begin(M702VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd;
}

static void M702Vec_Free(M702VEC *v)
{
    if (v != 0) {
        if (v != 0) {
            void ***qq;
            void **dd;
            void **const *pp = (void **const *)&v->data;

            if (*pp != 0) {
                qq = (void ***)&v->data;
                dd = *qq;
                OpDelete(dd);
            }
        }
    }
}

static void **M702Vec_End(M702VEC *v)
{
    void ***pd = (void ***)&v->data;

    return *pd + v->count;
}

/* Vector of owned pointers: delete every element, then the buffer, then the vector itself. */
M702VEC *fn_1_A75C(M702VEC *v, s16 del)
{
    void **p;

    if (v != 0) {
        for (p = M702Vec_Begin(v); p != M702Vec_End(v);) {
            OpDelete(*p++);
        }
        v->count = 0;
        if (v != 0) {
            M702Vec_Free(v);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
M702INTVEC *fn_1_A830(M702INTVEC *thisP, s16 del)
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

M702INTVEC *fn_1_A8C4(M702INTVEC *thisP, s16 del)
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

/* Sprite cache: lazily creates the map. */
void fn_1_DADC(void)
{
    SPRCACHE *p;
    SPRCACHE *n;
    SPRCACHE *r;
    SPRCACHE *q;
    SPRCACHE *m;
    u8 t1;
    u8 t0;

    m = lbl_1_bss_100;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            p = n;
            lbl_1_bss_100 = p;
            q = p;
            fn_1_E888(q, &t0, &t1);
            r = p;
            n = r;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_DB5C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_E41C(m, *q);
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
void fn_1_DBE0(void)
{
    SPRCACHE *t = lbl_1_bss_100;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_E41C(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_100 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline on

/* Same erase template, but the pair destructor takes the (identity) result of ID(m) as its first argument. */
#define SPRX_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     if ((c)->left != 0) {         NAME(m, (c)->left);     }     if ((c)->right != 0) {         NAME(m, (c)->right);     }     DESTROY(ID(m), &(c)->pair);     DEALLOC(ROOT(m), (c), 1);
#define SPRX_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b) (b); (b);     if ((b)->left != 0) {         SPRNODE *c = (b)->left;         SPRX_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     if ((b)->right != 0) {         SPRNODE *c = (b)->right;         SPRX_ERASE3(NAME, ID, DESTROY, ROOT, DEALLOC, c)     }     ID(m);     ROOT(m);     OpDelete(b);
#define SPRX_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a) (a); (a); (a);     if ((a)->left != 0) {         SPRNODE *b = (a)->left;         SPRX_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     if ((a)->right != 0) {         SPRNODE *b = (a)->right;         SPRX_ERASE2(NAME, ID, DESTROY, ROOT, DEALLOC, b)     }     FREE4(m);     FREE0(&m->root);     OpDelete(a);
#define SPRX_ERASE(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0)     void NAME(SPRCACHE *m, SPRNODE *volatile n)     {         if (n->left != 0) {             SPRNODE *a = n->left;             SPRX_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         if (n->right != 0) {             SPRNODE *a = n->right;             SPRX_ERASE1(NAME, ID, DESTROY, ROOT, DEALLOC, FREE4, FREE0, a)         }         (void)n;     OpDelete(n);     }
/* Frees a subtree (post order). The caller checks for null. */
SPRX_ERASE(fn_1_E41C, fn_1_E884, fn_1_F08C, fn_1_E87C, fn_1_F064, fn_1_F060, fn_1_F05C)
#pragma dont_inline reset
/* ---- r1p7 end ---- */

/* ---- r1p8 begin ---- */

#pragma dont_inline off
static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
#pragma dont_inline off
ANIMDATA *fn_1_DC7C(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_100;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_E310(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(REGPAIR *)fn_1_E1E8((SPRCACHE *)((REGMAP *)m), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}
#pragma dont_inline on
#pragma dont_inline on
void fn_1_DD3C(void)
{
    SPRCACHE *p;
    SPRCACHE *n;
    SPRCACHE *r;
    SPRCACHE *q;
    SPRCACHE *m;
    u8 t1;
    u8 t0;

    m = lbl_1_bss_100;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            p = n;
            lbl_1_bss_100 = p;
            q = p;
            fn_1_E888(q, &t0, &t1);
            r = p;
            n = r;
        }
    }
}

#pragma dont_inline off
void fn_1_DDBC(void)
{
    SPRCACHE *t = lbl_1_bss_100;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_E41C(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_100 = NULL;
        }
        OpDelete(m);
    }
}
#pragma dont_inline on
/* Preloads a list of sprite data numbers. */
#pragma dont_inline off
typedef struct M783TIter_s {
    SPRNODE *n;
} M702TIT;

void fn_1_DE58(s32 *ids, s32 count)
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
        a = lbl_1_bss_100;
        b = a;
        m = b;
        m2 = m;
        fn_1_E310(&it.n, m2, &k);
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
            vp = &fn_1_E1E8(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}
#pragma dont_inline on

#pragma dont_inline off
ANIMDATA *fn_1_DF48(s32 id)
{
    M702TIT end;
    M702TIT it;
    M702TIT cur;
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
        SPRCACHE *a = lbl_1_bss_100;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    (struct M783TNode_s *)fn_1_E310((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_E1E8((SPRCACHE *)m3, &k)->val;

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
namespace __fn_1_E024 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_E310(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_E1E8(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_E310(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_E1E8(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_100;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_100;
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
extern "C" void fn_1_E024(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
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
#pragma dont_inline off

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_E1E8 {
extern "C" __int_map::node *fn_1_E8C8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_E1E8(__int_map *self, const s32 &key)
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
        return fn_1_E8C8(self, parent, left, first, __int_pair(key, 0))->value;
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
namespace __fn_1_E310 {
extern "C" __iterator fn_1_E310(__int_map *self, const s32 &key)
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
/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_E8C8 {
extern "C" char lbl_1_data_4F3[];
extern "C" void fn_1_EA30(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_4D8[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_4F3> __map_lbl_1_data_4F3;
extern "C" __map_lbl_1_data_4F3::node *fn_1_E8C8(__map_lbl_1_data_4F3 *self, __map_lbl_1_data_4F3::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_4D8);
    }
    __map_lbl_1_data_4F3::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_EA30(added, self->root());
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

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_F090(s32 size)
{
    void *p;

    switch (lbl_1_rodata_24C) {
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

/* Runs and clears the deferred destructor list (nodes pushed by fn_1_F1E0). */
void fn_1_F208(void)
{
    M702PNODE *n;

    while ((n = ((M702PNODE **)lbl_1_bss_110)[0]) != 0) {
        ((M702PNODE **)lbl_1_bss_110)[0] = n->next;
        ((void (*)(s32, s32))n->b)(n->a, -1);
    }
}

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_F8BC(M702LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_FCA0(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

/* Sets the camera pitch to an absolute angle (degrees). */
#pragma dont_inline off
void fn_1_F980(M702LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_FCA0(look, &x, &y, &z);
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

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_FCA0(M702LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_FF58(M702LOOK *look, Vec *a, Vec *b, f32 t)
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

/* Runs the camera solver over a list of targets; returns its result. */
#pragma inline_depth(0)
f32 fn_1_100C8(M702LOOK *look, void *b, M702VEC *list)
{
    M702SOLVE s;
    M702SOLVE *sp = &s;
    M702VEC *va = &sp->a;
    M702VEC *va2 = va;
    M702VEC *vb;
    M702VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_105DC(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_11BE8(&s.a, 0);
    return res;
}
#pragma inline_depth(smart)

#pragma inline_depth(0)
M702SOLVE *fn_1_10194(M702SOLVE *s, s16 del)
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
                fn_1_11BE8(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}
#pragma inline_depth(smart)

/* Vector buffer owners: free the buffer, then the object itself. */
M702INTVEC *fn_1_10260(M702INTVEC *thisP, s16 del)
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

M702INTVEC *fn_1_102F4(M702INTVEC *thisP, s16 del)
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

M702INTVEC *fn_1_104BC(M702INTVEC *thisP, s16 del)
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

M702INTVEC *fn_1_10550(M702INTVEC *thisP, s16 del)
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

/* Blends two looks. */
static void M708_PoseOfLook(M702LOOK *look, M702POSE *pose)
{
    Mtx m;

    fn_1_FD48(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}
static void M708_BlendLook(M702LOOK *out, M702POSE *a, M702POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_A34 - t);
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
void fn_1_11EA0(M702LOOK *out, M702LOOK *a, M702LOOK *b, f32 t)
{
    M702POSE pa;
    M702POSE pb;

    M708_PoseOfLook(a, &pa);
    M708_PoseOfLook(b, &pb);
    M708_BlendLook(out, &pa, &pb, t);
}

#pragma inline_depth(0)
void fn_1_12138(M702CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_1CE78((M702MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_1D254((M702MODELREC *)thisP, 0);
    fn_1_1E01C((M702MODELREC *)thisP, lbl_1_rodata_A38, 1);
}
#pragma inline_depth(smart)

#pragma inline_depth(0)
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M702CAMMOTION *fn_1_12010(M702CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_18D44((struct M702Obj_s *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_5A8;
    thisP->vtbl = lbl_1_data_5A8 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_12138(thisP, bit);
    fn_1_1CEC0((M702MODELREC *)thisP, 0x40000002);
    return thisP;
}
#pragma inline_depth(smart)

#pragma inline_depth(0)
M702CAMMOTION *fn_1_120A8(M702CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_5A8;
        thisP->vtbl = lbl_1_data_5A8 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_18E20(thisP->base, 0);
        if (thisP != 0) {
            fn_1_1CE78((M702MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma inline_depth(smart)

f32 fn_1_1DE94(M702MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

/* Creates the char motion for key and caches it. */
void fn_1_1273C(M702CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M702MOTENT *pos;
    M702MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M702MOTENT *)*pd + c->motions.count;
    fn_1_12EE0(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* Delayed event queue: vector<M702QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M702PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M702QENT *data;
    /* 0xC */ u8 cmp;
} M702PQ;
extern f32 lbl_1_rodata_AF8;

#define QENT_COPY(d, s)     (d)->msg.key = (s)->msg.key;     (d)->msg.b = (s)->msg.b;     (d)->msg.c = (s)->msg.c;     (d)->time = (s)->time;
/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s) (t).msg = (s)->msg; (t).time = (s)->time;

/* greater<>: the entry due earlier is the top. */
#pragma dont_inline off
static u8 QEntGt(M702QENT *a, M702QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
#pragma dont_inline on

/* vector<M702QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17DC0 {
extern "C" char lbl_1_data_1204[];
extern "C" char lbl_1_data_1219[];
extern "C" void fn_1_17DC0(__vector<EventEntry, lbl_1_data_1219> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_1204);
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

#pragma dont_inline off
static u32 QVec_MaxC(M702VEC *v)
{
    return 0x0FFFFFFF;
}
static u32 QVec_MaxB(M702VEC *v)
{
    return QVec_MaxC(v);
}
static u32 QVec_MaxA(M702VEC *v)
{
    return QVec_MaxB(v);
}
static u32 QVec_Max(M702VEC *v)
{
    return QVec_MaxA(v);
}
static s32 QVec_Cap(M702VEC *v)
{
    return v->unk0;
}
static M702QENT *QVec_End(M702VEC *v)
{
    M702QENT **pd = (M702QENT **)&v->data;
    return *pd + v->count;
}
static void *QVec_PlNew(void *p)
{
    return p;
}
static M702QENT *QVec_Ctor(M702QENT *t, M702QENT *val)
{
    QENT_COPY(t, val)
    return t;
}
static M702QENT *QVec_Ctor2(M702QENT *t, M702QENT *val)
{
    return QVec_Ctor(t, val);
}
static M702QENT *QVec_Cons(void *p, M702QENT *val)
{
    M702QENT *q = QVec_PlNew(p);
    if (q != 0) {
        q = QVec_Ctor2(q, val);
    }
    return q;
}

/* vector<M702QENT>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_17F40 {
extern "C" char lbl_1_data_1219[];
extern "C" char lbl_1_data_124E[];
extern "C" void fn_1_17F40(__vector<EventEntry, lbl_1_data_1219> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_124E);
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
            __vector<EventEntry, lbl_1_data_1219> temporary(self->allocator_ref());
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

/* priority_queue ctor from a vector: copy the elements, then make_heap. */
M702PQ *fn_1_1875C(M702PQ *v, u8 *volatile cmp, M702VEC *src)
{
    M702QENT **pd1;
    M702QENT **pd2;
    M702QENT **pd3;
    M702QENT **pd4;
    M702PQ *self = v;
    M702PQ *self2 = self;
    M702VEC *srcv = src;
    M702VEC *volatile src2 = srcv; // MATCH HACK
    u8 *pc1;
    M702QENT *last;
    M702QENT *first;
    u8 *pc2;
    M702QENT *mlast;
    M702QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1;
    pc1 = &c1;
    pd1 = (M702QENT **)&src->data;
    last = *pd1 + src->count;
    pd2 = (M702QENT **)&src->data;
    first = *pd2;
    fn_1_17DC0((M702VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = (M702QENT **)&v->data;
    mlast = *pd3 + v->count;
    pd4 = (M702QENT **)&v->data;
    mfirst = *pd4;
    fn_1_18A8C(mfirst, mlast, pc2);
    return v;
}

#pragma dont_inline off
/* make_heap. */
/* Sift-down call with the comparator copy. */
static inline void M702HeapAdjust(M702QENT *first, s32 len, s32 hole, M702QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_18C14(first, len, hole, val, pc);
}

void fn_1_18A8C(M702QENT *first, M702QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M702QENT *pp;
    M702QENT *cr;
    M702QENT *cl;
    s32 ci;
    s32 child;
    M702QENT *cp;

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
                M702QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M702HeapAdjust(first, n, child, &tmp, *cmp);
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
void fn_1_18C14(M702QENT *first, s32 len, s32 hole, M702QENT *val, u8 *cmp)
{
    M702QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M702QENT *cp;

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
/* vector<M702MOTENT> dtor shape: clear, free the buffer, free the object. */
M702VEC *fn_1_17CD8(M702VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_17D64(v);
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

/* World/event class ctor: base, two temporaries, registers itself in bss_118, clears +0x20/+0x24. */
void *fn_1_136D0(M702EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M702VEC vec;
    M702EVHUB *self = p;
    M702VEC *v1;
    M702VEC *v2;

    fn_1_157EC((SPRCACHE *)&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1875C((M702PQ *)&p->queue, &t2, &vec);
    fn_1_17CD8(&vec, 0);
    lbl_1_bss_118 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_AF8;
    return p;
}

/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_13BA4(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1582C((SPRCACHE *)&p->set, (SPRNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* Frees a subtree of the event map (post order); the same tree erase template as fn_1_E41C. */
SPR_ERASE(fn_1_1582C, fn_1_15688, fn_1_17B0C, fn_1_15680, fn_1_17AE4, fn_1_17AD4, fn_1_17AD0)
#pragma dont_inline reset
/* ---- r1p8 end ---- */

/* ---- r1p9 begin ---- */
extern u8 lbl_1_data_11F1;

#pragma dont_inline off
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

static u8 FnLessR(u8 *self, M702FUNCTOR **a, M702FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

/* Scalar deleting destructors of map-like objects: clear the tree, free the object. */
#pragma dont_inline off
SPRCACHE *fn_1_138A8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_14EB8((EVMAP *)m, (EVNODE *)*q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_17980(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1582C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_18F18(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1A6C0(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_19B3C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1A0C0(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_14B60(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_14EB8((EVMAP *)m, (EVNODE *)*q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void *fn_1_18DC8(M702VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1B3F0((LNODE *)v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_1B218(M702VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1B3F0((LNODE *)v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_14CF4 {
extern "C" __iterator fn_1_14CF4(__int_map *self, const s32 &key)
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

/* World/event class dtor. */
#pragma dont_inline on
u8 *fn_1_1392C(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_118 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_17CD8((M702VEC *)(p + 0x10), 0);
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

                    fn_1_14EB8((struct M702EvMap_s *)p, (struct M702EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_14C58(FNSET *s, M702FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_15F0C(&tmp, s, key);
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

        fn_1_16A0C(s, px);
    }
    return 1;
}

/* map<s32, set>::value_type dtor. */
EVPAIR *fn_1_13C38(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1582C((SPRCACHE *)&p->set, (SPRNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* Remove a listener functor from every key's set. */
void fn_1_13CCC(EVMAP *m, M702FUNCTOR *f)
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
        fn_1_14C58(s, &f);
        fn_1_14E00(&it);
    }
}

/* Hub holder ctor: registers itself in bss_11C and news the event hub (bss_118). */
void *fn_1_13D5C(void *self)
{
    M702EVHUB *hub;

    lbl_1_bss_11C = self;
    hub = OpNew(sizeof(M702EVHUB));
    if (hub != 0) {
        M702EVHUB *h = hub;
        M702VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M702EVHUB *h3;
        M702EVHUB *h2;
        M702VEC *v;
        M702VEC *v2;

        h2 = h;
        fn_1_157EC((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1875C((M702PQ *)&h->queue, &t2, &vec);
        fn_1_17CD8(&vec, 0);
        lbl_1_bss_118 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_AF8;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* Hub holder dtor. */
void *fn_1_13E30(void *self, s16 del)
{
    if (self != 0) {
        M702EVHUB *tmp = lbl_1_bss_118;
        M702EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_118 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_17CD8(&hub->queue, 0);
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

                        fn_1_14EB8((struct M702EvMap_s *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_11C = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* for_each functor: calls fn(element, arg). */
typedef struct M702Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M702CALLER;

/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_14CF4((SPRNODE **)&tmp, (SPRCACHE *)&(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M702CALLER f; \
            M702CALLER g; \
            M702CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_141CC; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_14E00(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_11A8, (mp)->key); \
        } \
    }

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_14004 {
extern "C" void fn_1_14E00(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_141CC(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11A8[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14E00(cursor.position);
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
extern "C" __iterator fn_1_14CF4(__channel_map *self, const s32 &key);
extern "C" void fn_1_14004(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_14CF4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_141CC), packet));
            return;
        }
    }
    printf(lbl_1_data_11A8, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

void EngineUpdateA(void)
{
    M702EVHUB *tmp = lbl_1_bss_118;
    M702EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M702VEC *q;

        t = fn_1_17AB8((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M702QENT *e1 = (M702QENT *)*dp;
            M702QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_14004(hub, (M702EVMSG *)e);
            fn_1_18644(q);
        }
    }
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1420C {
extern "C" void fn_1_14E00(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_141CC(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11A8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_186C8(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_118;
extern "C" const f32 lbl_1_rodata_AF8;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14E00(cursor.position);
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
extern "C" __iterator fn_1_14CF4(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_14CF4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_141CC), packet));
            return;
        }
    }
    printf(lbl_1_data_11A8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_118; }
extern "C" void fn_1_1420C(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_AF8) {
            fn_1_186C8(&owner->queue, EventEntry(packet, owner->current_time + delay));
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

void *fn_1_144A4(void *p, s16 del)
{
#define self ((M702FUNCTOR *)p)
    M702EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M702EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {

        self->vtbl = (void *)&lbl_1_data_11E0;
        tmp = lbl_1_bss_118;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M702FUNCTOR *fp;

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
                fn_1_14C58(s, &fp);
                fn_1_14E00(&it);
            }
        }
        if (self != 0) {
            self->vtbl = (void *)&lbl_1_data_11F0;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_145E4 {
extern "C" void fn_1_14E00(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_141CC(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11A8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_186C8(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_118;
extern "C" const f32 lbl_1_rodata_AF8;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14E00(cursor.position);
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
extern "C" __iterator fn_1_14CF4(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_14CF4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_141CC), packet));
            return;
        }
    }
    printf(lbl_1_data_11A8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_118; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_AF8) {
            fn_1_186C8(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_145E4(s32 channel, u32 value, void *context, f32 delay)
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
namespace __SeqLog {
extern "C" void fn_1_14E00(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_141CC(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_11A8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_186C8(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_118;
extern "C" const f32 lbl_1_rodata_AF8;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_14E00(cursor.position);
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
extern "C" __iterator fn_1_14CF4(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_14CF4(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_141CC), packet));
            return;
        }
    }
    printf(lbl_1_data_11A8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_118; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_AF8) {
            fn_1_186C8(&owner->queue, EventEntry(packet, owner->current_time + delay));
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_139F8 {
extern "C" void fn_1_1582C(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_15ECC(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_15DC8(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_15C8C(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_15ECC(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_15DC8(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_1582C(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_15C8C(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_17928(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_14CF4(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_15698(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_14CF4(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_15698(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_139F8(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_17928(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_17C74(fn_1_15680((SPRCACHE *)dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_16280(dst, (s)->left); \
        fn_1_169F8(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_16280(dst, (s)->right); \
        fn_1_169F8(&c->right->parent, (u32)c); \
    } \
    fn_1_17C40(fn_1_15688(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_1699C(c, fn_1_169C8(s)); \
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
            fn_1_18D08(lbl_1_data_1219); \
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
        M702FUNCTOR **kp = &p->key; \
        fn_1_15688(dst); \
        kp = fn_1_18D00(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_169C8(s); \
        fn_1_16970(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

FNNODE *fn_1_16280(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M702FUNCTOR **volatile vb0;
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
    M702FUNCTOR **volatile v80;
    M702FUNCTOR **volatile v7c;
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
    M702FUNCTOR **volatile v50;
    M702FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M702FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M702FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M702FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_1219);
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
            fn_1_18D08(lbl_1_data_1219);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_17C74(fn_1_15680((SPRCACHE *)dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_16280(dst, ls1->left);
                fn_1_169F8(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_16280(dst, ls1->right);
                fn_1_169F8(&c3a->right->parent, (u32)c3a);
            }
            fn_1_17C40(fn_1_15688(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1699C(c3a, fn_1_169C8(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_17C74(fn_1_15680((SPRCACHE *)dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_16280(dst, ls2->left);
                fn_1_169F8(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_16280(dst, ls2->right);
                fn_1_169F8(&c3b->right->parent, (u32)c3b);
            }
            fn_1_17C40(fn_1_15688(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1699C(c3b, fn_1_169C8(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_15688(dst);
        if ((v80 = fn_1_18D00(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M702FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_169C8(s2a);
        v2c = v78 = p2a;
        fn_1_16970(&v78->parent, v0b != 0);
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
            fn_1_18D08(lbl_1_data_1219);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_17C74(fn_1_15680((SPRCACHE *)dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_16280(dst, ls3->left);
                fn_1_169F8(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_16280(dst, ls3->right);
                fn_1_169F8(&c3c->right->parent, (u32)c3c);
            }
            fn_1_17C40(fn_1_15688(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1699C(c3c, fn_1_169C8(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_17C74(fn_1_15680((SPRCACHE *)dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_16280(dst, ls4->left);
                fn_1_169F8(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_16280(dst, ls4->right);
                fn_1_169F8(&c3d->right->parent, (u32)c3d);
            }
            fn_1_17C40(fn_1_15688(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1699C(c3d, fn_1_169C8(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_15688(dst);
        if ((v50 = fn_1_18D00(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M702FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_169C8(s2b);
        v14 = v48 = p2b;
        fn_1_16970(&v48->parent, v0a != 0);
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
#pragma cplusplus on
namespace std {
namespace __fn_1_15DC8 {
extern "C" __ptr_set::node *fn_1_16280(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_15DC8(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_16280(self, other.root());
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

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15698 {
extern "C" const bool lbl_1_data_1202;
extern "C" const bool lbl_1_data_1203;
extern "C" __int_map::node *fn_1_15FF4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_15698(__int_map *self, const __int_pair &value)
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
        p = fn_1_15FF4(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1202);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1203);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_15C8C {
extern "C" const bool lbl_1_data_1200;
extern "C" const bool lbl_1_data_1201;
extern "C" __ptr_set::node *fn_1_16134(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_15C8C(__ptr_set *self, const u32 &value)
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
        p = fn_1_16134(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1200);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1201);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_15F0C {
extern "C" __iterator fn_1_15F0C(__ptr_set *self, const u32 &key)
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
namespace __fn_1_15FF4 {
extern "C" char lbl_1_data_1219[];
extern "C" void fn_1_EA30(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1233[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_17B64(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_1219> __map_lbl_1_data_1219;
extern "C" __map_lbl_1_data_1219::node *fn_1_15FF4(__map_lbl_1_data_1219 *self, __map_lbl_1_data_1219::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1233);
    }
    __map_lbl_1_data_1219::node *added = self->node_alloc().allocate(1);
    fn_1_17B64(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_EA30(added, self->root());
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
#pragma cplusplus on
namespace std {
namespace __fn_1_16134 {
extern "C" char lbl_1_data_1219[];
extern "C" void fn_1_EA30(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1233[];
typedef __tree<u32, less<u32>, lbl_1_data_1219> __set_lbl_1_data_1219;
extern "C" __set_lbl_1_data_1219::node *fn_1_16134(__set_lbl_1_data_1219 *self, __set_lbl_1_data_1219::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1233);
    }
    __set_lbl_1_data_1219::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_EA30(added, self->root());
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
#pragma cplusplus on
namespace std {
namespace __fn_1_16A0C {
extern "C" void fn_1_16B48(__node_base *removed, __node_base *root);
extern "C" void fn_1_16A0C(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_16B48(victim, self->root());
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

#pragma cplusplus on
namespace std {
namespace __fn_1_16B48 {
extern "C" void fn_1_16B48(__node_base *removed, __node_base *root)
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

/* Delayed event queue heap (std::priority_queue helpers). */
#pragma dont_inline on
void fn_1_18968(M702QENT *first, M702QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M702QENT t2;
    M702QENT t1;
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
            fn_1_18C14(first, n, 0, &t2, pc);
        }
    }
}

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18644 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_18968(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_18644(__queue *self)
{
    fn_1_18968(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_18840(M702QENT *first, M702QENT *last, u8 *cmp)
{
    s32 parent;
    s32 n = last - first;
    M702QENT *pp;
    M702QENT *cp;

    if (n >= 2) {
        parent = (--n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M702QENT tmp;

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
void fn_1_186C8(M702VEC *qv, M702QENT *ent)
{
#define Q ((M702PQ *)qv)
    M702QENT **pd = &Q->data;
    M702QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M702QENT **pd2;
    M702QENT *last;
    M702QENT **pd3;
    M702QENT *first;

    fn_1_17F40(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_18840(first, last, pc);
#undef Q
}

/* ---- type registry (M702REG): per-type object lists with pre/post hooks ---- */

/* Count of objects registered for a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1989C {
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
extern "C" __iterator fn_1_19C3C(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_19C3C(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_64;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_64;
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
extern "C" s32 fn_1_1989C(s32 category)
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
/* Circular list is empty (sentinel points at itself). */
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
void fn_1_1B128(LNODE *list, void (*fn)(void *obj))
{
    u8 e1 = 0;
    u8 e2;

    if (list->next == list && list->next == list->prev) {
        e1 = 1;
    }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1B3E4(t);
        fn_1_1B4D8(list, &tmp);
        goto check;
    body: {
        LNODE *a = tmp.next;
        LNODE *b = a;
        LNODE *n = b;

        fn_1_1B454(n);
        fn_1_1B4A8(n, list);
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
        fn_1_1B3F0(&tmp, 0);
    }
}

/* Splice the whole list `this` in front of `other` (leaves `this` empty). */
void fn_1_1B4D8(LNODE *thisP, LNODE *other)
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

#pragma dont_inline on
/* Per-type tick: pre hook, every object of the type, post hook. */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_192E4 {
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
extern "C" __iterator fn_1_19FB4(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_19D48(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_19FB4(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_19D48(this, key).second; }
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
extern "C" s32 fn_1_1989C(s32 category);
extern "C" void fn_1_192B0(GameObject *object);
extern "C" void fn_1_1B128(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_192E4(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1989C(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1B128(entry.second, fn_1_192B0);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Set (fn != 0) or clear (fn == 0) the pre hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19600 {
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
extern "C" __iterator fn_1_19FB4(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_19D48(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_19E70(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1AB2C(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1AB2C(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_19FB4(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_19D48(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_64;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_64;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_19600(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_19E70(&manager->preUpdate, category);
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

/* Object list of a type, or NULL. */
LNODE *fn_1_19810(s32 key)
{
    M702REG *reg;
    REGPAIR *pp;
    REGNODE *e1;
    M702REG *tmp;
    M702REG *tmp2;
    REGNODE *e0;
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;

    tmp = lbl_1_bss_64;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_19C3C((SPRNODE **)&found, (SPRCACHE *)&reg->types, &key);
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

/* Merge two sorted singly linked lists. */
LSN *fn_1_1BD14(LSNCMP cmp, LSN *a, LSN *b)
{
    struct {
        LSN *next;
        LSN *prev;
    } head;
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
/* ---- r1p9 end ---- */

/* ---- r1p10 begin ---- */
extern u32 lbl_1_rodata_CC0[4];

#pragma dont_inline reset
M702INTVEC *fn_1_1D67C(M702INTVEC *thisP, s16 del)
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

M702INTVEC *fn_1_1F9EC(M702INTVEC *thisP, s16 del)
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

M702INTVEC *fn_1_1D710(M702INTVEC *thisP, s16 del)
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

M702INTVEC *fn_1_1FA80(M702INTVEC *thisP, s16 del)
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
    omOvlReturnEx(lbl_1_bss_12C == 0 ? 1 : shell->retHis, 1);
}
#pragma cplusplus reset

void GameShell_ShowRecord(s32 record)
{
    if (!_CheckFlag(0x10010)) {
        GAMESHELL *s = lbl_1_bss_68;
        GAMESHELL *s2 = s;
        GAMESHELL *shell = s2;
        shell->mesId = GMesCreate(14, record);

        HuAudJinglePlay(0x67);
    }
}

void fn_1_1C878(void)
{
    lbl_1_bss_120 = SecToFrames(2);
    lbl_1_bss_124 = (s32)fn_1_3254(3.5);
    lbl_1_bss_128 = (s32)fn_1_3254(3.5);
}

/* Recursive merge sort of a singly linked chain (split in half, sort both, merge). */
LSN * fn_1_1B618(LSNCMP cmp, LSN *head)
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
    second = fn_1_1BCC0(first);
    first = fn_1_1B618(cmp, first);
    second = fn_1_1B618(cmp, second);
    return fn_1_1BD14(cmp, first, second);
}

void fn_1_1B560(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1B618(cmp, (LSN *)thisP->next);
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

M702MODELREC *fn_1_1C978(M702MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_1C8FC(thisP);
    return thisP;
}

M702MODELREC *fn_1_1CD14(M702MODELREC *thisP, M702MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1C8FC(thisP);
    return thisP;
}

M702MODELREC *fn_1_1CDC4(M702MODELREC *thisP, M702MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1C8FC(thisP);
    return thisP;
}

void fn_1_1D538(M702MODELREC *thisP, M702VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M702INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}

#pragma dont_inline on
void fn_1_1D5E4(M702MODELREC *thisP, M702VEC *out, char *name)
{
    M702VEC tmp;
    M702VEC *a = &tmp;
    M702VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_1270(b, 1, (s32 *)&name);
    fn_1_1D79C(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1D79C {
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
extern "C" u32 *fn_1_1E524(WordList *self, u32 *position);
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
        return reinterpret_cast<iterator>(fn_1_1E524(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_1D79C(s16 *model, NameList *found, NameList *names)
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

void fn_1_1DBFC(M702MODELREC *thisP, char *objName)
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

void fn_1_1DC90(M702MODELREC *thisP, char *objName)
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

void fn_1_1E124(M702MODELREC *thisP, f32 speed, u8 inFrames)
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

s32 fn_1_1E22C(M702MODELREC *thisP)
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

#pragma dont_inline off
void **fn_1_1E524(M702VEC *v, void **it)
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
void fn_1_1E628(M702MT *r, u32 *key, u32 len)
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
f32 fn_1_1ECD4(M702MT *r)
{
    return fn_1_1E7EC(r) * 2.3283064e-10f;
}

f32 fn_1_1EE98(M702MT *r)
{
    return (0.5f + fn_1_1E7EC(r)) * 2.3283064e-10f;
}

#pragma dont_inline on
s32 fn_1_1F834(void)
{
    M702S16VEC v;
    M702S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s32 ok;
    s32 ok2;
    M702S16VEC *pv;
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
    fn_1_2060C(pv2, 4, (u16 *)lbl_1_data_1362);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_20708(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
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
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_CC0[(s16)pad]) != 0) {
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

#pragma dont_inline off
s32 fn_1_1FB0C(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0 : HuPadBtn[pad];
}

s32 fn_1_1FC6C(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0 : HuPadBtnRep[pad];
}

f32 fn_1_1FEAC(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0.0f : HuPadSubStkXf[pad];
}

f32 fn_1_1FF74(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0.0f : HuPadSubStkYf[pad];
}

f32 fn_1_2003C(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0.0f : HuPadTrigLf[pad];
}

f32 fn_1_20104(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0.0f : HuPadTrigRf[pad];
}

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2060C {
extern "C" char lbl_1_data_1379[];
extern "C" char lbl_1_data_1364[];
extern "C" void fn_1_2060C(__vector<u16, lbl_1_data_1379> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1364);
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

#pragma dont_inline off
static u16 *S16V_Begin(M702S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_20708 {
extern "C" char lbl_1_data_1379[];
extern "C" char lbl_1_data_1393[];
extern "C" void fn_1_20708(__vector<u16, lbl_1_data_1379> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_1393);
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
/* ---- r1p10 end ---- */

/* ---- r1p11 begin ---- */
#pragma dont_inline off
/* Character pad: D-stick direction bits (0 for COM). */
s32 fn_1_201CC(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0 : HuPadDStk[pad];
}

s32 fn_1_20278(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0 : HuPadDStkRep[pad];
}

s32 fn_1_20324(void *p)
{
    s32 pad = fn_1_1F67C(p);

    return pad < 0 ? 0 : HuPadDStkDown[pad];
}

static s32 M783_ChrIsCom(M702CHR *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}
static s32 M783_ChrPad(M702CHR *p)
{
    return (u8)M783_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}
s32 fn_1_203D0(M702CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

s32 fn_1_2047C(M702CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}
#pragma dont_inline reset

#pragma dont_inline off
/* Mersenne Twister outputs: top 31 bits as an int, and a float in [0, 1) from 23 bits. */
u32 fn_1_1E978(M702MT *r)
{
    return fn_1_1E7EC(r) >> 1;
}

f32 fn_1_1F3E4(M702MT *r)
{
    u32 v = fn_1_1E7EC(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline reset
M702INTVEC *fn_1_20588(M702INTVEC *thisP, s16 del)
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
#pragma dont_inline on
void *fn_1_F430(u32 size)
{
    void *p;

    if (lbl_1_bss_108 == 0) {
        fn_1_F114();
    }
    p = fn_1_F7FC(lbl_1_bss_108, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_510, lbl_1_data_51C, 0x20);
    return p;
}

/* Registry singleton (bss_64): type -> list head, type -> pre hook, type -> post hook. */
M702REG *fn_1_18E8C(M702REG *thisP)
{
    M702REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_64 = thisP;
    self = thisP;
    fn_1_1A680((SPRCACHE *)&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1AC80((SPRCACHE *)pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1AC80((SPRCACHE *)post, &postCmp[0], &postCmp[1]);
    return thisP;
}

GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_68 = thisP;
    thisP->vtbl = (GAMESHELLVTBL *)lbl_1_data_12F8;
    thisP->mode = 0;
    thisP->retHis = 1;
    fn_1_21C58();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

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

/* Derived game object constructor: shell, thread (0x8000 byte stack) and the 0x38 byte state holder. */
M702GAMEOBJ *Game_ctor(M702GAMEOBJ *thisP)
{
    u8 *holder2;
    u8 *holder;
    u8 *holder4;
    u8 *holder3;

    GameShell_ctor(&thisP->shell);
    fn_1_21C80((THREADOBJ *)thisP->thread, 0x8000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_128;
    *(void **)thisP->thread = lbl_1_data_128 + 0x18;
    holder = OpNew(0x38);
    if (holder != 0) {
        holder2 = holder;
        fn_1_18E8C((M702REG *)holder2);
        fn_1_22328((MGTIMER **)(holder2 + 0x30), 0);
        fn_1_2A30((s32)(holder2 + 0x34));
        holder3 = holder2;
        holder = holder3;
    }
    holder4 = holder;
    thisP->state = holder4;
    return thisP;
}
#pragma dont_inline reset
/* ---- r1p11 end ---- */
