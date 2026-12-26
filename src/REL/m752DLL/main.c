#define M752DLL_IMPL /* hu3d.h: Hu3DParticleCreate returns int */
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
#include "string.h"
#include "game/mic.h"
#include "game/hu3d.h"
#include "game/misc.h"
#include "humath.h"
#include "game/animdata.h"
#define STD_DELETE fn_1_186F0
#define STD_NEW fn_1_185F0
#include "REL/std_views.h"

typedef struct M752World_s M752WORLD;
typedef struct M752State_s M752STATE;
typedef struct M752Cell_s M752CELL;
typedef struct M751Racer_s M751RACER;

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
typedef struct M701IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M701INTVEC;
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
typedef struct M701Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M701VEC;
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
typedef struct M701EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M701VEC queue; /* heap of M701QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M701EVHUB;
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
typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;
typedef struct M701World_s {
    /* 0x00 */ u8 objList[4];
    /* 0x04 */ u8 reg[0x30]; /* M701REG */
    /* 0x34 */ u8 stage[0x18]; /* M701STAGE */
    /* 0x4C */ u8 unk4C[0xC]; /* unknown; the constructor allocates 0x58 bytes */
} M701WORLD;
typedef struct M701GameObj_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ THREADOBJ thread; /* runs fn_1_78D0 */
    /* 0x368 */ void *lsn;
    /* 0x36C */ u8 unk36C;
    /* 0x370 */ M701WORLD *world;
} M701GAMEOBJ;
typedef struct M701Stage_s {
    /* 0x00 */ M701INTVEC a;
    /* 0x0C */ M701INTVEC b; /* M701MODELREC * */
} M701STAGE;
#define GAME_FLAG_BATTLE_MG 0x10010
typedef struct M784Timer_s M784TIMER;
typedef struct M784IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M784INTVEC;
typedef struct M784State_s {
    /* 0x000 */ u8 unk0[0x164];
    /* 0x164 */ s32 landed; /* incremented by fn_1_95AC; the sequence waits for 8 */
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4]; /* 0 = candidate for the random pick */
    /* 0x188 */ s32 lastRow[4]; /* row last touched when a group finished */
    /* 0x198 */ s32 picked; /* number of picks made */
    /* 0x19C */ u8 unk19C[0x1AC - 0x19C];
    /* 0x1AC */ u8 rows[4][6][0x24]; /* first word of each row is cleared on a pick */
} M784STATE;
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
    /* 0x6C */ M784DELEGATE cb;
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
    /* 0x18 */ u8 pad18[8];
    /* 0x20 */ void *unk20;
} M784GAMEDATA;
typedef struct M784StateObj_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M784INTVEC vec;
    /* 0x020 */ u8 pad20[0x160 - 0x20];
    /* 0x160 */ s32 unk160;
    /* 0x164 */ s32 landed;
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4];
    /* 0x188 */ s32 aux[4];
    /* 0x198 */ s32 picked;
    /* 0x19C */ u8 rows[0x4FC - 0x19C];
    /* 0x4FC */ M784DELEGATE cb;
} M784STATEOBJ;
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
typedef struct M784CtrlHolder_s {
    M784CTRL *ctrl;
} M784CTRLHOLDER;
typedef struct M784Spot_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M784MODELREC sub10;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ Vec pos;
    /* 0x24 */ s32 index;
    /* 0x28 */ ANIMDATA *anim;
} M784SPOT;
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
typedef struct M784Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M784VEC motions;
} M784CHAR;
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
} FNNODE_784;
typedef struct M784FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE_784 *root;
    /* 0x8 */ FNNODE_784 *begin;
} FNSET_784;
typedef struct M784EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET_784 set;
} EVPAIR_784;
typedef struct M784EvNode_s {
    /* 0x0 */ struct M784EvNode_s *left;
    /* 0x4 */ struct M784EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR_784 pair;
} EVNODE_784;
typedef struct M784EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE_784 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE_784 *begin;
} EVMAP_784;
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
    /* 0x00 */ EVMAP_784 map;
    /* 0x10 */ M784VEC queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB;
typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE;
typedef struct M784RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR_784;
typedef struct M784RegNode_s {
    /* 0x0 */ struct M784RegNode_s *left;
    /* 0x4 */ struct M784RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR_784 pair;
} REGNODE_784;
typedef struct M784RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE_784 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE_784 *begin;
} REGMAP_784;
typedef struct M784Reg_s {
    /* 0x00 */ REGMAP_784 types;
    /* 0x10 */ REGMAP_784 pre;
    /* 0x20 */ REGMAP_784 post;
} M784REG;
typedef struct M784Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M784HOOK;
typedef struct M784Lsn_s {
    struct M784Lsn_s *next;
} LSN;
typedef u8 (*LSNCMP)(LSN *, LSN *);
typedef struct M784MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M784MT;
typedef struct M737Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M737DELEGATE;
typedef struct M737ModelRec_s {
    /* 0x00 */ s16 model;
} M737MODELREC;
typedef struct M737Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M737LOOK;
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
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
typedef struct M737Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M737PTMF;
typedef struct M737Bound_s {
    /* 0x0 */ M737PTMF mfn;
    /* 0xC */ void *obj;
} M737BOUND;
typedef struct M737Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M737BOUND bound;
} M737FUNCTOR;
typedef struct M737FnNode_s {
    /* 0x0 */ struct M737FnNode_s *left;
    /* 0x4 */ struct M737FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M737FUNCTOR *key;
} FNNODE_737;
typedef struct M737FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE_737 *root;
    /* 0x8 */ FNNODE_737 *begin;
} FNSET_737;
typedef struct M737EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET_737 set;
} EVPAIR_737;
typedef struct M737EvNode_s {
    /* 0x0 */ struct M737EvNode_s *left;
    /* 0x4 */ struct M737EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR_737 pair;
} EVNODE_737;
typedef struct M737EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE_737 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE_737 *begin;
} EVMAP_737;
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
    /* 0x00 */ EVMAP_737 map;
    /* 0x10 */ M737VEC queue; /* heap of M737QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M737EVHUB;
typedef struct M737FnIns_s {
    FNNODE_737 *it;
    u8 ok;
} FNINS;
typedef struct M737EvIns_s {
    EVNODE_737 *it;
    u8 ok;
} EVINS;
typedef struct M737PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M737QENT *data;
    /* 0xC */ u8 cmp;
} M737PQ;
typedef struct M737LNode_s {
    /* 0x0 */ struct M737LNode_s *next;
    /* 0x4 */ struct M737LNode_s *prev;
} LNODE_737;
typedef struct M737Obj_s {
    /* 0x0 */ LNODE_737 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M737OBJ;
typedef struct M737RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR_737;
typedef struct M737RegNode_s {
    /* 0x0 */ struct M737RegNode_s *left;
    /* 0x4 */ struct M737RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR_737 pair;
} REGNODE_737;
typedef struct M737RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE_737 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE_737 *begin;
} REGMAP_737;
typedef struct M737Reg_s {
    /* 0x00 */ REGMAP_737 types;
    /* 0x10 */ REGMAP_737 pre;
    /* 0x20 */ REGMAP_737 post;
} M737REG;
typedef struct M737RegIns_s {
    REGNODE_737 *it;
    u8 ok;
} REGINS;
typedef struct M737S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M737S16VEC;
typedef struct TreeNode_s TREENODE;
typedef struct M737Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M737BCAST;
typedef struct M737Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M737WRAP;
typedef struct AngleObj_s {
    /* 0x00 */ u16 id; /* camera bit */
    /* 0x04 */ M737WRAP dir; /* stick angle, wrapped */
    /* 0x14 */ f32 stkX;
    /* 0x18 */ f32 stkY;
    /* 0x1C */ u32 btnDown;
    /* 0x20 */ u32 btn;
} ANGLEOBJ;
typedef struct FunctorVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *dtor;
    /* 0xC */ void (*call)(struct Functor_s *f, void *arg);
} FUNCTORVTBL;
typedef struct Functor_s {
    /* 0x0 */ FUNCTORVTBL *vtbl;
} FUNCTOR;
typedef struct EvIter_s {
    EVNODE_737 *node;
} EVITER;
typedef struct Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ TREENODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ TREENODE *begin;
} TREE;
typedef struct M737Ply_s M737PLY;
typedef M737PLY CTRLOWNER;
typedef struct PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} PADIN;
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
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;
typedef struct M737GameObj_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* thread wrapper: vtable at +0x30, OSThread at +0x38 */
    /* 0x368 */ void *state; /* 0x38 byte holder: MgTimer id at +0x30, vector at +0x34 */
    /* 0x36C */ u8 pad36C[4];
} M737GAMEOBJ;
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
typedef struct M737Spark_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *pt;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec rot;
    /* 0x24 */ u8 on;
    /* 0x25 */ u8 done;
} M737SPARK;
typedef struct M737CamObj_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ M737MODELREC mdl;
    /* 0x14 */ M737CAMENT cam;
    /* 0x50 */ u8 pad50[0x10];
    /* 0x60 */ M737LOOK mirror;
    /* 0x84 */ M737BCAST bcast;
    /* 0x8C */ M737DELEGATE state;
} M737CAMOBJ;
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
typedef struct IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} INTVEC;
typedef struct LNode_s {
    /* 0x0 */ struct LNode_s *next;
    /* 0x4 */ struct LNode_s *prev;
} LNODE_716;
typedef struct CharList_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ INTVEC slots;
    /* 0x1C */ Vec pos[4];
    /* 0x4C */ f32 val[4];
    /* 0x5C */ u8 flag[4];
    /* 0x60 */ s32 num[4];
    /* 0x70 */ u8 flag2[4];
    /* 0x74 */ s32 pad[4];
} CHARLIST;
typedef struct EngObj_s {
    /* 0x0 */ LNODE_716 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} ENGOBJ;
typedef struct M720Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x338]; /* thread object: vtbl at +0x30 (data_388 + 0x18), OSThread at +0x38, see thread.c */
    /* 0x368 */ u8 unk368;
    /* 0x36C */ s32 unk36C;
    /* 0x370 */ void *timer; /* 4 byte timer wrapper object (fn_1_299F4), MgTimer id at +0 */
    /* 0x374 */ void *engine; /* 0x54 byte object built from fn_1_1A230, fn_1_1FFD8 (+4), fn_1_59E8 (+0x34) */
} M720GAME;
typedef struct M751Timer_s M751TIMER;
typedef struct M751Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M751DELEGATE;
struct M751Timer_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl0C;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ MGTIMER *timer;
    /* 0x18 */ u8 started; /* set once elapsed passes 270 (the MgTimer is then switched on) */
    /* 0x19 */ u8 unk19;
    /* 0x1C */ f32 elapsed; /* frames/60 since the state started (compared with 270) */
    /* 0x20 */ M751DELEGATE cb;
};
#define M751_ATTR_DISPOFF 1 /* Hu3D model attribute: hidden */
typedef struct M751ModelRec_s {
    /* 0x00 */ s16 model;
} M751MODELREC;
typedef struct M751Trail_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ u8 sub10[4];
    /* 0x014 */ void *vtbl14;
    /* 0x018 */ Vec pos[4][6];
    /* 0x138 */ f32 size;
} M751TRAIL;
typedef struct M751LNode_s {
    /* 0x0 */ struct M751LNode_s *next;
    /* 0x4 */ struct M751LNode_s *prev;
} LNODE_751;
typedef struct M751Obj_s {
    /* 0x0 */ LNODE_751 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M751OBJ;
typedef struct M751Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M751HOOK;
typedef struct M751MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M751MT;
typedef struct M751Fx_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *particle;
    /* 0x0C */ Vec pos;
    /* 0x18 */ u8 active;
    /* 0x19 */ u8 stop; /* stop respawning; the effect switches itself off when every particle died */
    /* 0x1C */ f32 scale;
} M751FX;
typedef struct M751FxObj_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ s16 model;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ HU3D_PARTICLE *particle;
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec rot;
    /* 0x34 */ Vec size; /* z: ring radius in metres, also the particle count / 32 */
    /* 0x40 */ u8 active;
    /* 0x41 */ u8 stop;
    /* 0x44 */ s32 cam;
} M751FXOBJ;
typedef struct M751Ripple_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec; /* hook model drawn by fn_1_3278 */
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ u8 active;
    /* 0x34 */ f32 t; /* 0..1 over one second */
    /* 0x38 */ f32 alpha; /* starting opacity */
} M751RIPPLE;
typedef struct M751Rings_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ Vec size; /* z scales the ring radius */
    /* 0x3C */ s32 cam;
    /* 0x40 */ f32 t[3]; /* ring phases 0..1 */
} M751RINGS;
typedef struct M751Spray_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *particle;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec vel;
    /* 0x24 */ u8 active;
    /* 0x25 */ u8 stop;
} M751SPRAY;
typedef struct M751Shadow_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ Vec pos;
    /* 0x24 */ f32 size; /* half width */
} M751SHADOW;
typedef struct M751ByteVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ u8 *data;
} M751BYTEVEC;
typedef struct M751Grab_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751HOOK hook;
    /* 0x18 */ GXTexObj tex;
    /* 0x38 */ M751BYTEVEC buf;
    /* 0x44 */ s32 side;
} M751GRAB;
typedef struct M751Water_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ M751GRAB *grab;
    /* 0x18 */ s32 side;
    /* 0x1C */ f32 scrollA;
    /* 0x20 */ f32 scrollB;
} M751WATER;
typedef struct M783LNode_s {
    /* 0x0 */ struct M783LNode_s *next;
    /* 0x4 */ struct M783LNode_s *prev;
} LNODE_783;
typedef struct M783Functor_s {
    /* 0x0 */ void *vtbl;
} M783FUNCTOR;
typedef struct M783FnNode_s {
    /* 0x0 */ struct M783FnNode_s *left;
    /* 0x4 */ struct M783FnNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ M783FUNCTOR *key;
} FNNODE_783;
typedef struct M783FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE_783 *root;
    /* 0x8 */ FNNODE_783 *begin;
} FNSET_783;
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
typedef struct M783ModelObj_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M783MODELREC model;
    /* 0x14 */ M783PTMF state; /* per-frame state handler, called through fn_1_14A18 */
    /* 0x20 */ char *name;
    /* 0x24 */ s32 count;
} M783MODELOBJ;
typedef struct M783Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M783CMP;
#define M783_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }
typedef struct M783CharMotVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M783CHARMOTVEC;
typedef struct M783Elem8_s {
    s32 a;
    s32 b;
} M783ELEM8;
typedef struct M783MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M783MOTENT;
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
#define MOTENT_COPY(d, s) \
    (d)->key = (s)->key; \
    (d)->mot = (s)->mot;
#define MCONS(D, S) \
    { \
        M783MOTENT *volatile ta = (D); \
        M783MOTENT *volatile pa = ta; \
        if (pa != 0) { \
            M783MOTENT *cp = pa; \
            MOTENT_COPY(cp, (S)) \
            { \
                M783MOTENT *volatile tb = cp; \
                M783MOTENT *volatile tc = tb; \
                pa = tc; \
            } \
        } \
    }
#define MCONSV(D, S) \
    { \
        M783MOTENT *volatile ta = (D); \
        M783MOTENT *volatile pa = ta; \
        if (pa != 0) { \
            M783MOTENT *volatile cp = pa; \
            MOTENT_COPY(cp, (S)) \
            { \
                M783MOTENT *volatile tb = cp; \
                M783MOTENT *volatile tc = tb; \
                pa = tc; \
            } \
        } \
    }
typedef struct M709Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M709DELEGATE;
#define M709_SET_CB(dst, src) \
    do { \
        M709DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
typedef struct M709Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M709MSG;
typedef struct M709ModelRec_s {
    /* 0x00 */ s16 model;
} M709MODELREC;
typedef struct M709Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M709LOOK;
typedef struct M709Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M709POSE;
typedef struct M709LookEx_s {
    /* 0x00 */ M709LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M709LOOKEX;
typedef struct M709S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M709S16VEC;
typedef struct M709Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M709WRAP;
typedef struct M709VPad_s {
    /* 0x00 */ u16 camBit; /* camera used to turn world directions into stick directions */
    /* 0x04 */ M709WRAP angle; /* current stick angle */
    /* 0x14 */ f32 stkX; /* -10..10 */
    /* 0x18 */ f32 stkY;
    /* 0x1C */ u32 btnDown; /* buttons pressed this frame */
    /* 0x20 */ u32 btn; /* buttons held */
} M709VPAD;
#define M709_WRAP(out, w, t) \
    do { \
        if ((t) < (w)->min) { \
            (out) = (w)->max - (f32)fmod((w)->min - (t), (w)->len); \
        } else if ((t) >= (w)->max) { \
            (out) = (w)->min + (f32)fmod((t) - (w)->max, (w)->len); \
        } else { \
            (out) = (t); \
        } \
    } while (0)
typedef struct M709ListNode_s {
    /* 0x0 */ struct M709ListNode_s *prev;
    /* 0x4 */ struct M709ListNode_s *next;
} M709LISTNODE;
typedef struct M709List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M709LISTNODE head;
} M709LIST;
typedef struct M709PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} M709PADIN;
typedef struct M709CtrlOwner_s {
    /* 0x00 */ u8 pad0[0x44];
    /* 0x44 */ s32 playerNo; /* m752 entity: player slot at 0x44 */
} M709CTRLOWNER;
typedef struct M709PCtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M709PCtrl_s *(*dtor)(struct M709PCtrl_s *ctrl, s16 del);
    /* 0x0C */ void (*update)(struct M709PCtrl_s *ctrl, M709PADIN *in);
    /* 0x10 */ void (*nop)(struct M709PCtrl_s *ctrl);
} M709PCTRLVTBL;
typedef struct M709PCtrl_s {
    /* 0x00 */ M709PCTRLVTBL *vtbl;
    /* 0x04 */ M709PADIN in;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ MGPLAYER *player; /* COM: pad of this MgPlayer is driven by the virtual pad */
    /* 0x20 */ M709CTRLOWNER *owner;
    /* 0x24 */ M709VPAD vpad;
} M709PCTRL;
typedef struct M709HumanCtrl_s {
    /* 0x00 */ M709PCTRL base;
    /* 0x48 */ s32 padNo;
} M709HUMANCTRL;
typedef struct M709Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ void *vtbl10; /* event listener */
    /* 0x14 */ s16 model;
    /* 0x16 */ s16 charNo;
    /* 0x18 */ u32 colMask;
    /* 0x1C */ s32 playerNo;
    /* 0x20 */ s32 grp;
    /* 0x24 */ u8 pad24[4];
    /* 0x28 */ s32 unk28; /* random count of narrow hits before unk3C is raised */
    /* 0x2C */ s32 itemType; /* type of the last item touched */
    /* 0x30 */ u8 pad30[8];
    /* 0x38 */ f32 rotY;
    /* 0x3C */ u8 unk3C;
    /* 0x3D */ u8 pad3D[3];
    /* 0x40 */ Vec pos;
    /* 0x4C */ Vec unk4C;
    /* 0x58 */ u8 pad58[0xC];
    /* 0x64 */ MGPLAYER *player;
    /* 0x68 */ M709PCTRL *ctrl; /* owned */
    /* 0x6C */ u32 mot; /* current motion slot (-1: none) */
    /* 0x70 */ M709S16VEC motions;
    /* 0x7C */ M709MODELREC *item;
    /* 0x80 */ s32 wait;
    /* 0x84 */ s32 timer;
    /* 0x88 */ u8 unk88;
    /* 0x89 */ u8 lowerLight;
    /* 0x8A */ u8 pad8A[2];
    /* 0x8C */ char *itemHook;
    /* 0x90 */ s32 unk90;
    /* 0x94 */ s32 introState;
    /* 0x98 */ s32 exitState;
    /* 0x9C */ s32 enterState;
    /* 0xA0 */ s32 spawnState;
    /* 0xA4 */ s32 trapState;
    /* 0xA8 */ s32 trapDir;
    /* 0xAC */ f32 unkAC;
    /* 0xB0 */ M709DELEGATE cb;
} M709PLAYER;
typedef struct M709Camera_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ void *vtbl10; /* event listener */
    /* 0x14 */ u8 pad14[0x24];
    /* 0x38 */ M709LOOKEX look;
    /* 0x60 */ s32 unkCC;
    /* 0x64 */ s32 model;
    /* 0x68 */ u8 pad68[4];
    /* 0x6C */ M709DELEGATE cb; /* object size 0x78 */
} M709CAMERA;
typedef struct M784FnNode_s_735 {
    /* 0x0 */ struct M784FnNode_s_735 *left;
    /* 0x4 */ struct M784FnNode_s_735 *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M784FUNCTOR *key;
} FNNODE_735;
typedef struct M784FnSet_s_735 {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE_735 *root;
    /* 0x8 */ FNNODE_735 *begin;
} FNSET_735;
typedef struct M784EvPair_s_735 {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET_735 set;
} EVPAIR_735;
typedef struct M784EvNode_s_735 {
    /* 0x0 */ struct M784EvNode_s_735 *left;
    /* 0x4 */ struct M784EvNode_s_735 *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR_735 pair;
} EVNODE_735;
typedef struct M784EvMap_s_735 {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE_735 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE_735 *begin;
} EVMAP_735;
typedef struct M784EvHub_s_735 {
    /* 0x00 */ EVMAP_735 map;
    /* 0x10 */ M784VEC queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB_735;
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
typedef struct M782Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M782PTMF;
typedef struct M782Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M782BCAST;
typedef struct M782Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M782VEC;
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
typedef struct M782World_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ void *objs[4];
    /* 0x14 */ M782VEC anims; /* ANIMDATA*, killed in the dtor */
    /* 0x20 */ M782VEC things; /* objects with a virtual dtor at fn_1_1D1B4 */
} M782WORLD;
typedef struct M782Model_s {
    /* 0x0 */ s16 id;
} M782MODEL;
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
typedef struct M781Model_s {
    /* 0x0 */ s16 id;
} M781MODEL;
typedef struct M781Owner2_s {
    /* 0x0 */ M781MODEL *model;
} M781OWNER2;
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
typedef struct M781LNode_s {
    /* 0x0 */ struct M781LNode_s *next;
    /* 0x4 */ struct M781LNode_s *prev;
} LNODE_781;
typedef struct M781Delegate_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M781DELEGATE;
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
#define M784_SET_CB(dst, src) \
    do { \
        M784DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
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
typedef struct M741LNode_s {
    /* 0x0 */ struct M741LNode_s *next;
    /* 0x4 */ struct M741LNode_s *prev;
} LNODE_741;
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
typedef struct M741Particle_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ HU3D_PARTICLE_HOOK cb;
    /* 0x8 */ struct M741Emitter_s *owner;
} M741PARTICLE;
typedef struct M741Emitter_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec dir;
    /* 0x18 */ f32 speed;
    /* 0x1C */ M741PARTICLE part;
    /* 0x28 */ f32 gravity;
} M741EMITTER;
typedef struct M741Lst_s_741 {
    LNODE_741 node;
    M741LSTVTBL *vtbl;
    s32 type;
} M741LST_741;
typedef struct M739Node_s {
    /* 0x0 */ struct M739Node_s *next;
    /* 0x4 */ struct M739Node_s *prev;
} M739NODE;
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
typedef struct M777MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M777MOTENT;
typedef struct M777HookVt_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *dtor;
    /* 0xC */ void (*draw)(struct M777HookObj_s *obj, void *mtx);
} M777HOOKVT;
typedef struct M777HookObj_s {
    /* 0x0 */ s16 id;
    /* 0x4 */ M777HOOKVT *vt;
} M777HOOKOBJ;
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))
typedef struct M745Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M745VEC;
typedef struct M745MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M745MOTENT;
typedef struct M745Bind_s {
    /* 0x0 */ u8 (*fn)(M745MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M745BIND;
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

M701GAMEOBJ *fn_1_0(M701GAMEOBJ *thisP);
M784GAME *fn_1_114(M784GAME *thisP, s16 del);
void fn_1_2B4(M737GAMEOBJ *thisP);
void fn_1_6B0(void);
u8 **fn_1_6D4(u8 **thisP, s16 del);
f32 fn_1_760(f32 sec);
f64 fn_1_A04(f64 sec);
s32 fn_1_A18(s32 sec);
asm void fn_1_A20(void);
asm void fn_1_A28(void);
asm void fn_1_A30(void);
asm void fn_1_A38(void);
M784INTVEC *fn_1_B84(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_C18(M784INTVEC *thisP, s16 del);
struct M752State_s *fn_1_CA4(struct M752State_s *thisP, s16 del);
void fn_1_D80(M752STATE *thisP);
M784INTVEC *fn_1_F2C(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_FC0(M784INTVEC *thisP, s16 del);
void fn_1_117C(void);
void fn_1_11C4(void);
void fn_1_11C8(void);
void fn_1_11CC(void);
M784INTVEC *fn_1_11D0(M784INTVEC *thisP, s16 del);
void fn_1_12CC(M784INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
void fn_1_1684(void);
M784TIMER *fn_1_1898(M784TIMER *thisP, s16 del);
void ObjectSetup(void);
void fn_1_194C(void);
ANIMDATA *fn_1_19CC(s32 dataNum);
void fn_1_257C(void *obj);
M784INTVEC *fn_1_2588(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_261C(M784INTVEC *thisP, s16 del);
M784STATEOBJ *fn_1_26A8(M784STATEOBJ *thisP, s16 del);
void fn_1_2BF4(void);
void fn_1_2BF8(M752WORLD *w);
void fn_1_2CC0(void);
M784INTVEC *fn_1_3914(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_39A8(M784INTVEC *thisP, s16 del);
M751GRAB *fn_1_3A34(M751GRAB *thisP, s16 del);
void fn_1_3B90(void);
M784MODELREC *fn_1_3F64(M784MODELREC *r, s16 del);
void *fn_1_3FC4(void *obj, s16 del);
void fn_1_404C(void *thisP, s32 model, f32 r, f32 g, f32 b);
void fn_1_4168(struct M752Water_s *thisP);
void fn_1_41FC(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
M784INTVEC *fn_1_4624(M784INTVEC *thisP, s16 del);
void fn_1_46A8(M751BYTEVEC *v, u32 n, s8 *val);
asm void fn_1_49CC(void);
asm void fn_1_49D4(void);
asm void fn_1_49DC(void);
asm void fn_1_49E4(void);
asm void fn_1_49EC(void);
M784TIMER *fn_1_49F4(M784TIMER *thisP, s16 del);
M784MARK *fn_1_4A50(M784MARK *thisP, s16 del);
void fn_1_4EE4(void *obj);
M709CAMERA *fn_1_4EF0(M709CAMERA *thisP, s16 del);
void fn_1_4F70(register struct M752Scene_s *thisP);
void fn_1_5528(void);
void fn_1_552C(void);
asm void fn_1_5740(void);
asm void fn_1_5748(void);
ANIMDATA *fn_1_5750(s32 dataNum);
struct M752Cam_s *fn_1_579C(struct M752Cam_s *thisP);
struct M752Cam_s *fn_1_587C(struct M752Cam_s *thisP, s16 del);
void fn_1_58FC(register struct M752Cam_s *thisP);
void fn_1_5950(void);
void fn_1_59C0(void);
void fn_1_59C4(void);
void fn_1_59C8(void);
void fn_1_5B40(void);
asm void fn_1_5D54(void);
asm void fn_1_5D5C(void);
typedef struct M726Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M752WRAP;

typedef struct M726Input_s {
    /* 0x00 */ f32 x; /* stick, -72 .. 72 */
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 mag;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} M752INPUT;

typedef struct M726VPad_s {
    /* 0x00 */ u16 camBit;
    /* 0x04 */ M752WRAP angle; /* heading in [-pi, pi) */
    /* 0x14 */ f32 stickX; /* -10 .. 10 */
    /* 0x18 */ f32 stickY;
    /* 0x1C */ u32 btnDown;
    /* 0x20 */ u32 btn;
} M752VPAD;

typedef struct M726CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M726Ctrl_s *(*dtor)(struct M726Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*getInput)(struct M726Ctrl_s *ctrl, M752INPUT *in);
    /* 0x10 */ void (*unk10)(void);
} M752CTRLVTBL;

typedef struct M726Ctrl_s {
    /* 0x00 */ M752CTRLVTBL *vtbl;
    /* 0x04 */ M752INPUT in;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ MGPLAYER *mgp; /* owner->mgp */
    /* 0x20 */ struct M726Player_s *owner;
    /* 0x24 */ M752VPAD vpad;
} M752CTRL;

#pragma cplusplus on
class M752CtrlInV {
public:
    virtual ~M752CtrlInV() = 0;
    virtual void getInput(M752INPUT *in) = 0;
};
#pragma cplusplus reset

void fn_1_5D64(M752CTRL *self);
M709HUMANCTRL *fn_1_5DD4(M709HUMANCTRL *thisP, M709CTRLOWNER *owner);
void fn_1_5E70(PADCTRL *thisP, PADIN *out);
void fn_1_6240(u8 *thisP);
void fn_1_6268(u8 *thisP);
void fn_1_6328(void);
void fn_1_68F8(void);
void fn_1_68FC(void);
void fn_1_6F78(void);
PADCTRL *fn_1_6F7C(PADCTRL *thisP, s16 del);
ANIMDATA *fn_1_7230(s32 dataNum);
M784INTVEC *fn_1_7484(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_7518(M784INTVEC *thisP, s16 del);
void *fn_1_75A4(void *p, s16 del);
void *fn_1_7604(void *obj, s16 del);
M784INTVEC *fn_1_765C(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_76F0(M784INTVEC *thisP, s16 del);
void fn_1_7888(void *data);
void fn_1_793C(M782WORLD *w);
void fn_1_7A70(void *data);
void fn_1_7D6C(void *data);
void fn_1_7F10(M783VEC *v, Vec *pos, u32 n, Vec *val);
M784VEC *fn_1_84C0(M784VEC *v, s16 del);
void fn_1_854C(M783INTVEC *v);
void fn_1_85A8(void);
M784TIMER *fn_1_87BC(M784TIMER *thisP, s16 del);
void fn_1_9274(u8 *thisP, u32 mot, u8 force, u8 loop, f32 blend);
void fn_1_9360(struct M752Ent_s *thisP, u32 dataNum);
M784INTVEC *fn_1_A9AC(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_AA40(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_AACC(M784INTVEC *thisP, s16 del);
u16 *fn_1_AB50(M709S16VEC *thisP, u32 idx);
void fn_1_ABC8(M737S16VEC *v, u16 *pos, u32 n, u16 *val);
M784CTRLHOLDER *fn_1_AF78(M784CTRLHOLDER *thisP, s16 del);
void *fn_1_AFF4(M709LIST *thisP, s16 del);
void *fn_1_B08C(M709LIST *thisP, s16 del);
void *fn_1_B11C(M781OWNER2 *thisP, s16 del);
void *fn_1_B198(M709LIST *thisP, s16 del);
void fn_1_B220(M709LISTNODE **out, M709LIST *list, M709LISTNODE **first, M709LISTNODE **last);
void fn_1_B788(void);
asm void fn_1_B78C(void);
asm void fn_1_B794(void);
ANIMDATA *fn_1_B79C(s32 dataNum);
void fn_1_B96C(void);
void fn_1_B970(void);
u8 fn_1_B9FC(M784TIMER *thisP);
M784TIMER *fn_1_BB44(M784TIMER *thisP, s16 del);
void fn_1_BBA0(void);
asm void fn_1_BDB4(void);
asm void fn_1_BDBC(void);
void *fn_1_BDC4(void *obj, s16 del);
void *fn_1_BE30(void *obj, s16 del);
void fn_1_BE88(void);
ANIMDATA *fn_1_BE8C(s32 dataNum);
void fn_1_C2E0(register struct M752Standin_s *thisP);
void fn_1_C328(void);
void fn_1_C5F8(void);
void fn_1_C93C(void);
void fn_1_C940(void);
void fn_1_CBAC(void);
void fn_1_D448(void);
void fn_1_DA14(void);
void fn_1_DC6C(void);
void fn_1_DC70(void);
void fn_1_DC74(void *thisP, M709MSG *msg);
void fn_1_DC88(void);
void fn_1_DC8C(void);
ANIMDATA *fn_1_DEB0(s32 dataNum);
M784MARK *fn_1_E020(M784MARK *thisP, s16 del);
void fn_1_E0E0(register struct M752Marker_s *thisP);
void fn_1_E128(void);
void fn_1_E2E8(u8 *thisP);
void fn_1_E32C(M784CTRL *thisP);
void fn_1_E4DC(void);
void fn_1_E4E0(void);
asm void fn_1_E6F4(void);
asm void fn_1_E6FC(void);
asm void fn_1_E704(void);
ANIMDATA *fn_1_E70C(s32 dataNum);
M784MARK *fn_1_E9A8(M784MARK *thisP, s16 del);
void fn_1_EA68(register struct M752ResObj_s *thisP);
void fn_1_EAB0(void);
void fn_1_EAB4(void);
void fn_1_EAE8(void);
void fn_1_EAEC(void);
asm void fn_1_ED00(void);
asm void fn_1_ED08(void);
asm void fn_1_ED10(void);
asm void fn_1_ED18(void);
M751TRAIL *fn_1_ED20(M751TRAIL *thisP);
M784SPOT *fn_1_EDA4(M784SPOT *thisP, s16 del);
void fn_1_EE48(void);
void fn_1_EE4C(M751TRAIL *thisP, Mtx mtx);
void fn_1_EE78(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M751SPRAY *fn_1_F0E8(M751SPRAY *thisP, s16 del);
void fn_1_F8FC(M751FX *thisP, Vec *pos, f32 scale);
void fn_1_FD00(M751FX *thisP);
void fn_1_FD0C(M751SPRAY *thisP, s32 cam);
void fn_1_FD48(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M784PARTICLE *fn_1_FFA0(M784PARTICLE *thisP, s16 del);
void fn_1_10018(void);
void fn_1_1001C(M751FXOBJ *thisP, HU3D_PARTICLE_DATA *d);
void fn_1_107FC(M751FXOBJ *thisP);
void fn_1_10808(M751FXOBJ *thisP, s32 cam);
void fn_1_10844(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M784PARTICLE *fn_1_10A90(M784PARTICLE *thisP, s16 del);
void fn_1_10B08(void);
void fn_1_113AC(M751FXOBJ *thisP);
void fn_1_113B8(HU3D_MODEL *model, Mtx mtx);
void *fn_1_114F4(void *obj, s16 del);
void fn_1_115FC(M751SHADOW *thisP, s32 cam);
void fn_1_11634(u8 *thisP);
void fn_1_11C38(HU3D_MODEL *model, Mtx mtx);
void *fn_1_11DD0(void *obj, s16 del);
void fn_1_11FBC(M751RINGS *thisP, Mtx cam);
void fn_1_12478(HU3D_MODEL *model, Mtx mtx);
void *fn_1_125DC(void *obj, s16 del);
void fn_1_12664(M751SHADOW *thisP, Vec *pos);
void fn_1_12680(M751SHADOW *thisP, s32 cam);
void fn_1_126B8(u8 *e, f32 speed);
void fn_1_126F8(void);
void fn_1_126FC(M751SHADOW *thisP, u8 show);
void fn_1_12750(u8 *e, f32 speed);
M784SPOT *fn_1_12C18(M784SPOT *thisP, s16 del);
void fn_1_12CBC(void);
void fn_1_1300C(void);
asm void fn_1_13220(void);
asm void fn_1_13228(void);
asm void fn_1_13230(void);
asm void fn_1_13238(void);
void fn_1_13240(s32 *arr, s32 n);
void fn_1_132F4(s32 *out);
void fn_1_133D0(s32 *out);
void fn_1_134AC(s32 *out);
void fn_1_13588(s32 *out);
void fn_1_13644(s32 *first, s32 *last);
void fn_1_138A8(s32 *a, s32 *b, s32 *c);
s32 *fn_1_13998(s32 *first, s32 *last, M783CMP *cmp);
s32 *fn_1_13CC4(s32 *first, s32 *last, M783CMP *cmp);
void fn_1_140AC(s32 *first, s32 *last);
HU3D_CAMERA *fn_1_1414C(u16 mask);
M784SNDVIEW *fn_1_141B0(u16 mask);
f32 fn_1_14214(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view);
s32 fn_1_14368(f32 dist);
s16 fn_1_1445C(f32 *x, s32 *range);
s32 fn_1_1454C(s32 id);
void fn_1_14574(s32 id);
void fn_1_1459C(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_145C8(void);
void fn_1_145CC(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_1462C(s32 layout);
s32 fn_1_14A54(u16 mask, Vec *pos);
s16 fn_1_14BD8(u16 mask, Vec *pos);
void fn_1_14E70(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_15250(u16 mask, s32 id, Vec *pos);
void fn_1_15510(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_157D8(u16 mask, s32 id, Vec *pos);
void fn_1_15BD0(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_15FD0(u16 mask, s32 id, Vec *pos);
s32 fn_1_16560(u16 mask, s32 id, Vec *pos);
void fn_1_16700(u16 mask, s32 charNo, Vec *pos);
void fn_1_16898(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_16CE4(s32 id, s16 pitch);
void fn_1_16D1C(void);
SPRCACHE *fn_1_16D9C(SPRCACHE *m, s16 del);
void fn_1_16E20(void);
ANIMDATA *fn_1_16EBC(s32 id);
void fn_1_16F7C(void);
void fn_1_16FFC(void);
void fn_1_17098(s32 *ids, s32 count);
ANIMDATA *fn_1_17188(s32 id);
void fn_1_17264(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
REGMAP_784 *fn_1_173AC(REGMAP_784 *m, s16 del);
RPAIR *fn_1_17428(RMAP *m, s32 *key);
SPRNODE_781 *fn_1_17550(SPRNODE_781 **out, SPRCACHE_781 *m, s32 *key);
void fn_1_1765C(FNSET_784 *s, FNNODE_784 *n);
void *fn_1_17ABC(void *p);
void *fn_1_17AC4(void *p);
void fn_1_17AC8(SPRCACHE *m, u8 *cmp, u8 *cmp2);
REGNODE_737 *fn_1_17B08(REGMAP_737 *m, REGNODE_737 *parent, volatile u8 left, volatile u8 upd, REGPAIR_737 *pair);
void fn_1_17C70(SPRNODE *x, SPRNODE *root);
void fn_1_180B0(SPRNODE *x, SPRNODE **root);
void fn_1_18178(SPRNODE *x, SPRNODE **root);
M784TIMER *fn_1_18240(M784TIMER *thisP, s16 del);
void fn_1_1829C(void *p);
void fn_1_182A0(void *p);
void fn_1_182A4(void *alloc, void *p, s32 n);
void fn_1_182CC(void *alloc, void *p);
void *fn_1_182D0(s32 size);
void fn_1_18354(void);
void fn_1_18420(void *object, void *dtor, void **regmem);
void fn_1_18448(void);
asm s32 fn_1_184A8(M751DELEGATE *m);
asm s32 fn_1_184D8(M751DELEGATE *a, M751DELEGATE *b);
asm void fn_1_18514(void);
asm void fn_1_18548(void);
asm void __ptmf_scall(void);
asm void fn_1_185A4(void);
M784DELEGATE *fn_1_185CC(s32 adj, M784DELEGATE *src, M784DELEGATE *dst);
void *fn_1_185F0(u32 size);
void *fn_1_18670(u32 size);
void fn_1_186F0(void *ptr);
void fn_1_18754(void *ptr);
void *fn_1_187B8(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_1884C(void *volatile mem, s32 size);
void fn_1_1889C(OPHEAP *h, void *p);
void fn_1_18980(OPHEAP *h, HEAPBLK *blk);
void fn_1_189C4(OPHEAP *h, void *base0, s32 size);
void *fn_1_18A3C(OPHEAP *h, u32 n);
HEAPBLK *fn_1_18AA4(OPHEAP *h, s32 size);
M709VPAD *fn_1_18AFC(M709VPAD *o, u16 camBit, f32 v);
u8 *fn_1_18B90(u8 *thisP, s16 del);
void fn_1_18BDC(ANGLEOBJ *thisP, f32 a);
void fn_1_18C44(ANGLEOBJ *thisP, u32 btn);
void fn_1_18C54(ANGLEOBJ *thisP, u32 btn);
void fn_1_18C64(ANGLEOBJ *thisP);
void fn_1_18C74(ANGLEOBJ *thisP);
void fn_1_18C84(ANGLEOBJ *thisP);
void fn_1_18C94(M709VPAD *o, Vec *dir, f32 speed);
void fn_1_18EC4(ANGLEOBJ *thisP, MGPLAYER *player);
void fn_1_19060(ANGLEOBJ *o);
void fn_1_190AC(M737WRAP *w, f32 t);
f32 fn_1_190E8(M709WRAP *w, f32 d);
void fn_1_19124(M709WRAP *w, f32 target, f64 rate);
f32 fn_1_19198(M737WRAP *w, f32 t);
f32 fn_1_19234(M709WRAP *w);
M709WRAP *fn_1_1923C(M709WRAP *r, f32 a, f32 b, f32 v);
f32 fn_1_193A0(M709WRAP *w, f32 a, f32 b);
void fn_1_195B8(M784LOOK *look, f32 pitch, f32 yaw);
void fn_1_1967C(M784LOOK *look, f32 pitch);
void fn_1_198D4(M784LOOK *look, f32 roll);
void fn_1_19940(M784LOOK *look);
void fn_1_1999C(M784LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_19A44(M784LOOK *look, Mtx m);
void fn_1_19A98(M784LOOK *look, Vec *v);
void fn_1_19B00(M784LOOK *look, Vec *d);
void fn_1_19B54(void *p);
void fn_1_19BE8(M784LOOK *look, Vec *pos);
void fn_1_19C54(M784LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_19D0C(M784CAMENT *e, u16 bit);
void fn_1_19D4C(M737CAMENT *e, u16 bit);
void fn_1_19D8C(M784LOOK *look);
f32 fn_1_19DC4(M784LOOK *look, void *b, M784VEC *list);
M784SOLVE *fn_1_19E90(M784SOLVE *s, s16 del);
f32 fn_1_19F5C(M784LOOK *look, void *b, void *target);
M784INTVEC *fn_1_1A098(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_1A12C(M784INTVEC *thisP, s16 del);
void fn_1_1A1B8(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr);
s32 fn_1_1A248(M784SOLVE *s, M784LOOK *look, M784VEC *arr);
void fn_1_1A410(M783SOLVE *s, M783VPORT *vp);
void fn_1_1A5B0(M783SOLVE *s);
void fn_1_1A888(M784SOLVE *s);
void fn_1_1A95C(M784SOLVE *s, void *b);
void fn_1_1AC6C(M784SOLVE *s, M784LOOK *look);
void fn_1_1AD34(M784VPORT *v);
void fn_1_1ADC8(M784VPORT *v, u16 bit);
void fn_1_1AE40(M784VPORT *v, u16 bit);
void fn_1_1AE98(M783VEC *v, u32 n, s32 *valp);
void fn_1_1AF90(M783VEC *v, u32 n);
void fn_1_1B0C4(M784VEC *v, u32 n);
void fn_1_1B2E8(M709LOOK *look, M709POSE *pose);
void fn_1_1B388(M784LOOK *look, M784POSE *pose);
void fn_1_1B3EC(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t);
void fn_1_1B4FC(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t);
M784CAMMOTION *fn_1_1B66C(M784CAMMOTION *thisP, s32 dataNum, u16 bit);
M784CAMMOTION *fn_1_1B704(M784CAMMOTION *thisP, s16 del);
void fn_1_1B794(M784CAMMOTION *thisP, u16 bit);
void fn_1_1B820(M784CAMMOTION *thisP, u16 bit);
void fn_1_1B87C(M784CAMMOTION *thisP);
s32 fn_1_1B8D0(M784CAMMOTION *thisP);
f32 fn_1_1B904(M784CAMMOTION *thisP);
void fn_1_1B97C(M784CAMMOTION *thisP);
asm void fn_1_1B9DC(void);
asm void fn_1_1B9E4(void);
M784MODELREC *fn_1_1B9EC(M784MODELREC *thisP, s16 del);
void fn_1_1BA44(void);
void fn_1_1BA48(void);
void *fn_1_1BA4C(void *p);
void fn_1_1BAB0(void);
void fn_1_1BAB4(M784LOOK *dst, M784LOOK *src);
typedef struct M784PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M784QENT *data;
    /* 0xC */ u8 cmp;
} M784PQ;

M784EVHUB * fn_1_1BB14(M784EVHUB *p);
void *fn_1_1BBCC(void *p, s16 del);
void *fn_1_1BC34(void *p, s16 del);
void *fn_1_1BC94(void *obj, s16 del);
SPRCACHE *fn_1_1BCEC(SPRCACHE *m, s16 del);
u8 *fn_1_1BD70(u8 *p, s16 del);
void fn_1_1BE3C(EVMAP_737 *m, s32 key, FUNCTOR *f);
EVPAIR_784 *fn_1_1BFE8(EVPAIR_784 *p, s16 del);
EVPAIR_784 *fn_1_1C07C(EVPAIR_784 *p, s16 del);
void fn_1_1C110(EVMAP_784 *m, M784FUNCTOR *f);
void *fn_1_1C1A0(void *self);
void *fn_1_1C274(void *self, s16 del);
void fn_1_1C378(void);
void fn_1_1C448(EVHUB *volatile hub, M781QMSG *msg);
s32 fn_1_1C610(M781FUNCTOR *volatile f, void *volatile arg);
void fn_1_1C650(M781QMSG *msg, f32 delay);
void *fn_1_1C8CC(void *p);
void *fn_1_1C8E8(void *p, s16 del);
void fn_1_1C9D4(void *f, s32 key);
void fn_1_1CA28(s32 a, s32 b, s32 *c, f32 delay);
void fn_1_1CCEC(s32 a, s32 b, f32 delay);
REGMAP_784 *fn_1_1CFA4(REGMAP_784 *m, s16 del);
REGMAP_784 *fn_1_1D020(REGMAP_784 *m, s16 del);
u8 fn_1_1D09C(FNSET_784 *s, M784FUNCTOR **key);
EVNODE_781 **fn_1_1D138(EVNODE_781 **out, EVMAP_781 *m, s32 *key);
void fn_1_1D244(void *itp);
void fn_1_1D2FC(EVMAP_784 *m, EVNODE_784 *n);
void *fn_1_1DAC4(void *p);
void *fn_1_1DACC(void *p);
void *fn_1_1DAD0(void *p);
void *fn_1_1DAD8(void *p);
REGINS *fn_1_1DADC(REGINS *out, REGMAP_737 *m, REGPAIR_737 *pair);
void fn_1_1DC30(void *pv, u8 *a, u8 *b);
void fn_1_1DC70(FNSET_784 *s, FNNODE_784 *n);
FNINS *fn_1_1E0D0(FNINS *out, FNSET_737 *s, M737FUNCTOR **key);
FNSET_737 *fn_1_1E20C(FNSET_737 *dst, FNSET_737 *src);
void fn_1_1E310(FNSET_737 *s, u8 *a, u8 *b);
FNNODE_781 **fn_1_1E350(FNNODE_781 **out, FNSET_781 *s, M781FUNCTOR **key);
EVNODE_737 *fn_1_1E438(EVMAP_737 *m, EVNODE_737 *parent, u8 left, u8 upd, EVPAIR_737 *pair);
FNNODE_737 *fn_1_1E578(FNSET_737 *s, FNNODE_737 *parent, u8 left, u8 upd, M737FUNCTOR **key);
FNNODE_783 *fn_1_1E6C4(FNSET_783 *dst, FNNODE_783 *src);
void fn_1_1EDB4(u32 *p, u8 red);
void fn_1_1EDE0(M783TNODE *n, u8 red);
u8 fn_1_1EE0C(M783TNODE *n);
void fn_1_1EE3C(u32 *obj, u32 val);
void fn_1_1EE50(FNSET_716 *s, FNNODE_716 **it);
void fn_1_1EF8C(SPRNODE_781 *z, SPRNODE_781 *root);
EVPAIR_737 *fn_1_1FD6C(EVPAIR_737 *out, s32 key, FNSET_737 *set);
void *fn_1_1FDC4(void *sv, s16 del);
M784TIMER *fn_1_1FE48(M784TIMER *thisP, s16 del);
void *fn_1_1FEA4(void **thisP, s16 del);
f32 fn_1_1FEFC(f32 x);
void fn_1_1FF14(void *p);
void fn_1_1FF18(void *p);
void *fn_1_1FF1C(void *p);
void fn_1_1FF20(void *p);
void fn_1_1FF24(void *p);
void fn_1_1FF28(void *alloc, void *p, s32 n);
void fn_1_1FF50(void *alloc, void *p);
void fn_1_1FF54(void *alloc, void *p, s32 n);
void fn_1_1FF7C(void *alloc, void *elem);
void fn_1_1FFA8(void *alloc, void *dstv, void *srcv);
EVPAIR_784 *fn_1_1FFFC(EVPAIR_784 *dst, EVPAIR_784 *src);
FNSET_784 *fn_1_20048(FNSET_784 *dst, FNSET_784 *src);
void fn_1_20084(void *alloc, s32 *dst, s32 *src);
void *fn_1_200B8(void *alloc, u32 n, void *hint);
M784VEC *fn_1_2011C(M784VEC *v, s16 del);
void fn_1_201A8(M784VEC *vp);
void fn_1_20204(M783PQ *q, M783QENT *first, M783QENT *volatile last, u8 *a);
void fn_1_20384(M783PQ *v, M783QENT *volatile pos, u32 n, M783QENT *val);
void fn_1_20A88(M737VEC *qv);
void fn_1_20B0C(M783PQ *qv, M783QENT *volatile ent);
void *fn_1_20BA0(M783PQ *v, u8 *volatile cmp, M783PQ *src);
void fn_1_20C84(M783QENT *first, M783QENT *last, u8 *cmp);
void fn_1_20DAC(M783QENT *first, M783QENT *last, u8 *cmp);
void fn_1_20ED0(M783QENT *first, M783QENT *last, u8 *cmp);
void fn_1_21058(M783QENT *first, s32 len, s32 hole, M783QENT *val, u8 *cmp);
s32 fn_1_21144(s32 a, s32 b);
void fn_1_2114C(char *msg);
M783OBJ *fn_1_21188(M783OBJ *thisP, s32 volatile type);
void *fn_1_2120C(void *obj, s16 del);
void *fn_1_21264(void *obj, s16 del);
M701REG *fn_1_212D0(M701REG *thisP);
SPRCACHE *fn_1_2135C(SPRCACHE *m, s16 del);
void *fn_1_213E0(void *p, s16 del);
void fn_1_2160C(M782REG *reg, M782OBJ *obj);
void fn_1_216F4(void *volatile obj);
void fn_1_21728(M783REG *reg, M783TPAIR *pair);
void fn_1_21894(void);
void fn_1_21A44(s32 key, void (*fn)(void));
void fn_1_21B4C(s32 key, void (*fn)(void));
LNODE *fn_1_21C54(s32 key);
s32 fn_1_21CE0(s32 key);
void fn_1_21DD4(s32 key, M782VEC *vec);
REGMAP_784 *fn_1_21F04(REGMAP_784 *m, s16 del);
SPRCACHE *fn_1_21F80(SPRCACHE *m, s16 del);
REGMAP_784 *fn_1_22004(REGMAP_784 *m, s16 del);
SPRNODE_781 *fn_1_22080(SPRNODE_781 **out, SPRCACHE_781 *m, s32 *key);
RPAIR *fn_1_2218C(RMAP *m, s32 *key);
u8 fn_1_222B4(RMAP *m, s32 *key);
SPRNODE_781 *fn_1_223F8(SPRNODE_781 **out, SPRCACHE_781 *m, s32 *key);
void fn_1_22504(FNSET_784 *s, FNNODE_784 *n);
void *fn_1_22964(void *p);
void *fn_1_2296C(void *p);
REGINS *fn_1_22970(REGINS *out, REGMAP_737 *m, REGPAIR_737 *pair);
void fn_1_22AC4(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_22B04(FNSET_784 *s, FNNODE_784 *n);
void *fn_1_22F64(void *p);
void *fn_1_22F6C(void *p);
REGINS *fn_1_22F70(REGINS *out, REGMAP_737 *m, REGPAIR_737 *pair);
void fn_1_230C4(SPRCACHE *m, u8 *cmp, u8 *cmp2);
REGNODE_737 *fn_1_23104(REGMAP_737 *m, REGNODE_737 *parent, volatile u8 left, volatile u8 upd, REGPAIR_737 *pair);
REGNODE_737 *fn_1_2326C(REGMAP_737 *m, REGNODE_737 *parent, volatile u8 left, volatile u8 upd, REGPAIR_737 *pair);
void fn_1_233D4(FNSET_716 *s, FNNODE_716 **it);
M784TIMER *fn_1_23510(M784TIMER *thisP, s16 del);
void fn_1_2356C(M782LNODE *head, void (*f)(void *));
void *fn_1_2365C(void *obj, s16 del);
void fn_1_236B4(void *p);
void fn_1_236B8(void *p);
void fn_1_236BC(void *p);
void fn_1_236C0(void *p);
void fn_1_236C4(void *alloc, void *p, s32 n);
void fn_1_236EC(void *alloc, void *p);
void fn_1_236F0(void *alloc, void *p, s32 n);
void fn_1_23718(void *alloc, void *p);
void *fn_1_2371C(M751HOOK *thisP);
void *fn_1_23770(M784HOOK *thisP, s16 del);
void fn_1_237E4(HU3D_MODEL *model, void *mtx);
void fn_1_23828(M782LNODE *n);
void *fn_1_23834(LNODE *n, s16 del);
void fn_1_23898(M782LNODE *n);
void fn_1_238BC(LNODE *n, LNODE *pos);
void fn_1_238EC(M782LNODE *n, M782LNODE *pos);
void fn_1_2391C(M782LNODE *a, M782LNODE *b);
void fn_1_239A4(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_23A5C(LSNCMP cmp, LSN *volatile head);
LSN *fn_1_24104(LSN *a);
LSN *fn_1_24158(LSNCMP cmp, LSN *a, LSN *b);
void fn_1_24204(s32 bit);
u8 fn_1_2429C(void);
void fn_1_24328(void);
void fn_1_24398(void);
s32 fn_1_24460(void);
void fn_1_24470(void);
void *fn_1_244C8(void *obj, s16 del);
GAMESHELL *fn_1_24520(GAMESHELL *thisP);
GAMESHELL *fn_1_245A4(GAMESHELL *thisP, s16 del);
void fn_1_246AC(GAMESHELL *volatile shell, s32 objMax, s32 prio);
void fn_1_24730(GAMESHELL *volatile shell);
void fn_1_24798(void);
void fn_1_247AC(OMOBJ *obj);
void fn_1_24850(GAMESHELL *shell);
void fn_1_248BC(OMOBJ *obj);
void fn_1_249B8(s32 player);
s32 fn_1_24A2C(s32 player);
void fn_1_24AA0(void);
void fn_1_24B00(void);
u8 fn_1_24B60(void);
void fn_1_24BDC(void);
void fn_1_24DBC(s32 volatile record);
void fn_1_24E3C(void);
void fn_1_24E68(void);
void fn_1_24E94(void);
void fn_1_24EB8(void);
void fn_1_24EBC(void *thread);
void fn_1_24F1C(void *thread);
M784TIMER *fn_1_24F7C(M784TIMER *thisP, s16 del);
void fn_1_24FD8(void);
void fn_1_25058(void);
void fn_1_2505C(M784MODELREC *thisP);
M784MODELREC *fn_1_250D8(M784MODELREC *thisP, void *data);
M777MODEL *fn_1_25174(M777MODEL *m, s32 arg);
void fn_1_251B8(M777MODEL *m, s32 dataNum);
void *fn_1_25258(M751MODELREC *thisP, void *fn);
s32 fn_1_252F4(s32 n);
M784MODELREC *fn_1_25360(M784MODELREC *thisP, s32 charNo, s32 kind);
M784MODELREC *fn_1_25474(M784MODELREC *thisP, M784MODELREC *volatile src);
M777MODEL *fn_1_25524(M777MODEL *m, M777MODEL *src);
s16 fn_1_255D8(M784MODELREC *thisP, s16 id);
void fn_1_25620(M784MODELREC *thisP, s32 attr);
void fn_1_25658(M777MODEL *m, u32 attr);
u32 fn_1_25690(M784MODELREC *thisP);
void fn_1_256C4(M784MODELREC *thisP, f32 *src);
void fn_1_25740(M784MODELREC *thisP, Vec *v);
Vec *fn_1_25788(M784MODELREC *thisP, Vec *v);
void fn_1_257D0(M784MODELREC *thisP, Vec *v);
Vec *fn_1_25818(M784MODELREC *thisP, Vec *v);
void fn_1_25860(M784MODELREC *thisP, f32 y);
f32 fn_1_258B0(M784MODELREC *thisP);
void fn_1_258EC(M784MODELREC *thisP, Vec *v);
void fn_1_25934(M784MODELREC *thisP, f32 s);
void fn_1_2597C(M784MODELREC *thisP, f32 lvl);
void fn_1_259B4(M784MODELREC *thisP, s16 layer);
void fn_1_259EC(M751MODELREC *thisP, u16 bit);
u8 fn_1_25A24(M784MODELREC *thisP, u16 bit);
void fn_1_25A70(M782MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color);
s32 fn_1_25AD8(M782MODEL *m, u8 dynamicF);
void fn_1_25B1C(M784MODELREC *thisP, Vec *v);
void fn_1_25B60(M751MODELREC *thisP, void *p);
Mtx *fn_1_25B80(M784MODELREC *thisP);
void fn_1_25BA0(M784MODELREC *thisP, Mtx src);
void fn_1_25C08(M784MODELREC *thisP, char *objName, Mtx mtx);
M784NODE *fn_1_25C4C(M784MODELREC *thisP, const char *name);
void fn_1_25C98(M784MODELREC *thisP, M784VEC *out);
void fn_1_25D44(M784MODELREC *thisP, M784VEC *out, char *name);
M784INTVEC *fn_1_25DDC(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_25E70(M784INTVEC *thisP, s16 del);
void fn_1_25EFC(M784MODELREC *thisP, M784VEC *out, M784VEC *names);
void fn_1_26078(M784MODELREC *thisP);
void fn_1_260A8(M784MODELREC *thisP, char *objName);
void fn_1_2610C(M784MODELREC *thisP, char *objName);
void fn_1_26170(M784MODELREC *thisP);
void fn_1_261A0(M784MODELREC *thisP);
void fn_1_261D0(M784MODELREC *thisP, char *objName);
void fn_1_26208(M784MODELREC *thisP);
void fn_1_26238(M784MODELREC *thisP, char *objName);
void fn_1_2629C(M784MODELREC *thisP, char *objName);
void fn_1_262FC(M784MODELREC *thisP, char *objName);
void fn_1_2635C(M784MODELREC *thisP, char *objName);
void fn_1_263F0(M784MODELREC *thisP, char *objName);
Vec *fn_1_26484(M784MODELREC *thisP, char *objName, Vec *out);
void fn_1_264D4(M784MODELREC *thisP, f32 t);
void fn_1_2650C(M784MODELREC *thisP, f32 t);
void fn_1_26544(M777MODEL *m, f32 time);
void fn_1_2657C(M784MODELREC *thisP, f32 start, f32 end);
f32 fn_1_265F4(M784MODELREC *thisP);
f32 fn_1_26678(M784MODELREC *thisP);
f32 fn_1_266AC(M784MODELREC *thisP);
f32 fn_1_266E0(M784MODELREC *thisP);
f32 fn_1_26714(M784MODELREC *thisP);
f32 fn_1_26748(M777MODEL *m);
void fn_1_2677C(M784MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_26884(M784MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_26924(M784MODELREC *thisP);
s32 fn_1_2698C(M784MODELREC *thisP);
u8 fn_1_26AB4(M784MODELREC *thisP);
void fn_1_26AF8(M784MODELREC *thisP);
void fn_1_26B28(M784MODELREC *thisP);
void fn_1_26B58(M784MODELREC *thisP, char *objName, u32 attr);
void fn_1_26B98(M784MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_26BD8(M784MODELREC *thisP);
void fn_1_26C08(M784MODELREC *thisP, char *objName, s16 dst);
void fn_1_26C5C(void);
void fn_1_26C70(void);
void **fn_1_26C84(M784VEC *v, void **it);
M777MODEL2 *fn_1_26D14(M777MODEL2 *m, M777MODEL *src);
void *fn_1_26D80(void *p, s16 del);
void *fn_1_26DE0(void *obj, s16 del);
M777MODEL2 *fn_1_26E38(M777MODEL2 *m, M777MODEL *src);
void * fn_1_26EA4(M777MODEL2 *m, s16 del);
void fn_1_26F30(M777MODEL2 *c, u32 key);
void fn_1_26FCC(M777MODEL2 *c, u32 *keys, s32 n);
void fn_1_27090(M777MODEL2 *c, u32 key, s32 attr);
void fn_1_27184(M777MODEL2 *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_27298(M777MODEL2 *c, u32 key);
void fn_1_27310(M777MODEL2 *c, u32 key, u32 attr);
void fn_1_273E0(M784CHAR *c, u32 key, u16 attr);
s32 fn_1_2741C(M777MODEL2 *volatile c);

u32 fn_1_27460(M745MOTENT *e, u32 key);
s16 fn_1_27474(M745MOTMODEL *c, u32 volatile key);
void fn_1_275F0(M783CHARMOTVEC *v, M783MOTENT *volatile pos, u32 n, M783MOTENT *val);
M784VEC *fn_1_27C28(M784VEC *v, s16 del);
void fn_1_27CB4(M783CHARMOTVEC *v);
void fn_1_27D10(M784MT *r, u32 seed);
void fn_1_27D84(M784MT *r, u32 *key, u32 len);
u32 fn_1_27F48(M784MT *r);
u32 fn_1_280D4(M784MT *r);
f32 fn_1_2826C(M784MT *r);
f32 fn_1_28430(M784MT *r);
f32 fn_1_285F4(M784MT *r);
f64 fn_1_287C8(M751MT *r);
f32 fn_1_28B40(M784MT *r);
void fn_1_28D10(u32 seed);
s32 fn_1_28D40(void);
s32 fn_1_28D68(s32 n);
f32 fn_1_28DC4(void);
f32 fn_1_28DEC(f32 scale);
f32 fn_1_28E24(f32 a, f32 b);
void fn_1_28E74(void);
/* unknown prototype: C_MTXLookAt <- m784DLL:C_MTXLookAt */
/* unknown prototype: C_QUATMtx <- m784DLL:C_QUATMtx */
/* unknown prototype: C_QUATSlerp <- m784DLL:C_QUATSlerp */
/* unknown prototype: CharModelAttrSet <- m709DLL:CharModelAttrSet */
/* unknown prototype: CharModelCreate <- m784DLL:CharModelCreate */
/* unknown prototype: CharModelKill <- m745DLL:CharModelKill */
/* unknown prototype: CharModelVoicePanSet <- m781DLL:CharModelVoicePanSet */
/* unknown prototype: CharModelVoiceVolSet <- m784DLL:CharModelVoiceVolSet */
/* unknown prototype: CharMotionCreate <- m737DLL:CharMotionCreate */
/* unknown prototype: CharMotionSet <- m709DLL:CharMotionSet */
/* unknown prototype: CharMotionShiftSet <- m709DLL:CharMotionShiftSet */
/* unknown prototype: CharMotionSpeedSet <- m709DLL:CharMotionSpeedSet */
s16 GMesCreate(s16 mesNo, ...);
u8 GMesStatGet(s16 id);
/* unknown prototype: GXBegin <- m751DLL:GXBegin */
/* unknown prototype: GXClearVtxDesc <- m751DLL:GXClearVtxDesc */
/* unknown prototype: GXLoadPosMtxImm <- m751DLL:GXLoadPosMtxImm */
/* unknown prototype: GXSetAlphaCompare <- m751DLL:GXSetAlphaCompare */
/* unknown prototype: GXSetAlphaUpdate <- m751DLL:GXSetAlphaUpdate */
/* unknown prototype: GXSetBlendMode <- m751DLL:GXSetBlendMode */
/* unknown prototype: GXSetChanCtrl <- m751DLL:GXSetChanCtrl */
/* unknown prototype: GXSetColorUpdate <- m751DLL:GXSetColorUpdate */
/* unknown prototype: GXSetNumChans <- m751DLL:GXSetNumChans */
/* unknown prototype: GXSetNumIndStages <- m751DLL:GXSetNumIndStages */
/* unknown prototype: GXSetNumTevStages <- m751DLL:GXSetNumTevStages */
/* unknown prototype: GXSetNumTexGens <- m751DLL:GXSetNumTexGens */
/* unknown prototype: GXSetTevAlphaIn <- m751DLL:GXSetTevAlphaIn */
/* unknown prototype: GXSetTevAlphaOp <- m751DLL:GXSetTevAlphaOp */
/* unknown prototype: GXSetTevColor <- m751DLL:GXSetTevColor */
/* unknown prototype: GXSetTevColorIn <- m751DLL:GXSetTevColorIn */
/* unknown prototype: GXSetTevColorOp <- m751DLL:GXSetTevColorOp */
/* unknown prototype: GXSetTevDirect <- m751DLL:GXSetTevDirect */
/* unknown prototype: GXSetTevOrder <- m751DLL:GXSetTevOrder */
/* unknown prototype: GXSetTexCoordGen2 <- m751DLL:GXSetTexCoordGen2 */
/* unknown prototype: GXSetTexCoordScaleManually <- m751DLL:GXSetTexCoordScaleManually */
/* unknown prototype: GXSetVtxAttrFmt <- m751DLL:GXSetVtxAttrFmt */
/* unknown prototype: GXSetVtxDesc <- m751DLL:GXSetVtxDesc */
/* unknown prototype: GXSetZCompLoc <- m751DLL:GXSetZCompLoc */
/* unknown prototype: GXSetZMode <- m751DLL:GXSetZMode */
/* unknown prototype: GwPlayer <- m784DLL:GwPlayer */
/* unknown prototype: GwPlayerConf <- m709DLL:GwPlayerConf */
/* unknown prototype: GwSystem <- m784DLL:GwSystem */
/* unknown prototype: Hu3DBGColorSet <- m709DLL:Hu3DBGColorSet */
/* unknown prototype: Hu3DCamera <- m784DLL:Hu3DCamera */
/* unknown prototype: Hu3DCameraCreate <- m709DLL:Hu3DCameraCreate */
/* unknown prototype: Hu3DCameraMotionOff <- m784DLL:Hu3DCameraMotionOff */
/* unknown prototype: Hu3DCameraMotionOn <- m784DLL:Hu3DCameraMotionOn */
/* unknown prototype: Hu3DCameraMotionStart <- m784DLL:Hu3DCameraMotionStart */
/* unknown prototype: Hu3DCameraPerspectiveGet <- m784DLL:Hu3DCameraPerspectiveGet */
/* unknown prototype: Hu3DCameraPerspectiveSet <- m784DLL:Hu3DCameraPerspectiveSet */
/* unknown prototype: Hu3DCameraPosGet <- m709DLL:Hu3DCameraPosGet */
/* unknown prototype: Hu3DCameraPosSetV <- m784DLL:Hu3DCameraPosSetV */
/* unknown prototype: Hu3DData <- m751DLL:Hu3DData */
/* unknown prototype: Hu3DGLightParamGet <- m782DLL:Hu3DGLightParamGet */
/* unknown prototype: Hu3DHookFuncCreate <- m751DLL:Hu3DHookFuncCreate */
/* unknown prototype: Hu3DJointMotion <- m777DLL:Hu3DJointMotion */
/* unknown prototype: Hu3DModelAttrGet <- m784DLL:Hu3DModelAttrGet */
/* unknown prototype: Hu3DModelAttrReset <- m751DLL:Hu3DModelAttrReset */
/* unknown prototype: Hu3DModelAttrSet <- m784DLL:Hu3DModelAttrSet */
/* unknown prototype: Hu3DModelCameraCreate <- m784DLL:Hu3DModelCameraCreate */
/* unknown prototype: Hu3DModelCameraInfoSet <- m784DLL:Hu3DModelCameraInfoSet */
/* unknown prototype: Hu3DModelCameraSet <- m751DLL:Hu3DModelCameraSet */
/* unknown prototype: Hu3DModelCreate <- m784DLL:Hu3DModelCreate */
/* unknown prototype: Hu3DModelHookReset <- m784DLL:Hu3DModelHookReset */
/* unknown prototype: Hu3DModelHookSet <- m784DLL:Hu3DModelHookSet */
/* unknown prototype: Hu3DModelKill <- m751DLL:Hu3DModelKill */
/* unknown prototype: Hu3DModelLayerSet <- m784DLL:Hu3DModelLayerSet */
/* unknown prototype: Hu3DModelLightIdGet <- m782DLL:Hu3DModelLightIdGet */
/* unknown prototype: Hu3DModelLightInfoSet <- m782DLL:Hu3DModelLightInfoSet */
/* unknown prototype: Hu3DModelLink <- m784DLL:Hu3DModelLink */
/* unknown prototype: Hu3DModelMotionAttrGet <- m784DLL:Hu3DModelMotionAttrGet */
/* unknown prototype: Hu3DModelObjMtxGet <- m784DLL:Hu3DModelObjMtxGet */
/* unknown prototype: Hu3DModelObjPosGet <- m784DLL:Hu3DModelObjPosGet */
/* unknown prototype: Hu3DModelObjPtrGet <- m784DLL:Hu3DModelObjPtrGet */
/* unknown prototype: Hu3DModelPosGet <- m784DLL:Hu3DModelPosGet */
/* unknown prototype: Hu3DModelPosSet <- m784DLL:Hu3DModelPosSet */
/* unknown prototype: Hu3DModelRotGet <- m784DLL:Hu3DModelRotGet */
/* unknown prototype: Hu3DModelRotSet <- m784DLL:Hu3DModelRotSet */
/* unknown prototype: Hu3DModelScaleSet <- m784DLL:Hu3DModelScaleSet */
/* unknown prototype: Hu3DModelShadowMapObjSet <- m784DLL:Hu3DModelShadowMapObjSet */
/* unknown prototype: Hu3DModelShadowMapReset <- m784DLL:Hu3DModelShadowMapReset */
/* unknown prototype: Hu3DModelShadowMapSet <- m784DLL:Hu3DModelShadowMapSet */
/* unknown prototype: Hu3DModelShadowReset <- m784DLL:Hu3DModelShadowReset */
/* unknown prototype: Hu3DModelShadowSet <- m784DLL:Hu3DModelShadowSet */
/* unknown prototype: Hu3DModelTPLvlSet <- m784DLL:Hu3DModelTPLvlSet */
/* unknown prototype: Hu3DMotionAttrSet <- m784DLL:Hu3DMotionAttrSet */
/* unknown prototype: Hu3DMotionCalc <- m784DLL:Hu3DMotionCalc */
/* unknown prototype: Hu3DMotionClusterSpeedSet <- m784DLL:Hu3DMotionClusterSpeedSet */
/* unknown prototype: Hu3DMotionCreate <- m784DLL:Hu3DMotionCreate */
/* unknown prototype: Hu3DMotionEndCheck <- m784DLL:Hu3DMotionEndCheck */
/* unknown prototype: Hu3DMotionIDGet <- m777DLL:Hu3DMotionIDGet */
/* unknown prototype: Hu3DMotionKill <- m784DLL:Hu3DMotionKill */
/* unknown prototype: Hu3DMotionMaxTimeGet <- m784DLL:Hu3DMotionMaxTimeGet */
/* unknown prototype: Hu3DMotionNoMotSet <- m784DLL:Hu3DMotionNoMotSet */
/* unknown prototype: Hu3DMotionOverlayEndCheck <- m784DLL:Hu3DMotionOverlayEndCheck */
/* unknown prototype: Hu3DMotionOverlayMaxTimeGet <- m784DLL:Hu3DMotionOverlayMaxTimeGet */
/* unknown prototype: Hu3DMotionOverlayReset <- m784DLL:Hu3DMotionOverlayReset */
/* unknown prototype: Hu3DMotionOverlaySet <- m777DLL:Hu3DMotionOverlaySet */
/* unknown prototype: Hu3DMotionOverlaySpeedSet <- m777DLL:Hu3DMotionOverlaySpeedSet */
/* unknown prototype: Hu3DMotionOverlayTimeGet <- m784DLL:Hu3DMotionOverlayTimeGet */
/* unknown prototype: Hu3DMotionOverlayTimeSet <- m784DLL:Hu3DMotionOverlayTimeSet */
/* unknown prototype: Hu3DMotionSet <- m777DLL:Hu3DMotionSet */
/* unknown prototype: Hu3DMotionShapeIDGet <- m784DLL:Hu3DMotionShapeIDGet */
/* unknown prototype: Hu3DMotionShapeMaxTimeGet <- m777DLL:Hu3DMotionShapeMaxTimeGet */
/* unknown prototype: Hu3DMotionShapeSet <- m777DLL:Hu3DMotionShapeSet */
/* unknown prototype: Hu3DMotionShapeSpeedSet <- m784DLL:Hu3DMotionShapeSpeedSet */
/* unknown prototype: Hu3DMotionShapeTimeGet <- m784DLL:Hu3DMotionShapeTimeGet */
/* unknown prototype: Hu3DMotionShapeTimeSet <- m777DLL:Hu3DMotionShapeTimeSet */
/* unknown prototype: Hu3DMotionShiftIDGet <- m784DLL:Hu3DMotionShiftIDGet */
/* unknown prototype: Hu3DMotionShiftSet <- m777DLL:Hu3DMotionShiftSet */
/* unknown prototype: Hu3DMotionShiftSpeedSet <- m784DLL:Hu3DMotionShiftSpeedSet */
/* unknown prototype: Hu3DMotionShiftStartEndSet <- m784DLL:Hu3DMotionShiftStartEndSet */
/* unknown prototype: Hu3DMotionShiftTimeGet <- m784DLL:Hu3DMotionShiftTimeGet */
/* unknown prototype: Hu3DMotionSpeedSet <- m784DLL:Hu3DMotionSpeedSet */
/* unknown prototype: Hu3DMotionStartEndSet <- m784DLL:Hu3DMotionStartEndSet */
/* unknown prototype: Hu3DMotionTimeGet <- m784DLL:Hu3DMotionTimeGet */
/* unknown prototype: Hu3DMotionTimeSet <- m784DLL:Hu3DMotionTimeSet */
/* unknown prototype: Hu3DShadowPosSet <- m784DLL:Hu3DShadowPosSet */
/* unknown prototype: HuAudFXPanning <- m784DLL:HuAudFXPanning */
/* unknown prototype: HuAudFXPitchSet <- m784DLL:HuAudFXPitchSet */
/* unknown prototype: HuAudFXPlay <- m784DLL:HuAudFXPlay */
/* unknown prototype: HuAudFXPlayDelayPan <- m784DLL:HuAudFXPlayDelayPan */
/* unknown prototype: HuAudFXPlayDelayVolPan <- m784DLL:HuAudFXPlayDelayVolPan */
/* unknown prototype: HuAudFXPlayPan <- m784DLL:HuAudFXPlayPan */
/* unknown prototype: HuAudFXPlayVolPan <- m784DLL:HuAudFXPlayVolPan */
/* unknown prototype: HuAudFXStop <- m784DLL:HuAudFXStop */
/* unknown prototype: HuAudFXVolSet <- m784DLL:HuAudFXVolSet */
/* unknown prototype: HuAudFadeOut <- m745DLL:HuAudFadeOut */
/* unknown prototype: HuAudJinglePlay <- m783DLL:HuAudJinglePlay */
/* unknown prototype: HuDataSelHeapReadNum <- m784DLL:HuDataSelHeapReadNum */
/* unknown prototype: HuMemDirectMallocNum <- m784DLL:HuMemDirectMallocNum */
/* unknown prototype: HuPadBtn <- m737DLL:HuPadBtn */
/* unknown prototype: HuPadBtnDown <- m737DLL:HuPadBtnDown */
/* unknown prototype: HuPadStkXf <- m737DLL:HuPadStkXf */
/* unknown prototype: HuPadStkYf <- m737DLL:HuPadStkYf */
/* unknown prototype: HuSprAnimLock <- m784DLL:HuSprAnimLock */
/* unknown prototype: HuSprAnimRead <- m784DLL:HuSprAnimRead */
/* unknown prototype: HuSprTexLoad <- m751DLL:HuSprTexLoad */
/* unknown prototype: MgActorExec <- m737DLL:MgActorExec */
/* unknown prototype: MgActorObjectSetup <- m783DLL:MgActorObjectSetup */
/* unknown prototype: MgDataTbl <- m784DLL:MgDataTbl */
/* unknown prototype: MgPlayerPadSet <- m737DLL:MgPlayerPadSet */
/* unknown prototype: MgTimerDoneCheck <- m784DLL:MgTimerDoneCheck */
/* unknown prototype: PSMTXConcat <- m751DLL:PSMTXConcat */
/* unknown prototype: PSMTXCopy <- m784DLL:PSMTXCopy */
/* unknown prototype: PSMTXInverse <- m784DLL:PSMTXInverse */
/* unknown prototype: PSMTXMultVec <- m784DLL:PSMTXMultVec */
/* unknown prototype: PSMTXMultVecArraySR <- m784DLL:PSMTXMultVecArraySR */
/* unknown prototype: PSMTXMultVecSR <- m709DLL:PSMTXMultVecSR */
/* unknown prototype: PSMTXQuat <- m709DLL:PSMTXQuat */
/* unknown prototype: PSMTXRotAxisRad <- m784DLL:PSMTXRotAxisRad */
/* unknown prototype: PSMTXRotRad <- m751DLL:PSMTXRotRad */
/* unknown prototype: PSMTXTrans <- m751DLL:PSMTXTrans */
/* unknown prototype: PSMTXTranspose <- m784DLL:PSMTXTranspose */
/* unknown prototype: PSVECAdd <- m784DLL:PSVECAdd */
/* unknown prototype: PSVECCrossProduct <- m784DLL:PSVECCrossProduct */
/* unknown prototype: PSVECMag <- m784DLL:PSVECMag */
/* unknown prototype: PSVECScale <- m784DLL:PSVECScale */
/* unknown prototype: PSVECSubtract <- m784DLL:PSVECSubtract */
void fn_1_2A2E0(void);
/* unknown prototype: ThreadResume <- m737DLL:fn_1_2C7F8 */
THREADOBJ *fn_1_2A308(THREADOBJ *obj, s32 stackSize);
THREADOBJ *fn_1_2A384(void *thread, s32 del);
/* unknown prototype: WipeCheckEnd <- m745DLL:WipeCheckEnd */
/* unknown prototype: WipeColorSet <- m784DLL:WipeColorSet */
/* unknown prototype: WipeCreate <- m784DLL:WipeCreate */
/* unknown prototype: _CheckFlag <- m784DLL:_CheckFlag */
void __msl_assertion_failed(const char *cond, const char *file, s32 line);
/* unknown prototype: atan2 <- m709DLL:atan2 */
/* unknown prototype: cos <- m751DLL:cos */
/* unknown prototype: fmod <- m737DLL:fmod */
s32 ThreadYield(void *thread, s32 arg);
/* unknown prototype: fn_1_2CC4 <- m784DLL:HuAudFXStop */
/* unknown prototype: fn_1_6294 <- m784DLL:HuAudFXStop */
void fn_800F6464(void);
int fprintf(FILESTUB *file, const char *fmt, ...);
void *memcpy(void *dst, const void *src, u32 n);
void *memmove(void *dst, const void *src, u32 n);
/* unknown prototype: omAddObjEx <- m745DLL:omAddObjEx */
/* unknown prototype: omGameSysInit <- m745DLL:omGameSysInit */
/* unknown prototype: omInitObjMan <- m745DLL:omInitObjMan */
/* unknown prototype: omOvlReturnEx <- m745DLL:omOvlReturnEx */
/* unknown prototype: omSysExitReq <- m745DLL:omSysExitReq */
int printf(const char *fmt, ...);
/* unknown prototype: sin <- m751DLL:sin */
/* unknown prototype: strcmp <- m784DLL:strcmp */
/* unknown prototype: tan <- m784DLL:tan */
/* unknown prototype: x0 <- m737DLL:x0 */
extern FILESTUB __files[];
/* @@TYPES_BEGIN */
/* One of the two competitors (state + 0x1C + i * 0x24). */
typedef struct M752Rec_s {
    /* 0x00 */ s32 id;
    /* 0x04 */ Vec pos;
    /* 0x10 */ s32 player;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8 done; /* set when this competitor has finished */
    /* 0x21 */ u8 pad21[3];
} M752REC; /* size 0x24 */

/* Game state object (bss_14, size 0xA0). */
typedef struct M752State_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M784INTVEC actors; /* the two actors, filled by fn_1_DBC */
    /* 0x1C */ M752REC rec[2];
    /* 0x64 */ s32 unk64; /* 99 */
    /* 0x68 */ s32 doneCount;
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ s32 unk70;
    /* 0x74 */ u8 unk74;
    /* 0x75 */ u8 unk75;
    /* 0x76 */ u8 unk76;
    /* 0x77 */ u8 grid[2][4];
    /* 0x7F */ u8 pad7F;
    /* 0x80 */ s32 unk80;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ s32 unk88;
    /* 0x8C */ u8 unk8C[4];
    /* 0x90 */ s32 unk90;
    /* 0x94 */ M784DELEGATE cb;
} M752STATE;

/* Competitor entity (0xC8 bytes, vtable data_8BC, two made by fn_1_793C; fn_1_8818): engine object,
 * listener base at 0x10, the MgPlayer, its controller and the dust, smoke and shadow effects. */
struct M752Ent_s {
    /* 0x00 */ M783OBJ obj;
    /* 0x10 */ void *hookVtbl;
    /* 0x14 */ M784MODELREC *model;
    /* 0x18 */ s32 timer;
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec ofs; /* shadow offset */
    /* 0x34 */ M709LIST list;
    /* 0x40 */ u8 pad40[4];
    /* 0x44 */ s32 pad;
    /* 0x48 */ s32 slot;
    /* 0x4C */ u8 pad4C[4];
    /* 0x50 */ void *smoke;
    /* 0x54 */ void *fx[4]; /* dust puffs, used in turn */
    /* 0x64 */ M751SHADOW *shadow;
    /* 0x68 */ s32 fxIdx;
    /* 0x6C */ f32 fxTime;
    /* 0x70 */ M784DELEGATE cb;
    /* 0x7C */ s16 mdl;
    /* 0x7E */ s16 charNo;
    /* 0x80 */ s32 chr;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ u8 pad88[8];
    /* 0x90 */ f32 rotY;
    /* 0x94 */ u8 pad94[4];
    /* 0x98 */ Vec vel;
    /* 0xA4 */ u8 padA4[0xC];
    /* 0xB0 */ MGPLAYER *plr;
    /* 0xB4 */ M709PCTRL *ctrl;
    /* 0xB8 */ u32 mot;
    /* 0xBC */ M709S16VEC motions;
};

/* Model with its motion list (0x10 bytes; fn_1_26D14, released by fn_1_26EA4). */
typedef struct M752MdlMot_s {
    /* 0x00 */ M777MODEL m;
    /* 0x04 */ M777VECV motions;
} M752MDLMOT;

/* Item stand-in at the result side (0x70 bytes, vtable data_B38; fn_1_BED0): model 0x820006 holding
 * one of four items in each hand, listener base at 0x20 (thunks fn_1_D65C/fn_1_D664). */
typedef struct M752Standin_s {
    /* 0x00 */ M783OBJ obj;
    /* 0x10 */ M752MDLMOT mdl;
    /* 0x20 */ void *hookVtbl;
    /* 0x24 */ Vec pos;
    /* 0x30 */ s32 wait; /* frames */
    /* 0x34 */ s32 wait2; /* frames */
    /* 0x38 */ u8 pad38[0xC];
    /* 0x44 */ M777MODEL *itemR[4];
    /* 0x54 */ M777MODEL *itemL[4];
    /* 0x64 */ M784DELEGATE cb;
} M752STANDIN;

/* Target marker (0x44 bytes, vtable data_D00; fn_1_DEF4): hook-model base at 0x10, listener base at
 * 0x18 (thunks fn_1_E6F4/fn_1_E6FC/fn_1_E704). */
typedef struct M752Marker_s {
    /* 0x00 */ M783OBJ obj;
    /* 0x10 */ M751HOOK hook;
    /* 0x18 */ void *lsnVtbl;
    /* 0x1C */ Vec pos;
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ s32 wait; /* frames */
    /* 0x38 */ M784DELEGATE cb;
} M752MARKER;

/* Marker placement inside the result object: position, rotation. */
typedef struct M752MarkPos_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec rot;
} M752MARKPOS;

/* Result screen object (0x70 bytes, vtable data_DBC; fn_1_E750): hook-model base at 0x10, listener
 * base at 0x18, two marker positions and four sprite animations. */
typedef struct M752ResObj_s {
    /* 0x00 */ M783OBJ obj;
    /* 0x10 */ M751HOOK hook;
    /* 0x18 */ void *lsnVtbl;
    /* 0x1C */ f32 f1C;
    /* 0x20 */ u8 pad20[4];
    /* 0x24 */ M752MARKPOS mark[2]; /* per marker: position, rotation */
    /* 0x54 */ ANIMDATA *anim[4];
    /* 0x64 */ M784DELEGATE cb;
} M752RESOBJ;

/* Main camera (0x78 bytes, vtable data_4B0, type 5; fn_1_579C). */
struct M752Cam_s {
    /* 0x00 */ M783OBJ obj;
    /* 0x10 */ void *vtbl10; /* event listener */
    /* 0x14 */ M709LOOK look; /* reset on message 8 */
    /* 0x38 */ M709LOOKEX cur; /* camera 1 */
    /* 0x60 */ s32 unk60;
    /* 0x64 */ s32 model;
    /* 0x68 */ u8 pad68[4];
    /* 0x6C */ M709DELEGATE cb;
};
typedef struct M752Cam_s M752CAM;

/* Actor registered with the object registry (key 1): the player entities.
 * id = plr (0xB0), player = pad (0x44), unk48 = slot, unk80 = chr. */
typedef struct M752Ent_s M752ACTOR;
extern s32 lbl_1_bss_8;
extern M784DELEGATE lbl_1_data_130;
extern f32 lbl_1_data_0[6];
extern f32 lbl_1_data_18[24];
extern s32 lbl_1_bss_0;
extern s32 lbl_1_bss_4;
extern f32 lbl_1_bss_C;
extern f32 lbl_1_bss_10;
/* One of the 2 x 4 effect cells of the world (size 0xA0). */
typedef struct M752Cell_s {
    /* 0x00 */ M784MODELREC *mdl0;
    /* 0x04 */ M784MODELREC *mdl1;
    /* 0x08 */ Vec pos;
    /* 0x14 */ f32 level;
    /* 0x18 */ f32 f18;
    /* 0x1C */ f32 f1C;
    /* 0x20 */ f32 f20;
    /* 0x24 */ f32 f24;
    /* 0x28 */ f32 f28;
    /* 0x2C */ f32 f2C;
    /* 0x30 */ f32 timer;
    /* 0x34 */ f32 f34;
    /* 0x38 */ s32 state; /* 0 = above the floor, 1 = under it */
    /* 0x3C */ s32 st3C;
    /* 0x40 */ s32 st40;
    /* 0x44 */ s32 phase;
    /* 0x48 */ s32 active;
    /* 0x4C */ s32 fxIdx;
    /* 0x50 */ u8 pad50[4];
    /* 0x54 */ s32 delay;
    /* 0x58 */ void *fx[4];
    /* 0x68 */ M751FXOBJ *fx68;
    /* 0x6C */ void *fx2[3][4];
    /* 0x9C */ u8 pad9C[4];
} M752CELL;

/* World object (size 0x550). */
typedef struct M752World_s {
    /* 0x000 */ u8 base[0x30];
    /* 0x030 */ M752CELL cell[2][4];
    /* 0x530 */ u8 pad530[8];
    /* 0x538 */ u8 flag538; /* 1 = short timing */
    /* 0x539 */ u8 sound;
    /* 0x53A */ u8 pad53A[6];
    /* 0x540 */ M784DELEGATE cb;
} M752WORLD;
extern M784DELEGATE lbl_1_data_22C;
extern f32 lbl_1_bss_50;
extern M784DELEGATE lbl_1_data_238;
extern M784DELEGATE lbl_1_data_244;
extern char lbl_1_data_274[];
extern s8 lbl_1_data_28E;
/* Water surface (size 0x2C): model 0x820002 with a screen grab and two scrolling textures. */
typedef struct M752Water_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ M751GRAB *grab;
    /* 0x18 */ ANIMDATA *texA;
    /* 0x1C */ ANIMDATA *texB;
    /* 0x20 */ s32 side;
    /* 0x24 */ f32 scrollA;
    /* 0x28 */ f32 scrollB;
} M752WATER;
typedef struct M751Body_s {
    /* 0x000 */ Vec pos;
    /* 0x00C */ Vec prevPos;
    /* 0x018 */ Mtx rot;
    /* 0x048 */ Mtx prevRot;
    /* 0x078 */ Quaternion q;
    /* 0x088 */ Vec mom; /* linear momentum */
    /* 0x094 */ Vec angMom; /* angular momentum */
    /* 0x0A0 */ Vec vel;
    /* 0x0AC */ Vec angVel;
    /* 0x0B8 */ Vec force;
    /* 0x0C4 */ Vec torque;
    /* 0x0D0 */ Mtx44 inertia;
    /* 0x110 */ Mtx44 invInertia;
    /* 0x150 */ Mtx44 invInertiaW; /* world space, rot * invInertia * rot^T */
    /* 0x190 */ f32 mass;
    /* 0x194 */ Vec size;
    /* 0x1A0 */ void **vtbl;
} M751BODY;
typedef struct M751Input_s {
    /* 0x00 */ f32 stickX;
    /* 0x04 */ f32 stickY;
    /* 0x08 */ f32 stickMag;
    /* 0x0C */ f32 trigL; /* analog L, 0..1 */
    /* 0x10 */ f32 trigR; /* analog R, 0..1 */
    /* 0x14 */ u32 btnDown;
    /* 0x18 */ u32 btn;
} M751INPUT;
typedef struct M751PadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *ctrl, s16 del);
    /* 0x0C */ void (*read)(void *ctrl, M751INPUT *in);
    /* 0x10 */ void (*unk10)(void);
} M751PADVTBL;
typedef struct M751Pad_s {
    /* 0x00 */ M751PADVTBL *vtbl;
    /* 0x04 */ M751INPUT in;
    /* 0x20 */ u8 pad20[8];
    /* 0x28 */ M751RACER *racer;
    /* 0x2C */ s32 padNo; /* human: pad port; COM: difficulty */
} M751PAD;
typedef struct M751Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M751VEC;
typedef struct M751Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M751VEC motions;
} M751CHAR;
typedef struct M751Listener_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE *map;
} M751LISTENER;
typedef struct M751Racer_s {
    /* 0x000 */ M751OBJ obj;
    /* 0x010 */ s32 slot; /* char object: GwPlayerConf slot, then the char */
    /* 0x014 */ M751CHAR ch;
    /* 0x028 */ s16 charNo;
    /* 0x02C */ s32 player;
    /* 0x030 */ s32 side; /* screen half */
    /* 0x034 */ struct M751Pad_s *pad;
    /* 0x038 */ Vec pos;
    /* 0x044 */ Vec rot;
    /* 0x050 */ Vec mdlPos;
    /* 0x05C */ Vec mdlRot;
    /* 0x068 */ Vec goalRot; /* tilt from the ground normal */
    /* 0x074 */ Mtx mtx;
    /* 0x0A4 */ u8 ready;
    /* 0x0A5 */ u8 goal; /* crossed the finish line */
    /* 0x0A6 */ u8 padA6[2];
    /* 0x0A8 */ s32 time; /* finish time in frames */
    /* 0x0AC */ f32 motSpeedGoal;
    /* 0x0B0 */ f32 motSpeed;
    /* 0x0B4 */ Vec groundNormal;
    /* 0x0C0 */ u32 groundAttr; /* collision attribute under the boat: 1 water, 0x80 shallow */
    /* 0x0C4 */ M751BODY body;
    /* 0x268 */ u8 stopped; /* no more physics (goal view) */
    /* 0x269 */ u8 canRow;
    /* 0x26A */ u8 nearGoal; /* past z -400: z is clamped there */
    /* 0x26B */ u8 isCom;
    /* 0x26C */ u8 landed;
    /* 0x270 */ s32 rowSe;
    /* 0x274 */ f32 rowVol;
    /* 0x278 */ u8 splashed;
    /* 0x27C */ COLBODY_PARAM colParam;
    /* 0x2AC */ M751MODELREC *boat;
    /* 0x2B0 */ M751FX *wake[2];
    /* 0x2B8 */ M751RIPPLE *ripple[8];
    /* 0x2D8 */ M751SHADOW *shadow;
    /* 0x2DC */ M751SHADOW *goalShadow;
    /* 0x2E0 */ s32 rippleIdx;
    /* 0x2E4 */ f32 rippleTimer;
    /* 0x2E8 */ f32 paddle[2]; /* paddle strength per side */
    /* 0x2F0 */ M751LISTENER listener;
    /* 0x2F8 */ M751DELEGATE state;
    /* 0x304 */ s32 stateNo;
    /* 0x308 */ s32 mot;
} M751RACER;

typedef struct M701ListNode_s {
    /* 0x0 */ struct M701ListNode_s *prev;
    /* 0x4 */ struct M701ListNode_s *next;
} M701LISTNODE;
typedef struct M701List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M701LISTNODE head;
} M701LIST;
typedef struct M751CamSlot_s M751CAMSLOT;
typedef struct M751CamRig_s M751CAMRIG;
typedef struct M751IntVec_s M751INTVEC;
typedef struct M751Res_s M751RES;
typedef struct M701Input_s M701INPUT;
typedef struct M701Wrap_s M701WRAP;
typedef struct M701VPad_s M701VPAD;
typedef struct M701Obj_s M701OBJ;
typedef struct M701Delegate_s M701DELEGATE;
typedef struct M701S16Vec_s M701S16VEC;
typedef struct M701Player_s M701PLAYER;
typedef struct M701Ctrl_s M701CTRL;
typedef struct M701CtrlVtbl_s M701CTRLVTBL;
typedef struct M709IntVec_s M709INTVEC;
typedef struct M709GameData_s M709GAMEDATA;
typedef struct M737Field_s M737FIELD;
typedef struct M737Res_s M737RES;
typedef struct ScoreBox_s SCOREBOX;
typedef struct M751CamSlot_s {
    /* 0x00 */ Vec pos; /* current eye (M751CAMENT layout up to 0x3C) */
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target; /* current look-at */
    /* 0x24 */ Vec goalPos;
    /* 0x30 */ Vec goalTarget;
    /* 0x3C */ u8 pad3C[0x48 - 0x3C];
    /* 0x48 */ Vec vp; /* viewport x, y and width (the width slides when a half closes) */
    /* 0x54 */ u8 pad54[4];
} M751CAMSLOT;
typedef struct M751CamRig_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751CAMSLOT slot[2];
    /* 0xB8 */ u8 padB8[0xC0 - 0xB8];
    /* 0xC0 */ f32 unkC0;
    /* 0xC4 */ u8 unkC4;
    /* 0xC8 */ M751LISTENER listener;
    /* 0xD0 */ M751DELEGATE state;
} M751CAMRIG;
typedef struct M751IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M751INTVEC;
typedef struct M751Res_s {
    /* 0x00 */ void *vtbl; /* listener, data_130 */
    /* 0x04 */ M751INTVEC anims; /* ANIMDATA *, see fn_1_5110 */
    /* 0x10 */ M751INTVEC models;
} M751RES;
#define M751_ATTR_DISPOFF 1 /* Hu3D model attribute: hidden */
#define M751_RES_ANIM(dst, idx) \
    { \
        M751RES *r0 = lbl_1_bss_20; \
        M751RES *r1 = r0; \
        M751RES *r2 = r1; \
        ANIMDATA ***pd = (ANIMDATA ***)&r2->anims.data; \
        ANIMDATA **at = *pd + (idx); \
        ANIMDATA **at2 = at; \
        ANIMDATA *a = *at2; \
        (dst) = a; \
    }
#define MDLNEW(dst, id)     do {         M751MODELREC *m_ = fn_1_185F0(2);         if (m_ != 0) {             m_ = (M751MODELREC *)fn_1_25174((M777MODEL *)m_, (id));         }         (dst) = m_;     } while (0)

typedef struct M701Input_s {
    /* 0x00 */ f32 x; /* stick, -72 .. 72 */
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 mag;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} M701INPUT;
typedef struct M701Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M701WRAP;
typedef struct M701VPad_s {
    /* 0x00 */ u16 camBit;
    /* 0x04 */ M701WRAP angle; /* heading in [-pi, pi) */
    /* 0x14 */ f32 stickX; /* -10 .. 10 */
    /* 0x18 */ f32 stickY;
    /* 0x1C */ u32 btnDown;
    /* 0x20 */ u32 btn;
} M701VPAD;
typedef struct M701Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M701OBJ;
typedef struct M701Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M701DELEGATE;
typedef struct M701S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M701S16VEC;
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
typedef struct M701Ctrl_s {
    /* 0x00 */ M701CTRLVTBL *vtbl;
    /* 0x04 */ M701INPUT in;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ MGPLAYER *mgp; /* owner->mgp */
    /* 0x20 */ struct M701Player_s *owner;
    /* 0x24 */ M701VPAD vpad;
} M701CTRL;
typedef struct M701CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M701Ctrl_s *(*dtor)(struct M701Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*getInput)(struct M701Ctrl_s *ctrl, M701INPUT *in);
    /* 0x10 */ void (*unk10)(void);
} M701CTRLVTBL;

typedef struct M709IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M709INTVEC;
typedef struct M709GameData_s {
    /* 0x00 */ M709INTVEC vecA;
    /* 0x0C */ M709INTVEC vecB;
} M709GAMEDATA;
#define M709_SET_CB(dst, src) \
    do { \
        M709DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)

#define M737_CELL_NUM 18
typedef struct M737Ply_s M737PLY;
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
typedef struct M737Res_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ M737VEC anims; /* ANIMDATA * */
    /* 0x14 */ M737VEC v14;
    /* 0x20 */ M737VEC v20;
    /* 0x2C */ void *p2C;
} M737RES;
#define M737_SET_CB(dst, src) \
    do { \
        M737DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)

typedef struct ScoreBox_s SCOREBOX;
typedef struct ScoreBox_s {
    /* 0x00 */ void **vtbl;
    /* 0x04 */ s16 gid;
    /* 0x08 */ s32 kind; /* 0 = plain, 1 = single character, n = n characters */
    /* 0x0C */ s32 width;
    /* 0x10 */ s32 height;
    /* 0x14 */ s32 minX; /* -1 = unbounded */
    /* 0x18 */ s32 maxX;
    /* 0x1C */ s32 minY;
    /* 0x20 */ s32 maxY;
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} SCOREBOX;
extern M709DELEGATE lbl_1_data_4A4;
extern u8 lbl_1_data_5CC[];
extern u8 lbl_1_data_9B0[];
extern u8 lbl_1_data_B38[];
extern M784DELEGATE lbl_1_data_AA4;
extern u8 lbl_1_data_C1C[];
extern M784DELEGATE lbl_1_data_CC4;
extern f32 lbl_1_rodata_9D4;
extern GXColor lbl_1_rodata_264;
extern f32 lbl_1_rodata_268[2][3];
extern f32 lbl_1_rodata_280[2][3];
extern f32 lbl_1_bss_48;
extern f32 lbl_1_bss_4C;
extern f32 lbl_1_data_1A8[6];
extern f32 lbl_1_data_1C0[24];
extern f32 lbl_1_bss_68;
extern f32 lbl_1_bss_6C;
extern f32 lbl_1_bss_70;
extern f32 lbl_1_data_4D8[6];
extern f32 lbl_1_data_4F0[24];
extern M784DELEGATE lbl_1_data_898;
extern M784DELEGATE lbl_1_data_868;
extern M784DELEGATE lbl_1_data_88C;
extern M784DELEGATE lbl_1_data_3BC;
extern M784DELEGATE lbl_1_data_3C8;
extern M784DELEGATE lbl_1_data_3D4;
extern M784DELEGATE lbl_1_data_3E0;
extern M784DELEGATE lbl_1_data_3EC;
extern M784DELEGATE lbl_1_data_550;
/* One of the two stand-in characters of the result scene (size 0x24). */
typedef struct M752Bot_s {
    /* 0x00 */ M777MODEL2 *mdl;
    /* 0x04 */ Vec pos;
    /* 0x10 */ Vec rot;
    /* 0x1C */ s32 timer;
    /* 0x20 */ s32 unk20;
} M752BOT;
/* Result scene actor (size 0x90): a host character model and the two stand-ins. */
typedef struct M752Scene_s {
    /* 0x00 */ u8 base[0x10];
    /* 0x10 */ u8 node[4];
    /* 0x14 */ M777MODEL2 *host;
    /* 0x18 */ Vec hostPos;
    /* 0x24 */ Vec hostRot;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ M752BOT bot[2];
    /* 0x80 */ s32 phase;
    /* 0x84 */ M784DELEGATE cb;
} M752SCENE;
extern M784DELEGATE lbl_1_data_55C;
extern M784DELEGATE lbl_1_data_574;
extern M784DELEGATE lbl_1_data_580;
extern M784DELEGATE lbl_1_data_58C;
extern char lbl_1_data_5B8[];
extern s32 lbl_1_rodata_430[4];
extern s32 lbl_1_rodata_440[4];
extern u8 lbl_1_rodata_4C0[4];
/* Stage resources: three vectors; the first holds the four sprite animations loaded at start. */
/* vector<Vec> (same layout as the int vector). */
typedef struct M752VecVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ Vec *data;
} M752VECVEC;

typedef struct M752Stage_s {
    /* 0x00 */ M784INTVEC anims;
    /* 0x0C */ M752VECVEC b; /* ring positions */
    /* 0x18 */ M784INTVEC c; /* ring radii (f32) */
} M752STAGE;
extern M784DELEGATE lbl_1_data_85C;
extern M784DELEGATE lbl_1_data_874;
extern Vec lbl_1_data_7C0[];
extern M784DELEGATE lbl_1_data_880;
extern M784DELEGATE lbl_1_data_8A4;
extern u8 lbl_1_data_8BC[];
typedef void *(*M752Dtor)(void *obj, s32 del);
extern Vec lbl_1_data_720[];
extern M784DELEGATE lbl_1_data_A98;
/* Score box wrapper from lib.c (size 0x2C). */
typedef struct M752ScoreBox_s {
    u8 data[0x2C];
} M752SCOREBOX;
extern u8 lbl_1_data_D00[];
extern u8 lbl_1_data_EB4[];
extern u8 lbl_1_data_E70[];
extern M784DELEGATE lbl_1_data_CB8;
extern M784DELEGATE lbl_1_data_CD0;
extern M784DELEGATE lbl_1_data_A8C;
extern M784DELEGATE lbl_1_data_AB0;
extern M784DELEGATE lbl_1_data_CF4;
extern M784DELEGATE lbl_1_data_ABC;
extern M784DELEGATE lbl_1_data_AC8;
extern M784DELEGATE lbl_1_data_AD4;
extern M784DELEGATE lbl_1_data_AE0;
extern M784DELEGATE lbl_1_data_C10;
extern u8 lbl_1_data_C1C[];
extern u32 lbl_1_rodata_850[2];
extern u8 lbl_1_data_DBC[];
extern M784DELEGATE lbl_1_data_DB0;
extern u32 lbl_1_rodata_938[4];
extern u32 lbl_1_rodata_7A0[4];
extern M784DELEGATE lbl_1_data_A68;
extern u8 lbl_1_data_B38[];
extern M784DELEGATE lbl_1_data_8B0;
extern f32 lbl_1_bss_80;
extern f32 lbl_1_bss_84;
extern s32 lbl_1_bss_88;
extern s32 lbl_1_bss_8C;
extern s32 lbl_1_bss_90;
extern f32 lbl_1_bss_9C;
extern f32 lbl_1_data_708[6];
extern f32 lbl_1_data_7A8[6];
extern f32 lbl_1_data_7D8[6];
extern M784DELEGATE lbl_1_data_568;
extern M784DELEGATE lbl_1_data_3B0;
extern u8 lbl_1_data_3F8[];
extern u32 lbl_1_rodata_2D8[3];
extern u32 lbl_1_rodata_2E4[2];
/* Two spawn positions copied as one 24-byte block. */
typedef struct { Vec v[2]; } M752VecPair;
extern M752VecPair lbl_1_rodata_2EC;
/* Three spawn positions copied as one 36-byte block. */
typedef struct { Vec v[3]; } M752VecTriple;
extern M752VecTriple lbl_1_rodata_518;
extern Vec lbl_1_rodata_53C;
extern f32 lbl_1_rodata_514;
extern f32 lbl_1_rodata_548;
extern f32 lbl_1_rodata_54C;
extern f32 lbl_1_rodata_550;
extern f32 lbl_1_rodata_554;
extern f32 lbl_1_rodata_558;
extern f32 lbl_1_rodata_304;
extern f32 lbl_1_rodata_308;
extern f32 lbl_1_rodata_30C;
extern f32 lbl_1_rodata_310;
extern f32 lbl_1_rodata_314;
extern f32 lbl_1_rodata_318;
extern void __construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 n);
extern M784DELEGATE lbl_1_data_810;
extern M784DELEGATE lbl_1_data_81C;
extern M784DELEGATE lbl_1_data_828;
/* Switch the entity's character to motion idx (this + 0xBC table) and remember it in this + 0xB8. */
#define M752_ENT_MOTION(thisP, idx, end, attr) \
    do { \
        u16 *e_ = fn_1_AB50((M709S16VEC *)((thisP) + 0xBC), (idx)); \
        s16 id_ = *(s16 *)e_; \
        CharModelAttrSet(*(s16 *)((thisP) + 0x7E), 0x40000002); \
        CharMotionShiftSet(*(s16 *)((thisP) + 0x7E), id_, 0.0f, (end), (attr)); \
        CharMotionSpeedSet(*(s16 *)((thisP) + 0x7E), 1.0f); \
        *(s32 *)((thisP) + 0xB8) = (idx); \
    } while (0)
extern M784DELEGATE lbl_1_data_7F0;
extern char lbl_1_data_7FC[];
extern u8 lbl_1_data_8BC[];
extern M784DELEGATE lbl_1_data_B14;
extern M784DELEGATE lbl_1_data_B20;
extern M784DELEGATE lbl_1_data_B2C;
extern M784DELEGATE lbl_1_data_B14;
extern M784DELEGATE lbl_1_data_B20;
extern M784DELEGATE lbl_1_data_B2C;
extern u32 lbl_1_rodata_100[4];
extern M784DELEGATE lbl_1_data_220;
extern u8 lbl_1_data_2E4[];
/* @@TYPES_END */
/* C++ member-function pointer view of the delegates (calls go through __ptmf_scall). */
#pragma cplusplus on
struct M752Cls;
typedef void (M752Cls::*M752PMF0)(void);
#pragma cplusplus reset
/* @@PROTO_BEGIN */
void fn_1_2F0(M701GAMEOBJ *game);
u8 fn_1_570(M701GAMEOBJ *game);
void fn_1_610(M701GAMEOBJ *game);
void fn_1_6B4(void *obj, M784MSG *msg);
void fn_1_774(void);
s32 *fn_1_1254(M784INTVEC *vec, u32 idx);
s32 fn_1_1180(u8 *state, s32 index);
void fn_1_104C(M752STATE *state);
void fn_1_DBC(M752STATE *state);
void fn_1_10A0(M752STATE *state);
M752STATE *fn_1_A40(M752STATE *thisP);
void fn_1_1FC(GAMESHELL *shell, OMOBJMAN *objMan);
void fn_1_27A0(M752WORLD *self);
void fn_1_2A5C(M752WORLD *w, Vec *pos, void *arg, f32 unused, s32 row, s32 col);
void fn_1_2C20(M752WORLD *w);
void fn_1_2CC4(M752WORLD *w);
void fn_1_30B4(M752WORLD *w, M784MSG *msg);
void fn_1_31A0(void *unused, M784MODELREC *model);
void fn_1_3510(M752WORLD *w);
void fn_1_31EC(M752WORLD *w);
void fn_1_35A8(M752WORLD *w, M752CELL *cell, Vec *pos, Vec *dir, s32 n);
M751GRAB *fn_1_37AC(M751GRAB *thisP, s32 side);
void fn_1_3B94(M751GRAB *thisP, Mtx mtx);
M752WATER *fn_1_3CCC(M752WATER *thisP, s32 side);
void fn_1_5954(struct M752Cam_s *thisP);
M701INTVEC *fn_1_6D60(M701INTVEC *thisP, s16 del);
M701INTVEC *fn_1_6DF4(M701INTVEC *thisP, s16 del);
void fn_1_B2FC(M701LIST *list);
u8 *fn_1_B7E0(u8 *thisP);
u8 *fn_1_B8AC(u8 *thisP, s16 del);
void fn_1_B974(u8 *thisP);
u8 *fn_1_C254(u8 *thisP, s16 del);
u8 *fn_1_D8D4(u8 *thisP, s16 del);
M751FXOBJ *fn_1_FD8C(M751FXOBJ *thisP, s32 cam, Vec *pos, Vec *size, Vec *rot);
void fn_1_105A8(M751FXOBJ *thisP, Vec *pos);
M751FXOBJ *fn_1_10888(M751FXOBJ *thisP, Vec *pos, Vec *size, Vec *rot);
M751RINGS *fn_1_11C70(M751RINGS *thisP, s32 cam, Vec *pos, Vec *rot, Vec *size);
M751SHADOW *fn_1_124B0(M751SHADOW *thisP, s32 cam, f32 size, s32 layer);
M701CTRL *fn_1_6F14(M701CTRL *thisP, s16 del);
u8 *fn_1_6E80(u8 *thisP, s16 del);
void fn_1_78CC(void *data);
void *fn_1_8F38(u8 *owner, s32 slot, s32 a, s32 b);
void fn_1_C5FC(u8 *thisP);
void fn_1_E12C(u8 *thisP);
void fn_1_CBB0(void);
M784GAMEDATA *fn_1_777C(M784GAMEDATA *thisP, s16 del);
void fn_1_162A0(u16 mask, s32 charNo, Vec *pos);

void fn_1_126C0(void *thisP, s32 layer);
void fn_1_423C(M752WATER *thisP, HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
void fn_1_47A0(void);
void fn_1_6FF4(void);
void fn_1_1020C(M751FXOBJ *thisP, Mtx mtx);
void fn_1_10B0C(M751FXOBJ *thisP, HU3D_PARTICLE_DATA *d);
void fn_1_10D3C(M751FXOBJ *thisP, Mtx mtx);
void fn_1_9C00(u8 *self);
void fn_1_7AB4(M752STAGE *thisP);
void fn_1_11118(M751FXOBJ *thisP, Vec *pos);
void fn_1_12758(M751SHADOW *thisP, Mtx cam);
void fn_1_12CC0(M751SHADOW *thisP, Mtx cam);
asm void fn_1_7220(void);
asm void fn_1_7228(void);
asm void fn_1_D65C(void);
asm void fn_1_D664(void);
asm void fn_1_DEA0(void);
asm void fn_1_DEA8(void);
void fn_1_6294(u8 *thisP);
void fn_1_9940(u8 *thisP);
void fn_1_9B84(u8 *thisP);
void fn_1_A164(u8 *thisP);
void fn_1_EAB8(u8 *thisP, M784MSG *msg);
void fn_1_1157C(u8 *thisP, Vec *pos, Vec *vel, f32 size, Vec *dir);
void fn_1_11E58(u8 *thisP);
void fn_1_11EE4(u8 *thisP);
void fn_1_11F50(u8 *thisP);
void fn_1_4FB8(M752SCENE *thisP);
void fn_1_50AC(M752SCENE *thisP);
void fn_1_5244(M752SCENE *thisP);
void fn_1_53AC(M752SCENE *thisP, M784MSG *msg);
void fn_1_59CC(u8 *thisP, M784MSG *msg);
void *fn_1_60D4(u8 *thisP, void *owner, s32 a, s32 b, s32 dif);
M752STAGE *fn_1_7274(M752STAGE *thisP);
struct M752ComCtrl_s;
void fn_1_6AA8(struct M752ComCtrl_s *thisP);
void fn_1_632C(u8 *thisP);
void fn_1_6900(u8 *thisP, M784MSG *msg);
void fn_1_79B4(void *data);
void fn_1_91C0(u8 *self);
void fn_1_987C(u8 *thisP);
void fn_1_99B4(u8 *thisP);
void fn_1_9A6C(u8 *thisP);
void fn_1_9CA4(u8 *thisP);
void fn_1_7DB0(void *data);
void *fn_1_8D5C(u8 *thisP, s16 del);
void fn_1_9010(u8 *thisP, Vec *pos);
void fn_1_9DBC(u8 *thisP);
void fn_1_9F9C(u8 *thisP);
u8 fn_1_A52C(u8 *thisP, Vec *target);
void fn_1_A780(struct M752Ent_s *thisP);
M752SCOREBOX *fn_1_298E4(M752SCOREBOX *thisP, s32 w, s32 h);
M752SCOREBOX *fn_1_29BD0(M752SCOREBOX *thisP, s16 del);
void fn_1_BA54(u8 *thisP, M784MSG *msg);
void fn_1_C500(u8 *thisP);
void fn_1_C6B0(void *obj);
void fn_1_D960(u8 *self);
u8 *fn_1_DEF4(u8 *thisP, Vec *pos);
void fn_1_E1E0(register u8 *thisP);
u8 *fn_1_113F0(u8 *thisP, s32 cam);
u8 *fn_1_12B40(u8 *thisP, Vec *pos);
void fn_1_C32C(struct M752Standin_s *thisP);
void fn_1_C7AC(u8 *thisP);
void fn_1_E370(u8 *thisP, M784MSG *msg);
void fn_1_C944(u8 *thisP, M784MSG *msg);
u8 *fn_1_D66C(u8 *thisP, Vec *pos, Vec *rot);
void fn_1_DA18(u8 *thisP);
u8 *fn_1_E750(u8 *thisP);
struct M752Smoke_s;
void fn_1_F148(struct M752Smoke_s *thisP, HU3D_PARTICLE_DATA *d);
void fn_1_F434(u8 *thisP, Mtx mtx);
void fn_1_F970(struct M752Smoke_s *thisP, Vec *pos, Vec *vel, s32 n);
void fn_1_11690(u8 *thisP, Mtx cam);
u8 *fn_1_BED0(u8 *thisP, Vec pos);
void fn_1_A188(u8 *thisP);
void fn_1_B330(void);
void fn_1_64B4(u8 *thisP);
M752SCENE *fn_1_4AD0(M752SCENE *thisP);
void fn_1_93D4(u8 *thisP, M784MSG *msg);
u8 *fn_1_EEBC(u8 *thisP, s32 cam, Vec *pos, s32 n);
u8 *fn_1_8818(u8 *thisP, s32 slot, s32 pad);
void fn_1_CC2C(struct M752Standin_s *thisP, s32 mode);
M752WORLD *fn_1_1A10(M752WORLD *thisP);
extern Vec lbl_1_data_DF8[2];
extern Vec lbl_1_data_938[2];
extern Vec lbl_1_data_9F0[2];
extern Vec lbl_1_data_B98[2];
extern Vec lbl_1_data_C40[2];
extern Vec lbl_1_data_D38[2];
/* @@PROTO_END */
extern s32 lbl_1_bss_104[2];
extern s32 lbl_1_bss_10C;
extern s32 lbl_1_bss_110;
extern s32 lbl_1_bss_114;
extern s32 lbl_1_bss_118;
extern u8 lbl_1_bss_11C;
extern u8 lbl_1_bss_11D;
extern u8 lbl_1_bss_120;
extern u8 lbl_1_bss_121;
extern M784MT lbl_1_bss_128;
extern M752STATE *lbl_1_bss_14;
extern void *lbl_1_bss_18;
extern const u32 lbl_1_rodata_EC0[2];
extern M784TIMER *lbl_1_bss_1C;
extern void *lbl_1_bss_20;
extern void *lbl_1_bss_24;
extern GAMESHELL *lbl_1_bss_28;
extern f32 lbl_1_bss_30;
extern f32 lbl_1_bss_34;
extern s32 lbl_1_bss_38;
extern s32 lbl_1_bss_3C;
extern s32 lbl_1_bss_40;
extern M784STATE *lbl_1_bss_54;
extern f32 lbl_1_bss_58;
extern f32 lbl_1_bss_5C;
extern f32 lbl_1_bss_60;
extern f32 lbl_1_bss_64;
extern f32 lbl_1_bss_78;
extern f32 lbl_1_bss_7C;
extern f32 lbl_1_bss_A0;
extern f32 lbl_1_bss_A4;
extern f32 lbl_1_bss_A8;
extern f32 lbl_1_bss_AC;
extern f32 lbl_1_bss_B0;
extern f32 lbl_1_bss_B4;
extern f32 lbl_1_bss_B8;
extern f32 lbl_1_bss_BC;
extern f32 lbl_1_bss_C0;
extern f32 lbl_1_bss_C4;
extern f32 lbl_1_bss_C8;
extern f32 lbl_1_bss_CC;
extern s32 lbl_1_bss_D0;
extern s8 lbl_1_bss_D4;
extern SPRCACHE *lbl_1_bss_D8;
extern OPHEAP *lbl_1_bss_E0;
extern void *lbl_1_bss_E8;
extern void *lbl_1_bss_F0;
extern u8 lbl_1_bss_F8[];
extern char lbl_1_data_1010[];
extern char lbl_1_data_101C[];
extern char lbl_1_data_1024[];
extern char lbl_1_data_1038[21];
extern u8 lbl_1_data_104D[59];
extern char lbl_1_data_1084[30];
extern char lbl_1_data_10A8[];
extern u8 lbl_1_data_10C8[0x38];
extern void *lbl_1_data_1100;
extern u8 lbl_1_data_1110;
extern u8 lbl_1_data_1120;
extern u8 lbl_1_data_1121;
extern u8 lbl_1_data_1122;
extern u8 lbl_1_data_1123;
extern char lbl_1_data_1124[21];
extern char lbl_1_data_1139[];
extern char lbl_1_data_1153[];
extern u8 lbl_1_data_116E[34];
extern u8 lbl_1_data_1190[16];
extern u32 lbl_1_data_11A0[3];
extern u8 lbl_1_data_11AC;
extern u8 lbl_1_data_11AD;
extern u8 lbl_1_data_11AE;
extern u8 lbl_1_data_11AF;
extern void *lbl_1_data_1208[];
extern u8 lbl_1_data_1218[0x68];
extern char lbl_1_data_1280[29];
extern u8 lbl_1_data_129D[31];
extern void *lbl_1_data_13C[];
extern u8 lbl_1_data_290[20];
extern u8 lbl_1_data_2A0[];
extern u8 lbl_1_data_2C4[];
extern u8 lbl_1_data_2E4[];
extern f32 lbl_1_data_350[24];
extern f32 lbl_1_data_338[6];
extern f32 lbl_1_rodata_35C;
extern f32 lbl_1_rodata_360;
extern f32 lbl_1_rodata_364;
extern f32 lbl_1_rodata_368;
extern f32 lbl_1_rodata_36C;
extern f32 lbl_1_rodata_370;
extern f32 lbl_1_rodata_374;
extern Vec lbl_1_rodata_3D0;
extern Vec lbl_1_rodata_3DC;
extern Vec lbl_1_rodata_3E8;
extern f32 lbl_1_rodata_3F4;
extern f32 lbl_1_rodata_3F8;
extern f32 lbl_1_rodata_3FC;
extern f32 lbl_1_rodata_400;
extern f32 lbl_1_rodata_404;
extern f32 lbl_1_rodata_408;
extern f32 lbl_1_rodata_40C;
extern f32 lbl_1_rodata_410;
extern f32 lbl_1_rodata_414;
extern u8 lbl_1_data_3F8[];
extern f32 lbl_1_data_438[24];
extern f32 lbl_1_data_420[6];
extern f32 lbl_1_rodata_418;
extern f32 lbl_1_rodata_41C;
extern f32 lbl_1_rodata_420;
extern f32 lbl_1_rodata_424;
extern f32 lbl_1_rodata_428;
extern f32 lbl_1_rodata_42C;
extern M709DELEGATE lbl_1_data_498;
extern u8 lbl_1_data_4B0[];
extern M709PCTRLVTBL lbl_1_data_5F4;
extern M709PCTRLVTBL lbl_1_data_608;
extern f32 lbl_1_data_670[24];
extern f32 lbl_1_data_658[6];
extern f32 lbl_1_rodata_50C;
extern f32 lbl_1_rodata_55C;
extern f32 lbl_1_rodata_560;
extern f32 lbl_1_rodata_564;
extern f32 lbl_1_rodata_568;
extern f32 lbl_1_rodata_56C;
extern f32 lbl_1_rodata_570;
extern char lbl_1_data_6D0[29];
extern char lbl_1_data_6ED[];
extern void *lbl_1_data_78[16];
extern char lbl_1_data_8FE[];
extern char lbl_1_data_91B[];
extern Vec lbl_1_data_950[8];
extern u8 lbl_1_data_9D8[16];
extern Vec lbl_1_data_A08[8];
extern Vec lbl_1_data_BB0[8];
extern Vec lbl_1_data_C58[8];
extern M784DELEGATE lbl_1_data_CDC;
extern M784DELEGATE lbl_1_data_CE8;
extern f32 lbl_1_data_D0[24];
extern f32 lbl_1_data_B8[6];
extern f32 lbl_1_rodata_A8;
extern f32 lbl_1_rodata_AC;
extern f32 lbl_1_rodata_B0;
extern f32 lbl_1_rodata_B4;
extern f32 lbl_1_rodata_B8;
extern f32 lbl_1_rodata_BC;
extern f32 lbl_1_rodata_C0;
extern f32 lbl_1_rodata_A28;
typedef struct { s32 v[2]; } M752IntPair;
extern M752IntPair lbl_1_rodata_474;
extern f32 lbl_1_rodata_450;
extern f32 lbl_1_rodata_47C;
extern f32 lbl_1_rodata_480;
extern f32 lbl_1_rodata_B74;
extern f32 lbl_1_rodata_B78;
extern f32 lbl_1_rodata_B7C;
extern f32 lbl_1_rodata_B80;
extern f32 lbl_1_rodata_184;
extern f32 lbl_1_rodata_198;
extern f32 lbl_1_rodata_1B0;
extern Vec lbl_1_rodata_1F8;
extern Vec lbl_1_rodata_204;
extern f32 lbl_1_rodata_210;
extern f64 lbl_1_rodata_218;
extern f32 lbl_1_rodata_220;
extern f32 lbl_1_rodata_1AC;
extern f32 lbl_1_rodata_240;
extern Vec lbl_1_rodata_230;
extern Vec lbl_1_rodata_1C0;
extern Vec lbl_1_rodata_244;
extern Vec lbl_1_rodata_1CC;
extern Vec lbl_1_rodata_1D8;
extern f64 lbl_1_rodata_1E8;
extern f32 lbl_1_rodata_188;
extern f32 lbl_1_rodata_9A8;
extern f32 lbl_1_rodata_9B8;
extern f64 lbl_1_rodata_9C0;
extern f32 lbl_1_rodata_9C8;
extern f32 lbl_1_rodata_9CC;
extern f32 lbl_1_rodata_9D0;
extern f32 lbl_1_rodata_9D4;
extern f32 lbl_1_rodata_9D8;
extern f32 lbl_1_rodata_9DC;
extern f32 lbl_1_rodata_9E0;
extern u8 lbl_1_data_D00[];
extern Vec lbl_1_data_D50[8];
extern u8 lbl_1_data_DBC[];
extern Vec lbl_1_data_E10[8];
extern u8 lbl_1_data_E70[];
extern u8 lbl_1_data_E94[20];
extern u8 lbl_1_data_EA4[20];
extern u8 lbl_1_data_EB4[20];
extern u8 lbl_1_data_EC4[];
extern u8 lbl_1_data_ED4[];
extern u8 lbl_1_data_EE4[];
extern M784SNDVIEW lbl_1_data_F08[16];
extern M784RANGE lbl_1_data_FC8;
extern const M709POSE lbl_1_rodata_398;
extern s32 lbl_1_rodata_B00;
extern const f32 lbl_1_rodata_B48;
extern const Vec lbl_1_rodata_B4C;
extern const f32 lbl_1_rodata_B58;
extern f32 lbl_1_rodata_BF0;
extern f32 lbl_1_rodata_BF4;
extern f32 lbl_1_rodata_BF8;
extern f32 lbl_1_rodata_C3C;
extern f32 lbl_1_rodata_C40;
extern f32 lbl_1_rodata_C50;
extern f32 lbl_1_rodata_C54;
extern f32 lbl_1_rodata_C58;
extern f32 lbl_1_rodata_C5C;
extern f32 lbl_1_rodata_C60;
extern f32 lbl_1_rodata_C64;
extern f32 lbl_1_rodata_C68;
extern s32 lbl_1_rodata_C8;
extern f32 lbl_1_rodata_CAC;
extern f32 lbl_1_rodata_CB0;
extern f32 lbl_1_rodata_CB4;
extern f32 lbl_1_rodata_D28;
extern f64 lbl_1_rodata_D50;
extern f32 lbl_1_rodata_E80;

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
static void M784_BlendLook(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_CAC - t);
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
static FNNODE_784 **FnRoot(FNSET_784 *s)
{
    return &s->root;
}
static M784QENT *M784_QEntDtor(M784QENT *x)
{
    return x;
}
static REGNODE_784 **RegRoot(REGMAP_784 *m)
{
    return &m->root;
}
static REGNODE_737 **RegRoot_737(REGMAP_737 *m)
{
    return &m->root;
}
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile sv = self;

    return *a < *b;
}
static u8 SprIsRed(SPRNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}
static SPRNODE *SprGrand(SPRNODE *n)
{
    u32 *pp = &SprParentOf(n)->parent;

    return (SPRNODE *)(*pp & ~1);
}
static FNNODE_737 **FnRoot_737(FNSET_737 *s)
{
    return &s->root;
}
static u8 FnLessR(u8 *self, M737FUNCTOR **a, M737FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
static u16 *S16V_Begin(M737S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}
static u8 QEntGt(M783QENT *a, M783QENT *b)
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
static void SetParentI(u32 *volatile p, u32 volatile v)
{
    u32 *volatile q = p;

    *p = v | (*p & 1);
}
static u8 NodeRedI(FNNODE_783 *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
static u8 M783_Lt0(s32 *a, s32 *b)
{
    return *a < *b;
}
static u8 M783_Lt1(M783CMP *c, s32 *a)
{
    return M783_Lt0(a, c->piv);
}
static u8 M783_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}
static u8 M783_Gt1(M783CMP *c, s32 *a)
{
    return M783_Gt0(c->piv, a);
}
static M783ELEM8 *Elem8Dtor(M783ELEM8 *e)
{
    return e;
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
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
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
static u8 FnLessR_781(u8 *self, M781FUNCTOR **a, M781FUNCTOR **b)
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
GAMESHELL *ShellGet_745(void)
{
    return lbl_1_bss_28;
}

/* fn_1_0 <- m701DLL:fn_1_75E8 (99%) */
/* Game object constructor: shell, game thread (stack 0x8000), listener, world (object list, registry, stage) and the
   camera range / sound view. */
M701GAMEOBJ *fn_1_0(M701GAMEOBJ *thisP)
{
    M701WORLD *w;
    M701WORLD *p;
    M701WORLD *w2;
    M701WORLD *t;

    fn_1_24520(&thisP->shell);
    fn_1_2A308(&thisP->thread, 0x8000);
    fn_1_1C8CC(&thisP->lsn);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_78;
    thisP->thread.vtbl = (void **)((u8 *)lbl_1_data_78 + 0x18);
    thisP->lsn = (u8 *)lbl_1_data_78 + 0x28;
    thisP->unk36C = 0;
    p = fn_1_185F0(sizeof(M701WORLD));
    if (p != 0) {
        w = p;
        fn_1_1C1A0(w->objList);
        fn_1_212D0((M701REG *)w->reg);
        fn_1_7274((M701STAGE *)w->stage);
        t = w;
        p = t;
    }
    w2 = p;
    thisP->world = w2;
    fn_1_1C9D4(&thisP->lsn, 0);
    fn_1_145CC(1, 0x30, 0x50, 1.2f);
    fn_1_1459C(0x68, 0x7F, 6000.0f, 1.0f);
    return thisP;
}

/* fn_1_114 <- m784DLL:fn_1_577C (100%) */
/* Derived game object destructor. */
M784GAME *fn_1_114(M784GAME *thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_78;
        *(void **)thisP->thread = (u8 *)lbl_1_data_78 + 0x18;
        thisP->broadcasterVtbl = (u8 *)lbl_1_data_78 + 0x28;
        if (&thisP->broadcasterData != 0) {
            holder = thisP->broadcasterData;
            if (holder != 0) {
                fn_1_777C((M784GAMEDATA *)(holder + 0x34), -1);
                fn_1_213E0(holder + 4, -1);
                fn_1_1C274(holder, -1);
                fn_1_186F0(holder);
            }
        }
        fn_1_1C8E8(&thisP->broadcasterVtbl, 0);
        fn_1_2A384(thisP->thread, 0);
        fn_1_245A4(&thisP->shell, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* Shell setup: seeds the random generator, sets up the world and creates the game state. */
void fn_1_1FC(GAMESHELL *shell, OMOBJMAN *objMan)
{
    void *world;
    void *w1;
    void *w2;
    M752STATE *state;

    fn_1_28D10(OSGetTick());
    w1 = lbl_1_bss_20;
    w2 = w1;
    world = w2;
    fn_1_7888(world);
    fn_1_78CC(world);
    fn_1_793C(world);
    fn_1_79B4(world);
    fn_1_7A70(world);
    fn_1_7AB4(world);
    fn_1_7D6C(world);
    fn_1_7DB0(world);
    state = fn_1_185F0(sizeof(M752STATE));
    if (state != 0) {
        state = fn_1_A40(state);
    }
}

#pragma dont_inline on
/* fn_1_2B4 <- m737DLL:fn_1_5BF0 (100%) */
/* Per-frame update (vtbl slot 4). */
void fn_1_2B4(M737GAMEOBJ *thisP)
{
    ThreadResume((struct CThread_s *)thisP->thread, 0);
    fn_1_1C378();
    fn_1_21894();
    MgActorExec();
}

/* Game sequence thread: intro, wait for the start message, wait for the finish, show the result. */
void fn_1_2F0(M701GAMEOBJ *game)
{
    void *thr;
    void *thr2;
    s32 i;
    s32 j;
    M752STATE *state;
    s32 id;
    s32 bgm;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;

    fn_1_1CCEC(0, 0, 0.0f);
    id = fn_1_1454C(0x686);
    fn_1_24E3C();
    while ((u8)WipeStatGet()) {
        ThreadYield(&game->thread, 0);
    }
    for (i = 0; (f32)i < fn_1_760(4.0f); i++) {
        ThreadYield(&game->thread, 0);
    }
    fn_1_1CCEC(0, 1, 0.0f);
    fn_1_1CCEC(0, 2, 0.0f);
    fn_1_24AA0();
    bgm = HuAudBGMPlay(0x3B);
    while (!fn_1_24B60()) {
        ThreadYield(&game->thread, 0);
    }
    fn_1_1CCEC(0, 3, 0.0f);
    while (!fn_1_570(game)) {
        ThreadYield(&game->thread, 0);
    }
    fn_1_1CCEC(0, 7, 0.0f);
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_24B00();
    while (!fn_1_24B60()) {
        ThreadYield(&game->thread, 0);
    }
    fn_1_610(game);
    thr = game;
    if (thr != 0) {
        thr = (u8 *)thr + 0x30;
    }
    fn_1_24EBC(thr);
    fn_1_1CCEC(0, 8, 0.0f);
    thr2 = game;
    if (thr2 != 0) {
        thr2 = (u8 *)thr2 + 0x30;
    }
    fn_1_24F1C(thr2);
    fn_1_1CCEC(0, 9, 0.0f);
    if (state->doneCount >= 1) {
        HuAudJinglePlay(0x68);
    } else {
        HuAudJinglePlay(0x6A);
    }
    fn_1_24BDC();
    for (j = 0; j < lbl_1_bss_8; j++) {
        ThreadYield(&game->thread, 0);
    }
    fn_1_14574(id);
    fn_1_24E94();
    while (1) {
        ThreadYield(&game->thread, -1);
    }
}

/* Returns 1 once either competitor is done, else whether the timer finished. */
u8 fn_1_570(M701GAMEOBJ *game)
{
    M752STATE *state;
    M784TIMER *timer;
    M752STATE *s0;
    M752STATE *s1;
    M784TIMER *t0;
    M784TIMER *t1;
    u8 any;
    s32 i;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    t0 = lbl_1_bss_1C;
    t1 = t0;
    timer = t1;
    any = 0;

    for (i = 0; i < 2; i++) {
        if (state->rec[i].done) {
            any = 1;
        }
    }
    if (any) {
        return 1;
    }
    return fn_1_B9FC(timer);
}

/* Scores every competitor that did not finish, once somebody finished. */
void fn_1_610(M701GAMEOBJ *game)
{
    M752STATE *state;
    s32 i;
    u8 done;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;

    if (state->rec[0].done || state->rec[1].done) {
        for (i = 0; i < 2; i++) {
            done = state->rec[i].done;
            if (!done) {
                state->doneCount++;
                fn_1_249B8(state->rec[i].player);
            }
        }
    }
}

#pragma dont_inline reset
/* fn_1_6B0 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_6B0(void)
{
}

/* Per-class state handler stub. */
void fn_1_6B4(void *obj, M784MSG *msg)
{
    switch (msg->type) {
        case 3:
        case 8:
            break;
    }
}

/* fn_1_6D4 <- m784DLL:fn_1_5EB8 (100%) */
/* Holder pointer wrapper destructor: tears down the game data holder it points to. */
u8 **fn_1_6D4(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_777C((M784GAMEDATA *)(holder + 0x34), -1);
            fn_1_213E0(holder + 4, -1);
            fn_1_1C274(holder, -1);
            fn_1_186F0(holder);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_760 <- m784DLL:SecToFramesF32 (100%) */
f32 fn_1_760(f32 sec)
{
    return 60.0f * sec;
}

/* Static data setup: frame counts and the two tables of camera / area constants. */
void fn_1_774(void)
{
    lbl_1_bss_0 = fn_1_A18(2);
    lbl_1_bss_4 = (s32)fn_1_A04(3.5);
    lbl_1_bss_8 = (s32)fn_1_A04(3.5);
    lbl_1_bss_C = 0.27240694f;
    lbl_1_bss_10 = 75.0f;
    lbl_1_data_0[0] = -500.0f;
    lbl_1_data_0[2] = -500.0f;
    lbl_1_data_0[3] = 400.0f;
    lbl_1_data_0[5] = 500.0f;
    lbl_1_data_18[0] = -500.0f;
    lbl_1_data_18[2] = -500.0f;
    lbl_1_data_18[3] = -200.0f;
    lbl_1_data_18[5] = -500.0f;
    lbl_1_data_18[6] = 100.0f;
    lbl_1_data_18[8] = -500.0f;
    lbl_1_data_18[9] = 400.0f;
    lbl_1_data_18[11] = -500.0f;
    lbl_1_data_18[12] = 400.0f;
    lbl_1_data_18[14] = 500.0f;
    lbl_1_data_18[15] = 100.0f;
    lbl_1_data_18[17] = 500.0f;
    lbl_1_data_18[18] = -200.0f;
    lbl_1_data_18[20] = 500.0f;
    lbl_1_data_18[21] = -500.0f;
    lbl_1_data_18[23] = 500.0f;
}

/* fn_1_A04 <- m784DLL:SecToFramesF (100%) */
f64 fn_1_A04(f64 sec)
{
    return 60.0 * sec;
}

/* fn_1_A18 <- m784DLL:SecToFrames (100%) */
s32 fn_1_A18(s32 sec)
{
    return sec * 60;
}

#pragma dont_inline reset
/* fn_1_A20 <- m784DLL:fn_1_6018 (100%) */
asm void fn_1_A20(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_2F0
}

/* fn_1_A28 <- m784DLL:fn_1_6018 (100%) */
asm void fn_1_A28(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_114
}

/* fn_1_A30 <- m784DLL:fn_1_6028 (100%) */
asm void fn_1_A30(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_6B4
}

/* fn_1_A38 <- m784DLL:fn_1_6028 (100%) */
asm void fn_1_A38(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_114
}

/* State object constructor. */
M752STATE *fn_1_A40(M752STATE *thisP)
{
    s32 i;
    s32 j;

    M752STATE *st;
    M784INTVEC *vec;
    M784INTVEC *v0;

    fn_1_21188((void *)thisP, 4);
    st = (M752STATE *)&thisP->actors;
    if (st != 0) {
        st = (M752STATE *)((u8 *)st - 0x10);
    }
    lbl_1_bss_14 = st;
    thisP->vtbl = lbl_1_data_13C;
    v0 = &thisP->actors;
    vec = v0;
    vec->unk0 = 0;
    vec->count = 0;
    vec->data = 0;
    fn_1_DBC(thisP);
    fn_1_104C(thisP);
    thisP->unk64 = 99;
    thisP->doneCount = 0;
    thisP->unk6C = 0;
    thisP->unk70 = 0;
    thisP->unk75 = 0;
    thisP->unk74 = 0;
    thisP->unk76 = 0;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            thisP->grid[i][j] = 0;
        }
    }
    M784_SET_CB(thisP->cb, lbl_1_data_130);
    return thisP;
}

/* fn_1_B84 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_B84(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_186F0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_C18 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_C18(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_CA4 <- m716DLL:fn_1_260C (100%) */
/* State object dtor (vtable data_13C): frees the actor vector, clears the singleton. */
M752STATE *fn_1_CA4(M752STATE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_13C;
        if (&thisP->actors != 0) {
            if (&thisP->actors != 0) {
                if (&thisP->actors != 0) {
                    s32 *const *p = &thisP->actors.data;

                    if (*p != 0) {
                        s32 **q = &thisP->actors.data;
                        s32 *d = *q;

                        fn_1_186F0(d);
                    }
                }
            }
        }
        if (&thisP->actors != 0) {
            lbl_1_bss_14 = NULL;
        }
        fn_1_21264((ENGOBJ *)thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* State update: refresh the competitor records, count the frame (unk6C, the COM jump gate reads it). */
void fn_1_D80(M752STATE *thisP)
{
    fn_1_10A0(thisP);
    thisP->unk6C = thisP->unk6C + 1;
}

/* Game state singleton (two-level getter: its two temps rank below every local with the same use count). */
static inline M752STATE *M752StateInstance(void)
{
    return lbl_1_bss_14;
}

static inline M752STATE *M752StateGet(void)
{
    return (M752STATE *)M752StateInstance();
}

/* Empty vector<int> constructor. */
static inline void M752IntVecCtor(M784INTVEC *self)
{
    M784INTVEC *v0 = self;
    M784INTVEC *v = v0;

    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}

/* vector<int> element address. */
static inline s32 *M752IntVecAt(M784INTVEC *self, s32 idx)
{
    return self->data + idx;
}

/* vector<int> destructor: frees the storage. */
static inline void M752IntVecDtor(M784INTVEC *self)
{
    if (self->data != 0) {
        s32 *d = self->data;

        fn_1_186F0(d);
    }
}

/* vector<int> end address. */
static inline s32 **M752IntVecDataRef(M784INTVEC *self)
{
    return &self->data;
}

static inline s32 *M752IntVecEnd(M784INTVEC *self)
{
    return *M752IntVecDataRef(self) + self->count;
}

static inline void M752IntVecPushBack(M784INTVEC *self, s32 *val)
{
    fn_1_12CC(self, M752IntVecEnd(self), 1, val);
}

/* vector<Actor *> element address (typed view of the int vector). */
static inline M752ACTOR **M752ActorVecAt(M784INTVEC *self, s32 idx)
{
    return (M752ACTOR **)M752IntVecAt(self, idx);
}

/* Actor getters. */
static inline MGPLAYER *M752ActorPlr(M752ACTOR *self)
{
    return self->plr;
}

static inline Vec M752ActorPos(M752ACTOR *self)
{
    return self->pos;
}

/* Position through an actor handle. */
static inline Vec M752ActorPosOf(M752ACTOR **ref)
{
    return M752ActorPos(*ref);
}

static inline s32 M752ActorPad(M752ACTOR *self)
{
    return self->pad;
}

static inline s32 M752ActorSlot(M752ACTOR *self)
{
    return self->slot;
}

/* Takes the two registered actors, copies their identity and start position into the competitor records and
   remembers them in the actor vector. */
void fn_1_DBC(M752STATE *state)
{
    M784INTVEC list;
    Vec p;
    M752ACTOR *actor;
    s32 i;

    M752IntVecCtor(&list);
    fn_1_21DD4(1, (M782VEC *)&list);
    for (i = 0; i < 2; i++) {
        M752REC *rec = &state->rec[i];

        actor = *M752ActorVecAt(&list, i);
        rec->id = (s32)M752ActorPlr(actor);
        p = M752ActorPosOf(&actor);
        rec->pos.x = p.x;
        rec->pos.y = p.y;
        rec->pos.z = p.z;
        rec->done = 0;
        rec->unk1C = 0;
        rec->player = M752ActorPad(actor);
        rec->unk14 = M752ActorSlot(actor);
        rec->unk18 = actor->chr;
        fn_1_12CC(&state->actors, M752IntVecEnd(&state->actors), 1, (s32 *)&actor);
    }
    M752IntVecDtor(&list);
}

/* fn_1_F2C <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_F2C(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_186F0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_FC0 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_FC0(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

void fn_1_104C(M752STATE *state)
{
    s32 i;

    state->unk80 = 0;
    state->unk84 = -1;
    state->unk88 = -1;
    state->unk90 = 0;
    for (i = 0; i < 4; i++) {
        state->unk8C[i] = 0;
    }
}

/* Refreshes the competitor start positions from the registered actors. */
void fn_1_10A0(M752STATE *state)
{
    M784INTVEC list;
    s32 i;

    M752IntVecCtor(&list);
    fn_1_21DD4(1, (M782VEC *)&list);
    for (i = 0; i < 2; i++) {
        M752REC *rec = &state->rec[i];
        M752ACTOR *actor;
        s32 *e;
        Vec p;

        e = M752IntVecAt(&list, i);
        actor = (M752ACTOR *)*e;
        p = actor->pos;

        rec->pos.x = p.x;
        rec->pos.y = p.y;
        rec->pos.z = p.z;
    }
    M752IntVecDtor(&list);
}

/* fn_1_117C <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_117C(void)
{
}

s32 fn_1_1180(u8 *state, s32 index)
{
    s32 *p = fn_1_1254((M784INTVEC *)(state + 0x10), index);

    return *p;
}

/* fn_1_11C4 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_11C4(void)
{
}

/* fn_1_11C8 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_11C8(void)
{
}

/* fn_1_11CC <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_11CC(void)
{
}

/* fn_1_11D0 <- m784DLL:fn_1_4B10 (100%) */
M784INTVEC *fn_1_11D0(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_186F0(d);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* Bounds-checked element access (vector::at). */
extern char lbl_1_data_14C[];
s32 *fn_1_1254(M784INTVEC *vec, u32 idx)
{
    void ***pd;

    if (idx >= vec->count) {
        fprintf(&__files[2], lbl_1_data_14C);
        fn_800F6464();
    }
    pd = &vec->data;
    return *pd + idx;
}

/* fn_1_12CC <- m784DLL:VecInsert (68%) */
/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void fn_1_12CC(M784INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    ap = fn_1_185F0(cap * 4);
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
        fn_1_186F0(old);
    }
    vec->count = newCount;
    {
        M784INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

/* fn_1_1684 <- m784DLL:fn_1_6CC8 (100%) */
/* Static initializer for the grid layout constants. */
void fn_1_1684(void)
{
    lbl_1_bss_30 = lbl_1_rodata_A8;
    lbl_1_bss_34 = lbl_1_rodata_AC;
    lbl_1_data_B8[0] = lbl_1_rodata_B0;
    lbl_1_data_B8[2] = lbl_1_rodata_B0;
    lbl_1_data_B8[3] = lbl_1_rodata_B4;
    lbl_1_data_B8[5] = lbl_1_rodata_B8;
    lbl_1_data_D0[0] = lbl_1_rodata_B0;
    lbl_1_data_D0[2] = lbl_1_rodata_B0;
    lbl_1_data_D0[3] = lbl_1_rodata_BC;
    lbl_1_data_D0[5] = lbl_1_rodata_B0;
    lbl_1_data_D0[6] = lbl_1_rodata_C0;
    lbl_1_data_D0[8] = lbl_1_rodata_B0;
    lbl_1_data_D0[9] = lbl_1_rodata_B4;
    lbl_1_data_D0[11] = lbl_1_rodata_B0;
    lbl_1_data_D0[12] = lbl_1_rodata_B4;
    lbl_1_data_D0[14] = lbl_1_rodata_B8;
    lbl_1_data_D0[15] = lbl_1_rodata_C0;
    lbl_1_data_D0[17] = lbl_1_rodata_B8;
    lbl_1_data_D0[18] = lbl_1_rodata_BC;
    lbl_1_data_D0[20] = lbl_1_rodata_B8;
    lbl_1_data_D0[21] = lbl_1_rodata_B0;
    lbl_1_data_D0[23] = lbl_1_rodata_B8;
}

/* fn_1_1898 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_1898(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* ObjectSetup <- m720DLL:ObjectSetup (100%) */
/* Overlay entry: builds the game object (0x378 bytes) and starts the shell on an actor object manager. */
#pragma dont_inline on
void ObjectSetup(void)
{
    M784GAME *game = fn_1_185F0(0x378);
    GAMESHELL *shell;

    if (game != 0) {
        game = (extern M784GAME *)fn_1_0((M701GAMEOBJ *)game);
    }
    shell = &game->shell;
    fn_1_24730(shell);
}
#pragma dont_inline off

/* fn_1_194C <- m784DLL:fn_1_6FA8 (100%) */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_194C(void)
{
    lbl_1_bss_38 = fn_1_A18(2);
    lbl_1_bss_3C = (s32)fn_1_A04(3.5);
    lbl_1_bss_40 = (s32)fn_1_A04(3.5);
}

/* fn_1_19CC <- m784DLL:fn_1_A110 (100%) */
/* Sprite load (no lock). */
ANIMDATA *fn_1_19CC(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

/* Sets a vector from double arguments (evaluated z, y, x; each rounded to float on the store). */
static inline void M752VecSet(Vec *v, f64 x, f64 y, f64 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* Member-wise vector copy. */
static inline void M752VecCopy(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* Delegate (member function pointer) assignment through a temporary. */
static inline void M752DelegateSet(M784DELEGATE *dst, M784DELEGATE *src)
{
    M784DELEGATE tmp = *src;

    *dst = tmp;
}

/* Lowers v by dy and pushes it back by dz. */
static inline void M752VecMove(Vec *v, f32 dy, f32 dz)
{
    M752VecSet(v, v->x, v->y - dy, v->z + dz);
}

/* Grid position: column col of the row starting at base, spacing apart in the row direction sign. */
static inline void M752GridPosSet(Vec *v, Vec *base, s32 col, s32 *sign, f32 spacing)
{
    M752VecSet(v, base->x + col * (*sign * spacing), base->y, base->z);
}

/* Model id of a scene model. */
#pragma optimization_level 0
static inline s16 M752MdlId(M777MODEL *m)
{
    return (s16)*(s16 *)m;
}
#pragma optimization_level reset

/* Frame timer store. */
static inline void M752TimerSet(s32 *timer, s32 frames)
{
    *timer = frames;
}

/* dst = new T(args): allocation, then the constructor when it succeeded. */
static inline void M752ModelNewAt(M777MODEL * *dst, u32 id)
{
    M777MODEL * m = (M777MODEL *)fn_1_185F0(2);

    if (m != 0) {
        m = (M777MODEL *)fn_1_25174(m, id);
    }
    *dst = m;
}

static inline void M752ModelNew(M777MODEL * *dst, u32 id)
{
    M752ModelNewAt(dst, id);
}

static inline void M752ModelNewTblAt(M777MODEL * *dst, u32 *id)
{
    M777MODEL * m = (M777MODEL *)fn_1_185F0(2);

    if (m != 0) {
        m = (M777MODEL *)fn_1_25174(m, *id);
    }
    *dst = m;
}

static inline void M752ModelNewTbl(M777MODEL * *dst, u32 *id)
{
    M752ModelNewTblAt(dst, id);
}

static inline void M752MarkerNewAt(u8 * *dst, Vec *pos)
{
    u8 * m = (u8 *)fn_1_185F0(0x28);

    if (m != 0) {
        m = (u8 *)fn_1_12B40(m, pos);
    }
    *dst = m;
}

static inline void M752MarkerNew(u8 * *dst, Vec *pos)
{
    M752MarkerNewAt(dst, pos);
}

static inline void M752FxObjNewAt(M751FXOBJ * *dst, Vec *pos, Vec *size, Vec *rot)
{
    M751FXOBJ * m = (M751FXOBJ *)fn_1_185F0(0x44);

    if (m != 0) {
        m = (M751FXOBJ *)fn_1_10888(m, pos, size, rot);
    }
    *dst = m;
}

static inline void M752FxObjNew(M751FXOBJ * *dst, Vec *pos, Vec *size, Vec *rot)
{
    M752FxObjNewAt(dst, pos, size, rot);
}

static inline void M752SmokeNewAt(u8 * *dst, s32 cam, Vec *scale, s32 n)
{
    u8 * m = (u8 *)fn_1_185F0(0x30);

    if (m != 0) {
        m = (u8 *)fn_1_EEBC(m, cam, scale, n);
    }
    *dst = m;
}

static inline void M752SmokeNew(u8 * *dst, s32 cam, Vec *scale, s32 n)
{
    M752SmokeNewAt(dst, cam, scale, n);
}

static inline void M752DustNewAt(u8 * *dst, s32 cam)
{
    u8 * m = (u8 *)fn_1_185F0(0x48);

    if (m != 0) {
        m = (u8 *)fn_1_113F0(m, cam);
    }
    *dst = m;
}

static inline void M752DustNew(u8 * *dst, s32 cam)
{
    M752DustNewAt(dst, cam);
}

/* World constructor: shadow setup, the three scene models and the 2 x 4 cell grid with their effect objects. */
M752WORLD *fn_1_1A10(M752WORLD *thisP)
{
    s32 row;
    s32 col;
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 n;
    M784STATE *base;

    fn_1_21188((M783OBJ *)thisP, 3);
    base = (M784STATE *)((u8 *)thisP + 0x10);
    if (base != 0) {
        base = (M784STATE *)((u8 *)base - 0x10);
    }
    lbl_1_bss_54 = base;
    fn_1_1C8CC((u8 *)thisP + 0x10);
    *(void **)((u8 *)thisP + 8) = lbl_1_data_2E4;
    *(void **)((u8 *)thisP + 0x10) = lbl_1_data_2E4 + 0x10;
    M752IntVecCtor((M784INTVEC *)((u8 *)thisP + 0x14));
    __construct_array(thisP->cell, fn_1_257C, 0, sizeof(M752CELL), 8);
    thisP->flag538 = 1;
    thisP->sound = 1;
    *(s32 *)((u8 *)thisP + 0x53C) = 0;
    fn_1_1C9D4((u8 *)thisP + 0x10, 0);
    {
        Vec camPos = { 0.0f, 3000.0f, 100.0f };
        Vec camTarget = { 0.0f, 0.0f, -100.0f };
        Vec dir;
        Vec shadowPos;
        Vec up;

        PSVECSubtract(&camTarget, &camPos, &dir);
        PSVECNormalize(&dir, &dir);
        Hu3DShadowCreate(40.0f, 1000.0f, 8000.0f);
        PSVECScale(&dir, &shadowPos, -3000.0f);
        PSVECAdd(&shadowPos, &camTarget, &shadowPos);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        Hu3DShadowPosSet((HuVecF *)&shadowPos, (HuVecF *)&up, (HuVecF *)&camTarget);
        Hu3DShadowColSet(0, 0, 0x40);
        Hu3DShadowSizeSet(0xC0);
        Hu3DShadowTPLvlSet(0.3f);
    }
    {
        s32 signs[2] = { 1, -1 };

        M752ModelNew((M777MODEL **)((u8 *)thisP + 0x20), 0x820000);
        M752ModelNew((M777MODEL **)((u8 *)thisP + 0x24), 0x820001);
        M752ModelNew((M777MODEL **)((u8 *)thisP + 0x2C), 0x820003);
        for (row = 0; row < 2; row++) {
            for (col = 0; col < 4; col++) {
                M752CELL *cell = &thisP->cell[row][col];

                M752ModelNewTbl((M777MODEL **)&cell->mdl0, &lbl_1_rodata_100[col]);
                fn_1_259B4(cell->mdl0, 2);
                fn_1_259EC((M751MODELREC *)cell->mdl0, 1);
                fn_1_261A0(cell->mdl0);
                M752ModelNew((M777MODEL **)&cell->mdl1, 0x820004);
                fn_1_259B4(cell->mdl1, 2);
                fn_1_259EC((M751MODELREC *)cell->mdl1, 1);
                fn_1_25620(cell->mdl1, 1);
                cell->f18 = fn_1_28E24(-5.0f, 5.0f);
                cell->f1C = 0.0f;
                cell->f24 = 0.5f;
                cell->f20 = 5.0f;
                cell->st3C = 0;
                cell->f28 = fn_1_28E24(0.5f, 1.0f);
                cell->f2C = 15.0f;
                cell->f34 = 0.0f;
                cell->st40 = 0;
                cell->phase = 0;
                cell->level = 1.0f;
                cell->active = 1;
                cell->level = 1.0f;
                cell->delay = 0;
                *((u8 *)cell + 0x50) = 0;
                M752GridPosSet(&cell->pos, &((Vec *)lbl_1_data_1A8)[row], col, &signs[row], 300.0f);
                fn_1_25740(cell->mdl0, &cell->pos);
                fn_1_25740(cell->mdl1, &cell->pos);
                {
                    Vec spawn = cell->pos;

                    M752VecMove(&spawn, 200.0f, 30.000002f);
                    M752MarkerNew((u8 **)((u8 *)cell + 0x9C), &spawn);
                }
                {
                    Vec rot0 = { 0.0f, 0.0f, 0.0f };
                    Vec size = { 1.0f, 1.0f, 1.2f };
                    Vec kind = { 0.5f, 1.0f, 5.0f };
                    Vec fxPos = cell->pos;
                    Vec fxPos2 = cell->pos;

                    fxPos.z += 150.0f;
                    fxPos.y -= 50.0f;
                    fxPos2.z += 150.0f;
                    fxPos2.y -= 50.0f;
                    M752FxObjNew((M751FXOBJ **)&cell->fx68, &fxPos, &size, &rot0);
                }
                cell->state = 0;
                cell->fxIdx = 0;
                cell->timer = fn_1_28E24(0.0f, 0.3f);
                for (i = 0; i < 3; i++) {
                    for (j = 0; j < 4; j++) {
                        Vec sc = { 2.0f, 2.0f, 2.0f };

                        M752SmokeNew((u8 **)&cell->fx2[i][j], 1, &sc, 10);
                    }
                }
                for (k = 0; k < 4; k++) {
                    M752DustNew((u8 **)&cell->fx[k], 1);
                }
            }
        }
    }
    for (l = 0; l < 2; l++) {
        *(s32 *)((u8 *)thisP + 0x530 + l * 4) = 0;
    }
    fn_1_259B4(*(M784MODELREC **)((u8 *)thisP + 0x20), 2);
    fn_1_259EC(*(M751MODELREC **)((u8 *)thisP + 0x20), 1);
    fn_1_26078(*(M784MODELREC **)((u8 *)thisP + 0x20));
    fn_1_25AD8(*(M782MODEL **)((u8 *)thisP + 0x20), 0);
    fn_1_259B4(*(M784MODELREC **)((u8 *)thisP + 0x24), 1);
    fn_1_259EC(*(M751MODELREC **)((u8 *)thisP + 0x24), 1);
    fn_1_25AD8(*(M782MODEL **)((u8 *)thisP + 0x24), 0);
    fn_1_259B4(*(M784MODELREC **)((u8 *)thisP + 0x2C), 1);
    fn_1_259EC(*(M751MODELREC **)((u8 *)thisP + 0x2C), 1);
    fn_1_25620(*(M784MODELREC **)((u8 *)thisP + 0x2C), 1);
    Hu3DModelCameraInfoSet(M752MdlId(*(M777MODEL **)((u8 *)thisP + 0x20)), 1);
    {
        s16 ids[9] = { 0 };

        ids[0] = M752MdlId(*(M777MODEL **)((u8 *)thisP + 0x34));
        ids[1] = M752MdlId(*(M777MODEL **)((u8 *)thisP + 0xD4));
        ids[2] = M752MdlId(*(M777MODEL **)((u8 *)thisP + 0x174));
        ids[3] = M752MdlId(*(M777MODEL **)((u8 *)thisP + 0x214));
        ids[4] = M752MdlId(*(M777MODEL **)((u8 *)thisP + 0x2B4));
        ids[5] = M752MdlId(*(M777MODEL **)((u8 *)thisP + 0x354));
        ids[6] = M752MdlId(*(M777MODEL **)((u8 *)thisP + 0x3F4));
        ids[7] = M752MdlId(*(M777MODEL **)((u8 *)thisP + 0x494));
        ids[8] = M752MdlId(*(M777MODEL **)((u8 *)thisP + 0x2C));
        MgActorColMapInit(ids, 9, 0x28);
    }
    for (n = 0; n < 8; n++) {
        MgActorColMapMaskSet(n, 1);
    }
    MgActorColMapMaskSet(8, 0x10);
    M752TimerSet((s32 *)((u8 *)thisP + 0x53C), fn_1_760(0.0f));
    M784_SET_CB(thisP->cb, lbl_1_data_220);
    return thisP;
}

/* fn_1_257C <- m784DLL:fn_1_760C (100%) */
void fn_1_257C(void *obj)
{
    ((M752CELL *)obj)->delay = 0;
}

/* fn_1_2588 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_2588(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_186F0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_261C <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_261C(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_26A8 <- m784DLL:fn_1_62D4 (100%) */
/* State destructor (primary base of the 0x508 byte state object). */
M784STATEOBJ *fn_1_26A8(M784STATEOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2E4;
        thisP->vtbl10 = lbl_1_data_2E4 + 0x10;
        if (&thisP->vec != 0) {
            if (&thisP->vec != 0) {
                if (&thisP->vec != 0) {
                    s32 *const *p = &thisP->vec.data;

                    if (*p != 0) {
                        s32 **q = &thisP->vec.data;
                        s32 *d = *q;

                        fn_1_186F0(d);
                    }
                }
            }
        }
        fn_1_1C8E8((u8 *)thisP + 0x10, 0);
        if ((u8 *)thisP + 0x10 != 0) {
            lbl_1_bss_54 = NULL;
        }
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* World update: moves the cell models, spawns effects when a cell crosses the floor. */
#pragma cplusplus on
extern "C" void fn_1_27A0(M752WORLD *self)
{
    s32 row;
    s32 col;

    if (fn_1_184A8((M751DELEGATE *)&self->cb)) {
        (((M752Cls *)self)->*(*(M752PMF0 *)&self->cb))();
    }
    for (row = 0; row < 2; row++) {
        for (col = 0; col < 4; col++) {
            M752CELL *cell = &self->cell[row][col];
            Vec a = lbl_1_rodata_1C0;
            Vec p = cell->pos;
            Vec b;
            Vec c;

            M752VecSet(&p, p.x, lbl_1_rodata_1E8, p.z + lbl_1_rodata_1B0);
            b = lbl_1_rodata_1CC;
            c = lbl_1_rodata_1D8;
            fn_1_25740(cell->mdl1, &cell->pos);
            fn_1_25740(cell->mdl0, &cell->pos);
            fn_1_2597C(cell->mdl0, cell->level);
            if (cell->pos.y >= -100.0f) {
                fn_1_2A5C(self, &cell->pos, &a, lbl_1_rodata_188, row, col);
            }
            switch (cell->state) {
                case 0:
                    if (cell->pos.y <= -80.0f) {
                        fn_1_113AC(cell->fx68);
                        cell->state = 1;
                        if (self->sound) {
                            fn_1_1454C(0x687);
                            fn_1_35A8(self, cell, &cell->pos, &b, 4);
                        }
                    }
                    break;
                case 1:
                    if (cell->pos.y > -80.0f) {
                        fn_1_11118(cell->fx68, &cell->pos);
                        cell->state = 0;
                        if (self->sound) {
                            fn_1_1454C(0x688);
                            fn_1_35A8(self, cell, &p, &c, 4);
                        }
                    }
                    break;
            }
        }
    }
    fn_1_31EC(self);
}
#pragma cplusplus reset

/* Dust trail: accumulates time and emits an effect every 0.2 s. */
void fn_1_2A5C(M752WORLD *w, Vec *pos, void *arg, f32 unused, s32 row, s32 col)
{
    M752CELL *cell = &w->cell[row][col];
    Vec p = *pos;
    Vec d;
    Vec v;

    p.z += lbl_1_rodata_1B0;
    d = lbl_1_rodata_1F8;
    p.y -= lbl_1_rodata_1B0;
    p.z -= lbl_1_rodata_210;
    v = lbl_1_rodata_204;
    cell->timer += lbl_1_rodata_218;
    if (cell->timer > lbl_1_rodata_220) {
        fn_1_1157C(cell->fx[cell->fxIdx], &p, arg, lbl_1_rodata_198, &d);
        cell->fxIdx++;
        cell->fxIdx = cell->fxIdx % 4;
        cell->timer = lbl_1_rodata_184;
    }
}

/* fn_1_2BF4 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_2BF4(void)
{
}

#pragma dont_inline off
/* fn_1_2BF8 <- m784DLL:fn_1_C078 (100%) */
void fn_1_2BF8(M752WORLD *w)
{
    fn_1_2CC4(w);
}

void fn_1_2C20(M752WORLD *w)
{
    s32 row;
    s32 col;

    for (row = 0; row < 2; row++) {
        for (col = 0; col < 4; col++) {
            M752CELL *cell = &w->cell[row][col];

            cell->active = 1;
        }
    }
    M784_SET_CB(w->cb, lbl_1_data_22C);
}

#pragma dont_inline reset
/* fn_1_2CC0 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_2CC0(void)
{
}

/* Cell state machine, one column at a time (both rows move together):
   0 wait for the trigger, 1 count down, 2 rise, 3 count down, 4 sink back. */
void fn_1_2CC4(M752WORLD *w)
{
    s32 f0, f1, f2, f3, f4, f5; /* frame counts, one per fn_1_760 call */
    M752STATE *s0 = lbl_1_bss_14;
    M752STATE *s1 = s0;
    M752STATE *state = s1;
    f32 time = 1.6f - 0.1f * (f32)state->unk70;
    s32 i;

    if (w->flag538) {
        time = 1.0f;
    }
    for (i = 0; i < 4; i++) {
        M752CELL *c0 = &w->cell[0][i];
        M752CELL *c1 = &w->cell[1][i];

        switch (c0->phase) {
            case 0:
                if (state->unk8C[i]) {
                    f0 = fn_1_760(time);
                    c0->delay = f0;
                    c0->phase = 1;
                    c0->active = 3;
                    f1 = fn_1_760(time);
                    c1->delay = f1;
                    c1->phase = 1;
                    c1->active = 3;
                    state->unk8C[i] = 0;
                    state->grid[0][i] = 1;
                    state->grid[1][i] = 1;
                }
                break;
            case 1: {
                u8 fire = 0;

                if (c0->delay > 0) {
                    if ((c0->delay = c0->delay - 1) == 0) {
                        fire = 1;
                    }
                }
                if (fire) {
                    c0->active = 1;
                    c0->phase = 2;
                    c1->active = 1;
                    c1->phase = 2;
                }
                break;
            }
            case 2:
                if (c0->pos.y >= lbl_1_bss_50) {
                    c0->pos.y += lbl_1_bss_50 / 30.0f;
                    c1->pos.y += lbl_1_bss_50 / 30.0f;
                    if (c0->pos.y <= lbl_1_bss_50) {
                        f2 = fn_1_760(1.0f);
                        c0->delay = f2;
                        c0->phase = 3;
                        f3 = fn_1_760(1.0f);
                        c1->delay = f3;
                        c1->phase = 3;
                    }
                }
                break;
            case 3: {
                u8 fire = 0;

                if (c0->delay > 0) {
                    if ((c0->delay = c0->delay - 1) == 0) {
                        fire = 1;
                    }
                }
                if (fire) {
                    c0->phase = 4;
                    c1->phase = 4;
                }
                break;
            }
            case 4:
                if (c0->pos.y < 0.0f) {
                    c0->pos.y -= lbl_1_bss_50 / 30.0f;
                    c1->pos.y -= lbl_1_bss_50 / 30.0f;
                    if (c0->pos.y >= 0.0f) {
                        f4 = fn_1_760(time);
                        c0->delay = f4;
                        c0->phase = 0;
                        f5 = fn_1_760(time);
                        c1->delay = f5;
                        c1->phase = 0;
                        state->grid[0][i] = 0;
                        state->grid[1][i] = 0;
                    }
                }
                break;
        }
    }
}

/* World message handler. */
void fn_1_30B4(M752WORLD *w, M784MSG *msg)
{
    switch (msg->type) {
        case 0:
            M784_SET_CB(w->cb, lbl_1_data_238);
            break;
        case 3:
            w->flag538 = 0;
            break;
        case 7:
            M784_SET_CB(w->cb, lbl_1_data_244);
            break;
        case 8:
            w->sound = 0;
            fn_1_3510(w);
        /* falls through: the unused message types hold one codeless statement each, which keeps them separate
           switch targets (nine targets make the jump table; merged with the default it is a compare tree) */
        case 1:
            (void)0; // MATCH HACK
        case 2:
            (void)0; // MATCH HACK
        case 4:
            (void)0; // MATCH HACK
        case 5:
            (void)0; // MATCH HACK
        case 6:
            break;
    }
}

void fn_1_31A0(void *unused, M784MODELREC *model)
{
    if (model != 0) {
        if (model != 0) {
            fn_1_255D8(model, -1);
        }
        fn_1_186F0(model);
    }
}

/* Wobble of every cell: z swings back and forth and a second sway (f34) is added on top. */
void fn_1_31EC(M752WORLD *w)
{
    s32 row;
    s32 col;

    for (row = 0; row < 2; row++) {
        for (col = 0; col < 4; col++) {
            M752CELL *cell = &w->cell[row][col];
            Vec p = cell->pos;
            Vec q;

            switch (cell->st3C) {
                case 0:
                    cell->f18 += cell->f24 * (f32)cell->active;
                    if (cell->f18 > cell->f20 * (f32)cell->active) {
                        cell->st3C = 1;
                        cell->f24 = fn_1_28E24(0.3f, 0.6f);
                    }
                    break;
                case 1:
                    cell->f18 -= cell->f24 * (f32)cell->active;
                    if (cell->f18 < -cell->f20 * (f32)cell->active) {
                        cell->st3C = 0;
                        cell->f24 = fn_1_28E24(0.3f, 0.6f);
                    }
                    break;
            }
            q = lbl_1_rodata_230;
            q.z = cell->f18;
            fn_1_257D0(cell->mdl0, &q);
            fn_1_257D0(cell->mdl1, &q);
            switch (cell->st40) {
                case 0:
                    cell->f34 += cell->f28;
                    if (cell->f34 > cell->f2C) {
                        cell->st40 = 1;
                        cell->f34 = cell->f2C;
                        cell->f28 = fn_1_28E24(0.5f, 1.0f);
                    }
                    break;
                case 1:
                    cell->f34 -= cell->f28;
                    if (cell->f34 < -cell->f2C) {
                        cell->st40 = 0;
                        cell->f34 = -cell->f2C;
                        cell->f28 = fn_1_28E24(0.5f, 1.0f);
                    }
                    break;
            }
            p.y += cell->f34;
            fn_1_25740(cell->mdl0, &p);
            fn_1_25740(cell->mdl1, &p);
        }
    }
}

void fn_1_3510(M752WORLD *w)
{
    s32 row;
    s32 col;

    for (row = 0; row < 2; row++) {
        for (col = 0; col < 4; col++) {
            M752CELL *cell = &w->cell[row][col];

            cell->pos.y = lbl_1_rodata_184;
        }
    }
    printf(lbl_1_data_274);
}

/* Offset of grid step n. */
static inline f32 M752Step(f32 spacing, s32 n)
{
    return spacing * n;
}

static inline f32 M752StepScaled(f32 spacing, f32 scale, s32 n)
{
    return spacing * (scale * n);
}

/* Spawns a 3 x 4 burst of effects around pos. */
void fn_1_35A8(M752WORLD *w, M752CELL *cell, Vec *pos, Vec *dir, s32 n)
{
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++) {
            Vec p = *pos;

            M752VecSet(&p, (p.x - 100.0f) + M752StepScaled(100.0f, 0.8f, i), p.y, (p.z - 150.0f) + M752Step(100.0f, j));
            fn_1_F8FC(cell->fx2[i][j], &p, 0.8f);
            fn_1_F970(cell->fx2[i][j], &p, dir, n);
            fn_1_FD00(cell->fx2[i][j]);
        }
    }
}

/* Screen grab constructor: texture buffer for 320x240 RGB565 on the given screen half. */
static inline u8 *M752ByteVecData(M751BYTEVEC *self)
{
    u8 **pd = &self->data;

    return *pd;
}

/* vector<s8>(n, value): empty base, then the fill constructor body. */
static inline void M752ByteVecCtor(M751BYTEVEC *self, u32 n, s8 *val)
{
    M751BYTEVEC *v0 = self;
    M751BYTEVEC *v = v0;

    v->cap = 0;
    v->size = 0;
    v->data = NULL;
    fn_1_46A8(v, n, val);
}

M751GRAB *fn_1_37AC(M751GRAB *thisP, s32 side)
{
    M751GRAB *base = thisP;

    fn_1_21188((M783OBJ *)base, 3);
    fn_1_2371C(&base->hook);
    base->obj.vtbl = (void **)lbl_1_data_2C4;
    base->hook.vtbl = (void **)(lbl_1_data_2C4 + 0x10);
    thisP->obj.vtbl = (void **)lbl_1_data_2A0;
    thisP->hook.vtbl = (void **)(lbl_1_data_2A0 + 0x10);
    M752ByteVecCtor(&thisP->buf, GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0), &lbl_1_data_28E);
    thisP->side = side;
    fn_1_259EC((M751MODELREC *)&thisP->hook, 1);
    fn_1_259B4((M784MODELREC *)&thisP->hook, 4);
    GXInitTexObj(&thisP->tex, M752ByteVecData(&thisP->buf), 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&thisP->tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return thisP;
}

/* fn_1_3914 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_3914(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_186F0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_39A8 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_39A8(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_3A34 <- m751DLL:fn_1_C4E4 (100%) */
/* Screen grab dtor: also resets the indirect and tex coord state the water left behind. */
M751GRAB *fn_1_3A34(M751GRAB *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_2A0;
        thisP->hook.vtbl = (void **)(lbl_1_data_2A0 + 0x10);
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
                    u8 **pd = &thisP->buf.data;

                    if (*pd != 0) {
                        u8 **pd2 = &thisP->buf.data;
                        u8 *p = *pd2;

                        fn_1_186F0(p);
                    }
                }
            }
        }
        if (thisP != 0) {
            thisP->obj.vtbl = (void **)lbl_1_data_2C4;
            thisP->hook.vtbl = (void **)(lbl_1_data_2C4 + 0x10);
            fn_1_23770(&thisP->hook, 0);
            fn_1_21264(thisP, 0);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_3B90 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_3B90(void)
{
}

/* Screen grab draw: copy the framebuffer into the texture. */
void fn_1_3B94(M751GRAB *thisP, Mtx mtx)
{
    Mtx tex;
    Mtx proj;
    Vec unused;
    HU3D_CAMERA *cam;

    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    cam = &Hu3DCamera[thisP->side];
    GXSetNumTexGens(1);
    C_MTXLightPerspective(proj, cam->fov, cam->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(proj, mtx, tex);
    GXLoadTexMtxImm(tex, GX_TEXMTX0, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    unused = lbl_1_rodata_244;
    GXSetTexCopySrc(0, 0, 640, 480);
    GXSetTexCopyDst(320, 240, GX_TF_RGB565, GX_TRUE);
    {
        u8 **pd = &thisP->buf.data;
        u8 *a = *pd;
        u8 *data = a;

        GXCopyTex(data, GX_FALSE);
    }
}

/* Model id of a model record (one-line getter: its value goes through two s16 temps). */
static inline s16 M752RecModel(M751MODELREC *rec)
{
    return (s16)rec->model;
}

/* Object with a model record as its second base (at 0x10): the C++ upcast is null-checked. */
#pragma cplusplus on
struct M752ObjPart {
    u8 pad[0x10];
};
struct M752RecPart {
    s16 model;
};
struct M752ModelObjV : M752ObjPart, M752RecPart {
};
#pragma cplusplus reset

/* Water surface constructor. */
M752WATER *fn_1_3CCC(M752WATER *thisP, s32 side)
{
    u8 *p;
    M751GRAB *grab;
    M751MODELREC *r;
    M751GRAB *built;
    ANIMDATA *a;
    ANIMDATA *b;

    fn_1_21188((M783OBJ *)thisP, 3);
    fn_1_25174((M777MODEL *)&thisP->rec, 0x820002);
    thisP->obj.vtbl = (void **)lbl_1_data_290;
    grab = fn_1_185F0(sizeof(M751GRAB));
    if (grab != 0) {
        M751GRAB *obj = grab;

        fn_1_37AC(obj, side);
        built = obj;
        grab = built;
    }
    thisP->grab = grab;
    thisP->side = side;
    thisP->scrollA = 0.0f;
    thisP->scrollB = 0.0f;
    a = HuSprAnimRead(HuDataSelHeapReadNum(0x82001C, 0x10000000, 2));
    {
        ANIMDATA *volatile ta = a;
        ANIMDATA *volatile tb = ta;

        thisP->texA = tb;
    }
    b = HuSprAnimRead(HuDataSelHeapReadNum(0x82001D, 0x10000000, 2));
    {
        ANIMDATA *volatile ta = b;
        ANIMDATA *volatile tb = ta;

        thisP->texB = tb;
    }
    fn_1_259B4((M784MODELREC *)&thisP->rec, 4);
    fn_1_259EC(&thisP->rec, 1);
    fn_1_25B60(&thisP->rec, thisP);
    p = (u8 *)thisP;
    if (p != 0) {
        p += 0x10;
    }
    Hu3DModelMatHookSet(M752RecModel((M751MODELREC *)(p = p)), fn_1_41FC); // MATCH HACK
    return thisP;
}

#pragma dont_inline off
/* fn_1_3F64 <- m784DLL:fn_1_14644 (100%) */
M784MODELREC *fn_1_3F64(M784MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_255D8((M784MODELREC *)r, -1);
        }
        if (del > 0) {
            fn_1_186F0(r);
        }
    }
    return r;
}

#pragma dont_inline on
/* fn_1_3FC4 <- m783DLL:fn_1_DF68 (100%) */
/* Falling object dtor: releases its model, then the base object. */
void *fn_1_3FC4(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_290;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_255D8(&thisP->model, -1);
            }
        }
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
#undef thisP
}

#pragma dont_inline reset
/* fn_1_404C <- m751DLL:fn_1_D050 (99%) */
/* Tint every material color of a model and store the ambient color. */
void fn_1_404C(void *thisP, s32 model, f32 r, f32 g, f32 b)
{
    HU3D_MODEL *m = &Hu3DData[model];
    HSF_MATERIAL *mat = m->hsf->material;
    s32 n = m->hsf->materialNum;
    s32 i;

    for (i = 0; i < n; i++, mat++) {
        mat->color[0] *= r;
        mat->color[1] *= g;
        mat->color[2] *= b;
    }
    m->ambR = r;
    m->ambG = g;
    m->ambB = b;
}

/* fn_1_4168 <- m751DLL:fn_1_D16C (100%) */
/* Water surface update: scroll both ripple layers, wrapping into [0, 1). */
void fn_1_4168(M752WATER *thisP)
{
    thisP->scrollA -= 0.01f;
    if (thisP->scrollA < 0.0f) {
        thisP->scrollA += 1.0f;
    }
    thisP->scrollB -= 0.01f;
    if (thisP->scrollB < 0.0f) {
        thisP->scrollB += 1.0f;
    }
}

/* fn_1_41FC <- m751DLL:fn_1_D200 (100%) */
/* Water material hook trampoline (hookData = the water surface). */
void fn_1_41FC(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    fn_1_423C(drawObj->model->hookData, drawObj, mat);
}

/* Water material: the screen grab projected in screen space, warped by two scrolling ripple maps. */
extern f32 lbl_1_rodata_250;
extern f32 lbl_1_rodata_198;
extern f32 lbl_1_rodata_184;
#pragma dont_inline on
void fn_1_423C(M752WATER *thisP, HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    Mtx trans;
    Mtx tex;
    Mtx proj;
    HU3D_CAMERA *cam;

    {
        M751GRAB *grab = thisP->grab;
        GXTexObj *a = &grab->tex;
        GXTexObj *t = a;

        GXLoadTexObj(t, GX_TEXMAP0);
    }
    HuSprTexLoad(thisP->texA, 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    HuSprTexLoad(thisP->texB, 0, GX_TEXMAP3, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    GXSetTevColor(GX_TEVREG0, lbl_1_rodata_264);
    GXSetCullMode(GX_CULL_BACK);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZCompLoc(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetNumTevStages(2);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumTexGens(3);
    {
        cam = Hu3DCamera;
    }
    C_MTXLightPerspective(proj, cam->fov, cam->aspect, lbl_1_rodata_198, lbl_1_rodata_250, lbl_1_rodata_198, lbl_1_rodata_198);
    PSMTXConcat(proj, drawObj->matrix, tex);
    GXLoadTexMtxImm(tex, GX_TEXMTX0, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    PSMTXTrans(trans, lbl_1_rodata_184, thisP->scrollA, lbl_1_rodata_184);
    GXLoadTexMtxImm(trans, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    PSMTXTrans(trans, thisP->scrollB, thisP->scrollB, lbl_1_rodata_184);
    GXLoadTexMtxImm(trans, GX_TEXMTX2, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX2, GX_FALSE, GX_PTIDENTITY);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD2, GX_TEXMAP3);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexMtx(GX_ITM_1, lbl_1_rodata_268, 0);
    GXSetIndTexMtx(GX_ITM_2, lbl_1_rodata_280, 0);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_2);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
}
#pragma dont_inline off

/* fn_1_4624 <- m784DLL:fn_1_4B10 (100%) */
M784INTVEC *fn_1_4624(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_186F0(d);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_46A8 <- m751DLL:fn_1_DB58 (87%) */
/* vector<u8> fill constructor body: n copies of *val. */
#pragma cplusplus on
namespace std {
namespace __fn_1_46A8 {
extern "C" char lbl_1_data_31D[];
extern "C" char lbl_1_data_308[];
extern "C" void fn_1_46A8(__vector<s8, lbl_1_data_31D> *self, u32 count, const s8 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_308);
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

void fn_1_47A0(void)
{
    lbl_1_bss_48 = 0.27240694f;
    lbl_1_bss_4C = 75.0f;
    lbl_1_data_1A8[0] = -500.0f;
    lbl_1_data_1A8[2] = -500.0f;
    lbl_1_data_1A8[3] = 400.0f;
    lbl_1_data_1A8[5] = 500.0f;
    lbl_1_data_1C0[0] = -500.0f;
    lbl_1_data_1C0[2] = -500.0f;
    lbl_1_data_1C0[3] = -200.0f;
    lbl_1_data_1C0[5] = -500.0f;
    lbl_1_data_1C0[6] = 100.0f;
    lbl_1_data_1C0[8] = -500.0f;
    lbl_1_data_1C0[9] = 400.0f;
    lbl_1_data_1C0[11] = -500.0f;
    lbl_1_data_1C0[12] = 400.0f;
    lbl_1_data_1C0[14] = 500.0f;
    lbl_1_data_1C0[15] = 100.0f;
    lbl_1_data_1C0[17] = 500.0f;
    lbl_1_data_1C0[18] = -200.0f;
    lbl_1_data_1C0[20] = 500.0f;
    lbl_1_data_1C0[21] = -500.0f;
    lbl_1_data_1C0[23] = 500.0f;
    lbl_1_bss_50 = -200.0f;
}

/* fn_1_49CC <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_49CC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_30B4
}

/* fn_1_49D4 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_49D4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_26A8
}

/* fn_1_49DC <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_49DC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_4A50
}

/* fn_1_49E4 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_49E4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_3B94
}

/* fn_1_49EC <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_49EC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_3A34
}

/* fn_1_49F4 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_49F4(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_54 = NULL;
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_4A50 <- m784DLL:fn_1_1210 (100%) */
/* Base of the marker class: only the vtable pointers and the sub object are torn down. */
M784MARK *fn_1_4A50(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_2C4;
        thisP->vtbl14 = lbl_1_data_2C4 + 0x10;
        fn_1_23770((struct M784Hook_s *)thisP->sub10, 0);
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* Result scene constructor: the host character and the two stand-ins. */
M752SCENE *fn_1_4AD0(M752SCENE *thisP)
{
    M752BOT *bots[2];
    M777MODEL2 *host;
    M777MODEL2 *m;
    /* The host sits at 0x14 in the same shape as a bot (model, pos, rot, timer, unk20). */
    M752BOT *hostBot;
    M752VecPair starts;
    s32 i;
    s32 k;

    fn_1_21188((M783OBJ *)thisP, 2);
    fn_1_1C8CC((u8 *)thisP + 0x10);
    *(void **)((u8 *)thisP + 8) = lbl_1_data_3F8;
    *(void **)((u8 *)thisP + 0x10) = lbl_1_data_3F8 + 0x10;
    ((M752BOT *)&thisP->host)->timer = 0;
    __construct_array(thisP->bot, fn_1_4EE4, 0, sizeof(M752BOT), 2);
    thisP->phase = 0;
    hostBot = (M752BOT *)&thisP->host;
    for (k = 0; k < 2; k++) {
        bots[k] = &thisP->bot[k];
    }
    host = fn_1_185F0(0x10);
    if (host != 0) {
        host = fn_1_26D14(host, (M777MODEL *)0x820006);
    }
    hostBot->mdl = host;
    fn_1_259B4((M784MODELREC *)hostBot->mdl, 3);
    hostBot->pos.x = lbl_1_rodata_304;
    hostBot->pos.y = lbl_1_rodata_308;
    hostBot->pos.z = lbl_1_rodata_30C;
    hostBot->rot.x = lbl_1_rodata_308;
    hostBot->rot.y = lbl_1_rodata_310;
    hostBot->rot.z = lbl_1_rodata_308;
    fn_1_25740((M784MODELREC *)hostBot->mdl, &hostBot->pos);
    fn_1_257D0((M784MODELREC *)hostBot->mdl, &hostBot->rot);
    hostBot->unk20 = 0;
    fn_1_25620((M784MODELREC *)hostBot->mdl, 1);
    fn_1_26FCC(hostBot->mdl, lbl_1_rodata_2D8, 3);
    fn_1_27090(hostBot->mdl, 0x82000B, 0x40000001);
    fn_1_26078((M784MODELREC *)hostBot->mdl);
    starts = lbl_1_rodata_2EC;
    for (i = 0; i < 2; i++) {
        m = fn_1_185F0(0x10);
        if (m != 0) {
            m = fn_1_26D14(m, (M777MODEL *)0x82000E);
        }
        bots[i]->mdl = m;
        fn_1_259B4((M784MODELREC *)bots[i]->mdl, 3);
        {
            Vec *pos = &bots[i]->pos;

            pos->x = lbl_1_rodata_304;
            pos->y = lbl_1_rodata_308;
            pos->z = lbl_1_rodata_314;
        }
        {
            Vec *pos = &bots[i]->pos;

            pos->x = starts.v[i].x;
            pos->y = starts.v[i].y;
            pos->z = starts.v[i].z;
        }
        {
            Vec *rot = &bots[i]->rot;

            rot->x = lbl_1_rodata_308;
            rot->y = lbl_1_rodata_318;
            rot->z = lbl_1_rodata_308;
        }
        fn_1_25740((M784MODELREC *)bots[i]->mdl, &bots[i]->pos);
        fn_1_257D0((M784MODELREC *)bots[i]->mdl, &bots[i]->rot);
        bots[i]->unk20 = 0;
        fn_1_26FCC(bots[i]->mdl, lbl_1_rodata_2E4, 2);
        fn_1_27090(bots[i]->mdl, 0x82000F, 0x40000001);
        fn_1_26078((M784MODELREC *)bots[i]->mdl);
    }
    fn_1_1C9D4((u8 *)thisP + 0x10, 0);
    M784_SET_CB(thisP->cb, lbl_1_data_3B0);
    return thisP;
}

/* fn_1_4EE4 <- m784DLL:fn_1_760C (100%) */
void fn_1_4EE4(void *obj)
{
    ((M752BOT *)obj)->timer = 0;
}

#pragma dont_inline off
/* fn_1_4EF0 <- m709DLL:fn_1_1576C (100%) */
M709CAMERA *fn_1_4EF0(M709CAMERA *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_3F8;
        thisP->vtbl10 = lbl_1_data_3F8 + 0x10;
        fn_1_1C8E8(&thisP->vtbl10, 0);
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_4F70 <- m751DLL:fn_1_D8E0 (100%) */
void fn_1_4F70(register M752SCENE *thisP)
{
    if (fn_1_184A8((M751DELEGATE *)&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x84
            bl __ptmf_scall
            nop
        }
    }
}

/* Stand-in idle: when a stand-in's timer runs out, play its idle motion and restart the timer at random. */
void fn_1_4FB8(M752SCENE *thisP)
{
    s32 i;
    s32 t;

    for (i = 0; i < 2; i++) {
        M752BOT *bot = &thisP->bot[i];
        u8 done = 0;

        if (bot->timer > 0) {
            if ((bot->timer = bot->timer - 1) == 0) {
                done = 1;
            }
        }
        if (done) {
            fn_1_27184(bot->mdl, 0x820010, 8.0f, 8.0f, 0);
            t = (s32)fn_1_760(fn_1_28E24(1.0f, 3.0f));
            bot->timer = t;
        }
    }
}

/* Places the host and the two stand-ins and starts their entry motions. */
void fn_1_50AC(M752SCENE *thisP)
{
    Vec pos[2] = { { 950.0f, 0.0f, -400.0f }, { 900.0f, 0.0f, -200.0f } };
    Vec rot[2] = { { 0.0f, -40.0f, 0.0f }, { 0.0f, -40.0f, 0.0f } };
    M752BOT *bots[2];
    M752BOT *hostBot = (M752BOT *)&thisP->host;
    s32 i;

    fn_1_25658((M777MODEL *)hostBot->mdl, 1);
    for (i = 0; i < 2; i++) {
        bots[i] = &thisP->bot[i];
        fn_1_25740((M784MODELREC *)bots[i]->mdl, &pos[i]);
        fn_1_257D0((M784MODELREC *)bots[i]->mdl, &rot[i]);
        bots[i] = &thisP->bot[i];
        fn_1_27090(bots[i]->mdl, 0x82000F, 0x40000001);
    }
    M784_SET_CB(thisP->cb, lbl_1_data_3BC);
}

/* Result scene state machine: 0 start the reaction motions, 1 wait for the host motion to end. */
void fn_1_5244(M752SCENE *thisP)
{
    M752STATE *s0 = lbl_1_bss_14;
    M752STATE *s1 = s0;
    M752STATE *state = s1;
    M752BOT *hostBot = (M752BOT *)&thisP->host;

    switch (thisP->phase) {
        case 0:
            if (state->doneCount == 1) {
                M752BOT *bots[2];
                s32 i;

                fn_1_27090(hostBot->mdl, 0x82000C, 0x40000001);
                for (i = 0; i < 2; i++) {
                    bots[i] = &thisP->bot[i];
                    fn_1_27090(bots[i]->mdl, 0x820010, 0x40000001);
                }
            } else {
                fn_1_27090(hostBot->mdl, 0x82000D, 0);
            }
            thisP->phase = 1;
            break;
        case 1:
            if (fn_1_26924((M784MODELREC *)hostBot->mdl)) {
                fn_1_27090(hostBot->mdl, 0x82000B, 0x40000001);
                thisP->phase = 2;
                M784_SET_CB(thisP->cb, lbl_1_data_3C8);
            }
            break;
    }
}

void fn_1_53AC(M752SCENE *thisP, M784MSG *msg)
{
    s32 t0;
    s32 t1;

    switch (msg->type) {
        case 3:
            t0 = (s32)fn_1_760(fn_1_28E24(1.0f, 3.0f));
            thisP->bot[0].timer = t0;
            t1 = (s32)fn_1_760(fn_1_28E24(1.0f, 3.0f));
            thisP->bot[1].timer = t1;
            M784_SET_CB(thisP->cb, lbl_1_data_3D4);
            break;
        case 8:
            M784_SET_CB(thisP->cb, lbl_1_data_3E0);
            break;
        case 9:
            M784_SET_CB(thisP->cb, lbl_1_data_3EC);
            break;
    }
}

/* fn_1_5528 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_5528(void)
{
}

/* fn_1_552C <- m784DLL:fn_1_6CC8 (100%) */
/* Static initializer for the grid layout constants. */
void fn_1_552C(void)
{
    lbl_1_bss_58 = lbl_1_rodata_35C;
    lbl_1_bss_5C = lbl_1_rodata_360;
    lbl_1_data_338[0] = lbl_1_rodata_364;
    lbl_1_data_338[2] = lbl_1_rodata_364;
    lbl_1_data_338[3] = lbl_1_rodata_368;
    lbl_1_data_338[5] = lbl_1_rodata_36C;
    lbl_1_data_350[0] = lbl_1_rodata_364;
    lbl_1_data_350[2] = lbl_1_rodata_364;
    lbl_1_data_350[3] = lbl_1_rodata_370;
    lbl_1_data_350[5] = lbl_1_rodata_364;
    lbl_1_data_350[6] = lbl_1_rodata_374;
    lbl_1_data_350[8] = lbl_1_rodata_364;
    lbl_1_data_350[9] = lbl_1_rodata_368;
    lbl_1_data_350[11] = lbl_1_rodata_364;
    lbl_1_data_350[12] = lbl_1_rodata_368;
    lbl_1_data_350[14] = lbl_1_rodata_36C;
    lbl_1_data_350[15] = lbl_1_rodata_374;
    lbl_1_data_350[17] = lbl_1_rodata_36C;
    lbl_1_data_350[18] = lbl_1_rodata_370;
    lbl_1_data_350[20] = lbl_1_rodata_36C;
    lbl_1_data_350[21] = lbl_1_rodata_364;
    lbl_1_data_350[23] = lbl_1_rodata_36C;
}

/* fn_1_5740 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_5740(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_53AC
}

/* fn_1_5748 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_5748(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_4EF0
}

/* fn_1_5750 <- m784DLL:fn_1_4594 (100%) */
/* Sprite load (+lock). */
ANIMDATA *fn_1_5750(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline off
/* fn_1_579C <- m709DLL:fn_1_1568C (100%) */
M752CAM *fn_1_579C(M752CAM *thisP)
{
    fn_1_21188(&thisP->obj, 5);
    fn_1_1C8CC(&thisP->vtbl10);
    thisP->obj.vtbl = lbl_1_data_4B0;
    thisP->vtbl10 = lbl_1_data_4B0 + 0x10;
    fn_1_1BA4C(&thisP->cur);
    thisP->unk60 = 0;
    thisP->model = -1;
    M709_SET_CB(thisP->cb, lbl_1_data_498);
    fn_1_1C9D4(&thisP->vtbl10, 0);
    Hu3DCameraCreate(1);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_1B2E8(&thisP->cur.look, (M709POSE *)&lbl_1_rodata_398);
    return thisP;
}

/* fn_1_587C <- m709DLL:fn_1_1576C (100%) */
M752CAM *fn_1_587C(M752CAM *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = lbl_1_data_4B0;
        thisP->vtbl10 = lbl_1_data_4B0 + 0x10;
        fn_1_1C8E8(&thisP->vtbl10, 0);
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_58FC <- m737DLL:fn_1_81D0 (100%) */
/* Camera update: run the state, then apply camera 1. */
void fn_1_58FC(register M752CAM *thisP)
{
    if (fn_1_184A8((M751DELEGATE *)&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x6C
            bl __ptmf_scall
            nop
        }
    }
    fn_1_19D4C((M737CAMENT *)&thisP->cur, 0);
}

#pragma dont_inline reset
/* fn_1_5950 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_5950(void)
{
}

void fn_1_5954(M752CAM *thisP)
{
    Hu3DModelKill(thisP->model);
    M709_SET_CB(thisP->cb, lbl_1_data_4A4);
}

/* fn_1_59C0 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_59C0(void)
{
}

/* fn_1_59C4 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_59C4(void)
{
}

/* fn_1_59C8 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_59C8(void)
{
}

/* Result scene camera setup (message 8). */
void fn_1_59CC(u8 *thisP, M784MSG *msg)
{
    switch (msg->type) {
    case 8: {
        Vec pos = lbl_1_rodata_3D0;
        Vec up;
        Vec target;

        pos.x = lbl_1_rodata_3F4;
        pos.y = lbl_1_rodata_3F8;
        pos.z = lbl_1_rodata_3FC;
        up = lbl_1_rodata_3DC;
        target = lbl_1_rodata_3E8;
        target.x = lbl_1_rodata_400;
        target.y = lbl_1_rodata_3F4;
        target.z = lbl_1_rodata_404;
        Hu3DCameraKill(1);
        Hu3DCameraCreate(1);
        fn_1_19B54(thisP + 0x14);
        Hu3DBGColorSet(0, 0, 0);
        Hu3DCameraPerspectiveSet(1, lbl_1_rodata_408, lbl_1_rodata_40C, lbl_1_rodata_410, lbl_1_rodata_414);
        Hu3DCameraPosSetV(1, &pos, &up, &target);
        break;
    }
    }
}

/* fn_1_5B40 <- m784DLL:fn_1_6CC8 (100%) */
/* Static initializer for the grid layout constants. */
void fn_1_5B40(void)
{
    lbl_1_bss_60 = lbl_1_rodata_418;
    lbl_1_bss_64 = lbl_1_rodata_41C;
    lbl_1_data_420[0] = lbl_1_rodata_420;
    lbl_1_data_420[2] = lbl_1_rodata_420;
    lbl_1_data_420[3] = lbl_1_rodata_424;
    lbl_1_data_420[5] = lbl_1_rodata_400;
    lbl_1_data_438[0] = lbl_1_rodata_420;
    lbl_1_data_438[2] = lbl_1_rodata_420;
    lbl_1_data_438[3] = lbl_1_rodata_428;
    lbl_1_data_438[5] = lbl_1_rodata_420;
    lbl_1_data_438[6] = lbl_1_rodata_42C;
    lbl_1_data_438[8] = lbl_1_rodata_420;
    lbl_1_data_438[9] = lbl_1_rodata_424;
    lbl_1_data_438[11] = lbl_1_rodata_420;
    lbl_1_data_438[12] = lbl_1_rodata_424;
    lbl_1_data_438[14] = lbl_1_rodata_400;
    lbl_1_data_438[15] = lbl_1_rodata_42C;
    lbl_1_data_438[17] = lbl_1_rodata_400;
    lbl_1_data_438[18] = lbl_1_rodata_428;
    lbl_1_data_438[20] = lbl_1_rodata_400;
    lbl_1_data_438[21] = lbl_1_rodata_420;
    lbl_1_data_438[23] = lbl_1_rodata_400;
}

/* fn_1_5D54 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_5D54(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_59CC
}

/* fn_1_5D5C <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_5D5C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_587C
}

#pragma dont_inline off
/* fn_1_5D64 <- m735DLL:fn_1_0 (99%) */
/* Clears the three words at +4 (a position) and calls virtual slot 3 with it. */
#pragma dont_inline on
#pragma auto_inline off

#pragma cplusplus on
extern "C" void fn_1_5D64(M752CTRL *self)
{
    self->in.x = 0.0f;
    self->in.y = 0.0f;
    self->in.mag = 0.0f;
    ((M752CtrlInV *)self)->getInput(&self->in);
}
#pragma cplusplus reset

#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_5DD4 <- m709DLL:fn_1_70 (100%) */
M709HUMANCTRL *fn_1_5DD4(M709HUMANCTRL *thisP, M709CTRLOWNER *owner)
{
    M709PCTRL *base = &thisP->base;
    s32 pno;

    base->vtbl = &lbl_1_data_608;
    base->owner = owner;
    fn_1_18AFC(&base->vpad, 1, 0.0f);
    thisP->base.vtbl = &lbl_1_data_5F4;
    pno = owner->playerNo;
    thisP->padNo = GwPlayerConf[pno].padNo;
    return thisP;
}

#pragma dont_inline off
/* fn_1_5E70 <- m737DLL:fn_1_11C (100%) */
void fn_1_5E70(PADCTRL *thisP, PADIN *out)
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

/* COM controller constructor. */
void *fn_1_60D4(u8 *thisP, void *owner, s32 a, s32 b, s32 dif)
{
    u8 *base = thisP; /* base controller part: vtable, owner, virtual pad */
    s32 slot;

    *(void **)base = &lbl_1_data_608;
    *(void **)(base + 0x20) = owner;
    fn_1_18AFC((M709VPAD *)(base + 0x24), 1, 0.0f);
    fn_1_1C8CC(thisP + 0x48);
    *(void **)thisP = lbl_1_data_5CC;
    *(void **)(thisP + 0x48) = lbl_1_data_5CC + 0x14;
    *(s32 *)(thisP + 0x68) = a;
    *(s32 *)(thisP + 0x6C) = -1;
    thisP[0x70] = 0;
    *(s32 *)(thisP + 0x74) = dif;
    *(s32 *)(thisP + 0x78) = b;
    fn_1_1C9D4(thisP + 0x48, 0);
    slot = *(s32 *)((u8 *)owner + 0x44);
    *(s32 *)(thisP + 0x64) = GwPlayerConf[slot].padNo;
    *(void **)(thisP + 0x1C) = *(void **)((u8 *)owner + 0xB0);
    *(f32 *)(thisP + 0x4C) = 0.0f;
    *(f32 *)(thisP + 0x50) = 0.0f;
    *(f32 *)(thisP + 0x54) = 0.0f;
    fn_1_6268(thisP);
    M784_SET_CB(*(M784DELEGATE *)(thisP + 0x90), lbl_1_data_550);
    return thisP;
}

/* fn_1_6240 <- m784DLL:fn_1_C078 (100%) */
void fn_1_6240(u8 *thisP)
{
    fn_1_6294(thisP);
}

/* fn_1_6268 <- m735DLL:fn_1_598 (100%) */
/* Clears the five result words at +0x7C of a controller. */
void fn_1_6268(u8 *thisP)
{
    *(s32 *)(thisP + 0x7C) = 0;
    *(s32 *)(thisP + 0x80) = 0;
    *(s32 *)(thisP + 0x84) = 0;
    *(s32 *)(thisP + 0x88) = 0;
    *(s32 *)(thisP + 0x8C) = 0;
}

/* Resets the player controller: clears the counters, aims at the player and runs the pending delegate. */
void fn_1_6294(register u8 *thisP)
{
    *(s32 *)(thisP + 0x7C) = 0;
    *(s32 *)(thisP + 0x80) = 0;
    *(s32 *)(thisP + 0x84) = 0;
    *(s32 *)(thisP + 0x88) = 0;
    *(s32 *)(thisP + 0x8C) = 0;
    fn_1_18EC4((ANGLEOBJ *)(thisP + 0x24), *(MGPLAYER **)(thisP + 0x1C));
    fn_1_18C94((M709VPAD *)(thisP + 0x24), (Vec *)(thisP + 0x4C), 0.1f);
    if (fn_1_184A8((M751DELEGATE *)(thisP + 0x90))) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x90
            bl __ptmf_scall
            nop
        }
    }
}

#pragma dont_inline reset
/* fn_1_6328 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_6328(void)
{
}

#pragma dont_inline off
/* COM controller: choose a target cell and a random offset inside it, then wait for the move. */
void fn_1_632C(u8 *thisP)
{
    M752STATE *state;
    M752REC *rec;
    Vec cur;
    M752IntPair w;
    s32 idx;
    s32 cell;
    s32 ofs;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    rec = &state->rec[*(s32 *)(thisP + 0x68)];
    cur = rec->pos;
    w = lbl_1_rodata_474;

    fn_1_6AA8((struct M752ComCtrl_s *)thisP);
    if (thisP[0x70] == 0) {
        cell = *(s32 *)(thisP + 0x6C);
        ofs = *(s32 *)(thisP + 0x68) * 4;
        idx = cell + ofs;
        M752VecSet(&cur, ((Vec *)lbl_1_data_4F0)[idx].x, 0.0f,
            ((Vec *)lbl_1_data_4F0)[idx].z + fn_1_28E24(lbl_1_rodata_47C, lbl_1_rodata_480));
        M752VecCopy((Vec *)(thisP + 0x58), &cur);
        thisP[0x70] = 1;
    }
    M784_SET_CB(*(M784DELEGATE *)(thisP + 0x90), lbl_1_data_55C);
}
#pragma dont_inline reset

#pragma dont_inline off
/* COM controller move: steers toward the target cell, jumps when aligned or in range, stops when close. */
void fn_1_64B4(u8 *thisP)
{
    M752STATE *state;
    M752REC *rec;
    f32 dist;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    rec = &state->rec[*(s32 *)(thisP + 0x68)];
    dist = 0.0f;
    {
        Vec cur = *(Vec *)(thisP + 0x58);
        Vec tgt = rec->pos;
        Vec dir = { 0.0f, 0.0f, 0.0f };
        Vec normal = { 0.0f, 0.0f, 0.0f };

        M752VecSet(&cur, cur.x, 0.0f, cur.z);
        M752VecSet(&tgt, tgt.x, 0.0f, tgt.z);
        MgActorColNormalSet(*(MGACTOR **)(*(u8 **)(thisP + 0x1C) + 0x3C), (HuVecF *)&normal);
        dist = sqrt(PSVECSquareDistance(&cur, &tgt));
        PSVECSubtract(&cur, &tgt, &dir);
        PSVECNormalize(&dir, &dir);
        PSVECScale(&dir, (Vec *)(thisP + 0x4C), 9.333333f);
        if (*(s32 *)(thisP + 0x74) >= 1) {
            if ((f32)state->unk6C >= fn_1_760(15.0f)) {
                if (normal.y < cos(0.7853981633974483) || (dist <= 300.0f && dist >= 100.0f)) {
                    fn_1_18C74((ANGLEOBJ *)(thisP + 0x24));
                }
            }
        }
    }
    if (dist < lbl_1_bss_70) {
        *(f32 *)(thisP + 0x4C) = 0.0f;
        *(f32 *)(thisP + 0x50) = 0.0f;
        *(f32 *)(thisP + 0x54) = 0.0f;
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x90), lbl_1_data_568);
        thisP[0x70] = 0;
    }
}
#pragma dont_inline reset

/* fn_1_68F8 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_68F8(void)
{
}

/* fn_1_68FC <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_68FC(void)
{
}

/* COM controller message handler. */
void fn_1_6900(u8 *thisP, M784MSG *msg)
{
    M752STATE *state;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    switch (msg->type) {
        case 0: {
            Vec *src = &state->rec[*(s32 *)(thisP + 0x68)].pos;

            *(f32 *)(thisP + 0x58) = src->x;
            *(f32 *)(thisP + 0x5C) = src->y;
            *(f32 *)(thisP + 0x60) = src->z;
            break;
        }
        case 3:
            M784_SET_CB(*(M784DELEGATE *)(thisP + 0x90), lbl_1_data_574);
            break;
        case 5:
            *(f32 *)(thisP + 0x4C) = 0.0f;
            *(f32 *)(thisP + 0x50) = 0.0f;
            *(f32 *)(thisP + 0x54) = 0.0f;
            thisP[0x70] = 0;
            M784_SET_CB(*(M784DELEGATE *)(thisP + 0x90), lbl_1_data_580);
            break;
        case 7:
            *(f32 *)(thisP + 0x4C) = 0.0f;
            *(f32 *)(thisP + 0x50) = 0.0f;
            *(f32 *)(thisP + 0x54) = 0.0f;
            M784_SET_CB(*(M784DELEGATE *)(thisP + 0x90), lbl_1_data_58C);
            break;
    }
}

/* COM controller fields used by the target choice (0x9C bytes, fn_1_60D4). */
typedef struct M752ComCtrl_s {
    /* 0x00 */ u8 pad0[0x68];
    /* 0x68 */ s32 slot;
    /* 0x6C */ s32 cell; /* chosen target cell */
    /* 0x70 */ u8 picked;
    /* 0x74 */ s32 dif;
    /* 0x78 */ s32 unk78;
} M752COMCTRL;

/* COM choice of a target cell: random, or one the pick mask still allows, depending on difficulty. */
#pragma dont_inline off
void fn_1_6AA8(M752COMCTRL *thisP)
{
    M752STATE *state = M752StateGet();
    M784INTVEC cand;
    s32 n;
    s32 choice;
    s32 mask;
    s32 mode;

    M752IntVecCtor(&cand);
    {
        u8 pick[4] = { 0, 0, 0, 0 }; /* per cell: offered this turn */
        s32 j;
        s32 k;

        n = 0;
        choice = fn_1_28D40() % 4;
        mode = 0;
        mask = state->unk90;
        mask = ~state->unk90;
        if (state->unk70 > lbl_1_rodata_440[thisP->dif]) {
            if (!(lbl_1_rodata_430[thisP->dif] > fn_1_28D40() % 100)) {
                mode = 1;
            }
        }
        switch (mode) {
            case 0:
                for (j = 0; j < 4; j++) {
                    if (mask & (1 << j)) {
                        pick[j] = 1;
                        fn_1_12CC(&cand, M752IntVecEnd(&cand), 1, &j);
                        n++;
                    } else {
                        pick[j] = 0;
                    }
                }
                break;
            case 1:
                for (k = 0; k < 4; k++) {
                    if (mask & (1 << k)) {
                        pick[k] = 0;
                    } else {
                        pick[k] = 1;
                        fn_1_12CC(&cand, M752IntVecEnd(&cand), 1, &k);
                        n++;
                    }
                }
                break;
        }
        if (n != 0) {
            s32 *sel = M752IntVecAt(&cand, fn_1_28D40() % n);

            choice = *sel;
            printf(lbl_1_data_5B8, choice);
        }
        thisP->cell = choice;
    }
    M752IntVecDtor(&cand);
}
#pragma dont_inline reset

/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
/* AI target pick: the nearest row (player 0-3, not its own, not finished) to the character. */
M701INTVEC *fn_1_6D60(M701INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_186F0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

M701INTVEC *fn_1_6DF4(M701INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_6E80 @ 0x1264 */
/* Destructor: derived vtable data_148, secondary base at +0x48, then the base class part. */
u8 *fn_1_6E80(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_5CC;
        *(void **)(thisP + 0x48) = lbl_1_data_5CC + 0x14;
        fn_1_1C8E8(thisP + 0x48, 0);
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_608;
            fn_1_18B90(thisP + 0x24, -1);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

M701CTRL *fn_1_6F14(M701CTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (M701CTRLVTBL *)&lbl_1_data_608;
        fn_1_18B90(&thisP->vpad, -1);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_6F78 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_6F78(void)
{
}

#pragma dont_inline on
/* fn_1_6F7C <- m737DLL:fn_1_1528 (100%) */
/* Pad controller dtor. */
PADCTRL *fn_1_6F7C(PADCTRL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = &lbl_1_data_5F4;
        if (thisP != 0) {
            thisP->base.vtbl = &lbl_1_data_608;
            fn_1_18B90(&thisP->base.ang, -1);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

void fn_1_6FF4(void)
{
    lbl_1_bss_68 = 0.27240694f;
    lbl_1_bss_6C = 75.0f;
    lbl_1_data_4D8[0] = -500.0f;
    lbl_1_data_4D8[2] = -500.0f;
    lbl_1_data_4D8[3] = 400.0f;
    lbl_1_data_4D8[5] = 500.0f;
    lbl_1_data_4F0[0] = -500.0f;
    lbl_1_data_4F0[2] = -500.0f;
    lbl_1_data_4F0[3] = -200.0f;
    lbl_1_data_4F0[5] = -500.0f;
    lbl_1_data_4F0[6] = 100.0f;
    lbl_1_data_4F0[8] = -500.0f;
    lbl_1_data_4F0[9] = 400.0f;
    lbl_1_data_4F0[11] = -500.0f;
    lbl_1_data_4F0[12] = 400.0f;
    lbl_1_data_4F0[14] = 500.0f;
    lbl_1_data_4F0[15] = 100.0f;
    lbl_1_data_4F0[17] = 500.0f;
    lbl_1_data_4F0[18] = -200.0f;
    lbl_1_data_4F0[20] = 500.0f;
    lbl_1_data_4F0[21] = -500.0f;
    lbl_1_data_4F0[23] = 500.0f;
    lbl_1_bss_70 = 100.0f;
}

asm void fn_1_7220(void)
{
    nofralloc
    subi r3, r3, 0x48
    b fn_1_6900
}

asm void fn_1_7228(void)
{
    nofralloc
    subi r3, r3, 0x48
    b fn_1_6E80
}

#pragma dont_inline reset
#pragma dont_inline off
/* fn_1_7230 <- m784DLL:fn_1_A110 (100%) */
/* Sprite load (no lock). */
ANIMDATA *fn_1_7230(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}
#pragma dont_inline reset

#pragma dont_inline off
M752STAGE *fn_1_7274(M752STAGE *thisP)
{
    lbl_1_bss_20 = thisP;
    M752IntVecCtor((M784INTVEC *)&thisP->anims);
    M752IntVecCtor((M784INTVEC *)&thisP->b);
    M752IntVecCtor((M784INTVEC *)&thisP->c);
    {
        ANIMDATA *anim = fn_1_7230(0x82001E);

        fn_1_12CC((M784INTVEC *)&thisP->anims, M752IntVecEnd((M784INTVEC *)&thisP->anims), 1, (s32 *)&anim);
    }
    {
        ANIMDATA *anim = fn_1_7230(0x82001F);

        fn_1_12CC((M784INTVEC *)&thisP->anims, M752IntVecEnd((M784INTVEC *)&thisP->anims), 1, (s32 *)&anim);
    }
    {
        ANIMDATA *anim = fn_1_7230(0x820020);

        fn_1_12CC((M784INTVEC *)&thisP->anims, M752IntVecEnd((M784INTVEC *)&thisP->anims), 1, (s32 *)&anim);
    }
    {
        ANIMDATA *anim = fn_1_7230(0x820021);

        fn_1_12CC((M784INTVEC *)&thisP->anims, M752IntVecEnd((M784INTVEC *)&thisP->anims), 1, (s32 *)&anim);
    }
    return thisP;
}
#pragma dont_inline reset

/* fn_1_7484 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_7484(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_186F0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_7518 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_7518(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_75A4 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_75A4(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_84C0(p, 0);
        }
        if (del > 0) {
            fn_1_186F0(p);
        }
    }
    return p;
}

/* fn_1_7604 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_7604(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_84C0((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_186F0(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
/* fn_1_765C <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_765C(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_186F0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_76F0 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_76F0(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

M784GAMEDATA *fn_1_777C(M784GAMEDATA *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->pad18 != 0 && &thisP->pad18 != 0 && &thisP->pad18 != 0) {
            void **p = &thisP->unk20;

            if (*p != 0) {
                void **q = &thisP->unk20;
                void *d = *q;

                fn_1_186F0(d);
            }
        }
        if (&thisP->vecB != 0 && &thisP->vecB != 0) {
            fn_1_84C0((M784VEC *)&thisP->vecB, 0);
        }
        if (thisP != 0 && thisP != 0 && thisP != 0) {
            s32 *const *p = &thisP->vecA.data;

            if (*p != 0) {
                s32 **q = &thisP->vecA.data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (thisP != 0) {
            lbl_1_bss_20 = 0;
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_7888 <- m784DLL:Game_InitF (100%) */
void fn_1_7888(void *data)
{
    struct M784StateObj_s *obj = fn_1_185F0(0x78);

    if (obj != 0) {
        obj = fn_1_579C(obj);
    }
}

void fn_1_78CC(void *data)
{
    M752WORLD *w = fn_1_185F0(0x54C);
    M752WATER *water;

    if (w != 0) {
        w = fn_1_1A10(w);
    }
    water = fn_1_185F0(0x2C);
    if (water != 0) {
        water = fn_1_3CCC(water, 0);
    }
}

/* fn_1_793C <- m782DLL:fn_1_1918 (100%) */
/* Creates the two player entities. */
void fn_1_793C(M782WORLD *w)
{
    s32 arr[2];
    s32 i;

    fn_1_132F4(arr);
    for (i = 0; i < 2; i++) {
        M782PLAYER *p = fn_1_185F0(0xC8);

        if (p != 0) {
            p = fn_1_8818(p, i, arr[i]);
        }
    }
}

void fn_1_79B4(void *data)
{
    Vec pos = { 0.0f, 0.0f, 0.0f };
    void *obj;

    pos.x = 100.0f;
    pos.y = 60.000004f;
    pos.z = 0.0f;
    obj = fn_1_185F0(0x70);
    if (obj != 0) {
        obj = fn_1_BED0(obj, pos);
    }
}

/* fn_1_7A70 <- m784DLL:Game_InitF (100%) */
void fn_1_7A70(void *data)
{
    struct M784StateObj_s *obj = fn_1_185F0(0x1C);

    if (obj != 0) {
        obj = fn_1_B7E0(obj);
    }
}

#pragma dont_inline off
/* Vector set from loose components (args evaluated right to left). */
static void M751_VecSet(Vec *v, double x, double y, double z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* vector<Vec> end address. */
static inline Vec **M752VecVecDataRef(M752VECVEC *self)
{
    return &self->data;
}

static inline Vec *M752VecVecEnd(M752VECVEC *self)
{
    return *M752VecVecDataRef(self) + self->count;
}

/* Setup: for every placed object of the layout model 0x820005, remember its position and radius in the stage
   vectors and create a mist ring and a wave ring there. */
void fn_1_7AB4(M752STAGE *thisP)
{
    M751MODELREC *layout;
    HSF_DATA *hsf;
    HSF_OBJECT *obj;
    void *o;
    void *o2;
    s32 n;
    Vec pos;
    Vec rot;
    Vec scale;

    MDLNEW(layout, 0x820005);
    {
        s16 id = (s16)layout->model;

        hsf = Hu3DData[id].hsf;
    }
    obj = hsf->object;
    for (n = 0; n < hsf->objectNum; n++, obj++) {
        f32 radius;

        if (0.0f == obj->mesh.base.pos.x && 0.0f == obj->mesh.base.pos.z) {
            continue;
        }
        M752VecSet(&pos, obj->mesh.base.pos.x, obj->mesh.base.pos.y, obj->mesh.base.pos.z);
        M752VecSet(&scale, obj->mesh.base.scale.x, obj->mesh.base.scale.y, obj->mesh.base.scale.z);
        M752VecSet(&rot, obj->mesh.base.rot.x, obj->mesh.base.rot.y, obj->mesh.base.rot.z);
        fn_1_7F10((M783VEC *)&thisP->b, M752VecVecEnd(&thisP->b), 1, &pos);
        radius = 100.0f * scale.z;
        fn_1_12CC(&thisP->c, M752IntVecEnd(&thisP->c), 1, (s32 *)&radius);
        o = fn_1_185F0(0x48);
        if (o != 0) {
            o = fn_1_FD8C(o, 0, &pos, &scale, &rot);
        }
        o2 = fn_1_185F0(0x4C);
        if (o2 != 0) {
            o2 = fn_1_11C70(o2, 0, &pos, &rot, &scale);
        }
    }
    if (layout != 0) {
        if (layout != 0) {
            fn_1_255D8(layout, -1);
        }
        fn_1_186F0(layout);
    }
}
#pragma dont_inline on

/* fn_1_7D6C <- m784DLL:Game_InitF (100%) */
void fn_1_7D6C(void *data)
{
    struct M784StateObj_s *obj = fn_1_185F0(0x90);

    if (obj != 0) {
        obj = fn_1_4AD0(obj);
    }
}

void fn_1_7DB0(void *data)
{
    M752VecTriple pos = lbl_1_rodata_518;
    Vec vel;
    s32 i;

    pos.v[0].x = lbl_1_rodata_514;
    pos.v[0].y = lbl_1_rodata_548;
    pos.v[0].z = lbl_1_rodata_54C;
    pos.v[1].x = lbl_1_rodata_550;
    pos.v[1].y = lbl_1_rodata_548;
    pos.v[2].x = lbl_1_rodata_554;
    pos.v[2].y = lbl_1_rodata_548;
    pos.v[2].z = lbl_1_rodata_558;
    vel = lbl_1_rodata_53C;
    for (i = 0; i < 3; i++) {
        void *obj = fn_1_185F0(0xC0);

        if (obj != 0) {
            obj = fn_1_D66C(obj, &pos.v[i], &vel);
        }
    }
}

#pragma dont_inline off
/* fn_1_7F10 <- m783DLL:fn_1_4470 (54%) */
/* vector<Vec>::insert(pos, n, value). */
void fn_1_7F10(M783VEC *v, Vec *pos, u32 n, Vec *volatile val) // MATCH HACK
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
    M783VEC *volatile owner;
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
    M783VEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M783VEC *volatile v54;
    u32 volatile cap50;
    Vec **volatile p4c;
    Vec *volatile p48;
    Vec *volatile a44;
    Vec *volatile a40;
    Vec *volatile a3c;
    M783VEC *volatile o38;
    M783VEC *volatile v34;
    M783VEC *volatile v30;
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
        fprintf((void *)(&__files[2]), "vector::insert length error\n");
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
        n98 = fn_1_185F0(cap * 12);
        if (n98 == 0) {
            fprintf((void *)(&__files[2]), "Memory allocation failure");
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
        if ((M783VEC *)&tmp != v) {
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
        fn_1_854C((M783INTVEC *)((M751VEC *)&tmp));
        if (tmp.data != 0) {
            d78 = tmp.data;
            fn_1_186F0(d78);
        }
    }
}

#pragma dont_inline on
/* fn_1_84C0 <- m784DLL:fn_1_19DF0 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_84C0(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_854C(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_186F0(d);
        }
        if (del > 0) {
            fn_1_186F0(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* fn_1_854C <- m783DLL:fn_1_4AAC (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_854C {
extern "C" void fn_1_854C(__vector<__vec3> *self)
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
/* fn_1_85A8 <- m784DLL:fn_1_6CC8 (100%) */
/* Static initializer for the grid layout constants. */
void fn_1_85A8(void)
{
    lbl_1_bss_78 = lbl_1_rodata_55C;
    lbl_1_bss_7C = lbl_1_rodata_560;
    lbl_1_data_658[0] = lbl_1_rodata_564;
    lbl_1_data_658[2] = lbl_1_rodata_564;
    lbl_1_data_658[3] = lbl_1_rodata_568;
    lbl_1_data_658[5] = lbl_1_rodata_56C;
    lbl_1_data_670[0] = lbl_1_rodata_564;
    lbl_1_data_670[2] = lbl_1_rodata_564;
    lbl_1_data_670[3] = lbl_1_rodata_570;
    lbl_1_data_670[5] = lbl_1_rodata_564;
    lbl_1_data_670[6] = lbl_1_rodata_50C;
    lbl_1_data_670[8] = lbl_1_rodata_564;
    lbl_1_data_670[9] = lbl_1_rodata_568;
    lbl_1_data_670[11] = lbl_1_rodata_564;
    lbl_1_data_670[12] = lbl_1_rodata_568;
    lbl_1_data_670[14] = lbl_1_rodata_56C;
    lbl_1_data_670[15] = lbl_1_rodata_50C;
    lbl_1_data_670[17] = lbl_1_rodata_56C;
    lbl_1_data_670[18] = lbl_1_rodata_570;
    lbl_1_data_670[20] = lbl_1_rodata_56C;
    lbl_1_data_670[21] = lbl_1_rodata_564;
    lbl_1_data_670[23] = lbl_1_rodata_56C;
}

/* fn_1_87BC <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_87BC(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* Intrusive list constructor: the derived part hands `this` on to the base constructor. */
static inline void M752ListBaseCtor(M709LIST *self)
{
    fn_1_B2FC(self);
}

static inline void M752ListCtor(M709LIST *self)
{
    M709LIST *base = self;

    M752ListBaseCtor(base);
}

#pragma dont_inline off
/* Player entity constructor: creates the MgPlayer, the controller, the effect objects and registers the motions. */
#pragma cplusplus on
extern "C" u8 *fn_1_8818(u8 *self, s32 slot, s32 pad)
{
    MGACTOR_PARAM param;
    void *ctrl;
    s32 i;

    fn_1_21188((M783OBJ *)self, 1);
    fn_1_1C8CC(self + 0x10);
    *(void **)(self + 8) = lbl_1_data_8BC;
    *(void **)(self + 0x10) = lbl_1_data_8BC + 0x10;
    *(s32 *)(self + 0x14) = 0;
    *(s32 *)(self + 0x18) = 0;
    M752ListCtor((M709LIST *)(self + 0x34));
    *(s32 *)(self + 0x44) = pad;
    *(s32 *)(self + 0x48) = slot;
    *(s32 *)(self + 0xB4) = 0;
    *(s32 *)(self + 0xB8) = -1;
    M752IntVecCtor((M784INTVEC *)(self + 0xBC));
    *(s32 *)(self + 0x80) = GwPlayerConf[*(s32 *)(self + 0x44)].charNo;
    fn_1_1C9D4(self + 0x10, 0);
    M752DelegateSet((M784DELEGATE *)(self + 0x70), (M784DELEGATE *)&lbl_1_data_7F0);
    param.height = 150.0f;
    param.radius = 60.000004f;
    param.param = *(s32 *)(self + 0x48);
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = 0;
    param.narrowHook = 0;
    param.correctHook = 0;
    *(MGPLAYER **)(self + 0xB0) = MgPlayerCreate(pad, &param, 4, 1, 3, 0);
    *(s16 *)(self + 0x7C) = *(s32 *)((u8 *)(*(MGPLAYER **)(self + 0xB0))->actor + 4);
    *(s16 *)(self + 0x7E) = *(s16 *)((u8 *)*(MGPLAYER **)(self + 0xB0) + 2);
    Hu3DModelShadowSet(*(s16 *)(self + 0x7C));
    Hu3DModelLayerSet(*(s16 *)(self + 0x7C), 3);
    CharEffectLayerSet(7);
    CharModelVoiceFlagSet(*(s32 *)(self + 0x80), 1);
    Hu3DModelCameraSet(*(s16 *)(self + 0x7C), 1);
    *(f32 *)(self + 0x98) = 0.0f;
    *(f32 *)(self + 0x9C) = 0.0f;
    *(f32 *)(self + 0xA0) = 0.0f;
    {
        Vec *home = &((Vec *)lbl_1_data_7A8)[*(s32 *)(self + 0x48)];

        *(f32 *)(self + 0x1C) = home->x;
        *(f32 *)(self + 0x20) = home->y;
        *(f32 *)(self + 0x24) = home->z;
    }
    *(f32 *)(self + 0x90) = -90.0f;
    *(s32 *)(self + 0x84) = 0;
    MgActorPosSetHit(*(MGPLAYER **)(self + 0xB0), (HuVecF *)(self + 0x1C));
    Hu3DModelPosSetV(*(s16 *)(self + 0x7C), (Vec *)(self + 0x1C));
    Hu3DModelRotSet(*(s16 *)(self + 0x7C), 0.0f, *(f32 *)(self + 0x90), 0.0f);
    MgActorRotYSet(*(MGACTOR **)(*(u8 **)(self + 0xB0) + 0x3C), *(f32 *)(self + 0x90));
    MgPlayerVibrateCreate(*(MGPLAYER **)(self + 0xB0));
    MgPlayerDespawnSet(*(MGACTOR **)(*(u8 **)(self + 0xB0) + 0x3C));
    MgPlayerAttrSet(*(MGPLAYER **)(self + 0xB0), 1);
    ctrl = fn_1_8F38(self, pad, *(s32 *)(self + 0x48), (s32)*(MGPLAYER **)(self + 0xB0));
    if (*(void **)(self + 0xB4) != ctrl) {
        /* the old controller's virtual destructor */

        delete *(M752CtrlInV **)(self + 0xB4);
        *(void **)(self + 0xB4) = ctrl;
    }
    printf(lbl_1_data_7FC, pad, *(s32 *)(self + 0x48));
    *(s32 *)(self + 0xC0) = 0;
    fn_1_9360((struct M752Ent_s *)self, 0xB00000);
    fn_1_9360((struct M752Ent_s *)self, 0xB00001);
    fn_1_9360((struct M752Ent_s *)self, 0xB00002);
    fn_1_9360((struct M752Ent_s *)self, 0xB00003);
    fn_1_9360((struct M752Ent_s *)self, 0xB00004);
    fn_1_9360((struct M752Ent_s *)self, 0xAA0020);
    fn_1_9360((struct M752Ent_s *)self, 0xB00022);
    fn_1_9360((struct M752Ent_s *)self, 0xAA0031);
    fn_1_9360((struct M752Ent_s *)self, 0xB0001F);
    fn_1_9360((struct M752Ent_s *)self, 0xB00010);
    MgActorColMaskSet(*(MGACTOR **)(*(u8 **)(self + 0xB0) + 0x3C), 1);
    CharMotionDataClose(*(s16 *)(self + 0x7E));
    MgPlayerColAttrSet(*(MGPLAYER **)(self + 0xB0), 0x200);
    MgPlayerColAttrSet(*(MGPLAYER **)(self + 0xB0), 0x10);
    MgPlayerColAttrSet(*(MGPLAYER **)(self + 0xB0), 2);
    MgPlayerColAttrSet(*(MGPLAYER **)(self + 0xB0), 0x40);
    MgPlayerColAttrSet(*(MGPLAYER **)(self + 0xB0), 0x80);
    for (i = 0; i < 4; i++) {
        u8 *fx = (u8 *)fn_1_185F0(0x48);

        if (fx != 0) {
            fx = fn_1_113F0(fx, 1);
        }
        *(u8 **)(self + 0x54 + i * 4) = fx;
    }
    {
        Vec v = { 2.0f, 2.0f, 2.0f };
        u8 *smoke = (u8 *)fn_1_185F0(0x30);

        if (smoke != 0) {
            smoke = fn_1_EEBC(smoke, 1, &v, 10);
        }
        *(u8 **)(self + 0x50) = smoke;
    }
    {
        M751SHADOW *sh = (M751SHADOW *)fn_1_185F0(0x2C);

        if (sh != 0) {
            sh = fn_1_124B0(sh, 1, 60.000004f, 1);
        }
        *(M751SHADOW **)(self + 0x64) = sh;
    }
    *(f32 *)(self + 0x28) = 0.0f;
    *(f32 *)(self + 0x2C) = 0.0f;
    *(f32 *)(self + 0x30) = 0.0f;
    *(s32 *)(self + 0x68) = 0;
    *(f32 *)(self + 0x6C) = 0.0f;
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Scene object view: two words, then the vtable (virtual destructor first). */
#pragma cplusplus on
class M752ObjV {
public:
    void *link[2];
    virtual ~M752ObjV() = 0;
    virtual void update() = 0;
};

/* Dust-trail entity destructor: releases the effect objects, the model and the controller. */
extern "C" void *fn_1_8D5C(u8 *self, s16 del)
{
    if (self != 0) {
        M784MODELREC *model;
        s32 i;
        void **p;
        void **q;
        M709LISTNODE *h;
        void *c4;
        M709LISTNODE *b;
        M709LISTNODE *n1;
        M709LISTNODE *n0;
        M709LISTNODE *end;
        M709LISTNODE **pe;
        M709LISTNODE *begin;
        M709LISTNODE **pb;
        M709LISTNODE *out;

        *(void **)(self + 8) = lbl_1_data_8BC;
        *(void **)(self + 0x10) = lbl_1_data_8BC + 0x10;
        for (i = 0; i < 4; i++) {
            delete *(M752ObjV **)(self + 0x54 + i * 4);
        }
        MgPlayerColDisable(*(MGACTOR **)(*(u8 **)(self + 0xB0) + 0x3C));
        if (self + 0xBC != 0 && self + 0xBC != 0 && self + 0xBC != 0) {
            p = (void **)(self + 0xC4);
            if (*p != 0) {
                q = (void **)(self + 0xC4);
                c4 = *q;
                fn_1_186F0(c4);
            }
        }
        if (self + 0xB4 != 0) {
            delete *(M752CtrlInV **)(self + 0xB4);
        }
        if (self + 0x34 != 0 && self + 0x34 != 0 && self + 0x34 != 0) {
            n0 = &((M709LIST *)(self + 0x34))->head;
            n1 = n0;
            end = n1;
            pe = &end;
            h = &((M709LIST *)(self + 0x34))->head;
            b = h->next;
            begin = b;
            pb = &begin;
            fn_1_B220(&out, (M709LIST *)(self + 0x34), pb, pe);
        }
        if (self + 0x14 != 0) {
            model = *(M784MODELREC **)(self + 0x14);
            if (model != 0) {
                if (model != 0) {
                    fn_1_255D8(model, -1);
                }
                fn_1_186F0(model);
            }
        }
        fn_1_1C8E8(self + 0x10, 0);
        fn_1_21264(self, 0);
        if (del > 0) {
            fn_1_186F0(self);
        }
    }
    return self;
}
#pragma cplusplus reset

void *fn_1_8F38(u8 *owner, s32 slot, s32 a, s32 b)
{
    if (GwPlayerConf[slot].iscom != 0) {
        u8 *obj = fn_1_185F0(0x9C);

        if (obj != 0) {
            obj = fn_1_60D4(obj, owner, a, b, GwPlayerConf[slot].dif);
        }
        return obj;
    } else {
        M709HUMANCTRL *obj = fn_1_185F0(0x4C);

        if (obj != 0) {
            obj = fn_1_5DD4(obj, (M709CTRLOWNER *)owner);
        }
        return obj;
    }
}

#pragma dont_inline off
/* Dust trail: follows the player and emits an effect every 0.2 s. */
void fn_1_9010(u8 *thisP, Vec *pos)
{
    Vec p = *pos;
    Vec scale = { 1.0f, 1.0f, 1.0f };
    Vec q = p;
    Mtx m;

    PSVECAdd(&q, (Vec *)(thisP + 0x28), &q);
    q.y -= 80.0f;
    fn_1_12664(*(M751SHADOW **)(thisP + 0x64), &q);
    {
        Vec back = { 0.0f, 0.0f, -60.000004f };
        Vec out;

        PSMTXRotRad(m, 'y', 0.017453292f * *(f32 *)(thisP + 0x9C));
        PSMTXMultVec(m, &back, &out);
        PSVECAdd(&p, &out, &out);
    }
    *(f32 *)(thisP + 0x6C) += 0.016666666666666666;
    if (*(f32 *)(thisP + 0x6C) > 0.2f) {
        fn_1_1157C(*(u8 **)(thisP + 0x54 + *(s32 *)(thisP + 0x68) * 4), &p, (Vec *)(thisP + 0x98), 1.0f, &scale);
        *(s32 *)(thisP + 0x68) = *(s32 *)(thisP + 0x68) + 1;
        *(s32 *)(thisP + 0x68) = *(s32 *)(thisP + 0x68) % 4;
        *(f32 *)(thisP + 0x6C) = 0.0f;
    }
}
#pragma dont_inline reset

/* Entity update: run the pending delegate, follow the actor, then the common part. */
#pragma cplusplus on
extern "C" void fn_1_91C0(u8 *self)
{
    M752STATE *state;
    M752CTRL *ctrl;
    M752STATE *s0;
    M752STATE *s1;
    M752CTRL *c0;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    c0 = *(M752CTRL **)(self + 0xB4);
    ctrl = c0;
    fn_1_5D64(ctrl);
    if (fn_1_184A8((M751DELEGATE *)(self + 0x70))) {
        (((M752Cls *)self)->*(*(M752PMF0 *)(self + 0x70)))();
    }
    if (!state->rec[*(s32 *)(self + 0x48)].done) {
        MgActorPosGet(*(MGACTOR **)(*(u8 **)(self + 0xB0) + 0x3C), (HuVecF *)(self + 0x1C));
    }
    MgActorRotYGet(*(MGACTOR **)(*(u8 **)(self + 0xB0) + 0x3C), (float *)(self + 0x90));
    fn_1_A780((struct M752Ent_s *)self);
}
#pragma cplusplus reset

#pragma dont_inline off
static inline s16 *M752MotAt(M709S16VEC *v, u32 idx)
{
    return (s16 *)fn_1_AB50(v, idx);
}

/* fn_1_9274 <- m709DLL:fn_1_138C4 (92%) */
void fn_1_9274(u8 *thisP, u32 mot, u8 force, u8 loop, f32 blend)
{
    if (*(u32 *)(thisP + 0xB8) != mot || force != 0) {
        s16 id = *M752MotAt((M709S16VEC *)(thisP + 0xBC), mot);

        CharModelAttrSet(*(s16 *)(thisP + 0x7E), 0x40000002);
        if (force == 1) {
            CharMotionSet(*(s16 *)(thisP + 0x7E), id);
        } else {
            CharMotionShiftSet(*(s16 *)(thisP + 0x7E), id, 0.0f, blend, loop == 0 ? 0x40000001 : 0);
        }
        CharMotionSpeedSet(*(s16 *)(thisP + 0x7E), 1.0f);
        *(u32 *)(thisP + 0xB8) = mot;
    }
}

#pragma dont_inline on
/* fn_1_9360 <- m737DLL:fn_1_AC08 (100%) */
/* Create a character motion and append its id. */
void fn_1_9360(struct M752Ent_s *thisP, u32 dataNum)
{
    s16 mot = CharMotionCreate(thisP->charNo, dataNum);
    u16 **pd = &thisP->motions.data;
    u16 *end = *pd + thisP->motions.count;

    fn_1_ABC8((M737S16VEC *)&thisP->motions, end, 1, (u16 *)&mot);
}

#pragma dont_inline off
/* Entity message handler (spawn, ready, finish, despawn, result). */
void fn_1_93D4(u8 *thisP, M784MSG *msg)
{
    M752STATE *state;
    M752REC *rec;
    s32 frames;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    rec = &state->rec[*(s32 *)(thisP + 0x48)];
    switch (msg->type) {
        case 0:
            MgPlayerSpawn(*(MGPLAYER **)(thisP + 0xB0), (HuVecF *)(thisP + 0x1C));
            MgPlayerComStkOn(*(MGPLAYER **)(thisP + 0xB0));
            fn_1_9274(thisP, 2, 0, 0, 8.0f);
            M752DelegateSet((M784DELEGATE *)(thisP + 0x70), &lbl_1_data_810);
            break;
        case 3:
            MgPlayerSpawn(*(MGPLAYER **)(thisP + 0xB0), (HuVecF *)(thisP + 0x1C));
            MgPlayerAttrReset(*(MGPLAYER **)(thisP + 0xB0), 1);
            MgActorColMaskSet(*(MGACTOR **)(*(u8 **)(thisP + 0xB0) + 0x3C), 0x11);
            M752DelegateSet((M784DELEGATE *)(thisP + 0x70), &lbl_1_data_81C);
            break;
        case 7:
            state->unk74 = 1;
            if (rec->done) {
                fn_1_9274(thisP, 5, 0, 0, 8.0f);
            } else {
                MgPlayerAttrSet(*(MGPLAYER **)(thisP + 0xB0), 1);
            }
            break;
        case 8: {
            Vec home = ((Vec *)lbl_1_data_7D8)[*(s32 *)(thisP + 0x48)];

            frames = fn_1_760(1.0f);
            *(s32 *)(thisP + 0x18) = frames;
            MgPlayerDespawnSet(*(MGACTOR **)(*(u8 **)(thisP + 0xB0) + 0x3C));
            Hu3DModelPosSetV(*(s16 *)(thisP + 0x7C), &home);
            Hu3DModelRotSet(*(s16 *)(thisP + 0x7C), 0.0f, -30.0f, 0.0f);
            fn_1_9274(thisP, 0, 0, 0, 0.0f);
            M752DelegateSet((M784DELEGATE *)(thisP + 0x70), &lbl_1_data_828);
            break;
        }
        case 9:
            if (!rec->done && state->doneCount == 1) {
                fn_1_9274(thisP, 8, 0, 1, 8.0f);
            } else {
                fn_1_9274(thisP, 7, 0, 1, 8.0f);
            }
            break;
    }
}
#pragma dont_inline reset

void fn_1_987C(u8 *thisP)
{
    Vec target = { 0.0f, 0.5f, 0.0f };

    target.x = 450.0f;
    fn_1_A164(thisP);
    if (MgActorVecChase(*(MGPLAYER **)(thisP + 0xB0), (HuVecF *)&target, 9.333333f, 50.0f)) {
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x70), lbl_1_data_85C);
    }
}

void fn_1_9940(u8 *thisP)
{
    fn_1_A164(thisP);
    MgPlayerModeSet(*(MGPLAYER **)(thisP + 0xB0), 1);
    M784_SET_CB(*(M784DELEGATE *)(thisP + 0x70), lbl_1_data_868);
}

void fn_1_99B4(u8 *thisP)
{
    Vec target = lbl_1_data_7C0[*(s32 *)(thisP + 0x48)];

    if (MgActorVecChase(*(MGPLAYER **)(thisP + 0xB0), (HuVecF *)&target, 9.333333f, 50.0f)) {
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x70), lbl_1_data_874);
    }
}

extern f32 lbl_1_rodata_6A4; /* 1000.0f, lane spacing */

void fn_1_9A6C(u8 *thisP)
{
    Vec target = { 0.0f, 0.0f, 0.0f };

    target.x = 300.0f;
    target.y = 0.0f;
    target.z = -500.0f + *(s32 *)(thisP + 0x48) * lbl_1_rodata_6A4;
    if (MgActorVecChase(*(MGPLAYER **)(thisP + 0xB0), (HuVecF *)&target, 9.333333f, 50.0f)) {
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x70), lbl_1_data_880);
    }
}

void fn_1_9B84(u8 *thisP)
{
    M752STATE *state;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    if (state->unk76) {
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x70), lbl_1_data_88C);
    }
}

/* Entity state change (unless the game is frozen). */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_9C00(u8 *self)
{
    M752STATE *state;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    if (state->unk76 == 0) {
        MgPlayerModeSet(*(MGPLAYER **)(self + 0xB0), 1);
        M784DELEGATE cb = lbl_1_data_898;
        (void)self; // MATCH HACK
        (void)self; // MATCH HACK
        *(M784DELEGATE *)(self + 0x70) = cb;
    }
}
#pragma cplusplus reset

void fn_1_9CA4(u8 *thisP)
{
    Vec target = { 0.0f, 0.0f, 0.0f };

    target.x = 0.0f;
    target.y = 0.0f;
    target.z = -500.0f + *(s32 *)(thisP + 0x48) * lbl_1_rodata_6A4;
    if (MgActorVecChase(*(MGPLAYER **)(thisP + 0xB0), (HuVecF *)&target, 9.333333f, 50.0f)) {
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x70), lbl_1_data_8A4);
    }
}

/* Entity follow and dust trail: eases the height toward -60 and emits a dust effect every 0.2 s. */
#pragma dont_inline off
void fn_1_9DBC(u8 *thisP)
{
    *(f32 *)(thisP + 0x20) = *(f32 *)(thisP + 0x20) + 0.05f * (-60.0f - *(f32 *)(thisP + 0x20));
    fn_1_9010(thisP, (Vec *)(thisP + 0x1C));
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x7C), (Vec *)(thisP + 0x1C));
}
#pragma dont_inline reset

#pragma dont_inline off
/* Entity reset: puts the actor back at its start position and clears its attributes. */
void fn_1_9F9C(u8 *thisP)
{
    Vec zero = { 0.0f, 0.0f, 0.0f };
    MGACTOR *act;
    HuVecF *dst;

    MgActorPosSetHit(*(MGPLAYER **)(thisP + 0xB0), (HuVecF *)(thisP + 0x1C));
    MgActorPosSet(*(MGACTOR **)(*(u8 **)(thisP + 0xB0) + 0x3C), (HuVecF *)(thisP + 0x1C));
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x7C), (Vec *)(thisP + 0x1C));
    Hu3DModelRotSet(*(s16 *)(thisP + 0x7C), 0.0f, *(f32 *)(thisP + 0x90), 0.0f);
    MgActorRotYSet(*(MGACTOR **)(*(u8 **)(thisP + 0xB0) + 0x3C), *(f32 *)(thisP + 0x90));
    MgPlayerModeAttrReset(*(MGPLAYER **)(thisP + 0xB0), 0x1F);
    MgPlayerAttrReset(*(MGPLAYER **)(thisP + 0xB0), 0x304);
    Hu3DModelScaleSet(*(s16 *)(thisP + 0x7C), 1.0f, 1.0f, 1.0f);
    Hu3DModelAttrReset(*(s16 *)(thisP + 0x7C), 1);
    (*(u8 **)(thisP + 0xB0))[0x12] = 0;
    *(f32 *)(*(u8 **)(thisP + 0xB0) + 0x14) = 0.0f;
    *(f32 *)(*(u8 **)(thisP + 0xB0) + 0x18) = 0.0f;
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0xB0) + 0x3C) + 0x68) = 0.0f;
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0xB0) + 0x3C) + 0x70) = 0.0f;
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0xB0) + 0x3C) + 0x38) = 0.0f;
    M752VecCopy((Vec *)(*(u8 **)(*(u8 **)(thisP + 0xB0) + 0x3C) + 0x20), &zero);
    M752VecCopy((Vec *)(*(u8 **)(*(u8 **)(thisP + 0xB0) + 0x3C) + 0x2C), &zero);
}
#pragma dont_inline reset

void fn_1_A164(u8 *thisP)
{
    *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0xB0) + 0x3C) + 0x70) += *(f32 *)(*(u8 **)(*(u8 **)(thisP + 0xB0) + 0x3C) + 0x6C);
}

#pragma dont_inline off
/* Entity falls below the floor: rumble, mark the competitor done, spawn the smoke burst and reset the actor. */
void fn_1_A188(u8 *thisP)
{
    M752STATE *state;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    if (*(f32 *)(thisP + 0x20) <= -150.0f) {
        omVibrate(*(s32 *)(thisP + 0x44), 0x14, 0x14, 0);
        fn_1_157D8(1, 0x689, (Vec *)(thisP + 0x1C));
        state->rec[*(s32 *)(thisP + 0x48)].done = 1;
        {
            Vec pos = *(Vec *)(thisP + 0x1C);
            Vec scale = { 1.0f, 1.0f, 1.0f };

            pos.y += 100.0f;
            fn_1_F8FC(*(M751FX **)(thisP + 0x50), &pos, 1.0f);
            fn_1_F970(*(u8 **)(thisP + 0x50), &pos, &scale, 10);
            fn_1_FD00(*(M751FX **)(thisP + 0x50));
        }
        fn_1_126FC(*(M751SHADOW **)(thisP + 0x64), 1);
        MgActorColMaskSet(*(MGACTOR **)(*(u8 **)(thisP + 0xB0) + 0x3C), 0);
        MgPlayerDespawnSet(*(MGACTOR **)(*(u8 **)(thisP + 0xB0) + 0x3C));
        MgPlayerAttrSet(*(MGPLAYER **)(thisP + 0xB0), 1);
        fn_1_9F9C(thisP);
        Hu3DModelLayerSet(*(s16 *)(thisP + 0x7C), 3);
        fn_1_9274(thisP, 5, 0, 0, 8.0f);
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x70), lbl_1_data_8B0);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* Moves the entity toward target; returns 1 when it is already close enough. */
u8 fn_1_A52C(u8 *thisP, Vec *target)
{
    Vec dir;

    if (sqrt(PSVECSquareDistance(target, (Vec *)(thisP + 0x1C))) < 50.0) {
        return 1;
    }
    dir = *(Vec *)(thisP + 0x1C);
    PSVECSubtract(target, &dir, &dir);
    if (PSVECSquareMag(&dir) == 0.0f) {
        return 0;
    }
    PSVECNormalize(&dir, &dir);
    PSVECScale(&dir, &dir, 9.333333f);
    PSVECAdd((Vec *)(thisP + 0x1C), &dir, (Vec *)(thisP + 0x1C));
    MgActorPosSetRaw(*(MGACTOR **)(*(u8 **)(thisP + 0xB0) + 0x3C), (HuVecF *)(thisP + 0x1C));
    Hu3DModelPosSetV(*(s16 *)(thisP + 0x7C), (Vec *)(thisP + 0x1C));
    return 0;
}

/* Remembers which of the 4 anchor points of this entity is nearest. */
void fn_1_A780(struct M752Ent_s *thisP)
{
    M752STATE *state;
    M752REC *rec;
    s32 best;
    f32 bestDist;
    s32 k;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    rec = &state->rec[thisP->slot];
    best = 0;
    bestDist = 10000.0f;
    for (k = 0; k < 4; k++) {
        f32 d = sqrt(PSVECSquareDistance(&thisP->pos, &lbl_1_data_720[thisP->slot * 4 + k]));

        if (d < bestDist) {
            bestDist = d;
            best = k;
        }
    }
    rec->unk1C = best;
}
#pragma dont_inline on

#pragma dont_inline reset
/* fn_1_A9AC <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_A9AC(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_186F0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_AA40 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_AA40(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_AACC <- m784DLL:fn_1_4B10 (100%) */
M784INTVEC *fn_1_AACC(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_186F0(d);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_AB50 <- m709DLL:fn_1_14904 (100%) */
u16 *fn_1_AB50(M709S16VEC *thisP, u32 idx)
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

/* fn_1_ABC8 <- m737DLL:fn_1_BF78 (85%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_ABC8 {
extern "C" char lbl_1_data_91B[];
extern "C" char lbl_1_data_8FE[];
extern "C" void fn_1_ABC8(__vector<u16, lbl_1_data_91B> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_8FE);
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
/* fn_1_AF78 <- m784DLL:fn_1_9F44 (98%) */
#pragma cplusplus on
class M752CtrlV {
public:
    virtual ~M752CtrlV();
};
#pragma cplusplus reset

#pragma auto_inline off

#pragma cplusplus on
extern "C" M784CTRLHOLDER *fn_1_AF78(M784CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M752CtrlV *)self->ctrl;
        if (del > 0) {
            fn_1_186F0(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma auto_inline reset

#pragma dont_inline off
/* fn_1_AFF4 <- m709DLL:fn_1_5CC (94%) */
typedef struct M753ListNode_s {
    /* 0x0 */ struct M753ListNode_s *prev;
    /* 0x4 */ struct M753ListNode_s *next;
} M753LISTNODE;

void *fn_1_AFF4(M709LIST *thisP, s16 del)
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

                fn_1_B220(&out, thisP, pb, pe);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_B08C <- m709DLL:fn_1_664 (93%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_B08C {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_B220(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_B220(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_B220(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_B08C(__pointer_list *self, s16 mode)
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


#pragma dont_inline reset
/* fn_1_B11C <- m781DLL:fn_1_27CC (100%) */
/* Holder of one model (pointer at +0): deletes the model, then itself. */
void *fn_1_B11C(M781OWNER2 *thisP, s16 del)
{
    if (thisP != 0) {
        M781MODEL *m = thisP->model;

        if (m != 0) {
            if (m != 0) {
                fn_1_255D8(m, -1);
            }
            fn_1_186F0(m);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_B198 <- m709DLL:fn_1_162C (82%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_B198 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_B220(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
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
    void clear() { fn_1_B220(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_B220(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_B198(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_B220(self, self->tail().next, self->end());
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

/* fn_1_B220 <- m709DLL:fn_1_16B4 (96%) */
/* list::erase(first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_B220 {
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
extern "C" __list_iterator fn_1_B220(__pointer_list *self, __list_iterator first, __list_iterator last)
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


/* Hand-written small functions (no twin in m784DLL). */
void fn_1_B2FC(M701LIST *list)
{
    M701LISTNODE *node;
    M701LISTNODE *self;

    list->count = 0;
    node = &list->head;
    self = node;
    self->next = self;
    self->prev = self;
}

/* Static data setup of the entity module: camera/anchor tables and frame counts. */
void fn_1_B330(void)
{
    lbl_1_bss_80 = 0.27240694f;
    lbl_1_bss_84 = 75.0f;
    lbl_1_data_708[0] = -500.0f;
    lbl_1_data_708[2] = -500.0f;
    lbl_1_data_708[3] = 400.0f;
    lbl_1_data_708[5] = 500.0f;
    ((f32 *)lbl_1_data_720)[0] = -500.0f;
    ((f32 *)lbl_1_data_720)[2] = -500.0f;
    ((f32 *)lbl_1_data_720)[3] = -200.0f;
    ((f32 *)lbl_1_data_720)[5] = -500.0f;
    ((f32 *)lbl_1_data_720)[6] = 100.0f;
    ((f32 *)lbl_1_data_720)[8] = -500.0f;
    ((f32 *)lbl_1_data_720)[9] = 400.0f;
    ((f32 *)lbl_1_data_720)[11] = -500.0f;
    ((f32 *)lbl_1_data_720)[12] = 400.0f;
    ((f32 *)lbl_1_data_720)[14] = 500.0f;
    ((f32 *)lbl_1_data_720)[15] = 100.0f;
    ((f32 *)lbl_1_data_720)[17] = 500.0f;
    ((f32 *)lbl_1_data_720)[18] = -200.0f;
    ((f32 *)lbl_1_data_720)[20] = 500.0f;
    ((f32 *)lbl_1_data_720)[21] = -500.0f;
    ((f32 *)lbl_1_data_720)[23] = 500.0f;
    lbl_1_bss_88 = fn_1_A18(2);
    lbl_1_bss_8C = (s32)fn_1_A04(3.5);
    lbl_1_bss_90 = (s32)fn_1_A04(3.5);
    lbl_1_data_7A8[0] = 600.0f;
    lbl_1_data_7A8[1] = 50.0f;
    lbl_1_data_7A8[2] = 0.0f;
    lbl_1_data_7A8[3] = 800.0f;
    lbl_1_data_7A8[4] = 50.0f;
    lbl_1_data_7A8[5] = 0.0f;
    ((f32 *)lbl_1_data_7C0)[0] = 450.0f;
    ((f32 *)lbl_1_data_7C0)[1] = 0.0f;
    ((f32 *)lbl_1_data_7C0)[2] = -500.0f;
    ((f32 *)lbl_1_data_7C0)[3] = 450.0f;
    ((f32 *)lbl_1_data_7C0)[4] = 0.0f;
    ((f32 *)lbl_1_data_7C0)[5] = 500.0f;
    lbl_1_data_7D8[0] = 300.0f;
    lbl_1_data_7D8[1] = 50.0f;
    lbl_1_data_7D8[2] = 0.0f;
    lbl_1_data_7D8[3] = 600.0f;
    lbl_1_data_7D8[4] = 50.0f;
    lbl_1_data_7D8[5] = 0.0f;
    lbl_1_bss_9C = 100.0f;

}

#pragma dont_inline reset
/* fn_1_B788 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_B788(void)
{
}

/* fn_1_B78C <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_B78C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_93D4
}

/* fn_1_B794 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_B794(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_8D5C
}

/* fn_1_B79C <- m784DLL:fn_1_A110 (100%) */
/* Sprite load (no lock). */
ANIMDATA *fn_1_B79C(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

u8 *fn_1_B7E0(u8 *thisP)
{
    u8 *base = thisP;
    u8 *p;
    u8 *first = base;

    fn_1_23828(first);
    *(void **)(base + 8) = lbl_1_data_9D8;
    *(s32 *)(base + 0xC) = 0;
    fn_1_238EC(base, (u8 *)&lbl_1_bss_104);
    fn_1_1C8CC(thisP + 0x10);
    p = thisP + 0x14;
    if (p != 0) {
        p -= 0x14;
    }
    lbl_1_bss_1C = (GAMESHELL *)p;
    *(void **)(thisP + 8) = lbl_1_data_9B0;
    *(void **)(thisP + 0x10) = lbl_1_data_9B0 + 0x14;
    thisP[0x18] = 0;
    fn_1_1C9D4(thisP + 0x10, 0);
    return thisP;
}

/* fn_1_B8AC @ 0x10058 */
/* Match timer wrapper destructor: kills the MgTimer, clears the singleton (bss_3C), runs the base destructors. */
u8 *fn_1_B8AC(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_9B0;
        *(void **)(thisP + 0x10) = lbl_1_data_9B0 + 0x14;
        MgTimerKill(*(MGTIMER **)(thisP + 0x14));
        if (thisP + 0x14 != 0) {
            lbl_1_bss_1C = NULL;
        }
        fn_1_1C8E8(thisP + 0x10, 0);
        if (thisP != 0) {
            *(void **)(thisP + 8) = lbl_1_data_9D8;
            if (thisP != 0) {
                fn_1_23834(thisP, 0);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_B96C <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_B96C(void)
{
}

/* fn_1_B970 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_B970(void)
{
}

void fn_1_B974(u8 *thisP)
{
    u8 box[0x2C];

    *(MGTIMER **)(thisP + 0x14) = MgTimerCreate(0);
    MgTimerParamSet(*(MGTIMER **)(thisP + 0x14), 0x708, 0, 0);
    MgTimerBackColorSet(*(MGTIMER **)(thisP + 0x14), 0, 0, 0);
    MgTimerRecordDispOn(*(MGTIMER **)(thisP + 0x14));
    fn_1_298E4((SCOREBOX *)box, 0x32, 0x32);
    fn_1_29BD0((SCOREBOX *)box, -1);
    thisP[0x18] = 1;
}

/* fn_1_B9FC <- m784DLL:Timer_DoneCheck (100%) */
/* True once the MgTimer has run out and the wrapper has started it. */
u8 fn_1_B9FC(M784TIMER *thisP)
{
    u8 ret = 0;

    if (MgTimerDoneCheck(thisP->timer) && thisP->started) {
        ret = 1;
    }
    return ret;
}

/* Timer holder message handler: 3 creates and shows the timer, 7 stops it. */
void fn_1_BA54(u8 *thisP, M784MSG *msg)
{
    switch (msg->type) {
        case 3: {
            M752SCOREBOX box;

            *(MGTIMER **)(thisP + 0x14) = MgTimerCreate(0);
            MgTimerParamSet(*(MGTIMER **)(thisP + 0x14), 0x708, 0, 0);
            MgTimerBackColorSet(*(MGTIMER **)(thisP + 0x14), 0, 0, 0);
            MgTimerRecordDispOn(*(MGTIMER **)(thisP + 0x14));
            fn_1_298E4(&box, 0x32, 0x32);
            fn_1_29BD0(&box, -1);
            thisP[0x18] = 1;
            MgTimerModeOnSet(*(MGTIMER **)(thisP + 0x14), 1);
            break;
        }
        case 7:
            if (*(s32 *)((u8 *)*(MGTIMER **)(thisP + 0x14) + 0x14) == 0) {
                *(s32 *)((u8 *)*(MGTIMER **)(thisP + 0x14) + 0x14) = 1;
                *(s32 *)*(MGTIMER **)(thisP + 0x14) = 1;
            }
            break;
        case 2:
            break;
    }
}

/* fn_1_BB44 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_BB44(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_1C = NULL;
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_BBA0 <- m784DLL:fn_1_6CC8 (100%) */
/* Static initializer for the grid layout constants. */
void fn_1_BBA0(void)
{
    lbl_1_bss_A0 = 0.27240694f;
    lbl_1_bss_A4 = 75.0f;
    lbl_1_data_938[0].x = -500.0f;
    lbl_1_data_938[0].z = -500.0f;
    lbl_1_data_938[1].x = 400.0f;
    lbl_1_data_938[1].z = 500.0f;
    lbl_1_data_950[0].x = -500.0f;
    lbl_1_data_950[0].z = -500.0f;
    lbl_1_data_950[1].x = -200.0f;
    lbl_1_data_950[1].z = -500.0f;
    lbl_1_data_950[2].x = 100.0f;
    lbl_1_data_950[2].z = -500.0f;
    lbl_1_data_950[3].x = 400.0f;
    lbl_1_data_950[3].z = -500.0f;
    lbl_1_data_950[4].x = 400.0f;
    lbl_1_data_950[4].z = 500.0f;
    lbl_1_data_950[5].x = 100.0f;
    lbl_1_data_950[5].z = 500.0f;
    lbl_1_data_950[6].x = -200.0f;
    lbl_1_data_950[6].z = 500.0f;
    lbl_1_data_950[7].x = -500.0f;
    lbl_1_data_950[7].z = 500.0f;
}

/* fn_1_BDB4 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_BDB4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_BA54
}

/* fn_1_BDBC <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_BDBC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_B8AC
}

#pragma dont_inline on
/* fn_1_BDC4 <- m783DLL:fn_1_1E0F4 (100%) */

void *fn_1_BDC4(void *obj, s16 del)
{
#define thisP ((M783OBJ *)obj)
    if (thisP != 0) {
        thisP->vtbl = (void **)lbl_1_data_9D8;
        if (thisP != 0) {
            fn_1_23834((LNODE_783 *)thisP, 0);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}
#undef thisP

#pragma dont_inline off
/* fn_1_BE30 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_BE30(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_23834((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_186F0(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
/* fn_1_BE88 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_BE88(void)
{
}

/* fn_1_BE8C <- m784DLL:fn_1_A110 (100%) */
/* Sprite load (no lock). */
ANIMDATA *fn_1_BE8C(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

/* Character stand-in at pos: model 0x820006, four hand items (right and left) and the idle motions. */
#pragma dont_inline off
#pragma cplusplus on
extern "C" u8 *fn_1_BED0(u8 *self, Vec pos)
{
    s32 frames;
    s32 i;
    s32 k;

    fn_1_21188((M783OBJ *)self, 2);
    fn_1_26D14((M777MODEL2 *)(self + 0x10), (M777MODEL *)0x820006);
    fn_1_1C8CC(self + 0x20);
    *(void **)(self + 8) = lbl_1_data_B38;
    *(void **)(self + 0x20) = lbl_1_data_B38 + 0x10;
    *(Vec *)(self + 0x24) = pos;
    frames = fn_1_760(0.0f);
    *(s32 *)(self + 0x30) = frames;
    *(s32 *)(self + 0x34) = 0;
    fn_1_1C9D4(self + 0x20, 0);
    {
    u32 itemKeys[4] = { 0x820022, 0x820023, 0x820024, 0x820025 };

    for (i = 0; i < 4; i++) {
        M777MODEL *m = (M777MODEL *)fn_1_185F0(2);
        M777MODEL *m2;

        if (m != 0) {
            m = fn_1_25174(m, itemKeys[i]);
        }
        *(M777MODEL **)(self + 0x44 + i * 4) = m;
        m2 = (M777MODEL *)fn_1_185F0(2);
        if (m2 != 0) {
            m2 = fn_1_25174(m2, itemKeys[i]);
        }
        *(M777MODEL **)(self + 0x54 + i * 4) = m2;
    }
    }
    {
    Vec rot = { 0.0f, 270.0f, 0.0f };

    fn_1_26FCC((M777MODEL2 *)(self + 0x10), lbl_1_rodata_7A0, 4);
    fn_1_25658((M777MODEL *)(self + 0x10), 0x40000002);
    fn_1_25620((M784MODELREC *)(self + 0x10), 0x40000001);
    fn_1_27090((M777MODEL2 *)(self + 0x10), 0x820007, 0x40000001);
    fn_1_259B4((M784MODELREC *)(self + 0x10), 3);
    fn_1_26078((M784MODELREC *)(self + 0x10));
    Hu3DMotionStartEndSet(8, 0.0f, 9.0f);
    Hu3DMotionStartEndSet(9, 0.0f, 9.0f);
    Hu3DMotionSpeedSet(M752RecModel((M751MODELREC *)(M752RecPart *)(M752ModelObjV *)self), 0.5f);
    for (k = 0; k < 4; k++) {
        Hu3DModelHookSet(M752RecModel((M751MODELREC *)(M752RecPart *)(M752ModelObjV *)self), "itemhook_R",
            M752RecModel(*(M751MODELREC **)(self + 0x44 + k * 4)));
        Hu3DModelHookSet(M752RecModel((M751MODELREC *)(M752RecPart *)(M752ModelObjV *)self), "itemhook_L",
            M752RecModel(*(M751MODELREC **)(self + 0x54 + k * 4)));
    }
    fn_1_25740((M784MODELREC *)(self + 0x10), (Vec *)(self + 0x24));
    fn_1_257D0((M784MODELREC *)(self + 0x10), &rot);
    }
    M784_SET_CB(*(M784DELEGATE *)(self + 0x64), lbl_1_data_A68);
    return self;
}
#pragma dont_inline reset
#pragma cplusplus reset

/* fn_1_C254 @ 0x7CCC */
/* Destructor of a class with a secondary base at +0x20 and a member list at +0x10. */
u8 *fn_1_C254(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_B38;
        *(void **)(thisP + 0x20) = lbl_1_data_B38 + 0x10;
        fn_1_1C8E8(thisP + 0x20, 0);
        fn_1_26EA4(thisP + 0x10, 0);
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_C2E0 <- m751DLL:fn_1_D8E0 (100%) */
void fn_1_C2E0(register M752STANDIN *thisP)
{
    if (fn_1_184A8((M751DELEGATE *)&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x64
            bl __ptmf_scall
            nop
        }
    }
}

/* fn_1_C328 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_C328(void)
{
}

#pragma cplusplus on
/* Frame countdown: true on the frame it reaches zero. */
static inline u8 M752CountDown(s32 *timer)
{
    u8 done = 0;

    if (*timer > 0) {
        if ((*timer = *timer - 1) == 0) {
            done = 1;
        }
    }
    return done;
}

static inline u8 M752TimerTick(u8 *obj)
{
    return M752CountDown((s32 *)(obj + 0x30));
}

/* Item pickup countdown: attaches the item models to the character hooks and plays the pickup motion. */
#pragma dont_inline off
extern "C" void fn_1_C32C(M752STANDIN *self)
{
    M752STATE *state;
    s32 frames;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    if (M752TimerTick((u8 *)self)) {
        fn_1_1454C(0x68A);
        state->unk84 = 0;
        state->unk88 = 3;
        state->unk8C[0] = 1;
        state->unk8C[3] = 1;
        Hu3DModelHookSet(M752RecModel((M751MODELREC *)(M752RecPart *)(M752ModelObjV *)self), "itemhook_R", M752RecModel((M751MODELREC *)self->itemR[0]));
        Hu3DModelHookSet(M752RecModel((M751MODELREC *)(M752RecPart *)(M752ModelObjV *)self), "itemhook_L", M752RecModel((M751MODELREC *)self->itemR[3]));
        fn_1_25658((M777MODEL *)((u8 *)self + 0x10), 0x40000004);
        fn_1_27184((M777MODEL2 *)((u8 *)self + 0x10), 0x82000A, 8.0f, 8.0f, 0);
        frames = fn_1_760(1.0f);
        self->wait = frames;
        state->unk76 = 1;
        M784_SET_CB(self->cb, lbl_1_data_A8C);
    }
}
#pragma dont_inline reset
#pragma cplusplus reset

void fn_1_C500(u8 *thisP)
{
    M752STATE *s0 = lbl_1_bss_14;
    M752STATE *s1 = s0;
    M752STATE *state = s1;
    u8 done = 0;

    if (*(s32 *)(thisP + 0x30) > 0) {
        if ((*(s32 *)(thisP + 0x30) = *(s32 *)(thisP + 0x30) - 1) == 0) {
            done = 1;
        }
    }
    if (done) {
        state->unk76 = 0;
        fn_1_25620((M784MODELREC *)(thisP + 0x10), 0x40000004);
        fn_1_27184((M777MODEL2 *)(thisP + 0x10), 0x820007, 8.0f, 8.0f, 0x40000001);
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x64), lbl_1_data_A98);
    }
}

/* fn_1_C5F8 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_C5F8(void)
{
}

/* fn_1_C5FC @ 0x3D40 */
/* State: when the countdown at +0x74 ends, sets model attribute 0x40000001 and switches the state delegate. */
void fn_1_C5FC(u8 *thisP)
{
    u8 done = 0;

    if (*(s32 *)(thisP + 0x34) > 0) {
        if ((*(s32 *)(thisP + 0x34) = *(s32 *)(thisP + 0x34) - 1) == 0) {
            done = 1;
        }
    }
    if (done) {
        fn_1_1CCEC(0, 5, 0.0f);
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x64), lbl_1_data_AA4);
    }
}

void fn_1_C6B0(void *obj)
{
    M752STATE *s0 = lbl_1_bss_14;
    M752STATE *s1 = s0;
    M752STATE *state = s1;
    s32 a;
    s32 b;
    s32 c;

    a = fn_1_28D40() % 4;
    b = fn_1_28D40() % 3 + 1;
    c = fn_1_28D40() % 2;
    if (state->unk70 >= 3) {
        c = fn_1_28D40() % 5;
    }
    if (c >= 2) {
        c = 2;
    }
    fn_1_CC2C(obj, c);
    fn_1_1454C(0x68A);
}

void fn_1_C7AC(u8 *thisP)
{
    s32 frames;
    M752STATE *s0 = lbl_1_bss_14;
    M752STATE *s1 = s0;
    M752STATE *state = s1;
    u8 done = 0;

    if (*(s32 *)(thisP + 0x34) > 0) {
        if ((*(s32 *)(thisP + 0x34) = *(s32 *)(thisP + 0x34) - 1) == 0) {
            done = 1;
        }
    }
    if (done) {
        f32 time = 2.4000000953674316 - 0.2 * state->unk70;

        if (time <= 0.6f) {
            time = 0.6f;
        }
        state->unk90 = 0;
        fn_1_25620((M784MODELREC *)(thisP + 0x10), 0x40000004);
        fn_1_27184((M777MODEL2 *)(thisP + 0x10), 0x820007, 8.0f, 8.0f, 0x40000001);
        frames = fn_1_760(time);
        *(s32 *)(thisP + 0x34) = frames;
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x64), lbl_1_data_AB0);
    }
}

/* fn_1_C93C <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_C93C(void)
{
}

/* fn_1_C940 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_C940(void)
{
}

/* Bot message handler: picks the next wait time / state delegate depending on the message. */
void fn_1_C944(u8 *thisP, M784MSG *msg)
{
    s32 f0, f1, f2, f3; /* frame counts, one per fn_1_760 call */
    M752STATE *s0 = lbl_1_bss_14;
    M752STATE *s1 = s0;
    M752STATE *state = s1;

    switch (msg->type) {
        case 0:
            f0 = fn_1_760(1.5f);
            *(s32 *)(thisP + 0x30) = f0;
            M784_SET_CB(*(M784DELEGATE *)(thisP + 0x64), lbl_1_data_ABC);
            break;
        case 3:
            f1 = fn_1_760(1.0f);
            *(s32 *)(thisP + 0x34) = f1;
            M784_SET_CB(*(M784DELEGATE *)(thisP + 0x64), lbl_1_data_AC8);
            break;
        case 4: {
            s32 t;

            f2 = fn_1_760(2.0f - 0.2f * (f32)state->unk70);
            *(s32 *)(thisP + 0x34) = f2;
            t = *(s32 *)(thisP + 0x34);
            if ((f32)t <= fn_1_760(0.2f)) {
                f3 = fn_1_760(0.2f);
                *(s32 *)(thisP + 0x34) = f3;
            }
            M784_SET_CB(*(M784DELEGATE *)(thisP + 0x64), lbl_1_data_AD4);
            break;
        }
        case 7:
            M784_SET_CB(*(M784DELEGATE *)(thisP + 0x64), lbl_1_data_AE0);
            break;
        case 8:
            fn_1_25620((M784MODELREC *)(thisP + 0x10), 1);
            break;
        case 9:
            break;
    }
}

/* fn_1_CBAC <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_CBAC(void)
{
}

void fn_1_CBB0(void)
{
    M752STATE *state;
    s32 *slot;
    s32 i;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    slot = (s32 *)((u8 *)state + 0x80);
    for (i = 0; i < 2; i++) {
        if ((slot + 1)[i] != -1) {
            switch (i) {
                case 0:
                    break;
                case 1:
                    break;
            }
        }
    }
}

/* vector<int>::operator[] (two-level: the element address goes through two temps). */
static inline s32 *M752IntVecRef(M784INTVEC *self, s32 idx)
{
    return (s32 *)M752IntVecAt(self, idx);
}

/* Destructor of a local vector<int>. */
static inline void M752IntVecDestroy(M784INTVEC *self)
{
    M752IntVecDtor(self);
}

/* Picks the next item cell(s) among the free ones and sends the stand-in(s) to them (mode 0 right hand, 1 left hand,
   2-4 both hands). */
#pragma cplusplus on
#pragma dont_inline off
extern "C" void fn_1_CC2C(M752STANDIN *self, s32 mode)
{
    M752STATE *state = M752StateGet();
    M784INTVEC cand;
    s32 unused;
    s32 k;
    s32 n;
    s32 a;
    s32 b;
    f32 time;

    M752IntVecCtor(&cand);
    unused = 0;
    n = 0;
    a = 0;
    b = 0;
    for (k = 0; k < 4; k++) {
        if (state->grid[0][k] == 0) {
            fn_1_12CC(&cand, M752IntVecEnd(&cand), 1, &k);
            n++;
        }
    }
    if (n == 0) {
        M784_SET_CB(self->cb, lbl_1_data_B14);
        M752IntVecDestroy(&cand);
        return;
    }
    if (n == 4) {
        a = state->rec[fn_1_28D40() % 2].unk1C;
    } else {
        a = fn_1_28D40() % n;
    }
    if (n >= 2) {
        b = (fn_1_28D40() % (n - 1) + 1 + a) % n;
    }
    switch (mode) {
        case 0:
            state->unk84 = *M752IntVecRef(&cand, a);
            state->unk88 = -1;
            state->unk90 = 1 << *M752IntVecRef(&cand, a);
            state->unk8C[*M752IntVecRef(&cand, a)] = 1;
            Hu3DModelHookSet(M752RecModel((M751MODELREC *)(M752RecPart *)(M752ModelObjV *)self), "itemhook_R",
                M752RecModel((M751MODELREC *)self->itemR[*M752IntVecRef(&cand, a)]));
            fn_1_25658((M777MODEL *)((u8 *)self + 0x10), 0x40000004);
            fn_1_27184((M777MODEL2 *)((u8 *)self + 0x10), 0x820008, 8.0f, 8.0f, 0);
            break;
        case 1:
            state->unk84 = -1;
            state->unk88 = *M752IntVecRef(&cand, a);
            state->unk90 = 1 << *M752IntVecRef(&cand, a);
            state->unk8C[*M752IntVecRef(&cand, a)] = 1;
            Hu3DModelHookSet(M752RecModel((M751MODELREC *)(M752RecPart *)(M752ModelObjV *)self), "itemhook_L",
                M752RecModel((M751MODELREC *)self->itemL[*M752IntVecRef(&cand, a)]));
            fn_1_25658((M777MODEL *)((u8 *)self + 0x10), 0x40000004);
            fn_1_27184((M777MODEL2 *)((u8 *)self + 0x10), 0x820009, 8.0f, 8.0f, 0);
            break;
        case 2:
        case 3:
        case 4:
            if (n <= 1) {
                M784_SET_CB(self->cb, lbl_1_data_B20);
                M752IntVecDestroy(&cand);
                return;
            }
            state->unk84 = *M752IntVecRef(&cand, a);
            state->unk88 = *M752IntVecRef(&cand, b);
            state->unk8C[*M752IntVecRef(&cand, a)] = 1;
            state->unk8C[*M752IntVecRef(&cand, b)] = 1;
            state->unk90 = 1 << *M752IntVecRef(&cand, a);
            state->unk90 += 1 << *M752IntVecRef(&cand, b);
            Hu3DModelHookSet(M752RecModel((M751MODELREC *)(M752RecPart *)(M752ModelObjV *)self), "itemhook_R",
                M752RecModel((M751MODELREC *)self->itemR[*M752IntVecRef(&cand, a)]));
            Hu3DModelHookSet(M752RecModel((M751MODELREC *)(M752RecPart *)(M752ModelObjV *)self), "itemhook_L",
                M752RecModel((M751MODELREC *)self->itemL[*M752IntVecRef(&cand, b)]));
            fn_1_25658((M777MODEL *)((u8 *)self + 0x10), 0x40000004);
            fn_1_27184((M777MODEL2 *)((u8 *)self + 0x10), 0x82000A, 8.0f, 8.0f, 0);
            break;
    }
    state->unk70++;
    time = 2.4000000953674316f - 0.2f * (f32)state->unk70;
    if (time <= 0.6f) {
        time = 0.6f;
    }
    M752TimerSet(&self->wait2, fn_1_760(time));
    fn_1_1CCEC(0, 5, 0.0f);
    M784_SET_CB(self->cb, lbl_1_data_B2C);
    M752IntVecDestroy(&cand);
}
#pragma dont_inline reset
#pragma cplusplus reset

/* fn_1_D448 <- m784DLL:fn_1_6CC8 (100%) */
/* Static initializer for the grid layout constants. */
void fn_1_D448(void)
{
    lbl_1_bss_A8 = 0.27240694f;
    lbl_1_bss_AC = 75.0f;
    lbl_1_data_9F0[0].x = -500.0f;
    lbl_1_data_9F0[0].z = -500.0f;
    lbl_1_data_9F0[1].x = 400.0f;
    lbl_1_data_9F0[1].z = 500.0f;
    lbl_1_data_A08[0].x = -500.0f;
    lbl_1_data_A08[0].z = -500.0f;
    lbl_1_data_A08[1].x = -200.0f;
    lbl_1_data_A08[1].z = -500.0f;
    lbl_1_data_A08[2].x = 100.0f;
    lbl_1_data_A08[2].z = -500.0f;
    lbl_1_data_A08[3].x = 400.0f;
    lbl_1_data_A08[3].z = -500.0f;
    lbl_1_data_A08[4].x = 400.0f;
    lbl_1_data_A08[4].z = 500.0f;
    lbl_1_data_A08[5].x = 100.0f;
    lbl_1_data_A08[5].z = 500.0f;
    lbl_1_data_A08[6].x = -200.0f;
    lbl_1_data_A08[6].z = 500.0f;
    lbl_1_data_A08[7].x = -500.0f;
    lbl_1_data_A08[7].z = 500.0f;
}

asm void fn_1_D65C(void)
{
    nofralloc
    subi r3, r3, 0x20
    b fn_1_C944
}

asm void fn_1_D664(void)
{
    nofralloc
    subi r3, r3, 0x20
    b fn_1_C254
}

/* Falling bot (a character model with a shadow). */
u8 *fn_1_D66C(u8 *thisP, Vec *pos, Vec *rot)
{
    M751SHADOW *shadow;

    fn_1_21188((M783OBJ *)thisP, 2);
    fn_1_26D14((M777MODEL2 *)(thisP + 0x10), (M777MODEL *)0x820015);
    fn_1_1C8CC(thisP + 0x20);
    *(void **)(thisP + 8) = lbl_1_data_C1C;
    *(void **)(thisP + 0x20) = lbl_1_data_C1C + 0x10;
    *(Vec *)(thisP + 0x24) = *pos;
    *(Vec *)(thisP + 0x30) = *rot;
    *(s32 *)(thisP + 0x48) = 0;
    *(s32 *)(thisP + 0x4C) = 0;
    *(f32 *)(thisP + 0x50) = fn_1_28E24(1.0f, 2.0f);
    *(f32 *)(thisP + 0x54) = 0.0f;
    *(f32 *)(thisP + 0x58) = 0.0f;
    *(f32 *)(thisP + 0x5C) = fn_1_28E24(-0.1f, -0.05f);
    fn_1_1C9D4(thisP + 0x20, 0);
    fn_1_25658((M777MODEL *)(thisP + 0x10), 1);
    fn_1_25620((M784MODELREC *)(thisP + 0x10), 0x4000);
    fn_1_259B4((M784MODELREC *)(thisP + 0x10), 4);
    fn_1_25740((M784MODELREC *)(thisP + 0x10), (Vec *)(thisP + 0x24));
    fn_1_257D0((M784MODELREC *)(thisP + 0x10), (Vec *)(thisP + 0x30));
    fn_1_259EC((M751MODELREC *)(thisP + 0x10), 1);
    fn_1_26FCC((M777MODEL2 *)(thisP + 0x10), lbl_1_rodata_850, 2);
    fn_1_27090((M777MODEL2 *)(thisP + 0x10), 0x820017, 0x40000001);
    fn_1_2677C((M784MODELREC *)(thisP + 0x10), 3.0f, 1);
    *(f32 *)(thisP + 0x3C) = 0.0f;
    *(f32 *)(thisP + 0x40) = 2.0f + fn_1_28DEC(4.0f);
    shadow = fn_1_185F0(0x2C);
    if (shadow != 0) {
        shadow = fn_1_124B0(shadow, 1, 60.000004f, 1);
    }
    *(M751SHADOW **)(thisP + 0x44) = shadow;
    M784_SET_CB(*(M784DELEGATE *)(thisP + 0xB4), lbl_1_data_C10);
    return thisP;
}

/* fn_1_D8D4 @ 0x7CCC */
/* Destructor of a class with a secondary base at +0x20 and a member list at +0x10. */
u8 *fn_1_D8D4(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_C1C;
        *(void **)(thisP + 0x20) = lbl_1_data_C1C + 0x10;
        fn_1_1C8E8(thisP + 0x20, 0);
        fn_1_26EA4(thisP + 0x10, 0);
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
extern "C" void fn_1_D960(u8 *self)
{
    Vec p;

    if (fn_1_184A8((M751DELEGATE *)(self + 0xB4))) {
        (((M752Cls *)self)->*(*(M752PMF0 *)(self + 0xB4)))();
    }
    p = *(Vec *)(self + 0x24);
    p.y -= 150.0f;
    fn_1_25740((M784MODELREC *)(self + 0x10), &p);
    p.y -= 50.0f;
    fn_1_12664(*(M751SHADOW **)(self + 0x44), &p);
    fn_1_257D0((M784MODELREC *)(self + 0x10), (Vec *)(self + 0x30));
}
#pragma cplusplus reset

/* fn_1_DA14 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_DA14(void)
{
}

/* Falling bot sway: z and x oscillate between two limits with random speeds. */
void fn_1_DA18(u8 *thisP)
{
    switch (*(s32 *)(thisP + 0x48)) {
        case 0:
            *(f32 *)(thisP + 0x54) = *(f32 *)(thisP + 0x54) + *(f32 *)(thisP + 0x50);
            if (*(f32 *)(thisP + 0x54) >= 200.0f) {
                *(f32 *)(thisP + 0x54) = 200.0f;
                *(f32 *)(thisP + 0x50) = fn_1_28E24(-1.0f, -0.5f);
                fn_1_2677C((M784MODELREC *)(thisP + 0x10), 1.0f, 1);
                *(s32 *)(thisP + 0x48) = 1;
            }
            break;
        case 1:
            *(f32 *)(thisP + 0x54) = *(f32 *)(thisP + 0x54) + *(f32 *)(thisP + 0x50);
            if (*(f32 *)(thisP + 0x54) <= -200.0f) {
                *(f32 *)(thisP + 0x54) = -200.0f;
                *(f32 *)(thisP + 0x50) = fn_1_28E24(1.0f, 2.0f);
                fn_1_2677C((M784MODELREC *)(thisP + 0x10), 3.0f, 1);
                *(s32 *)(thisP + 0x48) = 0;
            }
            break;
    }
    switch (*(s32 *)(thisP + 0x4C)) {
        case 0:
            *(f32 *)(thisP + 0x58) = *(f32 *)(thisP + 0x58) + *(f32 *)(thisP + 0x5C);
            if (*(f32 *)(thisP + 0x58) >= 100.0f) {
                *(f32 *)(thisP + 0x58) = 100.0f;
                *(f32 *)(thisP + 0x5C) = fn_1_28E24(0.05f, 0.1f);
                *(s32 *)(thisP + 0x4C) = 1;
            }
            break;
        case 1:
            *(f32 *)(thisP + 0x58) = *(f32 *)(thisP + 0x58) + *(f32 *)(thisP + 0x5C);
            if (*(f32 *)(thisP + 0x58) <= -100.0f) {
                *(f32 *)(thisP + 0x58) = -100.0f;
                *(f32 *)(thisP + 0x5C) = fn_1_28E24(-0.1f, -0.05f);
                *(s32 *)(thisP + 0x4C) = 0;
            }
            break;
    }
    *(f32 *)(thisP + 0x24) = *(f32 *)(thisP + 0x24) + *(f32 *)(thisP + 0x5C);
    *(f32 *)(thisP + 0x2C) = *(f32 *)(thisP + 0x2C) + *(f32 *)(thisP + 0x50);
    fn_1_25740((M784MODELREC *)(thisP + 0x10), (Vec *)(thisP + 0x24));
}

/* fn_1_DC6C <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_DC6C(void)
{
}

/* fn_1_DC70 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_DC70(void)
{
}

#pragma dont_inline off
/* fn_1_DC74 <- m709DLL:fn_1_7E94 (100%) */
/* Event broadcaster handler: no events are used. */
void fn_1_DC74(void *thisP, M709MSG *msg)
{
    switch (msg->type) {
    case 0:
        break;
    }
}

#pragma dont_inline reset
/* fn_1_DC88 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_DC88(void)
{
}

/* fn_1_DC8C <- m784DLL:fn_1_6CC8 (100%) */
/* Static initializer for the grid layout constants. */
void fn_1_DC8C(void)
{
    lbl_1_bss_B0 = 0.27240694f;
    lbl_1_bss_B4 = 75.0f;
    lbl_1_data_B98[0].x = -500.0f;
    lbl_1_data_B98[0].z = -500.0f;
    lbl_1_data_B98[1].x = 400.0f;
    lbl_1_data_B98[1].z = 500.0f;
    lbl_1_data_BB0[0].x = -500.0f;
    lbl_1_data_BB0[0].z = -500.0f;
    lbl_1_data_BB0[1].x = -200.0f;
    lbl_1_data_BB0[1].z = -500.0f;
    lbl_1_data_BB0[2].x = 100.0f;
    lbl_1_data_BB0[2].z = -500.0f;
    lbl_1_data_BB0[3].x = 400.0f;
    lbl_1_data_BB0[3].z = -500.0f;
    lbl_1_data_BB0[4].x = 400.0f;
    lbl_1_data_BB0[4].z = 500.0f;
    lbl_1_data_BB0[5].x = 100.0f;
    lbl_1_data_BB0[5].z = 500.0f;
    lbl_1_data_BB0[6].x = -200.0f;
    lbl_1_data_BB0[6].z = 500.0f;
    lbl_1_data_BB0[7].x = -500.0f;
    lbl_1_data_BB0[7].z = 500.0f;
}

asm void fn_1_DEA0(void)
{
    nofralloc
    subi r3, r3, 0x20
    b fn_1_DC74
}

asm void fn_1_DEA8(void)
{
    nofralloc
    subi r3, r3, 0x20
    b fn_1_D8D4
}

/* fn_1_DEB0 <- m784DLL:fn_1_A110 (100%) */
/* Sprite load (no lock). */
#pragma dont_inline off
ANIMDATA *fn_1_DEB0(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}
#pragma dont_inline reset

/* Marker object at pos. */
u8 *fn_1_DEF4(u8 *thisP, Vec *pos)
{
    u8 *base = thisP;

    fn_1_21188((M783OBJ *)base, 2);
    fn_1_2371C((M751HOOK *)(base + 0x10));
    *(void **)(base + 8) = lbl_1_data_2C4;
    *(void **)(base + 0x14) = lbl_1_data_2C4 + 0x10;
    fn_1_1C8CC(thisP + 0x18);
    *(void **)(thisP + 8) = lbl_1_data_D00;
    *(void **)(thisP + 0x14) = lbl_1_data_D00 + 0x10;
    *(void **)(thisP + 0x18) = lbl_1_data_D00 + 0x20;
    *(Vec *)(thisP + 0x1C) = *pos;
    *(s32 *)(thisP + 0x34) = 0;
    fn_1_1C9D4(thisP + 0x18, 0);
    {
        Vec unused = { 0.0f, 0.0f, 0.0f };

        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x38), lbl_1_data_CB8);
    }
    return thisP;
}

/* fn_1_E020 <- m784DLL:fn_1_2E8 (100%) */
M784MARK *fn_1_E020(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_D00;
        thisP->vtbl14 = lbl_1_data_D00 + 0x10;
        thisP->vtbl18 = lbl_1_data_D00 + 0x20;
        fn_1_1C8E8(&thisP->vtbl18, 0);
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_2C4;
            thisP->vtbl14 = lbl_1_data_2C4 + 0x10;
            fn_1_23770((struct M784Hook_s *)thisP->sub10, 0);
            fn_1_21264(thisP, 0);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_E0E0 <- m751DLL:fn_1_D8E0 (100%) */
void fn_1_E0E0(register M752MARKER *thisP)
{
    if (fn_1_184A8((M751DELEGATE *)&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x38
            bl __ptmf_scall
            nop
        }
    }
}

/* fn_1_E128 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_E128(void)
{
}

/* fn_1_E12C @ 0x3D40 */
/* State: when the countdown at +0x74 ends, sets model attribute 0x40000001 and switches the state delegate. */
void fn_1_E12C(u8 *thisP)
{
    u8 done = 0;

    if (*(s32 *)(thisP + 0x34) > 0) {
        if ((*(s32 *)(thisP + 0x34) = *(s32 *)(thisP + 0x34) - 1) == 0) {
            done = 1;
        }
    }
    if (done) {
        fn_1_1CCEC(0, 5, 0.0f);
        M784_SET_CB(*(M784DELEGATE *)(thisP + 0x38), lbl_1_data_CC4);
    }
}

/* Picks the next two target cells at random (the second one only from the fifth round on). */
void fn_1_E1E0(u8 *thisP)
{
    M752STATE *state;
    s32 a;
    s32 b;
    M752STATE *s0;
    M752STATE *s1;

    s0 = lbl_1_bss_14;
    s1 = s0;
    state = s1;
    a = fn_1_28D40() % 4;
    b = fn_1_28D40() % 3 + 1;

    state->unk84 = a;
    if (state->unk70 >= 5) {
        state->unk88 = (a + b) % 4;
    }
    state->unk70++;
    fn_1_1CCEC(0, 6, 0.0f);
    (void)thisP; // MATCH HACK
    M784_SET_CB(*(M784DELEGATE *)(thisP + 0x38), lbl_1_data_CD0);
}

#pragma dont_inline on
/* fn_1_E2E8 <- m725DLL:fn_1_3048 (100%) */
/* fn_1_E2E8 <- m784DLL:fn_1_AD80 (100%) */
#pragma dont_inline off
#pragma dont_inline on
/* fn_1_E2E8 <- m725DLL:fn_1_3048 (100%) */
/* fn_1_E2E8 <- m784DLL:fn_1_AD80 (100%) */
void fn_1_E2E8(u8 *thisP)
{
    M784_SET_CB(*(M784DELEGATE *)(thisP + 0x38), lbl_1_data_CDC);
}
#pragma dont_inline reset

#pragma dont_inline on

/* fn_1_E32C <- m725DLL:fn_1_3048 (100%) */
/* fn_1_E32C <- m784DLL:fn_1_AD80 (100%) */
#pragma dont_inline off
void fn_1_E32C(M784CTRL *thisP)
{
    do {          M784DELEGATE cbTmp = (lbl_1_data_CE8);          (*(M784DELEGATE *)&thisP->level) = cbTmp;      } while (0);
}
#pragma dont_inline on

#pragma dont_inline off
void fn_1_E370(u8 *thisP, M784MSG *msg)
{
    s32 f0, f1; /* frame counts, one per fn_1_760 call */
    M752STATE *s0 = lbl_1_bss_14;
    M752STATE *s1 = s0;
    M752STATE *state = s1;

    switch (msg->type) {
        case 3:
        case 4: {
            s32 t;

            f0 = fn_1_760(2.0f - 0.2f * (f32)state->unk70);
            *(s32 *)(thisP + 0x34) = f0;
            t = *(s32 *)(thisP + 0x34);
            if ((f32)t <= fn_1_760(0.2f)) {
                f1 = fn_1_760(0.2f);
                *(s32 *)(thisP + 0x34) = f1;
            }
            M784_SET_CB(*(M784DELEGATE *)(thisP + 0x38), lbl_1_data_CF4);
        } /* falls through */
        case 8:
            (void)0; // MATCH HACK
        case 9:
            break;
    }
}
#pragma dont_inline on

#pragma dont_inline reset
/* fn_1_E4DC <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_E4DC(void)
{
}

/* fn_1_E4E0 <- m784DLL:fn_1_6CC8 (100%) */
/* Static initializer for the grid layout constants. */
void fn_1_E4E0(void)
{
    lbl_1_bss_B8 = 0.27240694f;
    lbl_1_bss_BC = 75.0f;
    lbl_1_data_C40[0].x = -500.0f;
    lbl_1_data_C40[0].z = -500.0f;
    lbl_1_data_C40[1].x = 400.0f;
    lbl_1_data_C40[1].z = 500.0f;
    lbl_1_data_C58[0].x = -500.0f;
    lbl_1_data_C58[0].z = -500.0f;
    lbl_1_data_C58[1].x = -200.0f;
    lbl_1_data_C58[1].z = -500.0f;
    lbl_1_data_C58[2].x = 100.0f;
    lbl_1_data_C58[2].z = -500.0f;
    lbl_1_data_C58[3].x = 400.0f;
    lbl_1_data_C58[3].z = -500.0f;
    lbl_1_data_C58[4].x = 400.0f;
    lbl_1_data_C58[4].z = 500.0f;
    lbl_1_data_C58[5].x = 100.0f;
    lbl_1_data_C58[5].z = 500.0f;
    lbl_1_data_C58[6].x = -200.0f;
    lbl_1_data_C58[6].z = 500.0f;
    lbl_1_data_C58[7].x = -500.0f;
    lbl_1_data_C58[7].z = 500.0f;
}

/* fn_1_E6F4 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_E6F4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_E020
}

/* fn_1_E6FC <- m784DLL:fn_1_1318 (100%) */
asm void fn_1_E6FC(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_E370
}

/* fn_1_E704 <- m784DLL:fn_1_1318 (100%) */
asm void fn_1_E704(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_E020
}

/* fn_1_E70C <- m784DLL:fn_1_A110 (100%) */
/* Sprite load (no lock). */
ANIMDATA *fn_1_E70C(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    return anim;
}

extern f32 lbl_1_rodata_950; /* 200.0f, marker spacing */
extern f64 lbl_1_rodata_958; /* 400.0, marker height */

#pragma dont_inline off
/* Result screen object: loads the four sprite animations and places the two markers. */
u8 *fn_1_E750(u8 *thisP)
{
    M752RESOBJ *base = (M752RESOBJ *)thisP; /* hook-model base part */
    s32 j;
    s32 i;

    fn_1_21188((M783OBJ *)base, 2);
    fn_1_2371C(&base->hook);
    base->obj.vtbl = (void **)lbl_1_data_2C4;
    base->hook.vtbl = (void **)(lbl_1_data_2C4 + 0x10);
    fn_1_1C8CC(thisP + 0x18);
    *(void **)(thisP + 8) = lbl_1_data_DBC;
    *(void **)(thisP + 0x14) = lbl_1_data_DBC + 0x10;
    *(void **)(thisP + 0x18) = lbl_1_data_DBC + 0x20;
    *(f32 *)(thisP + 0x1C) = 0.0f;
    fn_1_1C9D4(thisP + 0x18, 0);
    for (i = 0; i < 4; i++) {
        *(ANIMDATA **)(thisP + 0x54 + i * 4) = fn_1_DEB0(lbl_1_rodata_938[i]);
    }
    for (j = 0; j < 2; j++) {
        M752VecSet(&((M752RESOBJ *)thisP)->mark[j].pos, 0.0f, lbl_1_rodata_958, -100.0f + j * lbl_1_rodata_950);
        M752VecSet(&((M752RESOBJ *)thisP)->mark[j].rot, 0.0f, 0.0f, 0.0f);
    }
    M784_SET_CB(*(M784DELEGATE *)(thisP + 0x64), lbl_1_data_DB0);
    return thisP;
}
#pragma dont_inline reset

/* fn_1_E9A8 <- m784DLL:fn_1_2E8 (100%) */
M784MARK *fn_1_E9A8(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_DBC;
        thisP->vtbl14 = lbl_1_data_DBC + 0x10;
        thisP->vtbl18 = lbl_1_data_DBC + 0x20;
        fn_1_1C8E8(&thisP->vtbl18, 0);
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_2C4;
            thisP->vtbl14 = lbl_1_data_2C4 + 0x10;
            fn_1_23770((struct M784Hook_s *)thisP->sub10, 0);
            fn_1_21264(thisP, 0);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_EA68 <- m751DLL:fn_1_D8E0 (100%) */
void fn_1_EA68(register M752RESOBJ *thisP)
{
    if (fn_1_184A8((M751DELEGATE *)&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x64
            bl __ptmf_scall
            nop
        }
    }
}

/* fn_1_EAB0 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_EAB0(void)
{
}

/* fn_1_EAB4 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_EAB4(void)
{
}

void fn_1_EAB8(u8 *thisP, M784MSG *msg)
{
    switch (msg->type) {
        case 3:
            *(f32 *)(thisP + 0x1C) = lbl_1_bss_C4;
            break;
        case 0:
            break;
    }
}

/* fn_1_EAE8 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_EAE8(void)
{
}

/* fn_1_EAEC <- m784DLL:fn_1_6CC8 (100%) */
/* Static initializer for the grid layout constants. */
void fn_1_EAEC(void)
{
    lbl_1_bss_C0 = 0.27240694f;
    lbl_1_bss_C4 = 75.0f;
    lbl_1_data_D38[0].x = -500.0f;
    lbl_1_data_D38[0].z = -500.0f;
    lbl_1_data_D38[1].x = 400.0f;
    lbl_1_data_D38[1].z = 500.0f;
    lbl_1_data_D50[0].x = -500.0f;
    lbl_1_data_D50[0].z = -500.0f;
    lbl_1_data_D50[1].x = -200.0f;
    lbl_1_data_D50[1].z = -500.0f;
    lbl_1_data_D50[2].x = 100.0f;
    lbl_1_data_D50[2].z = -500.0f;
    lbl_1_data_D50[3].x = 400.0f;
    lbl_1_data_D50[3].z = -500.0f;
    lbl_1_data_D50[4].x = 400.0f;
    lbl_1_data_D50[4].z = 500.0f;
    lbl_1_data_D50[5].x = 100.0f;
    lbl_1_data_D50[5].z = 500.0f;
    lbl_1_data_D50[6].x = -200.0f;
    lbl_1_data_D50[6].z = 500.0f;
    lbl_1_data_D50[7].x = -500.0f;
    lbl_1_data_D50[7].z = 500.0f;
}

/* fn_1_ED00 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_ED00(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_EAE8
}

/* fn_1_ED08 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_ED08(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_E9A8
}

/* fn_1_ED10 <- m784DLL:fn_1_1318 (100%) */
asm void fn_1_ED10(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_EAB8
}

/* fn_1_ED18 <- m784DLL:fn_1_1318 (100%) */
asm void fn_1_ED18(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_E9A8
}

/* fn_1_ED20 <- m751DLL:fn_1_F6C (100%) */
/* Hook-model object base (vtable data_10C) with a derived class (vtable data_E8) that only loads the matrix. */
M751TRAIL *fn_1_ED20(M751TRAIL *thisP)
{
    M751TRAIL *base = thisP;

    fn_1_21188(base, 7);
    fn_1_2371C((struct M753Hook_s *)base->sub10);
    base->vtbl = lbl_1_data_2C4;
    base->vtbl14 = lbl_1_data_2C4 + 0x10;
    thisP->vtbl = lbl_1_data_EE4;
    thisP->vtbl14 = lbl_1_data_EE4 + 0x10;
    return thisP;
}

/* fn_1_EDA4 <- m784DLL:fn_1_A2A4 (100%) */
/* Spot marker destructor. */
M784SPOT *fn_1_EDA4(M784SPOT *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_EE4;
        thisP->vtbl14 = lbl_1_data_EE4 + 0x10;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_2C4;
            thisP->vtbl14 = lbl_1_data_2C4 + 0x10;
            fn_1_23770((struct M784Hook_s *)&thisP->sub10, 0);
            fn_1_21264(thisP, 0);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_EE48 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_EE48(void)
{
}

/* fn_1_EE4C <- m751DLL:fn_1_1098 (100%) */
/* Hook draw of the derived class: just load the camera matrix. */
void fn_1_EE4C(M751TRAIL *thisP, Mtx mtx)
{
    GXLoadPosMtxImm(mtx, 0);
}

/* fn_1_EE78 <- m751DLL:fn_1_3FE0 (100%) */
/* Spray: particle hook trampoline. */
void fn_1_EE78(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751SPRAY *fx = particle->work;

    fn_1_F434(fx, mtx);
}

/* Stage animation lookup. */
#define M752_STAGE_ANIM(dst, idx) \
    { \
        M752STAGE *r2; \
        M752STAGE *r0; \
        M752STAGE *r1; \
        ANIMDATA ***pd; \
        ANIMDATA **at; \
        ANIMDATA **at2; \
        ANIMDATA *a; \
        r0 = lbl_1_bss_20; \
        r1 = r0; \
        r2 = r1; \
        pd = (ANIMDATA ***)&r2->anims.data; \
        at = *pd + (idx); \
        at2 = at; \
        a = *at2; \
        (dst) = a; \
    }

/* Sparkle emitter ctor. */
/* Smoke emitter constructor: particle model with 0x18 particles on the first stage animation. */
u8 *fn_1_EEBC(u8 *thisP, s32 cam, Vec *pos, s32 n)
{
    s32 id;

    thisP[0x18] = 0;
    thisP[0x19] = 0;
    *(f32 *)(thisP + 0x1C) = 0.0f;
    *(f32 *)(thisP + 0x20) = (f32)n;
    *(Vec *)(thisP + 0x24) = *pos;
    M752_STAGE_ANIM(*(ANIMDATA **)(thisP + 4), 0);
    id = Hu3DParticleCreate(*(ANIMDATA **)(thisP + 4), 0x18);
    *(HU3D_PARTICLE **)(thisP + 8) = Hu3DData[(s16)id].hookData;
    (*(HU3D_PARTICLE **)(thisP + 8))->work = thisP;
    Hu3DParticleHookSet(id, (HU3D_PARTICLE_HOOK)fn_1_EE78);
    Hu3DParticleColSet(id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet(id, 0.0f);
    Hu3DParticleBlendModeSet(id, 0);
    Hu3DParticleHookSet(id, (HU3D_PARTICLE_HOOK)fn_1_EE78);
    Hu3DModelLayerSet(id, 6);
    Hu3DModelCameraSet(id, 1);
    Hu3DModelPosSet(id, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(id, 0.0f, 0.0f, 0.0f);
    *(f32 *)(thisP + 0xC) = 0.0f;
    *(f32 *)(thisP + 0x10) = 0.0f;
    *(f32 *)(thisP + 0x14) = 0.0f;
    *(f32 *)(thisP + 0x24) = 0.0f;
    *(f32 *)(thisP + 0x28) = 0.0f;
    *(f32 *)(thisP + 0x2C) = 0.0f;
    *(s16 *)thisP = id;
    return thisP;
}

/* fn_1_F0E8 <- m751DLL:fn_1_4214 (100%) */
M751SPRAY *fn_1_F0E8(M751SPRAY *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->particle->work = 0;
        Hu3DModelKill(thisP->model);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* Scene units from meters. */
static inline f32 M752Cm(f32 m)
{
    return 100.0f * m;
}

/* Smoke burst effect (0x30 bytes): the steam effect plus a fade step and a spread. */
typedef struct M752Smoke_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *particle;
    /* 0x0C */ Vec pos;
    /* 0x18 */ u8 active;
    /* 0x19 */ u8 stop;
    /* 0x1C */ f32 scale;
    /* 0x20 */ f32 fade; /* alpha step per frame */
    /* 0x24 */ Vec spread;
} M752SMOKE;

/* Respawns one particle around the emitter: random fade speed, a small spread and an upward velocity. */
void fn_1_F148(M752SMOKE *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;

    d->time = 0;
    d->parManId = thisP->fade + fn_1_28E24(0.0f, thisP->fade);
    d->vel.x = (1.0 / 60.0) * fn_1_28E24(M752Cm(-thisP->spread.x), M752Cm(thisP->spread.x));
    d->vel.y = (1.0 / 60.0) * (fn_1_28DEC(M752Cm(thisP->spread.y)) + M752Cm(thisP->spread.y));
    d->vel.z = -2.5f;
    d->accel.x = 200.0f * thisP->scale;
    d->pos.x = thisP->pos.x;
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z;
    d->pos.x += 100.0f * fn_1_28E24(-1.0f, 1.0f);
    d->pos.z += 100.0f * fn_1_28E24(-1.0f, 1.0f);
    d->scale = 100.0f * (0.2f + fn_1_28DEC(0.2f));
    d->zRot = 0.017453292f * fn_1_28DEC(360.0f);
    seed = fn_1_28D40();
    d->color.a = 0;
}

/* Smoke hook: fades particles in (twice the per-particle step), respawns finished ones and drifts them. */
void fn_1_F434(u8 *thisP, Mtx mtx)
{
    if (thisP[0x18]) {
        HU3D_MODEL *model = &Hu3DData[*(s16 *)thisP];
        HU3D_PARTICLE *particle = *(HU3D_PARTICLE **)(thisP + 8);
        HU3D_PARTICLE_DATA *d;
        u8 idle = 1;
        s32 i;
        s32 alpha;
        f32 vy;
        f32 dy;

        for (i = 0, d = particle->data; i < particle->maxCnt; i++, d++) {
            if (d->time == 0xFF) {
                if (thisP[0x19]) {
                    continue;
                }
                fn_1_F148((M752SMOKE *)thisP, d);
            }
            alpha = d->color.a;
            if (d->time == 0) {
                alpha += d->parManId * 2;
                if ((f32)alpha > d->accel.x) {
                    alpha = (s32)d->accel.x;
                    d->time++;
                }
            } else {
                alpha -= d->parManId;
                if (alpha < 0) {
                    alpha = 0;
                    d->time = 0xFF;
                    d->scale = 0.0f;
                    continue;
                }
            }
            d->color.a = alpha;
            vy = d->vel.y;
            d->vel.y -= lbl_1_bss_C8;
            dy = 0.5f * (vy + d->vel.y);
            d->zRot += 0.008726646f;
            d->scale += 3.0f;
            d->pos.x += d->vel.x;
            d->pos.y += dy;
            d->pos.z += d->vel.z;
            idle = 0;
        }
        if (idle == 1) {
            thisP[0x19] = 1;
            Hu3DModelAttrSet(*(s16 *)thisP, 1);
        }
    }
}

/* fn_1_F8FC <- m751DLL:fn_1_186C (100%) */
/* Steam effect: start at pos with an alpha scale. */
void fn_1_F8FC(M751FX *thisP, Vec *pos, f32 scale)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->active = 1;
    thisP->stop = 0;
    thisP->scale = scale;
    Hu3DModelAttrReset(thisP->model, M751_ATTR_DISPOFF);
}

/* Starts the smoke burst at pos with spread vel and fade scale n, respawning every particle. */
void fn_1_F970(M752SMOKE *thisP, Vec *pos, Vec *vel, s32 n)
{
    HU3D_PARTICLE *particle = thisP->particle;
    HU3D_PARTICLE_DATA *d = particle->data;
    s32 i;

    thisP->active = 1;
    thisP->stop = 0;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->spread.x = vel->x;
    thisP->spread.y = vel->y;
    thisP->spread.z = vel->z;
    thisP->fade = (f32)n;
    for (i = 0; i < particle->maxCnt; i++, d++) {
        fn_1_F148(thisP, d);
        d->color.a = fn_1_28D40();
    }
}

/* fn_1_FD00 <- m751DLL:fn_1_1AE8 (100%) */
/* Stop respawning (the effect ends when the last particle fades). */
void fn_1_FD00(M751FX *thisP)
{
    thisP->stop = 1;
}

/* fn_1_FD0C <- m751DLL:fn_1_49C8 (100%) */
void fn_1_FD0C(M751SPRAY *thisP, s32 cam)
{
    Hu3DModelCameraSet(thisP->model, cam);
}

/* fn_1_FD48 <- m751DLL:fn_1_3FE0 (100%) */
/* Spray: particle hook trampoline. */
void fn_1_FD48(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751SPRAY *fx = particle->work;

    fn_1_1020C(fx, mtx);
}

/* Mist ring constructor: up to 0x40 particles (32 per metre of radius) at pos. */
M751FXOBJ *fn_1_FD8C(M751FXOBJ *thisP, s32 cam, Vec *pos, Vec *size, Vec *rot)
{
    s32 id;
    s32 cnt;

    fn_1_21188(thisP, 7);
    thisP->obj.vtbl = (void **)lbl_1_data_ED4;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->size = *size;
    thisP->active = 0;
    thisP->stop = 0;
    thisP->cam = cam;
    {
        M752STAGE *res;
        M752STAGE *r0;
        M752STAGE *r1;

        r0 = lbl_1_bss_20;
        r1 = r0;
        res = r1;
        cnt = 32.0f * thisP->size.z;
        if (cnt > 0x40) {
            cnt = 0x40;
        }
        {
            ANIMDATA ***pd = (ANIMDATA ***)&res->anims.data;
            ANIMDATA **at = *pd;
            ANIMDATA **at2 = at;
            ANIMDATA *a = *at2;

            thisP->anim = a;
        }
    }
    id = Hu3DParticleCreate(thisP->anim, cnt);
    thisP->model = (s16)id;
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet(id, fn_1_FD48);
    Hu3DParticleColSet(id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet(id, 0.0f);
    Hu3DParticleBlendModeSet(id, 0);
    Hu3DParticleHookSet(id, fn_1_FD48);
    Hu3DModelLayerSet(id, 6);
    Hu3DModelCameraSet(id, 1);
    Hu3DModelPosSetV(id, &thisP->pos);
    Hu3DModelRotSetV(id, &thisP->rot);
    thisP->active = 1;
    thisP->stop = 0;
    Hu3DModelAttrReset(id, M751_ATTR_DISPOFF);
    thisP->rot.x = rot->x;
    thisP->rot.y = rot->y;
    thisP->rot.z = rot->z;
    fn_1_105A8(thisP, pos);
    return thisP;
}

/* fn_1_FFA0 <- m784DLL:fn_1_27AC (100%) */
M784PARTICLE *fn_1_FFA0(M784PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_ED4;
        thisP->particle->work = NULL;
        Hu3DModelKill(thisP->model);
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_10018 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_10018(void)
{
}

/* fn_1_1001C <- m751DLL:fn_1_2760 (100%) */
/* Mist ring: respawn one particle on the circle of radius 100 * size.z (angle 30..150 degrees). */
void fn_1_1001C(M751FXOBJ *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;
    f32 r;
    f32 a;
    f32 unused;

    d->time = 0;
    d->parManId = (fn_1_28D40() & 0xF) + 10;
    d->vel.x = 0.0f;
    d->vel.y = (150.0f + fn_1_28DEC(200.0f)) * (1.0 / 60.0);
    d->vel.z = fn_1_28DEC(100.0f) * (1.0 / 60.0);
    r = 100.0f * thisP->size.z;
    a = M_PI * (30.0f + fn_1_28DEC(120.0f)) / 180.0;
    d->pos.x = r * cos(a);
    d->pos.y = 0.0f;
    d->pos.z = r * sin(a);
    d->scale = 0.5f * thisP->size.z * (100.0f * (0.4f + fn_1_28DEC(0.2f)));
    d->zRot = 0.017453292f * fn_1_28DEC(360.0f);
    seed = fn_1_28D40();
    d->color.a = 0;
}

extern f32 lbl_1_rodata_9CC;
extern f32 lbl_1_rodata_9F4;
extern f32 lbl_1_rodata_9B8;
extern f32 lbl_1_rodata_9D8;
extern f32 lbl_1_rodata_9E0;
extern f32 lbl_1_rodata_9E4;
extern f32 lbl_1_rodata_9DC;
extern f32 lbl_1_rodata_9A8;
extern f32 lbl_1_rodata_9C8;
extern f32 lbl_1_rodata_9D0;
extern f32 lbl_1_rodata_A04;
extern f32 lbl_1_rodata_A00;
extern f32 lbl_1_rodata_A10;
extern f64 lbl_1_rodata_9C0;
extern f64 lbl_1_rodata_9F8;
extern f64 lbl_1_rodata_A08;
/* Mist ring particle respawn: restarts one particle at the origin with random speed, angle and scale. */
static void Mist_Respawn(M751FXOBJ *thisP, HU3D_PARTICLE_DATA *d)
{
    f32 f30;
    f32 f31;
    f32 f2;
    volatile s32 tmp;

    d->time = 0;
    d->parManId = (HU3D_PARMANID)((fn_1_28D40() & 0xF) + 10);
    d->vel.x = lbl_1_rodata_9A8;
    d->vel.y = (f32)(lbl_1_rodata_9C0 * (lbl_1_rodata_9F4 + fn_1_28DEC(lbl_1_rodata_9CC)));
    d->vel.z = (f32)(lbl_1_rodata_9C0 * fn_1_28DEC(lbl_1_rodata_9B8));
    f30 = lbl_1_rodata_9B8 * thisP->size.z;
    f31 = (f32)((lbl_1_rodata_9F8 * (lbl_1_rodata_A00 + fn_1_28DEC(lbl_1_rodata_A04))) / lbl_1_rodata_A08);
    d->pos.x = f30 * cos(f31);
    d->pos.y = lbl_1_rodata_9A8;
    d->pos.z = f30 * sin(f31);
    f2 = lbl_1_rodata_9B8 * (lbl_1_rodata_A10 + fn_1_28DEC(lbl_1_rodata_9D8));
    d->scale = lbl_1_rodata_9E4 * thisP->size.z * f2;
    d->zRot = lbl_1_rodata_9DC * fn_1_28DEC(lbl_1_rodata_9E0);
    tmp = fn_1_28D40();
    d->color.a = 0;
    d->color.a = (u8)fn_1_28D40();
}

/* Mist ring hook: fade in by the per-particle step up to 200, fade out, rise and drift. */
void fn_1_1020C(M751FXOBJ *thisP, Mtx mtx)
{
    HU3D_MODEL *model;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *d;
    u8 idle;
    s32 i;
    s32 alpha;
    f32 vy;
    f32 dy;

    if (thisP->active) {
        model = &Hu3DData[thisP->model];
        particle = thisP->particle;
        idle = 1;
        i = 0;
        d = particle->data;
        for (; i < particle->maxCnt; i++, d++) {
            if (d->time == 0xFF) {
                if (thisP->stop) {
                    continue;
                }
                fn_1_1001C(thisP, d);
            }
            alpha = d->color.a;
            if (d->time == 0) {
                alpha += d->parManId;
                if (alpha > 200) {
                    alpha = 200;
                    d->time++;
                }
            } else {
                alpha -= d->parManId;
                if (alpha < 0) {
                    alpha = 0;
                    d->time = 0xFF;
                    d->scale = 0.0f;
                    continue;
                }
            }
            d->color.a = alpha;
            vy = d->vel.y;
            d->vel.y -= lbl_1_bss_C8;
            dy = 0.5f * (vy + d->vel.y);
            d->zRot += 0.008726646f;
            d->scale += 3.0f;
            d->vel.z *= 0.9f;
            d->pos.y += dy;
            d->pos.z += d->vel.z;
            idle = 0;
        }
        if (idle == 1) {
            thisP->stop = 1;
            Hu3DModelAttrSet(thisP->model, 1 /* Hu3D model attribute: hidden */);
        }
    }
}

/* Mist ring: restart at pos with every particle respawned at a random alpha. */
void fn_1_105A8(M751FXOBJ *thisP, Vec *pos)
{
    HU3D_PARTICLE *particle = thisP->particle;
    HU3D_PARTICLE_DATA *d = particle->data;
    s32 i;

    thisP->active = 1;
    thisP->stop = 0;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    Hu3DModelAttrReset(thisP->model, 1 /* Hu3D model attribute: hidden */);
    for (i = 0; i < particle->maxCnt; i++, d++) {
        fn_1_1001C(thisP, d);
        d->color.a = fn_1_28D40();
    }
}

/* fn_1_107FC <- m751DLL:fn_1_2F34 (100%) */
/* Bubble-ring effect: stop respawning. */
void fn_1_107FC(M751FXOBJ *thisP)
{
    thisP->stop = 1;
}

/* fn_1_10808 <- m751DLL:fn_1_2F40 (100%) */
void fn_1_10808(M751FXOBJ *thisP, s32 cam)
{
    Hu3DModelCameraSet(thisP->model, cam);
}

/* fn_1_10844 <- m751DLL:fn_1_3FE0 (100%) */
/* Spray: particle hook trampoline. */
void fn_1_10844(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751SPRAY *fx = particle->work;

    fn_1_10D3C(fx, mtx);
}

/* Mist ring constructor: up to 0x40 particles (32 per metre of radius) at pos. */
M751FXOBJ *fn_1_10888(M751FXOBJ *thisP, Vec *pos, Vec *size, Vec *rot)
{
    s32 id;
    s32 cnt;

    fn_1_21188(thisP, 7);
    thisP->obj.vtbl = (void **)lbl_1_data_EC4;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->size = *size;
    thisP->active = 0;
    thisP->stop = 0;
    {
        M752STAGE *res;
        M752STAGE *r0;
        M752STAGE *r1;

        r0 = lbl_1_bss_20;
        r1 = r0;
        res = r1;
        cnt = 32.0f * thisP->size.z;
        if (cnt > 0x40) {
            cnt = 0x40;
        }
        {
            ANIMDATA ***pd = (ANIMDATA ***)&res->anims.data;
            ANIMDATA **at = *pd;
            ANIMDATA **at2 = at;
            ANIMDATA *a = *at2;

            thisP->anim = a;
        }
    }
    id = Hu3DParticleCreate(thisP->anim, cnt);
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    thisP->model = id;
    Hu3DParticleHookSet(id, fn_1_10844);
    Hu3DParticleColSet(id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet(id, 0.0f);
    Hu3DParticleBlendModeSet(id, 0);
    Hu3DParticleHookSet(id, fn_1_10844);
    Hu3DModelLayerSet(id, 6);
    Hu3DModelCameraSet(id, 1);
    Hu3DModelPosSetV(id, &thisP->pos);
    Hu3DModelRotSetV(id, &thisP->rot);
    thisP->active = 1;
    thisP->stop = 0;
    Hu3DModelAttrReset(id, M751_ATTR_DISPOFF);
    thisP->rot.x = rot->x;
    thisP->rot.y = rot->y;
    thisP->rot.z = rot->z;
    fn_1_11118(thisP, pos);
    return thisP;
}

/* fn_1_10A90 <- m784DLL:fn_1_27AC (100%) */
M784PARTICLE *fn_1_10A90(M784PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_EC4;
        thisP->particle->work = NULL;
        Hu3DModelKill(thisP->model);
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_10B08 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_10B08(void)
{
}

/* Mist ring: respawn one particle on the circle of radius 100 * size.z (angle 30..150 degrees). */
void fn_1_10B0C(M751FXOBJ *thisP, HU3D_PARTICLE_DATA *d)
{
    f32 unused;
    s32 seed;
    f32 r;
    f32 a;

    d->time = 0;
    d->parManId = (fn_1_28D40() & 0xF) + 10;
    d->vel.x = 0.0f;
    d->vel.y = (150.0f + fn_1_28DEC(200.0f)) * (1.0 / 60.0);
    d->vel.z = fn_1_28DEC(100.0f) * (1.0 / 60.0);
    r = 100.0f * thisP->size.z;
    a = M_PI * (25.0f + fn_1_28DEC(10.0f)) / 180.0;
    {
        f32 px = fn_1_28E24(-200.0f, 200.0f);

        unused = fn_1_28E24(-10.0f, 10.0f);
        d->pos.x = px;
    }
    d->pos.y = 0.0f;
    d->pos.z = r * sin(a);
    d->scale = 0.5f * thisP->size.z * (100.0f * (0.4f + fn_1_28DEC(0.2f)));
    d->zRot = 0.017453292f * fn_1_28DEC(360.0f);
    seed = fn_1_28D40();
    d->color.a = 0;
}

/* Mist ring hook: fade in by the per-particle step up to 200, fade out, rise and drift. */
void fn_1_10D3C(M751FXOBJ *thisP, Mtx mtx)
{
    HU3D_MODEL *model;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *d;
    u8 idle;
    s32 i;
    s32 alpha;
    f32 vy;
    f32 dy;

    if (thisP->active) {
        model = &Hu3DData[thisP->model];
        particle = thisP->particle;
        idle = 1;
        i = 0;
        d = particle->data;
        for (; i < particle->maxCnt; i++, d++) {
            if (d->time == 0xFF) {
                if (thisP->stop) {
                    continue;
                }
                fn_1_10B0C(thisP, d);
            }
            alpha = d->color.a;
            if (d->time == 0) {
                alpha += d->parManId;
                if (alpha > 200) {
                    alpha = 200;
                    d->time++;
                }
            } else {
                alpha -= d->parManId;
                if (alpha < 0) {
                    alpha = 0;
                    d->time = 0xFF;
                    d->scale = 0.0f;
                    continue;
                }
            }
            d->color.a = alpha;
            vy = d->vel.y;
            d->vel.y -= lbl_1_bss_C8;
            dy = 0.5f * (vy + d->vel.y);
            d->zRot += 0.008726646f;
            d->scale += 3.0f;
            d->vel.z *= 0.9f;
            d->pos.y += dy;
            d->pos.z += d->vel.z;
            idle = 0;
        }
        if (idle == 1) {
            thisP->stop = 1;
            Hu3DModelAttrSet(thisP->model, M751_ATTR_DISPOFF);
        }
    }
}

/* Mist ring: restart at pos with every particle respawned at a random alpha. */
void fn_1_11118(M751FXOBJ *thisP, Vec *pos)
{
    HU3D_PARTICLE *particle = thisP->particle;
    HU3D_PARTICLE_DATA *d = particle->data;
    s32 i;

    thisP->active = 1;
    thisP->stop = 0;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    Hu3DModelAttrReset(thisP->model, 1);
    for (i = 0; i < particle->maxCnt; i++, d++) {
        fn_1_10B0C(thisP, d);
        d->color.a = fn_1_28D40();
    }
}

/* fn_1_113AC <- m751DLL:fn_1_2F34 (100%) */
/* Bubble-ring effect: stop respawning. */
void fn_1_113AC(M751FXOBJ *thisP)
{
    thisP->stop = 1;
}

/* fn_1_113B8 <- m751DLL:fn_1_4A04 (100%) */
/* Shadow: model hook trampoline. */
void fn_1_113B8(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_11690(model->hookData, mtx);
}

u8 *fn_1_113F0(u8 *thisP, s32 cam)
{

    fn_1_21188((M783OBJ *)thisP, 7);
    fn_1_25258((M751MODELREC *)(thisP + 0x10), fn_1_113B8);
    *(void **)(thisP + 8) = lbl_1_data_EB4;
    thisP[0x3C] = 0;
    *(f32 *)(thisP + 0x40) = 0.0f;
    *(f32 *)(thisP + 0x44) = 0.0f;
    M752_STAGE_ANIM(*(ANIMDATA **)(thisP + 0x14), 1);
    *(f32 *)(thisP + 0x30) = 1.0f;
    *(f32 *)(thisP + 0x34) = 1.0f;
    *(f32 *)(thisP + 0x38) = 1.0f;
    fn_1_25B60((M751MODELREC *)(thisP + 0x10), thisP);
    fn_1_259B4((M784MODELREC *)(thisP + 0x10), 2);
    fn_1_259EC((M751MODELREC *)(thisP + 0x10), 1);
    return thisP;
}

#pragma dont_inline on
/* fn_1_114F4 <- m783DLL:fn_1_DF68 (100%) */
/* Falling object dtor: releases its model, then the base object. */
void *fn_1_114F4(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_EB4;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_255D8(&thisP->model, -1);
            }
        }
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
#undef thisP
}

void fn_1_1157C(u8 *thisP, Vec *pos, Vec *vel, f32 size, Vec *dir)
{
    *(f32 *)(thisP + 0x18) = pos->x;
    *(f32 *)(thisP + 0x1C) = pos->y;
    *(f32 *)(thisP + 0x20) = pos->z;
    *(f32 *)(thisP + 0x1C) = *(f32 *)(thisP + 0x1C) - lbl_1_rodata_A28;
    *(f32 *)(thisP + 0x24) = vel->x;
    *(f32 *)(thisP + 0x28) = vel->y;
    *(f32 *)(thisP + 0x2C) = vel->z;
    *(f32 *)(thisP + 0x44) = size;
    *(f32 *)(thisP + 0x40) = lbl_1_rodata_9A8;
    *(u8 *)(thisP + 0x3C) = 1;
    *(f32 *)(thisP + 0x30) = dir->x;
    *(f32 *)(thisP + 0x34) = dir->y;
    *(f32 *)(thisP + 0x38) = dir->z;
}

#pragma dont_inline reset
/* fn_1_115FC <- m751DLL:fn_1_4BF0 (100%) */
void fn_1_115FC(M751SHADOW *thisP, s32 cam)
{
    fn_1_259EC(&thisP->rec, cam);
}

/* fn_1_11634 <- m751DLL:fn_1_321C (100%) */
/* Ripple update: advance t by 1/60 and stop at 1. */
void fn_1_11634(u8 *thisP)
{
    if (*(u8 *)(thisP + 0x3C)) {
        *(f32 *)(thisP + 0x40) += 1.0 / 60.0;
        if (!(*(f32 *)(thisP + 0x40) < 1.0f)) {
            *(f32 *)(thisP + 0x40) = 0.0f;
            *(u8 *)(thisP + 0x3C) = 0;
        }
    }
}

extern GXColor lbl_1_rodata_A2C;

/* Ring billboard draw: a flat quad that grows and fades with the effect time (this + 0x40). */
void fn_1_11690(u8 *thisP, Mtx cam)
{
    Mtx trans;
    Mtx scl;
    Mtx rot;
    GXColor col;
    f32 alpha;
    f32 s;

    if (thisP[0x3C]) {
        alpha = 200.0f * (1.0f - *(f32 *)(thisP + 0x40)) * *(f32 *)(thisP + 0x44);
        if (!(alpha <= 0.0f)) {
            PSMTXTrans(trans, *(f32 *)(thisP + 0x18), *(f32 *)(thisP + 0x1C), *(f32 *)(thisP + 0x20));
            s = 1.0f + 1.5f * *(f32 *)(thisP + 0x40);
            PSMTXScale(scl, s, 1.0f, s);
            PSMTXRotRad(rot, 'y', 0.017453292f * *(f32 *)(thisP + 0x28));
            PSMTXConcat(cam, trans, trans);
            PSMTXConcat(trans, rot, rot);
            PSMTXConcat(rot, scl, scl);
            GXLoadPosMtxImm(scl, 0);
            HuSprTexLoad(*(ANIMDATA **)(thisP + 0x14), 0, 0, 0, 0, 1);
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
            GXSetZCompLoc(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
            GXSetNumChans(1);
            GXSetChanCtrl(GX_COLOR_NULL, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
            GXSetNumTexGens(1);
            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
            col = lbl_1_rodata_A2C;
            col.a = (u8)alpha;
            GXSetTevColor(GX_TEVREG0, col);
            GXSetNumTevStages(1);
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
            GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
            GXClearVtxDesc();
            GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
            GXBegin(GX_QUADS, GX_VTXFMT0, 4);
            GXPosition3f32(-80.0f * *(f32 *)(thisP + 0x30), 0.0f, -80.0f * *(f32 *)(thisP + 0x38));
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(80.0f * *(f32 *)(thisP + 0x30), 0.0f, -80.0f * *(f32 *)(thisP + 0x38));
            GXTexCoord2f32(1.0f, 0.0f);
            GXPosition3f32(80.0f * *(f32 *)(thisP + 0x30), 0.0f, 80.0f * *(f32 *)(thisP + 0x38));
            GXTexCoord2f32(1.0f, 1.0f);
            GXPosition3f32(-80.0f * *(f32 *)(thisP + 0x30), 0.0f, 80.0f * *(f32 *)(thisP + 0x38));
            GXTexCoord2f32(0.0f, 1.0f);
        }
    }
}

/* fn_1_11C38 <- m751DLL:fn_1_4A04 (100%) */
/* Shadow: model hook trampoline. */
void fn_1_11C38(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_11FBC(model->hookData, mtx);
}

/* Wave rings constructor: hook model on layer 5 with res anim 4, ring phases 0, 1/3, 2/3. */
M751RINGS *fn_1_11C70(M751RINGS *thisP, s32 cam, Vec *pos, Vec *rot, Vec *size)
{
    s32 i;

    fn_1_21188(thisP, 7);
    fn_1_25258(&thisP->rec, fn_1_11C38);
    thisP->obj.vtbl = (void **)lbl_1_data_EA4;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->size = *size;
    thisP->cam = cam;
    M752_STAGE_ANIM(thisP->anim, 1);
    fn_1_25B60(&thisP->rec, thisP);
    fn_1_259B4(&thisP->rec, 2);
    fn_1_259EC(&thisP->rec, 1);
    for (i = 0; i < 3; i++) {
        thisP->t[i] = 0.33333334f * i;
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_11DD0 <- m783DLL:fn_1_DF68 (100%) */
/* Falling object dtor: releases its model, then the base object. */
void *fn_1_11DD0(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_EA4;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_255D8(&thisP->model, -1);
            }
        }
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
#undef thisP
}

void fn_1_11E58(u8 *thisP)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        *(f32 *)(thisP + 0x40 + i * 4) += 0.008333333333333333;
        if (*(f32 *)(thisP + 0x40 + i * 4) > 1.0f) {
            *(f32 *)(thisP + 0x40 + i * 4) -= 1.0f;
        }
    }
}

void fn_1_11EE4(u8 *thisP)
{
    u8 *p = thisP;
    s16 *q;
    s16 id;
    s16 id2;

    if (p != 0) {
        p = p + 0x10;
    }
    q = (s16 *)p;
    id = (s16)*q; // MATCH HACK
    id2 = id;
    Hu3DModelAttrReset(id2, 1);
}

void fn_1_11F50(u8 *thisP)
{
    u8 *p = thisP;
    s16 *q;
    s16 id;
    s16 id2;

    if (p != 0) {
        p = p + 0x10;
    }
    q = (s16 *)p;
    id = (s16)*q; // MATCH HACK
    id2 = id;
    Hu3DModelAttrSet(id2, 1);
}

#pragma dont_inline reset
/* fn_1_11FBC <- m751DLL:fn_1_3B24 (100%) */
/* Wave rings draw: three quads that grow with their phase and fade out. */
void fn_1_11FBC(M751RINGS *thisP, Mtx cam)
{
    Mtx mT;
    Mtx mR;
    Mtx m;
    s32 i;
    f32 alpha;
    f32 r;
    f32 off;

    PSMTXTrans(mT, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    PSMTXRotRad(mR, 'y', 0.017453292f * thisP->rot.y);
    HuSprTexLoad(thisP->anim, 0, 0, 0, 0, 1);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZCompLoc(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR_NULL, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    for (i = 0; i < 3; i++) {
        alpha = 255.0f * (1.0f - thisP->t[i]);
        {
            GXColor color = { 0xE0, 0xFF, 0xFF, 0x00 };

            color.a = alpha;
            GXSetTevColor(GX_TEVREG0, color);
        }
        PSMTXConcat(cam, mT, m);
        PSMTXConcat(m, mR, m);
        GXLoadPosMtxImm(m, 0);
        r = 100.0f * (1.5f * (thisP->t[i] * thisP->size.x));
        off = 100.0f * (-thisP->t[i] * thisP->size.z);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXWGFifo.f32 = -r;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = -r + off;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = r;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = -r + off;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = r;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = r + off;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = -r;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = r + off;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 0.0f;
    }
}

/* fn_1_12478 <- m751DLL:fn_1_4A04 (100%) */
/* Shadow: model hook trampoline. */
void fn_1_12478(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_12758(model->hookData, mtx);
}

/* Shadow constructor: hook model with res anim 5, visible, on the given layer and camera bits. */
M751SHADOW *fn_1_124B0(M751SHADOW *thisP, s32 cam, f32 size, s32 layer)
{
    fn_1_21188(thisP, 7);
    fn_1_25258(&thisP->rec, fn_1_12478);
    thisP->obj.vtbl = (void **)lbl_1_data_E94;
    thisP->size = size;
    *(f32 *)((u8 *)thisP + 0x28) = 1.0f;
    M752_STAGE_ANIM(thisP->anim, 2);
    fn_1_25658((M777MODEL *)&thisP->rec, M751_ATTR_DISPOFF);
    fn_1_25620(&thisP->rec, 0x4000);
    fn_1_25620(&thisP->rec, M751_ATTR_DISPOFF);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    fn_1_25B60(&thisP->rec, thisP);
    fn_1_259B4(&thisP->rec, layer);
    fn_1_259EC(&thisP->rec, cam);
    return thisP;
}

#pragma dont_inline on
/* fn_1_125DC <- m783DLL:fn_1_DF68 (100%) */
/* Falling object dtor: releases its model, then the base object. */
void *fn_1_125DC(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_E94;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_255D8(&thisP->model, -1);
            }
        }
        fn_1_21264(thisP, 0);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
#undef thisP
}

/* fn_1_12664 <- m751DLL:fn_1_4BD4 (100%) */
void fn_1_12664(M751SHADOW *thisP, Vec *pos)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
}

#pragma dont_inline reset
/* fn_1_12680 <- m751DLL:fn_1_4BF0 (100%) */
void fn_1_12680(M751SHADOW *thisP, s32 cam)
{
    fn_1_259EC(&thisP->rec, cam);
}

/* fn_1_126B8 <- m741DLL:fn_1_A2A4 (100%) */
void fn_1_126B8(u8 *e, f32 speed)
{
    *(f32 *)(e + 0x28) = speed;
}

void fn_1_126C0(void *thisP, s32 layer)
{
    fn_1_259B4((M784MODELREC *)((u8 *)thisP + 0x10), (s16)layer);
}

/* fn_1_126F8 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_126F8(void)
{
}

/* fn_1_126FC <- m751DLL:fn_1_4C2C (100%) */
/* Shadow: show (1) or hide. */
void fn_1_126FC(M751SHADOW *thisP, u8 show)
{
    if (show == 1) {
        fn_1_25658(&thisP->rec, M751_ATTR_DISPOFF);
    } else {
        fn_1_25620(&thisP->rec, M751_ATTR_DISPOFF);
    }
}

/* fn_1_12750 <- m741DLL:fn_1_A2A4 (100%) */
void fn_1_12750(u8 *e, f32 speed)
{
    *(f32 *)(e + 0x24) = speed;
}

/* Shadow draw: dark blue square, depth test off. */
void fn_1_12758(M751SHADOW *thisP, Mtx cam)
{
    Mtx m;
    f32 s;

    PSMTXTrans(m, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    PSMTXConcat(cam, m, m);
    GXLoadPosMtxImm(m, 0);
    HuSprTexLoad(thisP->anim, 0, 0, 0, 0, 1);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZCompLoc(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR_NULL, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    {
        GXColor color = { 0x00, 0x00, 0x40, 0xC8 };
        color.a = (u8)((f32)color.a * *(f32 *)((u8 *)thisP + 0x28));

        GXSetTevColor(GX_TEVREG0, color);
    }
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    s = thisP->size;
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXWGFifo.f32 = -s;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = -s;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = -s;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = 1.0f;
    GXWGFifo.f32 = -s;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = 0.0f;
    GXWGFifo.f32 = 1.0f;
}

u8 *fn_1_12B40(u8 *thisP, Vec *pos)
{
    u8 *base = thisP;

    fn_1_21188((M783OBJ *)base, 7);
    fn_1_2371C((M751HOOK *)(base + 0x10));
    *(void **)(base + 8) = lbl_1_data_2C4;
    *(void **)(base + 0x14) = lbl_1_data_2C4 + 0x10;
    *(void **)(thisP + 8) = lbl_1_data_E70;
    *(void **)(thisP + 0x14) = lbl_1_data_E70 + 0x10;
    *(Vec *)(thisP + 0x1C) = *pos;
    M752_STAGE_ANIM(*(ANIMDATA **)(thisP + 0x18), 3);
    fn_1_259B4((M784MODELREC *)(thisP + 0x10), 1);
    return thisP;
}

/* fn_1_12C18 <- m784DLL:fn_1_A2A4 (100%) */
/* Spot marker destructor. */
M784SPOT *fn_1_12C18(M784SPOT *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_E70;
        thisP->vtbl14 = lbl_1_data_E70 + 0x10;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_2C4;
            thisP->vtbl14 = lbl_1_data_2C4 + 0x10;
            fn_1_23770((struct M784Hook_s *)&thisP->sub10, 0);
            fn_1_21264(thisP, 0);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_12CBC <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_12CBC(void)
{
}

/* Shadow draw: dark blue square, depth test off. */
void fn_1_12CC0(M751SHADOW *thisP, Mtx cam)
{
    Mtx m;
    Mtx rot;

    PSMTXTrans(m, *(f32 *)((u8 *)thisP + 0x1C), *(f32 *)((u8 *)thisP + 0x20), *(f32 *)((u8 *)thisP + 0x24));
    PSMTXRotRad(rot, 'z', 0.0f);
    PSMTXConcat(m, rot, rot);
    PSMTXConcat(cam, rot, rot);
    GXLoadPosMtxImm(rot, 0);
    HuSprTexLoad(*(void **)((u8 *)thisP + 0x18), 0, 0, 0, 0, 1);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZCompLoc(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR_NULL, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    {
        GXColor color = { 0x00, 0x00, 0x40, 0x40 };

        GXSetTevColor(GX_TEVREG0, color);
    }
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-150.0f, 0.0f, -200.0f);
    GXPosition3f32(150.0f, 0.0f, -200.0f);
    GXPosition3f32(150.0f, 0.0f, 200.0f);
    GXPosition3f32(-150.0f, 0.0f, 200.0f);
}

/* fn_1_1300C <- m784DLL:fn_1_6CC8 (100%) */
/* Static initializer for the grid layout constants. */
void fn_1_1300C(void)
{
    lbl_1_bss_C8 = 0.27240694f;
    lbl_1_bss_CC = 75.0f;
    lbl_1_data_DF8[0].x = -500.0f;
    lbl_1_data_DF8[0].z = -500.0f;
    lbl_1_data_DF8[1].x = 400.0f;
    lbl_1_data_DF8[1].z = 500.0f;
    lbl_1_data_E10[0].x = -500.0f;
    lbl_1_data_E10[0].z = -500.0f;
    lbl_1_data_E10[1].x = -200.0f;
    lbl_1_data_E10[1].z = -500.0f;
    lbl_1_data_E10[2].x = 100.0f;
    lbl_1_data_E10[2].z = -500.0f;
    lbl_1_data_E10[3].x = 400.0f;
    lbl_1_data_E10[3].z = -500.0f;
    lbl_1_data_E10[4].x = 400.0f;
    lbl_1_data_E10[4].z = 500.0f;
    lbl_1_data_E10[5].x = 100.0f;
    lbl_1_data_E10[5].z = 500.0f;
    lbl_1_data_E10[6].x = -200.0f;
    lbl_1_data_E10[6].z = 500.0f;
    lbl_1_data_E10[7].x = -500.0f;
    lbl_1_data_E10[7].z = 500.0f;
}

/* fn_1_13220 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_13220(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_EE4C
}

/* fn_1_13228 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_13228(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_EDA4
}

/* fn_1_13230 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_13230(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_12CC0
}

/* fn_1_13238 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_13238(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_12C18
}

#pragma dont_inline on
/* fn_1_13240 <- m783DLL:fn_1_E4AC (100%) */
/* Player order by group: ids sorted by (group << 16 | id), keeps the low 3 bits (the ids). */
void fn_1_13240(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_13644(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* fn_1_132F4 <- m782DLL:fn_1_8C6C (100%) */
/* Same for the 4 players, keeps the first 2. */
void fn_1_132F4(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_13644(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* fn_1_133D0 <- m783DLL:fn_1_E718 (100%) */
void fn_1_133D0(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_13644(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* fn_1_134AC <- m783DLL:fn_1_E718 (100%) */
void fn_1_134AC(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_13644(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* fn_1_13588 <- m783DLL:fn_1_E7F4 (100%) */
/* Sorts the 8 board slots by group (slot | grp << 16), then keeps only the slot numbers. */
void fn_1_13588(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_13644(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

/* fn_1_13644 <- m783DLL:fn_1_E8B0 (87%) */
/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_150. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_13644 {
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
extern "C" void fn_1_140AC(s32 *first, s32 *last);
extern "C" void fn_1_138A8(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_13998(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_13CC4(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_D0;
extern "C" s8 lbl_1_bss_D4;
extern "C" void fn_1_13644(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_140AC(first, last);
            return;
        }
        if (!lbl_1_bss_D4) { /* the static sample offset is set on the first use */
            lbl_1_bss_D0 = -4;
            lbl_1_bss_D4 = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_D0 % 5);
        if (++lbl_1_bss_D0 >= 5) {
            lbl_1_bss_D0 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_D0 % cycle);
        if (++lbl_1_bss_D0 >= 5) {
            lbl_1_bss_D0 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_138A8(left, right, pivot);
        sort_less before;
        left = fn_1_13998(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_13CC4(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_13644(first, left);
            first = left;
        } else {
            fn_1_13644(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_138A8 <- m783DLL:fn_1_EB14 (100%) */
/* Median of three: orders a, b, c around the pivot c. */
void fn_1_138A8(s32 *a, s32 *b, s32 *c)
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
/* fn_1_13998 <- m783DLL:fn_1_EC04 (69%) */
/* Partition with the predicate x < *piv. */
#pragma cplusplus on
namespace std {
namespace __fn_1_13998 {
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
extern "C" s32 *fn_1_13998(s32 *first, s32 *last, const before_pivot &pred)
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

/* fn_1_13CC4 <- m783DLL:fn_1_EF30 (57%) */
/* Same partition with the predicate !(*piv < x). */
#pragma cplusplus on
namespace std {
namespace __fn_1_13CC4 {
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
extern "C" s32 *fn_1_13CC4(s32 *first, s32 *last, const not_after_pivot &pred)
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
/* fn_1_140AC <- m783DLL:fn_1_F318 (100%) */
/* Selection sort. */
void fn_1_140AC(s32 *first, s32 *last)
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
                M783_SWAP(m3, first);
            }
            first++;
        }
    }
}

#pragma dont_inline off
/* fn_1_1414C <- m784DLL:fn_1_BC50 (100%) */
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_1414C(u16 mask)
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

/* fn_1_141B0 <- m784DLL:fn_1_BCB4 (100%) */
M784SNDVIEW *fn_1_141B0(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_F08;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_F08;
}

/* fn_1_14214 <- m784DLL:fn_1_BD18 (100%) */
/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_14214(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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

/* fn_1_14368 <- m784DLL:fn_1_BE6C (100%) */
/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_14368(f32 dist)
{
    M784RANGE *r = &lbl_1_data_FC8;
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

/* fn_1_1445C <- m784DLL:fn_1_BF60 (100%) */
/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_1445C(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

/* fn_1_1454C <- m784DLL:fn_1_C050 (100%) */
s32 fn_1_1454C(s32 id)
{
    return HuAudFXPlay(id);
}

/* fn_1_14574 <- m784DLL:fn_1_C078 (100%) */
void fn_1_14574(s32 id)
{
    HuAudFXStop(id);
}

#pragma dont_inline reset
/* fn_1_1459C <- m701DLL:fn_1_E0A0 (100%) */
void fn_1_1459C(s32 lo, s32 hi, f32 far, f32 near)
{
    M701RANGE *r = &lbl_1_data_FC8;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

/* fn_1_145C8 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_145C8(void)
{
}

#pragma dont_inline off
/* fn_1_145CC <- m701DLL:fn_1_E0D0 (100%) */
void fn_1_145CC(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M701SNDVIEW *v;
    s32 i;

    v = lbl_1_data_F08;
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
/* fn_1_1462C <- m784DLL:fn_1_C130 (100%) */
/* View layouts by player count / split mode. */
void fn_1_1462C(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_145CC(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_145CC(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_145CC(1, 0x30, 0x40, 0.59999996f);
        fn_1_145CC(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_145CC(5, 0x30, 0x40, 1.2f);
        fn_1_145CC(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_145CC(1, 0x30, 0x38, 0.29999998f);
        fn_1_145CC(2, 0x38, 0x40, 0.29999998f);
        fn_1_145CC(4, 0x40, 0x48, 0.29999998f);
        fn_1_145CC(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* fn_1_14A54 <- m784DLL:fn_1_C558 (100%) */
/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_14A54(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_1414C(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_14368(PSVECMag(&d));
}

/* fn_1_14BD8 <- m784DLL:fn_1_C6DC (100%) */
s16 fn_1_14BD8(u16 mask, Vec *pos)
{
    M784SNDVIEW *view = fn_1_141B0(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_1414C(mask), view);
    return fn_1_1445C(&out.x, (s32 *)view);
}

/* fn_1_14E70 <- m784DLL:fn_1_C974 (97%) */
/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_14E70(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_141B0(mask);
    dist = M784_Proj(pos, &out, fn_1_1414C(mask), view);
    *vol = (s16)fn_1_14368(dist);
    *pan = fn_1_1445C(&out.x, (s32 *)view);
}

/* fn_1_15250 <- m784DLL:fn_1_CD54 (92%) */
void fn_1_15250(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_14BD8(mask, pos));
}

/* fn_1_15510 <- m784DLL:fn_1_D014 (92%) */
void fn_1_15510(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_14BD8(mask, pos), delay);
}

/* fn_1_157D8 <- m784DLL:fn_1_D2DC (94%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_157D8 {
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
extern "C" CameraSoundParam lbl_1_data_F08[16];
extern "C" SoundVolumeCurve lbl_1_data_FC8;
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
    CameraSoundParam *param = lbl_1_data_F08;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_F08;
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
    SoundVolumeCurve *param = &lbl_1_data_FC8;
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
extern "C" void fn_1_157D8(u16 mask, s32 id, const Vec *source)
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

/* fn_1_15BD0 <- m784DLL:fn_1_D6D4 (97%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_15BD0 {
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
extern "C" CameraSoundParam lbl_1_data_F08[16];
extern "C" SoundVolumeCurve lbl_1_data_FC8;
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
    CameraSoundParam *param = lbl_1_data_F08;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_F08;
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
    SoundVolumeCurve *param = &lbl_1_data_FC8;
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
extern "C" void fn_1_15BD0(u16 mask, s32 id, const Vec *source, u16 delay)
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

/* fn_1_15FD0 <- m784DLL:fn_1_DAD4 (92%) */
s16 fn_1_15FD0(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_14BD8(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_162A0(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_14BD8(mask, pos));
}

/* fn_1_16560 <- m784DLL:fn_1_E064 (100%) */
s32 fn_1_16560(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_1414C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_14368(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

/* fn_1_16700 <- m784DLL:fn_1_E204 (99%) */
void fn_1_16700(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_1414C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_14368(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* fn_1_16898 <- m784DLL:fn_1_E39C (92%) */
/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_16898 {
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
extern "C" CameraSoundParam lbl_1_data_F08[16];
extern "C" SoundVolumeCurve lbl_1_data_FC8;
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
    CameraSoundParam *param = lbl_1_data_F08;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_F08;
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
    SoundVolumeCurve *param = &lbl_1_data_FC8;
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
extern "C" void fn_1_16898(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
/* fn_1_16CE4 <- m784DLL:fn_1_E7E8 (100%) */
s32 fn_1_16CE4(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

/* fn_1_16D1C <- m784DLL:fn_1_FCB0 (98%) */
void fn_1_16D1C(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_D8;

    if (m == 0) {
        u8 cmp[2];
        SPRCACHE *self;
        SPRCACHE *n;

        n = fn_1_185F0(0x10);

        if (n != 0) {
            self = n;
            lbl_1_bss_D8 = self;
            base = self;
            fn_1_17AC8(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
/* fn_1_16D9C <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_16D9C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1765C(m, *q);
            }
        }
        if (del > 0) {
            fn_1_186F0(m);
        }
    }
    return m;
}

/* fn_1_16E20 <- m784DLL:fn_1_FD30 (100%) */
void fn_1_16E20(void)
{
    SPRCACHE *t = lbl_1_bss_D8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_1765C(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_D8 = NULL;
        }
        fn_1_186F0(m);
    }
}

/* fn_1_16EBC <- m784DLL:fn_1_FBF0 (99%) */
/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_16EBC(s32 id)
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
    (SPRNODE *)fn_1_17550((SPRNODE_781 * *)(&it.n), (SPRCACHE_781 *)m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(REGPAIR *)fn_1_17428((RMAP *)((REGMAP *)m), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
/* fn_1_16F7C <- m784DLL:fn_1_FCB0 (98%) */
void fn_1_16F7C(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_D8;

    if (m == 0) {
        u8 cmp[2];
        SPRCACHE *self;
        SPRCACHE *n;

        n = fn_1_185F0(0x10);

        if (n != 0) {
            self = n;
            lbl_1_bss_D8 = self;
            base = self;
            fn_1_17AC8(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
/* fn_1_16FFC <- m784DLL:fn_1_FD30 (100%) */
void fn_1_16FFC(void)
{
    SPRCACHE *t = lbl_1_bss_D8;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_1765C(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_D8 = NULL;
        }
        fn_1_186F0(m);
    }
}

/* fn_1_17098 <- m784DLL:fn_1_FDCC (97%) */
void fn_1_17098(s32 *ids, s32 volatile count)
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
        fn_1_17550(&it.n, m2, &k);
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
            vp = &fn_1_17428(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

/* fn_1_17188 <- m784DLL:fn_1_FEBC (97%) */
ANIMDATA *fn_1_17188(s32 id)
{
    M783TIT end;
    M783TIT it;
    M783TIT cur;
    s32 k = id;
    ANIMDATA *anim;
    M783TREE *m;
    ANIMDATA *ret;
    M783TPAIR *pp;
    ANIMDATA **vp2;
    M783TREE *m3;
    M783TREE *m2;
    M783TREE *e;
    M783TNODE *en;

    {
        M783TREE *a = lbl_1_bss_D8;
        M783TREE *b = a;

        m = b;
    }
    m2 = m;
    (struct M783TNode_s *)fn_1_17550((SPRNODE_781 * *)(&it.n), (SPRCACHE_781 *)m2, &k);
    cur = it;
    e = m;
    {
        M783TNODE **er = &e->root;

        en = (M783TNODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = (ANIMDATA *)pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_17428((RMAP *)m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

/* fn_1_17264 <- m784DLL:fn_1_FF98 (98%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_17264 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_17550(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_17428(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_17550(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_17428(&entries, key).second; }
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
extern "C" void fn_1_17264(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* fn_1_173AC <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP_784 *fn_1_173AC(REGMAP_784 *m, s16 del)
{
    if (m != 0) {
        REGNODE_784 **p = RegRoot(m);

        if (*p != 0) {
            REGNODE_784 **q = RegRoot(m);

            fn_1_1765C(m, *q);
        }
        if (del > 0) {
            fn_1_186F0(m);
        }
    }
    return m;
}

/* fn_1_17428 <- m782DLL:fn_1_1A190 (89%) */
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_17428 {
extern "C" __int_map::node *fn_1_17B08(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_17428(__int_map *self, const s32 &key)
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
        return fn_1_17B08(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_17550 <- m781DLL:fn_1_104D4 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_17550 {
extern "C" __iterator fn_1_17550(__int_map *self, const s32 &key)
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
/* fn_1_1765C <- m784DLL:fn_1_17944 (98%) */
void fn_1_1765C(FNSET_784 *s, FNNODE_784 *volatile n)
{
    if (n->left != 0) {
        FNNODE_784 *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE_784 *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_1765C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1765C(s, (c)->right);      }      fn_1_182CC(fn_1_17AC4(s), &(c)->key);      fn_1_182A4(fn_1_17ABC((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_1765C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1765C(s, (c)->right);      }      fn_1_182CC(fn_1_17AC4(s), &(c)->key);      fn_1_182A4(fn_1_17ABC((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_17AC4(s);      fn_1_17ABC((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      if ((a)->right != 0) {          FNNODE_784 *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_1765C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1765C(s, (c)->right);      }      fn_1_182CC(fn_1_17AC4(s), &(c)->key);      fn_1_182A4(fn_1_17ABC((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_1765C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1765C(s, (c)->right);      }      fn_1_182CC(fn_1_17AC4(s), &(c)->key);      fn_1_182A4(fn_1_17ABC((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_17AC4(s);      fn_1_17ABC((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      fn_1_182A0(s);      fn_1_1829C(&s->root);      fn_1_186F0(a);
    }
    if (n->right != 0) {
        FNNODE_784 *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE_784 *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_1765C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1765C(s, (c)->right);      }      fn_1_182CC(fn_1_17AC4(s), &(c)->key);      fn_1_182A4(fn_1_17ABC((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_1765C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1765C(s, (c)->right);      }      fn_1_182CC(fn_1_17AC4(s), &(c)->key);      fn_1_182A4(fn_1_17ABC((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_17AC4(s);      fn_1_17ABC((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      if ((a)->right != 0) {          FNNODE_784 *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_1765C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1765C(s, (c)->right);      }      fn_1_182CC(fn_1_17AC4(s), &(c)->key);      fn_1_182A4(fn_1_17ABC((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_1765C(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1765C(s, (c)->right);      }      fn_1_182CC(fn_1_17AC4(s), &(c)->key);      fn_1_182A4(fn_1_17ABC((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_17AC4(s);      fn_1_17ABC((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      fn_1_182A0(s);      fn_1_1829C(&s->root);      fn_1_186F0(a);
    }
    (void)n;
    fn_1_186F0(n);
}

/* fn_1_17ABC <- m784DLL:fn_1_17798 (100%) */
void *fn_1_17ABC(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_17AC4 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_17AC4(void *p)
{
    return p;
}

/* fn_1_17AC8 <- m784DLL:fn_1_107FC (100%) */
void fn_1_17AC8(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_17B08 <- m737DLL:fn_1_23D98 (99%) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_17B08 {
extern "C" char lbl_1_data_FF3[];
extern "C" void fn_1_17C70(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_FD8[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_FF3> __map_lbl_1_data_FF3;
extern "C" __map_lbl_1_data_FF3::node *fn_1_17B08(__map_lbl_1_data_FF3 *self, __map_lbl_1_data_FF3::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_FD8);
    }
    __map_lbl_1_data_FF3::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_17C70(added, self->root());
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
/* fn_1_17C70 <- m737DLL:fn_1_176AC (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_17C70 {
extern "C" void fn_1_18178(__node_base *p, __node_base *&root);
extern "C" void fn_1_180B0(__node_base *p, __node_base *&root);
extern "C" void fn_1_17C70(__node_base *p, __node_base *root)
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
                    fn_1_18178(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_180B0(p->parent->parent, root);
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
                    fn_1_180B0(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_18178(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_180B0 <- m737DLL:fn_1_17AEC (100%) */
void fn_1_180B0(SPRNODE *x, SPRNODE **root)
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

/* fn_1_18178 <- m737DLL:fn_1_17BB4 (100%) */
void fn_1_18178(SPRNODE *x, SPRNODE **root)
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
/* fn_1_18240 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_18240(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_D8 = NULL;
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_1829C <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_1829C(void *p)
{
}

/* fn_1_182A0 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_182A0(void *p)
{
}

/* fn_1_182A4 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_182A4(void *alloc, void *p, s32 n)
{
    fn_1_186F0(p);
}

/* fn_1_182CC <- m784DLL:fn_1_19C24 (100%) */
void fn_1_182CC(void *alloc, void *p)
{
}

/* fn_1_182D0 <- m784DLL:fn_1_11004 (100%) */
/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_182D0(s32 size)
{
    void *p;

    switch (lbl_1_rodata_B00) {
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

/* fn_1_18354 <- m784DLL:fn_1_11088 (100%) */
/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_18354(void)
{
    if (lbl_1_bss_E0 == 0) {
        s32 size = lbl_1_rodata_C8;
        void *mem;

        switch (lbl_1_rodata_B00) {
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
            lbl_1_bss_E0 = fn_1_1884C(m2, size);
        }
    }
}

#pragma dont_inline off
/* fn_1_18420 <- m739DLL:fn_1_1B7FC (100%) */
/* MSL __register_global_object. */

void fn_1_18420(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_E8;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_E8 = regmem;
}

/* fn_1_18448 <- m783DLL:fn_1_148E4 (100%) */
/* Runs and unlinks every registered cleanup (newest first). */
void fn_1_18448(void)
{
    M783CLEANNODE *n;

    while ((n = (M783CLEANNODE *)lbl_1_bss_E8) != 0) {
        lbl_1_bss_E8 = n->next;
        n->dtor(n->obj, -1);
    }
}

#pragma dont_inline on
/* fn_1_184A8 <- m751DLL:fn_1_19A54 (100%) */
/* __ptmf_test: nonzero if the pointer to member is set. */
asm s32 fn_1_184A8(M751DELEGATE *m)
{
    nofralloc
    lwz r5, 0x0(r3)
    lwz r6, 0x4(r3)
    lwz r7, 0x8(r3)
    li r3, 0x1
    cmpwi r5, 0x0
    cmpwi cr6, r6, 0x0
    cmpwi cr7, r7, 0x0
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0x0
    blr
}

/* fn_1_184D8 <- m751DLL:fn_1_19A84 (100%) */
/* __ptmf_cmpr: nonzero if the two pointers to member differ. */
asm s32 fn_1_184D8(M751DELEGATE *a, M751DELEGATE *b)
{
    nofralloc
    lwz r5, 0x0(r3)
    lwz r6, 0x0(r4)
    lwz r7, 0x4(r3)
    lwz r8, 0x4(r4)
    lwz r9, 0x8(r3)
    lwz r10, 0x8(r4)
    li r3, 0x1
    cmpw r5, r6
    cmpw cr6, r7, r8
    cmpw cr7, r9, r10
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0x0
    blr
}

/* fn_1_18514 <- m784DLL:fn_1_111F4 (100%) */
asm void fn_1_18514(void)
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

/* fn_1_18548 <- m784DLL:fn_1_111F4 (100%) */
asm void fn_1_18548(void)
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

/* __ptmf_scall <- m751DLL:fn_1_19B28 (100%) */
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

/* fn_1_185A4 <- m784DLL:fn_1_11250 (100%) */
asm void fn_1_185A4(void)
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

/* fn_1_185CC <- m784DLL:fn_1_11278 (100%) */
/* Binds a ptmf to an object adjustment. */
M784DELEGATE *fn_1_185CC(s32 adj, M784DELEGATE *src, M784DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* fn_1_185F0 <- m784DLL:OpNew (100%) */
/* ---- operator new / delete on the free-list heap ---- */

void *fn_1_185F0(u32 size)
{
    void *p;

    if (lbl_1_bss_E0 == 0) {
        fn_1_18354();
    }
    p = fn_1_18A3C(lbl_1_bss_E0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_1010, lbl_1_data_101C, 0x20);
    return p;
}

/* fn_1_18670 <- m784DLL:fn_1_1131C (100%) */
void *fn_1_18670(u32 size)
{
    void *p;

    if (lbl_1_bss_E0 == 0) {
        fn_1_18354();
    }
    p = fn_1_18A3C(lbl_1_bss_E0, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_1010, lbl_1_data_101C, 0x20);
    return p;
}

/* fn_1_186F0 <- m784DLL:OpDelete (100%) */
void fn_1_186F0(void *ptr)
{
    lbl_1_bss_E0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_1024, lbl_1_data_101C, 0x26);
    fn_1_1889C(lbl_1_bss_E0, ptr);
}

/* fn_1_18754 <- m784DLL:fn_1_11400 (100%) */
void fn_1_18754(void *ptr)
{
    lbl_1_bss_E0 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_1024, lbl_1_data_101C, 0x26);
    fn_1_1889C(lbl_1_bss_E0, ptr);
}

#pragma dont_inline off
/* fn_1_187B8 <- m781DLL:fn_1_1116C (100%) */
/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_187B8(OPHEAP *h, HEAPBLK *blk, s32 size)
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
/* fn_1_1884C <- m783DLL:fn_1_14CE8 (100%) */
OPHEAP *fn_1_1884C(void *volatile mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_189C4(h, (u8 *)h + 0xC, size);
    return h;
}

/* fn_1_1889C <- m783DLL:fn_1_14D38 (100%) */
void fn_1_1889C(OPHEAP *h, void *p)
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
        fn_1_18980(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_18980(h, blk);
    }
}

/* fn_1_18980 <- m783DLL:fn_1_14E1C (100%) */
void fn_1_18980(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

/* fn_1_189C4 <- m783DLL:fn_1_14E60 (100%) */
void fn_1_189C4(OPHEAP *h, void *base0, s32 size)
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

/* fn_1_18A3C <- m781DLL:fn_1_113F0 (100%) */
void *fn_1_18A3C(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_187B8(h, fn_1_18AA4(h, n), n);
}

#pragma dont_inline off
/* fn_1_18AA4 <- m781DLL:fn_1_11458 (100%) */
/* First fit search of the free list. */
HEAPBLK *fn_1_18AA4(OPHEAP *h, s32 size)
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
/* fn_1_18AFC <- m709DLL:fn_1_1ECDC (100%) */
/* ----- COM virtual pad (0x1ECDC-0x1F798): steers a wrapped stick angle and feeds MgPlayerPadSet ----- */
M709VPAD *fn_1_18AFC(M709VPAD *o, u16 camBit, f32 v)
{
    o->camBit = (u16)camBit;
    fn_1_1923C(&o->angle, -3.1415927f, 3.1415927f, v);
    o->stkX = 0.0f;
    o->stkY = 0.0f;
    o->btnDown = 0;
    o->btn = 0;
    return o;
}

/* fn_1_18B90 <- m735DLL:fn_1_17898 (100%) */
/* Trivial destructor: deletes the object when the delete flag is set. */
u8 *fn_1_18B90(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_18BDC <- m737DLL:fn_1_18618 (100%) */
/* Reset the stick to angle a. */
void fn_1_18BDC(ANGLEOBJ *thisP, f32 a)
{
    fn_1_190AC(&thisP->dir, a);
    thisP->stkX = 0.0f;
    thisP->stkY = 0.0f;
    thisP->btnDown = 0;
    thisP->btn = 0;
}

/* fn_1_18C44 <- m737DLL:fn_1_18680 (100%) */
void fn_1_18C44(ANGLEOBJ *thisP, u32 btn)
{
    thisP->btn |= btn;
}

/* fn_1_18C54 <- m737DLL:fn_1_18690 (100%) */
void fn_1_18C54(ANGLEOBJ *thisP, u32 btn)
{
    thisP->btnDown |= btn;
}

/* fn_1_18C64 <- m737DLL:fn_1_186A0 (100%) */
void fn_1_18C64(ANGLEOBJ *thisP)
{
    thisP->btnDown |= PAD_BUTTON_B;
}

/* fn_1_18C74 <- m737DLL:fn_1_186B0 (100%) */
void fn_1_18C74(ANGLEOBJ *thisP)
{
    thisP->btnDown |= PAD_BUTTON_A;
}

/* fn_1_18C84 <- m737DLL:fn_1_186C0 (100%) */
void fn_1_18C84(ANGLEOBJ *thisP)
{
    thisP->btn |= PAD_BUTTON_A;
}

/* fn_1_18C94 <- m709DLL:fn_1_1EE74 (100%) */
/* Steers the stick toward the world direction dir (seen from the pad's camera) at the given turn speed. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_18C94 {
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
extern "C" f32 fn_1_190E8(Heading *self, f32 angle);
extern "C" void fn_1_19124(Heading *self, f32 angle, f32 rate);
extern "C" f32 fn_1_19234(Heading *self);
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
extern "C" void fn_1_18C94(PadControl *self, const Vec *direction, f32 rate)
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
    halfAngle = fn_1_190E8(&self->heading, angle) / 2.0f;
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
    fn_1_19124(&self->heading, angle, adjustedAmount);
    self->stickX = radius * sin(fn_1_19234(&self->heading));
    self->stickY = -radius * cos(fn_1_19234(&self->heading));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_18EC4 <- m737DLL:fn_1_18900 (99%) */
/* Feed the stick (scaled to +-56) and buttons to the player, then decay. */
void fn_1_18EC4(ANGLEOBJ *thisP, MGPLAYER *player)
{
    f32 x;
    f32 x0;
    f32 y;
    f32 y0;
    s32 sx;
    s32 sy;

    x0 = thisP->stkX / lbl_1_rodata_B78;
    if (x0 < lbl_1_rodata_B7C) {
        x = lbl_1_rodata_B7C;
    } else if (x0 > lbl_1_rodata_B74) {
        x = lbl_1_rodata_B74;
    } else {
        x = x0;
    }
    sx = lbl_1_rodata_B80 * x;
    y0 = thisP->stkY / lbl_1_rodata_B78;
    if (y0 < lbl_1_rodata_B7C) {
        y = lbl_1_rodata_B7C;
    } else if (y0 > lbl_1_rodata_B74) {
        y = lbl_1_rodata_B74;
    } else {
        y = y0;
    }
    sy = lbl_1_rodata_B80 * y;
    MgPlayerPadSet(player, sx, sy, thisP->btnDown, thisP->btn | thisP->btnDown);
    fn_1_19060(thisP);
}

/* fn_1_19060 <- m737DLL:fn_1_18A9C (100%) */
void fn_1_19060(ANGLEOBJ *o)
{
    o->stkX *= 0.9;
    o->stkY *= 0.9;
    o->btnDown = 0;
    o->btn = 0;
}

/* fn_1_190AC <- m737DLL:fn_1_18AE8 (100%) */
void fn_1_190AC(M737WRAP *w, f32 t)
{
    w->val = fn_1_19198(w, t);
}

/* fn_1_190E8 <- m709DLL:fn_1_1F2C8 (100%) */
f32 fn_1_190E8(M709WRAP *w, f32 d)
{
    return fn_1_193A0(w, w->val, d);
}

/* fn_1_19124 <- m709DLL:fn_1_1F304 (100%) */
void fn_1_19124(M709WRAP *w, f32 target, f64 rate)
{
    f32 d = fn_1_193A0(w, w->val, target);

    w->val = fn_1_19198(w, w->val + rate * d);
}

/* fn_1_19198 <- m737DLL:fn_1_18BD4 (100%) */
f32 fn_1_19198(M737WRAP *w, f32 t)
{
    if (t < w->min) {
        return w->max - (f32)fmod(w->min - t, w->len);
    } else if (t >= w->max) {
        return w->min + (f32)fmod(t - w->max, w->len);
    }
    return t;
}

/* fn_1_19234 <- m709DLL:fn_1_1F414 (100%) */
f32 fn_1_19234(M709WRAP *w)
{
    return w->val;
}

/* fn_1_1923C <- m709DLL:fn_1_1F41C (100%) */
M709WRAP *fn_1_1923C(M709WRAP *r, f32 a, f32 b, f32 v)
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

/* fn_1_193A0 <- m709DLL:fn_1_1F580 (97%) */
/* Signed shortest distance from a to b on the wrapped range. */
f32 fn_1_193A0(M709WRAP *w, f32 a, f32 b)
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
    if (d < lbl_1_rodata_B48) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->len * lbl_1_rodata_B58) {
        r = d;
    } else {
        r = (w->len - ad) * ((d < lbl_1_rodata_B48) ? 1 : -1);
    }
    return r;
}

/* fn_1_195B8 <- m784DLL:fn_1_117A8 (100%) */
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_195B8(M784LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1999C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
/* fn_1_1967C <- m784DLL:fn_1_1186C (100%) */
void fn_1_1967C(M784LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1999C(look, &x, &y, &z);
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
/* fn_1_198D4 <- m784DLL:fn_1_11AC4 (100%) */
/* Rolls the up vector around the view direction. */
void fn_1_198D4(M784LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* fn_1_19940 <- m784DLL:fn_1_11B30 (100%) */
/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_19940(M784LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1999C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* fn_1_1999C <- m784DLL:fn_1_11B8C (100%) */
/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_1999C(M784LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* fn_1_19A44 <- m784DLL:fn_1_11C34 (100%) */
/* Camera to world matrix. */
void fn_1_19A44(M784LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* fn_1_19A98 <- m784DLL:fn_1_11C88 (100%) */
/* Moves the camera by v given in view space. */
void fn_1_19A98(M784LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_19B00(look, &d);
}

/* fn_1_19B00 <- m784DLL:fn_1_11CF0 (100%) */
/* Translates position and target by d. */
void fn_1_19B00(M784LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* fn_1_19B54 <- m709DLL:fn_1_1FD34 (100%) */
void fn_1_19B54(void *p)
{
#define LK ((M709LOOK *)p)
    LK->up.x = lbl_1_rodata_BF0;
    LK->up.y = lbl_1_rodata_BF4;
    LK->up.z = lbl_1_rodata_BF0;
    LK->pos.x = lbl_1_rodata_BF0;
    LK->pos.y = lbl_1_rodata_BF0;
    LK->pos.z = lbl_1_rodata_BF8;
    LK->target.x = lbl_1_rodata_BF0;
    LK->target.y = lbl_1_rodata_BF0;
    LK->target.z = lbl_1_rodata_BF0;
#undef LK
}

/* fn_1_19BE8 <- m784DLL:fn_1_11DD8 (100%) */
/* Moves the camera to pos, dragging the target along. */
void fn_1_19BE8(M784LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* fn_1_19C54 <- m784DLL:fn_1_11E44 (100%) */
/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_19C54(M784LOOK *look, Vec *a, Vec *b, f32 t)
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

/* fn_1_19D0C <- m784DLL:fn_1_11EFC (100%) */
void fn_1_19D0C(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

/* fn_1_19D4C <- m737DLL:fn_1_19748 (100%) */
void fn_1_19D4C(M737CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

/* fn_1_19D8C <- m784DLL:fn_1_11F7C (100%) */
void fn_1_19D8C(M784LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* fn_1_19DC4 <- m784DLL:fn_1_11FB4 (100%) */
/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_19DC4(M784LOOK *look, void *b, M784VEC *list)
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
    fn_1_1A1B8(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_186F0(d);
    }
    fn_1_84C0(&s.a, 0);
    return res;
}

/* fn_1_19E90 <- m784DLL:fn_1_12080 (100%) */
M784SOLVE *fn_1_19E90(M784SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_186F0(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_84C0(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_186F0(s);
        }
    }
    return s;
}

/* fn_1_19F5C <- m784DLL:fn_1_1226C (99%) */
/* Single target version of fn_1_19DC4. */
f32 fn_1_19F5C(M784LOOK *look, void *b, void *target)
{
    M784SOLVE s;
    M751VEC list;
    M751VEC *lp = &list;
    M751VEC *lp2;
    M784SOLVE *sp;
    M751VEC *va;
    M751VEC *va2;
    M751VEC *vb;
    M751VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_1AE98((M783VEC *)lp2, 1, (s32 *)&target);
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
    fn_1_1A1B8(&s, look, b, (M784VEC *)(&list));
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        fn_1_186F0(d);
    }
    (M751VEC *)fn_1_84C0((M784VEC *)(&s.a), 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        fn_1_186F0(d2);
    }
    return ret;
}

#pragma dont_inline reset
/* fn_1_1A098 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_1A098(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_186F0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_1A12C <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_1A12C(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_1A1B8 <- m784DLL:fn_1_124C8 (100%) */
/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_1A1B8(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr)
{
    if (fn_1_1A248(s, look, arr) > 0) {
        fn_1_1A410(s, b);
        fn_1_1A5B0(s);
        fn_1_1A888(s);
        fn_1_1A95C(s, b);
        fn_1_1AC6C(s, look);
    }
}

/* fn_1_1A248 <- m784DLL:fn_1_12558 (78%) */
/* Collects the sphere centers and radii into the solver and moves them into view space. */
typedef struct M752Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M752SPHERE;
typedef struct M752IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M752INTVEC;
s32 fn_1_1A248(M784SOLVE *s, M784LOOK *look, M784VEC *arr)
{
    f32 r;
    M752SPHERE **volatile ptmp;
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
    M752SPHERE *sp;
    M752SPHERE ***pd;
    M752SPHERE **pp;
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
    fn_1_854C(&s->a);
    s->b.count = 0;
    fn_1_1B0C4(&s->a, cnt);
    fn_1_1AF90(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M752SPHERE ***)&arr->data;
        ptmp = (M752SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_C3C) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_7F10(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_12CC((M752INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
/* fn_1_1A410 <- m783DLL:fn_1_15DF0 (94%) */
/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A410 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_C40; /* one half */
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
extern "C" void fn_1_1A410(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_C40);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_1A5B0 <- m783DLL:fn_1_15F90 (87%) */
/* Bounding box (in view space at the nearest depth) of all spheres. */
#pragma optimization_level 0
static void **M751_VecBegin(M751VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_1A5B0(M783SOLVE *s)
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
        if (dz < lbl_1_rodata_C3C) {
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

/* fn_1_1A888 <- m784DLL:fn_1_12B98 (100%) */
/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_1A888(M784SOLVE *s)
{
    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M784_Max2(s->sx, s->sy);
}

/* fn_1_1A95C <- m784DLL:fn_1_12C6C (100%) */
/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_1A95C(M784SOLVE *s, void *b)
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
/* fn_1_1AC6C <- m784DLL:fn_1_12F7C (100%) */
/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_1AC6C(M784SOLVE *s, M784LOOK *look)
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

/* fn_1_1AD34 <- m784DLL:fn_1_13044 (100%) */
/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_1AD34(M784VPORT *v)
{
    v->w = lbl_1_rodata_C50;
    v->h = lbl_1_rodata_C54;
    v->mLeft = lbl_1_rodata_C58;
    v->mRight = lbl_1_rodata_C58;
    v->mTop = lbl_1_rodata_C5C;
    v->mBottom = lbl_1_rodata_C5C;
    v->fov = lbl_1_rodata_C60;
    v->biasX = lbl_1_rodata_C40;
    v->biasY = lbl_1_rodata_C40;
}

/* fn_1_1ADC8 <- m784DLL:fn_1_130D8 (100%) */
/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_1ADC8(M784VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_C64 * v->fov, near, far, v->w / v->h);
}

/* fn_1_1AE40 <- m784DLL:fn_1_13150 (100%) */
/* Reads the camera fov into the layout, converted to radians. */
void fn_1_1AE40(M784VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_C68 * v->fov;
}

/* fn_1_1AE98 <- m783DLL:fn_1_9370 (94%) */
/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1AE98 {
extern "C" char lbl_1_data_104D[];
extern "C" char lbl_1_data_1038[];
extern "C" void fn_1_1AE98(__vector<u32, lbl_1_data_104D> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1038);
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
/* fn_1_1AF90 <- m783DLL:fn_1_3E90 (93%) */
/* vector<int>::reserve. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1AF90 {
extern "C" char lbl_1_data_104D[];
extern "C" char lbl_1_data_1084[];
extern "C" void fn_1_1AF90(__vector<u32, lbl_1_data_104D> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_1084);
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
/* fn_1_1B0C4 <- m784DLL:fn_1_13A80 (56%) */
/* vector<Vec>::reserve(n). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1B0C4 {
extern "C" char lbl_1_data_104D[];
extern "C" char lbl_1_data_1084[];
extern "C" void fn_1_1B0C4(__vector<__vec3, lbl_1_data_104D> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1084);
        }
        __vector<__vec3, lbl_1_data_104D> temporary(self->allocator_ref());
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

/* fn_1_1B2E8 <- m709DLL:fn_1_21D94 (100%) */
void fn_1_1B2E8(M709LOOK *look, M709POSE *pose)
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
/* fn_1_1B388 <- m784DLL:fn_1_13E44 (100%) */
/* Pose of a look. */
void fn_1_1B388(M784LOOK *look, M784POSE *pose)
{
    Mtx m;

    fn_1_19A44(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* fn_1_1B3EC <- m784DLL:fn_1_13EA8 (100%) */
/* Blends two poses (slerp for the orientation, lerp for the position) into a look. */
void fn_1_1B3EC(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_CAC - t);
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

/* fn_1_1B4FC <- m784DLL:fn_1_13FB8 (100%) */
/* Blends two looks. */
void fn_1_1B4FC(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t)
{
    M784POSE pa;
    M784POSE pb;

    fn_1_1B388(a, &pa);
    fn_1_1B388(b, &pb);
    M784_BlendLook(out, &pa, &pb, t);
}

#pragma dont_inline on
/* fn_1_1B66C <- m784DLL:fn_1_14128 (100%) */
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M784CAMMOTION *fn_1_1B66C(M784CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_21188(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_10A8;
    thisP->vtbl = lbl_1_data_10A8 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1B794(thisP, bit);
    fn_1_25620((M784MODELREC *)thisP, 0x40000002);
    return thisP;
}

/* fn_1_1B704 <- m784DLL:fn_1_141C0 (100%) */
M784CAMMOTION *fn_1_1B704(M784CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_10A8;
        thisP->vtbl = lbl_1_data_10A8 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_21264(thisP->base, 0);
        if (thisP != 0) {
            fn_1_255D8((M784MODELREC *)thisP, -1);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_1B794 <- m784DLL:fn_1_14250 (100%) */
void fn_1_1B794(M784CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_255D8((M784MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_259B4((M784MODELREC *)thisP, 0);
    fn_1_2677C((M784MODELREC *)thisP, lbl_1_rodata_CB0, 1);
}

/* fn_1_1B820 <- m784DLL:fn_1_142DC (99%) */
void fn_1_1B820(M784CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_1B8D0(thisP)) {
        s16 m = (s16)(s32)((M751MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

/* fn_1_1B87C <- m784DLL:fn_1_14338 (99%) */
void fn_1_1B87C(M784CAMMOTION *thisP)
{
    if ((u8)fn_1_1B8D0(thisP)) {
        s16 m = (s16)(s32)((M751MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}

/* fn_1_1B8D0 <- m784DLL:fn_1_1438C (100%) */
s32 fn_1_1B8D0(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

/* fn_1_1B904 <- m784DLL:fn_1_143C0 (100%) */
/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_1B904(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_CB4;
    }
    return fn_1_265F4((M784MODELREC *)thisP) / fn_1_266E0((M784MODELREC *)thisP);
}

/* fn_1_1B97C <- m784DLL:fn_1_14438 (100%) */
/* Releases the model once the motion is done. */
void fn_1_1B97C(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_26924((M784MODELREC *)thisP)) {
        fn_1_255D8((M784MODELREC *)thisP, -1);
    }
}

#pragma dont_inline reset
/* fn_1_1B9DC <- m784DLL:fn_1_BC48 (100%) */
asm void fn_1_1B9DC(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1B97C
}

/* fn_1_1B9E4 <- m784DLL:fn_1_BC48 (100%) */
asm void fn_1_1B9E4(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1B704
}

#pragma dont_inline on
/* fn_1_1B9EC <- m784DLL:fn_1_144A8 (100%) */
M784MODELREC *fn_1_1B9EC(M784MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_255D8((M784MODELREC *)thisP, -1);
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_1BA44 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_1BA44(void)
{
}

/* fn_1_1BA48 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_1BA48(void)
{
}

#pragma dont_inline on
/* fn_1_1BA4C <- m709DLL:fn_1_23710 (100%) */
void *fn_1_1BA4C(void *p)
{
#define P ((M709LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_19B54(p);
    return p;
#undef P
}

#pragma dont_inline reset
/* fn_1_1BAB0 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_1BAB0(void)
{
}

#pragma dont_inline on
/* fn_1_1BAB4 <- m784DLL:fn_1_15788 (100%) */
/* Look copy. */
void fn_1_1BAB4(M784LOOK *dst, M784LOOK *src)
{
    M784LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/* fn_1_1BB14 <- m784DLL:fn_1_157E8 (99%) */
/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
M784EVHUB * fn_1_1BB14(M784EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M784EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_1DC30(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_20BA0((M783PQ *)((M784PQ *)&p->queue), &t2, (M783PQ *)((M784PQ *)&vec));
    fn_1_2011C(&vec, 0);
    lbl_1_bss_F0 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_D28;
    return p;
}

#pragma dont_inline off
/* fn_1_1BBCC <- m784DLL:fn_1_158A0 (100%) */
void *fn_1_1BBCC(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_2011C(p, 0);
            }
        }
        if (del > 0) {
            fn_1_186F0(p);
        }
    }
    return p;
}

/* fn_1_1BC34 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_1BC34(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_2011C(p, 0);
        }
        if (del > 0) {
            fn_1_186F0(p);
        }
    }
    return p;
}

/* fn_1_1BC94 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_1BC94(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_2011C((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_186F0(obj);
        }
    }
    return obj;
}

/* fn_1_1BCEC <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_1BCEC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1D2FC(m, *q);
            }
        }
        if (del > 0) {
            fn_1_186F0(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_1BD70 <- m784DLL:fn_1_15A44 (100%) */
/* World/event class dtor. */
u8 *fn_1_1BD70(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_F0 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_2011C((M784VEC *)(p + 0x10), 0);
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

                    fn_1_1D2FC((struct M784EvMap_s *)p, (struct M784EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(p);
        }
    }
    return p;
}

/* fn_1_1BE3C <- m737DLL:fn_1_1BCF0 (96%) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1BE3C {
extern "C" void fn_1_1DC70(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_1E310(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_1E20C(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_1E0D0(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_1E310(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_1E20C(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_1DC70(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_1E0D0(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_1FD6C(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_1D138(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1DADC(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_1D138(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_1DADC(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1BE3C(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_1FD6C(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_1BFE8 <- m784DLL:fn_1_15CBC (100%) */
/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR_784 *fn_1_1BFE8(EVPAIR_784 *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE_784 **r = &p->set.root;
                FNNODE_784 **r1 = r;

                if (*r1 != 0) {
                    FNNODE_784 **q = &p->set.root;
                    FNNODE_784 **q1 = q;

                    fn_1_1DC70(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(p);
        }
    }
    return p;
}

/* fn_1_1C07C <- m784DLL:fn_1_15D50 (100%) */
EVPAIR_784 *fn_1_1C07C(EVPAIR_784 *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE_784 **r = &p->set.root;
                FNNODE_784 **r1 = r;

                if (*r1 != 0) {
                    FNNODE_784 **q = &p->set.root;
                    FNNODE_784 **q1 = q;

                    fn_1_1DC70(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(p);
        }
    }
    return p;
}

/* fn_1_1C110 <- m784DLL:fn_1_15DE4 (99%) */
/* Remove a listener functor from every key's set. */
void fn_1_1C110(EVMAP_784 *m, M784FUNCTOR *f)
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
        fn_1_1D09C((FNSET_784 *)s, &f);
        fn_1_1D244(&it);
    }
}

/* fn_1_1C1A0 <- m701DLL:fn_1_164E8 (100%) */
/* Hub holder ctor: registers itself in bss_11C and news the event hub (bss_118). */
void *fn_1_1C1A0(void *self)
{
    EVHUB *hub;

    lbl_1_bss_24 = self;
    hub = fn_1_185F0(sizeof(EVHUB));
    if (hub != 0) {
        EVHUB *h = hub;
        M751VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        EVHUB *h3;
        EVHUB *h2;
        M751VEC *v;
        M751VEC *v2;

        h2 = h;
        fn_1_1DC30((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_20BA0((M783PQ *)((M751VEC *)&h->queue), &t2, (M783PQ *)(&vec));
        (M751VEC *)fn_1_2011C((M784VEC *)(&vec), 0);
        lbl_1_bss_F0 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_D28;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* fn_1_1C274 <- m784DLL:fn_1_15F48 (100%) */
/* Hub holder dtor. */
void *fn_1_1C274(void *self, s16 del)
{
    if (self != 0) {
        M784EVHUB *tmp = lbl_1_bss_F0;
        M784EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_F0 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_2011C(&hub->queue, 0);
                    }
                }
            }
            if (hub != 0) {
                if (hub != 0) {
                    EVNODE_784 **r = &hub->map.root;
                    EVNODE_784 **r1 = r;

                    if (*r1 != 0) {
                        EVNODE_784 **q = &hub->map.root;
                        EVNODE_784 **q1 = q;

                        fn_1_1D2FC((struct M784EvMap_s *)hub, *q1);
                    }
                }
            }
            fn_1_186F0(hub);
        }
        if (self != 0) {
            lbl_1_bss_24 = NULL;
        }
        if (del > 0) {
            fn_1_186F0(self);
        }
    }
    return self;
}

/* fn_1_1C378 <- m737DLL:fn_1_1C22C (100%) */
void fn_1_1C378(void)
{
    M737EVHUB *tmp = lbl_1_bss_F0;
    M737EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M737VEC *q;

        t = fn_1_1FEFC((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M737QENT *e1 = (M737QENT *)*dp;
            M737QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1C448(hub, (M737EVMSG *)e);
            fn_1_20A88(q);
        }
    }
}

#pragma dont_inline off
/* fn_1_1C448 <- m781DLL:fn_1_161C8 (71%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1C448 {
extern "C" void fn_1_1D244(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1C610(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_10C8[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1D244(cursor.position);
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
extern "C" __iterator fn_1_1D138(__channel_map *self, const s32 &key);
extern "C" void fn_1_1C448(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1D138(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1C610), packet));
            return;
        }
    }
    printf(lbl_1_data_10C8, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_1C610 <- m781DLL:fn_1_16390 (92%) */
/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M752FunctorV {
public:
    virtual ~M752FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" s32 fn_1_1C610(M781FUNCTOR *volatile f, void *volatile arg)
{
    ((M752FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

/* fn_1_1C650 <- m781DLL:fn_1_163D0 (73%) */
/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1C650 {
extern "C" void fn_1_1D244(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1C610(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_10C8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_20B0C(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_F0;
extern "C" const f32 lbl_1_rodata_D28;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1D244(cursor.position);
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
extern "C" __iterator fn_1_1D138(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1D138(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1C610), packet));
            return;
        }
    }
    printf(lbl_1_data_10C8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_F0; }
extern "C" void fn_1_1C650(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_D28) {
            fn_1_20B0C(&owner->queue, EventEntry(packet, owner->current_time + delay));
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
/* fn_1_1C8CC <- m735DLL:fn_1_1C43C (100%) */
void *fn_1_1C8CC(void *p)
{
    *(void **)p = &lbl_1_data_1110;
    *(void **)p = &lbl_1_data_1100;
    return p;
}

/* fn_1_1C8E8 <- m784DLL:fn_1_165BC (99%) */
/* Listener base dtor: unregister from every key. */
void *fn_1_1C8E8(void *p, s16 del)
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
        self->vtbl = &lbl_1_data_1100;
        tmp = lbl_1_bss_F0;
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

                fn_1_1D09C((FNSET_784 *)s, &fp);
                fn_1_1D244(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_1110;
        }
        if (del > 0) {
            fn_1_186F0(self);
        }
    }
    return p;
#undef self
}

/* fn_1_1C9D4 <- m735DLL:fn_1_1C544 (99%) */
/* fn_1_1C9D4 (m784 twin fn_1_166A8) */
typedef struct M752VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M752VECV;
typedef struct M752EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M752VECV queue; /* heap of M752QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M752EVHUB;
void fn_1_1C9D4(void *f, s32 key)
{
    M752EVHUB *hub;
    M752EVHUB *tmp = lbl_1_bss_F0;

    hub = tmp;
    fn_1_1BE3C(&hub->map, key, f);
}

#pragma dont_inline off
/* fn_1_1CA28 <- m781DLL:fn_1_167A8 (71%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1CA28 {
extern "C" void fn_1_1D244(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1C610(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_10C8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_20B0C(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_F0;
extern "C" const f32 lbl_1_rodata_D28;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1D244(cursor.position);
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
extern "C" __iterator fn_1_1D138(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1D138(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1C610), packet));
            return;
        }
    }
    printf(lbl_1_data_10C8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_F0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_D28) {
            fn_1_20B0C(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_1CA28(s32 channel, u32 value, void *context, f32 delay)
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

/* fn_1_1CCEC <- m781DLL:fn_1_16A6C (71%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1CCEC {
extern "C" void fn_1_1D244(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1C610(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_10C8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_20B0C(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_F0;
extern "C" const f32 lbl_1_rodata_D28;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1D244(cursor.position);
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
extern "C" __iterator fn_1_1D138(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1D138(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1C610), packet));
            return;
        }
    }
    printf(lbl_1_data_10C8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_F0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_D28) {
            fn_1_20B0C(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_1CCEC(s32 channel, u32 value, f32 delay)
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

/* fn_1_1CFA4 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP_784 *fn_1_1CFA4(REGMAP_784 *m, s16 del)
{
    if (m != 0) {
        REGNODE_784 **p = RegRoot(m);

        if (*p != 0) {
            REGNODE_784 **q = RegRoot(m);

            fn_1_1D2FC(m, *q);
        }
        if (del > 0) {
            fn_1_186F0(m);
        }
    }
    return m;
}

/* fn_1_1D020 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP_784 *fn_1_1D020(REGMAP_784 *m, s16 del)
{
    if (m != 0) {
        REGNODE_784 **p = RegRoot(m);

        if (*p != 0) {
            REGNODE_784 **q = RegRoot(m);

            fn_1_1DC70(m, *q);
        }
        if (del > 0) {
            fn_1_186F0(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_1D09C <- m784DLL:fn_1_16D70 (100%) */
/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_1D09C(FNSET_784 *s, M784FUNCTOR **key)
{
    FNNODE_784 *volatile it;
    FNNODE_784 *tmp;
    FNNODE_784 *volatile end;
    FNNODE_784 **rp2;
    FNNODE_784 **rp;

    fn_1_1E350(&tmp, s, key);
    it = tmp;
    rp = &s->root;
    rp2 = rp;
    end = (FNNODE_784 *)rp2;
    if (it == end) {
        return 0;
    }
    {
        FNNODE_784 *x = it;
        FNNODE_784 **px = &x;

        fn_1_1EE50(s, px);
    }
    return 1;
}

#pragma dont_inline off
/* fn_1_1D138 <- m781DLL:fn_1_16EB8 (82%) */
/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D138 {
extern "C" __iterator fn_1_1D138(__int_map *self, const s32 &key)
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


/* fn_1_1D244 <- m781DLL:fn_1_16FC4 (98%) */
#define IT ((SPRNODE_781 **)itp)
void fn_1_1D244(void *itp)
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
#pragma dont_inline off
/* EVMAP subtree erase (post order). */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1DC70((FNSET_784 *)S752, (FNNODE_784 *)(c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1DC70((FNSET_784 *)S752, (FNNODE_784 *)(c)->right); \
    } \
    fn_1_1FF50(fn_1_1DACC(S752), &(c)->key); \
    fn_1_1FF28(fn_1_1DAC4(S752), (c), 1);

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
    fn_1_1DACC(S752); \
    (void)(b); \
    fn_1_1DAC4(S752); \
    fn_1_186F0(b);

#define FN_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        FN_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        FN_ERASE2(B1, C2, C3) \
    } \
    fn_1_1FF18(S752); \
    (void)(a); \
    fn_1_1FF14(&S752->root); \
    fn_1_186F0(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1D2FC(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1D2FC(m, (c)->right); \
    } \
    fn_1_1FF7C(fn_1_1DAD8(m), &(c)->pair); \
    fn_1_1FF54(fn_1_1DAD0(m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_1DAD8(m); \
    fn_1_1BFE8((EVPAIR_784 *)&(b)->pair, -1); \
    fn_1_1DAD0(m); \
    fn_1_186F0(b);

#define EV_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EV_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EV_ERASE2(B1, C2, C3) \
    } \
    fn_1_1FF24(m); \
    if (&(a)->pair != 0) { \
        fn_1_1FDC4((void *)&(a)->pair.set, -1); \
    } \
    fn_1_1FF20(&m->root); \
    fn_1_186F0(a);

#define S752 (&n->pair.set)
void fn_1_1D2FC(EVMAP_784 *m, EVNODE_784 *n)
{
    EVNODE_784 *volatile rc0;
    EVNODE_784 *volatile rc1;
    EVNODE_784 *volatile rc2;
    EVNODE_784 *volatile rc3;
    FNNODE *volatile fc0;
    FNNODE *volatile fc1;
    FNNODE *volatile fc2;
    FNNODE *volatile fc3;
    EVMAP_784 *volatile t18;
    FNNODE **volatile t14;
    FNNODE **volatile t10;
    void *volatile tc;
    FNNODE **volatile t8;
    FNNODE *root;
    FNNODE *fb0;
    FNNODE *fb1;
    EVNODE_784 *lb0;
    EVNODE_784 *lb1;
    EVNODE_784 *rb0;
    EVNODE_784 *rb1;
    EVNODE_784 *lc0;
    EVNODE_784 *lc1;
    EVNODE_784 *lc2;
    EVNODE_784 *lc3;

    if (n->left != 0) {
        EVNODE_784 *a = n->left;
        EV_ERASE1(a, lb0, lb1, lc0, lc1, lc2, lc3)
    }
    if (n->right != 0) {
        EVNODE_784 *a = n->right;
        EV_ERASE1(a, rb0, rb1, rc0, rc1, rc2, rc3)
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_1FF1C(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    FN_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    fn_1_186F0(n);
}
#undef S752
#undef FN_ERASE1
#undef FN_ERASE2
#undef FN_ERASE3
#undef EV_ERASE1
#undef EV_ERASE2
#undef EV_ERASE3
#pragma dont_inline reset

/* fn_1_1DAC4 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_1DAC4(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_1DACC <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_1DACC(void *p)
{
    return p;
}

/* fn_1_1DAD0 <- m784DLL:fn_1_177A4 (100%) */
void *fn_1_1DAD0(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_1DAD8 <- m784DLL:fn_1_177AC (100%) */
void *fn_1_1DAD8(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_1DADC <- m737DLL:fn_1_23A9C (93%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1DADC {
extern "C" const bool lbl_1_data_1122;
extern "C" const bool lbl_1_data_1123;
extern "C" __int_map::node *fn_1_1E438(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1DADC(__int_map *self, const __int_pair &value)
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
        p = fn_1_1E438(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1122);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1123);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
/* fn_1_1DC30 <- m784DLL:fn_1_17904 (100%) */
void fn_1_1DC30(void *pv, u8 *a, u8 *b)
{
#define P ((EVMAP_784 *)pv)
    P->size = 0;
    P->root = NULL;
    P->cmp = *a;
    {
        EVNODE_784 *r = (EVNODE_784 *)&P->root;
        EVNODE_784 **bp = &P->begin;

        *bp = r;
    }
#undef P
}

/* fn_1_1DC70 <- m784DLL:fn_1_17944 (98%) */
void fn_1_1DC70(FNSET_784 *s, FNNODE_784 *volatile n)
{
    if (n->left != 0) {
        FNNODE_784 *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE_784 *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DC70(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DC70(s, (c)->right);      }      fn_1_1FF50(fn_1_1DACC(s), &(c)->key);      fn_1_1FF28(fn_1_1DAC4((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DC70(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DC70(s, (c)->right);      }      fn_1_1FF50(fn_1_1DACC(s), &(c)->key);      fn_1_1FF28(fn_1_1DAC4((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_1DACC(s);      fn_1_1DAC4((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      if ((a)->right != 0) {          FNNODE_784 *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DC70(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DC70(s, (c)->right);      }      fn_1_1FF50(fn_1_1DACC(s), &(c)->key);      fn_1_1FF28(fn_1_1DAC4((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DC70(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DC70(s, (c)->right);      }      fn_1_1FF50(fn_1_1DACC(s), &(c)->key);      fn_1_1FF28(fn_1_1DAC4((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_1DACC(s);      fn_1_1DAC4((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      fn_1_1FF18(s);      fn_1_1FF14(&s->root);      fn_1_186F0(a);
    }
    if (n->right != 0) {
        FNNODE_784 *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE_784 *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DC70(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DC70(s, (c)->right);      }      fn_1_1FF50(fn_1_1DACC(s), &(c)->key);      fn_1_1FF28(fn_1_1DAC4((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DC70(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DC70(s, (c)->right);      }      fn_1_1FF50(fn_1_1DACC(s), &(c)->key);      fn_1_1FF28(fn_1_1DAC4((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_1DACC(s);      fn_1_1DAC4((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      if ((a)->right != 0) {          FNNODE_784 *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DC70(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DC70(s, (c)->right);      }      fn_1_1FF50(fn_1_1DACC(s), &(c)->key);      fn_1_1FF28(fn_1_1DAC4((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DC70(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DC70(s, (c)->right);      }      fn_1_1FF50(fn_1_1DACC(s), &(c)->key);      fn_1_1FF28(fn_1_1DAC4((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_1DACC(s);      fn_1_1DAC4((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      fn_1_1FF18(s);      fn_1_1FF14(&s->root);      fn_1_186F0(a);
    }
    (void)n;
    fn_1_186F0(n);
}

#pragma dont_inline off
/* fn_1_1E0D0 <- m737DLL:fn_1_1DF84 (91%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E0D0 {
extern "C" const bool lbl_1_data_1120;
extern "C" const bool lbl_1_data_1121;
extern "C" __ptr_set::node *fn_1_1E578(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_1E0D0(__ptr_set *self, const u32 &value)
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
        p = fn_1_1E578(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1120);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1121);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline on
/* fn_1_1E20C <- m737DLL:fn_1_1E0C0 (94%) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1E20C {
extern "C" __ptr_set::node *fn_1_1E6C4(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_1E20C(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_1E6C4(self, other.root());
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

/* fn_1_1E310 <- m737DLL:fn_1_1E1C4 (100%) */
void fn_1_1E310(FNSET_737 *s, u8 *a, u8 *b)
{
    s->size = 0;
    s->root = NULL;
    *(u8 *)&s->begin = *a;
    {
        FNNODE_737 *r = (FNNODE_737 *)&s->root;
        FNNODE_737 **bp = &s->begin;

        *bp = r;
    }
}

#pragma dont_inline off
/* fn_1_1E350 <- m781DLL:fn_1_180D0 (90%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E350 {
extern "C" __iterator fn_1_1E350(__ptr_set *self, const u32 &key)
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
/* fn_1_1E438 <- m737DLL:fn_1_1E2EC (89%) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1E438 {
extern "C" char lbl_1_data_1139[];
extern "C" void fn_1_17C70(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1153[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1FFA8(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_1139> __map_lbl_1_data_1139;
extern "C" __map_lbl_1_data_1139::node *fn_1_1E438(__map_lbl_1_data_1139 *self, __map_lbl_1_data_1139::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1153);
    }
    __map_lbl_1_data_1139::node *added = self->node_alloc().allocate(1);
    fn_1_1FFA8(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_17C70(added, self->root());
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

/* fn_1_1E578 <- m737DLL:fn_1_1E42C (87%) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1E578 {
extern "C" char lbl_1_data_1139[];
extern "C" void fn_1_17C70(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1153[];
typedef __tree<u32, less<u32>, lbl_1_data_1139> __set_lbl_1_data_1139;
extern "C" __set_lbl_1_data_1139::node *fn_1_1E578(__set_lbl_1_data_1139 *self, __set_lbl_1_data_1139::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1153);
    }
    __set_lbl_1_data_1139::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_17C70(added, self->root());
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
/* fn_1_1E6C4 <- m783DLL:fn_1_1B554 (91%) */
/* Copies a listener set subtree. */
FNNODE_783 *fn_1_1E6C4(FNSET_783 *dst, FNNODE_783 *src)
{
    FNNODE_783 **volatile vc4;
    FNNODE_783 *volatile vc0;
    FNNODE_783 *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M783FUNCTOR **volatile vb0;
    FNNODE_783 *volatile vac;
    FNNODE_783 *volatile va8;
    FNNODE_783 **volatile va4;
    FNNODE_783 *volatile va0;
    FNNODE_783 *volatile v9c;
    FNNODE_783 *volatile v98;
    u32 *volatile v94;
    u32 volatile v90;
    FNNODE_783 *volatile v8c;
    u32 *volatile v88;
    u32 volatile v84;
    M783FUNCTOR **volatile v80;
    M783FUNCTOR **volatile v7c;
    FNNODE_783 *volatile v78;
    FNNODE_783 **volatile v74;
    FNNODE_783 *volatile v70;
    FNNODE_783 *volatile v6c;
    FNNODE_783 *volatile v68;
    u32 *volatile v64;
    u32 volatile v60;
    FNNODE_783 *volatile v5c;
    u32 *volatile v58;
    u32 volatile v54;
    M783FUNCTOR **volatile v50;
    M783FUNCTOR **volatile v4c;
    FNNODE_783 *volatile v48;
    FNNODE_783 **volatile v44;
    FNNODE_783 **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M783FUNCTOR ***volatile v30;
    FNNODE_783 *volatile v2c;
    FNNODE_783 **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M783FUNCTOR ***volatile v18;
    FNNODE_783 *volatile v14;
    M783FUNCTOR **volatile v10;
    u8 volatile v0c;
    u8 volatile v0b;
    u8 volatile v0a;
    u8 volatile v09;
    u8 volatile v08;
    FNNODE_783 *top;
    FNNODE_783 *s2a;
    FNNODE_783 *s2b;
    FNNODE_783 *p2a;
    FNNODE_783 *p2b;
    FNNODE_783 *c3a;
    FNNODE_783 *c3b;
    FNNODE_783 *c3c;
    FNNODE_783 *c3d;
    FNNODE_783 *ls1;
    FNNODE_783 *ls2;
    FNNODE_783 *ls3;
    FNNODE_783 *ls4;

    v44 = &dst->root;
    vc4 = v44;
    vbc = fn_1_185F0(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_1139);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_185F0(0x10);
        if (v9c == 0) {
            fn_1_2114C(lbl_1_data_1139);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_200B8(fn_1_1DAC4(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_1E6C4(dst, ls1->left);
                fn_1_1EE3C(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_1E6C4(dst, ls1->right);
                fn_1_1EE3C(&c3a->right->parent, (u32)c3a);
            }
            fn_1_20084(fn_1_1DACC(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1EDE0((M783TNODE *)c3a, fn_1_1EE0C((M783TNODE *)ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_200B8(fn_1_1DAC4(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_1E6C4(dst, ls2->left);
                fn_1_1EE3C(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_1E6C4(dst, ls2->right);
                fn_1_1EE3C(&c3b->right->parent, (u32)c3b);
            }
            fn_1_20084(fn_1_1DACC(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1EDE0((M783TNODE *)c3b, fn_1_1EE0C((M783TNODE *)ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1DACC(dst);
        if ((v80 = (M783FUNCTOR **)fn_1_21144(4, (s32)v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M783FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1EE0C((M783TNODE *)s2a);
        v2c = v78 = p2a;
        fn_1_1EDB4(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_185F0(0x10);
        if (v6c == 0) {
            fn_1_2114C(lbl_1_data_1139);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_200B8(fn_1_1DAC4(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_1E6C4(dst, ls3->left);
                fn_1_1EE3C(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_1E6C4(dst, ls3->right);
                fn_1_1EE3C(&c3c->right->parent, (u32)c3c);
            }
            fn_1_20084(fn_1_1DACC(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1EDE0((M783TNODE *)c3c, fn_1_1EE0C((M783TNODE *)ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_200B8(fn_1_1DAC4(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_1E6C4(dst, ls4->left);
                fn_1_1EE3C(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_1E6C4(dst, ls4->right);
                fn_1_1EE3C(&c3d->right->parent, (u32)c3d);
            }
            fn_1_20084(fn_1_1DACC(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1EDE0((M783TNODE *)c3d, fn_1_1EE0C((M783TNODE *)ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1DACC(dst);
        if ((v50 = (M783FUNCTOR **)fn_1_21144(4, (s32)v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M783FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1EE0C((M783TNODE *)s2b);
        v14 = v48 = p2b;
        fn_1_1EDB4(&v48->parent, v0a != 0);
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

#pragma dont_inline on
/* fn_1_1EDB4 <- m783DLL:fn_1_1BC44 (100%) */
/* Same on a bare parent word. */
void fn_1_1EDB4(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

/* fn_1_1EDE0 <- m783DLL:fn_1_1BC70 (100%) */
/* Set or clear the colour bit of a node. */
void fn_1_1EDE0(M783TNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

/* fn_1_1EE0C <- m783DLL:fn_1_1BC9C (100%) */
/* Node colour: is it red? */
u8 fn_1_1EE0C(M783TNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

/* fn_1_1EE3C <- m783DLL:fn_1_1BCCC (100%) */
void fn_1_1EE3C(u32 *obj, u32 val)
{
    *obj = val | (*obj & 1);
}

/* fn_1_1EE50 <- m725DLL:fn_1_22384 (96%) */
/* Set erase(iterator). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1EE50 {
extern "C" void fn_1_1EF8C(__node_base *removed, __node_base *root);
extern "C" void fn_1_1EE50(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1EF8C(victim, self->root());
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
/* fn_1_1EF8C <- m725DLL:fn_1_224C0 (77%) */
/* fn_1_1EF8C <- m781DLL:fn_1_18D0C (77%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1EF8C {
extern "C" void fn_1_1EF8C(__node_base *removed, __node_base *root)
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
/* fn_1_1FD6C <- m737DLL:fn_1_1FC20 (100%) */
EVPAIR_737 *fn_1_1FD6C(EVPAIR_737 *out, s32 key, FNSET_737 *set)
{
    EVPAIR_737 *self = out;
    FNSET_737 *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1E20C(dst, set);
    return self;
}

#pragma dont_inline off
/* fn_1_1FDC4 <- m784DLL:fn_1_19A98 (100%) */
void *fn_1_1FDC4(void *sv, s16 del)
{
#define S ((FNSET_784 *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE_784 **p = FnRoot(S);

            if (*p != 0) {
                FNNODE_784 **q = FnRoot(S);

                fn_1_1DC70(S, *q);
            }
        }
        if (del > 0) {
            fn_1_186F0(S);
        }
    }
    return S;
#undef S
}

#pragma dont_inline reset
/* fn_1_1FE48 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_1FE48(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_24 = NULL;
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_1FEA4 <- m784DLL:fn_1_19B78 (100%) */
/* Functor base dtor: restores the base vtable. */
void *fn_1_1FEA4(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_1110;
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_1FEFC <- m737DLL:fn_1_1FD58 (100%) */
f32 fn_1_1FEFC(f32 x)
{
    return lbl_1_rodata_D50 * x;
}

/* fn_1_1FF14 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_1FF14(void *p)
{
}

/* fn_1_1FF18 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_1FF18(void *p)
{
}

/* fn_1_1FF1C <- m784DLL:fn_1_19BF0 (100%) */
void *fn_1_1FF1C(void *p)
{
    return p;
}

/* fn_1_1FF20 <- m784DLL:fn_1_19BF4 (100%) */
void fn_1_1FF20(void *p)
{
}

/* fn_1_1FF24 <- m784DLL:fn_1_19BF8 (100%) */
void fn_1_1FF24(void *p)
{
}

/* fn_1_1FF28 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_1FF28(void *alloc, void *p, s32 n)
{
    fn_1_186F0(p);
}

/* fn_1_1FF50 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_1FF50(void *alloc, void *p)
{
}

/* fn_1_1FF54 <- m784DLL:fn_1_19C28 (100%) */
void fn_1_1FF54(void *alloc, void *p, s32 n)
{
    fn_1_186F0(p);
}

/* fn_1_1FF7C <- m784DLL:fn_1_19C50 (100%) */
void fn_1_1FF7C(void *alloc, void *elem)
{
    fn_1_1BFE8(elem, -1);
}

/* fn_1_1FFA8 <- m737DLL:fn_1_1FE04 (100%) */
void fn_1_1FFA8(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR_737 *p = dst;

    if (p != 0) {
        p = fn_1_1FFFC(p, srcv);
    }
}

/* fn_1_1FFFC <- m784DLL:fn_1_19CD0 (100%) */
EVPAIR_784 *fn_1_1FFFC(EVPAIR_784 *dst, EVPAIR_784 *src)
{
    dst->key = src->key;
    fn_1_20048(&dst->set, &src->set);
    return dst;
}

/* fn_1_20048 <- m784DLL:fn_1_19D1C (100%) */
FNSET_784 *fn_1_20048(FNSET_784 *dst, FNSET_784 *src)
{
    fn_1_1E20C(dst, src);
    return dst;
}

/* fn_1_20084 <- m783DLL:fn_1_1CF14 (100%) */
/* Construct a copy of *src at dst (placement new). */
void fn_1_20084(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

/* fn_1_200B8 <- m783DLL:fn_1_1CF48 (100%) */
/* Allocator for 16 byte elements. */
void *fn_1_200B8(void *alloc, u32 n, void *hint)
{
    void *p = fn_1_185F0(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1139);
        fn_800F6464();
    }
    return p;
}

/* fn_1_2011C <- m784DLL:fn_1_19DF0 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_2011C(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_201A8(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_186F0(d);
        }
        if (del > 0) {
            fn_1_186F0(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* fn_1_201A8 <- m784DLL:fn_1_19E7C (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_201A8 {
extern "C" void fn_1_201A8(__vector<__words<4> > *self)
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

/* fn_1_20204 <- m783DLL:fn_1_1D094 (92%) */
/* vector<M783QENT> range construction: allocate and copy [first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_20204 {
extern "C" char lbl_1_data_1124[];
extern "C" char lbl_1_data_1139[];
extern "C" void fn_1_20204(__vector<EventEntry, lbl_1_data_1139> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_1124);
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

/* fn_1_20384 <- m783DLL:fn_1_1D214 (90%) */
/* vector<M783QENT>::insert(pos, n, value) from the MSL headers. */
#pragma cplusplus on
namespace std {
namespace __fn_1_20384 {
extern "C" char lbl_1_data_1139[];
extern "C" char lbl_1_data_116E[];
extern "C" void fn_1_20384(__vector<EventEntry, lbl_1_data_1139> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_116E);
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
            __vector<EventEntry, lbl_1_data_1139> temporary(self->allocator_ref());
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
/* fn_1_20A88 <- m737DLL:fn_1_208E4 (95%) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_20A88 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_20DAC(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_20A88(__queue *self)
{
    fn_1_20DAC(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_20B0C <- m783DLL:fn_1_1D99C (100%) */
void fn_1_20B0C(M783PQ *qv, M783QENT *volatile ent)
{
    M783QENT **pd = &qv->data;
    M783QENT *end = *pd + qv->count;
    u8 c;
    u8 *pc;
    M783QENT **pd2;
    M783QENT *last;
    M783QENT **pd3;
    M783QENT *first;

    fn_1_20384(qv, end, 1, ent);
    c = qv->cmp;
    pc = &c;
    pd2 = &qv->data;
    last = *pd2 + qv->count;
    pd3 = &qv->data;
    first = *pd3;
    fn_1_20C84(first, last, pc);
}

/* fn_1_20BA0 <- m783DLL:fn_1_1DA30 (95%) */
/* Event queue construction from another queue: copy the range, then make_heap. */
void *fn_1_20BA0(M783PQ *v, u8 *volatile cmp, M783PQ *src)
{
    M783PQ *self2;
    M784QENT **pd;
    M784QENT **pd2;
    M784QENT **pd3;
    M784QENT **pd4;
    M783PQ *self;
    M783PQ *srcp;
    u8 *pc1;
    M784QENT *last;
    M784QENT *first;
    u8 *pc2;
    M784QENT *mlast;
    M784QENT *mfirst;
    M783PQ *volatile src2;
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
    fn_1_20204(self2, (M783QENT *)first, (M783QENT *)last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_20ED0((M783QENT *)mfirst, (M783QENT *)mlast, pc2);
    return v;
}

#pragma dont_inline off
/* fn_1_20C84 <- m783DLL:fn_1_1DB14 (99%) */
/* push_heap: sifts the last element up. */
#pragma cplusplus on
namespace std {
namespace __fn_1_20C84 {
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
extern "C" void fn_1_20C84(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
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

/* fn_1_20DAC <- m783DLL:fn_1_1DC3C (100%) */
/* pop_heap. */
void fn_1_20DAC(M783QENT *first, M783QENT *last, u8 *cmp)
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
            fn_1_21058(first, n, 0, &t2, pc);
        }
    }
}

/* fn_1_20ED0 <- m783DLL:fn_1_1DD60 (94%) */
/* make_heap. */
#pragma dont_inline off
/* Sift-down call with the comparator copy. */
static inline void M752HeapAdjust(M783QENT *first, s32 len, s32 hole, M783QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_21058(first, len, hole, val, pc);
}

void fn_1_20ED0(M783QENT *first, M783QENT *last, u8 *cmp)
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
                M752HeapAdjust(first, n, child, &tmp, *cmp);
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

/* fn_1_21058 <- m783DLL:fn_1_1DEE8 (99%) */
/* adjust_heap (sift down), the comparator is unused. */
static u8 QEntGt_783(M783QENT *a, M783QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
void fn_1_21058(M783QENT *first, s32 len, s32 hole, M783QENT *val, u8 *cmp)
{
    M783QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M783QENT *cp;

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

#pragma dont_inline on
/* fn_1_21144 <- m783DLL:fn_1_1DFD4 (100%) */
s32 fn_1_21144(s32 a, s32 b)
{
    return b;
}

/* fn_1_2114C <- m783DLL:fn_1_1DFDC (100%) */
/* Error path: prints a message and aborts. */
void fn_1_2114C(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

/* fn_1_21188 <- m783DLL:fn_1_1E018 (100%) */
/* Base object ctor: list node, vtable data_14B0, type key, registers in the registry (bss_2C). */
M783OBJ *fn_1_21188(M783OBJ *thisP, s32 volatile type)
{
    M783OBJ *base = thisP;
    M783REG *tmp;
    M783REG *reg;

    fn_1_23828((void **)base);
    thisP->vtbl = (void **)lbl_1_data_1190;
    thisP->type = type;
    tmp = (M783REG *)lbl_1_bss_18;
    reg = tmp;
    fn_1_2160C(reg, thisP);
    return thisP;
}

#pragma dont_inline off
/* fn_1_2120C <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_2120C(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_23834((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_186F0(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_21264 <- m783DLL:fn_1_1E0F4 (100%) */

void *fn_1_21264(void *obj, s16 del)
{
#define thisP ((M783OBJ *)obj)
    if (thisP != 0) {
        thisP->vtbl = (void **)lbl_1_data_1190;
        if (thisP != 0) {
            fn_1_23834((LNODE_783 *)thisP, 0);
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}
#undef thisP

/* fn_1_212D0 <- m701DLL:fn_1_1B618 (100%) */
/* Registry singleton (bss_64): type -> list head, type -> pre hook, type -> post hook. */
M701REG *fn_1_212D0(M701REG *thisP)
{
    M701REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_18 = thisP;
    self = thisP;
    fn_1_22AC4((SPRCACHE *)&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_230C4((SPRCACHE *)pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_230C4((SPRCACHE *)post, &postCmp[0], &postCmp[1]);
    return thisP;
}

#pragma dont_inline off
/* fn_1_2135C <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_2135C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_22B04(m, *q);
            }
        }
        if (del > 0) {
            fn_1_186F0(m);
        }
    }
    return m;
}

/* fn_1_213E0 <- m782DLL:fn_1_193E4 (95%) */
/* Registry dtor: delete every object of every key list, then the three maps. */
#pragma cplusplus on
namespace std {
namespace __fn_1_213E0 {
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
extern "C" GameObjectManager *lbl_1_bss_18;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_18;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_1D244(const __node_base *&position);
extern "C" void fn_1_23834(Node *self, s16 mode);
extern "C" void fn_1_22B04(__hook_map *self, void *node);
extern "C" void fn_1_22504(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_213E0(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_1D244(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_23834(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_22B04(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_22B04(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_22504(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_18 = 0;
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
/* fn_1_2160C <- m782DLL:fn_1_19610 (98%) */
/* Register an object in the list of its key (creating the list on first use). */
void fn_1_2160C(M782REG *reg, M782OBJ *obj)
{
    LNODE *nl;
    REGINS *pr;
    LNODE *s;
    REGPAIR_737 *pp;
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
    fn_1_22080((SPRNODE_781 **)&tmp, (SPRCACHE_781 *)&reg->objs, (s32 *)&k);
    it = tmp;
    e0 = (REGNODE *)&reg->objs.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        s32 volatile k2;
        LNODE *volatile nl2;
        REGINS res;
        REGPAIR_737 pair;

        nl = fn_1_185F0(8);
        if (nl != 0) {
            s = nl;
            fn_1_23828((M782LNODE *)s);
            s2 = s;
            nl = s2;
        }
        nl2 = nl;
        k2t = obj->key;
        k2 = k2t;
        pair.key = k2;
        pair.val = nl2;
        fn_1_22970((REGINS *)&res, (REGMAP_737 *)((REGMAP *)&reg->objs), (REGPAIR_737 *)&pair);
        pr = &res;
        it = pr->it;
    }
    pp = &it->pair;
    list = pp->val;
    (void)obj; /* MATCH HACK */
    fn_1_238EC((M782LNODE *)((LNODE *)obj), (M782LNODE *)list);
}

/* fn_1_216F4 <- m783DLL:fn_1_1E584 (91%) */
/* Registry list callback: calls slot 3 of the object's vtable. */
#pragma dont_inline off

#pragma cplusplus on
extern "C" void fn_1_216F4(void *volatile obj)
{
    ((M752ObjV *)obj)->update();
}
#pragma cplusplus off

#pragma dont_inline on

/* fn_1_21728 <- m783DLL:fn_1_1E5B8 (77%) */
/* Runs the pre hook of an object type, then the per-object callback over its list, then the post hook. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_21728 {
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
extern "C" __iterator fn_1_223F8(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_2218C(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_223F8(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_2218C(this, key).second; }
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
extern "C" s32 fn_1_21CE0(s32 category);
extern "C" void fn_1_216F4(GameObject *object);
extern "C" void fn_1_2356C(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_21728(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_21CE0(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_2356C(entry.second, fn_1_216F4);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* Per frame: call (reg->*lbl_1_data_11A0.mfn)(&node->pair) for every key of the type map. */
#pragma cplusplus on
typedef void (M752Cls::*M752PMFARG)(void *);
extern "C" void fn_1_21894(void)
{
    M737BOUND b3;
    M737BOUND b2;
    M737BOUND b;
    M737PTMF m3;
    M737PTMF m1;
    M737PTMF m2;
    REGNODE_737 *volatile it;
    REGNODE_737 *volatile it0;
    REGNODE_737 *volatile end;
    REGNODE_737 *volatile end0;
    M737REG *volatile t1;
    M737REG *volatile t2;
    M737PTMF *volatile pm3;
    M737BOUND *volatile pb0;
    M737BOUND *volatile pb1;
    REGNODE_737 *volatile e0;
    REGNODE_737 *volatile *volatile pe1;
    REGNODE_737 *volatile *volatile pi1;
    REGPAIR_737 *volatile pp0;
    M737REG *reg;
    M737BOUND *pb;
    M737BOUND *pb2;
    REGNODE_737 *volatile *pe;
    REGNODE_737 *volatile *pe2;
    REGNODE_737 **pbeg;
    REGNODE_737 *volatile *pi;
    REGNODE_737 *volatile *pi2;
    M737REG *ra;
    M737REG *rb;
    REGPAIR_737 *pp;
    M737REG *rc;
    void *o;
    REGNODE_737 *e1;
    REGNODE_737 *b0;

    t1 = (M737REG *)lbl_1_bss_18;
    t2 = t1;
    reg = t2;
    m1 = *(M737PTMF *)&lbl_1_data_11A0;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rc = reg;
    *(M737PTMF *)&b.mfn = m3;
    pb0 = &b;
    pb = pb0;
    b.obj = rc;
    pb1 = &b;
    pb2 = &b;
    b2 = *pb2;
    ra = reg;
    e0 = (REGNODE_737 *)&ra->types.root;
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
        (((M752Cls *)o)->*(*(M752PMFARG *)&b2.mfn))(pp);
        fn_1_1D244((REGNODE_737 **)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset

/* fn_1_21A44 <- m782DLL:fn_1_19A48 (86%) */
/* Set (or clear, with fn == 0) the pre callback of a key. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_21A44 {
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
extern "C" __iterator fn_1_223F8(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_2218C(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_222B4(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_22F70(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_22F70(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_223F8(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_2218C(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_18;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_18;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_21A44(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_222B4(&manager->preUpdate, category);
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

/* fn_1_21B4C <- m782DLL:fn_1_19B50 (86%) */
/* Same for the post callback. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_21B4C {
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
extern "C" __iterator fn_1_223F8(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_2218C(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_222B4(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_22F70(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_22F70(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_223F8(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_2218C(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_18;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_18;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_21B4C(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_222B4(&manager->postUpdate, category);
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

/* fn_1_21C54 <- m784DLL:fn_1_1B928 (99%) */
/* The list head of a type, or NULL. */
LNODE *fn_1_21C54(s32 key)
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

    a = lbl_1_bss_18;
    b = a;
    reg = b;
    fn_1_22080((SPRNODE_781 * *)(&tmp), (SPRCACHE_781 *)((struct M782RMap_s *)reg), &key);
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

/* fn_1_21CE0 <- m781DLL:fn_1_1BA48 (92%) */
/* Number of live objects of a type. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_21CE0 {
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
extern "C" __iterator fn_1_22080(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_22080(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_18;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_18;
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
extern "C" s32 fn_1_21CE0(s32 category)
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

/* fn_1_21DD4 <- m782DLL:fn_1_19DD8 (90%) */
/* Collect the objects registered under a key into a vector. */
void fn_1_21DD4(s32 key, M782VEC *vec)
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

    vec->count = 0;
    keyc = key;
    tmp = lbl_1_bss_18;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_22080((SPRNODE_781 * *)(&found), (SPRCACHE_781 *)(&reg->types), &keyc);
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
            pd = &vec->data;
            pos = *pd + vec->count;
            fn_1_12CC((M784INTVEC *)vec, pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}

#pragma dont_inline off
/* fn_1_21F04 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP_784 *fn_1_21F04(REGMAP_784 *m, s16 del)
{
    if (m != 0) {
        REGNODE_784 **p = RegRoot(m);

        if (*p != 0) {
            REGNODE_784 **q = RegRoot(m);

            fn_1_22B04(m, *q);
        }
        if (del > 0) {
            fn_1_186F0(m);
        }
    }
    return m;
}

/* fn_1_21F80 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_21F80(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_22504(m, *q);
            }
        }
        if (del > 0) {
            fn_1_186F0(m);
        }
    }
    return m;
}

/* fn_1_22004 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP_784 *fn_1_22004(REGMAP_784 *m, s16 del)
{
    if (m != 0) {
        REGNODE_784 **p = RegRoot(m);

        if (*p != 0) {
            REGNODE_784 **q = RegRoot(m);

            fn_1_22504(m, *q);
        }
        if (del > 0) {
            fn_1_186F0(m);
        }
    }
    return m;
}

/* fn_1_22080 <- m781DLL:fn_1_104D4 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_22080 {
extern "C" __iterator fn_1_22080(__int_map *self, const s32 &key)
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

/* fn_1_2218C <- m782DLL:fn_1_1A190 (89%) */
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_2218C {
extern "C" __int_map::node *fn_1_2326C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_2218C(__int_map *self, const s32 &key)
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
        return fn_1_2326C(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_222B4 <- m782DLL:fn_1_1A2B8 (76%) */
/* map::erase(key): true if it was there. */
typedef struct M751RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

u8 fn_1_222B4(RMAP *m, s32 *key)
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
    fn_1_233D4((FNSET_716 *)m, (FNNODE_716 * *)(&pit->n));
    return 1;
}

/* fn_1_223F8 <- m781DLL:fn_1_104D4 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_223F8 {
extern "C" __iterator fn_1_223F8(__int_map *self, const s32 &key)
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
/* fn_1_22504 <- m784DLL:fn_1_17944 (98%) */
void fn_1_22504(FNSET_784 *s, FNNODE_784 *volatile n)
{
    if (n->left != 0) {
        FNNODE_784 *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE_784 *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_22504(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22504(s, (c)->right);      }      fn_1_236EC(fn_1_2296C(s), &(c)->key);      fn_1_236C4(fn_1_22964((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_22504(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22504(s, (c)->right);      }      fn_1_236EC(fn_1_2296C(s), &(c)->key);      fn_1_236C4(fn_1_22964((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_2296C(s);      fn_1_22964((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      if ((a)->right != 0) {          FNNODE_784 *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_22504(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22504(s, (c)->right);      }      fn_1_236EC(fn_1_2296C(s), &(c)->key);      fn_1_236C4(fn_1_22964((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_22504(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22504(s, (c)->right);      }      fn_1_236EC(fn_1_2296C(s), &(c)->key);      fn_1_236C4(fn_1_22964((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_2296C(s);      fn_1_22964((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      fn_1_236B8(s);      fn_1_236B4(&s->root);      fn_1_186F0(a);
    }
    if (n->right != 0) {
        FNNODE_784 *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE_784 *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_22504(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22504(s, (c)->right);      }      fn_1_236EC(fn_1_2296C(s), &(c)->key);      fn_1_236C4(fn_1_22964((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_22504(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22504(s, (c)->right);      }      fn_1_236EC(fn_1_2296C(s), &(c)->key);      fn_1_236C4(fn_1_22964((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_2296C(s);      fn_1_22964((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      if ((a)->right != 0) {          FNNODE_784 *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_22504(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22504(s, (c)->right);      }      fn_1_236EC(fn_1_2296C(s), &(c)->key);      fn_1_236C4(fn_1_22964((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_22504(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22504(s, (c)->right);      }      fn_1_236EC(fn_1_2296C(s), &(c)->key);      fn_1_236C4(fn_1_22964((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_2296C(s);      fn_1_22964((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      fn_1_236B8(s);      fn_1_236B4(&s->root);      fn_1_186F0(a);
    }
    (void)n;
    fn_1_186F0(n);
}

/* fn_1_22964 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_22964(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_2296C <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_2296C(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_22970 <- m737DLL:fn_1_23A9C (93%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_22970 {
extern "C" const bool lbl_1_data_11AE;
extern "C" const bool lbl_1_data_11AF;
extern "C" __int_map::node *fn_1_23104(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_22970(__int_map *self, const __int_pair &value)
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
        p = fn_1_23104(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_11AE);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_11AF);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma dont_inline reset
/* fn_1_22AC4 <- m701DLL:fn_1_1CE0C (100%) */
#define fn_1_1CE4C fn_1_1C84C
#define fn_1_1D2B4 fn_1_1CCB4
#define fn_1_1DA60 fn_1_1DA34
#define fn_1_1D2AC fn_1_1CCAC
#define fn_1_1DA38 fn_1_1DA0C
#define fn_1_1DA08 fn_1_1DA00
#define fn_1_1DA04 fn_1_1D9FC
#define PAIRF pair
#define NODE SPRNODE
void fn_1_22AC4(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
#undef fn_1_1CE4C
#undef fn_1_1D2B4
#undef fn_1_1DA60
#undef fn_1_1D2AC
#undef fn_1_1DA38
#undef fn_1_1DA08
#undef fn_1_1DA04
#undef PAIRF
#undef NODE

#pragma dont_inline on
/* fn_1_22B04 <- m784DLL:fn_1_17944 (98%) */
void fn_1_22B04(FNSET_784 *s, FNNODE_784 *volatile n)
{
    if (n->left != 0) {
        FNNODE_784 *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE_784 *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_22B04(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22B04(s, (c)->right);      }      fn_1_23718(fn_1_22F6C(s), &(c)->key);      fn_1_236F0(fn_1_22F64((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_22B04(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22B04(s, (c)->right);      }      fn_1_23718(fn_1_22F6C(s), &(c)->key);      fn_1_236F0(fn_1_22F64((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_22F6C(s);      fn_1_22F64((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      if ((a)->right != 0) {          FNNODE_784 *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_22B04(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22B04(s, (c)->right);      }      fn_1_23718(fn_1_22F6C(s), &(c)->key);      fn_1_236F0(fn_1_22F64((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_22B04(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22B04(s, (c)->right);      }      fn_1_23718(fn_1_22F6C(s), &(c)->key);      fn_1_236F0(fn_1_22F64((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_22F6C(s);      fn_1_22F64((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      fn_1_236C0(s);      fn_1_236BC(&s->root);      fn_1_186F0(a);
    }
    if (n->right != 0) {
        FNNODE_784 *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE_784 *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_22B04(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22B04(s, (c)->right);      }      fn_1_23718(fn_1_22F6C(s), &(c)->key);      fn_1_236F0(fn_1_22F64((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_22B04(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22B04(s, (c)->right);      }      fn_1_23718(fn_1_22F6C(s), &(c)->key);      fn_1_236F0(fn_1_22F64((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_22F6C(s);      fn_1_22F64((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      if ((a)->right != 0) {          FNNODE_784 *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE_784 *c = (b)->left;          if ((c)->left != 0) {          fn_1_22B04(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22B04(s, (c)->right);      }      fn_1_23718(fn_1_22F6C(s), &(c)->key);      fn_1_236F0(fn_1_22F64((void *)((FNSET_784 *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE_784 *c = (b)->right;          if ((c)->left != 0) {          fn_1_22B04(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22B04(s, (c)->right);      }      fn_1_23718(fn_1_22F6C(s), &(c)->key);      fn_1_236F0(fn_1_22F64((void *)((FNSET_784 *)s)), (c), 1);      }      fn_1_22F6C(s);      fn_1_22F64((void *)((FNSET_784 *)s));      fn_1_186F0(b);      }      fn_1_236C0(s);      fn_1_236BC(&s->root);      fn_1_186F0(a);
    }
    (void)n;
    fn_1_186F0(n);
}

/* fn_1_22F64 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_22F64(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_22F6C <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_22F6C(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_22F70 <- m737DLL:fn_1_23A9C (93%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_22F70 {
extern "C" const bool lbl_1_data_11AC;
extern "C" const bool lbl_1_data_11AD;
extern "C" __int_map::node *fn_1_2326C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_22F70(__int_map *self, const __int_pair &value)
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
        p = fn_1_2326C(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_11AC);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_11AD);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
/* fn_1_230C4 <- m701DLL:fn_1_1D40C (100%) */
void fn_1_230C4(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
/* fn_1_23104 <- m737DLL:fn_1_23D98 (99%) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_23104 {
extern "C" char lbl_1_data_11CD[];
extern "C" void fn_1_17C70(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_11E7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_11CD> __map_lbl_1_data_11CD;
extern "C" __map_lbl_1_data_11CD::node *fn_1_23104(__map_lbl_1_data_11CD *self, __map_lbl_1_data_11CD::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_11E7);
    }
    __map_lbl_1_data_11CD::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_17C70(added, self->root());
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

/* fn_1_2326C <- m737DLL:fn_1_23D98 (99%) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_2326C {
extern "C" char lbl_1_data_11CD[];
extern "C" void fn_1_17C70(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_11E7[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_11CD> __map_lbl_1_data_11CD;
extern "C" __map_lbl_1_data_11CD::node *fn_1_2326C(__map_lbl_1_data_11CD *self, __map_lbl_1_data_11CD::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_11E7);
    }
    __map_lbl_1_data_11CD::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_17C70(added, self->root());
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

/* fn_1_233D4 <- m725DLL:fn_1_26908 (96%) */
/* Set erase(iterator). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_233D4 {
extern "C" void fn_1_1EF8C(__node_base *removed, __node_base *root);
extern "C" void fn_1_233D4(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1EF8C(victim, self->root());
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
#pragma dont_inline on
/* fn_1_23510 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_23510(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset


#pragma dont_inline off
/* fn_1_2356C <- m782DLL:fn_1_1B570 (100%) */
/* for_each over a circular list that tolerates the callback unlinking/relinking nodes: the nodes are
 * moved to a temporary list and put back one by one before f is called on them. */
void fn_1_2356C(M782LNODE *head, void (*f)(void *))
{
    if (!LEmpty(head)) {
        M782LNODE tmp;
        M782LNODE *t = &tmp;

        fn_1_23828(t);
        fn_1_2391C(head, &tmp);
        while (!LEmpty(&tmp)) {
            M782LNODE *a = tmp.next;
            M782LNODE *b = a;
            M782LNODE *n = b;

            fn_1_23898(n);
            fn_1_238EC(n, head);
            f(n);
        }
        fn_1_23834(&tmp, 0);
    }
}

/* fn_1_2365C <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_2365C(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_23834((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_186F0(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_236B4 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_236B4(void *p)
{
}

/* fn_1_236B8 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_236B8(void *p)
{
}

/* fn_1_236BC <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_236BC(void *p)
{
}

/* fn_1_236C0 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_236C0(void *p)
{
}

/* fn_1_236C4 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_236C4(void *alloc, void *p, s32 n)
{
    fn_1_186F0(p);
}

/* fn_1_236EC <- m784DLL:fn_1_19C24 (100%) */
void fn_1_236EC(void *alloc, void *p)
{
}

/* fn_1_236F0 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_236F0(void *alloc, void *p, s32 n)
{
    fn_1_186F0(p);
}

/* fn_1_23718 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_23718(void *alloc, void *p)
{
}

#pragma dont_inline reset
/* fn_1_2371C <- m751DLL:fn_1_25D08 (100%) */
void *fn_1_2371C(M751HOOK *thisP)
{

    fn_1_25258((M751MODELREC *)thisP, fn_1_237E4);
    thisP->vtbl = lbl_1_data_1208;
    fn_1_25B60((M751MODELREC *)thisP, thisP);
    return thisP;
}

#pragma dont_inline off
/* fn_1_23770 <- m784DLL:fn_1_1D444 (100%) */
void *fn_1_23770(M784HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1208;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_255D8((M784MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_237E4 <- m777DLL:fn_1_1ABA8 (93%) */
/* Draw hook: forwards to the owner stored in the model's hook data. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_237E4 {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_237E4(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_23828 <- m782DLL:fn_1_1B720 (100%) */
/* List head ctor: empty circular list. */
void fn_1_23828(M782LNODE *n)
{
    n->next = n;
    n->prev = n;
}

#pragma dont_inline off
/* fn_1_23834 <- m784DLL:fn_1_1D508 (100%) */
/* Unlink (and optionally delete). */
void *fn_1_23834(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            fn_1_186F0(n);
        }
    }
    return n;
}

#pragma dont_inline on
/* fn_1_23898 <- m782DLL:fn_1_1B790 (100%) */
/* Unlink and reset to a single node list. */
void fn_1_23898(M782LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

#pragma dont_inline off
/* fn_1_238BC <- m784DLL:fn_1_1D590 (100%) */
/* Insert n after pos. */
void fn_1_238BC(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

#pragma dont_inline on
/* fn_1_238EC <- m782DLL:fn_1_1B7E4 (100%) */
/* Insert n before pos. */
void fn_1_238EC(M782LNODE *n, M782LNODE *pos)
{
    M782LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

#pragma dont_inline off
/* fn_1_2391C <- m782DLL:fn_1_1B814 (100%) */
/* Move every node of a in front of b (list::splice). */
void fn_1_2391C(M782LNODE *a, M782LNODE *b)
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

/* fn_1_239A4 <- m784DLL:fn_1_1D678 (100%) */
/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_239A4(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_23A5C(cmp, (LSN *)thisP->next);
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

/* fn_1_23A5C <- m784DLL:fn_1_1D730 (88%) */
LSN * fn_1_23A5C(LSNCMP cmp, LSN *head)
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
    second = fn_1_24104(first);
    first = fn_1_23A5C(cmp, first);
    second = fn_1_23A5C(cmp, second);
    return fn_1_24158(cmp, first, second);
}

#pragma dont_inline on
/* fn_1_24104 <- m784DLL:fn_1_1DDD8 (100%) */
LSN *fn_1_24104(LSN *a)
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

/* fn_1_24158 <- m784DLL:fn_1_1DE2C (100%) */
LSN *fn_1_24158(LSNCMP cmp, LSN *a, LSN *b)
{
    M751OBJ head;
    LSN **tail = (LSN **)&head.node.next;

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
    return (LSN *)head.node.next;
}

#pragma dont_inline reset
/* fn_1_24204 <- m741DLL:fn_1_1DFD0 (99%) */
/* Tells every listener object which camera bit is active and calls its vtable +0xC with it. */
#pragma cplusplus on
namespace std {
namespace __fn_1_24204 {
struct Node {
    Node *link0;
    Node *link4;
};
struct RequestObject : Node {
    virtual ~RequestObject();
    virtual void flagEnabled(s32 request);
    virtual void update();
    u32 flags;
    RequestObject *next() { return static_cast<RequestObject *>(link0); }
};
struct RequestList : Node {
    Node *first_node() { return link0; }
    RequestObject *front() { return static_cast<RequestObject *>(first_node()); }
    Node *end_node() { return this; }
};
extern "C" RequestList lbl_1_bss_104;
extern "C" u32 lbl_1_bss_10C;
extern "C" void fn_1_24204(s32 request)
{
    RequestObject *object = lbl_1_bss_104.front();
    Node *end = lbl_1_bss_104.end_node();
    lbl_1_bss_10C = request;
    for (; object != end; object = object->next()) {
        object->flags |= 1U << request;
        object->flagEnabled(request);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_2429C <- m725DLL:fn_1_276C4 (99%) */
/* True when no listener object still has the current phase bit set (every object finished the phase). */
u8 fn_1_2429C(void)
{
    M741LST *end;
    s32 bit;
    LNODE_741 *tmp;
    LNODE_741 *tmp2;
    M741LST *it;
    M741LST *next;

    tmp = (LNODE_741 *)lbl_1_bss_104[0];
    tmp2 = tmp;
    it = (M741LST *)tmp2;
    end = (M741LST *)lbl_1_bss_104;

    while (it != end) {
        bit = lbl_1_bss_10C;
        if ((it->type & (1 << bit)) != 0) {
            return 0;
        }
        next = (M741LST *)it->node.next;
        it = next;
    }
    return 1;
}

#pragma dont_inline reset
/* fn_1_24328 <- m741DLL:fn_1_1E0F4 (98%) */
/* Per-frame update of every listener object (vtable +0x10). */
#pragma cplusplus on
namespace std {
namespace __fn_1_24328 {
struct Node {
    Node *link0;
    Node *link4;
};
struct RequestObject : Node {
    virtual ~RequestObject();
    virtual void flagEnabled(s32 request);
    virtual void update();
    u32 flags;
    RequestObject *next() { return static_cast<RequestObject *>(link0); }
};
struct RequestList : Node {
    Node *first_node() { return link0; }
    RequestObject *front() { return static_cast<RequestObject *>(first_node()); }
    Node *end_node() { return this; }
};
extern "C" RequestList lbl_1_bss_104;
extern "C" void fn_1_24328(void)
{
    RequestObject *object = lbl_1_bss_104.front();
    Node *end = lbl_1_bss_104.end_node();
    for (; object != end; object = object->next()) {
        object->update();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_24398 <- m725DLL:fn_1_277C0 (96%) */
/* Deletes every listener object, last first, until the list is empty. */
#pragma cplusplus on
class M741LstV {
public:
    LNODE_741 node;
    virtual ~M741LstV();
    virtual void update3(s32 bit) = 0;
    virtual void update4() = 0;
};
#pragma cplusplus reset

static u8 M725_ListEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
#pragma cplusplus on
extern "C" void fn_1_24398(void)
{
    while (!M725_ListEmpty((LNODE *)lbl_1_bss_104)) {
        LNODE_741 *last = (LNODE_741 *)lbl_1_bss_104[1];
        LNODE_741 *node = last;

        delete (M741LstV *)node;
    }
}
#pragma cplusplus off

#pragma dont_inline on
/* fn_1_24460 <- m784DLL:fn_1_F724 (100%) */
s32 fn_1_24460(void)
{
    return lbl_1_bss_10C;
}

/* fn_1_24470 <- m739DLL:fn_1_2D454 (100%) */
/* Static init: empty listener list, destroyed at exit by fn_1_244C8. */
void fn_1_24470(void)
{
    M739NODE *head = &lbl_1_bss_104;
    M739NODE *h2;

    fn_1_23828(head);
    h2 = head;
    fn_1_18420(h2, fn_1_244C8, (void **)lbl_1_bss_F8);
}

#pragma dont_inline on
/* fn_1_244C8 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_244C8(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_23834((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_186F0(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_24520 <- m701DLL:GameShell_ctor (100%) */
GAMESHELL *fn_1_24520(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_28 = thisP;
    thisP->vtbl = (GAMESHELLVTBL *)lbl_1_data_1218;
    thisP->mode = 0;
    thisP->retHis = 1;
    fn_1_2A2E0();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_245A4 <- m784DLL:GameShell_dtor (98%) */
GAMESHELL *fn_1_245A4(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_1218;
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
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_246AC <- m745DLL:GameShell_Start (96%) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_246AC {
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
extern "C" void fn_1_247AC(OMOBJ *object);
extern "C" void fn_1_246AC(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, fn_1_247AC);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* fn_1_24730 <- m783DLL:fn_1_212A4 (95%) */
/* Shell start for actor minigames: the object manager comes from MgActorObjectSetup. */
#pragma cplusplus on
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
    virtual void update() = 0;
    virtual void onExit() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" void fn_1_24730(GAMESHELL *volatile shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, fn_1_247AC);
}
#pragma cplusplus off

#pragma dont_inline on

#pragma dont_inline off
/* fn_1_24798 <- m784DLL:fn_1_20628 (100%) */
void fn_1_24798(void)
{
    lbl_1_bss_11D = 1;
}

/* fn_1_247AC <- m745DLL:GameShell_ObjFunc (100%) */
void fn_1_247AC(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_24E68();
        if (lbl_1_bss_11D == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_248BC;
    } else {
        GAMESHELL *shell = ShellGet_745();

        fn_1_24850(shell);
    }
}

/* fn_1_24850 <- m745DLL:GameShell_IsFinal (99%) */
#pragma cplusplus on
/* Per-frame shell update, then counts the message frames down; true on the frame they reach 0
   (MP6 MinigameCore::update / decrementMessageFrames). */
static s32 GameShellTick(GAMESHELL *shell)
{
    s32 done;

    ((GameShellV *)shell)->update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
    (void)done; /* MATCH HACK */
    return done;
}

extern "C" void fn_1_24850(GAMESHELL *shell)
{
    GameShellTick(shell);
}

/* fn_1_248BC <- m745DLL:GameShell_ExitObjFunc (99%) */
/* Overlay return level: 1 unless the shell set one. */
static s32 GameShellReturnLevel(GAMESHELL *shell)
{
    if (lbl_1_bss_11C == 0) {
        return 1;
    }
    return shell->retHis;
}

extern "C" void fn_1_248BC(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet_745();

    if (WipeCheckEnd()) {
        GameShellTick(shell);
        return;
    }
    ((GameShellV *)shell)->onExit();
    delete (GameShellV *)shell;
    CharModelKill(-1);
    omOvlReturnEx(GameShellReturnLevel(shell), 1);
}
#pragma cplusplus reset

/* fn_1_249B8 <- m783DLL:fn_1_2152C (99%) */
/* Adds a player to the first free winner slot. */
void fn_1_249B8(s32 player)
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

/* fn_1_24A2C <- m783DLL:fn_1_215A0 (99%) */
/* True when the player is in the shell winner list. */
s32 fn_1_24A2C(s32 player)
{
    s32 i;
    s32 *p;
    MGGAME *game;
    MGGAME *a;
    MGGAME *b;

    a = lbl_1_bss_28;
    b = a;
    game = b;
    p = game->players;

    for (i = 0; i < 8; i++) {
        if (player == p[i]) {
            return 1;
        }
    }
    return 0;
}

/* fn_1_24AA0 <- m783DLL:fn_1_21614 (99%) */
void fn_1_24AA0(void)
{
    GAMESHELL *a = lbl_1_bss_28;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

/* fn_1_24B00 <- m783DLL:fn_1_21674 (99%) */
void fn_1_24B00(void)
{
    GAMESHELL *a = lbl_1_bss_28;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

/* fn_1_24B60 <- m783DLL:fn_1_216D4 (89%) */
u8 fn_1_24B60(void)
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
/* fn_1_24BDC <- m782DLL:fn_1_1C7B8 (92%) */
/* Show the result window: players are ranked by their GwPlayerConf group (lower first). */
#pragma dont_inline off
void fn_1_24BDC(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = lbl_1_bss_28;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_114;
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
/* fn_1_24DBC <- m783DLL:fn_1_21930 (99%) */
/* Shows the record message (not in battle minigames). */
void fn_1_24DBC(s32 volatile record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = lbl_1_bss_28;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

#pragma dont_inline reset
/* fn_1_24E3C <- m784DLL:WipeFadeIn (100%) */
void fn_1_24E3C(void)
{
    WipeCreate(1, 5, 60);
}

#pragma dont_inline off
/* fn_1_24E68 <- m745DLL:WipeFadeOut (100%) */
void fn_1_24E68(void)
{
    WipeCreate(2, 0, 60);
}

#pragma dont_inline reset
/* fn_1_24E94 <- m784DLL:GameShell_Finish (100%) */
void fn_1_24E94(void)
{
    lbl_1_bss_11C = 1;
    omSysExitReq = 1;
}

/* fn_1_24EB8 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_24EB8(void)
{
}

/* fn_1_24EBC <- m784DLL:GameShell_FadeOutWait (100%) */
void fn_1_24EBC(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

/* fn_1_24F1C <- m784DLL:GameShell_FadeInWait (100%) */
void fn_1_24F1C(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

/* fn_1_24F7C <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_24F7C(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = NULL;
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_24FD8 <- m784DLL:fn_1_6FA8 (100%) */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_24FD8(void)
{
    lbl_1_bss_110 = fn_1_A18(2);
    lbl_1_bss_114 = (s32)fn_1_A04(3.5);
    lbl_1_bss_118 = (s32)fn_1_A04(3.5);
}

/* fn_1_25058 <- m784DLL:fn_1_2A2E0 (100%) */
void fn_1_25058(void)
{
}

#pragma dont_inline off
/* fn_1_2505C <- m784DLL:fn_1_1EA14 (100%) */
/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_2505C(M784MODELREC *thisP)
{
    if (lbl_1_bss_120 != 0) {
        fn_1_25620(thisP, 0x4000);
    }
    if (lbl_1_bss_121 != 0) {
        fn_1_25620(thisP, 0x40000040);
        fn_1_25620(thisP, 0x40000001);
    }
}

/* fn_1_250D8 <- m784DLL:fn_1_1EA90 (100%) */
M784MODELREC *fn_1_250D8(M784MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_2505C(thisP);
    return thisP;
}

#pragma dont_inline on
/* fn_1_25174 <- m777DLL:fn_1_1CC48 (100%) */
M777MODEL *fn_1_25174(M777MODEL *m, s32 arg)
{
    m->id = -1;
    fn_1_251B8(m, arg);
    return m;
}

#pragma dont_inline off
/* Default model attributes applied after a model record is created (flags set by the shell). */
static void ModelDefaults(M784MODELREC *m)
{
    if (lbl_1_bss_120 != 0) {
        fn_1_25620(m, 0x4000);
    }
    if (lbl_1_bss_121 != 0) {
        fn_1_25620(m, 0x40000040);
        fn_1_25620(m, 0x40000001);
    }
}

#pragma dont_inline off
/* fn_1_251B8 <- m777DLL:fn_1_1CC8C (100%) */
/* Creates a model from a data number (heap 2) and takes ownership of it. */
void fn_1_251B8(M777MODEL *m, s32 dataNum)
{
    fn_1_255D8(m, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    ModelDefaults((M784MODELREC *)m);
}

#pragma dont_inline reset
/* fn_1_25258 <- m751DLL:fn_1_27884 (100%) */
void *fn_1_25258(M751MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    ModelDefaults((M784MODELREC *)thisP);
    return thisP;
}

#pragma dont_inline off
/* fn_1_252F4 <- m784DLL:fn_1_1ECAC (100%) */
/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_252F4(s32 n)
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

/* fn_1_25360 <- m784DLL:fn_1_1ED18 (100%) */
M784MODELREC *fn_1_25360(M784MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_252F4(kind));

    thisP->model = id;
    fn_1_2505C(thisP);
    return thisP;
}

/* fn_1_25474 <- m784DLL:fn_1_1EE2C (100%) */
/* Copy constructor: link to the source model. */
M784MODELREC *fn_1_25474(M784MODELREC *thisP, M784MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_2505C(thisP);
    return thisP;
}

/* fn_1_25524 <- m777DLL:fn_1_1CFF8 (100%) */
M777MODEL *fn_1_25524(M777MODEL *m, M777MODEL *src)
{
    s16 id;
    s16 sid = (s16)src->id;

    id = Hu3DModelLink(sid);

    m->id = id;
    ModelDefaults((M784MODELREC *)m);
    return m;
}

/* fn_1_255D8 <- m784DLL:fn_1_1EF90 (99%) */
/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_255D8(M784MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

/* fn_1_25620 <- m784DLL:fn_1_1EFD8 (100%) */
void fn_1_25620(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

#pragma dont_inline on
/* fn_1_25658 <- m777DLL:fn_1_1D12C (100%) */
void fn_1_25658(M777MODEL *m, u32 attr)
{
    Hu3DModelAttrReset(m->id, attr);
}

#pragma dont_inline off
/* fn_1_25690 <- m784DLL:fn_1_1F048 (100%) */
u32 fn_1_25690(M784MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* fn_1_256C4 <- m784DLL:fn_1_1F07C (100%) */
/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_256C4(M784MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

/* fn_1_25740 <- m784DLL:fn_1_1F0F8 (100%) */
void fn_1_25740(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_25788 <- m784DLL:fn_1_1F140 (100%) */
Vec *fn_1_25788(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

/* fn_1_257D0 <- m784DLL:fn_1_1F188 (100%) */
void fn_1_257D0(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_25818 <- m784DLL:fn_1_1F1D0 (100%) */
Vec *fn_1_25818(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* fn_1_25860 <- m784DLL:fn_1_1F218 (100%) */
/* Y rotation only. */
void fn_1_25860(M784MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

/* fn_1_258B0 <- m784DLL:fn_1_1F268 (100%) */
f32 fn_1_258B0(M784MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

/* fn_1_258EC <- m784DLL:fn_1_1F2A4 (100%) */
void fn_1_258EC(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_25934 <- m784DLL:fn_1_1F2EC (100%) */
void fn_1_25934(M784MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

/* fn_1_2597C <- m784DLL:fn_1_1F334 (100%) */
void fn_1_2597C(M784MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

/* fn_1_259B4 <- m784DLL:fn_1_1F36C (100%) */
void fn_1_259B4(M784MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

#pragma dont_inline reset
/* fn_1_259EC <- m751DLL:fn_1_28018 (100%) */
void fn_1_259EC(M751MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

#pragma dont_inline off
/* fn_1_25A24 <- m784DLL:fn_1_1F3DC (100%) */
u8 fn_1_25A24(M784MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

#pragma dont_inline on
/* fn_1_25A70 <- m782DLL:fn_1_1D64C (100%) */
/* Light params of the named light object of the model. */
void fn_1_25A70(M782MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)m->id, name);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

/* fn_1_25AD8 <- m782DLL:fn_1_1D6B4 (100%) */
s32 fn_1_25AD8(M782MODEL *m, u8 dynamicF)
{
    return Hu3DModelLightInfoSet(m->id, (u8)!dynamicF);
}

#pragma dont_inline off
/* fn_1_25B1C <- m784DLL:fn_1_1F4D4 (100%) */
/* Ambient colour (R, B, G order as stored). */
void fn_1_25B1C(M784MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

#pragma dont_inline reset
/* fn_1_25B60 <- m751DLL:fn_1_2818C (100%) */
void fn_1_25B60(M751MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

#pragma dont_inline off
/* fn_1_25B80 <- m784DLL:fn_1_1F538 (100%) */
Mtx *fn_1_25B80(M784MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

/* fn_1_25BA0 <- m784DLL:fn_1_1F558 (100%) */
void fn_1_25BA0(M784MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

/* fn_1_25C08 <- m784DLL:fn_1_1F5C0 (100%) */
void fn_1_25C08(M784MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

/* fn_1_25C4C <- m784DLL:fn_1_1F604 (100%) */
M784NODE *fn_1_25C4C(M784MODELREC *thisP, const char *name)
{
    M784NODE *obj = (M784NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* fn_1_25C98 <- m784DLL:fn_1_1F650 (100%) */
/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_25C98(M784MODELREC *thisP, M784VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            fn_1_12CC((M784INTVEC *)out, at, 1, (void **)obj);
        }
    }
}

/* fn_1_25D44 <- m784DLL:fn_1_1F6FC (100%) */
void fn_1_25D44(M784MODELREC *thisP, M784VEC *out, char *name)
{
    M784VEC tmp;
    M784VEC *a = &tmp;
    M784VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_1AE98(b, 1, (s32 *)&name);
    fn_1_25EFC(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        fn_1_186F0(d);
    }
}

#pragma dont_inline reset
/* fn_1_25DDC <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_25DDC(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_186F0(d);
                }
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

/* fn_1_25E70 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_25E70(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_186F0(d);
            }
        }
        if (del > 0) {
            fn_1_186F0(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_25EFC <- m784DLL:fn_1_1F8B4 (94%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_25EFC {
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
extern "C" void fn_1_12CC(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_26C84(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { fn_1_12CC(this, end(), 1, value); }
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
        fn_1_12CC(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_26C84(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_25EFC(s16 *model, NameList *found, NameList *names)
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

/* fn_1_26078 <- m784DLL:fn_1_1FA30 (100%) */
void fn_1_26078(M784MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

/* fn_1_260A8 <- m784DLL:fn_1_1FA60 (100%) */
/* Object visibility bits live in the const data (+8) flags. */
void fn_1_260A8(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

/* fn_1_2610C <- m784DLL:fn_1_1FBF0 (100%) */
void fn_1_2610C(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

/* fn_1_26170 <- m784DLL:fn_1_1FB28 (100%) */
void fn_1_26170(M784MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

/* fn_1_261A0 <- m784DLL:fn_1_1FB58 (100%) */
void fn_1_261A0(M784MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

/* fn_1_261D0 <- m784DLL:fn_1_1FB88 (100%) */
void fn_1_261D0(M784MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

/* fn_1_26208 <- m784DLL:fn_1_1FBC0 (100%) */
void fn_1_26208(M784MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

/* fn_1_26238 <- m784DLL:fn_1_1FBF0 (100%) */
void fn_1_26238(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* fn_1_2629C <- m784DLL:fn_1_1FC54 (100%) */
/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_2629C(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

/* fn_1_262FC <- m784DLL:fn_1_1FCB4 (100%) */
void fn_1_262FC(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

/* fn_1_2635C <- m784DLL:fn_1_1FD14 (100%) */
void fn_1_2635C(M784MODELREC *thisP, char *objName)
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

/* fn_1_263F0 <- m784DLL:fn_1_1FDA8 (100%) */
void fn_1_263F0(M784MODELREC *thisP, char *objName)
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

/* fn_1_26484 <- m784DLL:fn_1_1FE3C (100%) */
Vec *fn_1_26484(M784MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

/* fn_1_264D4 <- m784DLL:fn_1_1FE8C (100%) */
void fn_1_264D4(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

/* fn_1_2650C <- m784DLL:fn_1_1FEC4 (100%) */
void fn_1_2650C(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

#pragma dont_inline on
/* fn_1_26544 <- m777DLL:fn_1_1E018 (100%) */
void fn_1_26544(M777MODEL *m, f32 time)
{
    Hu3DMotionShapeTimeSet(m->id, time);
}

#pragma dont_inline off
/* fn_1_2657C <- m784DLL:fn_1_1FF34 (100%) */
/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_2657C(M784MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

/* fn_1_265F4 <- m784DLL:fn_1_1FFAC (100%) */
f32 fn_1_265F4(M784MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

/* fn_1_26678 <- m784DLL:fn_1_20030 (100%) */
f32 fn_1_26678(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

/* fn_1_266AC <- m784DLL:fn_1_20064 (100%) */
f32 fn_1_266AC(M784MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

/* fn_1_266E0 <- m784DLL:fn_1_20098 (100%) */
f32 fn_1_266E0(M784MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

/* fn_1_26714 <- m784DLL:fn_1_200CC (100%) */
f32 fn_1_26714(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

#pragma dont_inline on
/* fn_1_26748 <- m777DLL:fn_1_1E21C (100%) */
f32 fn_1_26748(M777MODEL *m)
{
    return Hu3DMotionShapeMaxTimeGet((s16)m->id);
}

#pragma dont_inline off
/* fn_1_2677C <- m784DLL:fn_1_20134 (100%) */
/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_2677C(M784MODELREC *thisP, f32 speed, u8 inFrames)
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

/* fn_1_26884 <- m784DLL:fn_1_2023C (100%) */
void fn_1_26884(M784MODELREC *thisP, f32 speed, u8 inFrames)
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

/* fn_1_26924 <- m784DLL:fn_1_202DC (100%) */
u8 fn_1_26924(M784MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* fn_1_2698C <- m784DLL:fn_1_20344 (100%) */
/* Shape motion finished? (1 when there is none) */
s32 fn_1_2698C(M784MODELREC *thisP)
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

/* fn_1_26AB4 <- m784DLL:fn_1_2046C (100%) */
u8 fn_1_26AB4(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

/* fn_1_26AF8 <- m784DLL:fn_1_204B0 (100%) */
void fn_1_26AF8(M784MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

/* fn_1_26B28 <- m784DLL:fn_1_204E0 (100%) */
void fn_1_26B28(M784MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

/* fn_1_26B58 <- m784DLL:fn_1_20510 (100%) */
void fn_1_26B58(M784MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

/* fn_1_26B98 <- m784DLL:fn_1_20550 (100%) */
void fn_1_26B98(M784MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

/* fn_1_26BD8 <- m784DLL:fn_1_20590 (100%) */
void fn_1_26BD8(M784MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

/* fn_1_26C08 <- m784DLL:fn_1_205C0 (100%) */
/* Moves model `dst` to the position of an object of this model. */
void fn_1_26C08(M784MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

/* fn_1_26C5C <- m784DLL:fn_1_20628 (100%) */
void fn_1_26C5C(void)
{
    lbl_1_bss_120 = 1;
}

/* fn_1_26C70 <- m784DLL:fn_1_20628 (100%) */
void fn_1_26C70(void)
{
    lbl_1_bss_121 = 1;
}

/* fn_1_26C84 <- m784DLL:fn_1_2063C (100%) */
void **fn_1_26C84(M784VEC *v, void **it)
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
/* fn_1_26D14 <- m777DLL:fn_1_1E87C (100%) */
/* Copy constructor: links to another model, empty cache. */
M777MODEL2 *fn_1_26D14(M777MODEL2 *m, M777MODEL *src)
{
    fn_1_25174(&m->m, (s32)src);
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
/* fn_1_26D80 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_26D80(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_27C28(p, 0);
        }
        if (del > 0) {
            fn_1_186F0(p);
        }
    }
    return p;
}

/* fn_1_26DE0 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_26DE0(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_27C28((LNODE *)obj, 0);
        if (del > 0) {
            fn_1_186F0(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_26E38 <- m777DLL:fn_1_1E87C (100%) */
/* Copy constructor: links to another model, empty cache. */
M777MODEL2 *fn_1_26E38(M777MODEL2 *m, M777MODEL *src)
{
    fn_1_25524(&m->m, src);
    {
        M777VECV *m1 = &m->motions;
        M777VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}
/* fn_1_26EA4 <- m735DLL:fn_1_2893C (100%) */
/* Motion set destructor: frees the motion list at +4, then the model base. */
#pragma dont_inline on

#pragma dont_inline on
void * fn_1_26EA4(M777MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_27C28((struct M784Vec_s *)&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_255D8((struct M784ModelRec_s *)&m->m, -1);
            }
        }
        if (del > 0) {
            fn_1_186F0(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_26F30 <- m777DLL:fn_1_1E974 (99%) */
/* Loads the joint motion data for key and caches it. */
struct M752Vec_s;
typedef struct M752Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M752VEC;
typedef struct M752MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M752MOTENT;
void fn_1_26F30(M777MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M752MOTENT *pos;
    M752MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.id;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M752MOTENT *)*pd + c->motions.count;
    fn_1_275F0((M752VEC *)&c->motions, pos, 1, &ent);
}

/* fn_1_26FCC <- m777DLL:fn_1_1EA10 (98%) */
/* Same for a list of keys. */
void fn_1_26FCC(M777MODEL2 *c, u32 *keys, s32 n)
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
    M783MOTENT *pos;

    end = keys + n;
    for (p = keys; p != end; p++) {
        M783MOTENT ent;

        key = *p;
        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.id;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M783MOTENT *)*pd + c->motions.count;
        fn_1_275F0((M783CHARMOTVEC *)((struct M784IntVec_s *)&c->motions), pos, 1, &ent);
    }
}

/* fn_1_27090 <- m777DLL:fn_1_1EAD4 (100%) */
/* Switches to the cached motion for key; attr bits 0x40000007 are set, the rest reset. */
void fn_1_27090(M777MODEL2 *c, u32 key, s32 attr)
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
    mot = fn_1_27474((M745MOTMODEL *)((struct M741Model2_s *)c), key);
    if (mot != cur) {
        e1 = (s16)(s32)c->m.id;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->m.id;
        Hu3DMotionSpeedSet(e2, lbl_1_rodata_E80);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_25658((M777MODEL *)((struct M784ModelRec_s *)&c->m), resetBits);
        fn_1_25620((struct M784ModelRec_s *)&c->m, setBits);
    }
}

/* fn_1_27184 <- m777DLL:fn_1_1EBC8 (99%) */
/* Blends into the cached motion for key unless it is already current or being shifted to. */
void fn_1_27184(M777MODEL2 *c, u32 key, f32 a, f32 b, u32 flags)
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
    mot = fn_1_27474((M745MOTMODEL *)((struct M741Model2_s *)c), key);
    if (mot != target) {
        fn_1_25620((struct M784ModelRec_s *)&c->m, 0x40000002);
        e3 = (s16)(s32)c->m.id;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.id;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_E80);
    }
}

/* fn_1_27298 <- m777DLL:fn_1_1ECDC (100%) */
void fn_1_27298(M777MODEL2 *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_27474(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_E80);
}

/* fn_1_27310 <- m777DLL:fn_1_1ED54 (100%) */
void fn_1_27310(M777MODEL2 *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_27474(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_E80);
    fn_1_25658(&c->m, 0x400001C0);
    fn_1_25620(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_26544(&c->m, fn_1_26748(&c->m));
    }
}

/* fn_1_273E0 <- m784DLL:fn_1_14B5C (100%) */
void fn_1_273E0(M784CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_27474(c, key), attr);
}

/* fn_1_2741C <- m777DLL:fn_1_1EE60 (83%) */
/* True while no shift motion is playing (shift id < 0 is the sign bit test). */
s32 fn_1_2741C(M777MODEL2 *volatile c)
{
    s16 mdl = (s16)(s32)c->m.id;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}

#pragma dont_inline off
/* fn_1_27460 <- m745DLL:fn_1_2C054 (100%) */
u32 fn_1_27460(M745MOTENT *e, u32 key)
{
    return e->key == key;
}

#pragma dont_inline on
/* fn_1_27474 <- m745DLL:fn_1_2C068 (90%) */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_27474 {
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

extern "C" void fn_1_275F0(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_27460(const MotionRecord &record, u32 dataNum);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" s16 Hu3DJointMotion(s16 model, void *data);
struct MotionModel {
    s16 model;
    s16 modelId() { return s32(model); }
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_275F0(this, end(), 1, value); }
inline void createModelMotion(MotionModel *owner, u32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    s16 motionId = Hu3DJointMotion(owner->modelId(), data);
    owner->motions.push_back(make_pair(dataNum, s16(motionId)));
}
extern "C" s16 fn_1_27474(MotionModel *owner, u32 dataNum)
{
    MotionRecord *record = owner->motions.begin();
    MotionRecord *last = owner->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_27460), dataNum));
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

/* fn_1_275F0 <- m783DLL:fn_1_181B4 (98%) */
/* vector<M783MOTENT>::insert(pos, n, value) from the MSL headers. */
#define M708_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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
void fn_1_275F0(M783CHARMOTVEC *v, M783MOTENT *volatile pos, u32 n, M783MOTENT *val)
{
    M783MOTENT *val2;
    M783MOTENT *end;
    M783MOTENT *p;
    M783MOTENT *p1;
    M783MOTENT *q1;
    M783MOTENT *q2;
    M783MOTENT *pf;
    M783MOTENT *r19;
    M783MOTENT *r18;
    M783MOTENT *r17;
    M783MOTENT *q;
    M783CHARMOTVEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M783MOTENT *volatile pe;
    volatile u32 newCount;
    M783MOTENT *volatile oldEnd;
    volatile u32 kk;
    M783CHARMOTVEC *volatile vp;
    M783CHARMOTVEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M783MOTENT *volatile bs;
    M783MOTENT *volatile bd;


    M783MOTENT *volatile rl1;
    M783MOTENT *volatile rl2;
    M783MOTENT *volatile rl3;
    void *volatile dl;
    M783MOTENT *volatile t_c0;
    M783MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M783CHARMOTVEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M783CHARMOTVEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M783MOTENT *volatile t_90;
    M783MOTENT *volatile t_8c;
    M783MOTENT *volatile t_88;
    M783MOTENT *volatile t_84;
    M783MOTENT *volatile t_80;
    M783MOTENT *volatile t_7c;
    M783MOTENT *volatile t_78;
    M783MOTENT *volatile t_74;
    M783MOTENT *volatile t_70;
    M783MOTENT *volatile t_6c;
    M783MOTENT *volatile t_68;
    M783MOTENT *volatile t_64;
    M783MOTENT *volatile t_60;
    M783CHARMOTVEC *volatile t_5c;
    M783CHARMOTVEC *volatile t_58;
    M783CHARMOTVEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M783MOTENT *volatile t_44;
    void **volatile t_40;
    M783MOTENT *volatile t_3c;
    M783MOTENT *volatile t_38;
    M783MOTENT *volatile t_34;
    M783MOTENT *volatile t_30;
    M783MOTENT *volatile t_2c;
    M783MOTENT *volatile t_28;
    M783MOTENT *volatile t_24;
    M783MOTENT *volatile t_20;
    M783MOTENT *volatile t_1c;
    M783MOTENT *volatile t_18;
    M783MOTENT *volatile t_14;
    M783MOTENT *volatile t_10;
    M783MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1280);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M783MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M708_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M708_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M708_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
        nb1 = fn_1_185F0(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], lbl_1_data_129D);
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
        t_3c = (M783MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M708_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M708_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M708_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_27CB4(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            fn_1_186F0(dl);
        }
    }
}


/* fn_1_27C28 <- m784DLL:fn_1_19DF0 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_27C28(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_27CB4(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_186F0(d);
        }
        if (del > 0) {
            fn_1_186F0(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* fn_1_27CB4 <- m783DLL:fn_1_18878 (95%) */
/* Clears a vector of 8 byte elements. */
#pragma cplusplus on
namespace std {
namespace __fn_1_27CB4 {
extern "C" void fn_1_27CB4(__vector<__words<2> > *self)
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
/* fn_1_27D10 <- m784DLL:fn_1_206CC (100%) */
/* init_genrand. */
void fn_1_27D10(M784MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* fn_1_27D84 <- m784DLL:fn_1_20740 (100%) */
/* init_by_array. */
void fn_1_27D84(M784MT *r, u32 *key, u32 len)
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
/* fn_1_27F48 <- m784DLL:fn_1_20904 (100%) */
u32 fn_1_27F48(M784MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_EC0[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_EC0[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_EC0[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* fn_1_280D4 <- m784DLL:fn_1_20A90 (100%) */
/* genrand_int31: the tempered word >> 1. */
u32 fn_1_280D4(M784MT *r)
{
    return fn_1_27F48(r) >> 1;
}

/* fn_1_2826C <- m784DLL:fn_1_20C28 (100%) */
/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_2826C(M784MT *r)
{
    return fn_1_27F48(r) * 2.3283064e-10f;
}

/* fn_1_28430 <- m784DLL:fn_1_20DEC (100%) */
f32 fn_1_28430(M784MT *r)
{
    return fn_1_27F48(r) * 2.3283064e-10f;
}

/* fn_1_285F4 <- m784DLL:fn_1_20FB0 (100%) */
f32 fn_1_285F4(M784MT *r)
{
    return (0.5f + fn_1_27F48(r)) * 2.3283064e-10f;
}

#pragma dont_inline reset
#pragma dont_inline off
/* fn_1_287C8 <- m751DLL:fn_1_2ADF4 (100%) */
f64 fn_1_287C8(M751MT *r)
{
    u32 a = fn_1_27F48((M784MT *)r) >> 5;
    u32 b = fn_1_27F48((M784MT *)r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_28B40 <- m784DLL:fn_1_214FC (100%) */
f32 fn_1_28B40(M784MT *r)
{
    u32 v = fn_1_27F48(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
/* fn_1_28D10 <- m784DLL:RandSeed (100%) */
/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void fn_1_28D10(u32 seed)
{
    fn_1_27D10(&lbl_1_bss_128, seed);
}

/* fn_1_28D40 <- m751DLL:RandNext (100%) */
s32 fn_1_28D40(void)
{
    return fn_1_280D4(&lbl_1_bss_128);
}

/* fn_1_28D68 <- m784DLL:RandMod (100%) */
/* Random integer in 0..n-1 (0 when n == 0). */
s32 fn_1_28D68(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_280D4(&lbl_1_bss_128) % n;
    }
    return r;
}

/* fn_1_28DC4 <- m784DLL:fn_1_22C84 (100%) */
f32 fn_1_28DC4(void)
{
    return fn_1_28B40(&lbl_1_bss_128);
}

/* fn_1_28DEC <- m751DLL:fn_1_2C91C (100%) */
f32 fn_1_28DEC(f32 scale)
{
    return scale * fn_1_287C8(&lbl_1_bss_128);
}

/* fn_1_28E24 <- m784DLL:fn_1_22CE4 (100%) */
/* Random float in [a, b). */
f32 fn_1_28E24(f32 a, f32 b)
{
    return a + (b - a) * fn_1_2826C(&lbl_1_bss_128);
}

/* fn_1_28E74 <- m784DLL:fn_1_22D34 (100%) */
void fn_1_28E74(void)
{
    fn_1_27D10(&lbl_1_bss_128, 5489);
}

