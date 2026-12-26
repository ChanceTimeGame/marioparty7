#define M761DLL_IMPL
/* colman.h declares these two OS thread calls (OSGetCurrentThread, OSGetThreadPriority) under other names with void signatures. */
#define fn_800821B0 hdr_fn_800821B0
#define ColMapActorExec hdr_ColMapActorExec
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
#include "game/hu3d.h"
#include "game/misc.h"
#include "humath.h"
#include "game/mic.h"
#include "game/animdata.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"
MGTIMER ** fn_1_2CEB8(MGTIMER **thisP, s16 volatile del);
#undef fn_800821B0
#undef ColMapActorExec
extern void *fn_800821B0(void);
extern s32 ColMapActorExec(void *thread);

typedef struct M751Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M751DELEGATE;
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
typedef M751DELEGATE M745DELEGATE;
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
typedef struct M745Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M745BCAST;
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
typedef struct M745Particle_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ HU3D_PARTICLE_HOOK cb;
    /* 0x8 */ void *owner;
} M745PARTICLE;
typedef struct M745PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len; /* stick length 0..1 */
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} M745PADIN;
typedef struct M745CtlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M745Ctl_s *(*dtor)(struct M745Ctl_s *c, s16 del);
    /* 0x0C */ void (*poll)(struct M745Ctl_s *c, M745PADIN *in);
    /* 0x10 */ void (*reset)(struct M745Ctl_s *c);
} M745CTLVTBL;
typedef struct M745Ctl_s {
    /* 0x00 */ M745CTLVTBL *vtbl;
    /* 0x04 */ M745PADIN in;
    /* 0x18 */ struct M745Unit_s *owner;
} M745CTL;
typedef struct M745PadCtl_s {
    /* 0x00 */ M745CTL base;
    /* 0x1C */ s32 pad;
} M745PADCTL;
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
typedef struct M745Unit_s {
    /* 0x00 */ u8 pad0[0x2C];
    /* 0x2C */ s32 player;
    /* 0x30 */ u8 pad30[4];
    /* 0x34 */ Vec pos;
    /* 0x40 */ u8 pad40[0x14];
    /* 0x54 */ s32 stuck; /* frames spent without reaching the target */
    /* 0x58 */ u8 active;
    /* 0x59 */ u8 pad59[3];
    /* 0x5C */ s32 holding; /* carried item, -1 = none */
    /* 0x60 */ u8 pad60[0xC];
    /* 0x6C */ s32 side;
    /* 0x70 */ u8 pad70[0x14];
    /* 0x84 */ s32 state;
} M745UNIT;
typedef struct M751IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M751INTVEC;
typedef struct M751Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* thread object (thread.c), runs Game_Run */
    /* 0x368 */ struct M751World_s *world;
    /* 0x36C */ s32 winSide; /* winning screen half 0/1, -1 = nobody finished */
    /* 0x370 */ struct M751RaceTimer_s *timer;
    /* 0x374 */ u8 pad374[4];
} M751GAME;
#define M751_SET_CB(dst, src) \
    do { \
        M751DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
#pragma cplusplus on
/* Real member pointer view of a delegate, for calls from C++ regions. */
struct M751Cls;
typedef void (M751Cls::*M751PMF)(void);
#define M751_PMF_CALL(self, d) (((M751Cls *)(self))->*(*(M751PMF *)&(d)))()
#pragma cplusplus reset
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
typedef struct M751Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M751PTMF;
typedef struct M751Bound_s {
    /* 0x0 */ M751PTMF mfn;
    /* 0xC */ void *obj;
} M751BOUND;
typedef struct M751LNode_s {
    /* 0x0 */ struct M751LNode_s *next;
    /* 0x4 */ struct M751LNode_s *prev;
} LNODE;
typedef struct M751Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M751OBJ;
typedef struct M751Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M751HOOK;
typedef SPRCACHE TREE;
typedef struct M751Listener_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE *map;
} M751LISTENER;
typedef struct M751Res_s {
    /* 0x00 */ void *vtbl; /* listener, data_130 */
    /* 0x04 */ M751INTVEC anims; /* ANIMDATA *, see fn_1_5110 */
    /* 0x10 */ M751INTVEC models;
} M751RES;
typedef struct M751Fx_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *particle;
    /* 0x0C */ Vec pos;
    /* 0x18 */ u8 active;
    /* 0x19 */ u8 stop; /* stop respawning; the effect switches itself off when every particle died */
    /* 0x1C */ f32 scale;
} M751FX;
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
    /* 0x3C */ u8 enabled;
} M751RIPPLE;
/* Wake ring (draw fn_1_3DC0): a ripple with its own half size. */
typedef struct M761Wake_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ f32 size; /* half width of the quad */
    /* 0x34 */ u8 active;
    /* 0x38 */ f32 t;
    /* 0x3C */ f32 alpha;
    /* 0x40 */ u8 enabled;
} M761WAKE;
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
    /* 0x28 */ f32 alpha;
} M751SHADOW;
typedef struct M751Input_s {
    /* 0x00 */ f32 stickX;
    /* 0x04 */ f32 stickY;
    /* 0x08 */ f32 stickMag;
    /* 0x0C */ f32 trigL; /* analog L, 0..1 */
    /* 0x10 */ f32 trigR; /* analog R, 0..1 */
    /* 0x14 */ u32 btnDown;
    /* 0x18 */ u32 btn;
} M751INPUT;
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
typedef struct M751ComPad_s {
    /* 0x00 */ M751PADVTBL *vtbl;
    /* 0x04 */ M751INPUT in;
    /* 0x20 */ u8 pad20[8];
    /* 0x28 */ M751RACER *racer;
    /* 0x2C */ s32 dif;
    /* 0x30 */ s32 lastPoint; /* course point id it is steering at, -1 at start */
    /* 0x34 */ f32 jitter; /* random sideways offset re-rolled per point */
    /* 0x38 */ f32 timer; /* seconds, re-rolls gain each second */
    /* 0x3C */ f32 gain; /* trigger strength */
    /* 0x40 */ M751DELEGATE state; /* fn_1_714 (idle) or fn_1_7BC (drive) */
    /* 0x4C */ s32 stateNo;
    /* 0x50 */ M751LISTENER listener; /* event 2 starts driving, 3 stops */
} M751COMPAD;
typedef struct M751Event_s {
    /* 0x00 */ s32 key;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 value;
} M751EVENT;
typedef struct M751MgTimer_s {
    /* 0x0 */ MGTIMER *mg;
} M751MGTIMER;
typedef struct M751RaceTimer_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MGTIMER timeout;
    /* 0x14 */ u8 timeoutOn;
    /* 0x18 */ MGTIMER *clock;
    /* 0x1C */ s32 record; /* best time in frames (GWMgRecord 9) */
} M751RACETIMER;
typedef struct M751World_s {
    /* 0x00 */ u8 hub[4];
    /* 0x04 */ u8 registry[0x34 - 0x4];
    /* 0x34 */ M751RES res;
} M751WORLD;
typedef struct M751MotMdl_s {
    /* 0x00 */ M751MODELREC rec;
    /* 0x04 */ M751INTVEC motions;
} M751MOTMDL;
typedef struct M751Starter_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MOTMDL mdl;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 mot; /* current motion file, -1 none */
    /* 0x3C */ f32 timer; /* seconds */
    /* 0x40 */ M751MODELREC item;
    /* 0x44 */ M751SHADOW *shadow;
    /* 0x48 */ M751LISTENER listener;
    /* 0x50 */ M751DELEGATE state;
} M751STARTER;
typedef struct M751Course_s {
    /* 0x0 */ void *racer[2];
} M751COURSE;
typedef struct M751BitVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ u32 *data;
} M751BITVEC;
typedef struct M751BitRef_s {
    /* 0x0 */ void *owner;
    /* 0x4 */ u32 idx;
} M751BITREF;
typedef struct M751VecVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ Vec *data;
} M751VECVEC;
typedef struct M751Spots_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC *tmpl; /* hidden spectator model 0x810019, cloned by every spectator */
    /* 0x14 */ M751VECVEC pos;
    /* 0x20 */ M751VECVEC rot;
    /* 0x2C */ M751BITVEC taken[2];
} M751SPOTS;
typedef struct M751Fan_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MOTMDL mdl;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 idx;
    /* 0x3C */ s32 side;
    /* 0x40 */ s32 spot; /* current spot, -1 none */
    /* 0x44 */ s32 mot;
    /* 0x48 */ f32 unk48;
    /* 0x4C */ M751SHADOW *shadow;
    /* 0x50 */ M751LISTENER listener;
    /* 0x58 */ M751DELEGATE state;
} M751FAN;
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
typedef struct M751Path_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ M751VECVEC pts;
    /* 0x20 */ M751VECVEC push;
    /* 0x2C */ u8 pad2C[0x48 - 0x2C];
    /* 0x48 */ u8 unk48;
} M751PATH;
typedef struct M751Water_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ M751GRAB *grab;
    /* 0x18 */ s32 side;
    /* 0x1C */ f32 scrollA;
    /* 0x20 */ f32 scrollB;
} M751WATER;
#define M751_MOTATTR_PAUSE 0x40000002
#define M751_MOT_LOSE 0xAA0031
#define M751_MOT_WIN 0xB0001F
typedef struct M751Fish_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MOTMDL mdl;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 mot;
    /* 0x3C */ s32 side;
    /* 0x40 */ f32 t;
    /* 0x44 */ f32 wait;
    /* 0x48 */ M751SHADOW *shadow;
    /* 0x4C */ Vec base; /* goal view: bob around here */
    /* 0x58 */ s32 bobDir;
    /* 0x5C */ f32 bobVel;
    /* 0x60 */ M751FX *splash;
    /* 0x64 */ u8 splashed;
    /* 0x68 */ f32 jumpT;
    /* 0x6C */ s32 phase;
    /* 0x70 */ f32 vy;
    /* 0x74 */ Vec goalRot;
    /* 0x80 */ f32 shadowDrop;
    /* 0x84 */ f32 airTime;
    /* 0x88 */ M751DELEGATE state;
    /* 0x94 */ M751LISTENER listener;
} M751FISH;
#define GAME_FLAG_BATTLE_MG 0x10010
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))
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
typedef M751DELEGATE M784DELEGATE;
#define M784_SET_CB(dst, src) \
    do { \
        M751DELEGATE cbTmp = (src); \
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
#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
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
typedef struct M784MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M784MOTENT;
typedef struct M784KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M784KILLFN;
typedef struct M784Bind_s {
    /* 0x0 */ u8 (*fn)(M784MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M784BIND;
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
typedef struct M784FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;
typedef struct M784PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M784QENT *data;
    /* 0xC */ u8 cmp;
} M784PQ;
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE_784;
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
typedef struct M784CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M784CHAR ch;
} M784CHROBJ;
typedef struct M784S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M784S16VEC;
#define CHROBJ ((M784CHROBJ *)p)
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
/* vector<M783QENT> as the MSL insert code sees it (the heap's first three words). */
typedef struct M761QVec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M761QVEC;
#define QENT_TMP_783(t, s) \
    (t).msg = (s)->msg; \
    (t).time = (s)->time;
typedef struct M783VObjVtbl_s {
    void *pad[3];
    void (*slot3)(void *self, void *arg);
} M783VOBJVTBL;
typedef struct M783VObj_s {
    M783VOBJVTBL *vtbl;
} M783VOBJ;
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
/* Predicate of the std::sort partitions: compare against the value at pivot. */
typedef struct M751PivotPred_s {
    /* 0x0 */ u8 less; /* empty std::less<int> */
    /* 0x4 */ s32 *pivot;
} M751PIVOTPRED;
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
typedef struct M783MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M783MOTENT;
typedef struct M783KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M783KILLFN;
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
typedef struct M782Wheel_s M782WHEEL;
typedef struct M782Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M782PTMF;
typedef struct M782Bound_s {
    /* 0x0 */ M782PTMF mfn;
    /* 0xC */ void *obj;
} M782BOUND;
typedef struct M782Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M782BOUND bound;
} M782FUNCTOR;
typedef struct M782Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M782BCAST;
typedef struct M782Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M782VEC;
typedef struct M782Event_s {
    /* 0x0 */ s32 type;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ s32 *id;
} M782EVENT;
typedef struct M782World_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ void *objs[4];
    /* 0x14 */ M782VEC anims; /* ANIMDATA*, killed in the dtor */
    /* 0x20 */ M782VEC things; /* objects with a virtual dtor at fn_1_1D1B4 */
} M782WORLD;
typedef struct M782Model_s {
    /* 0x0 */ s16 id;
} M782MODEL;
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
typedef struct M782Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M782VEC motions; /* M782MOTENT[] */
} M782CHAR;
typedef struct M782BcPair_s {
    s32 key;
    M782FUNCTOR *f;
} BCPAIR;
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
typedef struct M782FVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M782FUNCTOR *(*dtor)(M782FUNCTOR *f, s16 del);
    /* 0xC */ void (*call)(M782FUNCTOR *f, s32 *ev);
} M782FVTBL;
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
typedef struct M782RIter_s {
    /* 0x0 */ RNODE *n;
} RITER;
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
typedef M751DELEGATE M702DELEGATE;
typedef struct M702Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M702VEC;
typedef struct M702Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M702VEC motions;
} M702CHAR;
typedef struct M702LNode_s {
    /* 0x0 */ struct M702LNode_s *next;
    /* 0x4 */ struct M702LNode_s *prev;
} LNODE_702;
typedef struct M702Obj_s {
    /* 0x0 */ LNODE_702 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M702OBJ;
typedef struct M702Ramp_s {
    /* 0x00 */ s32 total; /* frames */
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M702RAMP;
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
} M702PCHR;
typedef M751DELEGATE M737DELEGATE;
typedef struct M737ModelRec_s {
    /* 0x00 */ s16 model;
} M737MODELREC;
typedef struct M737Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M737LOOK;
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
typedef struct M737FnIns_s {
    FNNODE_737 *it;
    u8 ok;
} FNINS_737;
typedef struct M737EvIns_s {
    EVNODE_737 *it;
    u8 ok;
} EVINS;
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
typedef struct M737Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M737HOOK;
typedef struct TreeNode_s TREENODE;
typedef struct M737Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M737BCAST;
typedef struct SprMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ SPRNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ SPRNODE *begin;
} SPRMAP;
typedef struct SprPair2_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} SPRPAIR2;
typedef struct VObj_s {
    struct VObjVtbl_s *vtbl;
} VOBJ;
typedef struct VObjVtbl_s {
    void *rtti[2];
    struct VObj_s *(*dtor)(VOBJ *, s16);
} VOBJVTBL;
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
} TREE_737;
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
typedef struct M737Shadow_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ M737HOOK hook;
    /* 0x18 */ GXTexObj tex;
    /* 0x38 */ M737VEC buf;
} M737SHADOW;
typedef struct M737Spark_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *pt;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec rot;
    /* 0x24 */ u8 on;
    /* 0x25 */ u8 done;
} M737SPARK;
typedef struct M737Res_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ M737VEC anims; /* ANIMDATA * */
    /* 0x14 */ M737VEC v14;
    /* 0x20 */ M737VEC v20;
    /* 0x2C */ void *p2C;
} M737RES;
typedef struct M737Holder_s {
    /* 0x00 */ void *hubOwner;
    /* 0x04 */ u8 reg[0x30];
    /* 0x34 */ M737RES res;
} M737HOLDER;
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
typedef M751DELEGATE M781DELEGATE;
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
typedef struct TreeNode_s_716 TREENODE_716;
typedef struct TreePair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} TREEPAIR;
struct TreeNode_s_716 {
    /* 0x00 */ TREENODE_716 *left;
    /* 0x04 */ TREENODE_716 *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ TREEPAIR pair;
};
typedef struct Tree_s_716 {
    /* 0x00 */ s32 size;
    /* 0x04 */ TREENODE_716 *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ TREENODE_716 *begin;
} TREE_716;
typedef struct Registry_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE_716 *map;
} REGISTRY;
typedef struct LNode_s {
    /* 0x0 */ struct LNode_s *next;
    /* 0x4 */ struct LNode_s *prev;
} LNODE_716;
typedef struct S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} S16VEC;
typedef struct ModelRef_s {
    /* 0x0 */ s16 id;
} MODELREF;
typedef struct EngObj_s {
    /* 0x0 */ LNODE_716 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} ENGOBJ;
typedef struct McObj_s {
    /* 0x00 */ ENGOBJ base;
    /* 0x10 */ MODELREF model;
    /* 0x14 */ u8 pad14[4];
    /* 0x18 */ Vec pos;
    /* 0x24 */ s32 cnt;
    /* 0x28 */ s32 frames;
    /* 0x2C */ u8 flag2C;
    /* 0x30 */ REGISTRY regA;
    /* 0x38 */ REGISTRY regB;
    /* 0x40 */ Vec v40;
    /* 0x4C */ S16VEC ctx;
} MCOBJ;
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
typedef struct M777S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M777S16VEC;

/* ---- m761 types ---- */

/* Entry object (0x28-byte records from +0x60, selected by the s16 at +0x50). */
typedef struct M761Rec_s {
    /* 0x00 */ u8 unk0[0x30];
    /* 0x30 */ s32 slot;
    /* 0x34 */ u8 unk34[0x50 - 0x34];
    /* 0x50 */ s16 sel;
    /* 0x52 */ u8 unk52[0x60 - 0x52];
    /* 0x60 */ u8 rec[1][0x28];
} M761REC;

typedef struct M761Timed_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M784MODELREC rec;
    /* 0x12 */ u8 unk12[0x28 - 0x12];
    /* 0x28 */ f32 t;
    /* 0x2C */ u8 unk2C[0x6C - 0x2C];
    /* 0x6C */ u8 active;
    /* 0x6D */ u8 unk6D[0xB4 - 0x6D];
    /* 0xB4 */ M751DELEGATE next;
    /* 0xC0 */ M751DELEGATE state;
} M761TIMED;
extern void CharEffectWarnCreate(s16 charNo, f32 scale);
typedef struct M761Warn_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M784CHROBJ chr;
    /* 0x28 */ s16 charNo;
} M761WARN;

/* Spot actor (vtable 284, size 0x68): copy of the template model, turns toward the midpoint like M761NPC. */
typedef struct M761Spot_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ u8 mdl[0x10];
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 idx;
    /* 0x3C */ s32 mot;
    /* 0x40 */ u8 pad40[4];
    /* 0x44 */ M751SHADOW *shadow;
    /* 0x48 */ f32 u;
    /* 0x4C */ f32 t;
    /* 0x50 */ u8 frozen;
    /* 0x51 */ u8 pad51[3];
    /* 0x54 */ M751LISTENER listener;
    /* 0x5C */ M751DELEGATE state;
} M761SPOT;

/* Actor that turns toward a point on the course. */
typedef struct M761Walker_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M784MODELREC rec;
    /* 0x12 */ u8 unk12[0x20 - 0x12];
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 index;
    /* 0x3C */ u8 unk3C[0x50 - 0x3C];
    /* 0x50 */ u8 frozen;
    /* 0x51 */ u8 unk51[0x5C - 0x51];
    /* 0x5C */ M751DELEGATE state;
} M761WALKER;

/* Player (vtable 4F8) as far as the state machine goes. */
typedef struct M761Player_s {
    /* 0x000 */ M751OBJ obj;
    /* 0x010 */ u8 unk10[4];
    /* 0x014 */ M784MODELREC rec;
    /* 0x016 */ u8 unk16[0x28 - 0x16];
    /* 0x028 */ s16 charNo;
    /* 0x02A */ u8 unk2A[2];
    /* 0x02C */ s32 no; /* player number */
    /* 0x030 */ s32 side;
    /* 0x034 */ M745CTL *pad; /* human or COM controller */
    /* 0x038 */ Vec pos;
    /* 0x044 */ Vec rot;
    /* 0x050 */ f32 unk50;
    /* 0x054 */ f32 vy;
    /* 0x058 */ f32 unk58;
    /* 0x05C */ u8 frozen;
    /* 0x05D */ u8 unk5D[0x60 - 0x5D];
    /* 0x060 */ f32 unk60;
    /* 0x064 */ f32 unk64;
    /* 0x068 */ f32 unk68;
    /* 0x06C */ s32 flag6C;
    /* 0x070 */ u8 ready;
    /* 0x071 */ u8 goalDone;
    /* 0x072 */ u8 hold;
    /* 0x073 */ u8 unk73[0x74 - 0x73];
    /* 0x074 */ f32 phaseTime;
    /* 0x078 */ s32 phase;
    /* 0x07C */ f32 speed;
    /* 0x080 */ Vec shadowOff;
    /* 0x08C */ f32 splashTimer;
    /* 0x090 */ COLBODY_PARAM colParam;
    /* 0x0C0 */ s32 counter;
    /* 0x0C4 */ u8 busy;
    /* 0x0C5 */ u8 unkC5[0xCC - 0xC5];
    /* 0x0CC */ void *fx;
    /* 0x0D0 */ void *ring[6];
    /* 0x0E8 */ M751SHADOW *shadow;
    /* 0x0EC */ s32 ringIdx;
    /* 0x0F0 */ f32 ringTimer;
    /* 0x0F4 */ void *fx2;
    /* 0x0F8 */ M751LISTENER listenerA;
    /* 0x100 */ M751LISTENER listenerB;
    /* 0x108 */ M751DELEGATE state;
    /* 0x114 */ s32 stateNo;
    /* 0x118 */ s32 mot;
} M761PLAYER;

typedef struct M761ComPad_s {
    /* 0x00 */ void **vtbl;
    /* 0x04 */ M745PADIN in;
    /* 0x18 */ u8 unk18[8];
    /* 0x20 */ M761PLAYER *player;
    /* 0x24 */ s32 dif; /* index into the time limit table rodata_30 */
    /* 0x28 */ Vec target;
    /* 0x34 */ f32 timer;
    /* 0x38 */ u8 mode; /* 1 = steer toward a world target */
    /* 0x3C */ M751DELEGATE state; /* data_30[stateNo]: 0 idle, 1 drive */
    /* 0x48 */ s32 stateNo;
    /* 0x4C */ M751LISTENER listener;
} M761COMPAD;
typedef struct M761HumPad_s {
    /* 0x00 */ void **vtbl;
    /* 0x04 */ M745PADIN in;
    /* 0x18 */ u8 unk18[8];
    /* 0x20 */ M761PLAYER *player;
    /* 0x24 */ s32 pad; /* pad port of the player */
} M761HUMPAD;

/* Resources (bss_10): sprite animations 0x8B0006-0x8B000C in anims, three more vectors, and the effect models. */
typedef struct M761Res_s {
    /* 0x00 */ void **vtbl; /* data_140 */
    /* 0x04 */ M751INTVEC anims;
    /* 0x10 */ M751INTVEC models;
    /* 0x1C */ M751INTVEC vecA; /* Vec elements, filled by fn_1_6904 */
    /* 0x28 */ M751INTVEC vecB; /* s32 elements, filled by fn_1_6904 */
} M761RES;

typedef struct M761Scroll_s {
    /* 0x00 */ u8 unk0[0x40];
    /* 0x40 */ f32 uv[3];
} M761SCROLL;

/* Resources + effect holder created by the game constructor (0x68 bytes). */
typedef struct M761Holder_s {
    /* 0x00 */ void *hub;
    /* 0x04 */ u8 reg[0x30];
    /* 0x34 */ M761RES res;
} M761HOLDER;
/* Timer wrapper (tail.c): holds the MgTimer. */
typedef struct M761Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M761TIMER;
/* Game object (0x378 bytes): shell + thread + holder + result + race timer. */
typedef struct M761Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* thread wrapper: vtable at +0x30, OSThread at +0x38 */
    /* 0x368 */ M761HOLDER *holder;
    /* 0x36C */ s32 winSide; /* 0/1 = winning side, -1 = draw */
    /* 0x370 */ M761TIMER timer;
    /* 0x374 */ u8 pad374[4];
} M761GAME;


/* Look-at NPC (vtable 20C, size 0x60): model 0x8B0010 that turns toward the midpoint of the two players. */
typedef struct M761Npc_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ u8 mdl[0x10]; /* model object created by fn_1_285D8 */
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ s32 mot;
    /* 0x3C */ f32 t;
    /* 0x40 */ f32 u;
    /* 0x44 */ M751SHADOW *shadow;
    /* 0x48 */ u8 frozen;
    /* 0x49 */ u8 pad49[3];
    /* 0x4C */ M751LISTENER listener;
    /* 0x54 */ M751DELEGATE state;
} M761NPC;

#define M761_LISTEN(lst, dlg, self, key, fn) \
    do { \
        M751DELEGATE m = (dlg); \
        M751DELEGATE m2 = m; \
        M751DELEGATE m3 = m2; \
        M751DELEGATE *p3 = &m3; \
        M751BOUND b; \
        M751BOUND *pb; \
        M751BOUND *pb2; \
        M751BOUND *pb3; \
        *(M751DELEGATE *)&b.mfn = *p3; \
        pb = &b; \
        b.obj = (self); \
        pb2 = &b; \
        pb3 = &b; \
        fn((lst), (void *)pb3, (key)); \
    } while (0)

/* Delegate copy helper: copy a ptmf constant into a delegate, return the destination. */
static M751DELEGATE *M751_PtmfSet(M751DELEGATE *dst, M751DELEGATE f)
{
    *dst = f;
    return dst;
}

/* Listener registration as m751 has it (M751_LISTEN). */
#define M761_LISTEN_INL(reg, ptmf, self, key, fn)     {         M751BOUND b;         M751DELEGATE m3;         M751DELEGATE m = (ptmf);         M751BOUND *pb;         M751DELEGATE *p3;         M751BOUND *pb2;         M751BOUND *pb3;         M751_PtmfSet(&m3, m);         p3 = &m3;         *(M751DELEGATE *)&b.mfn = m3;         pb = &b;         b.obj = (self);         pb2 = &b;         pb3 = &b;         (void)p3; /* MATCH HACK */         (void)pb;         (void)pb;         (void)pb2;         fn((reg), (void *)pb3, (key));     }

/* The same for fn_1_CC30, whose saved registers are all taken: every temp lives on the stack, so the objects,
 * the by-value copies and the pointer temps are declared at function level in the target's slot order (m751 fn_1_DFF0). */
#define M761_LISTEN_OBJS(k) M751BOUND b##k; M751DELEGATE m3_##k; M751DELEGATE m##k
#define M761_LISTEN_PTRS(k) M751DELEGATE *p3_##k; M751BOUND *volatile pb##k; M751BOUND *pb2_##k; M751BOUND *pb3_##k
#define M761_LISTEN_RUN(k, reg, ptmf, self, key, fn)     m##k = (ptmf);     m2_##k = m##k;     m3_##k = m2_##k;     p3_##k = &m3_##k;     *(M751DELEGATE *)&b##k.mfn = m3_##k;     pb##k = &b##k;     pb##k; /* MATCH HACK */     b##k.obj = (self);     pb2_##k = &b##k;     pb3_##k = &b##k;     fn((reg), (M782BOUND *)pb3_##k, (key));

/* The same with the ptmf copied from m3 directly (as m751's M751_LISTEN_FLAT). */
#define M761_LISTEN_FLAT(lst, dlg, self, key, fn) \
    do { \
        M751BOUND b; \
        M751DELEGATE m3; \
        M751DELEGATE m = (dlg); \
        M751DELEGATE *p3; \
        M751BOUND *pb; \
        M751BOUND *pb2; \
        M751BOUND *pb3; \
        { \
            M751DELEGATE m2 = m; \
            m3 = m2; \
        } \
        p3 = &m3; \
        *(M751DELEGATE *)&b.mfn = m3; \
        pb = &b; \
        b.obj = (self); \
        pb2 = &b; \
        pb3 = &b; \
        fn((lst), (void *)pb3, (key)); \
    } while (0)


/* Two start or goal positions, one per side (copied from rodata as one block). */
typedef struct M761VecPair_s {
    /* 0x00 */ Vec v[2];
} M761VECPAIR;

typedef struct M761Water2_s {
    /* 0x00 */ u8 unk0[0x1C];
    /* 0x1C */ f32 scrollA;
    /* 0x20 */ f32 scrollB;
} M761WATER2;

/* Camera rig (vtable 32C..), size 0x68: one slot and a four stage intro sequence. */
typedef struct M761CamRig_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec up;
    /* 0x28 */ Vec target;
    /* 0x34 */ Vec goalPos;
    /* 0x40 */ Vec goalTarget;
    /* 0x4C */ s32 stage;
    /* 0x50 */ f32 t;
    /* 0x54 */ u8 ready; /* set when the intro is over */
    /* 0x55 */ u8 pad55[3];
    /* 0x58 */ M751LISTENER listener;
    /* 0x60 */ M751DELEGATE state;
} M761CAMRIG;


/* The function-local static state table of fn_1_D994, expanded in place. */
#define M761_SETSTATE(self, no)     do {         if (!lbl_1_bss_5C) {             lbl_1_data_4A4[0] = lbl_1_data_450;             lbl_1_data_4A4[1] = lbl_1_data_45C;             lbl_1_data_4A4[2] = lbl_1_data_468;             lbl_1_data_4A4[3] = lbl_1_data_474;             lbl_1_data_4A4[4] = lbl_1_data_480;             lbl_1_data_4A4[5] = lbl_1_data_48C;             lbl_1_data_4A4[6] = lbl_1_data_498;             lbl_1_bss_5C = 1;         }         (self)->state = lbl_1_data_4A4[(no)];         (self)->stateNo = (no);     } while (0)


extern void fn_1_FDC8(M761PLAYER *thisP);


/* Obstacle object (vtable 5C0, size 0xD4): a model copy that wanders around, with a shadow and effect objects. */
typedef struct M761Obst_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ u8 mdl[0x10]; /* model object (copy of the world template) */
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec rot;
    /* 0x38 */ Vec v38;
    /* 0x44 */ Vec v44;
    /* 0x50 */ f32 scale;
    /* 0x54 */ s32 mot;
    /* 0x58 */ f32 f58;
    /* 0x5C */ f32 f5c;
    /* 0x60 */ f32 f60;
    /* 0x64 */ M751SHADOW *shadow;
    /* 0x68 */ s32 idx;
    /* 0x6C */ u8 active;
    /* 0x6D */ u8 pad6D[3];
    /* 0x70 */ s32 type;
    /* 0x74 */ s32 s74;
    /* 0x78 */ f32 f78;
    /* 0x7C */ s32 parity;
    /* 0x80 */ s32 s80;
    /* 0x84 */ u8 b84;
    /* 0x85 */ u8 b85;
    /* 0x86 */ u8 pad86[2];
    /* 0x88 */ f32 f88;
    /* 0x8C */ void *ring[6];
    /* 0xA4 */ s32 sA4;
    /* 0xA8 */ f32 fA8;
    /* 0xAC */ void *fx;
    /* 0xB0 */ void *fx2;
    /* 0xB4 */ M751DELEGATE state;
    /* 0xC0 */ M751DELEGATE stateNext;
    /* 0xCC */ M751LISTENER listener;
} M761OBST;


#define M761_ABS(x) ((x) < 0 ? -(x) : (x))
/* Second effect (vtable C8, size 0x44): hook model drawn by fn_1_3B00, res anim 4. */
typedef struct M761Eff2_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ u8 unk18[0x30 - 0x18];
    /* 0x30 */ f32 f30;
    /* 0x34 */ u8 b34;
    /* 0x35 */ u8 pad35[3];
    /* 0x38 */ f32 f38;
    /* 0x3C */ f32 f3c;
    /* 0x40 */ u8 b40;
    /* 0x41 */ u8 pad41[3];
} M761EFF2;

/* Floating point classification (NaN and infinity checks). */
#define M761_HI(x) (*(int *)&(x))
inline s32 M761FpClassify(f32 value)
{
    switch (M761_HI(value) & 0x7F800000) {
    case 0x7F800000:
        if ((M761_HI(value) & 0x007FFFFF) != 0) {
            return 1;
        }
        return 2;
    case 0:
        if ((M761_HI(value) & 0x007FFFFF) != 0) {
            return 5;
        }
        return 3;
    }
    return 4;
}
#define M761_ISNAN(x) (M761FpClassify(x) == 1)
#define M761_ISINF(x) (M761FpClassify(x) == 2)

typedef struct M761World_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M784MODELREC rec;
    /* 0x14 */ M751INTVEC objs; /* M761OBST *, 20 of them */
} M761WORLD;


typedef struct M751RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

/* ---- prototypes ---- */
Vec *fn_1_10770(Vec *out, M761WORLD *thisP, s32 idx); /* struct return written out */
void fn_1_121A4(register M761OBST *thisP);
void fn_1_137AC(M761OBST *thisP);
void fn_1_134B8(M761OBST *thisP);
void fn_1_130DC(M761OBST *thisP);
void fn_1_12E90(M761OBST *thisP);
void fn_1_10B68(M761WORLD *thisP, s32 j);
void fn_1_107DC(M761WORLD *thisP, s32 j);
Vec fn_1_1116C(M761WORLD *thisP, s32 side, Vec *pos, u8 *hit);
Vec fn_1_114DC(M761WORLD *thisP, Vec *rnd, Vec *pos);
Vec fn_1_1189C(M761WORLD *thisP, Vec *from);
void fn_1_13B70(M761OBST *thisP);
void fn_1_13C78(M761OBST *thisP, Vec *p, Vec *r, f32 scale);
M761WORLD *fn_1_1023C(M761WORLD *thisP);
u8 fn_1_10E64(M761WORLD *thisP, M761PLAYER *pl);
u8 fn_1_10EFC(M761WORLD *world, M761OBST *ob, M761PLAYER *pl);
void fn_1_129D4(M761OBST *thisP, s32 no);
M761OBST *fn_1_11B78(M761OBST *thisP, M784MODELREC *tmpl, s32 idx, s32 type, s32 parity);
void fn_1_FDC8(M761PLAYER *thisP);
void fn_1_ED44(M761PLAYER *thisP);
M761SPOT *fn_1_9A98(M761SPOT *thisP, M784MODELREC *tmpl, s32 idx, Vec *pos, Vec *rot);
void fn_1_FF38(Vec *dst, Vec *src);
void fn_1_FF54(M761PLAYER *thisP, s32 side);
u8 fn_1_FF5C(M761PLAYER *thisP);
Vec fn_1_FF64(M761PLAYER *thisP);
void fn_1_FF80(M761PLAYER *thisP, Vec *pos);
Vec fn_1_FF9C(M761PLAYER *thisP);
u8 fn_1_FFB8(M761PLAYER *thisP);
u8 fn_1_FFC0(M761PLAYER *thisP);
s32 fn_1_FFC8(M761PLAYER *thisP);
void fn_1_FFD0(M761PLAYER *thisP, u8 busy);
void fn_1_0(M745CTL *thisP);
M751PAD *fn_1_80(M751PAD *thisP, M751RACER *racer);
void fn_1_CC(M761HUMPAD *thisP, M745PADIN *out);
M761COMPAD *fn_1_330(M761COMPAD *thisP, M761PLAYER *player, s32 dif);
M761COMPAD *fn_1_50C(M761COMPAD *thisP, s16 del);
void fn_1_584(M761COMPAD *thisP, s32 state);
void fn_1_62C(register M761COMPAD *thisP, M745PADIN *in);
void fn_1_67C(void);
void fn_1_107C(M751COMPAD *thisP);
void *fn_1_1120(void **thisP, s16 del);
void fn_1_1178(void);
void *fn_1_117C(void *thisP, s16 del);
void fn_1_11E8(M782BCAST *b, M782BOUND *bound, s32 key);
void *fn_1_1298(void **thisP, s16 del);
void *fn_1_12F0(void *thisP, s16 del);
void fn_1_135C(register M782FUNCTOR *fp, register void *ap);
M751TRAIL *fn_1_13A8(M751TRAIL *thisP);
M784SPOT *fn_1_142C(M784SPOT *thisP, s16 del);
void fn_1_14D0(void);
void fn_1_14D4(void *alloc, void *elem);
void fn_1_1500(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M751FX *fn_1_1544(M751FX *thisP, s32 cam);
M751SPRAY *fn_1_16F8(M751SPRAY *thisP, s16 del);
void fn_1_1758(M751FX *thisP, HU3D_PARTICLE_DATA *d);
void fn_1_1908(M751FX *thisP, Mtx mtx);
void fn_1_1C90(M751FX *thisP, Vec *pos, f32 scale);
void fn_1_1D04(M751FX *thisP, Vec *pos);
void fn_1_1F0C(M741EMITTER *e, f32 speed);
void fn_1_1F14(u8 *obj);
void fn_1_1F20(M751SPRAY *thisP, s32 cam);
void fn_1_1F5C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M751FX *fn_1_1FA0(M751FX *thisP);
M751SPRAY *fn_1_214C(M751SPRAY *thisP, s16 del);
void fn_1_21AC(M751FX *thisP, HU3D_PARTICLE_DATA *d);
void fn_1_2378(M751FX *thisP, Mtx mtx);
void fn_1_2570(M751FX *thisP, Vec *pos, f32 scale);
void fn_1_27CC(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M751FXOBJ *fn_1_2810(M751FXOBJ *thisP, s32 cam, Vec *pos, Vec *size, Vec *rot);
M784PARTICLE *fn_1_2A28(M784PARTICLE *thisP, s16 del);
void fn_1_2AA0(void);
void fn_1_2AA4(M751FXOBJ *thisP, HU3D_PARTICLE_DATA *d);
void fn_1_2C94(M751FXOBJ *thisP, Mtx mtx);
void fn_1_3030(M751FXOBJ *thisP, Vec *pos);
void fn_1_3278(u8 *obj);
void fn_1_3284(M751FXOBJ *thisP, s32 cam);
void fn_1_32C0(HU3D_MODEL *model, Mtx mtx);
M751RIPPLE *fn_1_32F8(M751RIPPLE *thisP);
M784MODELREC *fn_1_33D4(M784MODELREC *r, s16 del);
void *fn_1_3434(void *obj, s16 del);
void fn_1_34BC(M751RIPPLE *thisP, Vec *pos, Vec *rot);
void fn_1_352C(M751SHADOW *thisP, s32 cam);
void fn_1_3564(u8 *obj);
void fn_1_3570(M741EMITTER *e, f32 speed);
void fn_1_3578(M751RIPPLE *thisP);
void fn_1_35D4(M751RIPPLE *thisP, Mtx cam);
void fn_1_3B00(HU3D_MODEL *model, Mtx mtx);
M761EFF2 *fn_1_3B38(M761EFF2 *thisP);
void *fn_1_3C24(void *obj, s16 del);
void fn_1_3CAC(M751RIPPLE *thisP, Vec *pos, Vec *rot, f32 alpha);
void fn_1_3D10(M751SHADOW *thisP, s32 cam);
void fn_1_3D48(M741EMITTER *e, f32 speed);
void fn_1_3D50(u8 *obj);
void fn_1_3D5C(M741EMITTER *e, f32 speed);
void fn_1_3D64(M751RIPPLE *thisP);
void fn_1_3DC0(M761WAKE *thisP, Mtx cam);
void fn_1_42A0(HU3D_MODEL *model, Mtx mtx);
M751RINGS *fn_1_42D8(M751RINGS *thisP, s32 cam, Vec *pos, Vec *rot, Vec *size);
void *fn_1_4438(void *obj, s16 del);
void fn_1_454C(M751RINGS *thisP, Mtx cam);
void fn_1_4A08(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
M751SPRAY *fn_1_4A4C(M751SPRAY *thisP);
M751SPRAY *fn_1_4C20(M751SPRAY *thisP, s16 del);
void fn_1_4C80(M751SPRAY *thisP, HU3D_PARTICLE_DATA *d);
void fn_1_4E18(M751SPRAY *thisP, Mtx mtx);
void fn_1_5154(M751SPRAY *thisP, Vec *pos);
void fn_1_51BC(M751SPRAY *thisP, Vec *vel);
void fn_1_51D8(M751SPRAY *thisP, Vec *pos);
void fn_1_53C8(u8 *obj);
void fn_1_53D4(M751SPRAY *thisP, s32 cam);
void fn_1_5410(HU3D_MODEL *model, Mtx mtx);
M751SHADOW *fn_1_5448(M751SHADOW *thisP, s32 cam, f32 size, s32 layer);
void *fn_1_5568(void *obj, s16 del);
void fn_1_55F0(Vec *dst, Vec *src);
void fn_1_560C(M751SHADOW *thisP, s32 cam);
void fn_1_5644(M741EMITTER *e, f32 speed);
void fn_1_564C(u8 *thisP, s32 layer);
void fn_1_5684(void);
void fn_1_5688(M751SHADOW *thisP, u8 show);
void fn_1_56DC(M741EMITTER *e, f32 speed);
void fn_1_56E4(M751SHADOW *thisP, Mtx cam);
M784MARK *fn_1_5ACC(M784MARK *thisP, s16 del);
ANIMDATA *fn_1_5B64(s32 dataNum);
M784INTVEC *fn_1_5F88(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_601C(M784INTVEC *thisP, s16 del);
void *fn_1_60A8(void *p, s16 del);
void *fn_1_6108(void *obj, s16 del);
M784INTVEC *fn_1_6160(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_61F4(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_6280(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_6314(M784INTVEC *thisP, s16 del);
M761RES *fn_1_63A0(M761RES *thisP, s16 del);
void fn_1_65A0(void *data);
void fn_1_65E4(void *data);
void fn_1_67B8(M751RES *thisP);
void fn_1_6904(M761RES *thisP);
Vec fn_1_6C4C(M761RES *thisP, s32 i);
f32 fn_1_6C90(M761RES *thisP, s32 i);
s32 fn_1_6CCC(M761RES *thisP);
void fn_1_6CE8(void *res);
void fn_1_6CEC(void *res);
void fn_1_6CF0(M782WORLD *w, M782EVENT *ev);
void fn_1_6D68(void *w, void *ev);
M784INTVEC *fn_1_6D90(M784INTVEC *thisP, s16 del);
void VecInsert(M784INTVEC *vec, s32 *pos, u32 n, s32 *val);
void fn_1_71CC(M783VEC *v, Vec *pos, u32 n, Vec *val);
M784VEC *fn_1_777C(M784VEC *v, s16 del);
void fn_1_7808(M783INTVEC *v);
M784TIMER *fn_1_7864(M784TIMER *thisP, s16 del);
void fn_1_78C0(M782VEC *v);
void fn_1_7B60(M751GAME *thisP);
void Game_Update(M784GAME *game);
M784INTVEC *fn_1_7FBC(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_8050(M784INTVEC *thisP, s16 del);
void fn_1_828C(void);
u8 **fn_1_8290(u8 **thisP, s16 del);
f64 SecToFramesF(f64 sec);
s32 SecToFrames(s32 sec);
void fn_1_8338(void);
void fn_1_8670(M751STARTER *thisP, u32 mot, u8 loop, f32 start, f32 shift);
M751FAN *fn_1_86FC(M751FAN *thisP, s16 del);
void fn_1_8A04(void);
void fn_1_8A08(M761NPC *thisP);
void fn_1_8AF8(M761NPC *thisP);
void fn_1_8C04(M761NPC *thisP);
void fn_1_8D88(M761NPC *thisP, M751EVENT *ev);
void fn_1_8EA4(M782BCAST *b, M782BOUND *bound, s32 key);
void *fn_1_8F54(void *thisP, s16 del);
void fn_1_8FC0(register M782FUNCTOR *fp, register void *ap);
M751COURSE *fn_1_900C(M751COURSE *thisP);
M751COURSE *fn_1_904C(M751COURSE *thisP, s16 del);
void fn_1_90B0(M751COURSE *thisP, s32 i, void *racer);
void *fn_1_90BC(M751COURSE *thisP, s32 i);
s32 fn_1_90C8(M751COURSE *thisP, s32 dif);
Vec fn_1_9118(M751COURSE *thisP, s32 dif, s32 idx);
s32 fn_1_9244(M751COURSE *thisP, s32 dif, Vec *pos, Vec *prev, Vec *next);
M784TIMER *fn_1_95C8(M784TIMER *thisP, s16 del);
M751SPOTS *fn_1_9624(M751SPOTS *thisP);
M751PATH *fn_1_9948(M751PATH *thisP, s16 del);
void fn_1_9A0C(void);
Vec fn_1_9A10(M751SPOTS *thisP, s32 i);
Vec fn_1_9A54(M751SPOTS *thisP, s32 i);
void fn_1_9DA8(M761SPOT *thisP, u32 mot, u8 loop, f32 start, f32 shift);
M751FAN *fn_1_9E34(M751FAN *thisP, s16 del);
void fn_1_9EB0(register M761SPOT *thisP);
void fn_1_A0B4(void);
void fn_1_A1E0(M761SPOT *thisP);
void fn_1_A2EC(M761SPOT *thisP);
void fn_1_A48C(M761SPOT *thisP, M751EVENT *ev);
M784TIMER *fn_1_A578(M784TIMER *thisP, s16 del);
void fn_1_A5D4(M782BCAST *b, M782BOUND *bound, s32 key);
void fn_1_A684(register M782FUNCTOR *fp, register void *ap);
void *fn_1_A6D0(void *thisP, s16 del);
void fn_1_A79C(void);
void fn_1_AC40(register M737CAMOBJ *thisP);
void fn_1_AC94(void);
void fn_1_AF1C(M737CAMOBJ *thisP);
void fn_1_AF50(void);
f32 fn_1_AF54(M761CAMRIG *thisP, Vec *pos);
void fn_1_B104(M784CTRL *thisP);
void fn_1_B30C(M761CAMRIG *thisP, f32 t);
M782WHEEL *fn_1_B3E4(M782WHEEL *w, s16 del);
M784TIMER *fn_1_B46C(M784TIMER *thisP, s16 del);
void fn_1_B4C8(M782BCAST *b, M782BOUND *bound, s32 key);
void *fn_1_B578(void *thisP, s16 del);
void fn_1_B5E4(register M782FUNCTOR *fp, register void *ap);
M737SHADOW *fn_1_B630(M737SHADOW *thisP);
M784INTVEC *fn_1_B78C(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_B820(M784INTVEC *thisP, s16 del);
M751GRAB *fn_1_B8AC(M751GRAB *thisP, s16 del);
void fn_1_BA08(void);
void fn_1_BA0C(M737SHADOW *thisP, Mtx mtx);
M751PATH *fn_1_BB1C(M751PATH *thisP);
M751PATH *fn_1_BD10(M751PATH *thisP, s16 del);
s32 fn_1_BDF8(void);
void fn_1_BE1C(M751PATH *thisP);
Vec fn_1_BE2C(M751PATH *thisP, Vec *pos);
s32 fn_1_BF64(M751PATH *thisP, Vec *pos, Vec *prev, Vec *next);
M751WATER *fn_1_C084(M751WATER *thisP, s32 side);
void *fn_1_C2CC(void *obj, s16 del);
void fn_1_C354(void *thisP, s32 model, f32 r, f32 g, f32 b);
void fn_1_C504(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
void fn_1_C544(M751WATER *thisP, HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
M784INTVEC *fn_1_C980(M784INTVEC *thisP, s16 del);
void fn_1_CA04(M751BYTEVEC *v, u32 n, s8 *val);
M784TIMER *fn_1_CB0C(M784TIMER *thisP, s16 del);
void *fn_1_CB68(M761PLAYER *racer, s32 player);
M761PLAYER *fn_1_D504(M761PLAYER *thisP, s16 del);
void fn_1_D61C(M761PLAYER *thisP);
void fn_1_D6E4(M761REC *thisP, void *dst);
void fn_1_D994(M761PLAYER *thisP, s32 no);
void fn_1_DDB0(M761PLAYER *thisP);
void fn_1_E5E4(void);
void fn_1_EDC0(M761PLAYER *thisP);
void fn_1_F2F0(void);
void fn_1_F2F4(M761PLAYER *thisP, u32 mot, u8 loop, f32 blend);
void fn_1_F394(M761PLAYER *thisP);
void fn_1_F500(M761PLAYER *thisP);
void fn_1_F69C(M761PLAYER *thisP);
void fn_1_FC10(M761PLAYER *thisP, M751EVENT *ev);
void fn_1_FD80(M761WARN *thisP);
M784CTRLHOLDER *fn_1_FFD8(M784CTRLHOLDER *thisP, s16 del);
void fn_1_10054(M782BCAST *b, M782BOUND *bound, s32 key);
void *fn_1_10104(void *thisP, s16 del);
void fn_1_10170(register M782FUNCTOR *fp, register void *ap);
void fn_1_101BC(void);
M784INTVEC *fn_1_10550(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_105E4(M784INTVEC *thisP, s16 del);
M761WORLD *fn_1_10670(M761WORLD *thisP, s16 del);
void fn_1_1076C(void);
void fn_1_12040(M761OBST *thisP, u32 mot, u8 loop);
M761OBST *fn_1_120D4(M761OBST *thisP, s16 del);
void fn_1_12904(void);
void fn_1_12CB4(register M761OBST *thisP);
void fn_1_13B2C(M784CTRL *thisP);
void *fn_1_13DC4(void *thisP, s16 del);
M784TIMER *fn_1_13E30(M784TIMER *thisP, s16 del);
void fn_1_13E8C(M782BCAST *b, M782BOUND *bound, s32 key);
void fn_1_13F3C(register M782FUNCTOR *fp, register void *ap);
void fn_1_13F88(s32 *arr, s32 n);
void fn_1_1403C(s32 *out);
void fn_1_14118(s32 *out);
void fn_1_141F4(s32 *out);
void fn_1_142D0(s32 *out);
void fn_1_1438C(s32 *first, s32 *last);
void fn_1_145F0(s32 *a, s32 *b, s32 *c);
s32 *fn_1_146E0(s32 *first, s32 *last, M751PIVOTPRED *pred);
s32 *fn_1_14A0C(s32 *first, s32 *last, M751PIVOTPRED *pred);
void fn_1_14DF4(s32 *first, s32 *last);
HU3D_CAMERA *fn_1_14E94(u16 mask);
M784SNDVIEW *fn_1_14EF8(u16 mask);
f32 fn_1_14F5C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view);
s32 fn_1_150B0(f32 dist);
s16 fn_1_151A4(f32 *x, s32 *range);
s32 fn_1_15294(s32 id);
void fn_1_152BC(s32 id);
void fn_1_152E4(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_15310(void);
void fn_1_15314(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_15374(s32 layout);
s32 fn_1_1579C(u16 mask, Vec *pos);
s16 fn_1_15920(u16 mask, Vec *pos);
void fn_1_15BB8(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_15F98(u16 mask, s32 id, Vec *pos);
void fn_1_16258(u16 mask, s32 id, Vec *pos, u16 delay);
s32 fn_1_16520(u16 mask, s32 id, Vec *pos);
void fn_1_16918(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_16D18(u16 mask, s32 id, Vec *pos);
void fn_1_16FE8(u16 mask, s32 id, Vec *pos);
s32 fn_1_172A8(u16 mask, s32 id, Vec *pos);
void fn_1_17448(u16 mask, s32 charNo, Vec *pos);
void fn_1_175E0(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_17A2C(s32 id, s16 pitch);
void fn_1_17A64(void);
SPRCACHE *fn_1_17AE4(SPRCACHE *m, s16 del);
void fn_1_17B68(void);
ANIMDATA *fn_1_17C04(s32 id);
void fn_1_17CC4(void);
void fn_1_17D44(void);
void fn_1_17DE0(s32 *ids, s32 count);
ANIMDATA *fn_1_17ED0(s32 id);
void fn_1_17FAC(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
REGMAP *fn_1_180F4(REGMAP *m, s16 del);
RPAIR *fn_1_18170(RMAP *m, s32 *key);
void fn_1_18298(SPRNODE **volatile out, SPRCACHE *m, s32 *key);
void fn_1_183A4(FNSET *s, FNNODE *n);
void *fn_1_18804(void *p);
void *fn_1_1880C(void *p);
void fn_1_18810(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_18850(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_189B8(SPRNODE *x, SPRNODE *root);
void fn_1_18DF8(SPRNODE *x, SPRNODE **root);
void fn_1_18EC0(SPRNODE *x, SPRNODE **root);
M784TIMER *fn_1_18F88(M784TIMER *thisP, s16 del);
void fn_1_18FE4(void *p);
void fn_1_18FE8(void *p);
void fn_1_18FEC(void *alloc, void *p, s32 n);
void fn_1_19014(void *alloc, void *p);
void *fn_1_19018(s32 size);
void fn_1_1909C(void);
asm s32 __ptmf_test(M751DELEGATE *m);
asm s32 fn_1_19198(M751DELEGATE *a, M751DELEGATE *b);
M784DELEGATE *fn_1_1928C(s32 adj, M784DELEGATE *src, M784DELEGATE *dst);
void *OpNew(u32 size);
void *fn_1_19330(u32 size);
void OpDelete(void *ptr);
void fn_1_19414(void *ptr);
void *fn_1_19478(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_1950C(void *volatile mem, s32 size);
void fn_1_1955C(OPHEAP *h, void *p);
void fn_1_19640(OPHEAP *h, HEAPBLK *blk);
void fn_1_19684(OPHEAP *h, void *base0, s32 size);
void *fn_1_196FC(OPHEAP *h, u32 n);
HEAPBLK *fn_1_19764(OPHEAP *h, s32 size);
void fn_1_197BC(M784LOOK *look, f32 pitch, f32 yaw);
void fn_1_19880(M784LOOK *look, f32 pitch);
void fn_1_19AD8(M784LOOK *look, f32 roll);
void fn_1_19B44(M784LOOK *look);
void fn_1_19BA0(M784LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_19C48(M784LOOK *look, Mtx m);
void fn_1_19C9C(M784LOOK *look, Vec *v);
void fn_1_19D04(M784LOOK *look, Vec *d);
void fn_1_19D58(void *p);
void fn_1_19DEC(M784LOOK *look, Vec *pos);
void fn_1_19E58(M784LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_19F10(M784CAMENT *e, u16 bit);
void fn_1_19F50(M784CAMENT *e, u16 bit);
void fn_1_19F90(M784LOOK *look);
f32 fn_1_19FC8(M784LOOK *look, void *b, M784VEC *list);
M784SOLVE *fn_1_1A094(M784SOLVE *s, s16 del);
f32 fn_1_1A160(M784LOOK *look, void *b, void *target);
M784INTVEC *fn_1_1A29C(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_1A330(M784INTVEC *thisP, s16 del);
void fn_1_1A3BC(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr);
s32 fn_1_1A44C(M784SOLVE *s, M784LOOK *look, M784VEC *arr);
void fn_1_1A614(M783SOLVE *s, void *b);
void fn_1_1A7B4(M783SOLVE *s);
void fn_1_1AA8C(M784SOLVE *s);
void fn_1_1AB60(M784SOLVE *s, void *b);
void fn_1_1AE70(M784SOLVE *s, M784LOOK *look);
void fn_1_1AF38(M784VPORT *v);
void fn_1_1AFCC(M784VPORT *v, u16 bit);
void fn_1_1B044(M784VPORT *v, u16 bit);
void fn_1_1B09C(M783VEC *v, u32 n, s32 *valp);
void fn_1_1B194(M783VEC *v, u32 n);
void fn_1_1B2C8(M784VEC *v, u32 n);
M784CAMMOTION *fn_1_1B4EC(M784CAMMOTION *thisP, s32 dataNum, u16 bit);
M784CAMMOTION *fn_1_1B584(M784CAMMOTION *thisP, s16 del);
void fn_1_1B614(M784CAMMOTION *thisP, u16 bit);
void fn_1_1B6A0(M784CAMMOTION *thisP, u16 bit);
void fn_1_1B6FC(M784CAMMOTION *thisP);
s32 fn_1_1B750(M784CAMMOTION *thisP);
f32 fn_1_1B784(M784CAMMOTION *thisP);
void fn_1_1B7FC(M784CAMMOTION *thisP);
M784MODELREC *fn_1_1B86C(M784MODELREC *thisP, s16 del);
M784CHAR *fn_1_1B8C4(M784CHAR *c, s32 id, s32 arg);
void *fn_1_1B950(void *p, s16 del);
void *fn_1_1B9B0(void *obj, s16 del);
void fn_1_1BA08(M782CHAR *c);
M784CHAR *fn_1_1BA60(M784CHAR *c, s16 del);
void fn_1_1BB74(M784CHAR *c, s16 del, s32 id);
void fn_1_1BBB8(M784CHAR *c, u32 key);
void fn_1_1BC48(M784CHAR *c, u32 *keys, s32 n);
void fn_1_1BD00(M784CHAR *c, u32 key, u32 attr);
void fn_1_1BDD0(void *model, s32 anim, f32 a, f32 b, s32 flags);
void fn_1_1BEC0(M784CHAR *c, u32 key, u16 attr);
void fn_1_1BEFC(M784CHAR *c, f32 time);
f32 fn_1_1BF38(M784CHAR *c);
f32 fn_1_1BFA4(M784CHAR *c);
u8 fn_1_1BFD8(M784CHAR *c);
s32 fn_1_1C01C(M784CHAR *c);
void fn_1_1C058(M784CHAR *c, u32 key);
void fn_1_1C0AC(M784CHAR *c);
void fn_1_1C0F4(M784CHAR *c);
u32 fn_1_1C13C(M784MOTENT *e, u32 key);
s16 fn_1_1C150(M784CHAR *c, u32 key);
void fn_1_1C2E4(M783MOTENT *it, M783MOTENT *last, M783KILLFN *f);
void fn_1_1C35C(M783CHARMOTVEC *v, M783MOTENT *volatile pos, u32 n, M783MOTENT *val);
M784VEC *fn_1_1C994(M784VEC *v, s16 del);
void fn_1_1CA20(M784VEC *vp);
M784EVHUB *fn_1_1CA7C(M784EVHUB *p);
void *fn_1_1CB34(void *p, s16 del);
void *fn_1_1CB9C(void *p, s16 del);
void *fn_1_1CBFC(void *obj, s16 del);
SPRCACHE *fn_1_1CC54(SPRCACHE *m, s16 del);
u8 *fn_1_1CCD8(u8 *p, s16 del);
void fn_1_1CDA4(EVMAP *m, s32 key, M784FUNCTOR *f);
EVPAIR *fn_1_1CF50(EVPAIR *p, s16 del);
EVPAIR *fn_1_1CFE4(EVPAIR *p, s16 del);
void fn_1_1D078(EVMAP *m, M784FUNCTOR *f);
void *fn_1_1D108(void *self);
void *fn_1_1D1DC(void *self, s16 del);
void fn_1_1D2E0(void);
void fn_1_1D3B0(M784EVHUB *volatile hub, M784EVMSG *msg);
s32 fn_1_1D578(M784FUNCTOR *f, void *arg);
void fn_1_1D5B8(M784EVMSG *msg, f32 delay);
void fn_1_1D834(void *p);
void *fn_1_1D850(void *p, s16 del);
void fn_1_1D93C(void *f, s32 key);
void fn_1_1D990(s32 volatile a, s32 volatile b, s32 *volatile c, f32 delay);
void SeqLog(s32 a, s32 b, f32 delay);
REGMAP *fn_1_1DF0C(REGMAP *m, s16 del);
REGMAP *fn_1_1DF88(REGMAP *m, s16 del);
u8 fn_1_1E004(FNSET *s, M784FUNCTOR **key);
void fn_1_1E0A0(EVNODE **volatile out, EVMAP *m, s32 *key);
void fn_1_1E1AC(void *itp);
void fn_1_1E264(EVMAP *m, EVNODE *n);
void *fn_1_1EA2C(void *p);
void *fn_1_1EA34(void *p);
void *fn_1_1EA38(void *p);
void *fn_1_1EA40(void *p);
REGINS *fn_1_1EA44(REGINS *out, REGMAP_737 *m, REGPAIR_737 *pair);
void fn_1_1EB98(void *pv, u8 *a, u8 *b);
void fn_1_1EBD8(FNSET *s, FNNODE *n);
FNINS *fn_1_1F038(FNINS *out, FNSET *s, M784FUNCTOR **key);
FNSET_737 *fn_1_1F174(FNSET_737 *dst, FNSET_737 *src);
void fn_1_1F278(FNSET *s, u8 *a, u8 *b);
void fn_1_1F2B8(FNNODE **volatile out, FNSET *s, M784FUNCTOR **key);
EVNODE *fn_1_1F3A0(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_1F4E0(FNSET *s, FNNODE *parent, u8 left, u8 upd, M784FUNCTOR **key);
FNNODE_783 *fn_1_1F62C(FNSET_783 *dst, FNNODE_783 *src);
void fn_1_1FD1C(u32 *p, u8 red);
void fn_1_1FD48(FNNODE *n, u8 red);
u8 fn_1_1FD74(FNNODE *n);
void fn_1_1FDA4(u32 *p, u32 v);
void fn_1_1FDB8(FNSET *s, FNNODE **it);
void fn_1_1FEF4(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_20CD4(EVPAIR *out, s32 key, FNSET *set);
void *fn_1_20D2C(void *sv, s16 del);
M784TIMER *fn_1_20DB0(M784TIMER *thisP, s16 del);
f32 fn_1_20E0C(f32 x);
void fn_1_20E24(void *p);
void fn_1_20E28(void *p);
void *fn_1_20E2C(void *p);
void fn_1_20E30(void *p);
void fn_1_20E34(void *p);
void fn_1_20E38(void *alloc, void *p, s32 n);
void fn_1_20E60(void *alloc, void *p);
void fn_1_20E64(void *alloc, void *p, s32 n);
void fn_1_20E8C(void *alloc, void *elem);
void fn_1_20EB8(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_20F0C(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_20F58(FNSET *dst, FNSET *src);
void fn_1_20F94(void *alloc, s32 *dst, s32 *src);
void *fn_1_20FC8(void *alloc, u32 n, void *hint);
M784VEC *fn_1_2102C(M784VEC *v, s16 del);
void fn_1_210B8(M784VEC *vp);
void fn_1_21114(M783PQ *q, M783QENT *first, M783QENT *volatile last, u8 *a);
void fn_1_21294(M761QVEC *v, M783QENT *volatile pos, u32 n, M783QENT *val);
void fn_1_21998(M784VEC *qv);
void fn_1_21A1C(M783PQ *qv, M783QENT *volatile ent);
void *fn_1_21AB0(M783PQ *v, u8 *volatile cmp, M783PQ *src);
void fn_1_21B94(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_21CBC(M783QENT *first, M783QENT *last, u8 *cmp);
void fn_1_21DE0(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_21F68(M783QENT *first, s32 len, s32 hole, M783QENT *val, u8 *cmp);
void *fn_1_22054(s32 size, void *p);
void fn_1_2205C(char *msg);
M782BCAST *fn_1_22098(M782BCAST *b, s32 arg);
M751LISTENER *fn_1_2212C(M751LISTENER *self, s16 del);
void fn_1_2226C(M782BCAST *b, M782FUNCTOR *f, s32 key);
void fn_1_222D4(M751LISTENER *b, s32 *ev);
void *fn_1_2237C(void **pp, s16 del);
SPRCACHE *fn_1_2241C(SPRCACHE *m, s16 del);
void fn_1_224A0(void *alloc, void *p, s32 n);
void fn_1_224C8(void *alloc, void *p);
REGMAP *fn_1_224CC(REGMAP *m, s16 del);
void fn_1_22548(BCNODE **out, BCMAP *m, s32 *key);
void fn_1_225E0(BCNODE **out, BCMAP *m, s32 *key);
void fn_1_22678(FNSET *s, FNNODE *n);
void *fn_1_22AD8(void *p);
void *fn_1_22AE0(void *p);
void fn_1_22AE4(BCNODE **out, BCMAP *m, BCPAIR *pair);
void fn_1_22BB8(REGMAP *m, u8 *a, u8 *b);
SPRNODE *fn_1_22BF8(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_22D60(void *p);
void fn_1_22D64(void *p);
M783OBJ *fn_1_22D68(M783OBJ *thisP, s32 volatile type);
void *fn_1_22DEC(void *obj, s16 del);
void *fn_1_22E44(void *obj, s16 del);
void *fn_1_22EB0(M783REG *thisP);
SPRCACHE *fn_1_22F3C(SPRCACHE *m, s16 del);
void *fn_1_22FC0(void *obj, s16 del);
void fn_1_231EC(M784REG *reg, M751OBJ *obj);
void fn_1_232D4(void *obj);
void fn_1_23308(M784REG *reg, REGPAIR *pair);
void fn_1_23474(void);
void fn_1_23624(s32 key, void (*fn)(void));
void fn_1_2372C(s32 key, void (*fn)(void));
LNODE_784 *fn_1_23834(s32 key);
s32 fn_1_238C0(s32 key);
void fn_1_239B4(s32 key, M784INTVEC *out);
REGMAP *fn_1_23AE4(REGMAP *m, s16 del);
SPRCACHE *fn_1_23B60(SPRCACHE *m, s16 del);
REGMAP *fn_1_23BE4(REGMAP *m, s16 del);
void fn_1_23C60(REGNODE **volatile out, REGMAP *m, s32 *key);
RPAIR *fn_1_23D6C(RMAP *m, s32 *key);
u8 fn_1_23E94(RMAP *m, s32 *key);
void fn_1_23FD8(REGNODE **volatile out, REGMAP *m, s32 *key);
void fn_1_240E4(FNSET *s, FNNODE *n);
void *fn_1_24544(void *p);
void *fn_1_2454C(void *p);
REGINS *fn_1_24550(REGINS *out, REGMAP_737 *m, REGPAIR_737 *pair);
void fn_1_246A4(REGMAP *m, u8 *a, u8 *b);
void fn_1_246E4(FNSET *s, FNNODE *n);
void *fn_1_24B44(void *p);
void *fn_1_24B4C(void *p);
REGINS *fn_1_24B50(REGINS *out, REGMAP_737 *m, REGPAIR_737 *pair);
void fn_1_24CA4(REGMAP *m, u8 *a, u8 *b);
REGNODE *fn_1_24CE4(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
REGNODE *fn_1_24E4C(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
void fn_1_24FB4(REGMAP *m, REGNODE **it);
M784TIMER *fn_1_250F0(M784TIMER *thisP, s16 del);
void fn_1_2514C(M782LNODE *head, void (*f)(void *));
void *fn_1_2523C(void *obj, s16 del);
void fn_1_25294(void *p);
void fn_1_25298(void *p);
void fn_1_2529C(void *p);
void fn_1_252A0(void *p);
void fn_1_252A4(void *alloc, void *p, s32 n);
void fn_1_252CC(void *alloc, void *p);
void fn_1_252D0(void *alloc, void *p, s32 n);
void fn_1_252F8(void *alloc, void *p);
void *fn_1_252FC(M784HOOK *thisP);
void *fn_1_25350(M784HOOK *thisP, s16 del);
void fn_1_253C4(HU3D_MODEL *model, Mtx *mtx);
void fn_1_25408(LNODE_784 *n);
void *fn_1_25414(LNODE_784 *n, s16 del);
void fn_1_25478(LNODE_784 *n);
void fn_1_2549C(LNODE_784 *n, LNODE_784 *pos);
void fn_1_254CC(LNODE_784 *n, LNODE_784 *pos);
void fn_1_254FC(LNODE_784 *thisP, LNODE_784 *other);
void fn_1_25584(LNODE_784 *thisP, LSNCMP cmp);
/* The list sort's node types as the C++ original has them: the links alone, and the node derived from them. */
#pragma cplusplus on
struct M751Links_s {
    struct M751LsnNode_s *next;
};
struct M751LsnNode_s : M751Links_s { };
#pragma cplusplus reset
typedef struct M751Links_s M751LINKS;
M751LINKS *fn_1_2563C(LSNCMP cmp, M751LINKS *head);
LSN *fn_1_25CE4(LSN *a);
LSN *fn_1_25D38(LSNCMP cmp, LSN *a, LSN *b);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *volatile shell, s32 objMax, s32 prio);
void GameShell_StartActor(GAMESHELL *volatile shell);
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
void GameShell_ShowRecord(s32 volatile record);
void WipeFadeIn(void);
void WipeFadeOut(void);
void GameShell_Finish(void);
void fn_1_2677C(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
M784TIMER *fn_1_26840(M784TIMER *thisP, s16 del);
void fn_1_2689C(void);
void fn_1_2691C(void);
void fn_1_26920(M784MODELREC *thisP);
M784MODELREC *fn_1_2699C(M784MODELREC *thisP, void *data);
M784MODELREC *fn_1_26A38(M784MODELREC *thisP, s32 dataNum);
void fn_1_26A7C(M784MODELREC *thisP, s32 dataNum);
void *fn_1_26B1C(M784MODELREC *thisP, void *fn);
s32 fn_1_26BB8(s32 n);
M784MODELREC *fn_1_26C24(M784MODELREC *thisP, s32 charNo, s32 kind);
M784MODELREC *fn_1_26D38(M784MODELREC *thisP, M784MODELREC *volatile src);
M784MODELREC *fn_1_26DE8(M784MODELREC *thisP, M784MODELREC *src);
s16 fn_1_26E9C(M784MODELREC *thisP, s16 id);
void fn_1_26EE4(M784MODELREC *thisP, s32 attr);
void fn_1_26F1C(M784MODELREC *thisP, s32 attr);
u32 fn_1_26F54(M784MODELREC *thisP);
void fn_1_26F88(M784MODELREC *thisP, f32 *src);
void fn_1_27004(M784MODELREC *thisP, Vec *v);
Vec *fn_1_2704C(M784MODELREC *thisP, Vec *v);
void fn_1_27094(M784MODELREC *thisP, Vec *v);
Vec *fn_1_270DC(M784MODELREC *thisP, Vec *v);
void fn_1_27124(M784MODELREC *thisP, f32 y);
f32 fn_1_27174(M784MODELREC *thisP);
void fn_1_271B0(M784MODELREC *thisP, Vec *v);
void fn_1_271F8(M784MODELREC *thisP, f32 s);
void fn_1_27240(M784MODELREC *thisP, f32 lvl);
void fn_1_27278(M784MODELREC *thisP, s16 layer);
void fn_1_272B0(M784MODELREC *thisP, u16 bit);
u8 fn_1_272E8(M784MODELREC *thisP, u16 bit);
void fn_1_27334(M782MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color);
void fn_1_2739C(M782MODEL *m, u8 dynamicF);
void fn_1_273E0(M784MODELREC *thisP, Vec *v);
void fn_1_27424(M784MODELREC *thisP, void *p);
Mtx *fn_1_27444(M784MODELREC *thisP);
void fn_1_27464(M784MODELREC *thisP, Mtx src);
void fn_1_274CC(M784MODELREC *thisP, char *objName, Mtx mtx);
M784NODE *fn_1_27510(M784MODELREC *thisP, const char *name);
void fn_1_2755C(M784MODELREC *thisP, M784VEC *out);
void fn_1_27608(M784MODELREC *thisP, M784VEC *out, char *name);
M784INTVEC *fn_1_276A0(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_27734(M784INTVEC *thisP, s16 del);
void fn_1_277C0(M784MODELREC *thisP, M784VEC *out, M784VEC *names);
void fn_1_2793C(M784MODELREC *thisP);
void fn_1_2796C(M784MODELREC *thisP, char *objName);
void fn_1_279D0(M784MODELREC *thisP, char *objName);
void fn_1_27A34(M784MODELREC *thisP);
void fn_1_27A64(M784MODELREC *thisP);
void fn_1_27A94(M784MODELREC *thisP, char *objName);
void fn_1_27ACC(M784MODELREC *thisP);
void fn_1_27AFC(M784MODELREC *thisP, char *objName);
void fn_1_27B60(M784MODELREC *thisP, char *objName);
void fn_1_27BC0(M784MODELREC *thisP, char *objName);
void fn_1_27C20(M784MODELREC *thisP, char *objName);
void fn_1_27CB4(M784MODELREC *thisP, char *objName);
Vec *fn_1_27D48(M784MODELREC *thisP, char *objName, Vec *out);
void fn_1_27D98(M784MODELREC *thisP, f32 t);
void fn_1_27DD0(M784MODELREC *thisP, f32 t);
void fn_1_27E08(M784MODELREC *thisP, f32 t);
void fn_1_27E40(M784MODELREC *thisP, f32 start, f32 end);
f32 fn_1_27EB8(M784MODELREC *thisP);
f32 fn_1_27F3C(M784MODELREC *thisP);
f32 fn_1_27F70(M784MODELREC *thisP);
f32 fn_1_27FA4(M784MODELREC *thisP);
f32 fn_1_27FD8(M784MODELREC *thisP);
f32 fn_1_2800C(M784MODELREC *thisP);
void fn_1_28040(M784MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_28148(M784MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_281E8(M784MODELREC *thisP);
s32 fn_1_28250(M784MODELREC *thisP);
u8 fn_1_28378(M784MODELREC *thisP);
void fn_1_283BC(M784MODELREC *thisP);
void fn_1_283EC(M784MODELREC *thisP);
void fn_1_2841C(M784MODELREC *thisP, char *objName, u32 attr);
void fn_1_2845C(M784MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_2849C(M784MODELREC *thisP);
void fn_1_284CC(M784MODELREC *thisP, char *objName, s16 dst);
void fn_1_28520(void);
void fn_1_28534(void);
void **fn_1_28548(M784VEC *v, void **it);
M777MODEL2 *fn_1_285D8(M777MODEL2 *m, M777MODEL *src);
void *fn_1_28644(void *p, s16 del);
void *fn_1_286A4(void *obj, s16 del);
M777MODEL2 *fn_1_286FC(M777MODEL2 *m, M777MODEL *src);
void *fn_1_28768(M777MODEL2 *m, s16 del);
void fn_1_287F4(M777MODEL2 *c, u32 key);
void fn_1_28890(M777MODEL2 *c, u32 *keys, s32 n);
void fn_1_28954(M777MODEL2 *c, u32 key, s32 attr);
void fn_1_28A48(M777MODEL2 *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_28B5C(M777MODEL2 *c, u32 key);
void fn_1_28BD4(M777MODEL2 *c, u32 key, u32 attr);
void fn_1_28CA4(M784CHAR *c, u32 key, u16 attr);
s32 fn_1_28CE0(M777MODEL2 *c);
u32 fn_1_28D24(M784MOTENT *e, u32 key);
s16 fn_1_28D38(M745MOTMODEL *c, u32 volatile key);
void fn_1_28EB4(M783CHARMOTVEC *v, M783MOTENT *volatile pos, u32 n, M783MOTENT *val);
M784VEC *fn_1_294EC(M784VEC *v, s16 del);
void fn_1_29578(M784VEC *vp);
void fn_1_295D4(M784MT *r, u32 seed);
void fn_1_29648(M784MT *r, u32 *key, u32 len);
u32 fn_1_2980C(M784MT *r);
u32 fn_1_29998(M784MT *r);
f32 fn_1_29B30(M784MT *r);
f32 fn_1_29CF4(M784MT *r);
f32 fn_1_29EB8(M784MT *r);
f64 fn_1_2A08C(M784MT *r);
f32 fn_1_2A404(M784MT *r);
void *fn_1_2A5D4(void *p, s32 slot, s32 arg);
void *fn_1_2A63C(void *p, s16 del);
void fn_1_2A694(M784CHROBJ *o, s32 slot);
s32 fn_1_2A69C(void *p);
s32 fn_1_2A704(void *p);
s16 fn_1_2A720(void *p);
s32 fn_1_2A73C(void *p);
s16 fn_1_2A768(void *p);
void fn_1_2A784(s32 *self, s32 type, s32 time);
s32 fn_1_2A854(void);
M784INTVEC *fn_1_2AA0C(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_2AAA0(M784INTVEC *thisP, s16 del);
s32 fn_1_2AB2C(void *p);
s32 fn_1_2ABDC(void *p);
s32 fn_1_2AC8C(void *p);
f32 fn_1_2AD3C(void *p);
f32 fn_1_2AE04(void *p);
f32 fn_1_2AECC(void *p);
f32 fn_1_2AF94(void *p);
f32 fn_1_2B05C(void *p);
f32 fn_1_2B124(void *p);
s32 fn_1_2B1EC(void *p);
s32 fn_1_2B298(void *p);
s32 fn_1_2B344(void *p);
s32 fn_1_2B3F0(M784CHROBJ *p);
s32 fn_1_2B49C(M784CHROBJ *p);
f32 fn_1_2B548(M784CHROBJ *o);
void fn_1_2B598(u8 v);
M784INTVEC *fn_1_2B5A8(M784INTVEC *thisP, s16 del);
void fn_1_2B62C(M777S16VEC *v, u32 n, u16 *valp);
void fn_1_2B728(M784S16VEC *vec, u16 *pos, u32 n, u16 *volatile val);
void RandSeed(u32 seed);
u32 RandNext(void);
s32 RandMod(s32 n);
f32 fn_1_2BB8C(void);
f32 fn_1_2BBB4(f32 scale);
f32 fn_1_2BBEC(f32 a, f32 b);
void fn_1_2BC3C(void);
/* unknown prototype: C_MTXLightPerspective <- m737DLL:C_MTXLightPerspective */
/* unknown prototype: C_MTXLookAt <- m784DLL:C_MTXLookAt */
/* unknown prototype: CharEffectWarnCreate <- m784DLL:Hu3DShadowPosSet */
/* unknown prototype: CharModelAttrReset <- m784DLL:CharModelAttrReset */
/* unknown prototype: CharModelAttrSet <- m784DLL:CharModelAttrSet */
/* unknown prototype: CharModelCreate <- m784DLL:CharModelCreate */
/* unknown prototype: CharModelHeightGet <- m784DLL:CharModelHeightGet */
/* unknown prototype: CharModelKill <- m784DLL:CharModelKill */
/* unknown prototype: CharModelVoiceFlagSet <- m784DLL:CharModelVoiceFlagSet */
/* unknown prototype: CharModelVoicePanSet <- m784DLL:HuAudFXPlayPan */
/* unknown prototype: CharModelVoiceVolSet <- m784DLL:CharModelVoiceVolSet */
/* unknown prototype: CharMotionCreate <- m784DLL:CharMotionCreate */
/* unknown prototype: CharMotionDataClose <- m784DLL:CharMotionDataClose */
/* unknown prototype: CharMotionEndCheck <- m784DLL:CharMotionEndCheck */
/* unknown prototype: CharMotionKill <- m784DLL:CharMotionKill */
/* unknown prototype: CharMotionMaxTimeGet <- m784DLL:CharMotionMaxTimeGet */
/* unknown prototype: CharMotionSet <- m784DLL:CharMotionSet */
/* unknown prototype: CharMotionShiftIDGet <- m784DLL:CharMotionShiftIDGet */
/* unknown prototype: CharMotionShiftSet <- m784DLL:CharMotionShiftSet */
/* unknown prototype: CharMotionShiftTimeGet <- m784DLL:CharMotionShiftTimeGet */
/* unknown prototype: CharMotionTimeGet <- m784DLL:CharMotionTimeGet */
/* unknown prototype: CharMotionTimeSet <- m784DLL:CharMotionTimeSet */
/* unknown prototype: ColMapActorParamSet <- m751DLL:ColMapActorParamSet */
/* unknown prototype: ColMapActorPosSet <- m751DLL:ColMapActorPosSet */
/* unknown prototype: ColMapInit <- m751DLL:ColMapAttrParamSet */
s16 GMesCreate(s16 mesNo, ...);
u8 GMesStatGet(s16 id);
/* unknown prototype: GXBegin <- m751DLL:GXBegin */
/* unknown prototype: GXClearVtxDesc <- m751DLL:GXClearVtxDesc */
/* unknown prototype: GXCopyTex <- m737DLL:GXCopyTex */
/* unknown prototype: GXGetTexBufferSize <- m737DLL:GXGetTexBufferSize */
/* unknown prototype: GXInitTexObj <- m737DLL:GXInitTexObj */
/* unknown prototype: GXInitTexObjLOD <- m737DLL:GXInitTexObjLOD */
/* unknown prototype: GXLoadTexMtxImm <- m737DLL:GXLoadTexMtxImm */
/* unknown prototype: GXLoadTexObj <- m751DLL:GXLoadTexObj */
/* unknown prototype: GXSetAlphaCompare <- m751DLL:GXSetAlphaCompare */
/* unknown prototype: GXSetAlphaUpdate <- m751DLL:GXSetAlphaUpdate */
/* unknown prototype: GXSetBlendMode <- m751DLL:GXSetBlendMode */
/* unknown prototype: GXSetChanCtrl <- m751DLL:GXSetChanCtrl */
/* unknown prototype: GXSetColorUpdate <- m751DLL:GXSetColorUpdate */
/* unknown prototype: GXSetCullMode <- m751DLL:GXSetCullMode */
/* unknown prototype: GXSetIndTexCoordScale <- m751DLL:GXSetIndTexCoordScale */
/* unknown prototype: GXSetIndTexMtx <- m751DLL:GXSetIndTexMtx */
/* unknown prototype: GXSetIndTexOrder <- m751DLL:GXSetIndTexOrder */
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
/* unknown prototype: GXSetTevIndWarp <- m751DLL:GXSetTevIndWarp */
/* unknown prototype: GXSetTevOrder <- m751DLL:GXSetTevOrder */
/* unknown prototype: GXSetTexCoordGen2 <- m751DLL:GXSetTexCoordGen2 */
/* unknown prototype: GXSetTexCoordScaleManually <- m751DLL:GXSetTexCoordScaleManually */
/* unknown prototype: GXSetTexCopyDst <- m737DLL:GXSetTexCopyDst */
/* unknown prototype: GXSetTexCopySrc <- m737DLL:GXSetTexCopySrc */
/* unknown prototype: GXSetVtxAttrFmt <- m751DLL:GXSetVtxAttrFmt */
/* unknown prototype: GXSetVtxDesc <- m751DLL:GXSetVtxDesc */
/* unknown prototype: GXSetZCompLoc <- m751DLL:GXSetZCompLoc */
/* unknown prototype: GXSetZMode <- m751DLL:GXSetZMode */
/* unknown prototype: GwCommon <- m784DLL:GwCommon */
/* unknown prototype: GwPlayer <- m784DLL:GwPlayer */
/* unknown prototype: GwPlayerConf <- m751DLL:GwPlayerConf */
/* unknown prototype: GwSystem <- m784DLL:GwSystem */
/* unknown prototype: Hu3DCamera <- m737DLL:Hu3DCamera */
/* unknown prototype: Hu3DCameraMotionOff <- m784DLL:Hu3DCameraMotionOff */
/* unknown prototype: Hu3DCameraMotionOn <- m784DLL:Hu3DCameraMotionOn */
/* unknown prototype: Hu3DCameraMotionStart <- m784DLL:Hu3DCameraMotionStart */
/* unknown prototype: Hu3DCameraPerspectiveGet <- m784DLL:Hu3DCameraPerspectiveGet */
/* unknown prototype: Hu3DCameraPerspectiveSet <- m784DLL:Hu3DCameraPerspectiveSet */
/* unknown prototype: Hu3DCameraPosGet <- m784DLL:Hu3DCameraPosGet */
/* unknown prototype: Hu3DCameraPosSetV <- m784DLL:Hu3DCameraPosSetV */
/* unknown prototype: Hu3DData <- m751DLL:Hu3DData */
/* unknown prototype: Hu3DGLightParamGet <- m782DLL:Hu3DGLightParamGet */
/* unknown prototype: Hu3DHookFuncCreate <- m784DLL:Hu3DHookFuncCreate */
/* unknown prototype: Hu3DJointMotion <- m777DLL:Hu3DJointMotion */
/* unknown prototype: Hu3DModelAttrGet <- m784DLL:Hu3DModelAttrGet */
/* unknown prototype: Hu3DModelAttrReset <- m751DLL:Hu3DModelAttrReset */
/* unknown prototype: Hu3DModelAttrSet <- m751DLL:Hu3DModelAttrSet */
/* unknown prototype: Hu3DModelCameraCreate <- m784DLL:Hu3DModelCameraCreate */
/* unknown prototype: Hu3DModelCameraInfoSet <- m784DLL:Hu3DModelCameraInfoSet */
/* unknown prototype: Hu3DModelCameraSet <- m751DLL:Hu3DModelCameraSet */
/* unknown prototype: Hu3DModelCreate <- m784DLL:Hu3DModelCreate */
/* unknown prototype: Hu3DModelHookReset <- m784DLL:Hu3DModelHookReset */
/* unknown prototype: Hu3DModelHookSet <- m784DLL:Hu3DModelHookSet */
/* unknown prototype: Hu3DModelKill <- m751DLL:Hu3DModelKill */
/* unknown prototype: Hu3DModelLayerSet <- m751DLL:Hu3DModelLayerSet */
/* unknown prototype: Hu3DModelLightIdGet <- m782DLL:Hu3DModelLightIdGet */
/* unknown prototype: Hu3DModelLightInfoSet <- m782DLL:Hu3DModelLightInfoSet */
/* unknown prototype: Hu3DModelLink <- m784DLL:Hu3DModelLink */
/* unknown prototype: Hu3DModelMatHookSet <- m751DLL:Hu3DModelMatHookSet */
/* unknown prototype: Hu3DModelMotionAttrGet <- m784DLL:Hu3DModelMotionAttrGet */
/* unknown prototype: Hu3DModelObjMtxGet <- m784DLL:Hu3DModelObjMtxGet */
/* unknown prototype: Hu3DModelObjPosGet <- m784DLL:Hu3DModelObjPosGet */
/* unknown prototype: Hu3DModelObjPtrGet <- m784DLL:Hu3DModelObjPtrGet */
/* unknown prototype: Hu3DModelPosGet <- m784DLL:Hu3DModelPosGet */
/* unknown prototype: Hu3DModelPosSet <- m751DLL:Hu3DModelPosSet */
/* unknown prototype: Hu3DModelPosSetV <- m751DLL:Hu3DModelPosSetV */
/* unknown prototype: Hu3DModelRotGet <- m784DLL:Hu3DModelRotGet */
/* unknown prototype: Hu3DModelRotSet <- m751DLL:Hu3DModelRotSet */
/* unknown prototype: Hu3DModelRotSetV <- m751DLL:Hu3DModelRotSetV */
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
/* unknown prototype: Hu3DMotionIDGet <- m784DLL:Hu3DMotionIDGet */
/* unknown prototype: Hu3DMotionKill <- m784DLL:Hu3DMotionKill */
/* unknown prototype: Hu3DMotionMaxTimeGet <- m784DLL:Hu3DMotionMaxTimeGet */
/* unknown prototype: Hu3DMotionNoMotSet <- m784DLL:Hu3DMotionNoMotSet */
/* unknown prototype: Hu3DMotionOverlayEndCheck <- m784DLL:Hu3DMotionOverlayEndCheck */
/* unknown prototype: Hu3DMotionOverlayMaxTimeGet <- m784DLL:Hu3DMotionOverlayMaxTimeGet */
/* unknown prototype: Hu3DMotionOverlayReset <- m784DLL:Hu3DMotionOverlayReset */
/* unknown prototype: Hu3DMotionOverlaySet <- m784DLL:Hu3DMotionOverlaySet */
/* unknown prototype: Hu3DMotionOverlaySpeedSet <- m777DLL:Hu3DMotionOverlaySpeedSet */
/* unknown prototype: Hu3DMotionOverlayTimeGet <- m784DLL:Hu3DMotionOverlayTimeGet */
/* unknown prototype: Hu3DMotionOverlayTimeSet <- m784DLL:Hu3DMotionOverlayTimeSet */
/* unknown prototype: Hu3DMotionSet <- m777DLL:Hu3DMotionSet */
/* unknown prototype: Hu3DMotionShapeIDGet <- m784DLL:Hu3DMotionShapeIDGet */
/* unknown prototype: Hu3DMotionShapeMaxTimeGet <- m784DLL:Hu3DMotionShapeMaxTimeGet */
/* unknown prototype: Hu3DMotionShapeSet <- m777DLL:Hu3DMotionShapeSet */
/* unknown prototype: Hu3DMotionShapeSpeedSet <- m784DLL:Hu3DMotionShapeSpeedSet */
/* unknown prototype: Hu3DMotionShapeTimeGet <- m784DLL:Hu3DMotionShapeTimeGet */
/* unknown prototype: Hu3DMotionShapeTimeSet <- m784DLL:Hu3DMotionShapeTimeSet */
/* unknown prototype: Hu3DMotionShiftIDGet <- m784DLL:Hu3DMotionShiftIDGet */
/* unknown prototype: Hu3DMotionShiftSet <- m777DLL:Hu3DMotionShiftSet */
/* unknown prototype: Hu3DMotionShiftSpeedSet <- m784DLL:Hu3DMotionShiftSpeedSet */
/* unknown prototype: Hu3DMotionShiftStartEndSet <- m784DLL:Hu3DMotionShiftStartEndSet */
/* unknown prototype: Hu3DMotionShiftTimeGet <- m784DLL:Hu3DMotionShiftTimeGet */
/* unknown prototype: Hu3DMotionSpeedSet <- m784DLL:Hu3DMotionSpeedSet */
/* unknown prototype: Hu3DMotionStartEndSet <- m784DLL:Hu3DMotionStartEndSet */
/* unknown prototype: Hu3DMotionTimeGet <- m784DLL:Hu3DMotionTimeGet */
/* unknown prototype: Hu3DMotionTimeSet <- m784DLL:Hu3DMotionTimeSet */
/* unknown prototype: Hu3DParticleBlendModeSet <- m751DLL:Hu3DParticleBlendModeSet */
/* unknown prototype: Hu3DParticleColSet <- m751DLL:Hu3DParticleColSet */
/* unknown prototype: Hu3DParticleCreate <- m751DLL:Hu3DParticleCreate */
/* unknown prototype: Hu3DParticleHookSet <- m751DLL:Hu3DParticleHookSet */
/* unknown prototype: Hu3DParticleTPLvlSet <- m751DLL:Hu3DParticleTPLvlSet */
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
/* unknown prototype: HuAudFadeOut <- m784DLL:HuAudFadeOut */
/* unknown prototype: HuAudJinglePlay <- m783DLL:HuAudJinglePlay */
/* unknown prototype: HuDataSelHeapReadNum <- m784DLL:HuDataSelHeapReadNum */
/* unknown prototype: HuMemDirectMallocNum <- m784DLL:HuMemDirectMallocNum */
/* unknown prototype: HuPadBtn <- m745DLL:HuPadBtn */
/* unknown prototype: HuPadBtnDown <- m745DLL:HuPadBtnDown */
/* unknown prototype: HuPadBtnRep <- m784DLL:HuPadBtnRep */
/* unknown prototype: HuPadDStk <- m784DLL:HuPadDStk */
/* unknown prototype: HuPadDStkDown <- m784DLL:HuPadDStkDown */
/* unknown prototype: HuPadDStkRep <- m784DLL:HuPadDStkRep */
/* unknown prototype: HuPadRumbleGet <- m784DLL:HuPadRumbleGet */
/* unknown prototype: HuPadStatGet <- m784DLL:HuPadStatGet */
/* unknown prototype: HuPadStkDirGet <- m784DLL:HuPadStkDirGet */
/* unknown prototype: HuPadStkXf <- m745DLL:HuPadStkXf */
/* unknown prototype: HuPadStkYf <- m745DLL:HuPadStkYf */
/* unknown prototype: HuPadSubStkDirGet <- m784DLL:HuPadSubStkDirGet */
/* unknown prototype: HuPadSubStkXf <- m784DLL:HuPadSubStkXf */
/* unknown prototype: HuPadSubStkYf <- m784DLL:HuPadSubStkYf */
/* unknown prototype: HuPadTrigLf <- m784DLL:HuPadTrigLf */
/* unknown prototype: HuPadTrigRf <- m784DLL:HuPadTrigRf */
/* unknown prototype: HuSprAnimKill <- m751DLL:HuSprAnimKill */
/* unknown prototype: HuSprAnimLock <- m784DLL:HuSprAnimLock */
/* unknown prototype: HuSprAnimRead <- m784DLL:HuSprAnimRead */
/* unknown prototype: HuSprTexLoad <- m751DLL:HuSprTexLoad */
/* unknown prototype: MgActorObjectSetup <- m783DLL:MgActorObjectSetup */
/* unknown prototype: MgDataTbl <- m784DLL:MgDataTbl */
/* unknown prototype: PSMTXConcat <- m751DLL:PSMTXConcat */
/* unknown prototype: PSMTXCopy <- m784DLL:PSMTXCopy */
/* unknown prototype: PSMTXInverse <- m784DLL:PSMTXInverse */
/* unknown prototype: PSMTXMultVec <- m784DLL:PSMTXMultVec */
/* unknown prototype: PSMTXMultVecArraySR <- m784DLL:PSMTXMultVecArraySR */
/* unknown prototype: PSMTXMultVecSR <- m784DLL:PSMTXMultVecSR */
/* unknown prototype: PSMTXRotAxisRad <- m784DLL:PSMTXRotAxisRad */
/* unknown prototype: PSMTXRotRad <- m751DLL:PSMTXRotRad */
/* unknown prototype: PSMTXScale <- m751DLL:PSMTXScale */
/* unknown prototype: PSMTXTrans <- m751DLL:PSMTXTrans */
/* unknown prototype: PSMTXTranspose <- m784DLL:PSMTXTranspose */
/* unknown prototype: PSVECAdd <- m784DLL:PSVECAdd */
/* unknown prototype: PSVECCrossProduct <- m784DLL:PSVECCrossProduct */
/* unknown prototype: PSVECMag <- m784DLL:PSVECMag */
/* unknown prototype: PSVECNormalize <- m751DLL:PSVECNormalize */
/* unknown prototype: PSVECScale <- m751DLL:PSVECScale */
/* unknown prototype: PSVECSubtract <- m751DLL:PSVECNormalize */
/* unknown prototype: WipeCheckEnd <- m784DLL:WipeCheckEnd */
/* unknown prototype: WipeColorSet <- m784DLL:WipeColorSet */
/* unknown prototype: WipeCreate <- m784DLL:WipeCreate */
/* unknown prototype: _CheckFlag <- m784DLL:_CheckFlag */
void __msl_assertion_failed(const char *cond, const char *file, s32 line);
/* unknown prototype: atan2 <- m751DLL:atan2 */
/* unknown prototype: cos <- m751DLL:cos */
void ThreadBaseNop(void);
/* unknown prototype: ThreadInit <- m737DLL:fn_1_2C6D0 */
/* unknown prototype: ThreadDtor <- m737DLL:fn_1_2C74C */
s32 ThreadResume(void *thread, s32 arg);
s32 ThreadYield(void *thread, s32 arg);
/* unknown prototype: fn_1_2CFC4 <- m737DLL:OSGetTick */
u8 fn_1_2D200(M751RACETIMER *thisP);
M761RES *fn_1_5BB0(M761RES *thisP);
void fn_1_6628(M761RES *thisP);
void fn_1_6828(M761RES *thisP);
void fn_1_6D6C(void *thisP, s32 *ev);
void fn_1_7C20(M761GAME *thisP);
M761CAMRIG *fn_1_A81C(M761CAMRIG *thisP);
M761PLAYER *fn_1_CC30(M761PLAYER *thisP, s32 idx, s32 *slots);
void fn_800F6464(void);
int fprintf(FILESTUB *file, const char *fmt, ...);
void *memcpy(void *dst, const void *src, u32 n);
void *memmove(void *dst, const void *src, u32 n);
/* unknown prototype: omAddObjEx <- m745DLL:omAddObjEx */
/* unknown prototype: omGameSysInit <- m745DLL:omGameSysInit */
/* unknown prototype: omInitObjMan <- m745DLL:omInitObjMan */
/* unknown prototype: omOvlReturnEx <- m784DLL:omOvlReturnEx */
/* unknown prototype: omSysExitReq <- m784DLL:omSysExitReq */
/* unknown prototype: omVibrate <- m784DLL:omVibrate */
int printf(const char *fmt, ...);
/* unknown prototype: sin <- m751DLL:sin */
/* unknown prototype: strcmp <- m784DLL:strcmp */
/* unknown prototype: tan <- m784DLL:tan */
extern FILESTUB __files[];
extern s8 lbl_1_bss_0;
extern struct M751Res_s *lbl_1_bss_10;
extern void *lbl_1_bss_14;
extern struct M751CamRig_s *lbl_1_bss_18;
extern struct M751Spots_s *lbl_1_bss_20;
extern s32 lbl_1_bss_28;
extern s32 lbl_1_bss_2C;
extern s32 lbl_1_bss_30;
extern void *lbl_1_bss_34;
extern GAMESHELL *lbl_1_bss_38;
extern void *lbl_1_bss_4;
extern s32 lbl_1_bss_40;
extern s32 lbl_1_bss_44;
extern s32 lbl_1_bss_48;
extern s32 lbl_1_bss_50;
extern s32 lbl_1_bss_54;
extern s32 lbl_1_bss_58;
extern s8 lbl_1_bss_5C;
extern s32 lbl_1_bss_68;
extern s8 lbl_1_bss_6C;
extern SPRCACHE *lbl_1_bss_70;
extern OPHEAP *lbl_1_bss_78;
extern void *lbl_1_bss_8;
extern void *lbl_1_bss_80;
extern s32 lbl_1_bss_88;
extern s32 lbl_1_bss_8C;
extern s32 lbl_1_bss_90;
extern u8 lbl_1_bss_94;
extern u8 lbl_1_bss_95;
extern u8 lbl_1_bss_98;
extern u8 lbl_1_bss_99;
extern M784MT lbl_1_bss_A0;
extern struct M751Course_s *lbl_1_bss_C;
extern M751DELEGATE lbl_1_data_0;
extern char *lbl_1_data_1054[];
extern u8 lbl_1_data_11C[];
extern char lbl_1_data_1364[];
extern char lbl_1_data_138C[29];
extern u8 lbl_1_data_13A9[31];
extern u8 lbl_1_data_13C8[0x38];
extern void *lbl_1_data_140[];
extern void *lbl_1_data_1400;
extern u8 lbl_1_data_1410;
extern u8 lbl_1_data_1411;
extern u8 lbl_1_data_1412;
extern u8 lbl_1_data_1413;
extern char lbl_1_data_1414[21];
extern char lbl_1_data_1429[];
extern char lbl_1_data_1443[];
extern u8 lbl_1_data_145E[34];
extern u8 lbl_1_data_1480;
extern u8 lbl_1_data_14C8[16];
extern M782BOUND lbl_1_data_14D8;
extern u8 lbl_1_data_14E4;
extern u8 lbl_1_data_14E5;
extern u8 lbl_1_data_14E6;
extern u8 lbl_1_data_14E7;
extern char lbl_1_data_150[29];
extern void *lbl_1_data_1540[];
extern GAMESHELLVTBL lbl_1_data_1550;
extern char lbl_1_data_15B8[29];
extern u8 lbl_1_data_15D5[31];
extern u8 lbl_1_data_15F0;
extern u16 lbl_1_data_15F2;
extern char lbl_1_data_15F4[];
extern char lbl_1_data_1609[];
extern char lbl_1_data_1623[];
extern char lbl_1_data_16D[];
extern M751DELEGATE lbl_1_data_18;
extern void *lbl_1_data_188[];
extern M751DELEGATE lbl_1_data_1DC;
extern M751DELEGATE lbl_1_data_1E8;
extern M751DELEGATE lbl_1_data_1F4;
extern M751DELEGATE lbl_1_data_200;
extern void *lbl_1_data_20C[];
extern void *lbl_1_data_21C;
extern M751DELEGATE lbl_1_data_24;
extern M751DELEGATE lbl_1_data_260;
extern M751DELEGATE lbl_1_data_26C;
extern M751DELEGATE lbl_1_data_278;
extern void *lbl_1_data_284[];
extern void *lbl_1_data_294[];
extern void *lbl_1_data_2DC;
extern M751DELEGATE lbl_1_data_30[2];
extern M751DELEGATE lbl_1_data_338;
extern void *lbl_1_data_350[];
extern void *lbl_1_data_360;
extern u8 lbl_1_data_370;
extern void *lbl_1_data_374[];
extern void *lbl_1_data_384[];
extern u8 lbl_1_data_394[];
extern M751DELEGATE lbl_1_data_45C;
extern M751DELEGATE lbl_1_data_468;
extern M751DELEGATE lbl_1_data_474;
extern void *lbl_1_data_48[];
extern M751DELEGATE lbl_1_data_480;
extern M751DELEGATE lbl_1_data_48C;
extern M751DELEGATE lbl_1_data_498;
extern M751DELEGATE lbl_1_data_4A4[7];
extern M751DELEGATE lbl_1_data_450;
extern void *lbl_1_data_4F8[];
extern void *lbl_1_data_508;
extern M751DELEGATE lbl_1_data_59C;
extern M751DELEGATE lbl_1_data_5B4;
extern void *lbl_1_data_5C[];
extern void *lbl_1_data_5D0[];
extern u8 lbl_1_data_618[20];
extern M784SNDVIEW lbl_1_data_628[16];
extern M784RANGE lbl_1_data_6E8;
extern void *lbl_1_data_70[];
extern char lbl_1_data_730[];
extern char lbl_1_data_73C[];
extern char lbl_1_data_744[];
extern char lbl_1_data_758[21];
extern u8 lbl_1_data_76D[59];
extern char lbl_1_data_7A4[30];
extern char lbl_1_data_7C8[];
extern void *lbl_1_data_84;
extern void *lbl_1_data_94;
extern void *lbl_1_data_A8[];
extern void *lbl_1_data_B8[];
extern M751DELEGATE lbl_1_data_C;
extern void *lbl_1_data_C8[];
extern void *lbl_1_data_D8[];
extern u8 lbl_1_data_E8[];
extern u8 lbl_1_data_F8[];
extern Vec lbl_1_rodata_21C;
extern Vec lbl_1_rodata_22C[];
extern Vec lbl_1_rodata_2F8[];
extern Vec lbl_1_rodata_388[];
extern Vec lbl_1_rodata_418[];
extern Vec lbl_1_rodata_50C[4];
extern s32 lbl_1_rodata_528;
extern s32 lbl_1_rodata_628[2];
extern Vec lbl_1_rodata_62C[18];
extern GXColor lbl_1_rodata_718;
extern f32 lbl_1_rodata_71C[2][3];
extern f32 lbl_1_rodata_734[2][3];
extern s32 lbl_1_rodata_A70;
extern f32 lbl_1_rodata_B08;
extern f32 lbl_1_rodata_B0C;
extern f32 lbl_1_rodata_B10;
extern f32 lbl_1_rodata_B54;
extern f32 lbl_1_rodata_B58;
extern f32 lbl_1_rodata_B68;
extern f32 lbl_1_rodata_B6C;
extern f32 lbl_1_rodata_B70;
extern f32 lbl_1_rodata_B74;
extern f32 lbl_1_rodata_B78;
extern f32 lbl_1_rodata_B7C;
extern f32 lbl_1_rodata_B80;
extern f32 lbl_1_rodata_B88;
extern f32 lbl_1_rodata_B8C;
extern f32 lbl_1_rodata_BD0;
extern f32 lbl_1_rodata_C10;
extern f64 lbl_1_rodata_C38;
extern f32 lbl_1_rodata_DA8;
extern u32 lbl_1_rodata_E20[4];
extern u32 lbl_1_rodata_E30[2];
extern void *x20;
extern s32 x30[3];

static void M751_VecSet(Vec *v, double x, double y, double z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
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
    return lbl_1_bss_38;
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
static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}
static u8 FnLessR(u8 *self, M784FUNCTOR **a, M784FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
static M784MOTENT *M784_MotEntDtor(M784MOTENT *x)
{
    return x;
}
static M784QENT *M784_QEntDtor(M784QENT *x)
{
    return x;
}
static u8 QEntGt(M784QENT *a, M784QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}
static s32 M784_ChrIsCom(M784CHROBJ *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}
static s32 M784_ChrPad(M784CHROBJ *p)
{
    return (u8)M784_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}
static u16 *S16V_Begin(M784S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}
static u8 QEntGt_783(M783QENT *a, M783QENT *b)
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
void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
static BCNODE **BcRoot(BCMAP *m)
{
    return &m->root;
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
    return (n->parent & 1) != 0;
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

extern void __ptmf_scall(void);

extern u8 lbl_1_data_258[];
extern u8 lbl_1_data_5AC[];
extern M751DELEGATE lbl_1_data_5F8;
extern u8 lbl_1_rodata_C0[];

/* Globals not typed yet */
extern f32 lbl_1_rodata_14;
extern f64 lbl_1_rodata_18;
extern f64 lbl_1_rodata_20;
extern f64 lbl_1_rodata_28;
extern f32 lbl_1_rodata_30[4];
extern f64 lbl_1_rodata_40;
extern f32 lbl_1_rodata_48;
extern f64 lbl_1_rodata_50;
extern f64 lbl_1_rodata_58;
extern f64 lbl_1_rodata_60;
extern f32 lbl_1_rodata_68;
extern f32 lbl_1_rodata_6C;
extern f32 lbl_1_rodata_70;
extern f32 lbl_1_rodata_74;
extern f32 lbl_1_rodata_78;
extern f32 lbl_1_rodata_7C;
extern f32 lbl_1_rodata_80[3];
extern f32 lbl_1_rodata_8C;
extern f64 lbl_1_rodata_90;
extern f32 lbl_1_rodata_98;
extern f32 lbl_1_rodata_9C;
extern f32 lbl_1_rodata_A0;
extern f32 lbl_1_rodata_A4;
extern f32 lbl_1_rodata_A8;
extern f32 lbl_1_rodata_AC;
extern f32 lbl_1_rodata_B0;
extern f32 lbl_1_rodata_B4;
extern f32 lbl_1_rodata_B8;
extern f32 lbl_1_rodata_BC;
extern f64 lbl_1_rodata_C8;
extern f32 lbl_1_rodata_D0;
extern f32 lbl_1_rodata_D4;
extern f32 lbl_1_rodata_D8;
extern f32 lbl_1_rodata_DC;
extern f32 lbl_1_rodata_E0;
extern f32 lbl_1_rodata_E4;
extern f64 lbl_1_rodata_E8;
extern f32 lbl_1_rodata_F0;
extern f32 lbl_1_rodata_F4;
extern f64 lbl_1_rodata_F8;
extern f32 lbl_1_rodata_100;
extern f32 lbl_1_rodata_104;
extern f32 lbl_1_rodata_108;
extern u8 lbl_1_rodata_10C[];
extern f32 lbl_1_rodata_110;
extern f32 lbl_1_rodata_114;
extern f32 lbl_1_rodata_118;
extern f32 lbl_1_rodata_11C;
extern u8 lbl_1_rodata_120[];
extern f32 lbl_1_rodata_124;
extern u8 lbl_1_rodata_128[];
extern u8 lbl_1_rodata_12C[];
extern u8 lbl_1_rodata_130[];
extern f32 lbl_1_rodata_13C;
extern f32 lbl_1_rodata_140;
extern u8 lbl_1_rodata_144[];
extern u8 lbl_1_rodata_150[];
extern u8 lbl_1_rodata_15C[];
extern u8 lbl_1_rodata_180[];
extern f32 lbl_1_rodata_18C[2];
extern f32 lbl_1_rodata_194;
extern f32 lbl_1_rodata_198;
extern f32 lbl_1_rodata_19C;
extern f32 lbl_1_rodata_1A0;
extern f64 lbl_1_rodata_1A8;
extern f64 lbl_1_rodata_1B0;
extern u8 lbl_1_rodata_1B8[];
extern u8 lbl_1_rodata_1C4[];
extern f32 lbl_1_rodata_1D0;
extern f32 lbl_1_rodata_1D4;
extern f32 lbl_1_rodata_1D8;
extern f32 lbl_1_rodata_1DC;
extern f32 lbl_1_rodata_1E0;
extern f32 lbl_1_rodata_1E4;
extern f64 lbl_1_rodata_1E8;
extern f64 lbl_1_rodata_1F0;
extern f64 lbl_1_rodata_1F8;
extern f32 lbl_1_rodata_200;
extern f32 lbl_1_rodata_204;
extern f32 lbl_1_rodata_208;
extern f64 lbl_1_rodata_210;
extern f32 lbl_1_rodata_218;
extern f32 lbl_1_rodata_4A8[3];
extern u8 lbl_1_rodata_4B4[];
extern f32 lbl_1_rodata_4BC;
extern f32 lbl_1_rodata_4C0;
extern f32 lbl_1_rodata_4C4;
extern f32 lbl_1_rodata_4C8;
extern f32 lbl_1_rodata_4CC;
extern f32 lbl_1_rodata_4D0;
extern f64 lbl_1_rodata_4D8;
extern f64 lbl_1_rodata_4E0;
extern f64 lbl_1_rodata_4E8;
extern f32 lbl_1_rodata_4F0;
extern f32 lbl_1_rodata_4F4;
extern f32 lbl_1_rodata_4F8;
extern f64 lbl_1_rodata_500;
extern f32 lbl_1_rodata_508;
extern u8 lbl_1_rodata_530[];
extern u8 lbl_1_rodata_544[];
extern u8 lbl_1_rodata_550[];
extern u8 lbl_1_rodata_55C[];
extern f32 lbl_1_rodata_568;
extern f32 lbl_1_rodata_56C;
extern f32 lbl_1_rodata_570;
extern f32 lbl_1_rodata_574;
extern f32 lbl_1_rodata_578;
extern f32 lbl_1_rodata_57C;
extern f32 lbl_1_rodata_580;
extern u8 lbl_1_rodata_584[];
extern u8 lbl_1_rodata_590[];
extern u8 lbl_1_rodata_59C[];
extern u8 lbl_1_rodata_5A8[];
extern f32 lbl_1_rodata_5B4;
extern f32 lbl_1_rodata_5B8;
extern f32 lbl_1_rodata_5BC;
extern f64 lbl_1_rodata_5C0;
extern f64 lbl_1_rodata_5C8;
extern f64 lbl_1_rodata_5D0;
extern u8 lbl_1_rodata_5D8[];
extern u8 lbl_1_rodata_5E4[];
extern u8 lbl_1_rodata_5F0[];
extern u8 lbl_1_rodata_5FC[];
extern u8 lbl_1_rodata_608[];
extern u8 lbl_1_rodata_614[];
extern f32 lbl_1_rodata_620[2];
extern f32 lbl_1_rodata_6F8;
extern f32 lbl_1_rodata_6FC;
extern f32 lbl_1_rodata_700;
extern f32 lbl_1_rodata_704;
extern f64 lbl_1_rodata_708;
extern f32 lbl_1_rodata_710;
extern f32 lbl_1_rodata_714;
extern u8 lbl_1_rodata_754[];
extern M761VECPAIR lbl_1_rodata_780;
extern f32 lbl_1_rodata_798;
extern f32 lbl_1_rodata_79C;
extern f32 lbl_1_rodata_7A0;
extern f32 lbl_1_rodata_7A4;
extern f32 lbl_1_rodata_7A8;
extern f32 lbl_1_rodata_7AC;
extern f32 lbl_1_rodata_7B0;
extern u8 lbl_1_rodata_7B4[];
extern f32 lbl_1_rodata_7C0;
extern f32 lbl_1_rodata_7C4;
extern f32 lbl_1_rodata_7C8;
extern f64 lbl_1_rodata_7D0;
extern u8 lbl_1_rodata_7D8[];
extern M761VECPAIR lbl_1_rodata_7E0;
extern f32 lbl_1_rodata_7F8;
extern f64 lbl_1_rodata_800;
extern f32 lbl_1_rodata_808;
extern f32 lbl_1_rodata_80C;
extern f32 lbl_1_rodata_810;
extern f32 lbl_1_rodata_814;
extern f64 lbl_1_rodata_818;
extern f64 lbl_1_rodata_820;
extern f64 lbl_1_rodata_828;
extern f32 lbl_1_rodata_830;
extern f32 lbl_1_rodata_834;
extern f32 lbl_1_rodata_838;
extern f64 lbl_1_rodata_840;
extern f32 lbl_1_rodata_848;
extern f32 lbl_1_rodata_84C;
extern f32 lbl_1_rodata_850;
extern f32 lbl_1_rodata_854;
extern f32 lbl_1_rodata_858;
extern f32 lbl_1_rodata_85C;
extern f32 lbl_1_rodata_860;
extern f32 lbl_1_rodata_864;
extern f64 lbl_1_rodata_868;
extern f32 lbl_1_rodata_870;
extern f32 lbl_1_rodata_874;
extern f32 lbl_1_rodata_878;
extern f32 lbl_1_rodata_87C;
extern f32 lbl_1_rodata_880;
extern f64 lbl_1_rodata_888;
extern f64 lbl_1_rodata_890;
extern f32 lbl_1_rodata_898;
extern f64 lbl_1_rodata_8A0;
extern f32 lbl_1_rodata_8A8;
extern f64 lbl_1_rodata_8B0;
extern f32 lbl_1_rodata_8B8;
extern M761VECPAIR lbl_1_rodata_8BC;
extern f32 lbl_1_rodata_8D4;
extern f32 lbl_1_rodata_8D8;
extern f32 lbl_1_rodata_8DC;
extern u8 lbl_1_rodata_8E0[];
extern u8 lbl_1_rodata_8F4[];
extern u8 lbl_1_rodata_8FC[];
extern f32 lbl_1_rodata_908;
extern f32 lbl_1_rodata_90C;
extern f32 lbl_1_rodata_910;
extern f32 lbl_1_rodata_914;
extern f32 lbl_1_rodata_918;
extern f32 lbl_1_rodata_91C;
extern f64 lbl_1_rodata_920;
extern f32 lbl_1_rodata_928;
extern f32 lbl_1_rodata_92C;
extern f32 lbl_1_rodata_930;
extern f32 lbl_1_rodata_934;
extern f32 lbl_1_rodata_938;
extern f32 lbl_1_rodata_93C;
extern f32 lbl_1_rodata_940;
extern f32 lbl_1_rodata_944;
extern f32 lbl_1_rodata_948;
extern f32 lbl_1_rodata_94C;
extern f32 lbl_1_rodata_950;
extern f32 lbl_1_rodata_954;
extern f32 lbl_1_rodata_958;
extern f32 lbl_1_rodata_95C;
extern f64 lbl_1_rodata_960;
extern f64 lbl_1_rodata_968;
extern f64 lbl_1_rodata_970;
extern f32 lbl_1_rodata_978;
extern f32 lbl_1_rodata_97C;
extern f32 lbl_1_rodata_980;
extern f32 lbl_1_rodata_984;
extern f64 lbl_1_rodata_988;
extern f32 lbl_1_rodata_990;
extern f32 lbl_1_rodata_994;
extern f32 lbl_1_rodata_998;
extern f32 lbl_1_rodata_99C;
extern f32 lbl_1_rodata_9A0;
extern f64 lbl_1_rodata_9A8;
extern f32 lbl_1_rodata_9B0;
extern f64 lbl_1_rodata_9B8;
extern f32 lbl_1_rodata_9C0;
extern f32 lbl_1_rodata_9C4;
extern f64 lbl_1_rodata_9C8;
extern f64 lbl_1_rodata_9D0;
extern f32 lbl_1_rodata_9D8;
extern f32 lbl_1_rodata_9DC;
extern f32 lbl_1_rodata_9E0;
extern f32 lbl_1_rodata_9E4;
extern f32 lbl_1_rodata_9E8[6];
extern f32 lbl_1_rodata_A00;
extern f32 lbl_1_rodata_A04;
extern f64 lbl_1_rodata_A08;
extern f64 lbl_1_rodata_A10;
extern f32 lbl_1_rodata_A18;
extern f32 lbl_1_rodata_A1C;
extern f32 lbl_1_rodata_A20;
extern f32 lbl_1_rodata_A24[19];
extern f32 lbl_1_rodata_AE8;
extern f64 lbl_1_rodata_AF0;
extern f64 lbl_1_rodata_AF8;
extern f64 lbl_1_rodata_B00;
extern f32 lbl_1_rodata_B5C;
extern f64 lbl_1_rodata_B60;
extern f64 lbl_1_rodata_C18;
extern u8 lbl_1_rodata_C20[];
extern u8 lbl_1_rodata_C2C[];
extern f64 lbl_1_rodata_D80[2];
extern f32 lbl_1_rodata_D90;
extern f32 lbl_1_rodata_D94;
extern f64 lbl_1_rodata_D98;
extern f32 lbl_1_rodata_DA0[2];
extern u8 lbl_1_rodata_DE8[];
extern f32 lbl_1_rodata_DF0;
extern f64 lbl_1_rodata_DF8;
extern f32 lbl_1_rodata_E00;
extern f64 lbl_1_rodata_E08;
extern f64 lbl_1_rodata_E10;
extern f32 lbl_1_rodata_E18[2];
extern f64 lbl_1_rodata_E88[22];
extern f64 lbl_1_rodata_F38;
extern f64 lbl_1_rodata_F40[8];
extern u8 lbl_1_rodata_F80[];
extern u8 lbl_1_rodata_FA4[];
extern M751DELEGATE lbl_1_data_1B8;
extern M751DELEGATE lbl_1_data_1C4;
extern M751DELEGATE lbl_1_data_1D0;
extern M751DELEGATE lbl_1_data_230;
extern M751DELEGATE lbl_1_data_23C;
extern M751DELEGATE lbl_1_data_248;
extern M751DELEGATE lbl_1_data_254;
extern M751DELEGATE lbl_1_data_2F0;
extern M751DELEGATE lbl_1_data_2FC;
extern M751DELEGATE lbl_1_data_308;
extern M751DELEGATE lbl_1_data_314;
extern M751DELEGATE lbl_1_data_320;
extern M751DELEGATE lbl_1_data_32C;
extern M751DELEGATE lbl_1_data_344;
extern u8 lbl_1_data_3B8[];
extern u8 lbl_1_data_3CD[];
extern M751DELEGATE lbl_1_data_408;
extern M751DELEGATE lbl_1_data_414;
extern M751DELEGATE lbl_1_data_420;
extern M751DELEGATE lbl_1_data_42C;
extern M751DELEGATE lbl_1_data_438;
extern M751DELEGATE lbl_1_data_444;
extern M751DELEGATE lbl_1_data_518;
extern M751DELEGATE lbl_1_data_524;
extern M751DELEGATE lbl_1_data_530;
extern M751DELEGATE lbl_1_data_53C;
extern M751DELEGATE lbl_1_data_548;
extern M751DELEGATE lbl_1_data_554;
extern M751DELEGATE lbl_1_data_560;
extern M751DELEGATE lbl_1_data_56C[4];
extern M751DELEGATE lbl_1_data_5A8;
extern u8 lbl_1_data_5C0[];
extern u8 lbl_1_data_6F8[];
extern u8 lbl_1_data_713[];
extern u8 lbl_1_data_7E8[];
extern u8 lbl_1_data_7F3[];
extern u8 lbl_1_data_7FE[];
extern u8 lbl_1_data_809[];
extern u8 lbl_1_data_814[];
extern u8 lbl_1_data_81F[];
extern u8 lbl_1_data_82A[];
extern u8 lbl_1_data_835[];
extern u8 lbl_1_data_840[];
extern u8 lbl_1_data_84B[];
extern u8 lbl_1_data_856[];
extern u8 lbl_1_data_861[];
extern u8 lbl_1_data_86C[];
extern u8 lbl_1_data_877[];
extern u8 lbl_1_data_882[];
extern u8 lbl_1_data_88D[];
extern u8 lbl_1_data_898[];
extern u8 lbl_1_data_8A3[];
extern u8 lbl_1_data_8AE[];
extern u8 lbl_1_data_8B9[];
extern u8 lbl_1_data_8C4[];
extern u8 lbl_1_data_8CF[];
extern u8 lbl_1_data_8DA[];
extern u8 lbl_1_data_8E5[];
extern u8 lbl_1_data_8F0[];
extern u8 lbl_1_data_8FB[];
extern u8 lbl_1_data_906[];
extern u8 lbl_1_data_911[];
extern u8 lbl_1_data_91C[];
extern u8 lbl_1_data_927[];
extern u8 lbl_1_data_932[];
extern u8 lbl_1_data_93D[];
extern u8 lbl_1_data_948[];
extern u8 lbl_1_data_953[];
extern u8 lbl_1_data_95E[];
extern u8 lbl_1_data_969[];
extern u8 lbl_1_data_974[];
extern u8 lbl_1_data_97F[];
extern u8 lbl_1_data_98A[];
extern u8 lbl_1_data_995[];
extern u8 lbl_1_data_9A0[];
extern u8 lbl_1_data_9AB[];
extern u8 lbl_1_data_9B6[];
extern u8 lbl_1_data_9C1[];
extern u8 lbl_1_data_9CC[];
extern u8 lbl_1_data_9D7[];
extern u8 lbl_1_data_9E2[];
extern u8 lbl_1_data_9ED[];
extern u8 lbl_1_data_9F8[];
extern u8 lbl_1_data_A03[];
extern u8 lbl_1_data_A0E[];
extern u8 lbl_1_data_A19[];
extern u8 lbl_1_data_A24[];
extern u8 lbl_1_data_A2F[];
extern u8 lbl_1_data_A3A[];
extern u8 lbl_1_data_A45[];
extern u8 lbl_1_data_A50[];
extern u8 lbl_1_data_A5B[];
extern u8 lbl_1_data_A66[];
extern u8 lbl_1_data_A71[];
extern u8 lbl_1_data_A7C[];
extern u8 lbl_1_data_A87[];
extern u8 lbl_1_data_A92[];
extern u8 lbl_1_data_A9D[];
extern u8 lbl_1_data_AA8[];
extern u8 lbl_1_data_AB3[];
extern u8 lbl_1_data_ABE[];
extern u8 lbl_1_data_AC9[];
extern u8 lbl_1_data_AD4[];
extern u8 lbl_1_data_ADF[];
extern u8 lbl_1_data_AEA[];
extern u8 lbl_1_data_AF5[];
extern u8 lbl_1_data_B00[];
extern u8 lbl_1_data_B0B[];
extern u8 lbl_1_data_B16[];
extern u8 lbl_1_data_B21[];
extern u8 lbl_1_data_B2C[];
extern u8 lbl_1_data_B37[];
extern u8 lbl_1_data_B42[];
extern u8 lbl_1_data_B4D[];
extern u8 lbl_1_data_B58[];
extern u8 lbl_1_data_B63[];
extern u8 lbl_1_data_B6E[];
extern u8 lbl_1_data_B79[];
extern u8 lbl_1_data_B84[];
extern u8 lbl_1_data_B8F[];
extern u8 lbl_1_data_B9A[];
extern u8 lbl_1_data_BA5[];
extern u8 lbl_1_data_BB0[];
extern u8 lbl_1_data_BBB[];
extern u8 lbl_1_data_BC6[];
extern u8 lbl_1_data_BD1[];
extern u8 lbl_1_data_BDC[];
extern u8 lbl_1_data_BE7[];
extern u8 lbl_1_data_BF2[];
extern u8 lbl_1_data_BFD[];
extern u8 lbl_1_data_C08[];
extern u8 lbl_1_data_C13[];
extern u8 lbl_1_data_C1E[];
extern u8 lbl_1_data_C29[];
extern u8 lbl_1_data_C34[];
extern u8 lbl_1_data_C3F[];
extern u8 lbl_1_data_C4A[];
extern u8 lbl_1_data_C55[];
extern u8 lbl_1_data_C60[];
extern u8 lbl_1_data_C6B[];
extern u8 lbl_1_data_C76[];
extern u8 lbl_1_data_C81[];
extern u8 lbl_1_data_C8C[];
extern u8 lbl_1_data_C97[];
extern u8 lbl_1_data_CA2[];
extern u8 lbl_1_data_CAD[];
extern u8 lbl_1_data_CB8[];
extern u8 lbl_1_data_CC3[];
extern u8 lbl_1_data_CCE[];
extern u8 lbl_1_data_CD9[];
extern u8 lbl_1_data_CE4[];
extern u8 lbl_1_data_CEF[];
extern u8 lbl_1_data_CFA[];
extern u8 lbl_1_data_D05[];
extern u8 lbl_1_data_D10[];
extern u8 lbl_1_data_D1B[];
extern u8 lbl_1_data_D26[];
extern u8 lbl_1_data_D31[];
extern u8 lbl_1_data_D3C[];
extern u8 lbl_1_data_D47[];
extern u8 lbl_1_data_D52[];
extern u8 lbl_1_data_D5D[];
extern u8 lbl_1_data_D68[];
extern u8 lbl_1_data_D73[];
extern u8 lbl_1_data_D7E[];
extern u8 lbl_1_data_D89[];
extern u8 lbl_1_data_D94[];
extern u8 lbl_1_data_D9F[];
extern u8 lbl_1_data_DAA[];
extern u8 lbl_1_data_DB5[];
extern u8 lbl_1_data_DC0[];
extern u8 lbl_1_data_DCB[];
extern u8 lbl_1_data_DD6[];
extern u8 lbl_1_data_DE1[];
extern u8 lbl_1_data_DEC[];
extern u8 lbl_1_data_DF7[];
extern u8 lbl_1_data_E02[];
extern u8 lbl_1_data_E0D[];
extern u8 lbl_1_data_E18[];
extern u8 lbl_1_data_E23[];
extern u8 lbl_1_data_E2E[];
extern u8 lbl_1_data_E39[];
extern u8 lbl_1_data_E44[];
extern u8 lbl_1_data_E4F[];
extern u8 lbl_1_data_E5A[];
extern u8 lbl_1_data_E65[];
extern u8 lbl_1_data_E70[];
extern u8 lbl_1_data_E7B[];
extern u8 lbl_1_data_E86[];
extern u8 lbl_1_data_E91[];
extern u8 lbl_1_data_E9C[];
extern u8 lbl_1_data_EA7[];
extern u8 lbl_1_data_EB2[];
extern u8 lbl_1_data_EBD[];
extern u8 lbl_1_data_EC8[];
extern u8 lbl_1_data_ED3[];
extern u8 lbl_1_data_EDE[];
extern u8 lbl_1_data_EE9[];
extern u8 lbl_1_data_EF4[];
extern u8 lbl_1_data_EFF[];
extern u8 lbl_1_data_F0A[];
extern u8 lbl_1_data_F15[];
extern u8 lbl_1_data_F20[];
extern u8 lbl_1_data_F2B[];
extern u8 lbl_1_data_F36[];
extern u8 lbl_1_data_F41[];
extern u8 lbl_1_data_F4C[];
extern u8 lbl_1_data_F57[];
extern u8 lbl_1_data_F62[];
extern u8 lbl_1_data_F6D[];
extern u8 lbl_1_data_F78[];
extern u8 lbl_1_data_F83[];
extern u8 lbl_1_data_F8E[];
extern u8 lbl_1_data_F99[];
extern u8 lbl_1_data_FA4[];
extern u8 lbl_1_data_FAF[];
extern u8 lbl_1_data_FBA[];
extern u8 lbl_1_data_FC5[];
extern u8 lbl_1_data_FD0[];
extern u8 lbl_1_data_FDB[];
extern u8 lbl_1_data_FE6[];
extern u8 lbl_1_data_FF1[];
extern u8 lbl_1_data_FFC[];
extern u8 lbl_1_data_1007[];
extern u8 lbl_1_data_1012[];
extern u8 lbl_1_data_101D[];
extern u8 lbl_1_data_1028[];
extern u8 lbl_1_data_1033[];
extern u8 lbl_1_data_103E[];
extern u8 lbl_1_data_1049[];
extern u8 lbl_1_data_1490[];
extern u8 lbl_1_data_14AB[];
extern u8 lbl_1_data_1505[];
extern u8 lbl_1_data_151F[];
extern u8 lbl_1_data_1640[];
extern u8 lbl_1_data_1650[];
extern u8 lbl_1_data_165B[];
extern u8 lbl_1_data_1674[];
extern u8 lbl_1_data_16B1[];
extern s8 lbl_1_bss_60;
extern u8 lbl_1_bss_A68[];


M761GAME *fn_1_795C(M761GAME *thisP);
M761GAME *fn_1_7A88(M761GAME *thisP, s16 del);
u8 fn_1_7ED8(M761GAME *thisP);
void fn_1_80DC(M761GAME *thisP);
u8 fn_1_81C8(M761GAME *thisP);
/* Stubs for functions not yet written */
void fn_1_680(M761COMPAD *thisP, M745PADIN *out);
void fn_1_BCC(M761COMPAD *thisP, Vec *v);
void fn_1_C60(M761COMPAD *thisP);
void fn_1_E10(M761COMPAD *thisP);
void fn_1_44C0(M761SCROLL *thisP);
M761NPC *fn_1_837C(M761NPC *thisP, Vec *pos, Vec *rot);
void fn_1_8778(register M761NPC *thisP);
void fn_1_A0B8(M761SPOT *thisP);
void ObjectSetup(void);
void fn_1_AC98(M761CAMRIG *thisP);
void fn_1_AFD4(M761CAMRIG *thisP);
void fn_1_B148(M761CAMRIG *thisP);
void fn_1_C470(M761WATER2 *thisP);
void fn_1_D740(M761PLAYER *thisP, Vec *pos, f32 speed);
void fn_1_DB04(register M761PLAYER *thisP);
void fn_1_DDBC(M761PLAYER *thisP);
void fn_1_E5E8(M761PLAYER *thisP);
void fn_1_EF7C(M761PLAYER *thisP);
void fn_1_F8CC(M761PLAYER *thisP, M751EVENT *ev);
u8 fn_1_12908(M761OBST *thisP);
void fn_1_12C68(M761OBST *thisP);
void fn_1_12D60(M761OBST *thisP);

/* fn_1_0 <- m745DLL:fn_1_0 (100%) */
/* Asks the controller for this frame's input. */
#pragma cplusplus on
/* C++ views used only for virtual calls (names as in m751): vptr position by name, slot 0 (vtable + 8) is the
   deleting dtor. */
struct M751V0 {
    virtual M751V0 *Dtor(s16 del);
    virtual void Run(void);
};
struct M751V8 {
    /* 0x00 */ s32 link[2];
    virtual M751V8 *Dtor(s16 del);
    virtual void Update(void);
};
struct M751VFunctor {
    virtual M751VFunctor *Dtor(s16 del);
    virtual void Call(void *arg);
};
/* C++ view of a hook object: data word, vptr at 4; slot 0 is vtable + 8. */
struct M751VHook {
    /* 0x00 */ s32 unk0;
    virtual void Dtor(void);
    virtual void Draw(Mtx *mtx);
};
/* C++ view of the module's polymorphic objects (first virtual = vtable byte 8). */
class M761VObj {
public:
    virtual M761VObj *vdtor(s16 del);
    virtual void v0C(void *arg);
    virtual void v10(void);
    virtual void v14(void);
};

extern "C" void fn_1_0(M745CTL *self)
{
    self->in.x = lbl_1_rodata_14;
    self->in.y = lbl_1_rodata_14;
    self->in.len = lbl_1_rodata_14;
    self->in.btnDown = 0;
    self->in.btn = 0;
    ((M761VObj *)self)->v0C(&self->in); /* poll */
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_80 <- m751DLL:fn_1_F8 (100%) */
/* Human controller constructor: reads the pad of the racer's player. */
M751PAD *fn_1_80(M751PAD *pad, M751RACER *racer)
{
    ((M761COMPAD *)pad)->vtbl = (void **)lbl_1_data_70;
    ((M761COMPAD *)pad)->player = (M761PLAYER *)racer;
    ((M761COMPAD *)pad)->vtbl = (void **)lbl_1_data_5C;
    {
        register s32 slot = racer->slot;

        ((M761COMPAD *)pad)->dif = GwPlayerConf[slot].padNo;
    }
    return pad;
}
#pragma dont_inline reset

/* fn_1_CC <- m745DLL:fn_1_CC (100%) */
/* Human input: stick, its length, buttons. */
void fn_1_CC(M761HUMPAD *thisP, M745PADIN *out)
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

/* fn_1_330 <- m751DLL:fn_1_3D8 (90%) */
/* COM controller constructor: listens for events 3 and 4, starts idle. */
M761COMPAD *fn_1_330(M761COMPAD *thisP, M761PLAYER *player, s32 dif)
{
    thisP->vtbl = lbl_1_data_70;
    thisP->player = player;
    thisP->vtbl = lbl_1_data_48;
    thisP->dif = dif;
    thisP->timer = lbl_1_rodata_14;
    thisP->mode = 1;
    fn_1_22098(&thisP->listener, 0);
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_0, thisP, 3, fn_1_11E8);
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_C, thisP, 4, fn_1_11E8);
    thisP->target.x = lbl_1_rodata_14;
    thisP->target.y = lbl_1_rodata_14;
    thisP->target.z = lbl_1_rodata_14;
    fn_1_584(thisP, 0);
    return thisP;
}

#pragma dont_inline on
/* fn_1_50C <- m751DLL:fn_1_5A4 (100%) */
/* COM controller dtor. */
M761COMPAD *fn_1_50C(M761COMPAD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_48;
        fn_1_2212C(&thisP->listener, -1);
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_70;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_584 <- m751DLL:fn_1_61C (100%) */
/* COM controller: switch state (0 idle, 1 drive); the table is a function-local static. */
void fn_1_584(M761COMPAD *thisP, s32 state)
{
    if (!lbl_1_bss_0) {
        lbl_1_data_30[0] = lbl_1_data_18;
        lbl_1_data_30[1] = lbl_1_data_24;
        lbl_1_bss_0 = 1;
    }
    thisP->state = lbl_1_data_30[state];
    thisP->stateNo = state;
}

#pragma dont_inline on
/* fn_1_62C <- m751DLL:fn_1_6C4 (100%) */
/* COM controller read: run the state delegate. */
void fn_1_62C(register M761COMPAD *thisP, M745PADIN *in)
{
    if (__ptmf_test(&thisP->state)) {
        asm {
            mr r3, thisP
            lwz r4, in
            addi r12, thisP, 0x3C
            bl __ptmf_scall
            nop
        }
    }
}

#pragma dont_inline reset
/* fn_1_67C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_67C(void)
{
}

/* State 1 (drive): steer toward the target, press A when lined up, give up after the dif time limit. */
void fn_1_680(M761COMPAD *thisP, M745PADIN *out)
{
    Vec pos;
    Vec d;
    Vec n;
    Vec aim;
    Vec fwd;
    Vec dc;
    Vec tmpPos;
    Vec tmpAim;
    Vec tmpFwd;
    f32 limit;
    u8 hit;
    s32 side;
    void *world;
    void *w0;
    void *w1;
    f32 yaw;
    f32 press;
    f32 a0;
    f32 dist;
    f32 ad;
    f32 mag;
    f32 y0;

    thisP->timer += lbl_1_rodata_40;
    if (thisP->timer > lbl_1_rodata_30[thisP->dif]) {
        fn_1_FFD0(thisP->player, 0);
        thisP->mode = 0;
    }
    if (fn_1_FFC0(thisP->player) == 1) {
        fn_1_584(thisP, 0);
        return;
    }
    tmpPos = fn_1_FF64(thisP->player);
    pos = tmpPos;
    side = fn_1_FFC8(thisP->player);
    thisP->target.y = pos.y;
    PSVECSubtract(&thisP->target, &pos, &d);
    mag = PSVECMag(&d);
    dist = mag;
    PSVECNormalize(&d, &d);
    n = d;
    PSVECScale(&n, &n, lbl_1_rodata_48);
    PSVECAdd(&pos, &n, &n);
    hit = 0;
    aim = n;
    if (thisP->mode == 1) {
        w0 = lbl_1_bss_8;
        w1 = w0;
        world = w1;
        tmpAim = fn_1_1116C(world, side, &n, &hit);
        aim.x = tmpAim.x;
        aim.y = tmpAim.y;
        aim.z = tmpAim.z;
        if (hit == 1) {
            PSVECSubtract(&aim, &pos, &d);
            PSVECNormalize(&d, &d);
        }
    }
    tmpFwd = fn_1_FF9C(thisP->player);
    fwd = tmpFwd;
    dc = d;
    y0 = lbl_1_rodata_50 * atan2(dc.x, dc.z) / lbl_1_rodata_58;
    yaw = y0;
    yaw = fmod(yaw, lbl_1_rodata_60);
    if (yaw > lbl_1_rodata_68) {
        yaw -= lbl_1_rodata_6C;
    }
    if (yaw < lbl_1_rodata_14) {
        yaw += lbl_1_rodata_6C;
    }
    if (fwd.y - yaw < lbl_1_rodata_14) {
        a0 = -(fwd.y - yaw);
    } else {
        a0 = fwd.y - yaw;
    }
    ad = a0;
    press = lbl_1_rodata_70;
    limit = lbl_1_rodata_74;
    if (ad > lbl_1_rodata_74 && thisP->mode == 1) {
        press = lbl_1_rodata_14;
    }
    out->x = d.x;
    out->y = -d.z;
    out->len = lbl_1_rodata_70;
    if (dist < lbl_1_rodata_78) {
        out->len = lbl_1_rodata_14;
        if (hit == 1) {
            fn_1_C60(thisP);
            if (press >= lbl_1_rodata_70) {
                out->btnDown |= 0x100;
            }
        } else if (thisP->mode == 1) {
            fn_1_BCC(thisP, &aim);
        } else {
            fn_1_C60(thisP);
        }
    } else {
        if (thisP->mode == 1 && hit == 0) {
            if (press >= lbl_1_rodata_70) {
                out->btnDown |= 0x100;
            }
        } else {
            out->btnDown |= 0x100;
        }
        if (hit == 0) {
            fn_1_BCC(thisP, &aim);
        }
    }
}

/* Take a new target when it is nearer than the limit in z and x. */
void fn_1_BCC(M761COMPAD *thisP, Vec *v)
{
    f32 ax;

    if (thisP->mode != 0 && v->z < lbl_1_rodata_7C) {
        if (v->x < lbl_1_rodata_14) {
            ax = -v->x;
        } else {
            ax = v->x;
        }
        if (ax < lbl_1_rodata_7C) {
            thisP->target.x = v->x;
            thisP->target.y = v->y;
            thisP->target.z = v->z;
        }
    }
}

/* Pick the next target: a random point around the other side's mark, or the world's pick near the player. */
/* Vec setter with double parameters. */
static inline void M761_VecSet(Vec *v, f64 x, f64 y, f64 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* Singleton accessors as the C++ original nests them: the raw instance pointer, then the typed
 * view. */
static inline void *M761_WorldInstance(void)
{
    return lbl_1_bss_8;
}
static inline struct M761World_s *M761_World(void)
{
    return (struct M761World_s *)M761_WorldInstance();
}
static inline struct M751Course_s *M761_PlayersInstance(void)
{
    return lbl_1_bss_C;
}
static inline void *M761_Players(void)
{
    return (void *)M761_PlayersInstance();
}

void fn_1_C60(M761COMPAD *thisP)
{
    void *world;
    s32 side;
    void *rig;
    void *mark;
    Vec rnd;
    Vec pos;
    Vec pos2;
    Vec tmp;
    Vec t;
    Vec tmp2;
    Vec t2;

    world = M761_World();
    if (thisP->mode == 1) {
        M761_VecSet(&rnd, fn_1_2BBEC(-200.0f, 200.0f), 0.0f, fn_1_2BBEC(-200.0f, 200.0f));
        side = fn_1_FFC8(thisP->player);
        rig = M761_Players();
        mark = fn_1_90BC(rig, side ^ 1);
        tmp = fn_1_FF64(mark);
        pos = tmp;
        t = fn_1_114DC(world, &rnd, &pos);
        thisP->target.x = t.x;
        thisP->target.y = t.y;
        thisP->target.z = t.z;
    } else {
        tmp2 = fn_1_FF64(thisP->player);
        pos2 = tmp2;
        t2 = fn_1_1189C(world, &pos2);
        thisP->target.x = t2.x;
        thisP->target.y = t2.y;
        thisP->target.z = t2.z;
    }
    thisP->target.y = lbl_1_rodata_14;
}

/* Event 2 (drive): clear the timer, mark the player busy, take a target and enter state 1. */
void fn_1_E10(M761COMPAD *thisP)
{
    thisP->timer = lbl_1_rodata_14;
    fn_1_FFD0(thisP->player, 1);
    fn_1_C60(thisP);
    fn_1_584(thisP, 1);
}

/* fn_1_107C <- m751DLL:fn_1_C40 (100%) */
/* COM controller event 3: stop. */
void fn_1_107C(M751COMPAD *thisP)
{
    fn_1_584(thisP, 0);
}

#pragma dont_inline on
/* fn_1_1120 <- m784DLL:fn_1_19B78 (100%) */
/* Functor base dtor: restores the base vtable. */
void *fn_1_1120(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_70;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_1178 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_1178(void)
{
}

#pragma dont_inline off
/* fn_1_117C <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_117C(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_5C;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_70;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_11E8 <- m782DLL:fn_1_89D0 (100%) */
/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_11E8(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *p = OpNew(0x14);

    if (p != 0) {
        M782FUNCTOR *f = p;
        M782FUNCTOR *t;

        f->vtbl = &lbl_1_data_94;
        f->vtbl = &lbl_1_data_84;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_2226C(b, p, key);
}

/* fn_1_1298 <- m784DLL:fn_1_19B78 (100%) */
/* Functor base dtor: restores the base vtable. */
void *fn_1_1298(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_94;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_12F0 <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_12F0(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = &lbl_1_data_84;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_135C <- m782DLL:fn_1_8AEC (100%) */
void fn_1_135C(register M782FUNCTOR *fp, register void *ap)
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

#pragma dont_inline reset
/* fn_1_13A8 <- m751DLL:fn_1_F6C (100%) */
/* Hook-model object base (vtable data_10C) with a derived class (vtable data_E8) that only loads the matrix. */
M751TRAIL *fn_1_13A8(M751TRAIL *thisP)
{
    M751TRAIL *base = thisP;

    fn_1_22D68(base, 6);
    fn_1_252FC((M751HOOK *)base->sub10);
    base->vtbl = lbl_1_data_11C;
    base->vtbl14 = lbl_1_data_11C + 0x10;
    thisP->vtbl = lbl_1_data_F8;
    thisP->vtbl14 = lbl_1_data_F8 + 0x10;
    return thisP;
}

/* fn_1_142C <- m784DLL:fn_1_A2A4 (100%) */
/* Spot marker destructor. */
M784SPOT *fn_1_142C(M784SPOT *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_F8;
        thisP->vtbl14 = lbl_1_data_F8 + 0x10;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_11C;
            thisP->vtbl14 = lbl_1_data_11C + 0x10;
            fn_1_25350((struct M784Hook_s *)&thisP->sub10, 0);
            fn_1_22E44(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_14D0 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_14D0(void)
{
}

#pragma dont_inline on
/* fn_1_14D4 <- m784DLL:fn_1_19C50 (100%) */
void fn_1_14D4(void *alloc, void *elem)
{
    GXLoadPosMtxImm(elem, 0);
}

#pragma dont_inline reset
/* fn_1_1500 <- m751DLL:fn_1_1B30 (100%) */
/* Dust effect: particle hook trampoline. */
void fn_1_1500(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751FX *fx = particle->work;

    fn_1_1908(fx, mtx);
}

#pragma dont_inline on
/* fn_1_1544 <- m751DLL:fn_1_1B74 (95%) */
/* Dust effect constructor: 0x20 particles of res anim 3 on camera bits 3. */
M751FX *fn_1_1544(M751FX *thisP, s32 cam)
{
    M751RES *r2;
    M751RES *r0;
    M751RES *r1;
    ANIMDATA ***pd;
    ANIMDATA **at;
    ANIMDATA **at2;
    ANIMDATA *a;
    s16 id;

    thisP->active = 0;
    thisP->stop = 0;
    thisP->scale = lbl_1_rodata_8C;
    
    { 
        r0 = lbl_1_bss_10;
        r1 = r0;
        r2 = r1;
        pd = (ANIMDATA ***)&r2->anims.data;
        at = *pd + (3);
        at2 = at;
        a = *at2; 
        (thisP->anim) = a; 
    };
    id = Hu3DParticleCreate(thisP->anim, 0x10);
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet((s32)id, fn_1_1500);
    Hu3DParticleColSet((s32)id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet((s32)id, lbl_1_rodata_8C);
    Hu3DParticleBlendModeSet((s32)id, 0);
    Hu3DParticleHookSet((s32)id, fn_1_1500);
    Hu3DModelLayerSet((s32)id, 5);
    Hu3DModelCameraSet((s32)id, 1);
    Hu3DModelPosSet((s32)id, lbl_1_rodata_8C, lbl_1_rodata_8C, lbl_1_rodata_8C);
    Hu3DModelRotSet((s32)id, lbl_1_rodata_8C, lbl_1_rodata_8C, lbl_1_rodata_8C);
    thisP->pos.x = lbl_1_rodata_8C;
    thisP->pos.y = lbl_1_rodata_8C;
    thisP->pos.z = lbl_1_rodata_8C;
    thisP->model = (s32)id;
    return thisP;
}
#pragma dont_inline reset

/* fn_1_16F8 <- m751DLL:fn_1_4214 (100%) */
M751SPRAY *fn_1_16F8(M751SPRAY *thisP, s16 del)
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

/* fn_1_1758 <- m751DLL:fn_1_1338 (100%) */
/* Steam effect: respawn one particle above the effect position. */
void fn_1_1758(M751FX *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;

    d->time = 0;
    d->parManId = (RandNext() & 0xF) + 10;
    d->vel.x = 0.0f;
    d->vel.y = (150.0f + fn_1_2BBB4(200.0f)) * (1.0 / 60.0);
    d->vel.z = 0.0f;
    d->accel.x = 200.0f * thisP->scale;
    d->pos.x = thisP->pos.x;
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z;
    d->pos.x += 100.0f * fn_1_2BBEC(-0.2f, 0.2f);
    d->pos.z += 100.0f * fn_1_2BBEC(-0.2f, 0.2f);
    d->scale = 100.0f * (0.2f + fn_1_2BBB4(0.2f));
    d->zRot = 0.017453292f * fn_1_2BBB4(360.0f);
    seed = RandNext();
    d->color.a = 0;
}

/* fn_1_1908 <- m751DLL:fn_1_14E8 (99%) */
/* Steam effect hook: fade in to the alpha limit (accel.x), fade out by the per-particle step, rise and grow. */
void fn_1_1908(M751FX *thisP, Mtx mtx)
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
                fn_1_1758(thisP, d);
            }
            alpha = d->color.a;
            if (d->time == 0) {
                alpha += d->parManId;
                if (alpha > d->accel.x) {
                    alpha = d->accel.x;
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
            d->vel.y += -0.27240694f;
            dy = 0.5f * (vy + d->vel.y);
            d->zRot += 0.008726646f;
            d->scale += 2.0f;
            d->pos.x += d->vel.x;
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

#pragma dont_inline on
/* fn_1_1C90 <- m751DLL:fn_1_186C (100%) */
/* Steam effect: start at pos with an alpha scale. */
void fn_1_1C90(M751FX *thisP, Vec *pos, f32 scale)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->active = 1;
    thisP->stop = 0;
    thisP->scale = scale;
    Hu3DModelAttrReset(thisP->model, M751_ATTR_DISPOFF);
}
#pragma dont_inline reset

/* fn_1_1D04 <- m751DLL:fn_1_18E0 (100%) */
/* Steam effect: restart at pos with every particle respawned at a random alpha. */
void fn_1_1D04(M751FX *thisP, Vec *pos)
{
    HU3D_PARTICLE *particle = thisP->particle;
    HU3D_PARTICLE_DATA *d = particle->data;
    s32 i;

    thisP->active = 1;
    thisP->stop = 0;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    for (i = 0; i < particle->maxCnt; i++, d++) {
        fn_1_1758(thisP, d);
        d->color.a = RandNext();
    }
}

#pragma dont_inline on
/* fn_1_1F0C <- m741DLL:fn_1_A2A4 (100%) */
void fn_1_1F0C(M741EMITTER *e, f32 speed)
{
    ((M751FX *)e)->scale = speed;
}
#pragma dont_inline reset

/* fn_1_1F14 <- m783DLL:fn_1_546C (100%) */
void fn_1_1F14(u8 *obj)
{
    obj[0x19] = 1;
}

/* fn_1_1F20 <- m751DLL:fn_1_49C8 (100%) */
void fn_1_1F20(M751SPRAY *thisP, s32 cam)
{
    Hu3DModelCameraSet(thisP->model, cam);
}

/* fn_1_1F5C <- m751DLL:fn_1_1B30 (100%) */
/* Dust effect: particle hook trampoline. */
void fn_1_1F5C(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751FX *fx = particle->work;

    fn_1_2378(fx, mtx);
}

#pragma dont_inline on
/* fn_1_1FA0 <- m751DLL:fn_1_1B74 (92%) */
/* Dust effect constructor: 0x20 particles of res anim 3 on camera bits 3. */
M751FX *fn_1_1FA0(M751FX *thisP)
{
    M751RES *r2;
    M751RES *r0;
    M751RES *r1;
    ANIMDATA ***pd;
    ANIMDATA **at;
    ANIMDATA **at2;
    ANIMDATA *a;
    s16 id;

    thisP->active = 0;
    
    { 
        r0 = lbl_1_bss_10;
        r1 = r0;
        r2 = r1;
        pd = (ANIMDATA ***)&r2->anims.data;
        at = *pd + (3);
        at2 = at;
        a = *at2; 
        (thisP->anim) = a; 
    };
    id = Hu3DParticleCreate(thisP->anim, 0x20);
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet((s32)id, fn_1_1F5C);
    Hu3DParticleColSet((s32)id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet((s32)id, lbl_1_rodata_8C);
    Hu3DParticleBlendModeSet((s32)id, 0);
    Hu3DParticleHookSet((s32)id, fn_1_1F5C);
    Hu3DModelLayerSet((s32)id, 5);
    Hu3DModelCameraSet((s32)id, 1);
    Hu3DModelPosSet((s32)id, lbl_1_rodata_8C, lbl_1_rodata_8C, lbl_1_rodata_8C);
    Hu3DModelRotSet((s32)id, lbl_1_rodata_8C, lbl_1_rodata_8C, lbl_1_rodata_8C);
    thisP->pos.x = lbl_1_rodata_8C;
    thisP->pos.y = lbl_1_rodata_8C;
    thisP->pos.z = lbl_1_rodata_8C;
    thisP->scale = lbl_1_rodata_D0;
    thisP->model = (s32)id;
    return thisP;
}
#pragma dont_inline reset

/* fn_1_214C <- m751DLL:fn_1_4214 (100%) */
M751SPRAY *fn_1_214C(M751SPRAY *thisP, s16 del)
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

/* fn_1_21AC <- m751DLL:fn_1_1D80 (100%) */
/* Dust effect: respawn one particle on the ground with a random outward velocity. */
void fn_1_21AC(M751FX *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;
    f32 scale;

    d->time = 0;
    d->parManId = (RandNext() & 7) + 3;
    d->vel.x = (100.0f * fn_1_2BBEC(-2.0f, 2.0f)) * (1.0 / 60.0);
    d->vel.y = (150.0f + fn_1_2BBB4(200.0f)) * (1.0 / 60.0);
    d->vel.z = (100.0f * fn_1_2BBEC(-2.0f, 2.0f)) * (1.0 / 60.0);
    scale = thisP->scale;
    PSVECScale(&d->vel, &d->vel, scale);
    d->pos.x = thisP->pos.x;
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z;
    d->pos.y = 0.0f;
    d->scale = thisP->scale * (100.0f * (0.4f + fn_1_2BBB4(0.4f)));
    d->zRot = 0.017453292f * fn_1_2BBB4(360.0f);
    seed = RandNext();
    d->color.a = 0;
}

/* fn_1_2378 <- m751DLL:fn_1_1F4C (100%) */
/* Dust effect hook: fade in by the per-particle step up to 200, fade out by 4, move with drag. */
void fn_1_2378(M751FX *thisP, Mtx mtx)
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
                continue;
            }
            alpha = d->color.a;
            if (d->time == 0) {
                alpha += d->parManId;
                if (alpha > 200) {
                    alpha = 200;
                    d->time++;
                }
            } else {
                alpha -= 8;
                if (alpha < 0) {
                    alpha = 0;
                    d->time = 0xFF;
                    d->scale = 0.0f;
                    continue;
                }
            }
            d->color.a = alpha;
            vy = d->vel.y;
            d->vel.y += -0.5448139f;
            dy = 0.5f * (vy + d->vel.y);
            d->zRot += 0.008726646f;
            d->scale += 2.0f;
            d->pos.x += d->vel.x;
            d->pos.y += dy;
            d->pos.z += d->vel.z;
            d->vel.x *= 0.99f;
            d->vel.z *= 0.99f;
            idle = 0;
        }
        if (idle == 1) {
            thisP->active = 0;
            Hu3DModelAttrSet(thisP->model, M751_ATTR_DISPOFF);
        }
    }
}

/* fn_1_2570 <- m751DLL:fn_1_2144 (100%) */
/* Dust effect: burst at pos (scale clamped to 2), every particle respawned. */
void fn_1_2570(M751FX *thisP, Vec *pos, f32 scale)
{
    HU3D_PARTICLE *particle = thisP->particle;
    HU3D_PARTICLE_DATA *d = particle->data;
    s32 i;

    thisP->active = 1;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->scale = scale;
    if (thisP->scale > 2.0f) {
        thisP->scale = 2.0f;
    }
    Hu3DModelAttrReset(thisP->model, M751_ATTR_DISPOFF);
    for (i = 0; i < particle->maxCnt; i++, d++) {
        fn_1_21AC(thisP, d);
        d->color.a = RandNext();
    }
}

/* fn_1_27CC <- m751DLL:fn_1_23A0 (100%) */
/* Mist ring: particle hook trampoline. */
void fn_1_27CC(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751FXOBJ *fx = particle->work;

    fn_1_2C94(fx, mtx);
}

/* fn_1_2810 <- m751DLL:fn_1_23E4 (95%) */
/* Mist ring constructor: up to 0x40 particles (32 per metre of radius) at pos. */
M751FXOBJ *fn_1_2810(M751FXOBJ *thisP, s32 cam, Vec *pos, Vec *size, Vec *rot)
{
    s16 id;
    s32 cnt;

    fn_1_22D68(thisP, 6);
    thisP->obj.vtbl = (void **)lbl_1_data_E8;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->size = *size;
    thisP->active = 0;
    thisP->stop = 0;
    thisP->cam = cam;
    {
        M751RES *res;
        M751RES *r0 = lbl_1_bss_10;
        M751RES *r1 = r0;

        res = r1;
        cnt = lbl_1_rodata_E4 * thisP->size.z;
        if (cnt > 0x40) {
            cnt = 0x40;
        }
        {
            ANIMDATA ***pd = (ANIMDATA ***)&res->anims.data;
            ANIMDATA **at = *pd + 3;
            ANIMDATA **at2 = at;
            ANIMDATA *a = *at2;

            thisP->anim = a;
        }
    }
    id = Hu3DParticleCreate(thisP->anim, cnt);
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet((s32)id, fn_1_27CC);
    Hu3DParticleColSet((s32)id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet((s32)id, lbl_1_rodata_8C);
    Hu3DParticleBlendModeSet((s32)id, 0);
    Hu3DParticleHookSet((s32)id, fn_1_27CC);
    Hu3DModelLayerSet((s32)id, 5);
    Hu3DModelCameraSet((s32)id, 1);
    Hu3DModelPosSetV((s32)id, &thisP->pos);
    Hu3DModelRotSetV((s32)id, &thisP->rot);
    thisP->active = 1;
    thisP->stop = 0;
    Hu3DModelAttrReset((s32)id, M751_ATTR_DISPOFF);
    thisP->rot.x = rot->x;
    thisP->rot.y = rot->y;
    thisP->rot.z = rot->z;
    thisP->model = (s32)id;
    fn_1_3030(thisP, pos);
    return thisP;
}

/* fn_1_2A28 <- m784DLL:fn_1_27AC (100%) */
M784PARTICLE *fn_1_2A28(M784PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_E8;
        thisP->particle->work = NULL;
        Hu3DModelKill(thisP->model);
        fn_1_22E44(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_2AA0 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_2AA0(void)
{
}

/* fn_1_2AA4 <- m751DLL:fn_1_2760 (100%) */
/* Mist ring: respawn one particle on the circle of radius 100 * size.z (angle 30..150 degrees). */
void fn_1_2AA4(M751FXOBJ *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;
    f32 r;
    f32 a;

    d->time = 0;
    d->parManId = (RandNext() & 0xF) + 10;
    d->vel.x = 0.0f;
    d->vel.y = (150.0f + fn_1_2BBB4(200.0f)) * (1.0 / 60.0);
    d->vel.z = fn_1_2BBB4(100.0f) * (1.0 / 60.0);
    r = 100.0f * thisP->size.z;
    a = M_PI * (30.0f + fn_1_2BBB4(120.0f)) / 180.0;
    d->pos.x = r * cos(a);
    d->pos.y = 0.0f;
    d->pos.z = r * sin(a);
    d->scale = 0.5f * thisP->size.z * (100.0f * (0.4f + fn_1_2BBB4(0.2f)));
    d->zRot = 0.017453292f * fn_1_2BBB4(360.0f);
    seed = RandNext();
    d->color.a = 0;
}

/* fn_1_2C94 <- m751DLL:fn_1_2950 (100%) */
/* Mist ring hook: fade in by the per-particle step up to 200, fade out, rise and drift. */
void fn_1_2C94(M751FXOBJ *thisP, Mtx mtx)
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
                fn_1_2AA4(thisP, d);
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
                    d->scale = lbl_1_rodata_8C;
                    continue;
                }
            }
            d->color.a = alpha;
            vy = d->vel.y;
            d->vel.y += -0.27240694f;
            dy = lbl_1_rodata_B8 * (vy + d->vel.y);
            d->zRot += lbl_1_rodata_BC;
            d->scale += lbl_1_rodata_100;
            d->vel.z *= lbl_1_rodata_104;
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

/* fn_1_3030 <- m751DLL:fn_1_2CEC (100%) */
/* Mist ring: restart at pos with every particle respawned at a random alpha. */
void fn_1_3030(M751FXOBJ *thisP, Vec *pos)
{
    HU3D_PARTICLE *particle = thisP->particle;
    HU3D_PARTICLE_DATA *d = particle->data;
    s32 i;

    thisP->active = 1;
    thisP->stop = 0;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    for (i = 0; i < particle->maxCnt; i++, d++) {
        fn_1_2AA4(thisP, d);
        d->color.a = RandNext();
    }
}

/* fn_1_3278 <- m783DLL:fn_1_546C (100%) */
void fn_1_3278(u8 *obj)
{
    obj[0x41] = 1;
}

/* fn_1_3284 <- m751DLL:fn_1_2F40 (100%) */
void fn_1_3284(M751FXOBJ *thisP, s32 cam)
{
    Hu3DModelCameraSet(thisP->model, cam);
}

/* fn_1_32C0 <- m751DLL:fn_1_2F7C (100%) */
/* Ripple: model hook trampoline (hookData = the ripple). */
void fn_1_32C0(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_35D4(model->hookData, mtx);
}

#pragma dont_inline on
/* fn_1_32F8 <- m751DLL:fn_1_2FB4 (90%) */
/* Ripple constructor: hook model on layer 5 with res anim 4. */
M751RIPPLE *fn_1_32F8(M751RIPPLE *thisP)
{
    M751RES *r2;
    M751RES *r0;
    M751RES *r1;
    ANIMDATA ***pd;
    ANIMDATA **at;
    ANIMDATA **at2;
    ANIMDATA *a;
    fn_1_22D68(thisP, 6);
    fn_1_26B1C(&thisP->rec, fn_1_32C0);
    thisP->obj.vtbl = (void **)lbl_1_data_D8;
    thisP->active = 0;
    thisP->t = lbl_1_rodata_8C;
    thisP->alpha = lbl_1_rodata_8C;
    thisP->enabled = 0;
    
    { 
        r0 = lbl_1_bss_10;
        r1 = r0;
        r2 = r1;
        pd = (ANIMDATA ***)&r2->anims.data;
        at = *pd + (4);
        at2 = at;
        a = *at2; 
        (thisP->anim) = a; 
    };
    fn_1_27424(&thisP->rec, thisP);
    fn_1_27278(&thisP->rec, 5);
    fn_1_272B0(&thisP->rec, 1);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_33D4 <- m784DLL:fn_1_14644 (100%) */
M784MODELREC *fn_1_33D4(M784MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_26E9C((M784MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

#pragma dont_inline on
/* fn_1_3434 <- m783DLL:fn_1_DF68 (100%) */
/* Falling object dtor: releases its model, then the base object. */
void *fn_1_3434(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_D8;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_26E9C(&thisP->model, -1);
            }
        }
        fn_1_22E44(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

#pragma dont_inline reset
/* Ripple: start at pos (below it) with the given rotation, full opacity. */
void fn_1_34BC(M751RIPPLE *thisP, Vec *pos, Vec *rot)
{
    if (thisP->enabled != 0) {
        thisP->pos.x = pos->x;
        thisP->pos.y = pos->y;
        thisP->pos.z = pos->z;
        thisP->pos.y -= lbl_1_rodata_108;
        thisP->rot.x = rot->x;
        thisP->rot.y = rot->y;
        thisP->rot.z = rot->z;
        thisP->alpha = lbl_1_rodata_D0;
        thisP->active = 1;
    }
}

/* fn_1_352C <- m751DLL:fn_1_4BF0 (100%) */
void fn_1_352C(M751SHADOW *thisP, s32 cam)
{
    fn_1_272B0(&thisP->rec, cam);
}

/* fn_1_3564 <- m783DLL:fn_1_546C (100%) */
void fn_1_3564(u8 *obj)
{
    ((M751RIPPLE *)obj)->enabled = 1;
}

/* fn_1_3570 <- m741DLL:fn_1_A2A4 (100%) */
void fn_1_3570(M741EMITTER *e, f32 speed)
{
    ((M751RIPPLE *)e)->alpha = speed;
}

/* fn_1_3578 <- m751DLL:fn_1_321C (100%) */
/* Ripple update: advance t by 1/60 and stop at 1. */
void fn_1_3578(M751RIPPLE *thisP)
{
    if (thisP->active) {
        thisP->t += 1.0 / 60.0;
        if (!(thisP->t < lbl_1_rodata_D0)) {
            thisP->t = lbl_1_rodata_8C;
            thisP->active = 0;
        }
    }
}

/* fn_1_35D4 <- m751DLL:fn_1_3278 (97%) */
/* Ripple draw: quad of 200x200 scaled up to 2.5x while it fades. */
void fn_1_35D4(M751RIPPLE *thisP, Mtx cam)
{
    Mtx mT;
    Mtx mS;
    Mtx mR;
    f32 alpha;
    f32 s;
    f32 ofs;

    if (thisP->enabled && thisP->active) {
        alpha = 255.0f * (1.0f - thisP->t) * thisP->alpha;
        if (alpha <= lbl_1_rodata_8C) {
            return;
        }
        ofs = lbl_1_rodata_114 * (lbl_1_rodata_A0 * thisP->t);
        PSMTXTrans(mT, thisP->pos.x, thisP->pos.y, thisP->pos.z + ofs);
        s = lbl_1_rodata_D0 + lbl_1_rodata_114 * thisP->t;
        PSMTXScale(mS, s, lbl_1_rodata_D0, s);
        PSMTXRotRad(mR, 'y', lbl_1_rodata_AC * thisP->rot.y);
        PSMTXConcat(cam, mT, mT);
        PSMTXConcat(mT, mR, mR);
        PSMTXConcat(mR, mS, mS);
        GXLoadPosMtxImm(mS, 0);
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
        {
            GXColor color = { 0xE0, 0xFF, 0xFF, 0x00 };

            color.a = alpha;
            GXSetTevColor(GX_TEVREG0, color);
        }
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
        GXWGFifo.f32 = lbl_1_rodata_118;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_118;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = lbl_1_rodata_11C;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_118;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = lbl_1_rodata_11C;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_11C;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_118;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_11C;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_8C;
    }
}

/* fn_1_3B00 <- m751DLL:fn_1_2F7C (100%) */
/* Ripple: model hook trampoline (hookData = the ripple). */
void fn_1_3B00(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_3DC0(model->hookData, mtx);
}

#pragma dont_inline on
M761EFF2 *fn_1_3B38(M761EFF2 *thisP)
{
    M751RES *r2;
    M751RES *r0;
    M751RES *r1;
    ANIMDATA ***pd;
    ANIMDATA **at;
    ANIMDATA **at2;
    ANIMDATA *a;

    fn_1_22D68((M783OBJ *)thisP, 6);
    fn_1_26B1C(&thisP->rec, fn_1_3B00);
    thisP->obj.vtbl = (void **)lbl_1_data_C8;
    thisP->f30 = lbl_1_rodata_11C;
    thisP->b34 = 0;
    thisP->f38 = lbl_1_rodata_8C;
    thisP->f3c = lbl_1_rodata_8C;
    thisP->b40 = 0;
    r0 = lbl_1_bss_10;
    r1 = r0;
    r2 = r1;
    pd = (ANIMDATA ***)&r2->anims.data;
    at = *pd + 4;
    at2 = at;
    a = *at2;
    thisP->anim = a;
    fn_1_27424(&thisP->rec, thisP);
    fn_1_27278(&thisP->rec, 5);
    fn_1_272B0(&thisP->rec, 1);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_3C24 <- m783DLL:fn_1_DF68 (100%) */
/* Falling object dtor: releases its model, then the base object. */
void *fn_1_3C24(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_C8;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_26E9C(&thisP->model, -1);
            }
        }
        fn_1_22E44(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

#pragma dont_inline on
#pragma dont_inline reset
/* fn_1_3CAC <- m751DLL:fn_1_318C (94%) */
/* Ripple: start at pos (20 below) with rotation and opacity. */
void fn_1_3CAC(M751RIPPLE *thisP, Vec *pos, Vec *rot, f32 alpha)
{
    if (*((u8 *)thisP + 0x40) != 0) {
        thisP->pos.x = pos->x;
        thisP->pos.y = pos->y;
        thisP->pos.z = pos->z;
        thisP->pos.y -= lbl_1_rodata_108;
        thisP->rot.x = rot->x;
        thisP->rot.y = rot->y;
        thisP->rot.z = rot->z;
        *((f32 *)((u8 *)thisP + 0x3C)) = alpha;
        *((u8 *)thisP + 0x34) = 1;
    }
}
#pragma dont_inline reset

/* fn_1_3D10 <- m751DLL:fn_1_4BF0 (100%) */
void fn_1_3D10(M751SHADOW *thisP, s32 cam)
{
    fn_1_272B0(&thisP->rec, cam);
}

/* fn_1_3D48 <- m741DLL:fn_1_A2A4 (100%) */
void fn_1_3D48(M741EMITTER *e, f32 speed)
{
    ((M761WAKE *)e)->size = speed;
}

#pragma dont_inline on
/* fn_1_3D50 <- m783DLL:fn_1_546C (100%) */
void fn_1_3D50(u8 *obj)
{
    ((M761WAKE *)obj)->enabled = 1;
}
#pragma dont_inline reset

/* fn_1_3D5C <- m741DLL:fn_1_A2A4 (100%) */
void fn_1_3D5C(M741EMITTER *e, f32 speed)
{
    ((M761WAKE *)e)->alpha = speed;
}

/* fn_1_3D64 <- m751DLL:fn_1_321C (100%) */
/* Ripple update: advance t by 1/60 and stop at 1. */
void fn_1_3D64(M751RIPPLE *thisP)
{
    if (*((u8 *)thisP + 0x34) != 0) {
        *((f32 *)((u8 *)thisP + 0x38)) += 1.0 / 60.0;
        if (!(*((f32 *)((u8 *)thisP + 0x38)) < lbl_1_rodata_D0)) {
            *((f32 *)((u8 *)thisP + 0x38)) = lbl_1_rodata_8C;
            *((u8 *)thisP + 0x34) = 0;
        }
    }
}

/* fn_1_3DC0 <- m751DLL:fn_1_3278 (88%) */
/* Ripple draw: quad of 200x200 scaled up to 2.5x while it fades. */
void fn_1_3DC0(M761WAKE *thisP, Mtx cam)
{
    Mtx mT;
    Mtx mS;
    Mtx mR;
    f32 size;
    f32 alpha;
    f32 s;
    f32 ofs;

    if (thisP->enabled && thisP->active) {
        alpha = 255.0f * (1.0f - thisP->t) * thisP->alpha;
        if (alpha <= lbl_1_rodata_8C) {
            return;
        }
        ofs = lbl_1_rodata_A0 * thisP->t;
        PSMTXTrans(mT, thisP->pos.x, thisP->pos.y, thisP->pos.z + ofs);
        s = lbl_1_rodata_D0 + lbl_1_rodata_114 * thisP->t;
        PSMTXScale(mS, s, lbl_1_rodata_D0, s);
        PSMTXRotRad(mR, 'y', lbl_1_rodata_AC * thisP->rot.y);
        PSMTXConcat(cam, mT, mT);
        PSMTXConcat(mT, mR, mR);
        PSMTXConcat(mR, mS, mS);
        GXLoadPosMtxImm(mS, 0);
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
        {
            GXColor color = { 0xE0, 0xFF, 0xFF, 0x00 };

            color.a = alpha;
            GXSetTevColor(GX_TEVREG0, color);
        }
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
        size = thisP->size;
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXWGFifo.f32 = -size;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = -size;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = size;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = -size;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = size;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = size;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = -size;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = size;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_8C;
    }
}

/* fn_1_42A0 <- m751DLL:fn_1_3770 (100%) */
/* Wave rings: model hook trampoline. */
void fn_1_42A0(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_454C(model->hookData, mtx);
}

#pragma dont_inline on
/* fn_1_42D8 <- m751DLL:fn_1_37A8 (94%) */
/* Wave rings constructor: hook model on layer 5 with res anim 4, ring phases 0, 1/3, 2/3. */
M751RINGS *fn_1_42D8(M751RINGS *thisP, s32 cam, Vec *pos, Vec *rot, Vec *size)
{
    s32 i;

    fn_1_22D68(thisP, 6);
    fn_1_26B1C(&thisP->rec, fn_1_42A0);
    thisP->obj.vtbl = (void **)lbl_1_data_B8;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->size = *size;
    thisP->cam = cam;
    {
        M751RES *r2;
        M751RES *r0;
        M751RES *r1;
        ANIMDATA ***pd;
        ANIMDATA **at;
        ANIMDATA **at2;
        ANIMDATA *a;

        r0 = lbl_1_bss_10;
        r1 = r0;
        r2 = r1;
        pd = (ANIMDATA ***)&r2->anims.data;
        at = *pd + 4;
        at2 = at;
        a = *at2;
        thisP->anim = a;
    }
    fn_1_27424(&thisP->rec, thisP);
    fn_1_27278(&thisP->rec, 5);
    fn_1_272B0(&thisP->rec, 1);
    for (i = 0; i < 3; i++) {
        thisP->t[i] = lbl_1_rodata_124 * i;
    }
    return thisP;
}

/* fn_1_4438 <- m783DLL:fn_1_DF68 (100%) */
/* Falling object dtor: releases its model, then the base object. */
void *fn_1_4438(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_B8;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_26E9C(&thisP->model, -1);
            }
        }
        fn_1_22E44(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

/* Scroll the three texture offsets, wrapping at 1. */
void fn_1_44C0(M761SCROLL *thisP)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        thisP->uv[i] += lbl_1_rodata_90;
        if (thisP->uv[i] > lbl_1_rodata_D0) {
            thisP->uv[i] -= lbl_1_rodata_D0;
        }
    }
}

#pragma dont_inline reset
/* fn_1_454C <- m751DLL:fn_1_3B24 (100%) */
/* Wave rings draw: three quads that grow with their phase and fade out. */
void fn_1_454C(M751RINGS *thisP, Mtx cam)
{
    Mtx mT;
    Mtx mR;
    Mtx m;
    s32 i;
    f32 alpha;
    f32 r;
    f32 off;

    PSMTXTrans(mT, thisP->pos.x, thisP->pos.y, thisP->pos.z);
    PSMTXRotRad(mR, 'y', lbl_1_rodata_AC * thisP->rot.y);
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
        alpha = lbl_1_rodata_110 * (lbl_1_rodata_D0 - thisP->t[i]);
        {
            GXColor color = { 0xE0, 0xFF, 0xFF, 0x00 };

            color.a = alpha;
            GXSetTevColor(GX_TEVREG0, color);
        }
        PSMTXConcat(cam, mT, m);
        PSMTXConcat(m, mR, m);
        GXLoadPosMtxImm(m, 0);
        r = lbl_1_rodata_A0 * (lbl_1_rodata_114 * (thisP->t[i] * thisP->size.z));
        off = lbl_1_rodata_A0 * (-thisP->t[i] * thisP->size.z);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXWGFifo.f32 = -r;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = -r + off;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = r;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = -r + off;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = r;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = r + off;
        GXWGFifo.f32 = lbl_1_rodata_D0;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = -r;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = r + off;
        GXWGFifo.f32 = lbl_1_rodata_8C;
        GXWGFifo.f32 = lbl_1_rodata_8C;
    }
}

/* fn_1_4A08 <- m751DLL:fn_1_1B30 (100%) */
/* Dust effect: particle hook trampoline. */
void fn_1_4A08(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751FX *fx = particle->work;

    fn_1_4E18(fx, mtx);
}

/* fn_1_4A4C <- m751DLL:fn_1_1B74 (96%) */
/* Dust effect constructor: 0x20 particles of res anim 3 on camera bits 3. */
M751SPRAY *fn_1_4A4C(M751SPRAY *thisP)
{
    M751RES *r2;
    M751RES *r0;
    M751RES *r1;
    ANIMDATA ***pd;
    ANIMDATA **at;
    ANIMDATA **at2;
    ANIMDATA *a;
    s16 id;

    thisP->active = 0;
    thisP->stop = 0;
    
    { 
        r0 = lbl_1_bss_10;
        r1 = r0;
        r2 = r1;
        pd = (ANIMDATA ***)&r2->anims.data;
        at = *pd + (6);
        at2 = at;
        a = *at2; 
        (thisP->anim) = a; 
    };
    id = Hu3DParticleCreate(thisP->anim, 0x40);
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet((s32)id, fn_1_4A08);
    Hu3DParticleColSet((s32)id, 0xE0, 0xFF, 0x90);
    Hu3DParticleTPLvlSet((s32)id, lbl_1_rodata_8C);
    Hu3DParticleBlendModeSet((s32)id, 0);
    Hu3DParticleHookSet((s32)id, fn_1_4A08);
    Hu3DModelLayerSet((s32)id, 5);
    Hu3DModelCameraSet((s32)id, 1);
    Hu3DModelPosSet((s32)id, lbl_1_rodata_8C, lbl_1_rodata_8C, lbl_1_rodata_8C);
    Hu3DModelRotSet((s32)id, lbl_1_rodata_8C, lbl_1_rodata_8C, lbl_1_rodata_8C);
    thisP->pos.x = lbl_1_rodata_8C;
    thisP->pos.y = lbl_1_rodata_8C;
    thisP->pos.z = lbl_1_rodata_8C;
    thisP->vel.x = lbl_1_rodata_8C;
    thisP->vel.y = lbl_1_rodata_8C;
    thisP->vel.z = lbl_1_rodata_8C;
    thisP->model = (s32)id;
    return thisP;
}

/* fn_1_4C20 <- m751DLL:fn_1_4214 (100%) */
M751SPRAY *fn_1_4C20(M751SPRAY *thisP, s16 del)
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

/* fn_1_4C80 <- m751DLL:fn_1_4274 (100%) */
/* Spray: respawn one particle near the effect position. */
void fn_1_4C80(M751SPRAY *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;

    d->time = 0;
    d->parManId = (RandNext() & 0xF) + 10;
    d->vel.x = 0.0f;
    d->vel.y = (150.0f + fn_1_2BBB4(200.0f)) * (1.0 / 60.0);
    d->vel.z = 0.0f;
    d->pos.x = thisP->pos.x;
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z;
    d->pos.x += 100.0f * fn_1_2BBEC(-0.2f, 0.2f);
    d->pos.z += 100.0f * fn_1_2BBEC(-0.2f, 0.2f);
    d->scale = 100.0f * (0.2f + fn_1_2BBB4(0.2f));
    d->zRot = 0.017453292f * fn_1_2BBB4(360.0f);
    seed = RandNext();
    d->color.a = 0;
}

/* fn_1_4E18 <- m751DLL:fn_1_440C (100%) */
/* Spray hook: fade in by the per-particle step up to 200, fade out, rise and grow. */
void fn_1_4E18(M751SPRAY *thisP, Mtx mtx)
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
                fn_1_4C80(thisP, d);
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
            d->vel.y += -0.27240694f;
            dy = 0.5f * (vy + d->vel.y);
            d->zRot += 0.008726646f;
            d->scale += 2.0f;
            d->pos.x += d->vel.x;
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

/* fn_1_5154 <- m751DLL:fn_1_4748 (100%) */
/* Spray: start at pos. */
void fn_1_5154(M751SPRAY *thisP, Vec *pos)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->active = 1;
    thisP->stop = 0;
    Hu3DModelAttrReset(thisP->model, M751_ATTR_DISPOFF);
}

#pragma dont_inline on
/* fn_1_51BC <- m783DLL:fn_1_17098 (100%) */
void fn_1_51BC(M751SPRAY *thisP, Vec *vel)
{
    thisP->vel.x = vel->x;
    thisP->vel.y = vel->y;
    thisP->vel.z = vel->z;
}

#pragma dont_inline reset
/* fn_1_51D8 <- m751DLL:fn_1_47CC (100%) */
/* Spray: restart at pos with every particle respawned at a random alpha. */
void fn_1_51D8(M751SPRAY *thisP, Vec *pos)
{
    HU3D_PARTICLE *particle = thisP->particle;
    HU3D_PARTICLE_DATA *d = particle->data;
    s32 i;

    thisP->active = 1;
    thisP->stop = 0;
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    for (i = 0; i < particle->maxCnt; i++, d++) {
        fn_1_4C80(thisP, d);
        d->color.a = RandNext();
    }
}

/* fn_1_53C8 <- m783DLL:fn_1_546C (100%) */
void fn_1_53C8(u8 *obj)
{
    obj[0x25] = 1;
}

/* fn_1_53D4 <- m751DLL:fn_1_49C8 (100%) */
void fn_1_53D4(M751SPRAY *thisP, s32 cam)
{
    Hu3DModelCameraSet(thisP->model, cam);
}

/* fn_1_5410 <- m751DLL:fn_1_4A04 (100%) */
/* Shadow: model hook trampoline. */
void fn_1_5410(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_56E4(model->hookData, mtx);
}

#pragma dont_inline on
/* fn_1_5448 <- m751DLL:fn_1_4A3C (97%) */
/* Shadow constructor: hook model with res anim 5, visible, on the given layer and camera bits. */
M751SHADOW *fn_1_5448(M751SHADOW *thisP, s32 cam, f32 size, s32 layer)
{
    M751RES *r2;
    M751RES *r0;
    M751RES *r1;
    ANIMDATA ***pd;
    ANIMDATA **at;
    ANIMDATA **at2;
    ANIMDATA *a;
    fn_1_22D68(thisP, 6);
    fn_1_26B1C(&thisP->rec, fn_1_5410);
    thisP->obj.vtbl = (void **)lbl_1_data_A8;
    thisP->size = size;
    thisP->alpha = lbl_1_rodata_D0;
    { 
        r0 = lbl_1_bss_10; 
        r1 = r0; 
        r2 = r1; 
        pd = (ANIMDATA ***)&r2->anims.data; 
        at = *pd + (5); 
        at2 = at; 
        a = *at2; 
        (thisP->anim) = a; 
    };
    fn_1_26F1C(&thisP->rec, M751_ATTR_DISPOFF);
    fn_1_26EE4(&thisP->rec, 0x4000);
    thisP->pos.x = lbl_1_rodata_8C;
    thisP->pos.y = lbl_1_rodata_8C;
    thisP->pos.z = lbl_1_rodata_8C;
    fn_1_27424(&thisP->rec, thisP);
    fn_1_27278(&thisP->rec, layer);
    fn_1_272B0(&thisP->rec, cam);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_5568 <- m783DLL:fn_1_DF68 (100%) */
/* Falling object dtor: releases its model, then the base object. */
void *fn_1_5568(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_A8;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_26E9C(&thisP->model, -1);
            }
        }
        fn_1_22E44(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

/* fn_1_55F0 <- m783DLL:fn_1_17098 (100%) */
void fn_1_55F0(Vec *dst, Vec *src)
{
    ((M784LOOK *)dst)->target.x = src->x;
    ((M784LOOK *)dst)->target.y = src->y;
    ((M784LOOK *)dst)->target.z = src->z;
}

#pragma dont_inline reset
/* fn_1_560C <- m751DLL:fn_1_4BF0 (100%) */
void fn_1_560C(M751SHADOW *thisP, s32 cam)
{
    fn_1_272B0(&thisP->rec, cam);
}

#pragma dont_inline on
/* fn_1_5644 <- m741DLL:fn_1_A2A4 (100%) */
void fn_1_5644(M741EMITTER *e, f32 speed)
{
    e->gravity = speed;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_564C(u8 *thisP, s32 layer)
{
    fn_1_27278((M784MODELREC *)(thisP + 0x10), layer);
}
#pragma dont_inline reset

/* fn_1_5684 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_5684(void)
{
}

#pragma dont_inline on
/* fn_1_5688 <- m751DLL:fn_1_4C2C (100%) */
/* Shadow: show (1) or hide. */
void fn_1_5688(M751SHADOW *thisP, u8 show)
{
    if (show == 1) {
        fn_1_26F1C(&thisP->rec, M751_ATTR_DISPOFF);
    } else {
        fn_1_26EE4(&thisP->rec, M751_ATTR_DISPOFF);
    }
}
#pragma dont_inline reset

/* fn_1_56DC <- m741DLL:fn_1_A2A4 (100%) */
void fn_1_56DC(M741EMITTER *e, f32 speed)
{
    ((M751SHADOW *)e)->size = speed;
}

/* fn_1_56E4 <- m751DLL:fn_1_4C80 (97%) */
/* Shadow draw: dark blue square, depth test off. */
void fn_1_56E4(M751SHADOW *thisP, Mtx cam)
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
        GXColor color = { 0x00, 0x00, 0x40, 0xA0 };

        color.a = color.a * thisP->alpha;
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
    GXWGFifo.f32 = lbl_1_rodata_8C;
    GXWGFifo.f32 = -s;
    GXWGFifo.f32 = lbl_1_rodata_8C;
    GXWGFifo.f32 = lbl_1_rodata_8C;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = lbl_1_rodata_8C;
    GXWGFifo.f32 = -s;
    GXWGFifo.f32 = lbl_1_rodata_D0;
    GXWGFifo.f32 = lbl_1_rodata_8C;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = lbl_1_rodata_8C;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = lbl_1_rodata_D0;
    GXWGFifo.f32 = lbl_1_rodata_D0;
    GXWGFifo.f32 = -s;
    GXWGFifo.f32 = lbl_1_rodata_8C;
    GXWGFifo.f32 = s;
    GXWGFifo.f32 = lbl_1_rodata_8C;
    GXWGFifo.f32 = lbl_1_rodata_D0;
}

/* fn_1_5ACC <- m784DLL:fn_1_1210 (100%) */
/* Base of the marker class: only the vtable pointers and the sub object are torn down. */
M784MARK *fn_1_5ACC(M784MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_11C;
        thisP->vtbl14 = lbl_1_data_11C + 0x10;
        fn_1_25350((struct M784Hook_s *)thisP->sub10, 0);
        fn_1_22E44(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_5B4C <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_5B4C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_5ACC
}

/* fn_1_5B54 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_5B54(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_14D4
}

/* fn_1_5B5C <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_5B5C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_142C
}

/* fn_1_5B64 <- m784DLL:fn_1_4594 (100%) */
/* Sprite load (+lock). */
ANIMDATA *fn_1_5B64(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

#define M761_RES_VAL(k) ANIMDATA *val##k
#define M761_RES_ANIM(k) ANIMDATA *anim##k
#define M761_RES_TMP(k) ANIMDATA *a##k; ANIMDATA *b##k; s32 **pd##k; s32 *end##k
#define M761_RES_PUSH(k, id) \
    anim##k = HuSprAnimRead(HuDataSelHeapReadNum((id), 0x10000000, 2)); \
    HuSprAnimLock(anim##k); \
    (void)anim##k; /* MATCH HACK */ \
    a##k = anim##k; \
    b##k = a##k; \
    val##k = b##k; \
    pd##k = &thisP->anims.data; \
    (void)pd##k; /* MATCH HACK */ \
    end##k = *pd##k + thisP->anims.count; \
    VecInsert((M784INTVEC *)&thisP->anims, end##k, 1, (s32 *)&val##k);

M761RES *fn_1_5BB0(M761RES *thisP)
{
    M761_RES_VAL(0);
    M761_RES_VAL(1);
    M761_RES_VAL(2);
    M761_RES_VAL(3);
    M761_RES_VAL(4);
    M761_RES_VAL(5);
    M761_RES_VAL(6);
    M751INTVEC *volatile v0;
    M751INTVEC *volatile v1;
    M751INTVEC *volatile v2;
    M751INTVEC *volatile v3;
    M751INTVEC *p0;
    M751INTVEC *p1;
    M751INTVEC *p2;
    M751INTVEC *p3;
    M761_RES_ANIM(0);
    M761_RES_ANIM(1);
    M761_RES_ANIM(2);
    M761_RES_ANIM(3);
    M761_RES_ANIM(4);
    M761_RES_ANIM(5);
    M761_RES_ANIM(6);
    M761_RES_TMP(0);
    M761_RES_TMP(1);
    M761_RES_TMP(2);
    M761_RES_TMP(3);
    M761_RES_TMP(4);
    M761_RES_TMP(5);
    M761_RES_TMP(6);

    lbl_1_bss_10 = thisP;
    fn_1_1D834(thisP);
    thisP->vtbl = lbl_1_data_140;
    v0 = &thisP->anims;
    p0 = v0;
    p0->unk0 = 0;
    p0->count = 0;
    p0->data = NULL;
    v1 = &thisP->models;
    p1 = v1;
    p1->unk0 = 0;
    p1->count = 0;
    p1->data = NULL;
    v2 = &thisP->vecA;
    p2 = v2;
    p2->unk0 = 0;
    p2->count = 0;
    p2->data = NULL;
    v3 = &thisP->vecB;
    p3 = v3;
    p3->unk0 = 0;
    p3->count = 0;
    p3->data = NULL;
    M761_RES_PUSH(0, 0x8B0006);
    M761_RES_PUSH(1, 0x8B0008);
    M761_RES_PUSH(2, 0x8B0007);
    M761_RES_PUSH(3, 0x8B0009);
    M761_RES_PUSH(4, 0x8B000A);
    M761_RES_PUSH(5, 0x8B000B);
    M761_RES_PUSH(6, 0x8B000C);
    fn_1_1D93C(thisP, 0);
    fn_1_1D93C(thisP, 2);
    return thisP;
}

/* fn_1_5F88 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_5F88(M784INTVEC *thisP, s16 del)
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

/* fn_1_601C <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_601C(M784INTVEC *thisP, s16 del)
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

#pragma dont_inline off
/* fn_1_60A8 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_60A8(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_777C(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_6108 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_6108(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_777C((LNODE_784 *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
/* fn_1_6160 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_6160(M784INTVEC *thisP, s16 del)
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

/* fn_1_61F4 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_61F4(M784INTVEC *thisP, s16 del)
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

/* fn_1_6280 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_6280(M784INTVEC *thisP, s16 del)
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

/* fn_1_6314 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_6314(M784INTVEC *thisP, s16 del)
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

#pragma dont_inline on
/* Resource holder dtor: kill the sprite anims, models, free the vectors, clear the singleton. */
M761RES *fn_1_63A0(M761RES *thisP, s16 del)
{
    if (thisP != 0) {
        void (*volatile fret)(ANIMDATA *);
        void (**pf)(ANIMDATA *);
        void (*volatile f)(ANIMDATA *);
        void (*volatile fslot)(ANIMDATA *);
        ANIMDATA **it;
        ANIMDATA **end;
        ANIMDATA *a;
        void *buf;
        void *buf2;
        void *buf3;
        ANIMDATA **e0;
        ANIMDATA **e1;
        ANIMDATA **pd1;
        ANIMDATA **pd;
        ANIMDATA **volatile t1;
        ANIMDATA **volatile t2;

        thisP->vtbl = lbl_1_data_140;
        fslot = HuSprAnimKill;
        pf = (void (**)(ANIMDATA *))&fslot;
        f = *pf;
        pd1 = (ANIMDATA **)&thisP->anims.data;
        e0 = (ANIMDATA **)((u8 *)*pd1 + thisP->anims.count * 4);
        e1 = e0;
        end = e1;
        pd = (ANIMDATA **)&thisP->anims.data;
        t1 = (ANIMDATA **)*pd;
        t2 = t1;
        it = t2;
        for (; it != end; it++) {
            a = *it;
            f(a);
        }
        fret = f;
        fn_1_78C0((M782VEC *)&thisP->models);
        if (&thisP->vecB != 0) {
            if (&thisP->vecB != 0) {
                if (&thisP->vecB != 0) {
                    s32 **pd2 = &thisP->vecB.data;

                    if (*pd2 != 0) {
                        s32 **pd3 = &thisP->vecB.data;

                        buf = *pd3;
                        OpDelete(buf);
                    }
                }
            }
        }
        if (&thisP->vecA != 0) {
            if (&thisP->vecA != 0) {
                fn_1_777C((M784VEC *)&thisP->vecA, 0);
            }
        }
        if (&thisP->models != 0) {
            if (&thisP->models != 0) {
                if (&thisP->models != 0) {
                    s32 **pd2 = &thisP->models.data;

                    if (*pd2 != 0) {
                        s32 **pd3 = &thisP->models.data;

                        buf2 = *pd3;
                        OpDelete(buf2);
                    }
                }
            }
        }
        if (&thisP->anims != 0) {
            if (&thisP->anims != 0) {
                if (&thisP->anims != 0) {
                    s32 **pd2 = &thisP->anims.data;

                    if (*pd2 != 0) {
                        s32 **pd3 = &thisP->anims.data;

                        buf3 = *pd3;
                        OpDelete(buf3);
                    }
                }
            }
        }
        fn_1_1D850(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_10 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_65A0 <- m784DLL:Game_InitF (100%) */
void fn_1_65A0(void *data)
{
    struct M784StateObj_s *obj = OpNew(0x6C);

    if (obj != 0) {
        obj = fn_1_A81C(obj);
    }
}

/* fn_1_65E4 <- m784DLL:Game_InitF (100%) */
void fn_1_65E4(void *data)
{
    void *obj = OpNew(8);

    if (obj != 0) {
        obj = fn_1_900C(obj);
    }
}

/* Scene setup 1: background, fog, the two backdrop models, the path and the water. */
void fn_1_6628(M761RES *thisP)
{
    M784MODELREC *m;
    M784MODELREC *m2;
    M784MODELREC *n;
    M784MODELREC *n2;
    void *path;
    void *water;
    s32 **pd;
    s32 **pd2;
    s32 *end;
    s32 *end2;

    Hu3DBGColorSet(0, 0, 0);
    Hu3DFogSet(lbl_1_rodata_13C, lbl_1_rodata_140, 255, 255, 255);
    n = OpNew(sizeof(M784MODELREC));
    if (n != 0) {
        n = fn_1_26A38(n, 0x8B0001);
    }
    m = n;
    fn_1_27278(m, 0);
    fn_1_272B0(m, 1);
    pd = &thisP->models.data;
    end = *pd + thisP->models.count;
    VecInsert(&thisP->models, end, 1, (s32 *)&m);
    n2 = OpNew(sizeof(M784MODELREC));
    if (n2 != 0) {
        n2 = fn_1_26A38(n2, 0x8B0002);
    }
    m2 = n2;
    fn_1_27278(m2, 5);
    fn_1_272B0(m2, 1);
    fn_1_26EE4(m2, 0x4000);
    pd2 = &thisP->models.data;
    end2 = *pd2 + thisP->models.count;
    VecInsert(&thisP->models, end2, 1, (s32 *)&m2);
    path = OpNew(0x4C);
    if (path != 0) {
        path = fn_1_BB1C(path);
    }
    water = OpNew(0x24);
    if (water != 0) {
        water = fn_1_C084(water, 0);
    }
}

#pragma dont_inline reset
/* fn_1_67B8 <- m751DLL:fn_1_5B2C (100%) */
/* Setup: one racer per screen half, in player order. */
void fn_1_67B8(M751RES *thisP)
{
    s32 order[4];
    s32 i;

    fn_1_1403C(order);
    for (i = 0; i < 2; i++) {
        void *o = OpNew(0x11C);

        if (o != 0) {
            o = fn_1_CC30(o, i, order);
        }
    }
}

/* Scene setup 2: spots, the object at fn_1_1023C and fn_1_837C (given two start vectors). */
void fn_1_6828(M761RES *thisP)
{
    M751SPOTS *spots;
    void *b;
    void *c;
    Vec va;
    Vec vb;

    spots = OpNew(0x2C);
    if (spots != 0) {
        spots = fn_1_9624(spots);
    }
    b = OpNew(0x20);
    if (b != 0) {
        b = fn_1_1023C(b);
    }
    va = *(Vec *)lbl_1_rodata_144;
    vb = *(Vec *)lbl_1_rodata_150;
    c = OpNew(0x60);
    if (c != 0) {
        c = fn_1_837C(c, &va, &vb);
    }
}

/* The two tables fn_1_6904 loads (copied from rodata as one block each). */
typedef struct M761Vec3Tbl_s {
    /* 0x00 */ Vec v[3];
} M761VEC3TBL;
typedef struct M761Int3Tbl_s {
    /* 0x00 */ s32 v[3];
} M761INT3TBL;

/* Scene setup 3: place the two kinds of objects at every object of the layout model 0x8B0004, then load the tables. */
void fn_1_6904(M761RES *thisP)
{
    M761VEC3TBL arrA;
    Vec pos;
    Vec rot;
    Vec scale;
    M761INT3TBL arrB;
    HSF_OBJECT *obj;
    M784MODELREC *layout;
    s32 i;
    s32 k;
    HSF_DATA *hsf;
    M784MODELREC *m;
    void *o;
    void *o2;
    s32 n;
    Vec **pdA;
    s32 **pdB;
    s16 id;
    Vec *end;
    s32 *end2;

    m = OpNew(sizeof(M784MODELREC));
    if (m != 0) {
        m = fn_1_26A38(m, 0x8B0004);
    }
    layout = m;
    id = (s16)(s32)layout->model;
    hsf = Hu3DData[(s16)id].hsf;
    obj = hsf->object;
    for (n = 0; n < hsf->objectNum; n++, obj++) {
        if (lbl_1_rodata_18C[0] == obj->mesh.base.pos.x && lbl_1_rodata_18C[0] == obj->mesh.base.pos.z) {
            continue;
        }
        M751_VecSet(&pos, obj->mesh.base.pos.x, obj->mesh.base.pos.y, obj->mesh.base.pos.z);
        M751_VecSet(&scale, obj->mesh.base.scale.x, obj->mesh.base.scale.y, obj->mesh.base.scale.z);
        M751_VecSet(&rot, obj->mesh.base.rot.x, obj->mesh.base.rot.y, obj->mesh.base.rot.z);
        for (i = 0; i < 2; i++) {
            o = OpNew(0x48);
            if (o != 0) {
                o = fn_1_2810(o, i, &pos, &scale, &rot);
            }
            o2 = OpNew(0x4C);
            if (o2 != 0) {
                o2 = fn_1_42D8(o2, i, &pos, &rot, &scale);
            }
        }
    }
    if (layout != 0) {
        if (layout != 0) {
            fn_1_26E9C(layout, -1);
        }
        OpDelete(layout);
    }
    arrA = *(M761VEC3TBL *)lbl_1_rodata_15C;
    arrB = *(M761INT3TBL *)lbl_1_rodata_180;
    for (k = 0; k < 3; k++) {
        pdA = (Vec **)&thisP->vecA.data;
        end = *pdA + thisP->vecA.count;
        fn_1_71CC((M783VEC *)&thisP->vecA, end, 1, &arrA.v[k]);
        pdB = &thisP->vecB.data;
        end2 = *pdB + thisP->vecB.count;
        VecInsert(&thisP->vecB, end2, 1, &arrB.v[k]);
    }
}

#pragma dont_inline on
/* Position i of the first table. */
Vec fn_1_6C4C(M761RES *thisP, s32 i)
{
    Vec **pd = (Vec **)&thisP->vecA.data;
    Vec *p = *pd + i;

    return *p;
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma dont_inline on
/* Radius i of the second table. */
f32 fn_1_6C90(M761RES *thisP, s32 i)
{
    f32 **pd = (f32 **)&thisP->vecB.data;
    f32 *p = *pd + i;
    f32 *q = p;

    return *q;
}
#pragma dont_inline reset

#pragma dont_inline reset
#pragma dont_inline on
/* Number of entries in the first table. */
s32 fn_1_6CCC(M761RES *thisP)
{
    s32 n = thisP->vecA.count;

    return n;
}
#pragma dont_inline reset

/* fn_1_6CE8 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_6CE8(void *res)
{
}

/* fn_1_6CEC <- m784DLL:ThreadBaseNop (100%) */
void fn_1_6CEC(void *res)
{
}

#pragma dont_inline on
/* fn_1_6CF0 <- m782DLL:fn_1_199C (100%) */
/* World vfunc: dispatch by event type. */
void fn_1_6CF0(M782WORLD *w, M782EVENT *ev)
{
    switch (ev->type) {
    case 0:
        fn_1_6D68(w, ev);
        break;
    case 1:
        break;
    case 2:
        fn_1_6D6C(w, ev);
        break;
    }
}

#pragma dont_inline reset
/* fn_1_6D68 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_6D68(void *w, void *ev)
{
}

void fn_1_6D6C(void *thisP, s32 *ev)
{
    volatile s32 v;

    if (ev[1] != 0) {
        (void)ev[0];
    } else {
        v = ev[2];
    }
}

/* fn_1_6D90 <- m784DLL:fn_1_4B10 (100%) */
M784INTVEC *fn_1_6D90(M784INTVEC *thisP, s16 del)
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

/* VecInsert <- m745DLL:VecInsert (100%) */
void VecInsert(M784INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val) // MATCH HACK
{
    volatile u32 after;
    volatile u32 newCount;
    s32 **volatile pdata;
    M784INTVEC *volatile owner;
    s32 *volatile nb2;
    s32 *volatile nb1;
    volatile u32 kk;
    s32 *volatile d6c;
    s32 *volatile oldEnd;
    s32 *volatile dst2s;
    s32 *volatile bs;
    s32 *volatile bd;
    M784INTVEC *volatile t58;
    volatile u32 t54;
    volatile u32 t50;
    volatile u32 t4c;
    M784INTVEC *volatile t48;
    volatile u32 t44;
    s32 **volatile t40;
    s32 *volatile t3c;
    s32 **volatile t38;
    s32 *volatile t34;
    s32 **volatile t30;
    M784INTVEC *volatile t2c;
    M784INTVEC *volatile t28;
    volatile u32 t24;
    M784INTVEC *volatile t20;
    s32 **volatile t1c;
    s32 **volatile t18;
    s32 **volatile t14;
    M784INTVEC *volatile t10;
    s32 *end;
    u32 maxn;
    s32 *src1;
    s32 idx;
    s32 *p;
    u32 cap;
    s32 *p2;
    s32 *vl;
    s32 *dst1;
    s32 *dst2;
    u32 k;
    s32 *src2;
    s32 *old;

    if (n == 0) {
        return;
    }
    t58 = vec;
    t54 = 0x3FFFFFFF;
    t50 = t54;
    t4c = t50;
    maxn = t4c;
    if (n > maxn || vec->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_150);
        fn_800F6464();
    }
    t48 = vec;
    t44 = t48->unk0;
    if (vec->count + n <= t44) {
        t40 = &vec->data;
        t3c = *t40 + vec->count;
        end = t3c;
        after = end - pos;
        vl = val;
        if (end - (after - n) <= vl && vl < end) {
            vl += n;
        }
        if (after != 0) {
            bd = end + n;
            bs = end;
            while (bs > pos) {
                *--bd = *--bs;
            }
        }
        k = n;
        p = pos;
        while (k != 0) {
            *p = *vl;
            p++;
            k--;
        }
        vec->count += n;
    } else {
        t38 = &vec->data;
        t34 = *t38;
        idx = pos - t34;
        t30 = &vec->data;
        old = *t30;
        newCount = vec->count + n;
        t2c = vec;
        if ((u32)t2c->unk0 != 0) {
            t28 = vec;
            t24 = t28->unk0;
        } else {
            t24 = 1;
        }
        cap = t24;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        pdata = &vec->data;
        t20 = vec;
        owner = t20;
        nb1 = OpNew(cap * 4);
        if (nb1 == 0) {
            fprintf(&__files[2], lbl_1_data_16D);
            fn_800F6464();
        }
        nb2 = nb1;
        *pdata = nb2;
        kk = n;
        t1c = &vec->data;
        p2 = *t1c + idx;
        while (kk != 0) {
            *p2 = *val;
            p2++;
            kk--;
        }
        if (old != 0) {
            t18 = &vec->data;
            d6c = *t18;
            dst1 = d6c;
            for (src1 = old; src1 < old + idx; dst1++) {
                *dst1 = *src1;
                src1++;
            }
            t14 = &vec->data;
            dst2s = *t14 + idx + n;
            oldEnd = old + vec->count;
            dst2 = dst2s;
            for (src2 = old + idx; src2 < oldEnd; dst2++) {
                *dst2 = *src2;
                src2++;
            }
            OpDelete(old);
        }
        vec->count = newCount;
        t10 = vec;
        t10->unk0 = cap;
    }
}

#pragma dont_inline off
/* fn_1_71CC <- m745DLL:fn_1_5940 (100%) */
/* vector<Vec>::insert(pos, n, value). */
void fn_1_71CC(M783VEC *v, Vec *pos, u32 n, Vec *volatile val) // MATCH HACK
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
        fprintf(&__files[2], lbl_1_data_150);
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
            fprintf(&__files[2], lbl_1_data_16D);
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
        fn_1_7808((M783INTVEC *)&tmp);
        if (tmp.data != 0) {
            d78 = tmp.data;
            OpDelete(d78);
        }
    }
}

#pragma dont_inline on
/* fn_1_777C <- m784DLL:fn_1_19DF0 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_777C(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_7808(v);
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

#pragma dont_inline off
/* fn_1_7808 <- m783DLL:fn_1_4AAC (95%) */
void fn_1_7808(M783INTVEC *v)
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

#pragma dont_inline reset
/* fn_1_7864 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_7864(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_78C0 <- m782DLL:fn_1_1AFC (99%) */
static void M761_ModelDelete(void *p)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_26E9C(p, -1);
        }
        OpDelete(p);
    }
}

void fn_1_78C0(M782VEC *v)
{
    void **it = M782Vec_Begin(v);
    void **end = M782Vec_End(v);

    while (it != end) {
        M761_ModelDelete(*it++);
    }
    ((M784VEC *)v)->count = 0; // MATCH HACK
}

#pragma dont_inline on
/* Game constructor: shell, thread, resource holder, timer, RNG seed and the two camera setups. */
M761GAME *fn_1_795C(M761GAME *thisP)
{
    M761HOLDER *h1;
    M761HOLDER *h;
    M761HOLDER *h2;
    M761HOLDER *hr;

    GameShell_ctor(&thisP->shell);
    ThreadInit(thisP->thread, 0x10000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_188;
    *(void **)thisP->thread = lbl_1_data_188 + 6; /* secondary vtable at +0x18 */
    h = OpNew(sizeof(M761HOLDER));
    if (h != 0) {
        h1 = h;
        fn_1_1D108(h1);
        fn_1_22EB0((M783REG *)h1->reg);
        fn_1_5BB0(&h1->res);
        hr = h1;
        h = hr;
    }
    h2 = h;
    thisP->holder = h2;
    thisP->winSide = -1;
    fn_1_2CE20(&thisP->timer, 0);
    fn_1_2CF0C(&thisP->timer, SecToFrames(30), 0, 0);
    fn_1_2CFC4(&thisP->timer, 1, 0);
    RandSeed(OSGetTick());
    fn_1_15314(1, 0x30, 0x50, lbl_1_rodata_194);
    fn_1_152E4(0x68, 0x7F, lbl_1_rodata_198, lbl_1_rodata_19C);
    return thisP;
}

M761GAME *fn_1_7A88(M761GAME *thisP, s16 del)
{
    M761HOLDER *h;

    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_188;
        *(void **)thisP->thread = lbl_1_data_188 + 6; /* secondary vtable at +0x18 */
        fn_1_2CEB8(&thisP->timer.timer, -1);
        if (&thisP->holder != 0) {
            h = thisP->holder;
            if (h != 0) {
                fn_1_63A0(&h->res, -1);
                fn_1_22FC0((MGTIMER **)h->reg, -1);
                fn_1_1D1DC((M737REG *)h, -1);
                OpDelete(h);
            }
        }
        ThreadDtor(thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_7B60 <- m751DLL:fn_1_679C (100%) */
/* Game setup (vtable slot): build every object of the minigame. */
void fn_1_7B60(M751GAME *thisP)
{
    M751RES *r0 = lbl_1_bss_10;
    M751RES *r1 = r0;
    M751RES *res = r1;

    fn_1_65E4(res);
    fn_1_65A0(res);
    fn_1_6628(res);
    fn_1_6828(res);
    fn_1_67B8(res);
    fn_1_6904(res);
    fn_1_6CE8(res);
    fn_1_6CEC(res);
}

#pragma dont_inline reset
/* Game_Update <- m784DLL:Game_Update (100%) */
/* Game vtable 0x10: hand control to the game thread until it yields, then run the engine updates. */
void Game_Update(M784GAME *game)
{
    ThreadResume(game->thread, 0);
    fn_1_1D2E0();
    fn_1_23474();
}

/* Game thread: intro wait, start message, play until the check passes, result jingle, report, then idle forever. */
void fn_1_7C20(M761GAME *thisP)
{
    void *th;
    void *th2;
    s32 i;
    s32 i2;
    M761CAMRIG *rig;
    s32 jingle;
    s32 se;
    s32 bgm;
    M751CAMRIG *c0;
    M751CAMRIG *c1;

    WipeFadeIn();
    se = fn_1_15294(0x6B7);
    SeqLog(0, 0, lbl_1_rodata_1A0);
    for (i = 0; (f64)i < SecToFramesF(lbl_1_rodata_1A8); i++) {
        ThreadYield(thisP->thread, 0);
    }
    SeqLog(0, 1, lbl_1_rodata_1A0);
    c0 = lbl_1_bss_18;
    c1 = c0;
    rig = (M761CAMRIG *)c1;
    while (!rig->ready) {
        ThreadYield(thisP->thread, 0);
    }
    bgm = HuAudBGMPlay(0x3A);
    GameShell_MesStart();
    SeqLog(0, 2, lbl_1_rodata_1A0);
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(thisP->thread, 0);
    }
    SeqLog(0, 3, lbl_1_rodata_1A0);
    fn_1_2D0B4(&thisP->timer, 1);
    while (!fn_1_7ED8(thisP)) {
        ThreadYield(thisP->thread, 0);
    }
    fn_1_80DC(thisP);
    HuAudSStreamFadeOut(bgm, 1000);
    SeqLog(0, 4, lbl_1_rodata_1A0);
    GameShell_MesFinish();
    fn_1_2D168(&thisP->timer);
    for (i2 = 0; i2 < SecToFrames(2); i2++) {
        ThreadYield(thisP->thread, 0);
    }
    while (!fn_1_81C8(thisP)) {
        ThreadYield(thisP->thread, 0);
    }
    th = thisP;
    if (th != 0) {
        th = ((M761GAME *)th)->thread;
    }
    GameShell_FadeOutWait(th);
    fn_1_1D990(0, 5, &thisP->winSide, lbl_1_rodata_1A0);
    th2 = thisP;
    if (th2 != 0) {
        th2 = ((M761GAME *)th2)->thread;
    }
    GameShell_FadeInWait(th2);
    if (thisP->winSide == -1) {
        jingle = 0x6A;
    } else {
        jingle = 0x68;
    }
    HuAudJinglePlay(jingle);
    fn_1_1D990(0, 6, &thisP->winSide, lbl_1_rodata_1A0);
    GameShell_ShowResult();
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(thisP->thread, 0);
    }
    fn_1_152BC(se);
    GameShell_Finish();
    while (1) {
        ThreadYield(thisP->thread, -1);
    }
}

/* Poll: someone finished (a goal reached) or the race timer ran out. */
u8 fn_1_7ED8(M761GAME *thisP)
{
    M751INTVEC list;
    M751INTVEC *v;
    s32 i;
    u8 done;
    s32 *p;
    s32 n;
    M761PLAYER *r;
    u8 ret;
    M751INTVEC *a;
    void *buf;
    s32 c;
    s32 *p0;

    a = &list;
    v = a;
    v->unk0 = 0;
    v->count = 0;
    v->data = NULL;
    fn_1_239B4(2, &list);
    c = list.count;
    n = c;
    done = 0;
    for (i = 0; i < n; i++) {
        p0 = list.data + i;
        p = p0;
        r = (M761PLAYER *)*p;
        if (fn_1_FFC0(r)) {
            done = 1;
        }
    }
    if (fn_1_2D200(&thisP->timer)) {
        done = 1;
    }
    ret = done;
    if (list.data != 0) {
        buf = list.data;
        OpDelete(buf);
    }
    return ret;
}

/* fn_1_7FBC <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_7FBC(M784INTVEC *thisP, s16 del)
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

/* fn_1_8050 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_8050(M784INTVEC *thisP, s16 del)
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

/* Decide the result: with one player marked finished the other side wins, both marked = draw. */
void fn_1_80DC(M761GAME *thisP)
{
    M751INTVEC list;
    M751INTVEC *v;
    s32 i;
    s32 cnt;
    s32 last;
    s32 *p;
    s32 n;
    M761PLAYER *r;
    M751INTVEC *a;
    void *buf;
    s32 c;
    s32 *p0;

    a = &list;
    v = a;
    v->unk0 = 0;
    v->count = 0;
    v->data = NULL;
    fn_1_239B4(2, &list);
    c = list.count;
    n = c;
    cnt = 0;
    last = 0;
    for (i = 0; i < n; i++) {
        p0 = list.data + i;
        p = p0;
        r = (M761PLAYER *)*p;
        if (fn_1_FFC0(r)) {
            last = i;
            cnt++;
        }
    }
    /* nobody or both marked: draw */
    if (cnt == 0 || cnt == 2) {
        thisP->winSide = -1;
    } else {
        thisP->winSide = last ^ 1;
    }
    if (list.data != 0) {
        buf = list.data;
        OpDelete(buf);
    }
}

/* All players ready (state reached)? */
u8 fn_1_81C8(M761GAME *thisP)
{
    M751INTVEC list;
    M751INTVEC *v;
    s32 i;
    u8 ok;
    s32 *p;
    s32 n;
    M761PLAYER *r;
    u8 ret;
    M751INTVEC *a;
    void *buf;
    s32 c;
    s32 *p0;

    a = &list;
    v = a;
    v->unk0 = 0;
    v->count = 0;
    v->data = NULL;
    fn_1_239B4(2, &list);
    c = list.count;
    n = c;
    ok = 1;
    for (i = 0; i < n; i++) {
        p0 = list.data + i;
        p = p0;
        r = (M761PLAYER *)*p;
        /* GC calls fn_1_FF5C (+0x5C, set by state 0 after the victory spin), not
           fn_1_FFB8: +0x70 is 1 only for COM players, so humans hung here. */
        if (fn_1_FF5C(r) != 1) {
            ok = 0;
        }
    }
    ret = ok;
    if (list.data != 0) {
        buf = list.data;
        OpDelete(buf);
    }
    return ret;
}

/* fn_1_828C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_828C(void)
{
}

/* fn_1_8290 <- m784DLL:fn_1_5EB8 (100%) */
/* Holder pointer wrapper destructor: tears down the game data holder it points to. */
u8 **fn_1_8290(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_63A0((M784GAMEDATA *)(holder + 0x34), -1);
            fn_1_22FC0(holder + 4, -1);
            fn_1_1D1DC(holder, -1);
            OpDelete(holder);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* SecToFramesF <- m784DLL:SecToFramesF (100%) */
f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}

/* SecToFrames <- m784DLL:SecToFrames (100%) */
s32 SecToFrames(s32 sec)
{
    return sec * 60;
}

#pragma dont_inline reset
/* fn_1_8338 <- m781DLL:fn_1_2C38 (100%) */
/* Static initializer: 2 s and 3.5 s as frame counts. */
void fn_1_8338(void)
{
    lbl_1_bss_28 = 120;
    lbl_1_bss_2C = 210;
    lbl_1_bss_30 = 210;
}

/* fn_1_836C <- m784DLL:fn_1_6018 (100%) */
asm void fn_1_836C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_7C20
}

/* fn_1_8374 <- m784DLL:fn_1_6018 (100%) */
asm void fn_1_8374(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_7A88
}

M761NPC *fn_1_837C(M761NPC *thisP, Vec *pos, Vec *rot)
{
    fn_1_22D68((M783OBJ *)thisP, 4);
    fn_1_285D8((M777MODEL2 *)thisP->mdl, (M777MODEL *)0x8B0010);
    thisP->obj.vtbl = (void **)lbl_1_data_20C;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->mot = -1;
    thisP->frozen = 0;
    fn_1_22098((M782BCAST *)&thisP->listener, 0);
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_1B8, thisP, 5, fn_1_8EA4);
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_1C4, thisP, 6, fn_1_8EA4);
    fn_1_26EE4((M784MODELREC *)thisP->mdl, 0x4000);
    fn_1_27278((M784MODELREC *)thisP->mdl, 7);
    fn_1_27004((M784MODELREC *)thisP->mdl, &thisP->pos);
    fn_1_27094((M784MODELREC *)thisP->mdl, &thisP->rot);
    fn_1_272B0((M784MODELREC *)thisP->mdl, 1);
    fn_1_28890((M777MODEL2 *)thisP->mdl, (u32 *)lbl_1_rodata_1C4, 3);
    fn_1_8670((M751STARTER *)thisP, 0x8B0011, 1, lbl_1_rodata_1D0, lbl_1_rodata_1D4);
    {
        M751SHADOW *s = OpNew(0x2C);

        if (s != 0) {
            s = fn_1_5448(s, 1, lbl_1_rodata_1D8, 0);
        }
        thisP->shadow = s;
    }
    fn_1_55F0((Vec *)thisP->shadow, &thisP->pos);
    thisP->t = lbl_1_rodata_1D0;
    thisP->u = lbl_1_rodata_1DC + fn_1_2BBB4(lbl_1_rodata_1E0);
    M751_SET_CB(thisP->state, lbl_1_data_1D0);
    return thisP;
}

/* fn_1_8670 <- m751DLL:fn_1_7704 (98%) */
/* Starter: play a motion unless it is already playing (loop selects the looping attribute). */
void fn_1_8670(M751STARTER *thisP, u32 mot, u8 loop, f32 start, f32 shift)
{
    if (thisP->mot != mot) {
        fn_1_28A48(&thisP->mdl, mot, shift, start, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

/* fn_1_86FC <- m751DLL:fn_1_934C (100%) */
/* Spectator dtor. */
M751FAN *fn_1_86FC(M751FAN *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_20C;
        fn_1_2212C(&thisP->shadow, -1);
        fn_1_28768(&thisP->mdl, 0);
        fn_1_22E44(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* NPC update: turn toward the midpoint of the two players. */
#pragma cplusplus on
extern "C" void fn_1_8778(M761NPC *self)
{
    Vec mid;
    Vec d;
    Vec pt;
    Vec tmp;
    s32 i;
    M751COURSE *rig;
    M761PLAYER *p;
    M751COURSE *r0;
    M751COURSE *r1;
    f32 delta;
    f32 turn;
    f32 cur;
    f32 yaw;
    f32 res;

    if (__ptmf_test(&self->state)) {
        M751_PMF_CALL(self, self->state);
    }
    if (self->frozen == 0) {
        mid.x = lbl_1_rodata_1D0;
        mid.y = lbl_1_rodata_1D0;
        mid.z = lbl_1_rodata_1D0;
        r0 = lbl_1_bss_C;
        r1 = r0;
        rig = r1;
        for (i = 0; i < 2; i++) {
            p = (M761PLAYER *)fn_1_90BC(rig, i);
            tmp = fn_1_FF64(p);
            pt = tmp;
            pt.y = lbl_1_rodata_1D0;
            PSVECAdd(&mid, &pt, &mid);
        }
        PSVECScale(&mid, &mid, lbl_1_rodata_1E4);
        PSVECSubtract(&mid, &self->pos, &d);
        PSVECNormalize(&d, &d);
        yaw = lbl_1_rodata_1E8 * atan2(d.x, d.z) / lbl_1_rodata_1F0;
        cur = self->rot.y;
        delta = fmod(yaw - cur, lbl_1_rodata_1F8);
        if (delta < lbl_1_rodata_1D0) {
            delta += lbl_1_rodata_200;
        }
        if (delta > lbl_1_rodata_204) {
            delta -= lbl_1_rodata_200;
        }
        turn = fmod(cur + lbl_1_rodata_208 * delta, lbl_1_rodata_1F8);
        if (turn < lbl_1_rodata_1D0) {
            turn += lbl_1_rodata_200;
        }
        res = turn;
        self->rot.y = res;
    }
    fn_1_27004((M784MODELREC *)self->mdl, &self->pos);
    fn_1_27094((M784MODELREC *)self->mdl, &self->rot);
}
#pragma cplusplus reset

/* fn_1_8A04 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_8A04(void)
{
}

/* NPC state: after a pause start the loop motion 0x8B0011 and go to the next state. */
#pragma dont_inline on
void fn_1_8A08(M761NPC *thisP)
{
    thisP->t = thisP->t + lbl_1_rodata_210;
    if (!(thisP->t < lbl_1_rodata_218)) {
        thisP->t = lbl_1_rodata_1D0;
        if ((u32)thisP->mot != 0x8B0011) {
            fn_1_28A48((M777MODEL2 *)thisP->mdl, 0x8B0011, lbl_1_rodata_1D4, lbl_1_rodata_1D0, 0x40000001);
            thisP->mot = 0x8B0011;
        }
        M751_SET_CB(thisP->state, lbl_1_data_1DC);
    }
}
#pragma dont_inline reset

/* NPC state: after a random delay play motion 0x8B0012 and go to the next state. */
#pragma dont_inline on
void fn_1_8AF8(M761NPC *thisP)
{
    thisP->t = thisP->t + lbl_1_rodata_210;
    if (!(thisP->t < thisP->u)) {
        thisP->t = lbl_1_rodata_1D0;
        thisP->u = lbl_1_rodata_1DC + fn_1_2BBB4(lbl_1_rodata_1E0);
        if ((u32)thisP->mot != 0x8B0012) {
            fn_1_28A48((M777MODEL2 *)thisP->mdl, 0x8B0012, lbl_1_rodata_1D4, lbl_1_rodata_1D0, 0x40000001);
            thisP->mot = 0x8B0012;
        }
        M751_SET_CB(thisP->state, lbl_1_data_1E8);
    }
}
#pragma dont_inline reset
#pragma dont_inline reset

/* NPC event 5 (round over): stand at the goal spot facing the camera and take the stand-by motion. */
#pragma dont_inline on
void fn_1_8C04(M761NPC *thisP)
{
    Vec p = lbl_1_rodata_21C;
    M761CAMRIG *rig;
    M761CAMRIG *c0;
    M761CAMRIG *c1;
    f64 yaw;

    thisP->pos.x = p.x;
    thisP->pos.y = p.y;
    thisP->pos.z = p.z;
    c0 = lbl_1_bss_18;
    c1 = c0;
    rig = c1;
    yaw = fn_1_AF54(rig, &thisP->pos);
    thisP->rot.x = lbl_1_rodata_1D0;
    thisP->rot.y = yaw;
    thisP->rot.z = lbl_1_rodata_1D0;
    fn_1_27004((M784MODELREC *)thisP->mdl, &thisP->pos);
    fn_1_27094((M784MODELREC *)thisP->mdl, &thisP->rot);
    fn_1_55F0((Vec *)thisP->shadow, &thisP->pos);
    thisP->frozen = 1;
    if ((u32)thisP->mot != 0x8B0011) {
        fn_1_28A48((M777MODEL2 *)thisP->mdl, 0x8B0011, lbl_1_rodata_1D0, lbl_1_rodata_1D0, 0x40000001);
        thisP->mot = 0x8B0011;
    }
    M751_SET_CB(thisP->state, lbl_1_data_1F4);
}
#pragma dont_inline reset

/* fn_1_8D88 <- m751DLL:fn_1_7DE0 (100%) */
/* Starter event 5 (result, value = &winSide): cheer when somebody won, else the sad motion. */
#pragma dont_inline off
void fn_1_8D88(M761NPC *thisP, M751EVENT *ev)
{
    s32 side = *(s32 *)ev->value;

    if (side == -1) {
        fn_1_8670((M751STARTER *)thisP, 0x8B0013, 0, 0.0f, 8.0f);
    } else {
        fn_1_8670((M751STARTER *)thisP, 0x8B0012, 1, 0.0f, 8.0f);
    }
    M751_SET_CB(thisP->state, lbl_1_data_200);
}

#pragma dont_inline on
/* fn_1_8EA4 <- m782DLL:fn_1_89D0 (100%) */
/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_8EA4(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *p = OpNew(0x14);

    if (p != 0) {
        M782FUNCTOR *f = p;
        M782FUNCTOR *t;

        f->vtbl = &lbl_1_data_94;
        f->vtbl = &lbl_1_data_21C;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_2226C(b, p, key);
}

#pragma dont_inline off
/* fn_1_8F54 <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_8F54(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = &lbl_1_data_21C;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_8FC0 <- m782DLL:fn_1_8AEC (100%) */
void fn_1_8FC0(register M782FUNCTOR *fp, register void *ap)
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

#pragma dont_inline reset
/* fn_1_900C <- m751DLL:fn_1_8064 (100%) */
/* Course constructor (singleton bss_8). */
M751COURSE *fn_1_900C(M751COURSE *thisP)
{
    s32 i;

    lbl_1_bss_C = thisP;
    for (i = 0; i < 2; i++) {
        thisP->racer[i] = 0;
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_904C <- m751DLL:fn_1_80A4 (100%) */
/* Course dtor: clears the singleton. */
M751COURSE *fn_1_904C(M751COURSE *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            lbl_1_bss_C = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
#pragma dont_inline reset
/* fn_1_90B0 <- m751DLL:fn_1_8108 (100%) */
void fn_1_90B0(M751COURSE *thisP, s32 i, void *racer)
{
    thisP->racer[i] = racer;
}
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_90BC <- m751DLL:fn_1_8114 (100%) */
void *fn_1_90BC(M751COURSE *thisP, s32 i)
{
    return thisP->racer[i];
}
#pragma dont_inline reset

/* fn_1_90C8 <- m751DLL:fn_1_8120 (100%) */
/* Number of course points for a difficulty. */
s32 fn_1_90C8(M751COURSE *thisP, s32 dif)
{
    switch (dif) {
        case 0:
            return 17;
        case 1:
            return 12;
        case 2:
            return 12;
        case 3:
            return 12;
    }
    return 0;
}

/* fn_1_9118 <- m751DLL:fn_1_8170 (100%) */
/* Course point idx for a difficulty. */
Vec fn_1_9118(M751COURSE *thisP, s32 dif, s32 idx)
{
    switch (dif) {
        case 0:
            return lbl_1_rodata_22C[idx];
        case 1:
            return lbl_1_rodata_2F8[idx];
        case 2:
            return lbl_1_rodata_388[idx];
        case 3:
            return lbl_1_rodata_418[idx];
    }
    {
        Vec v;

        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        return v;
    }
}

/* fn_1_9244 <- m751DLL:fn_1_829C (84%) */
/* First course point ahead of pos (the course runs towards -z); returns its index or -1. */
s32 fn_1_9244(M751COURSE *thisP, s32 dif, Vec *pos, Vec *prev, Vec *next)
{
    Vec t;
    Vec t2;
    s32 i;
    s32 n;

    prev->x = 0.0f;
    prev->y = 0.0f;
    prev->z = 0.0f;
    next->x = 0.0f;
    next->y = 0.0f;
    next->z = 0.0f;
    n = fn_1_90C8(thisP, dif);
    for (i = 0; i < n; i++) {
        t = fn_1_9118(thisP, dif, i);
        next->x = t.x;
        next->y = t.y;
        next->z = t.z;
        if (!(next->z > pos->z)) {
            t2 = fn_1_9118(thisP, dif, i - 1);
            prev->x = t2.x;
            prev->y = t2.y;
            prev->z = t2.z;
            return i;
        }
    }
    return -1;
}

/* fn_1_95C8 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_95C8(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_9624 <- m751DLL:fn_1_87D8 */
/* Spots constructor: collect the spots from model 0x8B0005 and create one actor per spot. */
M751SPOTS *fn_1_9624(M751SPOTS *thisP)
{
    Vec pos;
    Vec rot;
    Vec scale;
    Vec *volatile end;
    Vec *volatile end2;
    s16 volatile id;
    HSF_OBJECT *obj;
    M751MODELREC *layout;
    M751VECVEC *v;
    M751VECVEC *v2;
    HSF_DATA *hsf;
    M751MODELREC *m1;
    M751MODELREC *m;
    M761SPOT *o;
    s32 idx;
    s32 n;
    Vec **pd;
    Vec **pd2;
    M751VECVEC *a;
    M751VECVEC *a2;

    lbl_1_bss_20 = thisP;
    fn_1_22D68(thisP, 1);
    thisP->obj.vtbl = (void **)lbl_1_data_294;
    a = &thisP->pos;
    v = a;
    v->cap = 0;
    v->count = 0;
    v->data = NULL;
    a2 = &thisP->rot;
    v2 = a2;
    v2->cap = 0;
    v2->count = 0;
    v2->data = NULL;
    m1 = OpNew(sizeof(M784MODELREC));
    if (m1 != 0) {
        m1 = fn_1_26A38(m1, 0x8B0014);
    }
    thisP->tmpl = m1;
    fn_1_26EE4(thisP->tmpl, M751_ATTR_DISPOFF);
    m = OpNew(sizeof(M784MODELREC));
    if (m != 0) {
        m = fn_1_26A38(m, 0x8B0005);
    }
    layout = m;
    id = layout->model;
    hsf = Hu3DData[id].hsf;
    obj = hsf->object;
    idx = 0;
    for (n = 0; n < hsf->objectNum; n++, obj++) {
        if (lbl_1_rodata_4BC == obj->mesh.base.pos.x && lbl_1_rodata_4BC == obj->mesh.base.pos.z) {
            continue;
        }
        M751_VecSet(&pos, obj->mesh.base.pos.x, obj->mesh.base.pos.y, obj->mesh.base.pos.z);
        M751_VecSet(&scale, obj->mesh.base.scale.x, obj->mesh.base.scale.y, obj->mesh.base.scale.z);
        M751_VecSet(&rot, obj->mesh.base.rot.x, obj->mesh.base.rot.y, obj->mesh.base.rot.z);
        pd = &thisP->pos.data;
        end = *pd + thisP->pos.count;
        fn_1_71CC(&thisP->pos, end, 1, &pos);
        pd2 = &thisP->rot.data;
        end2 = *pd2 + thisP->rot.count;
        fn_1_71CC(&thisP->rot, end2, 1, &rot);
        o = OpNew(sizeof(M761SPOT));
        if (o != 0) {
            o = fn_1_9A98(o, thisP->tmpl, idx, &pos, &rot);
        }
        idx++;
    }
    if (layout != 0) {
        if (layout != 0) {
            fn_1_26E9C(layout, -1);
        }
        OpDelete(layout);
    }
    return thisP;
}

/* fn_1_9948 <- m751DLL:fn_1_C9FC (92%) */
/* Spot table dtor (two vectors, no model). */
M751PATH *fn_1_9948(M751PATH *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_294;
        if (&thisP->push != 0) {
            if (&thisP->push != 0) {
                fn_1_777C((M751VEC *)&thisP->push, 0);
            }
        }
        if (&thisP->pts != 0) {
            if (&thisP->pts != 0) {
                fn_1_777C((M751VEC *)&thisP->pts, 0);
            }
        }
        fn_1_22E44(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_20 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_9A0C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_9A0C(void)
{
}

/* fn_1_9A10 <- m751DLL:fn_1_8E64 (100%) */
Vec fn_1_9A10(M751SPOTS *thisP, s32 i)
{
    Vec **pd = &thisP->pos.data;
    Vec *p = *pd + i;

    return *p;
}

/* fn_1_9A54 <- m751DLL:fn_1_8EA8 (100%) */
Vec fn_1_9A54(M751SPOTS *thisP, s32 i)
{
    Vec **pd = &thisP->rot.data;
    Vec *p = *pd + i;

    return *p;
}

M761SPOT *fn_1_9A98(M761SPOT *thisP, M784MODELREC *tmpl, s32 idx, Vec *pos, Vec *rot)
{
    fn_1_22D68((M783OBJ *)thisP, 4);
    fn_1_286FC((M777MODEL2 *)thisP->mdl, (M777MODEL *)tmpl);
    thisP->obj.vtbl = (void **)lbl_1_data_284;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->idx = idx;
    thisP->mot = -1;
    thisP->frozen = 0;
    fn_1_22098((M782BCAST *)&thisP->listener, 0);
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_230, thisP, 5, fn_1_A5D4);
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_23C, thisP, 6, fn_1_A5D4);
    fn_1_26F1C((M784MODELREC *)thisP->mdl, 1);
    fn_1_272B0((M784MODELREC *)thisP->mdl, 1);
    fn_1_27278((M784MODELREC *)thisP->mdl, 7);
    fn_1_27004((M784MODELREC *)thisP->mdl, &thisP->pos);
    fn_1_27094((M784MODELREC *)thisP->mdl, &thisP->rot);
    fn_1_28890((M777MODEL2 *)thisP->mdl, (u32 *)lbl_1_rodata_4B4, 2);
    {
        M751SHADOW *s = OpNew(0x2C);

        if (s != 0) {
            s = fn_1_5448(s, 1, lbl_1_rodata_4C0, 6);
        }
        thisP->shadow = s;
    }
    fn_1_55F0((Vec *)thisP->shadow, &thisP->pos);
    fn_1_5688(thisP->shadow, 1);
    thisP->t = lbl_1_rodata_4BC;
    thisP->u = lbl_1_rodata_4C4 + fn_1_2BBB4(lbl_1_rodata_4C8);
    fn_1_9DA8((M751FAN *)thisP, 0x8B0015, 1, fn_1_2BBB4(lbl_1_rodata_4CC), lbl_1_rodata_4D0);
    M751_SET_CB(thisP->state, lbl_1_data_248);
    return thisP;
}

/* fn_1_9DA8 <- m751DLL:fn_1_92C0 (98%) */
/* Spectator: play a motion unless it is already playing. */
void fn_1_9DA8(M761SPOT *thisP, u32 mot, u8 loop, f32 start, f32 shift)
{
    if (thisP->mot != mot) {
        fn_1_28A48(&thisP->mdl, mot, shift, start, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

/* fn_1_9E34 <- m751DLL:fn_1_934C (100%) */
/* Spectator dtor. */
M751FAN *fn_1_9E34(M751FAN *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_284;
        fn_1_2212C((void *)((u8 *)thisP + 0x54), -1);
        fn_1_28768(&thisP->mdl, 0);
        fn_1_22E44(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Walk state: turn toward the target (0.1 of the angle per frame), then place the model. */
#pragma cplusplus on
extern "C" void fn_1_9EB0(M761SPOT *self)
{
    Vec eye;
    Vec d;
    Vec tmp;
    M751COURSE *rig;
    M761PLAYER *src;
    M751COURSE *r0;
    M751COURSE *r1;
    f32 delta;
    f32 turn;
    f32 cur;
    f32 yaw;
    f32 res;

    if (__ptmf_test(&self->state)) {
        M751_PMF_CALL(self, self->state);
    }
    if (self->frozen == 0) {
        r0 = lbl_1_bss_C;
        r1 = r0;
        rig = r1;
        src = (M761PLAYER *)fn_1_90BC(rig, self->idx);
        tmp = fn_1_FF64(src);
        eye = tmp;
        PSVECSubtract(&eye, &self->pos, &d);
        yaw = lbl_1_rodata_4D8 * atan2(d.x, d.z) / lbl_1_rodata_4E0;
        cur = self->rot.y;
        delta = fmod(yaw - cur, lbl_1_rodata_4E8);
        if (delta < lbl_1_rodata_4BC) {
            delta += lbl_1_rodata_4F0;
        }
        if (delta > lbl_1_rodata_4F4) {
            delta -= lbl_1_rodata_4F0;
        }
        turn = fmod(cur + lbl_1_rodata_4F8 * delta, lbl_1_rodata_4E8);
        if (turn < lbl_1_rodata_4BC) {
            turn += lbl_1_rodata_4F0;
        }
        res = turn;
        self->rot.y = res;
    }
    fn_1_27004((M784MODELREC *)self->mdl, &self->pos);
    fn_1_27094((M784MODELREC *)self->mdl, &self->rot);
}
#pragma cplusplus reset

/* fn_1_A0B4 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_A0B4(void)
{
}

/* Spot idle: after a random delay pick the next idle motion (0x8B0016) and go to the next state. */
void fn_1_A0B8(M761SPOT *thisP)
{
    f32 start;

    thisP->t = thisP->t + lbl_1_rodata_500;
    if (!(thisP->t < thisP->u)) {
        thisP->t = lbl_1_rodata_4BC;
        thisP->u = lbl_1_rodata_4C4 + fn_1_2BBB4(lbl_1_rodata_4C8);
        start = fn_1_2BBB4(lbl_1_rodata_4CC);
        if ((u32)thisP->mot != 0x8B0016) {
            fn_1_28A48((M777MODEL2 *)thisP->mdl, 0x8B0016, lbl_1_rodata_4D0, start, 0x40000001);
            thisP->mot = 0x8B0016;
        }
        M751_SET_CB(thisP->state, lbl_1_data_254);
    }
}

/* Spot state: after a pause play motion 0x8B0015 (random start) and go to the next state. */
#pragma dont_inline on
void fn_1_A1E0(M761SPOT *thisP)
{
    f32 start;

    thisP->t = thisP->t + lbl_1_rodata_500;
    if (!(thisP->t < lbl_1_rodata_508)) {
        thisP->t = lbl_1_rodata_4BC;
        start = fn_1_2BBB4(lbl_1_rodata_4CC);
        if ((u32)thisP->mot != 0x8B0015) {
            fn_1_28A48((M777MODEL2 *)thisP->mdl, 0x8B0015, lbl_1_rodata_4D0, start, 0x40000001);
            thisP->mot = 0x8B0015;
        }
        M751_SET_CB(thisP->state, lbl_1_data_260);
    }
}
#pragma dont_inline reset

/* Spot positions per side (rodata copy). */
typedef struct M761SPOTPOS {
    /* 0x00 */ Vec v[2];
} M761SPOTPOS;

/* Spot event 5 (round over): stand on the spot of its side facing the camera and take motion 0x8B0015. */
#pragma dont_inline on
void fn_1_A2EC(M761SPOT *thisP)
{
    M761SPOTPOS spots = *(M761SPOTPOS *)lbl_1_rodata_50C;
    Vec *sp;
    M761CAMRIG *rig;
    double yaw;
    f32 start;

    sp = &spots.v[thisP->idx];
    thisP->pos.x = sp->x;
    thisP->pos.y = sp->y;
    thisP->pos.z = sp->z;
    {
        M761CAMRIG *c0 = lbl_1_bss_18;
        M761CAMRIG *c1 = c0;

        rig = c1;
    }
    yaw = fn_1_AF54(rig, &thisP->pos);
    thisP->rot.x = lbl_1_rodata_4BC;
    thisP->rot.y = yaw;
    thisP->rot.z = lbl_1_rodata_4BC;
    fn_1_55F0((Vec *)thisP->shadow, &thisP->pos);
    thisP->frozen = 1;
    start = fn_1_2BBB4(lbl_1_rodata_4CC);
    if ((u32)thisP->mot != 0x8B0015) {
        fn_1_28A48((M777MODEL2 *)thisP->mdl, 0x8B0015, lbl_1_rodata_4BC, start, 0x40000001);
        thisP->mot = 0x8B0015;
    }
    M751_SET_CB(thisP->state, lbl_1_data_26C);
}
#pragma dont_inline reset

/* fn_1_A48C <- m751DLL:fn_1_9C24 (100%) */
/* Spectator event 5 (value = &winSide): cheer when somebody won. */
void fn_1_A48C(M761SPOT *thisP, M751EVENT *ev)
{
    s32 side = *(s32 *)ev->value;

    if (side != -1) {
        fn_1_9DA8(thisP, 0x8B0016, 1, fn_1_2BBB4(40.0f), 8.0f);
        M751_SET_CB(thisP->state, lbl_1_data_278);
    }
}

/* fn_1_A578 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_A578(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_A5D4 <- m782DLL:fn_1_89D0 (100%) */
/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_A5D4(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *p = OpNew(0x14);

    if (p != 0) {
        M782FUNCTOR *f = p;
        M782FUNCTOR *t;

        f->vtbl = &lbl_1_data_94;
        f->vtbl = &lbl_1_data_2DC;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_2226C(b, p, key);
}

/* fn_1_A684 <- m782DLL:fn_1_8AEC (100%) */
void fn_1_A684(register M782FUNCTOR *fp, register void *ap)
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

#pragma dont_inline off
/* fn_1_A6D0 <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_A6D0(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = &lbl_1_data_2DC;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Overlay entry: builds the game object and starts the shell. */
void ObjectSetup(void)
{
    M761GAME *game = OpNew(sizeof(M761GAME));
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_795C(game);
    }
    shell = &game->shell;
    GameShell_Start(shell, 1, 0x2000);
}

#pragma dont_inline reset
/* fn_1_A79C <- m784DLL:fn_1_6FA8 (100%) */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_A79C(void)
{
    lbl_1_bss_40 = SecToFrames(2);
    lbl_1_bss_44 = (s32)SecToFramesF(3.5);
    lbl_1_bss_48 = (s32)SecToFramesF(3.5);
}

#pragma dont_inline off
/* Camera rig constructor (bss_18, vtable 350): camera 1 setup, start/goal vectors, listeners for events 0, 2 and 5. */
M761CAMRIG *fn_1_A81C(M761CAMRIG *thisP)
{
    lbl_1_bss_18 = thisP;
    fn_1_22D68((M783OBJ *)thisP, 7);
    thisP->obj.vtbl = (void **)lbl_1_data_350;
    thisP->stage = 0;
    thisP->t = lbl_1_rodata_568;
    thisP->ready = 0;
    fn_1_22098((M782BCAST *)&thisP->listener, 0);
    {
        Vec a = *(Vec *)lbl_1_rodata_544;
        Vec b = *(Vec *)lbl_1_rodata_550;
        Vec c = *(Vec *)lbl_1_rodata_55C;
        M784CAMENT *cam;
        Vec *g0;
        Vec *g1;
        Vec *g;
        Vec *t0;
        Vec *t1;
        Vec *t;

        Hu3DCameraCreate(1);
        Hu3DCameraPerspectiveSet(1, lbl_1_rodata_56C, lbl_1_rodata_570, lbl_1_rodata_574, lbl_1_rodata_578);
        Hu3DCameraViewportSet(1, lbl_1_rodata_568, lbl_1_rodata_568, lbl_1_rodata_57C, lbl_1_rodata_580, lbl_1_rodata_568, lbl_1_rodata_570);
        Hu3DCameraScissorSet(1, 0, 0, 640, 480);
        cam = (M784CAMENT *)&thisP->pos;
        fn_1_19D58(cam);
        cam->d.x = a.x;
        cam->d.y = a.y;
        cam->d.z = a.z;
        g0 = &cam->d;
        g1 = g0;
        g = g1;
        cam->a.x = g->x;
        cam->a.y = g->y;
        cam->a.z = g->z;
        cam->b.x = c.x;
        cam->b.y = c.y;
        cam->b.z = c.z;
        cam->e.x = b.x;
        cam->e.y = b.y;
        cam->e.z = b.z;
        t0 = &cam->e;
        t1 = t0;
        t = t1;
        cam->c.x = t->x;
        cam->c.y = t->y;
        cam->c.z = t->z;
        fn_1_19F10(cam, 1);
    }
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_2F0, thisP, 0, fn_1_B4C8);
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_2FC, thisP, 2, fn_1_B4C8);
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_308, thisP, 5, fn_1_B4C8);
    M751_SET_CB(thisP->state, lbl_1_data_314);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_AC40 <- m737DLL:fn_1_81D0 (100%) */
/* Camera update: run the state, then apply camera 1. */
void fn_1_AC40(register M737CAMOBJ *thisP)
{
    if (__ptmf_test((u8 *)thisP + 0x60)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x60
            bl __ptmf_scall
            nop
        }
    }
    fn_1_19F10((u8 *)thisP + 0x10, 1);
}

#pragma dont_inline reset
/* fn_1_AC94 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_AC94(void)
{
}

/* Camera intro: four stages that slide the camera between the preset goals, then mark it ready. */
void fn_1_AC98(M761CAMRIG *thisP)
{
    Vec a = *(Vec *)lbl_1_rodata_584;
    Vec b = *(Vec *)lbl_1_rodata_590;
    Vec c = *(Vec *)lbl_1_rodata_59C;
    Vec d = *(Vec *)lbl_1_rodata_5A8;

    switch (thisP->stage) {
    case 0:
        if (thisP->t < lbl_1_rodata_570) {
            break;
        }
        thisP->t = lbl_1_rodata_568;
        thisP->goalPos.x = a.x;
        thisP->goalPos.y = a.y;
        thisP->goalPos.z = a.z;
        thisP->goalTarget.x = b.x;
        thisP->goalTarget.y = b.y;
        thisP->goalTarget.z = b.z;
        thisP->stage++;
    case 1:
        fn_1_B30C(thisP, lbl_1_rodata_5B4);
        if (thisP->t < lbl_1_rodata_5B8) {
            break;
        }
        thisP->t = lbl_1_rodata_568;
        thisP->stage++;
    case 2:
        if (thisP->t < lbl_1_rodata_570) {
            break;
        }
        thisP->goalPos.x = c.x;
        thisP->goalPos.y = c.y;
        thisP->goalPos.z = c.z;
        thisP->goalTarget.x = d.x;
        thisP->goalTarget.y = d.y;
        thisP->goalTarget.z = d.z;
        thisP->t = lbl_1_rodata_568;
        thisP->stage++;
    case 3:
        fn_1_B30C(thisP, lbl_1_rodata_5BC);
        if (thisP->t < lbl_1_rodata_570) {
            break;
        }
        thisP->stage++;
        break;
    }
    thisP->t = thisP->t + lbl_1_rodata_5C0;
    if (thisP->stage >= 4) {
        thisP->ready = 1;
        M751_SET_CB(thisP->state, lbl_1_data_320);
    }
}

#pragma dont_inline on
/* fn_1_AF1C <- m737DLL:fn_1_8228 (100%) */
/* State: snap to the goal view. */
void fn_1_AF1C(M737CAMOBJ *thisP)
{
    fn_1_B30C(thisP, 0.02f);
}

#pragma dont_inline reset
/* fn_1_AF50 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_AF50(void)
{
}

#pragma dont_inline on
/* Yaw in degrees from the camera eye towards pos. */
f32 fn_1_AF54(M761CAMRIG *thisP, Vec *pos)
{
    Vec d;
    Vec *s = &thisP->pos;

    PSVECSubtract(s, pos, &d);
    PSVECNormalize(&d, &d);
    return lbl_1_rodata_5C8 * atan2(d.x, d.z) / lbl_1_rodata_5D0;
}

/* Camera rig reset: start eye, look-at and goal vectors; state = data_32C. */
void fn_1_AFD4(M761CAMRIG *thisP)
{
    Vec eye = *(Vec *)lbl_1_rodata_5D8;
    Vec tgt = *(Vec *)lbl_1_rodata_5E4;
    Vec geye = *(Vec *)lbl_1_rodata_5F0;
    Vec gtgt = *(Vec *)lbl_1_rodata_5FC;
    M784CAMENT *cam;

    cam = (M784CAMENT *)&thisP->pos;
    cam->a.x = eye.x;
    cam->a.y = eye.y;
    cam->a.z = eye.z;
    cam->d.x = geye.x;
    cam->d.y = geye.y;
    cam->d.z = geye.z;
    cam->c.x = tgt.x;
    cam->c.y = tgt.y;
    cam->c.z = tgt.z;
    cam->e.x = gtgt.x;
    cam->e.y = gtgt.y;
    cam->e.z = gtgt.z;
    M751_SET_CB(thisP->state, lbl_1_data_32C);
}

#pragma dont_inline reset
/* fn_1_B104 <- m784DLL:fn_1_AD80 (100%) */
void fn_1_B104(M784CTRL *thisP)
{
    M751DELEGATE tmp = lbl_1_data_338;
    ((M761CAMRIG *)thisP)->state = tmp; /* the object is the camera rig */
}

/* Camera rig (after the intro): fixed goal view, perspective/viewport/scissor for camera 1, state = data_344. */
void fn_1_B148(M761CAMRIG *thisP)
{
    Vec a = *(Vec *)lbl_1_rodata_608;
    Vec b = *(Vec *)lbl_1_rodata_614;
    M784CAMENT *cam;
    Vec *g;
    Vec *t;
    Vec *g0;
    Vec *g1;
    Vec *t0;
    Vec *t1;

    cam = (M784CAMENT *)&thisP->pos;
    cam->d.x = a.x;
    cam->d.y = a.y;
    cam->d.z = a.z;
    g0 = &cam->d;
    g1 = g0;
    g = g1;
    cam->a.x = g->x;
    cam->a.y = g->y;
    cam->a.z = g->z;
    cam->e.x = b.x;
    cam->e.y = b.y;
    cam->e.z = b.z;
    t0 = &cam->e;
    t1 = t0;
    t = t1;
    cam->c.x = t->x;
    cam->c.y = t->y;
    cam->c.z = t->z;
    Hu3DCameraPerspectiveSet(1, lbl_1_rodata_56C, lbl_1_rodata_620[0], lbl_1_rodata_574, lbl_1_rodata_578);
    Hu3DCameraViewportSet(1, lbl_1_rodata_568, lbl_1_rodata_568, lbl_1_rodata_57C, lbl_1_rodata_580, lbl_1_rodata_568, lbl_1_rodata_570);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    M751_SET_CB(thisP->state, lbl_1_data_344);
}

#pragma dont_inline on
/* fn_1_B30C <- m737DLL:fn_1_846C (97%) */
/* Move position and target a fraction t toward their goals. */
void fn_1_B30C(M761CAMRIG *thisP, f32 t)
{
    M784CAMENT *e = (M784CAMENT *)&thisP->pos;
    Vec *a = &e->a;
    Vec *c = &e->c;

    a->x += t * (e->d.x - a->x);
    a->y += t * (e->d.y - a->y);
    a->z += t * (e->d.z - a->z);
    c->x += t * (e->e.x - c->x);
    c->y += t * (e->e.y - c->y);
    c->z += t * (e->e.z - c->z);
}

/* fn_1_B3E4 <- m782DLL:fn_1_5F04 (100%) */
/* Wheel dtor. */
M782WHEEL *fn_1_B3E4(M782WHEEL *w, s16 del)
{
    if (w != 0) {
        w->vtbl = lbl_1_data_350;
        fn_1_2212C((M751LISTENER *)&((M761CAMRIG *)w)->listener, -1); /* the object is the camera rig */
        fn_1_22E44(w, 0);
        if (w != 0) {
            lbl_1_bss_18 = 0;
        }
        if (del > 0) {
            OpDelete(w);
        }
    }
    return w;
}

#pragma dont_inline reset
/* fn_1_B46C <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_B46C(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_B4C8 <- m782DLL:fn_1_89D0 (100%) */
/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_B4C8(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *p = OpNew(0x14);

    if (p != 0) {
        M782FUNCTOR *f = p;
        M782FUNCTOR *t;

        f->vtbl = &lbl_1_data_94;
        f->vtbl = &lbl_1_data_360;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_2226C(b, p, key);
}

#pragma dont_inline off
/* fn_1_B578 <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_B578(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = &lbl_1_data_360;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_B5E4 <- m782DLL:fn_1_8AEC (100%) */
void fn_1_B5E4(register M782FUNCTOR *fp, register void *ap)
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

/* fn_1_B630 <- m737DLL:fn_1_17C8 (98%) */
/* Screen-copy object ctor (type 6). */
M737SHADOW *fn_1_B630(M737SHADOW *thisP)
{
    M737VEC *v0;
    u32 size;
    M737VEC *v;

    {
        M737SHADOW *b = thisP;

        fn_1_22D68(&b->base, 1);
        fn_1_252FC(&b->hook);
        b->base.vtbl = (void **)lbl_1_data_11C;
        b->hook.vtbl = (void **)(lbl_1_data_11C + 0x10);
    }
    thisP->base.vtbl = (void **)lbl_1_data_394;
    thisP->hook.vtbl = (void **)(lbl_1_data_394 + 0x10);
    size = GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0);
    v0 = &thisP->buf;
    v = v0;
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    fn_1_CA04(v, size, &lbl_1_data_370);
    fn_1_272B0((M737MODELREC *)&thisP->hook, 1);
    fn_1_27278((M737MODELREC *)&thisP->hook, 3);
    {
        void *const *pd = &thisP->buf.data;
        void *d0 = *pd;
        void *d = d0;

        GXInitTexObj(&thisP->tex, d, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    }
    GXInitTexObjLOD(&thisP->tex, GX_LINEAR, GX_LINEAR, lbl_1_rodata_6F8, lbl_1_rodata_6F8, lbl_1_rodata_6F8, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return thisP;
}

#pragma dont_inline reset
/* fn_1_B78C <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_B78C(M784INTVEC *thisP, s16 del)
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

/* fn_1_B820 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_B820(M784INTVEC *thisP, s16 del)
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

/* fn_1_B8AC <- m751DLL:fn_1_C4E4 (100%) */
/* Screen grab dtor: also resets the indirect and tex coord state the water left behind. */
M751GRAB *fn_1_B8AC(M751GRAB *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_394;
        thisP->hook.vtbl = (void **)(lbl_1_data_394 + 0x10);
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

                        OpDelete(p);
                    }
                }
            }
        }
        if (thisP != 0) {
            thisP->obj.vtbl = (void **)lbl_1_data_11C;
            thisP->hook.vtbl = (void **)(lbl_1_data_11C + 0x10);
            fn_1_25350(&thisP->hook, 0);
            fn_1_22E44(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_BA08 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_BA08(void)
{
}

#pragma dont_inline on
/* fn_1_BA0C <- m737DLL:fn_1_1BC8 (99%) */
/* Draw hook: project the copied screen texture and grab a new copy of the EFB. */
void fn_1_BA0C(M737SHADOW *thisP, Mtx mtx)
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
    GXSetTexCopySrc(0, 0, 640, 480);
    GXSetTexCopyDst(320, 240, GX_TF_RGB565, GX_TRUE);
    {
        void *const *pd = &thisP->buf.data;
        void *d0 = *pd;
        void *d = d0;

        GXCopyTex(d, GX_FALSE);
    }
}

#pragma dont_inline reset
/* fn_1_BB1C <- m751DLL:fn_1_C7BC (93%) */
/* Course path constructor: hidden collision model 0x8B0003, path points and per-segment push vectors. */
M751PATH *fn_1_BB1C(M751PATH *thisP)
{
    Vec d;
    Vec a;
    Vec b;
    Vec *volatile end;
    Vec *volatile end2;
    s16 id;
    M751VECVEC *v;
    M751VECVEC *v2;
    s32 i2;
    s32 i;
    s32 n;
    Vec **pd;
    Vec **pd2;
    Vec *p;
    Vec **pd3;
    Vec *p2;
    Vec **pd4;
    M751VECVEC *a0;
    M751VECVEC *a1;
    s16 idt;

    lbl_1_bss_4 = thisP;
    fn_1_22D68(thisP, 1);
    thisP->obj.vtbl = (void **)lbl_1_data_384;
    fn_1_26A38(&thisP->rec, 0x8B0003);
    a0 = &thisP->pts;
    v = a0;
    v->cap = 0;
    v->count = 0;
    v->data = NULL;
    a1 = &thisP->push;
    v2 = a1;
    v2->cap = 0;
    v2->count = 0;
    v2->data = NULL;
    thisP->unk48 = 0;
    fn_1_26EE4(&thisP->rec, M751_ATTR_DISPOFF);
    idt = (s16)(s32)thisP->rec.model;
    id = idt;
    ColMapInit(&id, 1, 2);
    n = 17;
    for (i = 0; i < n; i++) {
        pd = &thisP->pts.data;
        end = *pd + thisP->pts.count;
        fn_1_71CC(&thisP->pts, end, 1, &lbl_1_rodata_62C[i]);
    }
    for (i2 = 0; i2 < n - 1; i2++) {
        pd2 = &thisP->pts.data;
        p = *pd2 + i2;
        a = *p;
        pd3 = &thisP->pts.data;
        p2 = *pd3 + (i2 + 1);
        b = *p2;
        PSVECSubtract(&b, &a, &d);
        PSVECNormalize(&d, &d);
        PSVECScale(&d, &d, lbl_1_rodata_704);
        pd4 = &thisP->push.data;
        end2 = *pd4 + thisP->push.count;
        fn_1_71CC(&thisP->push, end2, 1, &d);
    }
    return thisP;
}

/* fn_1_BD10 <- m751DLL:fn_1_C9FC (100%) */
/* Course path dtor. */
M751PATH *fn_1_BD10(M751PATH *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_384;
        if (&thisP->push != 0) {
            if (&thisP->push != 0) {
                fn_1_777C((M751VEC *)&thisP->push, 0);
            }
        }
        if (&thisP->pts != 0) {
            if (&thisP->pts != 0) {
                fn_1_777C((M751VEC *)&thisP->pts, 0);
            }
        }
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_26E9C(&thisP->rec, -1);
            }
        }
        fn_1_22E44(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_4 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_BDF8 <- m784DLL:ThreadCurrentPriority (100%) */
s32 fn_1_BDF8(void)
{
    return ColMapActorExec(fn_800821B0());
}

#pragma dont_inline on
/* fn_1_BE1C <- m737DLL:fn_1_127AC (100%) */
void fn_1_BE1C(M751PATH *thisP)
{
    if (thisP->unk48 == 0) {
        return;
    }
}

/* fn_1_BE2C <- m751DLL:fn_1_CB18 (85%) */
/* Push vector of the path segment that contains pos (by z), or zero. */
Vec fn_1_BE2C(M751PATH *thisP, Vec *pos)
{
    Vec ret;
    Vec a;
    Vec b;
    s32 i;
    Vec *p;
    Vec **pd;
    Vec *pa;
    Vec **pd2;
    Vec *pb;
    Vec **pd3;
    s32 n;
    s32 c;
    Vec *p0;

    ret.x = lbl_1_rodata_6F8;
    ret.y = lbl_1_rodata_6F8;
    ret.z = lbl_1_rodata_6F8;
    c = thisP->pts.count;
    n = c;
    for (i = 0; i < n - 1; i++) {
        pd = &thisP->pts.data;
        pa = *pd + i;
        a = *pa;
        pd2 = &thisP->pts.data;
        pb = *pd2 + (i + 1);
        b = *pb;
        if (!(a.z < pos->z) && !(b.z > pos->z)) {
            pd3 = &thisP->push.data;
            p0 = *pd3 + i;
            p = p0;
            ret.x = p->x;
            ret.y = p->y;
            ret.z = p->z;
            break;
        }
    }
    return ret;
}

/* fn_1_BF64 <- m751DLL:fn_1_CC50 (82%) */
/* The path points around pos: next is the first point at or behind pos (by z), prev the one before it. */
s32 fn_1_BF64(M751PATH *thisP, Vec *pos, Vec *prev, Vec *next)
{
    Vec *p;
    Vec *q;
    s32 i;
    Vec **pd;
    Vec **pd2;
    s32 n;
    s32 c;
    Vec *p0;
    Vec *q0;

    prev->x = lbl_1_rodata_6F8;
    prev->y = lbl_1_rodata_6F8;
    prev->z = lbl_1_rodata_6F8;
    next->x = lbl_1_rodata_6F8;
    next->y = lbl_1_rodata_6F8;
    next->z = lbl_1_rodata_6F8;
    c = thisP->pts.count;
    n = c;
    for (i = 0; i < n; i++) {
        pd = &thisP->pts.data;
        p0 = *pd + i;
        p = p0;
        next->x = p->x;
        next->y = p->y;
        next->z = p->z;
        if (!(next->z > pos->z)) {
            pd2 = &thisP->pts.data;
            q0 = *pd2 + (i - 1);
            q = q0;
            prev->x = q->x;
            prev->y = q->y;
            prev->z = q->z;
            return 1;
        }
    }
    return 0;
}

#pragma dont_inline reset
/* fn_1_C084 <- m751DLL:fn_1_CD70 (95%) */
/* Water surface constructor: model 0x810000 on layer 4 with its own screen grab and the water material hook. */
M751WATER *fn_1_C084(M751WATER *thisP, s32 side)
{
    M737SHADOW *g;
    M737VEC *v;
    M737SHADOW *b;
    void *r;
    M751GRAB *grab;
    M751MODELREC *r2;
    void *const *pd;
    M737SHADOW *gr;
    M737VEC *a;
    u32 size;
    void *d0;
    void *d;
    s16 id0;
    s16 id;

    fn_1_22D68(thisP, 1);
    fn_1_26A38(&thisP->rec, 0x8B0000);
    thisP->obj.vtbl = (void **)lbl_1_data_374;
    grab = OpNew(0x48);
    if (grab != 0) {
        g = (M737SHADOW *)grab;
        b = g;
        fn_1_22D68(&b->base, 1);
        fn_1_252FC(&b->hook);
        b->base.vtbl = (void **)lbl_1_data_11C;
        b->hook.vtbl = (void **)(lbl_1_data_11C + 0x10);
        g->base.vtbl = (void **)lbl_1_data_394;
        g->hook.vtbl = (void **)(lbl_1_data_394 + 0x10);
        size = GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0);
        a = &g->buf;
        v = a;
        v->unk0 = 0;
        v->count = 0;
        v->data = 0;
        fn_1_CA04(v, size, &lbl_1_data_370);
        fn_1_272B0((M737MODELREC *)&g->hook, 1);
        fn_1_27278((M737MODELREC *)&g->hook, 3);
        pd = &g->buf.data;
        d0 = *pd;
        d = d0;
        GXInitTexObj(&g->tex, d, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
        GXInitTexObjLOD(&g->tex, GX_LINEAR, GX_LINEAR, lbl_1_rodata_6F8, lbl_1_rodata_6F8, lbl_1_rodata_6F8, GX_FALSE, GX_FALSE, GX_ANISO_1);
        gr = g;
        grab = (M751GRAB *)gr;
    }
    thisP->grab = grab;
    thisP->side = side;
    thisP->scrollA = lbl_1_rodata_6F8;
    thisP->scrollB = lbl_1_rodata_6F8;
    fn_1_2739C(&thisP->rec, 0);
    fn_1_27278(&thisP->rec, 4);
    fn_1_272B0(&thisP->rec, lbl_1_rodata_628[side]);
    fn_1_27424(&thisP->rec, thisP);
    r = thisP;
    if (r != 0) {
        r = &((M751WATER *)r)->rec;
    }
    r2 = r;
    id0 = (s16)(s32)r2->model;
    id = id0;
    Hu3DModelMatHookSet(id, fn_1_C504);
    return thisP;
}

#pragma dont_inline on
/* fn_1_C2CC <- m783DLL:fn_1_DF68 (100%) */
/* Falling object dtor: releases its model, then the base object. */
void *fn_1_C2CC(void *obj, s16 del)
{
#define thisP ((M783MODELOBJ *)obj)
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_374;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_26E9C(&thisP->model, -1);
            }
        }
        fn_1_22E44(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
#undef thisP
}

#pragma dont_inline reset
/* fn_1_C354 <- m751DLL:fn_1_D050 (99%) */
/* Tint every material color of a model and store the ambient color. */
void fn_1_C354(void *thisP, s32 model, f32 r, f32 g, f32 b)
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


/* Scroll both water offsets, wrapping at the limit. */
void fn_1_C470(M761WATER2 *thisP)
{
    thisP->scrollA = thisP->scrollA + lbl_1_rodata_710;
    if (thisP->scrollA > lbl_1_rodata_714) {
        thisP->scrollA = thisP->scrollA - lbl_1_rodata_714;
    }
    thisP->scrollB = thisP->scrollB + lbl_1_rodata_710;
    if (thisP->scrollB > lbl_1_rodata_714) {
        thisP->scrollB = thisP->scrollB - lbl_1_rodata_714;
    }
}

/* fn_1_C504 <- m751DLL:fn_1_D200 (100%) */
/* Water material hook trampoline (hookData = the water surface). */
void fn_1_C504(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    fn_1_C544(drawObj->model->hookData, drawObj, mat);
}

/* fn_1_C544 <- m751DLL:fn_1_D240 (94%) */
/* Water material: the screen grab projected in screen space, warped by two scrolling ripple maps. */
/* The anim a resource slot holds. */
static inline ANIMDATA *M761_AnimAt(ANIMDATA **slot)
{
    return *slot;
}

void fn_1_C544(M751WATER *thisP, HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    Mtx trans;
    Mtx tex;
    Mtx proj;
    HU3D_CAMERA *cam;
    M751RES *res;
    M751GRAB *grab;

    {
        M751RES *a = lbl_1_bss_10;
        M751RES *b = a;

        res = b;
    }
    {
        GXTexObj *a;
        GXTexObj *t;

        grab = thisP->grab;
        a = &grab->tex;
        t = a;

        GXLoadTexObj(t, GX_TEXMAP0);
    }
    {
        ANIMDATA ***pd = (ANIMDATA ***)&res->anims.data;
        ANIMDATA **a0 = *pd;
        ANIMDATA **a = a0;
        ANIMDATA *anim = *a;

        HuSprTexLoad(anim, 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    }
    {
        ANIMDATA ***pd = (ANIMDATA ***)&res->anims.data;
        ANIMDATA **p0 = *pd + 2;
        ANIMDATA **p = p0;

        HuSprTexLoad(M761_AnimAt(p), 0, GX_TEXMAP3, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    }
    {
        GXSetTevColor(GX_TEVREG0, lbl_1_rodata_718);
    }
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
    cam = &Hu3DCamera[Hu3DCameraNo];
    C_MTXLightPerspective(proj, cam->fov, cam->aspect, lbl_1_rodata_6FC, lbl_1_rodata_700, lbl_1_rodata_6FC, lbl_1_rodata_6FC);
    PSMTXConcat(proj, drawObj->matrix, tex);
    GXLoadTexMtxImm(tex, GX_TEXMTX0, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    PSMTXTrans(trans, lbl_1_rodata_6F8, thisP->scrollA, lbl_1_rodata_6F8);
    GXLoadTexMtxImm(trans, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    PSMTXTrans(trans, thisP->scrollB, thisP->scrollB, lbl_1_rodata_6F8);
    GXLoadTexMtxImm(trans, GX_TEXMTX2, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX2, GX_FALSE, GX_PTIDENTITY);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD2, GX_TEXMAP3);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexMtx(GX_ITM_1, lbl_1_rodata_71C, 0);
    GXSetIndTexMtx(GX_ITM_2, lbl_1_rodata_734, 0);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_2);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
}

/* fn_1_C980 <- m784DLL:fn_1_4B10 (100%) */
M784INTVEC *fn_1_C980(M784INTVEC *thisP, s16 del)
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

/* fn_1_CA04 <- m751DLL:fn_1_DB58 (87%) */
/* vector<u8> fill constructor body: n copies of *val. */
void fn_1_CA04(M751BYTEVEC *v, u32 n, s8 *val)
{
    M751BYTEVEC *al;
    s8 *it;
    u32 k;
    u8 **pd;
    u8 *p;
    M751BYTEVEC *v3;
    s8 **pd2;
    u8 *p2;
    M751BYTEVEC *v1;
    u32 max0;
    u32 max1;
    u32 max2;
    M751BYTEVEC *al0;

    if (n != 0) {
        v1 = v;
        max0 = -1;
        max1 = max0;
        max2 = max1;
        if (n > max2) {
            fprintf(&__files[2], lbl_1_data_3B8);
            fn_800F6464();
        }
        pd = &v->data;
        al0 = v;
        al = al0;
        p = OpNew(n);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_3CD);
            fn_800F6464();
        }
        p2 = p;
        *pd = p2;
        v3 = v;
        v->size = n;
        v3->cap = n;
        k = n;
        pd2 = (s8 **)&v->data;
        it = *pd2;
        while (k != 0) {
            *it = (s32)*val; /* the fill value is promoted to int before the store (extsb) */
            it++;
            k--;
        }
        (void)it; /* MATCH HACK */
        (void)v1; /* MATCH HACK */
    }
}

/* fn_1_CAFC <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_CAFC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_BA0C
}

/* fn_1_CB04 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_CB04(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_B8AC
}

/* fn_1_CB0C <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_CB0C(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_4 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_CB68 <- m751DLL:fn_1_DF28 (100%) */
/* Controller factory: COM players get the AI pad at their difficulty, humans the real pad. */
void *fn_1_CB68(M761PLAYER *racer, s32 player)
{
    if (GwPlayerConf[player].iscom != 0) {
        M761COMPAD *o = OpNew(sizeof(M761COMPAD));

        if (o != 0) {
            o = fn_1_330(o, racer, GwPlayerConf[player].dif);
        }
        return o;
    } else {
        M761HUMPAD *o = OpNew(sizeof(M761HUMPAD));

        if (o != 0) {
            o = fn_1_80(o, racer);
        }
        return o;
    }
}

#pragma dont_inline off
/* Player constructor: character model, controller (COM or human), event handlers, effects and start spot. */
#pragma cplusplus on
extern "C" M761PLAYER *fn_1_CC30(M761PLAYER *self, s32 idx, s32 *slots)
{
    M761VECPAIR starts;
    M761_LISTEN_OBJS(0);
    M761_LISTEN_OBJS(1);
    M761_LISTEN_OBJS(2);
    M761_LISTEN_OBJS(3);
    M761_LISTEN_OBJS(4);
    M761_LISTEN_OBJS(5);
    Vec *sp;
    void *np;
    void *p;
    s32 slot;
    s32 i;
    void *rig;
    M751DELEGATE m2_0;
    M751DELEGATE m2_1;
    M751DELEGATE m2_2;
    M751DELEGATE m2_3;
    M751DELEGATE m2_4;
    M751DELEGATE m2_5;
    M761_LISTEN_PTRS(0);
    M761_LISTEN_PTRS(1);
    M761_LISTEN_PTRS(2);
    M761_LISTEN_PTRS(3);
    M761_LISTEN_PTRS(4);
    M761_LISTEN_PTRS(5);
    void *r0;
    void *r1;

    fn_1_22D68((M783OBJ *)self, 2);
    fn_1_2A5D4(self->unk10, slots[idx], 2); /* char object at +0x10 */
    self->obj.vtbl = (void **)lbl_1_data_4F8;
    self->charNo = GwPlayerConf[slots[idx]].charNo;
    self->no = slots[idx];
    self->side = idx;
    self->pad = 0;
    self->frozen = 0;
    self->flag6C = 0;
    self->ready = GwPlayerConf[slots[idx]].iscom != 0;
    self->goalDone = 0;
    self->hold = 0;
    self->speed = lbl_1_rodata_798;
    fn_1_22098((M782BCAST *)&self->listenerA, 0);
    fn_1_22098((M782BCAST *)&self->listenerB, 1);
    self->mot = -1;
    M761_LISTEN_RUN(0, (M782BCAST *)&self->listenerA, lbl_1_data_408, self, 0, fn_1_10054);
    M761_LISTEN_RUN(1, (M782BCAST *)&self->listenerA, lbl_1_data_414, self, 3, fn_1_10054);
    M761_LISTEN_RUN(2, (M782BCAST *)&self->listenerA, lbl_1_data_420, self, 4, fn_1_10054);
    M761_LISTEN_RUN(3, (M782BCAST *)&self->listenerA, lbl_1_data_42C, self, 5, fn_1_10054);
    M761_LISTEN_RUN(4, (M782BCAST *)&self->listenerA, lbl_1_data_438, self, 6, fn_1_10054);
    M761_LISTEN_RUN(5, (M782BCAST *)&self->listenerB, lbl_1_data_444, self, 0, fn_1_10054);
    slot = slots[idx];
    if (GwPlayerConf[slot].iscom != 0) {
        M761COMPAD *c = (M761COMPAD *)OpNew(0x54);

        if (c != 0) {
            c = fn_1_330(c, self, GwPlayerConf[slot].dif);
        }
        p = c;
    } else {
        M751PAD *h = (M751PAD *)OpNew(0x28);

        if (h != 0) {
            h = fn_1_80(h, (M751RACER *)self);
        }
        p = h;
    }
    np = p;
    if ((void *)self->pad != np) {
        M761VObj *old = (M761VObj *)self->pad;

        if (old != 0) {
            old = old->vdtor(1);
        }
        self->pad = (M745CTL *)np;
    }
    fn_1_1BC48((M784CHAR *)&self->rec, (u32 *)lbl_1_rodata_754, 0xB);
    fn_1_27278(&self->rec, 7);
    fn_1_272B0(&self->rec, 1);
    CharEffectLayerSet(6);
    CharModelVoiceFlagSet(self->charNo, 1);
    starts = lbl_1_rodata_780;
    sp = &starts.v[self->side];
    self->pos.x = sp->x;
    self->pos.y = sp->y;
    self->pos.z = sp->z;
    self->rot.x = lbl_1_rodata_798;
    self->rot.y = lbl_1_rodata_79C;
    self->rot.z = lbl_1_rodata_798;
    fn_1_27004(&self->rec, &self->pos);
    fn_1_27094(&self->rec, &self->rot);
    self->unk50 = lbl_1_rodata_798;
    self->vy = lbl_1_rodata_798;
    self->unk58 = lbl_1_rodata_798;
    fn_1_F2F4(self, 0xB00000, 1, lbl_1_rodata_7A0);
    fn_1_1BEFC((M784CHAR *)&self->rec, lbl_1_rodata_7A4);
    {
        M751FX *fx = (M751FX *)OpNew(0x20);

        if (fx != 0) {
            fx = fn_1_1544(fx, idx);
        }
        self->fx = fx;
    }
    {
        M751SHADOW *sh = (M751SHADOW *)OpNew(0x2C);

        if (sh != 0) {
            sh = fn_1_5448(sh, 1, lbl_1_rodata_7A8, 5);
        }
        self->shadow = sh;
    }
    self->shadowOff.x = lbl_1_rodata_798;
    self->shadowOff.y = lbl_1_rodata_798;
    self->shadowOff.z = lbl_1_rodata_798;
    for (i = 0; i < 6; i++) {
        M751RIPPLE *rp = (M751RIPPLE *)OpNew(0x40);

        if (rp != 0) {
            rp = fn_1_32F8(rp);
        }
        self->ring[i] = rp;
    }
    self->ringIdx = 0;
    self->ringTimer = lbl_1_rodata_798;
    {
        M751FX *fx2 = (M751FX *)OpNew(0x20);

        if (fx2 != 0) {
            fx2 = fn_1_1FA0(fx2);
        }
        self->fx2 = fx2;
    }
    fn_1_D61C(self);
    self->unk60 = lbl_1_rodata_798;
    self->unk64 = lbl_1_rodata_7AC;
    self->unk68 = lbl_1_rodata_798;
    r0 = lbl_1_bss_C;
    r1 = r0;
    rig = r1;
    fn_1_90B0((M751COURSE *)rig, self->side, self);
    fn_1_D994(self, 2);
    self->phaseTime = lbl_1_rodata_798;
    self->phase = 0;
    self->splashTimer = lbl_1_rodata_798;
    CharMotionUpdateSet(self->charNo, 0xB0000A, 0);
    CharMotionUpdateSet(self->charNo, 0xB0001B, 0);
    self->busy = 0;
    self->counter = 0;
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline reset
/* fn_1_D504 <- m751DLL:fn_1_E988 (95%) */
/* Racer dtor: ripples, listener, controller and the char. */
#pragma cplusplus on
/* Polymorphic object whose vptr follows an 8-byte header (the ring effects). */
class M761VObj8 {
public:
    u32 hdr[2];
    virtual M761VObj8 *vdtor(s16 del);
};

/* Player dtor: ring effects, both listeners, the controller, the char slot, then the base object. */
extern "C" M761PLAYER *fn_1_D504(M761PLAYER *self, s16 del)
{
    s32 i;

    if (self != 0) {
        self->obj.vtbl = (void **)lbl_1_data_4F8;
        for (i = 0; i < 6; i++) {
            M761VObj8 *r = (M761VObj8 *)self->ring[i];

            if (r != 0) {
                r = r->vdtor(1);
            }
        }
        fn_1_2212C((M751LISTENER *)&self->listenerB, -1);
        fn_1_2212C((M751LISTENER *)&self->listenerA, -1);
        if (&self->pad != 0) {
            M761VObj *pad = (M761VObj *)self->pad;

            if (pad != 0) {
                pad = pad->vdtor(1);
            }
        }
        fn_1_2A63C(self->unk10, 0);
        fn_1_22E44(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* fn_1_D61C <- m751DLL:fn_1_F058 (100%) */
/* Collision actor of the racer: radius 100, ground callback fn_1_D6E4. */
void fn_1_D61C(M761PLAYER *thisP)
{
    COLBODY_PARAM *p = &thisP->colParam;

    p->height = 60.000004f;
    p->radius = 60.000004f;
    p->bounce = 0.2f;
    p->paramA = thisP->side;
    p->paramB = 0;
    p->type = 0;
    p->mask = -1;
    p->narrowHook = NULL;
    p->narrowHook2 = NULL;
    p->colCorrectHook = fn_1_D6E4;
    p->user = thisP;
    p->attr = 0x01000021;
    ColMapActorParamSet(p, p->paramA);
    ColMapActorPosSet(&thisP->pos, thisP->side);
}

#pragma dont_inline off
void fn_1_D6E4(M761REC *thisP, void *dst)
{
    void *d = dst;

    fn_1_FF38(d, (u8 *)thisP + thisP->sel * 0x28 + 0x60);
    fn_1_FF54(d, thisP->slot);
}

extern void PSMTXRotRad(Mtx m, char axis, f32 rad);
/* Visual update: place the model, shadow and effects at pos (speed drives the effect), cycle the ring effect. */
#pragma dont_inline on
void fn_1_D740(M761PLAYER *thisP, Vec *pos, f32 speed)
{
    Vec p = *pos;
    Vec q;
    Vec off;
    Vec v;
    Mtx m;
    f32 k;

    p.y = p.y - lbl_1_rodata_7C0;
    fn_1_27004(&thisP->rec, &p);
    fn_1_27094(&thisP->rec, &thisP->rot);
    k = (lbl_1_rodata_7C4 - (thisP->pos.y - lbl_1_rodata_7A8)) / lbl_1_rodata_7C4;
    if (k < lbl_1_rodata_798) {
        k = lbl_1_rodata_798;
    }
    q = p;
    PSVECAdd(&q, &thisP->shadowOff, &q);
    fn_1_55F0((Vec *)thisP->shadow, &q);
    fn_1_5644((M741EMITTER *)thisP->shadow, k);
    off = *(Vec *)lbl_1_rodata_7B4;
    PSMTXRotRad(m, 'y', lbl_1_rodata_7C8 * thisP->rot.y);
    PSMTXMultVec(m, &off, &v);
    PSVECAdd(&p, &v, &v);
    fn_1_1C90(thisP->fx, &v, speed);
    fn_1_1F0C(thisP->fx, thisP->speed);
    thisP->ringTimer = thisP->ringTimer + lbl_1_rodata_7D0;
    if (thisP->ringTimer > lbl_1_rodata_7B0) {
        fn_1_34BC(thisP->ring[thisP->ringIdx], &p, &thisP->rot);
        if (thisP->goalDone == 1) {
            fn_1_3570(thisP->ring[thisP->ringIdx], k);
        }
        thisP->ringIdx++;
        thisP->ringIdx = thisP->ringIdx % 6;
        thisP->ringTimer = lbl_1_rodata_798;
    }
}
#pragma dont_inline reset

#pragma dont_inline reset
/* Switch the player state (function-local table of the seven state handlers, built on first use). */
void fn_1_D994(M761PLAYER *thisP, s32 no)
{
    if (!lbl_1_bss_5C) {
        lbl_1_data_4A4[0] = lbl_1_data_450;
        lbl_1_data_4A4[1] = lbl_1_data_45C;
        lbl_1_data_4A4[2] = lbl_1_data_468;
        lbl_1_data_4A4[3] = lbl_1_data_474;
        lbl_1_data_4A4[4] = lbl_1_data_480;
        lbl_1_data_4A4[5] = lbl_1_data_48C;
        lbl_1_data_4A4[6] = lbl_1_data_498;
        lbl_1_bss_5C = 1;
    }
    thisP->state = lbl_1_data_4A4[no];
    thisP->stateNo = no;
}

/* Per-frame update (vtable 4F8): poll the controller, run the state delegate, update the visuals. */
#pragma dont_inline on
#pragma cplusplus on
extern "C" void fn_1_DB04(M761PLAYER *self)
{
    M745CTL *c1;
    M745CTL *c0;
    f32 speed;
    Vec v;
    Vec off;
    Vec q;
    Vec p;
    Mtx m;
    f32 k;

    c0 = self->pad;
    c1 = c0;
    fn_1_0(c1);
    if (__ptmf_test(&self->state)) {
        M751_PMF_CALL(self, self->state);
    }
    if (self->hold != 1) {
        speed = self->speed;
        p = self->pos;
        p.y = p.y - lbl_1_rodata_7C0;
        fn_1_27004(&self->rec, &p);
        fn_1_27094(&self->rec, &self->rot);
        k = (lbl_1_rodata_7C4 - (self->pos.y - lbl_1_rodata_7A8)) / lbl_1_rodata_7C4;
        if (k < lbl_1_rodata_798) {
            k = lbl_1_rodata_798;
        }
        q = p;
        PSVECAdd(&q, &self->shadowOff, &q);
        fn_1_55F0((Vec *)self->shadow, &q);
        fn_1_5644((M741EMITTER *)self->shadow, k);
        off = *(Vec *)lbl_1_rodata_7B4;
        PSMTXRotRad(m, 'y', lbl_1_rodata_7C8 * self->rot.y);
        PSMTXMultVec(m, &off, &v);
        PSVECAdd(&p, &v, &v);
        fn_1_1C90((M751FX *)self->fx, &v, speed);
        fn_1_1F0C((M741EMITTER *)self->fx, self->speed);
        self->ringTimer = self->ringTimer + lbl_1_rodata_7D0;
        if (self->ringTimer > lbl_1_rodata_7B0) {
            fn_1_34BC((M751RIPPLE *)self->ring[self->ringIdx], &p, &self->rot);
            if (self->goalDone == 1) {
                fn_1_3570((M741EMITTER *)self->ring[self->ringIdx], k);
            }
            self->ringIdx++;
            self->ringIdx = self->ringIdx % 6;
            self->ringTimer = lbl_1_rodata_798;
        }
        self->flag6C = 0;
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_DDB0 <- m783DLL:fn_1_546C (100%) */
void fn_1_DDB0(M761PLAYER *thisP)
{
    thisP->frozen = 1; /* +0x5C on GC; a raw offset misses it on PC */
}

/* State 1 (fall and run to the goal): phases 0-4 = wait, drop, land with effects, run to the goal point, turn to face front. */
#pragma dont_inline on
void fn_1_DDBC(M761PLAYER *thisP)
{
    M761VECPAIR goals;
    Vec *goal;
    Vec mv;
    Vec d;
    f32 delta;
    f32 turn;
    f32 vy0;
    f32 dist;
    f32 cur;
    f32 ad;
    f32 spd;
    f32 yaw;
    f32 rotY;
    f32 mag;
    s32 i;

    goals = lbl_1_rodata_7E0;
    dist = lbl_1_rodata_798;
    switch (thisP->phase) {
    case 0:
        if (thisP->phaseTime < lbl_1_rodata_7F8) {
            break;
        }
        fn_1_F2F4((M751RACER *)thisP, 0xB00002, 1, lbl_1_rodata_7A0);
        thisP->phase++;
    case 1:
        thisP->pos.x = thisP->pos.x + lbl_1_rodata_800;
        if (thisP->pos.x > lbl_1_rodata_808) {
            break;
        }
        fn_1_F2F4((M751RACER *)thisP, 0xB00003, 0, lbl_1_rodata_7A0);
        thisP->vy = lbl_1_rodata_80C;
        fn_1_27278(&thisP->rec, 2);
        fn_1_564C((u8 *)thisP->shadow, 0);
        fn_1_5644((M741EMITTER *)thisP->shadow, lbl_1_rodata_798);
        thisP->phase++;
    case 2:
        vy0 = thisP->vy;
        thisP->vy = thisP->vy - lbl_1_rodata_810;
        vy0 = lbl_1_rodata_7F8 * (thisP->vy + vy0);
        thisP->pos.y = thisP->pos.y + vy0;
        if (thisP->vy < lbl_1_rodata_798) {
            fn_1_F2F4((M751RACER *)thisP, 0xB0000A, 0, lbl_1_rodata_7A0);
        }
        thisP->pos.x = thisP->pos.x + lbl_1_rodata_800;
        if (thisP->pos.y > lbl_1_rodata_7A8) {
            break;
        }
        thisP->pos.y = lbl_1_rodata_7A8;
        omVibrate(thisP->no, 20, 7, 3);
        fn_1_5644((M741EMITTER *)thisP->shadow, lbl_1_rodata_7AC);
        thisP->shadowOff.x = lbl_1_rodata_798;
        thisP->shadowOff.y = lbl_1_rodata_814;
        thisP->shadowOff.z = lbl_1_rodata_798;
        for (i = 0; i < 6; i++) {
            fn_1_3564(thisP->ring[i]);
        }
        fn_1_1D04(thisP->fx, &thisP->pos);
        thisP->speed = lbl_1_rodata_7AC;
        fn_1_2570(thisP->fx2, &thisP->pos, lbl_1_rodata_7AC);
        fn_1_F2F4((M751RACER *)thisP, 0xAA0021, 1, lbl_1_rodata_7A0);
        fn_1_15F98(1, 0x6B8, &thisP->pos);
        thisP->phase++;
    case 3:
        goal = &goals.v[thisP->side];
        PSVECSubtract(goal, &thisP->pos, &d);
        mag = PSVECMag(&d);
        dist = mag;
        PSVECNormalize(&d, &d);
        spd = ((f32 *)lbl_1_rodata_7D8)[thisP->side];
        PSVECScale(&d, &mv, spd);
        PSVECAdd(&thisP->pos, &mv, &thisP->pos);
        yaw = lbl_1_rodata_818 * atan2(d.x, d.z) / lbl_1_rodata_820;
        cur = thisP->rot.y;
        delta = fmod(yaw - cur, lbl_1_rodata_828);
        if (delta < lbl_1_rodata_798) {
            delta += lbl_1_rodata_830;
        }
        if (delta > lbl_1_rodata_834) {
            delta -= lbl_1_rodata_830;
        }
        turn = fmod(cur + lbl_1_rodata_838 * delta, lbl_1_rodata_828);
        if (turn < lbl_1_rodata_798) {
            turn += lbl_1_rodata_830;
        }
        rotY = turn;
        thisP->rot.y = rotY;
        if (thisP->splashTimer > lbl_1_rodata_840) {
            fn_1_16520(1, 0x6B9, &thisP->pos);
            thisP->splashTimer = lbl_1_rodata_798;
        }
        thisP->splashTimer = thisP->splashTimer + lbl_1_rodata_7D0;
        if (dist > lbl_1_rodata_848) {
            break;
        }
        thisP->speed = lbl_1_rodata_798;
        thisP->phase++;
    case 4:
        thisP->rot.y = thisP->rot.y + lbl_1_rodata_84C * (lbl_1_rodata_834 - thisP->rot.y);
        if (thisP->rot.y - lbl_1_rodata_834 < lbl_1_rodata_798) {
            ad = -(thisP->rot.y - lbl_1_rodata_834);
        } else {
            ad = thisP->rot.y - lbl_1_rodata_834;
        }
        if (ad > lbl_1_rodata_850) {
            break;
        }
        if (thisP->side == 0) {
            SeqLog(1, 0, lbl_1_rodata_798);
        }
        fn_1_F2F4((M751RACER *)thisP, 0xAA0020, 1, lbl_1_rodata_7A0);
        thisP->phase++;
        M761_SETSTATE(thisP, 2);
        break;
    }
    thisP->phaseTime = thisP->phaseTime + lbl_1_rodata_7D0;
}
#pragma dont_inline reset

/* fn_1_E5E4 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_E5E4(void)
{
}

#pragma dont_inline on
/* State 3 (play): read the controller, accelerate with A, steer, move, then test the world (goal / out of bounds). */
void fn_1_E5E8(M761PLAYER *thisP)
{
    Vec stick;
    Vec mv;
    M745CTL *pad;
    s32 mot;
    u32 btnDown;
    void *world;
    s32 pan;
    s32 vol;
    M745CTL *p0;
    void *w0;
    void *w1;
    u32 btn;
    f32 len;
    f32 k;
    f32 step;
    f32 ang;
    f32 yaw;
    f32 cur;
    f32 delta;
    f32 turn;
    f32 res;

    ColMapActorPosGet(&thisP->pos, thisP->side);
    p0 = thisP->pad;
    pad = p0;
    stick.x = lbl_1_rodata_798;
    stick.y = lbl_1_rodata_798;
    stick.z = lbl_1_rodata_798;
    stick.x = pad->in.x;
    stick.z = -pad->in.y;
    btnDown = pad->in.btnDown;
    btn = pad->in.btn;
    len = pad->in.len;
    mot = 0xAA0020;
    if (btnDown & 0x100) {
        if (thisP->speed < lbl_1_rodata_854) {
            thisP->speed = lbl_1_rodata_7F8;
        } else {
            thisP->speed = thisP->speed + lbl_1_rodata_858;
        }
        if (thisP->speed > lbl_1_rodata_7AC) {
            thisP->speed = lbl_1_rodata_7AC;
        }
    } else {
        thisP->speed = thisP->speed - lbl_1_rodata_85C;
        if (thisP->speed < lbl_1_rodata_798) {
            thisP->speed = lbl_1_rodata_798;
        }
    }
    k = lbl_1_rodata_7AC + thisP->speed;
    if (k > lbl_1_rodata_860) {
        k = lbl_1_rodata_860;
    }
    if (thisP->speed > lbl_1_rodata_798) {
        step = lbl_1_rodata_864 * thisP->speed;
        ang = lbl_1_rodata_820 * thisP->rot.y / lbl_1_rodata_818;
        mv.x = step * sin(ang);
        mv.z = step * cos(ang);
        mv.y = lbl_1_rodata_798;
        PSVECAdd(&thisP->pos, &mv, &thisP->pos);
        mot = 0xAA0021;
        if (thisP->splashTimer > lbl_1_rodata_840) {
            fn_1_16520(1, 0x6B9, &thisP->pos);
            thisP->splashTimer = lbl_1_rodata_798;
        }
        thisP->splashTimer = thisP->splashTimer + lbl_1_rodata_7D0 * k;
    } else {
        k = lbl_1_rodata_7AC;
        thisP->pos.z = thisP->pos.z + lbl_1_rodata_868;
    }
    if (len >= lbl_1_rodata_7B0) {
        yaw = lbl_1_rodata_818 * atan2(stick.x, stick.z) / lbl_1_rodata_820;
        cur = thisP->rot.y;
        delta = fmod(yaw - cur, lbl_1_rodata_828);
        if (delta < lbl_1_rodata_798) {
            delta += lbl_1_rodata_830;
        }
        if (delta > lbl_1_rodata_834) {
            delta -= lbl_1_rodata_830;
        }
        turn = fmod(cur + lbl_1_rodata_838 * delta, lbl_1_rodata_828);
        if (turn < lbl_1_rodata_798) {
            turn += lbl_1_rodata_830;
        }
        res = turn;
        thisP->rot.y = res;
    }
    fn_1_F2F4((M751RACER *)thisP, mot, 1, lbl_1_rodata_7A0);
    fn_1_28040(&thisP->rec, k, 1);
    fn_1_FDC8(thisP);
    fn_1_ED44(thisP);
    w0 = lbl_1_bss_8;
    w1 = w0;
    world = w1;
    if (fn_1_10E64(world, thisP) == 1) {
        if (thisP->busy == 0 || thisP->pos.z > lbl_1_rodata_870 || (thisP->pos.x < lbl_1_rodata_798 ? -thisP->pos.x : thisP->pos.x) > lbl_1_rodata_874 || thisP->counter > 20) {
            thisP->goalDone = 1;
            fn_1_F2F4((M751RACER *)thisP, 0xB0001B, 1, lbl_1_rodata_7A0);
            M761_SETSTATE(thisP, 4);
            omVibrate(thisP->no, 20, 20, 0);
            fn_1_27278(&thisP->rec, 7);
            fn_1_16520(1, 0x6BA, &thisP->pos);
            pan = fn_1_15920(1, &thisP->pos);
            vol = (s16)fn_1_1579C(1, &thisP->pos);
            CharFXPlayVolPan(thisP->charNo, 0x1FE, vol, pan);
            return;
        } else {
            thisP->counter++;
        }
    } else {
        thisP->pos.y = lbl_1_rodata_7A8;
        thisP->counter = 0;
    }
    ColMapActorPosSet(&thisP->pos, thisP->side);
}
#pragma dont_inline reset

/* Keep the player inside the course: clamp z to [rodata_87C, rodata_878] and x to at least rodata_880. */
void fn_1_ED44(M761PLAYER *thisP)
{
    if (thisP->pos.z > lbl_1_rodata_878) {
        thisP->pos.z = lbl_1_rodata_878;
    }
    if (thisP->pos.z < lbl_1_rodata_87C) {
        thisP->pos.z = lbl_1_rodata_87C;
    }
    if (thisP->pos.x < lbl_1_rodata_880) {
        thisP->pos.x = lbl_1_rodata_880;
    }
}

/* State 4 (victory spin): rise while spinning, then back to state 0. */
void fn_1_EDC0(M761PLAYER *thisP)
{
    thisP->rot.y = thisP->rot.y + lbl_1_rodata_888;
    thisP->pos.y = thisP->pos.y + lbl_1_rodata_890;
    if (!(thisP->pos.y < lbl_1_rodata_898)) {
        M761_SETSTATE(thisP, 0);
    }
}

/* State 5 (stand-by after the finish): follow the collision map, face the way it moved. */
void fn_1_EF7C(M761PLAYER *thisP)
{
    Vec prev = thisP->pos;
    Vec mv;
    void *world;
    void *w0;
    void *w1;
    f32 yaw;
    f32 cur;
    f32 delta;
    f32 turn;
    f32 res;
    f32 len;

    ColMapActorPosGet(&thisP->pos, thisP->side);
    if (thisP->pos.z > lbl_1_rodata_870) {
        thisP->pos.z = thisP->pos.z + lbl_1_rodata_8A0;
    }
    if (thisP->pos.z < lbl_1_rodata_8A8) {
        thisP->pos.z = thisP->pos.z + lbl_1_rodata_8B0;
    }
    fn_1_FDC8(thisP);
    fn_1_ED44(thisP);
    w0 = lbl_1_bss_8;
    w1 = w0;
    world = w1;
    fn_1_10E64(world, thisP);
    thisP->pos.y = lbl_1_rodata_7A8;
    ColMapActorPosSet(&thisP->pos, thisP->side);
    PSVECSubtract(&thisP->pos, &prev, &mv);
    yaw = lbl_1_rodata_818 * atan2(mv.x, mv.z) / lbl_1_rodata_820;
    cur = thisP->rot.y;
    delta = fmod(yaw - cur, lbl_1_rodata_828);
    if (delta < lbl_1_rodata_798) {
        delta += lbl_1_rodata_830;
    }
    if (delta > lbl_1_rodata_834) {
        delta -= lbl_1_rodata_830;
    }
    turn = fmod(cur + lbl_1_rodata_838 * delta, lbl_1_rodata_828);
    if (turn < lbl_1_rodata_798) {
        turn += lbl_1_rodata_830;
    }
    res = turn;
    thisP->rot.y = res;
    len = PSVECMag(&mv);
    if (len > lbl_1_rodata_7C0) {
        fn_1_F2F4((M751RACER *)thisP, 0xAA0021, 1, lbl_1_rodata_7A0);
        fn_1_28040(&thisP->rec, lbl_1_rodata_8B8, 1);
    } else {
        fn_1_F2F4((M751RACER *)thisP, 0xAA0020, 1, lbl_1_rodata_7A0);
        fn_1_28040(&thisP->rec, lbl_1_rodata_7AC, 1);
    }
}

/* fn_1_F2F0 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_F2F0(void)
{
}

/* fn_1_F2F4 <- m751DLL:fn_1_106B4 (98%) */
/* Play a char motion unless it is already playing. */
void fn_1_F2F4(M761PLAYER *thisP, u32 mot, u8 loop, f32 blend)
{
    if (thisP->mot != mot) {
        fn_1_26EE4((M751MODELREC *)&thisP->rec, M751_MOTATTR_PAUSE);
        fn_1_1BDD0(&thisP->rec, mot, blend, lbl_1_rodata_798, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

/* Event: go to state 1. */
void fn_1_F394(M761PLAYER *thisP)
{
    fn_1_D994(thisP, 1);
}

#pragma dont_inline off
/* Event: place the player on its start position and go to state 3. */
void fn_1_F500(M761PLAYER *thisP)
{
    ColMapActorPosSet(&thisP->pos, thisP->side);
    fn_1_D994(thisP, 3);
}

/* Event: stop the player and play the stand-by motion (state 5). */
void fn_1_F69C(M761PLAYER *thisP)
{
    if (thisP->goalDone != 1) {
        thisP->busy = 1;
        thisP->speed = lbl_1_rodata_798;
        thisP->frozen = 1;
        if (thisP->mot != 0xAA0020) {
            fn_1_26EE4(&thisP->rec, 0x40000002);
            fn_1_1BDD0(&thisP->rec, 0xAA0020, lbl_1_rodata_7A0, lbl_1_rodata_798, 0x40000001);
            thisP->mot = 0xAA0020;
        }
        fn_1_28040(&thisP->rec, lbl_1_rodata_7AC, 1);
        fn_1_D994(thisP, 5);
    }
}

/* Event 5 (round over): put the player on its end spot, hide the effect and take the stand-by pose (state 6). */
#pragma dont_inline on
void fn_1_F8CC(M761PLAYER *thisP, M751EVENT *ev)
{
    M761VECPAIR starts;
    Vec p;
    s32 winSide;
    f64 yaw;
    M761CAMRIG *rig;
    M761CAMRIG *c0;
    M761CAMRIG *c1;

    starts = lbl_1_rodata_8BC;
    c0 = lbl_1_bss_18;
    c1 = c0;
    rig = c1;
    yaw = fn_1_AF54(rig, &starts.v[thisP->side]);
    p.x = lbl_1_rodata_798;
    p.y = yaw;
    p.z = lbl_1_rodata_798;
    winSide = *(s32 *)ev->value;
    fn_1_27278(&thisP->rec, 7);
    fn_1_27004(&thisP->rec, &starts.v[thisP->side]);
    fn_1_27094(&thisP->rec, &p);
    fn_1_55F0((Vec *)thisP->shadow, &starts.v[thisP->side]);
    fn_1_564C((u8 *)thisP->shadow, 5);
    thisP->shadowOff.x = lbl_1_rodata_798;
    thisP->shadowOff.y = lbl_1_rodata_798;
    thisP->shadowOff.z = lbl_1_rodata_798;
    fn_1_5644((M741EMITTER *)thisP->shadow, lbl_1_rodata_7AC);
    fn_1_1F14(thisP->fx);
    if ((u32)thisP->mot != 0xB00000) {
        fn_1_26EE4(&thisP->rec, 0x40000002);
        fn_1_1BDD0(&thisP->rec, 0xB00000, lbl_1_rodata_798, lbl_1_rodata_798, 0x40000001);
        thisP->mot = 0xB00000;
    }
    thisP->hold = 1;
    M761_SETSTATE(thisP, 6);
}
#pragma dont_inline reset

#pragma dont_inline reset
/* fn_1_FC10 <- m751DLL:fn_1_10FFC (100%) */
/* Event 5 (result): win motion and GameShell_WinnerAdd for the winning side, lose motion otherwise
 * (also on a draw, winner -1). */
void fn_1_FC10(M761PLAYER *thisP, M751EVENT *ev)
{
    s32 win = *(s32 *)ev->value;

    if (win == -1) {
        fn_1_F2F4(thisP, M751_MOT_LOSE, 0, 8.0f);
    } else if (win == thisP->side) {
        fn_1_F2F4(thisP, M751_MOT_WIN, 0, 8.0f);
        GameShell_WinnerAdd(thisP->no);
    } else {
        fn_1_F2F4(thisP, M751_MOT_LOSE, 0, 8.0f);
    }
}

#pragma dont_inline on
void fn_1_FD80(M761WARN *thisP)
{
    CharEffectWarnCreate(thisP->charNo, lbl_1_rodata_8D4 * fn_1_2B548(&thisP->chr));
}

/* Players too close push each other apart (half each). */
#pragma dont_inline on
void fn_1_FDC8(M761PLAYER *thisP)
{
    void *rig;
    void *other;
    void *r0;
    void *r1;
    Vec mine;
    Vec op;
    Vec d;
    Vec push1;
    Vec push2;
    Vec tmp;
    f32 dist;
    f32 mag;

    r0 = lbl_1_bss_C;
    r1 = r0;
    rig = r1;
    other = fn_1_90BC(rig, thisP->side ^ 1);
    mine = thisP->pos;
    tmp = fn_1_FF64(other);
    op = tmp;
    mine.y = op.y;
    PSVECSubtract(&mine, &op, &d);
    mag = PSVECMag(&d);
    dist = mag;
    if (dist >= lbl_1_rodata_8D8) {
        return;
    }
    PSVECScale(&d, &d, (lbl_1_rodata_8D8 - dist) / dist);
    PSVECScale(&d, &push1, lbl_1_rodata_7F8);
    PSVECScale(&d, &push2, lbl_1_rodata_8DC);
    PSVECAdd(&push1, &thisP->pos, &thisP->pos);
    PSVECAdd(&push2, &op, &op);
    fn_1_FF80(other, &op);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_FF38(Vec *dst, Vec *src)
{
    ((M761PLAYER *)dst)->unk60 = src->x;
    ((M761PLAYER *)dst)->unk64 = src->y;
    ((M761PLAYER *)dst)->unk68 = src->z;
}

void fn_1_FF54(M761PLAYER *thisP, s32 side)
{
    thisP->flag6C = side;
}

u8 fn_1_FF5C(M761PLAYER *thisP)
{
    return thisP->frozen;
}

Vec fn_1_FF64(M761PLAYER *thisP)
{
    return thisP->pos;
}

void fn_1_FF80(M761PLAYER *thisP, Vec *pos)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
}

Vec fn_1_FF9C(M761PLAYER *thisP)
{
    return thisP->rot;
}

u8 fn_1_FFB8(M761PLAYER *thisP)
{
    return thisP->ready;
}

u8 fn_1_FFC0(M761PLAYER *thisP)
{
    return thisP->goalDone;
}

s32 fn_1_FFC8(M761PLAYER *thisP)
{
    return thisP->side;
}

void fn_1_FFD0(M761PLAYER *thisP, u8 busy)
{
    thisP->busy = busy;
}
#pragma dont_inline reset

/* fn_1_FFD8 <- m784DLL:fn_1_9F44 (98%) */
#pragma cplusplus on
extern "C" M784CTRLHOLDER *fn_1_FFD8(M784CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        M761VObj *c = (M761VObj *)self->ctrl;

        if (c != 0) {
            c = c->vdtor(1);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_10054 <- m782DLL:fn_1_89D0 (100%) */
/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_10054(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *p = OpNew(0x14);

    if (p != 0) {
        M782FUNCTOR *f = p;
        M782FUNCTOR *t;

        f->vtbl = &lbl_1_data_94;
        f->vtbl = &lbl_1_data_508;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_2226C(b, p, key);
}

#pragma dont_inline off
/* fn_1_10104 <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_10104(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = &lbl_1_data_508;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_10170 <- m782DLL:fn_1_8AEC (100%) */
void fn_1_10170(register M782FUNCTOR *fp, register void *ap)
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

#pragma dont_inline reset
/* fn_1_101BC <- m784DLL:fn_1_6FA8 (100%) */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_101BC(void)
{
    lbl_1_bss_50 = SecToFrames(2);
    lbl_1_bss_54 = (s32)SecToFramesF(3.5);
    lbl_1_bss_58 = (s32)SecToFramesF(3.5);
}

/* World constructor (bss_8, vtable 5D0): background model 0x8B000D and 20 obstacles at random lanes. */
M761WORLD *fn_1_1023C(M761WORLD *thisP)
{
    Vec p;
    Vec rot;
    M761OBST *o;
    s32 i;
    M751INTVEC *v;
    M761OBST *n;
    s32 par;
    s32 m;
    s32 r;
    M751INTVEC *a;
    f32 lane;
    f32 speed;
    f64 z;

    lbl_1_bss_8 = thisP;
    fn_1_22D68((M783OBJ *)thisP, 4);
    thisP->obj.vtbl = (void **)lbl_1_data_5D0;
    fn_1_26A38(&thisP->rec, 0x8B000D);
    a = &thisP->objs;
    v = a;
    v->unk0 = 0;
    v->count = 0;
    v->data = NULL;
    fn_1_26EE4(&thisP->rec, 1);
    par = 0;
    for (i = 0; i < 20; i++) {
        m = i % 3;
        n = OpNew(0xD4);
        if (n != 0) {
            n = fn_1_11B78(n, &thisP->rec, i, m, par & 1);
        }
        o = n;
        if (m == 2) {
            par++;
        }
        rot = *(Vec *)lbl_1_rodata_8FC;
        if ((s32)RandNext() % 28 < 0) {
            r = -((s32)RandNext() % 28);
        } else {
            r = (s32)RandNext() % 28;
        }
        lane = (f32)(r - 14);
        z = lbl_1_rodata_908 - lbl_1_rodata_90C * fn_1_2BBB4(lbl_1_rodata_910);
        p.x = (f64)(lbl_1_rodata_914 * (lbl_1_rodata_90C * lane));
        p.y = lbl_1_rodata_918;
        p.z = z;
        speed = lbl_1_rodata_91C + lbl_1_rodata_914 * (f32)(i % 3);
        fn_1_13C78(o, &p, &rot, speed);
        {
            s32 **pd = &thisP->objs.data;
            s32 *end = *pd + thisP->objs.count;

            VecInsert(&thisP->objs, end, 1, (s32 *)&o);
        }
    }
    return thisP;
}

/* fn_1_10550 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_10550(M784INTVEC *thisP, s16 del)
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

/* fn_1_105E4 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_105E4(M784INTVEC *thisP, s16 del)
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

#pragma dont_inline on
/* fn_1_10670 <- m716DLL:fn_1_63D4 */
/* Object dtor (vtable 5D0): frees its vector, model and registry slot. */
M761WORLD *fn_1_10670(M761WORLD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = lbl_1_data_5D0;
        if (&thisP->objs != 0) {
            if (&thisP->objs != 0) {
                if (&thisP->objs != 0) {
                    s32 *const *p = &thisP->objs.data;

                    if (*p != 0) {
                        s32 **q = &thisP->objs.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_26E9C(&thisP->rec, -1);
            }
        }
        fn_1_22E44(&thisP->obj, 0);
        if (thisP != 0) {
            lbl_1_bss_8 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_1076C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_1076C(void)
{
}

/* Position of obstacle idx. */
Vec *fn_1_10770(Vec *volatile out, M761WORLD *thisP, s32 idx)
{
    M761OBST *o;
    M761OBST ***pd;
    M761OBST **p;
    Vec *volatile *po;
    M761OBST **p0;

    pd = (M761OBST ***)&thisP->objs.data;
    p0 = *pd + idx;
    p = p0;
    o = *p;
    *out = o->pos;
    po = &out;
    return *po;
}

/* Separate obstacle j from every other active obstacle that overlaps it (each moves half the overlap). */
void fn_1_107DC(M761WORLD *thisP, s32 j)
{
    Vec pa;
    Vec pb;
    Vec A;
    Vec B;
    Vec d;
    Vec h1;
    Vec h2;
    Vec t0;
    Vec t1;
    M761OBST *a;
    M761OBST *b;
    s32 i;
    M761OBST ***pd;
    M761OBST **pp;
    Vec *pt;
    M761OBST ***pd2;
    M761OBST **qq;
    Vec *pt2;
    M761OBST **p0;
    u8 act;
    M761OBST **q0;
    u8 act2;
    f32 dist;
    f32 lim;
    f32 ra;
    f32 rb;
    f32 sc;
    f32 sc2;
    f32 mag;

    pd = (M761OBST ***)&thisP->objs.data;
    p0 = *pd + j;
    pp = p0;
    a = *pp;
    act = a->active;
    if (act != 0) {
        sc = a->scale;
        ra = lbl_1_rodata_928 * sc;
        t0 = a->pos;
        pt = &t0;
        pa = *pt;
        for (i = 0; i < 20; i++) {
            if (j != i) {
                pd2 = (M761OBST ***)&thisP->objs.data;
                q0 = *pd2 + i;
                qq = q0;
                b = *qq;
                act2 = b->active;
                if (act2 != 0) {
                    sc2 = b->scale;
                    rb = lbl_1_rodata_928 * sc2;
                    t1 = b->pos;
                    pt2 = &t1;
                    pb = *pt2;
                    A = pa;
                    B = pb;
                    PSVECSubtract(&A, &B, &d);
                    mag = PSVECMag(&d);
                    dist = mag;
                    lim = ra + rb;
                    if (M761_ISNAN(dist) || M761_ISINF(dist)) {
                        continue;
                    }
                    if (dist >= lim) {
                        continue;
                    }
                    PSVECScale(&d, &d, (lim - dist) / dist);
                    PSVECScale(&d, &h1, lbl_1_rodata_914);
                    PSVECScale(&d, &h2, lbl_1_rodata_92C);
                    PSVECAdd(&h1, &pa, &pa);
                    PSVECAdd(&h2, &pb, &pb);
                    a->pos.x = pa.x;
                    a->pos.y = pa.y;
                    a->pos.z = pa.z;
                    b->pos.x = pb.x;
                    b->pos.y = pb.y;
                    b->pos.z = pb.z;
                }
            }
        }
    }
}

/* Member getters of the C++ original. Written out by hand they give the standalone code only. */
static inline u8 M761_ObstActive(M761OBST *o)
{
    return o->active;
}

static inline f32 M761_ObstScale(M761OBST *o)
{
    return o->scale;
}

static inline Vec M761_ObstPos(M761OBST *o)
{
    return o->pos;
}

static inline void M761_ObstSetPos(M761OBST *o, Vec *p)
{
    o->pos.x = p->x;
    o->pos.y = p->y;
    o->pos.z = p->z;
}

static inline f32 M761_VecMag(Vec *v)
{
    return PSVECMag(v);
}

static inline void M761_VecScale(Vec *v, f32 s)
{
    PSVECScale(v, v, s);
}

/* Resource singleton: raw instance pointer, then the typed view (see M761_World). */
static inline void *M761_ResInstance(void)
{
    return lbl_1_bss_10;
}

static inline M761RES *M761_Res(void)
{
    return (M761RES *)M761_ResInstance();
}

/* Vector element access: the storage reference, the element address, and the typed element address. */
static inline s32 **M761_IntVecData(M751INTVEC *v)
{
    return &v->data;
}

static inline s32 *M761_IntVecSlot(M751INTVEC *v, s32 i)
{
    return *M761_IntVecData(v) + i;
}

static inline M761OBST **M761_ObstSlot(M751INTVEC *v, s32 i)
{
    return (M761OBST **)M761_IntVecSlot(v, i);
}

/* Heading of a ground vector, in degrees. */
static inline f32 M761_VecYaw(Vec *v)
{
    return lbl_1_rodata_960 * atan2(v->x, v->z) / lbl_1_rodata_968;
}

/* Turn `from` a fifth of the way toward `to` (degrees, result in 0..360). */
static inline f32 M761_AngleApproach(f32 from, f32 to)
{
    f32 delta;
    f32 turn;

    delta = fmod(to - from, lbl_1_rodata_970);
    if (delta < lbl_1_rodata_918) {
        delta += lbl_1_rodata_978;
    }
    if (delta > lbl_1_rodata_97C) {
        delta -= lbl_1_rodata_978;
    }
    turn = fmod(from + lbl_1_rodata_980 * delta, lbl_1_rodata_970);
    if (turn < lbl_1_rodata_918) {
        turn += lbl_1_rodata_978;
    }
    return turn;
}

/* Push obstacle j out of every resource table circle. */
void fn_1_10B68(M761WORLD *thisP, s32 j)
{
    M761OBST *a;
    s32 i;
    M761RES *res;
    s32 n;

    res = M761_Res();
    n = fn_1_6CCC(res);
    a = *M761_ObstSlot(&thisP->objs, j);
    if (M761_ObstActive(a) != 0) {
        f32 ra = lbl_1_rodata_928 * M761_ObstScale(a);
        Vec pa = M761_ObstPos(a);

        for (i = 0; i < n; i++) {
            f32 rb = fn_1_6C90(res, i);
            Vec pb = fn_1_6C4C(res, i);
            Vec A;
            Vec B;
            Vec d;
            f32 dist;
            f32 lim;

            A = pa;
            B = pb;
            PSVECSubtract(&A, &B, &d);
            dist = M761_VecMag(&d);
            lim = ra + rb;
            if (M761_ISNAN(dist) || M761_ISINF(dist)) {
                continue;
            }
            if (dist >= lim) {
                continue;
            }
            M761_VecScale(&d, (lim - dist) / dist);
            PSVECAdd(&d, &pa, &pa);
            M761_ObstSetPos(a, &pa);
        }
    }
}

/* Test the player against every active obstacle; returns 1 when any pushed it. */
u8 fn_1_10E64(M761WORLD *thisP, M761PLAYER *pl)
{
    u8 hit;
    M761OBST *o;
    s32 i;
    M761OBST ***pd;
    M761OBST **p;
    M761OBST **p0;
    u8 act;

    hit = 0;
    for (i = 0; i < 20; i++) {
        pd = (M761OBST ***)&thisP->objs.data;
        p0 = *pd + i;
        p = p0;
        o = *p;
        act = o->active;
        if (act != 0) {
            if (fn_1_10EFC(thisP, o, pl)) {
                hit = 1;
            }
        }
    }
    return hit;
}

/* Push the player out of an obstacle's circle; returns 1 when it moved the player. */
u8 fn_1_10EFC(M761WORLD *world, M761OBST *ob, M761PLAYER *pl)
{
    Vec ppos;
    Vec opc;
    Vec d;
    Vec tmp;
    Vec op;
    Vec *pt;
    f32 dist;
    f32 lim;
    f32 r;
    f32 sc;
    f32 mag;

    sc = ob->scale;
    r = lbl_1_rodata_928 * (lbl_1_rodata_930 * sc);
    lim = lbl_1_rodata_934 + r;
    tmp = fn_1_FF64(pl);
    ppos = tmp;
    op = ob->pos;
    pt = &op;
    opc = *pt;
    opc.y = ppos.y;
    PSVECSubtract(&ppos, &opc, &d);
    mag = PSVECMag(&d);
    dist = mag;
    if (M761_ISNAN(dist) || M761_ISINF(dist)) {
        return 0;
    }
    if (dist >= lim) {
        return 0;
    }
    PSVECScale(&d, &d, (lim - dist) / dist);
    PSVECAdd(&d, &ppos, &ppos);
    fn_1_FF80(pl, &ppos);
    return 1;
}

/* Steering: nudge the position aside when it runs into an obstacle's lane; *hit = 1 when it did. */
Vec fn_1_1116C(M761WORLD *thisP, s32 side, Vec *pos, u8 *hit)
{
    Vec result;
    Vec adj;
    Vec op;
    Vec ot;
    s32 n;
    s32 i;
    M761OBST *o;
    M761OBST ***pd;
    M761OBST **pp;
    Vec *pt;
    M761OBST **p0;
    u8 act;
    f32 dz;
    f32 dx;

    result = *pos;
    *hit = 0;
    for (i = 0; i < 20; i++) {
        n = 0;
        adj.x = lbl_1_rodata_918;
        adj.y = lbl_1_rodata_918;
        adj.z = lbl_1_rodata_918;
        pd = (M761OBST ***)&thisP->objs.data;
        p0 = *pd + i;
        pp = p0;
        o = *pp;
        act = o->active;
        if (act != 0) {
            ot = o->pos;
            pt = &ot;
            op = *pt;
            dz = pos->z - (op.z - lbl_1_rodata_938);
            if (dz > lbl_1_rodata_918 && dz < lbl_1_rodata_93C) {
                adj.z = lbl_1_rodata_93C - dz;
                n++;
            }
            dx = (pos->x - op.x < lbl_1_rodata_918) ? -(pos->x - op.x) : (pos->x - op.x);
            if (dx < lbl_1_rodata_940 && n != 0) {
                if (pos->x < op.x) {
                    adj.x = -(lbl_1_rodata_940 - dx);
                } else {
                    adj.x = lbl_1_rodata_940 - dx;
                }
                n++;
            }
            if (n >= 2) {
                if (((result.x < lbl_1_rodata_918) ? -result.x : result.x) < lbl_1_rodata_944) {
                    adj.z = adj.z * lbl_1_rodata_948;
                }
                if (result.z > lbl_1_rodata_944) {
                    adj.z = lbl_1_rodata_918;
                }
                if (((result.x < lbl_1_rodata_918) ? -result.x : result.x) > lbl_1_rodata_94C) {
                    adj.x = adj.x - adj.x;
                }
                PSVECAdd(pos, &adj, &result);
                *hit = 1;
                return result;
            }
        }
    }
    return result;
}

/* Push a random point (rnd) away from every active obstacle and from the player position, within their radii. */
Vec fn_1_114DC(M761WORLD *thisP, Vec *rnd, Vec *pos)
{
    Vec p;
    Vec d;
    Vec op;
    Vec ot;
    s32 i;
    M761OBST *o;
    M761OBST ***pd;
    M761OBST **pp;
    Vec *pt;
    M761OBST **p0;
    u8 act;
    f32 dist;
    f32 lim;
    f32 mag;
    f32 mag2;

    p = *rnd;
    dist = lbl_1_rodata_918;
    lim = lbl_1_rodata_950;
    for (i = 0; i < 20; i++) {
        pd = (M761OBST ***)&thisP->objs.data;
        p0 = *pd + i;
        pp = p0;
        o = *pp;
        act = o->active;
        if (act != 0) {
            ot = o->pos;
            pt = &ot;
            op = *pt;
            p.y = op.y;
            PSVECSubtract(&p, &op, &d);
            mag = PSVECMag(&d);
            dist = mag;
            if (M761_ISNAN(dist)) {
                continue;
            }
            if (M761_ISINF(dist)) {
                continue;
            }
            if (dist >= lim) {
                continue;
            }
            PSVECScale(&d, &d, (lim - dist) / dist);
            PSVECAdd(&d, &p, &p);
        }
    }
    lim = lbl_1_rodata_944;
    p.y = pos->y;
    PSVECSubtract(&p, pos, &d);
    mag2 = PSVECMag(&d);
    dist = mag2;
    if (!M761_ISNAN(dist)) {
        if (!M761_ISINF(dist)) {
            if (dist < lim) {
                PSVECScale(&d, &d, (lim - dist) / dist);
                PSVECAdd(&d, &p, &p);
            }
        }
    }
    return p;
}

/* The spot just behind the nearest active obstacle (to the given position). */
Vec fn_1_1189C(M761WORLD *thisP, Vec *from)
{
    Vec d;
    Vec f;
    Vec p3;
    Vec r;
    Vec ot;
    Vec tmp;
    s32 i;
    M761OBST *o;
    s32 bi;
    M761OBST *o2;
    M761OBST ***pd;
    M761OBST **pp;
    Vec *pt;
    M761OBST ***pd2;
    M761OBST **q;
    Vec *pt2;
    M761OBST **p0;
    u8 act;
    M761OBST **q0;
    f32 dist;
    f32 best;
    f32 mag;

    best = lbl_1_rodata_954;
    bi = 0;
    f = *from;
    for (i = 0; i < 20; i++) {
        pd = (M761OBST ***)&thisP->objs.data;
        p0 = *pd + i;
        pp = p0;
        o = *pp;
        act = o->active;
        if (act != 0) {
            ot = o->pos;
            pt = &ot;
            p3 = *pt;
            if (p3.z > lbl_1_rodata_918) {
                continue;
            }
            p3.z = p3.z + lbl_1_rodata_90C;
            f.y = p3.y;
            PSVECSubtract(&f, &p3, &d);
            mag = PSVECMag(&d);
            dist = mag;
            if (M761_ISNAN(dist)) {
                continue;
            }
            if (M761_ISINF(dist)) {
                continue;
            }
            if (dist > best) {
                continue;
            }
            best = dist;
            bi = i;
        }
    }
    pd2 = (M761OBST ***)&thisP->objs.data;
    q0 = *pd2 + bi;
    q = q0;
    o2 = *q;
    tmp = o2->pos;
    pt2 = &tmp;
    r = *pt2;
    r.z = r.z + lbl_1_rodata_950;
    return r;
}

#pragma inline_max_size(200) /* keeps fn_1_1D04 out of line */
M761OBST *fn_1_11B78(M761OBST *thisP, M784MODELREC *tmpl, s32 idx, s32 type, s32 parity)
{
    s32 i;

    fn_1_22D68((M783OBJ *)thisP, 4);
    fn_1_286FC((M777MODEL2 *)thisP->mdl, (M777MODEL *)tmpl);
    thisP->obj.vtbl = (void **)lbl_1_data_5C0;
    thisP->mot = -1;
    thisP->idx = idx;
    thisP->active = 0;
    thisP->type = type;
    thisP->s74 = 0;
    thisP->parity = parity;
    thisP->b84 = 0;
    thisP->b85 = 0;
    fn_1_22098((M782BCAST *)&thisP->listener, 0);
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_518, thisP, 1, fn_1_13E8C);
    M761_LISTEN_INL(&thisP->listener, lbl_1_data_524, thisP, 5, fn_1_13E8C);
    thisP->pos.x = lbl_1_rodata_918;
    thisP->pos.y = lbl_1_rodata_918;
    thisP->pos.z = lbl_1_rodata_918;
    thisP->rot.x = lbl_1_rodata_918;
    thisP->rot.y = lbl_1_rodata_918;
    thisP->rot.z = lbl_1_rodata_918;
    thisP->v38.x = lbl_1_rodata_918;
    thisP->v38.y = lbl_1_rodata_918;
    thisP->v38.z = lbl_1_rodata_918;
    thisP->v44.x = lbl_1_rodata_918;
    thisP->v44.y = lbl_1_rodata_918;
    thisP->v44.z = lbl_1_rodata_918;
    thisP->scale = lbl_1_rodata_910;
    thisP->f88 = lbl_1_rodata_928 * thisP->scale;
    fn_1_26EE4((M784MODELREC *)thisP->mdl, 1);
    fn_1_27278((M784MODELREC *)thisP->mdl, 2);
    fn_1_27004((M784MODELREC *)thisP->mdl, &thisP->pos);
    fn_1_27094((M784MODELREC *)thisP->mdl, &thisP->rot);
    fn_1_272B0((M784MODELREC *)thisP->mdl, 1);
    fn_1_28890((M777MODEL2 *)thisP->mdl, (u32 *)lbl_1_rodata_8F4, 2);
    fn_1_12040((M751FISH *)thisP, 0x8B000F, 1);
    fn_1_27D98((M784MODELREC *)thisP->mdl, fn_1_2BBB4(lbl_1_rodata_958));
    thisP->f58 = lbl_1_rodata_918;
    thisP->f5c = (f32)thisP->idx;
    thisP->f60 = lbl_1_rodata_918;
    thisP->f78 = lbl_1_rodata_910;
    {
        M751FX *fx = OpNew(0x20);

        if (fx != 0) {
            fx = fn_1_1544(fx, 0);
        }
        thisP->fx = fx;
    }
    fn_1_1D04(thisP->fx, &thisP->pos);
    {
        M751SHADOW *sh = OpNew(0x2C);

        if (sh != 0) {
            sh = fn_1_5448(sh, 1, lbl_1_rodata_934, 0);
        }
        thisP->shadow = sh;
    }
    for (i = 0; i < 6; i++) {
        M751RIPPLE *rp = OpNew(0x44);

        if (rp != 0) {
            rp = (M751RIPPLE *)fn_1_3B38((M761EFF2 *)rp);
        }
        thisP->ring[i] = rp;
        fn_1_3D50(thisP->ring[i]);
    }
    thisP->sA4 = 0;
    thisP->fA8 = lbl_1_rodata_918;
    {
        M751FX *fx2 = OpNew(0x20);

        if (fx2 != 0) {
            fx2 = fn_1_1FA0(fx2);
        }
        thisP->fx2 = fx2;
    }
    fn_1_129D4(thisP, 0);
    M751_SET_CB(thisP->state, lbl_1_data_530);
    return thisP;
}
#pragma inline_max_size(512)

/* fn_1_12040 <- m751DLL:fn_1_11A40 (98%) */
/* Play a motion unless it is already playing. */
void fn_1_12040(M761OBST *thisP, u32 mot, u8 loop)
{
    if (thisP->mot != mot) {
        fn_1_28A48((M777MODEL2 *)thisP->mdl, mot, 8.0f, 0.0f, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

/* fn_1_120D4 <- m784DLL:fn_1_8724 (84%) */
/* Obstacle destructor (vtable 5C0): deletes the six ring objects, then the listener, model copy and base. */
#pragma cplusplus on
extern "C" M761OBST *fn_1_120D4(M761OBST *ob, s16 del)
{
    s32 i;

    if (ob != 0) {
        ob->obj.vtbl = (void **)lbl_1_data_5C0;
        for (i = 0; i < 6; i++) {
            M761VObj8 *o = (M761VObj8 *)ob->ring[i];

            if (o != 0) {
                o = o->vdtor(1);
            }
        }
        fn_1_2212C((M751LISTENER *)&ob->listener, -1);
        fn_1_28768((M777MODEL2 *)ob->mdl, 0);
        fn_1_22E44(ob, 0);
        if (del > 0) {
            OpDelete(ob);
        }
    }
    return ob;
}
#pragma cplusplus reset

/* Obstacle update (vtable 5C0): separate it from the others and the resources, face its motion, place model/shadow/effects. */
#pragma cplusplus on
extern "C" void fn_1_121A4(M761OBST *self)
{
    Vec look = self->pos;
    M761WORLD *world = M761_World();
    Vec d;
    Vec sp;
    Vec fxp;
    f32 fade;
    f32 shadowAlpha;

    fn_1_107DC(world, self->idx);
    if (__ptmf_test(&self->state)) {
        M751_PMF_CALL(self, self->state);
    }
    fn_1_10B68(world, self->idx);
    PSVECSubtract(&self->pos, &look, &d);
    self->rot.y = M761_AngleApproach(self->rot.y, M761_VecYaw(&d));
    fn_1_27004((M784MODELREC *)self->mdl, &self->pos);
    fn_1_27094((M784MODELREC *)self->mdl, &self->rot);
    fade = lbl_1_rodata_910 - self->pos.y / lbl_1_rodata_90C;
    if (fade < lbl_1_rodata_918) {
        fade = lbl_1_rodata_918;
    }
    if (fade > lbl_1_rodata_910) {
        fade = lbl_1_rodata_910;
    }
    shadowAlpha = lbl_1_rodata_910;
    if (self->active == 0) {
        fade = lbl_1_rodata_918;
        shadowAlpha = lbl_1_rodata_918;
    }
    sp = self->pos;
    if (self->pos.y <= lbl_1_rodata_984) {
        sp.y = self->pos.y - lbl_1_rodata_984;
        fn_1_564C((u8 *)self->shadow, 0);
        fn_1_27278((M784MODELREC *)self->mdl, 2);
    } else {
        sp.y = lbl_1_rodata_918;
        fn_1_564C((u8 *)self->shadow, 5);
        fn_1_27278((M784MODELREC *)self->mdl, 7);
    }
    fn_1_55F0((Vec *)self->shadow, &sp);
    fn_1_5644((M741EMITTER *)self->shadow, shadowAlpha);
    self->fA8 = self->fA8 + lbl_1_rodata_988;
    if (self->fA8 > lbl_1_rodata_990) {
        fn_1_3CAC((M751RIPPLE *)self->ring[self->sA4], &self->pos, &self->rot, fade);
        self->sA4++;
        self->sA4 = self->sA4 % 6;
        self->fA8 = lbl_1_rodata_918;
    }
    fxp = self->pos;
    fxp.x = fxp.x + lbl_1_rodata_90C * fn_1_2BBEC(lbl_1_rodata_994, lbl_1_rodata_998);
    fn_1_1C90((M751FX *)self->fx, &fxp, lbl_1_rodata_910);
    fn_1_1F0C((M741EMITTER *)self->fx, fade);
}
#pragma cplusplus reset

/* fn_1_12904 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_12904(void)
{
}

/* Keep the obstacle between the side walls and above the floor; returns 1 when it touched a wall. */
u8 fn_1_12908(M761OBST *thisP)
{
    u8 hit = 0;
    f32 half = lbl_1_rodata_99C * thisP->f88;

    if (thisP->pos.x < lbl_1_rodata_9A0 + half) {
        thisP->pos.x = lbl_1_rodata_9A8 + half;
        hit = 1;
    }
    if (thisP->pos.x > lbl_1_rodata_9B0 - half) {
        thisP->pos.x = lbl_1_rodata_9B0 - half;
        hit = 1;
    }
    if (thisP->pos.y < -thisP->f88) {
        thisP->pos.y = -thisP->f88;
    }
    return hit;
}

/* Choose the next obstacle behaviour (function-local table of four delegates) and respawn it at a random lane. */
void fn_1_129D4(M761OBST *thisP, s32 no)
{
    s32 r;
    f32 lane;

    if (!lbl_1_bss_60) {
        lbl_1_data_56C[0] = lbl_1_data_53C;
        lbl_1_data_56C[1] = lbl_1_data_548;
        lbl_1_data_56C[2] = lbl_1_data_554;
        lbl_1_data_56C[3] = lbl_1_data_560;
        lbl_1_bss_60 = 1;
    }
    thisP->stateNext = lbl_1_data_56C[no];
    switch (no) {
    case 0:
    case 1:
    case 2:
        break;
    }
    thisP->f60 = lbl_1_rodata_918;
    thisP->s80 = 0;
    if ((s32)RandNext() % 28 < 0) {
        r = -((s32)RandNext() % 28);
    } else {
        r = (s32)RandNext() % 28;
    }
    lane = (f32)(r - 14);
    M761_VecSet(&thisP->pos, 0.5f * (100.0f * lane), 0.0f, -2000.0f - 100.0f * fn_1_2BBB4(1.0f));
}

/* Sink toward the ground plane. */
void fn_1_12C68(M761OBST *thisP)
{
    if (thisP->pos.y < lbl_1_rodata_918) {
        thisP->pos.y = thisP->pos.y + lbl_1_rodata_9B8;
    } else {
        thisP->pos.y = lbl_1_rodata_918;
    }
}

/* Obstacle state: run the inner state, then stop and hide the obstacle once it is past z (the M761TIMED view is
 * M761OBST: t = pos.z, next = state, state = stateNext). */
#pragma cplusplus on
extern "C" void fn_1_12CB4(M761OBST *self)
{
    if (__ptmf_test(&self->stateNext)) {
        M751_PMF_CALL(self, self->stateNext);
    }
    if (!(self->pos.z < lbl_1_rodata_9C0)) {
        self->active = 0;
        fn_1_26EE4((M784MODELREC *)self->mdl, M751_ATTR_DISPOFF);
        M751_SET_CB(self->state, lbl_1_data_59C);
    }
}
#pragma cplusplus reset

/* Move forward by f78, sink, and keep inside the walls. */
void fn_1_12D60(M761OBST *thisP)
{
    thisP->pos.z = thisP->pos.z + lbl_1_rodata_9C4 * thisP->f78;
    fn_1_12C68(thisP);
    fn_1_12908(thisP);
}

/* Zig-zag behaviour: sway along x with a sine of the phase f60 while advancing in z. */
void fn_1_12E90(M761OBST *thisP)
{
    Vec prev = thisP->pos;
    f32 ang;

    thisP->f60 = thisP->f60 + lbl_1_rodata_9C8;
    if (thisP->f60 > lbl_1_rodata_910) {
        thisP->f60 = thisP->f60 - lbl_1_rodata_910;
    }
    ang = lbl_1_rodata_968 * (lbl_1_rodata_978 * thisP->f60) / lbl_1_rodata_960;
    thisP->pos.x = thisP->pos.x + thisP->f78 * (lbl_1_rodata_9D0 * sin(ang));
    thisP->pos.z = thisP->pos.z + lbl_1_rodata_9C4 * thisP->f78;
    if (fn_1_12908(thisP)) {
        thisP->f60 = thisP->f60 + lbl_1_rodata_9D8;
    }
    fn_1_12C68(thisP);
}

/* Chase behaviour: head for the opposite player's position unless it is behind or already finished. */
void fn_1_130DC(M761OBST *thisP)
{
    Vec pp;
    Vec prev;
    Vec d;
    Vec tmp;
    void *pl;
    void *rig;
    M751CAMRIG *c0;
    M751CAMRIG *c1;
    f32 dist;
    f32 step;
    f32 mag;

    prev = thisP->pos;
    c0 = lbl_1_bss_C;
    c1 = c0;
    rig = c1;
    pl = fn_1_90BC(rig, thisP->parity);
    if (fn_1_FFC0(pl) || thisP->b85 == 1) {
        thisP->type = 0;
    }
    tmp = fn_1_FF64(pl);
    pp.x = tmp.x;
    pp.y = tmp.y;
    pp.z = tmp.z;
    if (pp.z < lbl_1_rodata_984 + thisP->pos.z || fn_1_FFC0(pl)) {
        pp.x = thisP->pos.x;
        pp.y = thisP->pos.y;
        pp.z = thisP->pos.z;
        pp.z = lbl_1_rodata_9C0;
    }
    pp.y = prev.y = lbl_1_rodata_918;
    PSVECSubtract(&pp, &prev, &d);
    mag = PSVECMag(&d);
    dist = mag;
    if (M761_ISNAN(dist) || M761_ISINF(dist)) {
        d.x = lbl_1_rodata_918;
        d.y = lbl_1_rodata_918;
        d.z = lbl_1_rodata_910;
    }
    PSVECNormalize(&d, &d);
    step = lbl_1_rodata_9DC * (lbl_1_rodata_9C4 * thisP->f78);
    PSVECScale(&d, &d, step);
    PSVECAdd(&thisP->pos, &d, &thisP->pos);
    fn_1_12908(thisP);
    fn_1_12C68(thisP);
}

#pragma inline_max_size(200) /* keeps fn_1_2570 out of line */
/* Hopping behaviour: phase 0 waits, phase 1 is a ballistic jump with a splash effect when it dips below the ground. */
void fn_1_134B8(M761OBST *thisP)
{
    f32 vy0;

    switch (thisP->s80) {
    case 0:
        fn_1_12C68(thisP);
        thisP->f60 = thisP->f60 + lbl_1_rodata_988;
        if (thisP->f60 < lbl_1_rodata_910) {
            break;
        }
        thisP->s80++;
    case 1:
        vy0 = thisP->v44.y;
        thisP->v44.y = thisP->v44.y - lbl_1_rodata_9E0;
        vy0 = lbl_1_rodata_914 * (thisP->v44.y + vy0);
        thisP->pos.y = thisP->pos.y + vy0;
        if (thisP->v44.y > lbl_1_rodata_918) {
            thisP->v38.x = lbl_1_rodata_9E4;
        } else {
            thisP->v38.x = lbl_1_rodata_958;
        }
        if (thisP->b84 == 0 && thisP->pos.y < lbl_1_rodata_918) {
            fn_1_2570(thisP->fx2, &thisP->pos, thisP->scale);
            thisP->b84 = 1;
        }
        if (thisP->pos.y > -thisP->f88) {
            break;
        }
        thisP->v38.x = lbl_1_rodata_918;
        thisP->b84 = 0;
        thisP->v44.y = lbl_1_rodata_9E8[0] * thisP->f78;
        thisP->f60 = lbl_1_rodata_918;
        thisP->s80 = 0;
        break;
    }
    thisP->rot.x = thisP->rot.x + lbl_1_rodata_980 * (thisP->v38.x - thisP->rot.x);
    thisP->pos.z = thisP->pos.z + lbl_1_rodata_9C4 * thisP->f78;
    fn_1_12908(thisP);
}
#pragma inline_max_size(512)

/* Respawn wait: when the timer runs out show the obstacle again at a random lane and go to the active behaviour. */
void fn_1_137AC(M761OBST *thisP)
{
    s32 no;

    thisP->f58 = thisP->f58 + lbl_1_rodata_988;
    if (!(thisP->f58 < thisP->f5c)) {
        thisP->f58 = lbl_1_rodata_918;
        thisP->f5c = lbl_1_rodata_910 + fn_1_2BBB4(lbl_1_rodata_99C);
        thisP->active = 1;
        fn_1_26F1C((M784MODELREC *)thisP->mdl, 1);
        thisP->s74++;
        no = 0;
        if (thisP->s74 > 1) {
            no = thisP->type;
        }
        fn_1_129D4(thisP, no);
        fn_1_5644((M741EMITTER *)thisP->shadow, lbl_1_rodata_910);
        M751_SET_CB(thisP->state, lbl_1_data_5A8);
    }
}

/* fn_1_13B2C <- m784DLL:fn_1_AD80 (100%) */
void fn_1_13B2C(struct M784Ctrl_s *thisP)
{
    M751DELEGATE cbTmp = lbl_1_data_5B4;
    ((M761OBST *)thisP)->state = cbTmp; /* the object is an obstacle */
}

/* Event 5: reset the obstacle to a random new size at the origin of its lane. */
#pragma dont_inline on
void fn_1_13B70(M761OBST *thisP)
{
    f32 f31;
    s32 i;

    thisP->type = 0;
    thisP->pos.y = lbl_1_rodata_918;
    thisP->rot.x = lbl_1_rodata_918;
    thisP->rot.y = lbl_1_rodata_918;
    thisP->rot.z = lbl_1_rodata_918;
    f31 = lbl_1_rodata_910 + fn_1_2BBB4(lbl_1_rodata_914);
    fn_1_56DC((M741EMITTER *)thisP->shadow, lbl_1_rodata_934 * f31);
    for (i = 0; i < 6; i++) {
        fn_1_3D48(thisP->ring[i], lbl_1_rodata_928 * f31);
    }
    fn_1_271F8((M784MODELREC *)thisP->mdl, f31);
    thisP->b85 = 1;
}
#pragma dont_inline reset

/* Place an obstacle: position, rotation, scale and the derived size/speed, then resize its effects. */
#pragma dont_inline on
void fn_1_13C78(M761OBST *thisP, Vec *p, Vec *r, f32 scale)
{
    s32 i;

    thisP->pos.x = p->x;
    thisP->pos.y = p->y;
    thisP->pos.z = p->z;
    thisP->rot.x = r->x;
    thisP->rot.y = r->y;
    thisP->rot.z = r->z;
    thisP->scale = scale;
    thisP->f88 = lbl_1_rodata_928 * thisP->scale;
    thisP->f78 = lbl_1_rodata_910 / (lbl_1_rodata_914 * scale);
    if (thisP->f78 > lbl_1_rodata_910) {
        thisP->f78 = lbl_1_rodata_910;
    }
    fn_1_271F8((M784MODELREC *)thisP->mdl, scale);
    fn_1_56DC((M741EMITTER *)thisP->shadow, lbl_1_rodata_934 * scale);
    for (i = 0; i < 6; i++) {
        fn_1_3D48(thisP->ring[i], lbl_1_rodata_928 * scale);
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_13DC4 <- m783DLL:fn_1_1EB0 (100%) */
void *fn_1_13DC4(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = &lbl_1_data_618;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_13E30 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_13E30(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_8 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_13E8C <- m782DLL:fn_1_89D0 (100%) */
/* Functor template for the player handlers (vtbl data_3F0, base data_A0). */
void fn_1_13E8C(M782BCAST *b, M782BOUND *bound, s32 key)
{
    M782FUNCTOR *p = OpNew(0x14);

    if (p != 0) {
        M782FUNCTOR *f = p;
        M782FUNCTOR *t;

        f->vtbl = &lbl_1_data_94;
        f->vtbl = &lbl_1_data_618;
        f->bound.mfn = bound->mfn;
        f->bound.obj = bound->obj;
        t = f;
        p = t;
    }
    fn_1_2226C(b, p, key);
}

/* fn_1_13F3C <- m782DLL:fn_1_8AEC (100%) */
void fn_1_13F3C(register M782FUNCTOR *fp, register void *ap)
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

/* fn_1_13F88 <- m783DLL:fn_1_E4AC (100%) */
/* Player order by group: ids sorted by (group << 16 | id), keeps the low 3 bits (the ids). */
void fn_1_13F88(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1438C(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* fn_1_1403C <- m783DLL:fn_1_E560 (100%) */
/* Same for the 4 players, keeps the first 2. */
void fn_1_1403C(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1438C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

/* fn_1_14118 <- m783DLL:fn_1_E718 (100%) */
void fn_1_14118(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1438C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* fn_1_141F4 <- m783DLL:fn_1_E718 (100%) */
void fn_1_141F4(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1438C(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* fn_1_142D0 <- m783DLL:fn_1_E7F4 (100%) */
/* Sorts the 8 board slots by group (slot | grp << 16), then keeps only the slot numbers. */
void fn_1_142D0(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_1438C(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

#pragma cplusplus on
/* Range of the pivot jitter: a C++ const, so it folds to a converted constant (cost 1, not 0). */
static const s32 M751_SORT_JITTER = 5;

/* std::sort<int *> (MSL): quicksort with a pseudo random median-of-three pivot, selection sort below 21. */
void fn_1_1438C(s32 *first, s32 *last)
{
    M751PIVOTPRED pred1;
    M751PIVOTPRED pred3;
    M751PIVOTPRED pred2;
    u8 lessA; /* MATCH HACK */
    u8 lessB;
    s32 *m;
    s32 *c;
    s32 n;
    M751PIVOTPRED *p3a;
    s32 *b;
    s32 tmp;
    M751PIVOTPRED *pp;
    M751PIVOTPRED *p3b;
    M751PIVOTPRED *p3c;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_14DF4(first, last);
            break;
        }
        if (!lbl_1_bss_6C) {
            lbl_1_bss_68 = -4;
            lbl_1_bss_6C = 1;
        }
        m = first + (n / 4 + lbl_1_bss_68 % M751_SORT_JITTER);
        if (++lbl_1_bss_68 >= 5) {
            lbl_1_bss_68 = -4;
        }
        b = first + (n * 3 / 4 + lbl_1_bss_68 % M751_SORT_JITTER);
        if (++lbl_1_bss_68 >= 5) {
            lbl_1_bss_68 = -4;
        }
        c = last - 1;
        fn_1_145F0(m, b, c);
        pred1.less = lessA;
        pred1.pivot = c;
        pp = &pred1;
        m = fn_1_146E0(first, c, pp);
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
            m = fn_1_14A0C(m, last, p3c);
            first = m;
        } else if (m - first < last - m) {
            fn_1_1438C(first, m);
            first = m;
        } else {
            fn_1_1438C(m, last);
            last = m;
        }
    }
}
#pragma cplusplus reset

/* fn_1_145F0 <- m783DLL:fn_1_EB14 (100%) */
/* Median of three: orders a, b, c around the pivot c. */
void fn_1_145F0(s32 *a, s32 *b, s32 *c)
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
static u8 M751_Lt0(s32 *a, s32 *b)
{
    return (bool)(*a < *b); // MATCH HACK
}

static u8 M751_Lt1(M751PIVOTPRED *c, s32 *a)
{
    return M751_Lt0(a, c->pivot);
}
#pragma cplusplus reset

static u8 M751_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M751_Gt1(M751PIVOTPRED *c, s32 *a)
{
    return M751_Gt0(c->pivot, a);
}

/* Empty comparator functor (std::less<int>), passed by value. */
#pragma cplusplus on
typedef struct M751Less_s {
    M751Less_s() { }
} M751LESS;
#pragma cplusplus reset

/* std::swap<int> and std::iter_swap. */
static void M751_IntSwap(s32 *a, s32 *b)
{
    s32 tmp = *a;

    *a = *b;
    *b = tmp;
}

static void M751_IterSwap(s32 *a, s32 *b)
{
    M751_IntSwap(a, b);
}

/* Unguarded partition loop: first..last hold a value on each side of the pivot. */
static s32 *M751_PartLt(s32 *first, s32 *last, M751PIVOTPRED *cmp, M751LESS lt)
{
    s32 *i;
    s32 *j;

    for (;;) {
        while (M751_Lt1(cmp, first)) {
            first++;
        }
        while (!M751_Lt1(cmp, --last)) {
        }
        if (first < last) {
            M751_IterSwap(first, last);
            first++;
        } else {
            return first;
        }
    }
}

/* Partition with the predicate x < *piv. */
#pragma cplusplus on
s32 *fn_1_146E0(s32 *first, s32 *last, M751PIVOTPRED *cmp)
{
    u8 a;
    bool b;

    if (first == last) {
        return first;
    }
    a = M751_Lt1(cmp, first);
    b = !M751_Lt1(cmp, --last);
    if (a && b) {
        return M751_PartLt(++first, last, cmp, M751LESS());
    } else if (b) {
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                break;
            }
        } while (!(M751_Lt1(cmp, last)));
        if (first == last) {
            return first;
        }
    } else if (a) {
        last++;
        first++;
        while (first != last && M751_Lt1(cmp, first)) {
            first++;
        }
        if (first == last) {
            return first;
        }
        last--;
    }
    M751_IterSwap(first, last);
    {
        return M751_PartLt(++first, last, cmp, M751LESS());
    }
}
#pragma cplusplus reset

/* !(*piv < x): the predicate of the second partition. */
static u8 M751_Ge1(M751PIVOTPRED *c, s32 *x)
{
    return !M751_Gt1(c, x);
}

/* Unguarded partition loop for M751_Ge1. */
static s32 *M751_PartGe(s32 *first, s32 *last, M751PIVOTPRED *cmp, M751LESS lt)
{
    for (;;) {
        while (M751_Ge1(cmp, first)) {
            first++;
        }
        while (!M751_Ge1(cmp, --last)) {
        }
        if (first < last) {
            M751_IterSwap(first, last);
            first++;
        } else {
            return first;
        }
    }
}

/* std::partition with !(*pivot < x): moves the values equal to the pivot to the front. */
#pragma cplusplus on
s32 *fn_1_14A0C(s32 *first, s32 *last, M751PIVOTPRED *cmp)
{
    u8 a;
    bool b;

    if (first == last) {
        return first;
    }
    a = M751_Ge1(cmp, first);
    b = !M751_Ge1(cmp, --last);
    if (a && b) {
        return M751_PartGe(++first, last, cmp, M751LESS());
    } else if (b) {
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                break;
            }
        } while (!M751_Ge1(cmp, last));
        if (first == last) {
            return first;
        }
    } else if (a) {
        last++;
        first++;
        while (first != last && M751_Ge1(cmp, first)) {
            first++;
        }
        if (first == last) {
            return first;
        }
        last--;
    }
    M751_IterSwap(first, last);
    {
        return M751_PartGe(++first, last, cmp, M751LESS());
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_14DF4 <- m783DLL:fn_1_F318 (100%) */
/* Selection sort. */
void fn_1_14DF4(s32 *first, s32 *last)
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
/* fn_1_14E94 <- m784DLL:fn_1_BC50 (100%) */
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_14E94(u16 mask)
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

/* fn_1_14EF8 <- m784DLL:fn_1_BCB4 (100%) */
M784SNDVIEW *fn_1_14EF8(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_628;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_628;
}

/* fn_1_14F5C <- m784DLL:fn_1_BD18 (100%) */
/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_14F5C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(lbl_1_rodata_A00 * (cam->fov / 2));
    h = t * fabs(tmp.z);
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}

/* fn_1_150B0 <- m784DLL:fn_1_BE6C (100%) */
/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_150B0(f32 dist)
{
    M784RANGE *r = &lbl_1_data_6E8;
    f32 t;
    s32 v;

    if (dist < r->near) {
        dist = r->near;
    }
    if (dist > r->far) {
        dist = r->far;
    }
    t = lbl_1_rodata_A08 - (dist - r->near) / (r->far - r->near);
    t = t * t;
    v = (s32)((f32)r->lo + t * (f32)(r->hi - r->lo));
    return v;
}

/* fn_1_151A4 <- m784DLL:fn_1_BF60 (100%) */
/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_151A4(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

/* fn_1_15294 <- m784DLL:fn_1_C050 (100%) */
s32 fn_1_15294(s32 id)
{
    return HuAudFXPlay(id);
}

/* fn_1_152BC <- m784DLL:fn_1_C078 (100%) */
void fn_1_152BC(s32 id)
{
    HuAudFXStop(id);
}

/* fn_1_152E4 <- m784DLL:fn_1_C0A0 (100%) */
/* Sets the distance range table (data_710). */
void fn_1_152E4(s32 lo, s32 hi, f32 far, f32 near)
{
    M784RANGE *r = &lbl_1_data_6E8;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

#pragma dont_inline reset
/* fn_1_15310 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_15310(void)
{
}

#pragma dont_inline off
/* fn_1_15314 <- m784DLL:fn_1_C0D0 (100%) */
/* Sets the view entries of every camera bit in mask. */
void fn_1_15314(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M784SNDVIEW *v;
    s32 i;

    v = lbl_1_data_628;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* fn_1_15374 <- m784DLL:fn_1_C130 (100%) */
/* View layouts by player count / split mode. */
void fn_1_15374(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_15314(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_15314(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_15314(1, 0x30, 0x40, 0.59999996f);
        fn_1_15314(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_15314(5, 0x30, 0x40, 1.2f);
        fn_1_15314(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_15314(1, 0x30, 0x38, 0.29999998f);
        fn_1_15314(2, 0x38, 0x40, 0.29999998f);
        fn_1_15314(4, 0x40, 0x48, 0.29999998f);
        fn_1_15314(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* fn_1_1579C <- m784DLL:fn_1_C558 (100%) */
/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_1579C(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_14E94(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_150B0(PSVECMag(&d));
}

/* fn_1_15920 <- m784DLL:fn_1_C6DC (100%) */
s16 fn_1_15920(u16 mask, Vec *pos)
{
    M784SNDVIEW *view = fn_1_14EF8(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_14E94(mask), view);
    return fn_1_151A4(&out.x, (s32 *)view);
}

/* fn_1_15BB8 <- m784DLL:fn_1_C974 (97%) */
/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_15BB8(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_14EF8(mask);
    dist = M784_Proj(pos, &out, fn_1_14E94(mask), view);
    *vol = (s16)fn_1_150B0(dist);
    *pan = fn_1_151A4(&out.x, (s32 *)view);
}

/* fn_1_15F98 <- m784DLL:fn_1_CD54 (92%) */
void fn_1_15F98(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_15920(mask, pos));
}

/* fn_1_16258 <- m784DLL:fn_1_D014 (92%) */
void fn_1_16258(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_15920(mask, pos), delay);
}

/* MATCH HACK */
static s16 M761_SndVol(f32 dist)
{
    M784RANGE *r = &lbl_1_data_6E8;
    f32 t;
    s16 v;

    if (dist < r->near) {
        dist = r->near;
    }
    if (dist > r->far) {
        dist = r->far;
    }
    t = lbl_1_rodata_A08 - (dist - r->near) / (r->far - r->near);
    t = t * t;
    v = (s16)((f32)r->lo + t * (f32)(r->hi - r->lo));
    return v;
}

/* MATCH HACK */
static void M761_SndVolPan(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_14EF8(mask);
    dist = M784_Proj(pos, &out, fn_1_14E94(mask), view);
    *vol = M761_SndVol(dist);
    *pan = fn_1_151A4(&out.x, (s32 *)view);
}

/* fn_1_16520 <- m751DLL:fn_1_16E0C */
s32 fn_1_16520(u16 mask, s32 id, Vec *pos)
{
    s32 vol;
    s32 pan;

    M761_SndVolPan(mask, pos, &vol, &pan);
    return HuAudFXPlayVolPan(id, vol, pan);
}

/* fn_1_16918 <- m784DLL:fn_1_D6D4 (97%) */
void fn_1_16918(u16 mask, s32 id, Vec *pos, u16 delay)
{
    s32 vol;
    s32 pan;

    M761_SndVolPan(mask, pos, &vol, &pan);
    HuAudFXPlayDelayVolPan(id, vol, pan, delay);
}

/* fn_1_16D18 <- m784DLL:fn_1_DAD4 (92%) */
s16 fn_1_16D18(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_15920(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

/* fn_1_16FE8 <- m784DLL:fn_1_CD54 (92%) */
void fn_1_16FE8(u16 mask, s32 id, Vec *pos)
{
    CharModelVoicePanSet(id, fn_1_15920(mask, pos));
}

/* fn_1_172A8 <- m784DLL:fn_1_E064 (100%) */
s32 fn_1_172A8(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_14E94(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_150B0(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

/* fn_1_17448 <- m784DLL:fn_1_E204 (99%) */
void fn_1_17448(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_14E94(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_150B0(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* MATCH HACK */
static void M761_VoiceVolSet(s32 charNo, s16 vol)
{
    CharModelVoiceVolSet(charNo, vol);
}

static void M761_VoiceVol(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_14E94(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    M761_VoiceVolSet(charNo, M761_SndVol(PSVECMag(&d)));
}

/* fn_1_175E0 <- m751DLL:fn_1_17ECC */
/* Pan and volume of a character voice at a position. */
void fn_1_175E0(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_15920(mask, pos));
    M761_VoiceVol(mask, charNo, pos);
}

#pragma dont_inline on
/* fn_1_17A2C <- m784DLL:fn_1_E7E8 (100%) */
s32 fn_1_17A2C(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

/* fn_1_17A64 <- m784DLL:fn_1_FCB0 (98%) */
void fn_1_17A64(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *m;

    m = lbl_1_bss_70;
    if (m == 0) {
        u8 cmp[2];

        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_70 = self;
            base = self;
            fn_1_18810(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
/* fn_1_17AE4 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_17AE4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_183A4(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_17B68 <- m784DLL:fn_1_FD30 (100%) */
void fn_1_17B68(void)
{
    SPRCACHE *t = lbl_1_bss_70;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_183A4(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_70 = NULL;
        }
        OpDelete(m);
    }
}

/* fn_1_17C04 <- m784DLL:fn_1_FBF0 (99%) */
/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_17C04(s32 id)
{
    SPRNODE *e;
    SPRCACHE *a = lbl_1_bss_70;
    SPRCACHE *b = a;
    SPRCACHE *m = b;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    ANIMDATA *anim;
    SPRPAIR *pp;

    fn_1_18298(&it.n, m, &id);
    cur = it;
    e = (SPRNODE *)SprRoot(m);
    end.n = e;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        return pp->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    {
        ANIMDATA **vp = (ANIMDATA **)&fn_1_18170(m, &id)->val;

        *vp = anim;
    }
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
/* fn_1_17CC4 <- m784DLL:fn_1_FCB0 (98%) */
void fn_1_17CC4(void)
{
    u8 cmp[2];
    SPRCACHE *self;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *n;
    SPRCACHE *m;

    m = lbl_1_bss_70;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_70 = self;
            base = self;
            fn_1_18810(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
/* fn_1_17D44 <- m784DLL:fn_1_FD30 (100%) */
void fn_1_17D44(void)
{
    SPRCACHE *t = lbl_1_bss_70;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_183A4(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_70 = NULL;
        }
        OpDelete(m);
    }
}

/* fn_1_17DE0 <- m784DLL:fn_1_FDCC (97%) */
void fn_1_17DE0(s32 *ids, s32 volatile count)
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
        a = lbl_1_bss_70;
        b = a;
        m = b;
        m2 = m;
        fn_1_18298(&it.n, m2, &k);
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
            vp = (ANIMDATA **)&fn_1_18170(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

/* fn_1_17ED0 <- m784DLL:fn_1_FEBC (97%) */
ANIMDATA *fn_1_17ED0(s32 id)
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
        SPRCACHE *a = lbl_1_bss_70;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_18298(&it.n, m2, &k);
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
            ANIMDATA **vp = (ANIMDATA **)&fn_1_18170(m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

/* fn_1_17FAC <- m784DLL:fn_1_FF98 (98%) */
void fn_1_17FAC(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT)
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
    a = lbl_1_bss_70;
    b = a;
    m = b;
    m2 = m;
    fn_1_18298(&it.n, m2, &k);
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
        vp = &fn_1_18170(m3, &k)->val;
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

/* fn_1_180F4 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_180F4(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_183A4(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_18170 <- m782DLL:fn_1_1A190 (89%) */
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
static RPAIR *RPairInit(RPAIR *p, s32 *k, void **v)
{
    p->key = *k;
    p->val = *v;
    return p;
}

RPAIR *fn_1_18170(RMAP *m, s32 *key)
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
        return &fn_1_18850(m, parent, left, upd, RPairInit(&pair, key, (void **)&nv))->pair;
    }
    return &pred->pair;
}

/* fn_1_18298 <- m781DLL:fn_1_104D4 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_18298 {
extern "C" __iterator fn_1_18298(__int_map *self, const s32 &key)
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
/* fn_1_183A4 <- m784DLL:fn_1_17944 (98%) */
void fn_1_183A4(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_183A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_183A4(s, (c)->right);      }      fn_1_19014(fn_1_1880C(s), &(c)->key);      fn_1_18FEC(fn_1_18804((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_183A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_183A4(s, (c)->right);      }      fn_1_19014(fn_1_1880C(s), &(c)->key);      fn_1_18FEC(fn_1_18804((void *)((FNSET *)s)), (c), 1);      }      fn_1_1880C(s);      fn_1_18804((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_183A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_183A4(s, (c)->right);      }      fn_1_19014(fn_1_1880C(s), &(c)->key);      fn_1_18FEC(fn_1_18804((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_183A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_183A4(s, (c)->right);      }      fn_1_19014(fn_1_1880C(s), &(c)->key);      fn_1_18FEC(fn_1_18804((void *)((FNSET *)s)), (c), 1);      }      fn_1_1880C(s);      fn_1_18804((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_18FE8(s);      fn_1_18FE4(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_183A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_183A4(s, (c)->right);      }      fn_1_19014(fn_1_1880C(s), &(c)->key);      fn_1_18FEC(fn_1_18804((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_183A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_183A4(s, (c)->right);      }      fn_1_19014(fn_1_1880C(s), &(c)->key);      fn_1_18FEC(fn_1_18804((void *)((FNSET *)s)), (c), 1);      }      fn_1_1880C(s);      fn_1_18804((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_183A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_183A4(s, (c)->right);      }      fn_1_19014(fn_1_1880C(s), &(c)->key);      fn_1_18FEC(fn_1_18804((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_183A4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_183A4(s, (c)->right);      }      fn_1_19014(fn_1_1880C(s), &(c)->key);      fn_1_18FEC(fn_1_18804((void *)((FNSET *)s)), (c), 1);      }      fn_1_1880C(s);      fn_1_18804((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_18FE8(s);      fn_1_18FE4(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* fn_1_18804 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_18804(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_1880C <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_1880C(void *p)
{
    return p;
}

/* fn_1_18810 <- m784DLL:fn_1_107FC (100%) */
void fn_1_18810(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

/* fn_1_18850 <- m737DLL:fn_1_23D98 (99%) */
SPRNODE *fn_1_18850(SPRCACHE *m, SPRNODE *parent, volatile u8 left, volatile u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    SPRCACHE *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_6F8);
        fn_800F6464();
    }
    {
        SPRNODE **ra = &m->root;
        SPRNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_713);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;
        SPRPAIR *d = dst;

        if (d != 0) {
            SPRPAIR *d2 = d;
            SPRPAIR *volatile r1;
            SPRPAIR *volatile r2;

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
        SPRNODE **volatile rp = &m->root;
        SPRNODE **r = rp;

        fn_1_189B8(n3, *r);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

#pragma dont_inline off
/* parent() through the packed word, and is_red() with its result local: the forms the insert
 * fixup uses. */
static SPRNODE *SprWordPtr(u32 *p)
{
    return (SPRNODE *)(*p & ~1);
}

static SPRNODE *SprParent2(u32 *p)
{
    return SprWordPtr(p);
}

/* set_red(): the parameter is read twice, so its temp ranks with the named node locals. */
static void SprSetRed(SPRNODE *n)
{
    n->parent = n->parent | 1;
}

static void SprSetBlack(SPRNODE *n)
{
    n->parent = n->parent & ~1;
}

/* is_red() on a node variable. */
static u8 SprIsRedNode(SPRNODE *n)
{
    return (u8)(SprIsRed(n) & 0xFF);
}

/* is_red() of an expression (the loop test). */
static u8 SprIsRedOf(SPRNODE *n)
{
    return SprIsRedNode(n);
}

/* fn_1_189B8 <- m751DLL:fn_1_192A4 */
void fn_1_189B8(SPRNODE *x, SPRNODE *root)
{
    x->parent |= 1;
    while (x != root && SprIsRedOf(SprParentOf(x)) == 1) {
        if (SprParentOf(x) == SprParent2(&SprParentOf(x)->parent)->left) {
            SPRNODE *u = SprParent2(&SprParentOf(x)->parent)->right;

            if (u != 0 && SprIsRedNode(u) == 1) {
                SprSetBlack(SprParentOf(x));
                u->parent &= ~1;
                x = SprParent2(&SprParentOf(x)->parent);
                x->parent |= 1;
            } else {
                if (x == SprParentOf(x)->right) {
                    x = SprParentOf(x);
                    fn_1_18EC0(x, &root);
                }
                SprSetBlack(SprParentOf(x));
                SprSetRed(SprParent2(&SprParentOf(x)->parent));
                fn_1_18DF8(SprParent2(&SprParentOf(x)->parent), &root);
            }
        } else {
            SPRNODE *u = SprParent2(&SprParentOf(x)->parent)->left;

            if (u != 0 && SprIsRedNode(u) == 1) {
                SprSetBlack(SprParentOf(x));
                u->parent &= ~1;
                x = SprParent2(&SprParentOf(x)->parent);
                x->parent |= 1;
            } else {
                if (x == SprParentOf(x)->left) {
                    x = SprParentOf(x);
                    fn_1_18DF8(x, &root);
                }
                SprSetBlack(SprParentOf(x));
                SprSetRed(SprParent2(&SprParentOf(x)->parent));
                fn_1_18EC0(SprParent2(&SprParentOf(x)->parent), &root);
            }
        }
    }
    {
        SPRNODE *r = root;

        r->parent &= ~1;
    }
}

/* fn_1_18DF8 <- m784DLL:fn_1_10DE4 (100%) */
/* Right rotation: the left child moves up. */
void fn_1_18DF8(SPRNODE *x, SPRNODE **root)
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

/* fn_1_18EC0 <- m784DLL:fn_1_10EAC (100%) */
/* Left rotation: the right child moves up. */
void fn_1_18EC0(SPRNODE *x, SPRNODE **root)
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
/* fn_1_18F88 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_18F88(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_70 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_18FE4 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_18FE4(void *p)
{
}

/* fn_1_18FE8 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_18FE8(void *p)
{
}

/* fn_1_18FEC <- m784DLL:fn_1_19BFC (100%) */
void fn_1_18FEC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_19014 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_19014(void *alloc, void *p)
{
}

/* fn_1_19018 <- m784DLL:fn_1_11004 (100%) */
/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_19018(s32 size)
{
    void *p;

    switch (lbl_1_rodata_A70) {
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

/* fn_1_1909C <- m784DLL:fn_1_11088 (100%) */
/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_1909C(void)
{
    if (lbl_1_bss_78 == 0) {
        s32 size = lbl_1_rodata_528;
        void *mem;

        switch (lbl_1_rodata_A70) {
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
            lbl_1_bss_78 = fn_1_1950C(m2, size);
        }
    }
}

#pragma optimization_level 4
/* __ptmf_test <- m751DLL:fn_1_19A54 (100%) */
/* __ptmf_test: nonzero if the pointer to member is set. */
asm s32 __ptmf_test(M751DELEGATE *m)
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

/* fn_1_19198 <- m751DLL:fn_1_19A84 (100%) */
/* __ptmf_cmpr: nonzero if the two pointers to member differ. */
asm s32 fn_1_19198(M751DELEGATE *a, M751DELEGATE *b)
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

#pragma optimization_level reset
/* fn_1_191D4 <- m784DLL:fn_1_111F4 (100%) */
asm void fn_1_191D4(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt skip
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
skip:
    mtctr r12
    bctr
}

/* fn_1_19208 <- m784DLL:fn_1_111F4 (100%) */
asm void fn_1_19208(void)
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

/* __ptmf_scall <- m784DLL:fn_1_11250 (100%) */
asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt skip
    lwzx r12, r3, r12
    lwzx r12, r12, r11
skip:
    mtctr r12
    bctr
}

/* fn_1_19264 <- m784DLL:fn_1_11250 (100%) */
asm void fn_1_19264(void)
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

/* fn_1_1928C <- m784DLL:fn_1_11278 (100%) */
/* Binds a ptmf to an object adjustment. */
M784DELEGATE *fn_1_1928C(s32 adj, M784DELEGATE *src, M784DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* OpNew <- m784DLL:OpNew (100%) */
/* ---- operator new / delete on the free-list heap ---- */

void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_78 == 0) {
        fn_1_1909C();
    }
    p = fn_1_196FC(lbl_1_bss_78, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_730, lbl_1_data_73C, 0x20);
    return p;
}

/* fn_1_19330 <- m784DLL:fn_1_1131C (100%) */
void *fn_1_19330(u32 size)
{
    void *p;

    if (lbl_1_bss_78 == 0) {
        fn_1_1909C();
    }
    p = fn_1_196FC(lbl_1_bss_78, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_730, lbl_1_data_73C, 0x20);
    return p;
}

/* OpDelete <- m784DLL:OpDelete (100%) */
void OpDelete(void *ptr)
{
    lbl_1_bss_78 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_744, lbl_1_data_73C, 0x26);
    fn_1_1955C(lbl_1_bss_78, ptr);
}

/* fn_1_19414 <- m784DLL:fn_1_11400 (100%) */
void fn_1_19414(void *ptr)
{
    lbl_1_bss_78 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_744, lbl_1_data_73C, 0x26);
    fn_1_1955C(lbl_1_bss_78, ptr);
}

/* fn_1_19478 <- m784DLL:fn_1_11464 (100%) */
/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_19478(OPHEAP *h, HEAPBLK *blk, s32 size)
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

/* fn_1_1950C <- m783DLL:fn_1_14CE8 (100%) */
OPHEAP *fn_1_1950C(void *volatile mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_19684(h, (u8 *)h + 0xC, size);
    return h;
}

/* fn_1_1955C <- m783DLL:fn_1_14D38 (100%) */
void fn_1_1955C(OPHEAP *h, void *p)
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
        fn_1_19640(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_19640(h, blk);
    }
}

/* fn_1_19640 <- m784DLL:fn_1_1162C (100%) */
/* Unlinks a block from the free list. */
void fn_1_19640(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

/* fn_1_19684 <- m784DLL:fn_1_11670 (100%) */
void fn_1_19684(OPHEAP *h, void *base0, s32 size)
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

/* fn_1_196FC <- m781DLL:fn_1_113F0 (100%) */
void *fn_1_196FC(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_19478(h, fn_1_19764(h, n), n);
}

/* fn_1_19764 <- m784DLL:fn_1_11750 (100%) */
/* First fit search of the free list. */
HEAPBLK *fn_1_19764(OPHEAP *h, s32 size)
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

/* fn_1_197BC <- m784DLL:fn_1_117A8 (100%) */
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_197BC(M784LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_19BA0(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, lbl_1_rodata_AE8 * pitch);
    PSMTXRotRad(my, 'Y', lbl_1_rodata_AE8 * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
/* fn_1_19880 <- m784DLL:fn_1_1186C (100%) */
void fn_1_19880(M784LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_19BA0(look, &x, &y, &z);
    pitch = lbl_1_rodata_AE8 * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline on
/* fn_1_19AD8 <- m784DLL:fn_1_11AC4 (100%) */
/* Rolls the up vector around the view direction. */
void fn_1_19AD8(M784LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, lbl_1_rodata_AE8 * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

/* fn_1_19B44 <- m784DLL:fn_1_11B30 (100%) */
/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_19B44(M784LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_19BA0(look, &x, &y, &z);
    x.y = lbl_1_rodata_B08;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* fn_1_19BA0 <- m784DLL:fn_1_11B8C (100%) */
/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_19BA0(M784LOOK *look, Vec *x, Vec *y, Vec *z)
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

/* fn_1_19C48 <- m784DLL:fn_1_11C34 (100%) */
/* Camera to world matrix. */
void fn_1_19C48(M784LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

/* fn_1_19C9C <- m784DLL:fn_1_11C88 (100%) */
/* Moves the camera by v given in view space. */
void fn_1_19C9C(M784LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_19D04(look, &d);
}

/* fn_1_19D04 <- m784DLL:fn_1_11CF0 (100%) */
/* Translates position and target by d. */
void fn_1_19D04(M784LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

/* fn_1_19D58 <- m784DLL:fn_1_11D44 (100%) */
/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_19D58(void *p)
{
#define LK ((M784LOOK *)p)
    LK->up.x = lbl_1_rodata_B08;
    LK->up.y = lbl_1_rodata_B0C;
    LK->up.z = lbl_1_rodata_B08;
    LK->pos.x = lbl_1_rodata_B08;
    LK->pos.y = lbl_1_rodata_B08;
    LK->pos.z = lbl_1_rodata_B10;
    LK->target.x = lbl_1_rodata_B08;
    LK->target.y = lbl_1_rodata_B08;
    LK->target.z = lbl_1_rodata_B08;
#undef LK
}

/* fn_1_19DEC <- m784DLL:fn_1_11DD8 (100%) */
/* Moves the camera to pos, dragging the target along. */
void fn_1_19DEC(M784LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* fn_1_19E58 <- m784DLL:fn_1_11E44 (100%) */
/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_19E58(M784LOOK *look, Vec *a, Vec *b, f32 t)
{
    Vec q;
    Vec p;
    Vec d;

    PSVECScale(a, &q, lbl_1_rodata_B0C - t);
    PSVECScale(b, &p, t);
    PSVECAdd(&q, &p, &p);
    PSVECSubtract(&p, &look->pos, &d);
    look->pos.x = p.x;
    look->pos.y = p.y;
    look->pos.z = p.z;
    PSVECAdd(&look->target, &d, &look->target);
}

/* fn_1_19F10 <- m784DLL:fn_1_11EFC (100%) */
void fn_1_19F10(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

/* fn_1_19F50 <- m784DLL:fn_1_11F3C (100%) */
void fn_1_19F50(M784CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

/* fn_1_19F90 <- m784DLL:fn_1_11F7C (100%) */
void fn_1_19F90(M784LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* fn_1_19FC8 <- m784DLL:fn_1_11FB4 (100%) */
/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_19FC8(M784LOOK *look, void *b, M784VEC *list)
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
    fn_1_1A3BC(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_777C(&s.a, 0);
    return res;
}

/* fn_1_1A094 <- m784DLL:fn_1_12080 (100%) */
M784SOLVE *fn_1_1A094(M784SOLVE *s, s16 del)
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
                fn_1_777C(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

/* fn_1_1A160 <- m784DLL:fn_1_1226C (99%) */
/* Single target version of fn_1_19FC8. */
f32 fn_1_1A160(M784LOOK *look, void *b, void *target)
{
    M784SOLVE s;
    M784VEC list;
    M784VEC *lp = &list;
    M784VEC *lp2;
    M784SOLVE *sp;
    M784VEC *va;
    M784VEC *va2;
    M784VEC *vb;
    M784VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_1B09C(lp2, 1, (s32 *)&target);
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
    fn_1_1A3BC(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_777C(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}

#pragma dont_inline reset
/* fn_1_1A29C <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_1A29C(M784INTVEC *thisP, s16 del)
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

/* fn_1_1A330 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_1A330(M784INTVEC *thisP, s16 del)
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

#pragma dont_inline on
/* fn_1_1A3BC <- m784DLL:fn_1_124C8 (100%) */
/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_1A3BC(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr)
{
    if (fn_1_1A44C(s, look, arr) > 0) {
        fn_1_1A614(s, b);
        fn_1_1A7B4(s);
        fn_1_1AA8C(s);
        fn_1_1AB60(s, b);
        fn_1_1AE70(s, look);
    }
}

/* fn_1_1A44C <- m784DLL:fn_1_12558 (78%) */
/* Collects the sphere centers and radii into the solver and moves them into view space. */
typedef struct M761Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M761SPHERE;
typedef struct M761IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M761INTVEC;
s32 fn_1_1A44C(M784SOLVE *s, M784LOOK *look, M784VEC *arr)
{
    f32 r;
    M761SPHERE **volatile ptmp;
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
    M761SPHERE *sp;
    M761SPHERE ***pd;
    M761SPHERE **pp;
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
    fn_1_7808(&s->a);
    s->b.count = 0;
    fn_1_1B2C8(&s->a, cnt);
    fn_1_1B194(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M761SPHERE ***)&arr->data;
        ptmp = (M761SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_B54) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_71CC(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M761INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
static f32 M751_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M751_Min2(f32 a, f32 b)
{
    return M751_Min1(a, b);
}

static f32 M751_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M751_Max2(f32 a, f32 b)
{
    return M751_Max1(a, b);
}


/* vector::begin() storage accessor. */
static void **M751_VecBegin(M783VEC *v)
{
    return &v->data;
}

/* The reference returned by vector<f32>::operator[] when it is used inside an expression. */
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}

/* vector::size(). */
static s32 M751_VecSize(M783VEC *v)
{
    return v->count;
}

/* vector<Vec>::operator[] and vector<f32>::operator[]. */
static Vec *M751_VecAt(M783VEC *v, s32 i)
{
    return (Vec *)*M751_VecBegin(v) + i;
}

static void *M751_F32Raw(M783VEC *v, s32 i)
{
    return (f32 *)*M751_VecBegin(v) + i;
}

static f32 *M751_F32At(M783VEC *v, s32 i)
{
    return (f32 *)M751_F32Raw(v, i);
}
/* fn_1_1A614 <- m751DLL:fn_1_1B020 */
/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
void fn_1_1A614(M783SOLVE *s, void *b)
{
#define vp ((M783VPORT *)b)
    s32 cnt = M751_VecSize(&s->a);
    s32 i;

    s->zmin = M751_VecAt(&s->a, 0)->z - *M751_F32At(&s->b, 0);
    for (i = 1; i < cnt; i++) {
        s->zmin = M751_Min2(s->zmin, M751_VecAt(&s->a, i)->z - *M751_F32At(&s->b, i));
    }
    s->aspect = vp->w / vp->h;
    s->tanHalf = (f32)tan(vp->fov / 2);
    s->halfW = s->aspect * (s->tanHalf * ((vp->w - (vp->mLeft + vp->mRight)) / vp->w));
    s->halfH = s->tanHalf * ((vp->h - (vp->mTop + vp->mBottom)) / vp->h);
#undef vp
}

/* fn_1_1A7B4 <- m783DLL:fn_1_15F90 (87%) */
/* Bounding box (in view space at the nearest depth) of all spheres. */
void fn_1_1A7B4(M783SOLVE *s)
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
        if (dz < lbl_1_rodata_B54) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M751_Min2(s->xmin, p->x - ex);
        s->xmax = M751_Max2(s->xmax, p->x + ex);
        s->ymax = M751_Max2(s->ymax, p->y + ey);
        s->ymin = M751_Min2(s->ymin, p->y - ey);
    }
}

/* fn_1_1AA8C <- m784DLL:fn_1_12B98 (100%) */
/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_1AA8C(M784SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M784_Max2(s->sx, s->sy);
}

/* fn_1_1AB60 <- m784DLL:fn_1_12C6C (100%) */
/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_1AB60(M784SOLVE *s, void *b)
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
/* fn_1_1AE70 <- m784DLL:fn_1_12F7C (100%) */
/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_1AE70(M784SOLVE *s, M784LOOK *look)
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

/* fn_1_1AF38 <- m784DLL:fn_1_13044 (100%) */
/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_1AF38(M784VPORT *v)
{
    v->w = lbl_1_rodata_B68;
    v->h = lbl_1_rodata_B6C;
    v->mLeft = lbl_1_rodata_B70;
    v->mRight = lbl_1_rodata_B70;
    v->mTop = lbl_1_rodata_B74;
    v->mBottom = lbl_1_rodata_B74;
    v->fov = lbl_1_rodata_B78;
    v->biasX = lbl_1_rodata_B58;
    v->biasY = lbl_1_rodata_B58;
}

/* fn_1_1AFCC <- m784DLL:fn_1_130D8 (100%) */
/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_1AFCC(M784VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_B7C * v->fov, near, far, v->w / v->h);
}

/* fn_1_1B044 <- m784DLL:fn_1_13150 (100%) */
/* Reads the camera fov into the layout, converted to radians. */
void fn_1_1B044(M784VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_B80 * v->fov;
}

/* fn_1_1B09C <- m783DLL:fn_1_9370 (94%) */
/* vector<T*>(n, value): n copies of *valp. */
void fn_1_1B09C(M783VEC *v, u32 n, s32 *valp)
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
            fprintf(&__files[2], lbl_1_data_758);
            fn_800F6464();
        }
        pd = &v->data;
        al0 = v;
        al = al0;
        p = OpNew(n * 4);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_76D);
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
/* fn_1_1B194 <- m783DLL:fn_1_3E90 (93%) */
/* vector<int>::reserve. */
void fn_1_1B194(M783VEC *v, u32 n)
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
            fprintf(&__files[2], lbl_1_data_7A4);
            fn_800F6464();
        }
        pd = &v->data;
        old = *pd;
        pd2 = &v->data;
        al0 = v;
        al = al0;
        nbuf = OpNew(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_76D);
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
            OpDelete(old);
        }
        v3 = v;
        v3->unk0 = n;
        (void)v1; /* MATCH HACK */
    }
}

#pragma dont_inline on
/* fn_1_1B2C8 <- m784DLL:fn_1_13A80 (56%) */
/* vector<Vec>::reserve(n). */
void fn_1_1B2C8(M784VEC *v, u32 n)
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
            fprintf(&__files[2], lbl_1_data_7A4);
            fn_800F6464();
        }
        al0 = v;
        al = al0;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        ptmp = &tmp;
        nbuf = OpNew(n * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_76D);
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
            OpDelete(del);
        }
    }
}

/* fn_1_1B4EC <- m784DLL:fn_1_14128 (100%) */
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M784CAMMOTION *fn_1_1B4EC(M784CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_22D68(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_7C8;
    thisP->vtbl = lbl_1_data_7C8 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1B614(thisP, bit);
    fn_1_26EE4((M784MODELREC *)thisP, 0x40000002);
    return thisP;
}

/* fn_1_1B584 <- m784DLL:fn_1_141C0 (100%) */
M784CAMMOTION *fn_1_1B584(M784CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_7C8;
        thisP->vtbl = lbl_1_data_7C8 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_22E44(thisP->base, 0);
        if (thisP != 0) {
            fn_1_26E9C((M784MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_1B614 <- m784DLL:fn_1_14250 (100%) */
void fn_1_1B614(M784CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_26E9C((M784MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_27278((M784MODELREC *)thisP, 0);
    fn_1_28040((M784MODELREC *)thisP, lbl_1_rodata_B88, 1);
}

/* fn_1_1B6A0 <- m784DLL:fn_1_142DC (99%) */
void fn_1_1B6A0(M784CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_1B750(thisP)) {
        s16 m = (s16)(s32)((M751MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

/* fn_1_1B6FC <- m784DLL:fn_1_14338 (99%) */
void fn_1_1B6FC(M784CAMMOTION *thisP)
{
    if ((u8)fn_1_1B750(thisP)) {
        s16 m = (s16)(s32)((M751MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}

/* fn_1_1B750 <- m784DLL:fn_1_1438C (100%) */
s32 fn_1_1B750(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

/* fn_1_1B784 <- m784DLL:fn_1_143C0 (100%) */
/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_1B784(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_B8C;
    }
    return fn_1_27EB8((M784MODELREC *)thisP) / fn_1_27FA4((M784MODELREC *)thisP);
}

/* fn_1_1B7FC <- m784DLL:fn_1_14438 (100%) */
/* Releases the model once the motion is done. */
void fn_1_1B7FC(M784CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_281E8((M784MODELREC *)thisP)) {
        fn_1_26E9C((M784MODELREC *)thisP, -1);
    }
}

#pragma dont_inline reset
/* fn_1_1B85C <- m784DLL:fn_1_BC48 (100%) */
asm void fn_1_1B85C(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1B7FC
}

/* fn_1_1B864 <- m784DLL:fn_1_BC48 (100%) */
asm void fn_1_1B864(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1B584
}

#pragma dont_inline on
/* fn_1_1B86C <- m784DLL:fn_1_144A8 (100%) */
M784MODELREC *fn_1_1B86C(M784MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_26E9C((M784MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_1B8C4 <- m784DLL:fn_1_14500 (100%) */
/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */
M784CHAR *fn_1_1B8C4(M784CHAR *c, s32 id, s32 arg)
{
    fn_1_26C24((M784MODELREC *)c, id, arg);
    c->id = id;
    {
        M784VEC *m1 = &c->motions;
        M784VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

#pragma dont_inline off
/* fn_1_1B950 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_1B950(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_1C994(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_1B9B0 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_1B9B0(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_1C994((LNODE_784 *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_1BA08 <- m782DLL:fn_1_11D5C (100%) */
/* Char motion wrapper, empty state: no model, no char, empty cache. */
void fn_1_1BA08(M782CHAR *c)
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

/* fn_1_1BA60 <- m784DLL:fn_1_146FC (94%) */
/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
M784CHAR *fn_1_1BA60(M784CHAR *c, s16 del)
{
    if (c != 0) {
        M784KILLFN g;
        M784KILLFN f;
        void (*volatile kill)(s16, u32);
        M784KILLFN *pf2;
        M784KILLFN *pf4;
        M784MOTENT **pe;
        M784MOTENT **pb;
        s16 id;
        M784KILLFN *pf;
        M784KILLFN *pf3;
        M784KILLFN *pg;
        M784MOTENT *last;
        M784MOTENT *first;

        kill = (void (*)(s16, u32))CharMotionKill;
        id = (s16)c->id;
        f.fn = kill;
        pf = &f;
        pf2 = pf;
        f.id = (s16)id;
        pf3 = &f;
        pf4 = &f;
        g = *pf4;
        pg = &g;
        pe = (M784MOTENT **)&c->motions.data;
        last = *pe + c->motions.count;
        pb = (M784MOTENT **)&c->motions.data;
        first = *pb;
        fn_1_1C2E4(first, last, pg);
        (void)pf2; /* MATCH HACK */
        (void)pf2; /* MATCH HACK */
        (void)pf3; /* MATCH HACK */
        CharMotionDataClose((s16)c->id);
        if (&c->motions != 0) {
            if (&c->motions != 0) {
                fn_1_1C994(&c->motions, 0);
            }
        }
        if (c != 0) {
            if (c != 0) {
                fn_1_26E9C((M784MODELREC *)c, -1);
            }
        }
        if (del > 0) {
            OpDelete(c);
        }
    }
    return c;
}

/* fn_1_1BB74 <- m784DLL:fn_1_14810 (100%) */
void fn_1_1BB74(M784CHAR *c, s16 del, s32 id)
{
    fn_1_26E9C((M784MODELREC *)c, del);
    c->id = id;
}

/* fn_1_1BBB8 <- m784DLL:fn_1_14854 (100%) */
/* Creates the char motion for key and caches it. */
void fn_1_1BBB8(M784CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M784MOTENT *pos;
    M784MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M784MOTENT *)*pd + c->motions.count;
    fn_1_1C35C(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}

/* fn_1_1BC48 <- m784DLL:fn_1_148E4 (98%) */
/* Same for a list of keys. */
void fn_1_1BC48(M784CHAR *c, u32 *keys, s32 n)
{
    u32 *p;
    u32 *end = keys + n;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        M784MOTENT *pos;
        M784MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M784MOTENT *)*pd + c->motions.count;
        fn_1_1C35C(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
#undef c
}

/* fn_1_1BD00 <- m784DLL:fn_1_1499C (100%) */
/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
void fn_1_1BD00(M784CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_1C150(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_26F1C((M784MODELREC *)c, resetBits);
        fn_1_26EE4((M784MODELREC *)c, setBits);
    }
}

/* fn_1_1BDD0 <- m784DLL:fn_1_14A6C (100%) */
/* Blends into the motion for key unless it is already current or being shifted to. */
void fn_1_1BDD0(void *model, s32 anim, f32 a, f32 b, s32 flags)
{
#define c ((M784CHAR *)model)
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
    mot = fn_1_1C150(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}

/* fn_1_1BEC0 <- m784DLL:fn_1_14B5C (100%) */
void fn_1_1BEC0(M784CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_1C150(c, key), attr);
}

/* fn_1_1BEFC <- m784DLL:fn_1_14B98 (100%) */
void fn_1_1BEFC(M784CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

/* fn_1_1BF38 <- m784DLL:fn_1_14BD4 (100%) */
/* Current motion time, or the shift time minus one frame while blending. */
f32 fn_1_1BF38(M784CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_BD0;
    }
    return CharMotionTimeGet((s16)c->id);
}

/* fn_1_1BFA4 <- m784DLL:fn_1_14C40 (100%) */
f32 fn_1_1BFA4(M784CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

/* fn_1_1BFD8 <- m784DLL:fn_1_14C74 (100%) */
u8 fn_1_1BFD8(M784CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

/* fn_1_1C01C <- m784DLL:fn_1_14CB8 (100%) */
s32 fn_1_1C01C(M784CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

/* fn_1_1C058 <- m784DLL:fn_1_14CF4 (99%) */
void fn_1_1C058(M784CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M751MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_1C150(c, key));
}

/* fn_1_1C0AC <- m784DLL:fn_1_14D48 (100%) */
void fn_1_1C0AC(M784CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

/* fn_1_1C0F4 <- m784DLL:fn_1_14D90 (100%) */
void fn_1_1C0F4(M784CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

/* fn_1_1C13C <- m784DLL:fn_1_14DD8 (100%) */
/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_1C13C(M784MOTENT *e, u32 key)
{
    return e->key == key;
}

/* fn_1_1C150 <- m784DLL:fn_1_14DEC (92%) */
/* Motion id for a key; creates and caches the char motion on first use. */
s16 fn_1_1C150(M784CHAR *c, u32 key)
{
    M784BIND b2;
    M784BIND b1;
    M784MOTENT ent;
    u8 (*volatile fnslot)(M784MOTENT *, u32);
    u32 volatile kslot;
    M784MOTENT *volatile first0;
    M784MOTENT *volatile last0;
    M784MOTENT *volatile pos0;
    s16 volatile motslot;
    M784MOTENT *first;
    M784MOTENT *it;
    M784MOTENT *last;
    u32 k2;
    M784MOTENT **pd1;
    M784MOTENT **pd2;
    M784MOTENT **pd3;
    M784MOTENT **pd4;
    M784MOTENT *e;
    u32 k1;
    M784MOTENT *found;
    s16 mot;
    u32 arg;

    pd1 = (M784MOTENT **)&c->motions.data;
    first0 = *pd1;
    first = first0;
    pd2 = (M784MOTENT **)&c->motions.data;
    last0 = *pd2 + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M784MOTENT *, u32))fn_1_1C13C;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    /* find_if(first, last, bind2nd(fn, key)) */
    it = first;
    goto test; /* MATCH HACK */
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
        printf(lbl_1_data_1364, lbl_1_data_1054[(u16)key]);
        k2 = key;
        mot = CharMotionCreate((s16)c->id, k2);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd3 = (M784MOTENT **)&c->motions.data;
        pos0 = *pd3 + c->motions.count;
        fn_1_1C35C(&c->motions, pos0, 1, &ent);
        CharMotionDataClose((s16)c->id);
        pd4 = (M784MOTENT **)&c->motions.data;
        e = &(*pd4)[c->motions.count] - 1;
        return e->mot;
    }
    return (s32)first->mot;
}

/* fn_1_1C2E4 <- m783DLL:fn_1_1813C (100%) */
/* for_each(first, last, f): calls f(id, motion) for every cached motion. */
void fn_1_1C2E4(M783MOTENT *it, M783MOTENT *last, M783KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}

/* fn_1_1C35C <- m783DLL:fn_1_181B4 (98%) */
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
void fn_1_1C35C(M783CHARMOTVEC *v, M783MOTENT *volatile pos, u32 n, M783MOTENT *val)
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
        fprintf(&__files[2], lbl_1_data_138C);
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
        nb1 = OpNew(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], lbl_1_data_13A9);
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
        fn_1_1CA20(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}


/* fn_1_1C994 <- m784DLL:fn_1_19DF0 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_1C994(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1CA20(v);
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

#pragma dont_inline off
/* fn_1_1CA20 <- m784DLL:fn_1_19E7C (95%) */
void fn_1_1CA20(M784VEC *v)
{
    M784MOTENT *it;
    M784MOTENT *begin;
    M784MOTENT *pe;
    M784MOTENT **pd;

    pd = (M784MOTENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        pe = --it;
        (void)pe; /* MATCH HACK */
        (void)pe; /* MATCH HACK */
    }
    v->count = 0;
}

#pragma dont_inline on
/* fn_1_1CA7C <- m784DLL:fn_1_157E8 (99%) */
/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
M784EVHUB *fn_1_1CA7C(M784EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M784EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_1EB98(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_21AB0(&p->queue, &t2, &vec);
    fn_1_2102C(&vec, 0);
    lbl_1_bss_80 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_C10;
    return p;
}

#pragma dont_inline off
/* fn_1_1CB34 <- m784DLL:fn_1_158A0 (100%) */
void *fn_1_1CB34(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_2102C(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_1CB9C <- m784DLL:fn_1_15908 (100%) */
void *fn_1_1CB9C(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_2102C(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_1CBFC <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_1CBFC(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_2102C((LNODE_784 *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

/* fn_1_1CC54 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_1CC54(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1E264(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_1CCD8 <- m784DLL:fn_1_15A44 (100%) */
/* World/event class dtor. */
u8 *fn_1_1CCD8(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_80 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_2102C((M784VEC *)(p + 0x10), 0);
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

                    fn_1_1E264((struct M784EvMap_s *)p, (struct M784EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_1CDA4 <- m737DLL:fn_1_1BCF0 (96%) */
void fn_1_1CDA4(EVMAP *m, s32 key, M784FUNCTOR *f)
{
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
    FNNODE *volatile t30;
    FNNODE **volatile rp0;
    FNNODE **volatile rq0;
    FNNODE **volatile rp1;
    FNNODE **volatile rq1;
    FNNODE **volatile rp2;
    FNNODE **volatile rq2;
    EVPAIR *volatile pr0;
    u8 cb;
    u8 ca;
    EVPAIR *pq;
    EVINS *pres2;
    FNNODE **rpa;
    FNNODE **rqa;
    FNNODE **rpb;
    FNNODE **rqb;
    FNNODE **rpc;
    FNNODE **rqc;
    FNSET *ps;
    FNSET *vs;
    FNSET *pqs;
    EVNODE *e1;
    EVNODE *e0;
    EVINS *pres;

    fn_1_1E0A0(&tmp, m, &key);
    it = tmp;
    e0 = (EVNODE *)&m->root;
    e1 = e0;
    end = e1;
    if (it == end) {
        ps = &s;
        fn_1_1F278(ps, &ca, &cb);
        fn_1_20CD4(&p, key, &s);
        pq = &q;
        pq->key = p.key;
        pqs = &pq->set;
        fn_1_1F174(pqs, &p.set);
        fn_1_1EA44(&res, m, &q);
        pres = &res;
        pres2 = pres;
        it = pres2->it;
        rp0 = &q.set.root;
        rpa = rp0;
        if (*rpa != 0) {
            rq0 = &q.set.root;
            rqa = rq0;
            fn_1_1EBD8(&q.set, *rqa);
        }
        rp1 = &p.set.root;
        rpb = rp1;
        if (*rpb != 0) {
            rq1 = &p.set.root;
            rqb = rq1;
            fn_1_1EBD8(&p.set, *rqb);
        }
        rp2 = &s.root;
        rpc = rp2;
        if (*rpc != 0) {
            rq2 = &s.root;
            rqc = rq2;
            fn_1_1EBD8(&s, *rqc);
        }
    }
    pr0 = &it->pair;
    vs = &pr0->set;
    fn_1_1F038(&r, vs, &f);
    r2.it = r.it;
    r2.ok = r.ok;
    t30 = r2.it;
    r3.it = t30;
    r3.ok = (u8)(r2.ok & 0xFF);
}

/* fn_1_1CF50 <- m784DLL:fn_1_15CBC (100%) */
/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_1CF50(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1EBD8(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_1CFE4 <- m784DLL:fn_1_15D50 (100%) */
EVPAIR *fn_1_1CFE4(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1EBD8(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_1D078 <- m784DLL:fn_1_15DE4 (99%) */
/* Remove a listener functor from every key's set. */
void fn_1_1D078(EVMAP *m, M784FUNCTOR *f)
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
        fn_1_1E004(s, &f);
        fn_1_1E1AC(&it);
    }
}

/* fn_1_1D108 <- m784DLL:fn_1_15E74 (100%) */
/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_1D108(void *self)
{
    M784EVHUB *hub;

    lbl_1_bss_14 = self;
    hub = OpNew(sizeof(M784EVHUB));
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
        fn_1_1EB98(h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_21AB0(&h->queue, &t2, &vec);
        fn_1_2102C(&vec, 0);
        lbl_1_bss_80 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_C10;
        h3 = h;
        hub = h3;
    }
    return self;
}

/* fn_1_1D1DC <- m784DLL:fn_1_15F48 (100%) */
/* Hub holder dtor. */
void *fn_1_1D1DC(void *self, s16 del)
{
    if (self != 0) {
        M784EVHUB *tmp = lbl_1_bss_80;
        M784EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_80 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_2102C(&hub->queue, 0);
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

                        fn_1_1E264((struct M784EvMap_s *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_14 = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* fn_1_1D2E0 <- m784DLL:EngineUpdateA (100%) */
/* Per-frame: advance the hub clock and fire every queued event that is due. */
void fn_1_1D2E0(void)
{
    M784EVHUB *tmp = lbl_1_bss_80;
    M784EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M784VEC *q;

        t = fn_1_20E0C((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M784QENT *e1 = (M784QENT *)*dp;
            M784QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1D3B0(hub, (M784EVMSG *)e);
            fn_1_21998(q);
        }
    }
}

#pragma dont_inline off
/* fn_1_1D3B0 <- m781DLL:fn_1_161C8 (71%) */
void fn_1_1D3B0(M784EVHUB *volatile hub, M784EVMSG *msg)
{
    M781CALLER ret;
    M781CALLER g;
    M781CALLER f;
    EVNODE *volatile it;
    EVNODE *volatile tmp;
    EVNODE *volatile end;
    FNNODE *volatile i;
    FNNODE *volatile i0;
    FNNODE *volatile last;
    FNNODE *volatile last0;
    s32 (*volatile fnt)(void *f, void *arg);
    FNNODE *volatile l1;
    FNNODE *volatile b1;
    M784FUNCTOR *volatile key;
    void *volatile arg;
    EVNODE *volatile e1;
    FNNODE *volatile l2;
    FNNODE *volatile b2;
    EVNODE *volatile e0;
    EVPAIR *volatile pp;
    M781CALLER *volatile pf0;
    FNNODE *volatile l3;
    FNNODE *volatile *volatile pl0;
    FNNODE *volatile *volatile pi0;
    M784FUNCTOR **volatile kp0;
    FNSET *set;
    M784FUNCTOR **kp;
    FNSET *set2;
    M781CALLER *pf;
    M781CALLER *pf2;
    FNNODE *volatile *pl1;
    FNNODE *volatile *pl;
    FNNODE *volatile *pl2;
    FNNODE *volatile *pl3;
    FNNODE **pbeg;
    FNNODE *volatile *pb1;
    FNNODE *volatile *pi;
    FNNODE *volatile *pi2;
    FNNODE *volatile *pi3;

    fn_1_1E0A0((EVNODE **)&tmp, &hub->map, &msg->key);
    it = tmp;
    e0 = (EVNODE *)&hub->map.root;
    e1 = e0;
    end = e1;
    if (it != end) {
        pp = &it->pair;
        set = &pp->set;
        set2 = set;
        if (set2->size != 0) {
            fnt = (s32 (*)(void *, void *))fn_1_1D578;
            f.fn = fnt;
            pf = &f;
            f.arg = msg;
            pf0 = &f;
            pf2 = &f;
            g = *pf2;
            l3 = (FNNODE *)&set->root;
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
                fn_1_1E1AC((FNNODE **)&i);
            }
            ret.fn = g.fn;
            ret.arg = g.arg;
            return;
        }
    }
    printf(lbl_1_data_13C8, msg->key);
}

#define EV_POST_STACK_A \
    M781CALLER f; \
    M781CALLER g; \
    M781CALLER ret; \
    s32 (*volatile fnt)(void *f, void *arg); \
    FNNODE *volatile last0; \
    FNNODE *volatile last; \
    FNNODE *volatile i0; \
    FNNODE *volatile i; \
    EVNODE *volatile end; \
    EVNODE *volatile tmp; \
    EVNODE *volatile it; \
    FNSET *volatile set2v; \
    FNNODE *volatile l1; \
    FNSET *volatile setA; \
    FNNODE *volatile b1; \
    FNSET *volatile setB; \
    M784FUNCTOR *volatile key; \
    void *volatile arg; \
    EVNODE *volatile e1; \
    FNNODE *volatile l2; \
    FNNODE *volatile b2;
#define EV_POST_STACK_B \
    EVNODE *volatile e0; \
    EVPAIR *volatile pp; \
    M781CALLER *volatile pf0; \
    FNNODE *volatile l3; \
    FNNODE *volatile *volatile pl0; \
    FNNODE *volatile *volatile pl0b; \
    FNNODE *volatile *volatile pi0; \
    FNNODE *volatile *volatile pi0b; \
    FNNODE *volatile *volatile pi0c; \
    M784FUNCTOR **volatile kp0;
#define EV_POST_REGS \
    FNSET *set; \
    EV_POST_REGS2
#define EV_POST_REGS2 \
    M784FUNCTOR **kp; \
    FNSET *set2; \
    M781CALLER *pf; \
    M781CALLER *pf2; \
    FNNODE *volatile *pl1; \
    FNNODE *volatile *pl; \
    FNNODE *volatile *plb; \
    FNNODE *volatile *pl3; \
    FNNODE **pbeg; \
    FNNODE *volatile *pb1; \
    FNNODE *volatile *pi; \
    FNNODE *volatile *pib;
/* find(key) then for_each(set.begin(), set.end(), bind2nd(call, mp)); returns from the function when it fired. */
#define EV_POST_FIRE(hubx, mp) \
        fn_1_1E0A0((EVNODE **)&tmp, &(hubx)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hubx)->map.root; \
        e1 = e0; \
        end = e1; \
        if (it != end) { \
            pp = &it->pair; \
            set = &pp->set; \
            set2v = set; \
            set2 = set2v; \
            if (set2->size != 0) { \
                fnt = (s32 (*)(void *, void *))fn_1_1D578; \
                f.fn = fnt; \
                pf = &f; \
                f.arg = (mp); \
                pf0 = &f; \
                pf2 = &f; \
                g = *pf2; \
                setA = set; \
                l3 = (FNNODE *)&setA->root; \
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
                    fn_1_1E1AC((FNNODE **)&i); \
                } \
                ret.fn = g.fn; \
                ret.arg = g.arg; \
                return; \
            } \
        }

#pragma dont_inline on
/* fn_1_1D578 <- m751DLL:fn_1_1DF84 */
/* Calls the functor's vfunc 3. */
#pragma cplusplus on
s32 fn_1_1D578(M784FUNCTOR *volatile f, void *volatile arg) /* MATCH HACK */
{
    ((M761VObj *)f)->v0C(arg);
    return 0;
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_1D5B8 <- m781DLL:fn_1_163D0 (73%) */
/* Post an event: delayed when delay > 0, else fired immediately. */
void fn_1_1D5B8(M784EVMSG *msg, f32 delay)
{
    M784QENT ent;
    EV_POST_STACK_A
    M784EVHUB *volatile hubt;
    M784QENT *volatile qp;
    EV_POST_STACK_B
    M784EVHUB *hub;
    EV_POST_REGS

    hubt = lbl_1_bss_80;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_C10) {
            f32 t = hub->time + delay;

            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_21A1C(&hub->queue, qp);
        } else {
            EV_POST_FIRE(hub, msg)
            printf(lbl_1_data_13C8, msg->key);
        }
    }
}

#pragma dont_inline on
/* fn_1_1D834 <- m784DLL:fn_1_165A0 (100%) */
void fn_1_1D834(void *p)
{
    *(void **)p = &lbl_1_data_94;
    *(void **)p = &lbl_1_data_1400;
}

/* fn_1_1D850 <- m784DLL:fn_1_165BC (99%) */
/* Listener base dtor: unregister from every key. */
void *fn_1_1D850(void *p, s16 del)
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
        self->vtbl = &lbl_1_data_1400;
        tmp = lbl_1_bss_80;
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
                fn_1_1E004(s, &fp);
                fn_1_1E1AC(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

/* fn_1_1D93C <- m784DLL:fn_1_166A8 (99%) */
/* Register functor f for event key on the hub. */
typedef struct M761VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M761VECV;
typedef struct M761EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M761VECV queue; /* heap of M761QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M761EVHUB;
void fn_1_1D93C(void *f, s32 key)
{
    M761EVHUB *hub;
    M761EVHUB *tmp = lbl_1_bss_80;

    hub = tmp;
    fn_1_1CDA4(&hub->map, key, f);
}

#pragma dont_inline off
/* fn_1_1D990 <- m781DLL:fn_1_167A8 (71%) */
void fn_1_1D990(s32 volatile a, s32 volatile b, s32 *volatile c, f32 delay) /* MATCH HACK */
{
    M784EVMSG msg = { 0, 0, 0 };
    M784QENT ent;
    EV_POST_STACK_A
    M784EVHUB *volatile hubt;
    M784QENT *volatile qp;
    EV_POST_STACK_B
    M784EVHUB *hub;
    FNSET *set;
    M784EVHUB *hub2;
    EV_POST_REGS2

    msg.key = a;
    msg.b = b;
    msg.c = c;
    hubt = lbl_1_bss_80;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_C10) {
            f32 t = hub->time + delay;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_21A1C(&hub->queue, qp);
        } else {
            hub2 = hub;
            EV_POST_FIRE(hub2, &msg)
            printf(lbl_1_data_13C8, msg.key);
        }
    }
}

/* SeqLog <- m781DLL:fn_1_16A6C (71%) */
void SeqLog(s32 volatile a, s32 volatile b, f32 delay) /* MATCH HACK */
{
    M784EVMSG msg = { 0, 0, 0 };
    M784QENT ent;
    EV_POST_STACK_A
    M784EVHUB *volatile hubt;
    M784QENT *volatile qp;
    EV_POST_STACK_B
    M784EVHUB *hub;
    FNSET *set;
    M784EVHUB *hub2;
    EV_POST_REGS2

    msg.key = a;
    msg.b = b;
    hubt = lbl_1_bss_80;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_C10) {
            f32 t = hub->time + delay;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_21A1C(&hub->queue, qp);
        } else {
            hub2 = hub;
            EV_POST_FIRE(hub2, &msg)
            printf(lbl_1_data_13C8, msg.key);
        }
    }
}

/* fn_1_1DF0C <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_1DF0C(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_1E264(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_1DF88 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_1DF88(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_1EBD8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_1E004 <- m784DLL:fn_1_16D70 (100%) */
/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_1E004(FNSET *s, M784FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1F2B8(&tmp, s, key);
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

        fn_1_1FDB8(s, px);
    }
    return 1;
}

#pragma dont_inline off
/* fn_1_1E0A0 <- m781DLL:fn_1_16EB8 (82%) */
/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E0A0 {
extern "C" __iterator fn_1_1E0A0(__int_map *self, const s32 &key)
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
/* fn_1_1E1AC <- m784DLL:fn_1_16F18 (98%) */
#define IT ((FNNODE **)itp)
/* Tree iterator ++ (works for both node types). */
void fn_1_1E1AC(void *itp)
{
    if ((*(FNNODE **)itp)->right != 0) {
        FNNODE *x = (*(FNNODE **)itp)->right;
        FNNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *(FNNODE **)itp = y;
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
        pp = &(*(FNNODE **)itp)->parent;
        a = (FNNODE *)(*pp & ~1);
        b = a;
        *(FNNODE **)itp = b;
    test:
        pq = &(*(FNNODE **)itp)->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*(FNNODE **)itp != h->left) {
            goto body;
        }
        pe = &(*(FNNODE **)itp)->parent;
        e = (FNNODE *)(*pe & ~1);
        f = e;
        *(FNNODE **)itp = f;
    }
}
#undef IT

/* fn_1_1E264 <- m784DLL:fn_1_16FD0 (89%) */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1EBD8(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1EBD8(s, (c)->right); \
    } \
    fn_1_20E60(fn_1_1EA34(s), &(c)->key); \
    fn_1_20E38(fn_1_1EA2C(s), (c), 1);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1E264(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1E264(m, (c)->right); \
    } \
    fn_1_20E8C(fn_1_1EA40(m), &(c)->pair); \
    fn_1_20E64(fn_1_1EA38(m), (c), 1);

#define EV_ERASE_B(b, c1, c2) \
    if ((b)->left != 0) { \
        c1 = (b)->left; \
        EV_ERASE3(c1) \
    } \
    if ((b)->right != 0) { \
        c2 = (b)->right; \
        EV_ERASE3(c2) \
    } \
    fn_1_1EA40(m); \
    fn_1_1CF50(&(b)->pair, -1); \
    fn_1_1EA38(m); \
    OpDelete(b);

#define EV_ERASE_A(a, b1, c11, c12, b2, c21, c22) \
    if ((a)->left != 0) { \
        b1 = (a)->left; \
        EV_ERASE_B(b1, c11, c12) \
    } \
    if ((a)->right != 0) { \
        b2 = (a)->right; \
        EV_ERASE_B(b2, c21, c22) \
    } \
    fn_1_20E34(m); \
    if (&(a)->pair != 0) { \
        fn_1_20D2C(&(a)->pair.set, -1); \
    } \
    fn_1_20E30(&m->root); \
    OpDelete(a);

#define FN_ERASE_B(b, c1, c2) \
    if ((b)->left != 0) { \
        c1 = (b)->left; \
        FN_ERASE3(c1) \
    } \
    if ((b)->right != 0) { \
        c2 = (b)->right; \
        FN_ERASE3(c2) \
    } \
    fn_1_1EA34(s); \
    fn_1_1EA2C(s); \
    OpDelete(b);

#define FN_ERASE_A(a, b1, c11, c12, b2, c21, c22) \
    if ((a)->left != 0) { \
        b1 = (a)->left; \
        FN_ERASE_B(b1, c11, c12) \
    } \
    if ((a)->right != 0) { \
        b2 = (a)->right; \
        FN_ERASE_B(b2, c21, c22) \
    } \
    fn_1_20E28(s); \
    fn_1_20E24(&s->root); \
    OpDelete(a);

/* map<s32, set>::erase(subtree). */
void fn_1_1E264(EVMAP *m, EVNODE *n)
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
        EV_ERASE_A(a1, b11, c111, c112, b12, c121, c122)
    }
    if (n->right != 0) {
        a2 = n->right;
        EV_ERASE_A(a2, b21, c211, c212, b22, c221, c222)
    }
    mc = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
#define s (&n->pair.set)
                rp0 = &s->root;
                rp = rp0;
                if (*rp != 0) {
                    rr0 = (FNNODE **)fn_1_20E2C(&s->root);
                    rr = rr0;
                    root = *rr;
                    FN_ERASE_A(root, sb1, sc11, sc12, sb2, sc21, sc22)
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
    OpDelete(n);
}

/* fn_1_1EA2C <- m784DLL:fn_1_17798 (100%) */
void *fn_1_1EA2C(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_1EA34 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_1EA34(void *p)
{
    return p;
}

/* fn_1_1EA38 <- m784DLL:fn_1_177A4 (100%) */
void *fn_1_1EA38(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_1EA40 <- m784DLL:fn_1_177AC (100%) */
void *fn_1_1EA40(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_1EA44 <- m737DLL:fn_1_23A9C (93%) */
REGINS *fn_1_1EA44(REGINS *out, REGMAP_737 *m, REGPAIR_737 *pair)
{
    REGNODE_737 *pred = NULL;
    REGNODE_737 **ra = &m->root;
    REGNODE_737 *parent = (REGNODE_737 *)ra;
    u8 left;
    u8 upd;
    REGNODE_737 **cr = &m->root;
    REGNODE_737 **cr2 = cr;
    REGNODE_737 *cur = *cr2;
    REGNODE_737 *volatile vt;
    REGNODE_737 *volatile vp;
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
        cur = fn_1_1F3A0(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_1412 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_1413 & 0xFF); /* MATCH HACK */
    return out;
}

#pragma dont_inline on
/* fn_1_1EB98 <- m784DLL:fn_1_17904 (100%) */
void fn_1_1EB98(void *pv, u8 *a, u8 *b)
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

/* fn_1_1EBD8 <- m784DLL:fn_1_17944 (98%) */
void fn_1_1EBD8(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1EBD8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EBD8(s, (c)->right);      }      fn_1_20E60(fn_1_1EA34(s), &(c)->key);      fn_1_20E38(fn_1_1EA2C((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1EBD8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EBD8(s, (c)->right);      }      fn_1_20E60(fn_1_1EA34(s), &(c)->key);      fn_1_20E38(fn_1_1EA2C((void *)((FNSET *)s)), (c), 1);      }      fn_1_1EA34(s);      fn_1_1EA2C((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1EBD8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EBD8(s, (c)->right);      }      fn_1_20E60(fn_1_1EA34(s), &(c)->key);      fn_1_20E38(fn_1_1EA2C((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1EBD8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EBD8(s, (c)->right);      }      fn_1_20E60(fn_1_1EA34(s), &(c)->key);      fn_1_20E38(fn_1_1EA2C((void *)((FNSET *)s)), (c), 1);      }      fn_1_1EA34(s);      fn_1_1EA2C((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_20E28(s);      fn_1_20E24(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1EBD8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EBD8(s, (c)->right);      }      fn_1_20E60(fn_1_1EA34(s), &(c)->key);      fn_1_20E38(fn_1_1EA2C((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1EBD8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EBD8(s, (c)->right);      }      fn_1_20E60(fn_1_1EA34(s), &(c)->key);      fn_1_20E38(fn_1_1EA2C((void *)((FNSET *)s)), (c), 1);      }      fn_1_1EA34(s);      fn_1_1EA2C((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1EBD8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EBD8(s, (c)->right);      }      fn_1_20E60(fn_1_1EA34(s), &(c)->key);      fn_1_20E38(fn_1_1EA2C((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1EBD8(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1EBD8(s, (c)->right);      }      fn_1_20E60(fn_1_1EA34(s), &(c)->key);      fn_1_20E38(fn_1_1EA2C((void *)((FNSET *)s)), (c), 1);      }      fn_1_1EA34(s);      fn_1_1EA2C((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_20E28(s);      fn_1_20E24(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#pragma dont_inline off
/* fn_1_1F038 <- m784DLL:fn_1_17DA4 (91%) */
FNINS *fn_1_1F038(FNINS *out, FNSET *s, M784FUNCTOR **key)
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
        cur = fn_1_1F4E0(s, parent, left, upd, key);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_1410 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_1411 & 0xFF); /* MATCH HACK */
    return out;
}

#pragma dont_inline on
/* fn_1_1F174 <- m737DLL:fn_1_1E0C0 (94%) */
FNSET_737 *fn_1_1F174(FNSET_737 *dst, FNSET_737 *src)
{
    FNNODE_737 **volatile tr;
    u32 volatile t18;
    FNNODE_737 **volatile t14;
    FNNODE_737 **volatile t10;
    FNNODE_737 **volatile tx;
    u32 volatile t8;
    FNNODE_737 *x;
    u32 *par;
    FNNODE_737 **pbeg;
    FNNODE_737 **xr;
    FNNODE_737 **sc;
    FNNODE_737 **sp;
    FNNODE_737 **rp;
    FNNODE_737 **pp;
    FNNODE_737 **pb;
    u32 rv;
    FNNODE_737 *y;
    FNNODE_737 *cr;
    FNNODE_737 *sroot;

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
        *rp = fn_1_1F62C(dst, sroot);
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
        *pb = (FNNODE_737 *)t8;
    }
    return dst;
}

/* fn_1_1F278 <- m784DLL:fn_1_17FE4 (100%) */
void fn_1_1F278(FNSET *s, u8 *a, u8 *b)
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
/* fn_1_1F2B8 <- m781DLL:fn_1_180D0 (90%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_1F2B8 {
extern "C" __iterator fn_1_1F2B8(__ptr_set *self, const u32 &key)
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
/* fn_1_1F3A0 <- m784DLL:fn_1_1810C (89%) */
EVNODE *fn_1_1F3A0(EVMAP *m, EVNODE *parent, volatile u8 left, volatile u8 upd, EVPAIR *volatile pair)
{
    EVNODE *nn;
    EVNODE *nn2;
    EVNODE *nn3;
    s32 maxn = -1;
    EVMAP *ms = m;
    u32 sz = ms->size;

    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1443);
        fn_800F6464();
    }
    {
        EVNODE **ra = &m->root;
        EVNODE **volatile rp0 = ra; /* MATCH HACK */
    }
    nn = OpNew(0x1C);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_1429);
        fn_800F6464();
    }
    nn2 = nn;
    nn3 = nn2;
    {
        EVMAP *ma = m;

        fn_1_20EB8(ma, &nn3->pair, pair);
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

        fn_1_189B8((SPRNODE *)nn3, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        EVNODE **bp = &m->begin;

        *bp = nn3;
    }
    return nn3;
}

/* fn_1_1F4E0 <- m784DLL:fn_1_1824C (87%) */
FNNODE *fn_1_1F4E0(FNSET *s, FNNODE *parent, u8 left, u8 upd, M784FUNCTOR **key)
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
    M784FUNCTOR **dst;
    FNNODE **rq;
    FNNODE **volatile tv;
    M784FUNCTOR **volatile dv;

    sc = s;
    sz = sc->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1443);
        fn_800F6464();
    }
    t0 = (FNNODE **)&s->root;
    tv = t0;
    nn = OpNew(0x10);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_1429);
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
    fn_1_189B8((SPRNODE *)nn2, (SPRNODE *)*rp);
    if (upd != 0) {
        bp = &s->begin;
        *bp = nn2;
    }
    return nn2;
}

#pragma dont_inline off
/* fn_1_1F62C <- m783DLL:fn_1_1B554 (91%) */
/* Copies a listener set subtree. */
typedef struct M761Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M761PTMF;
typedef struct M761Bound_s {
    /* 0x0 */ M761PTMF mfn;
    /* 0xC */ void *obj;
} M761BOUND;
typedef struct M761Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M761BOUND bound;
} M761FUNCTOR;
FNNODE_783 *fn_1_1F62C(FNSET_783 *dst, FNNODE_783 *src)
{
    FNNODE_783 **volatile vc4;
    FNNODE_783 *volatile vc0;
    FNNODE_783 *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M761FUNCTOR **volatile vb0;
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
    M761FUNCTOR **volatile v80;
    M761FUNCTOR **volatile v7c;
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
    M761FUNCTOR **volatile v50;
    M761FUNCTOR **volatile v4c;
    FNNODE_783 *volatile v48;
    FNNODE_783 **volatile v44;
    FNNODE_783 **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M761FUNCTOR ***volatile v30;
    FNNODE_783 *volatile v2c;
    FNNODE_783 **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M761FUNCTOR ***volatile v18;
    FNNODE_783 *volatile v14;
    M761FUNCTOR **volatile v10;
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
    vbc = OpNew(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_1429);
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
            fn_1_2205C(lbl_1_data_1429);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_20FC8(fn_1_1EA2C(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_1F62C(dst, ls1->left);
                fn_1_1FDA4(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_1F62C(dst, ls1->right);
                fn_1_1FDA4(&c3a->right->parent, (u32)c3a);
            }
            fn_1_20F94(fn_1_1EA34(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1FD48(c3a, fn_1_1FD74(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_20FC8(fn_1_1EA2C(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_1F62C(dst, ls2->left);
                fn_1_1FDA4(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_1F62C(dst, ls2->right);
                fn_1_1FDA4(&c3b->right->parent, (u32)c3b);
            }
            fn_1_20F94(fn_1_1EA34(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1FD48(c3b, fn_1_1FD74(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1EA34(dst);
        if ((v80 = fn_1_22054(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M761FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1FD74(s2a);
        v2c = v78 = p2a;
        fn_1_1FD1C(&v78->parent, v0b != 0);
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
            fn_1_2205C(lbl_1_data_1429);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_20FC8(fn_1_1EA2C(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_1F62C(dst, ls3->left);
                fn_1_1FDA4(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_1F62C(dst, ls3->right);
                fn_1_1FDA4(&c3c->right->parent, (u32)c3c);
            }
            fn_1_20F94(fn_1_1EA34(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1FD48(c3c, fn_1_1FD74(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_20FC8(fn_1_1EA2C(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_1F62C(dst, ls4->left);
                fn_1_1FDA4(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_1F62C(dst, ls4->right);
                fn_1_1FDA4(&c3d->right->parent, (u32)c3d);
            }
            fn_1_20F94(fn_1_1EA34(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1FD48(c3d, fn_1_1FD74(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1EA34(dst);
        if ((v50 = fn_1_22054(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M761FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1FD74(s2b);
        v14 = v48 = p2b;
        fn_1_1FD1C(&v48->parent, v0a != 0);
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
/* fn_1_1FD1C <- m784DLL:fn_1_18A88 (100%) */
void fn_1_1FD1C(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

/* fn_1_1FD48 <- m784DLL:fn_1_18AB4 (100%) */
void fn_1_1FD48(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

/* fn_1_1FD74 <- m784DLL:fn_1_18AE0 (100%) */
u8 fn_1_1FD74(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

/* fn_1_1FDA4 <- m784DLL:fn_1_18B10 (100%) */
void fn_1_1FDA4(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

/* fn_1_1FDB8 <- m725DLL:fn_1_22384 (96%) */
/* MATCH HACK */
void fn_1_1FDB8(FNSET *s, FNNODE **it)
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
    fn_1_1FEF4(node, *r);
    OpDelete(node);
    (void)node; /* MATCH HACK */
    sp = &s->size;
    (*sp)--;
}

#pragma dont_inline off
/* fn_1_1FEF4 <- m725DLL:fn_1_224C0 (77%) */
/* fn_1_1FEF4 <- m781DLL:fn_1_18D0C (77%) */
#pragma cplusplus on
extern "C" void fn_1_1FEF4(FNNODE *z, FNNODE *root)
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

#pragma dont_inline on
/* fn_1_20CD4 <- m784DLL:fn_1_19A40 (100%) */
EVPAIR *fn_1_20CD4(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1F174(dst, set);
    return self;
}

#pragma dont_inline off
/* fn_1_20D2C <- m784DLL:fn_1_19A98 (100%) */
void *fn_1_20D2C(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_1EBD8(S, *q);
            }
        }
        if (del > 0) {
            OpDelete(S);
        }
    }
    return S;
#undef S
}

#pragma dont_inline reset
/* fn_1_20DB0 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_20DB0(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_20E0C <- m784DLL:fn_1_19BD0 (100%) */
f32 fn_1_20E0C(f32 x)
{
    return lbl_1_rodata_C38 * x;
}

/* fn_1_20E24 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_20E24(void *p)
{
}

/* fn_1_20E28 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_20E28(void *p)
{
}

/* fn_1_20E2C <- m784DLL:fn_1_19BF0 (100%) */
void *fn_1_20E2C(void *p)
{
    return p;
}

/* fn_1_20E30 <- m784DLL:fn_1_19BF4 (100%) */
void fn_1_20E30(void *p)
{
}

/* fn_1_20E34 <- m784DLL:fn_1_19BF8 (100%) */
void fn_1_20E34(void *p)
{
}

/* fn_1_20E38 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_20E38(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_20E60 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_20E60(void *alloc, void *p)
{
}

/* fn_1_20E64 <- m784DLL:fn_1_19C28 (100%) */
void fn_1_20E64(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_20E8C <- m784DLL:fn_1_19C50 (100%) */
void fn_1_20E8C(void *alloc, void *elem)
{
    fn_1_1CF50(elem, -1);
}

/* fn_1_20EB8 <- m784DLL:fn_1_19C7C (100%) */
void fn_1_20EB8(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_20F0C(p, srcv);
    }
}

/* fn_1_20F0C <- m784DLL:fn_1_19CD0 (100%) */
EVPAIR *fn_1_20F0C(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_20F58(&dst->set, &src->set);
    return dst;
}

/* fn_1_20F58 <- m784DLL:fn_1_19D1C (100%) */
FNSET *fn_1_20F58(FNSET *dst, FNSET *src)
{
    fn_1_1F174(dst, src);
    return dst;
}

/* fn_1_20F94 <- m784DLL:fn_1_19D58 (100%) */
void fn_1_20F94(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

/* fn_1_20FC8 <- m784DLL:fn_1_19D8C (100%) */
void *fn_1_20FC8(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1429);
        fn_800F6464();
    }
    return p;
}

/* fn_1_2102C <- m784DLL:fn_1_19DF0 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_2102C(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_210B8(v);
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

#pragma dont_inline off
/* fn_1_210B8 <- m784DLL:fn_1_19E7C (95%) */
void fn_1_210B8(M784VEC *vp)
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

/* fn_1_21114 <- m783DLL:fn_1_1D094 (92%) */
/* vector<M783QENT> range construction: allocate and copy [first, last). */
void fn_1_21114(M783PQ *q, M783QENT *first, M783QENT *volatile last, u8 *a)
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
        fprintf(&__files[2], lbl_1_data_1414);
        fn_800F6464();
    }
    if (n != 0) {
        pd = &q->data;
        qa = q;
        qb = qa;
        buf = OpNew(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_1429);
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
#define QCONS_IT(a1, a2, a3, a4, d, p, s) \
    a1 = (p); \
    a2 = a1; \
    if (a2 != 0) { \
        d = a2; \
        d->msg = (s)->msg; \
        d->time = (s)->time; \
        a3 = d; \
        a4 = a3; \
        a2 = a4; \
    }

/* fn_1_21294 <- m783DLL:fn_1_1D214 (90%) */
/* vector<M783QENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_21294(M761QVEC *v, M783QENT *volatile pos, u32 n, M783QENT *val)
{
    M761QVEC tmp;
    volatile u32 maxn;
    volatile s32 after;
    M783QENT *volatile p3;
    volatile u32 newCount;
    M783QENT *volatile oldEnd;
    volatile u32 k;
    M761QVEC *volatile vv4;
    M761QVEC *volatile tpx;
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
    M761QVEC *volatile vv;
    volatile u32 m0;
    volatile u32 m1;
    volatile u32 m2;
    M761QVEC *volatile v2;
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
    M761QVEC *volatile v3;
    M761QVEC *volatile vv4a;
    M761QVEC *volatile v5;
    M761QVEC *volatile v6;
    volatile u32 cp1;
    M761QVEC *volatile tp;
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
        fprintf(&__files[2], lbl_1_data_145E);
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
                QCONS_IT(a1, a2, a3, a4, d1, p, val)
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                QCONS_IT(b1, b2, b3, b4, dB1, p, q)
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            p3 = end;
            while (q2 < end) {
                QCONS_IT(c1, c2, c3, c4, dB2, p3, q2)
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
        nbuf = OpNew(cap << 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_1429);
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
            QCONS_IT(r1, r2, r3, r4, dR1, pn, q3)
            q3++;
            pn++;
            tmp.count++;
        }
        while (n != 0) {
            QCONS_IT(s1, s2, s3, s4, dR2, pn, val)
            pn++;
            n--;
            tmp.count++;
        }
        while (q3 < oldEnd) {
            QCONS_IT(u1, u2, u3, u4, dR3, pn, q3)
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
            OpDelete(dd);
        }
    }
}

#pragma dont_inline on
/* fn_1_21998 <- m784DLL:fn_1_1A75C (95%) */
/* pop: pop_heap then drop the last element. */
void fn_1_21998(M784VEC *qv)
{
#define Q ((M784PQ *)qv)
    M784QENT *e;
    M784QENT **pd;
    M784QENT **pd2;
    M784QENT **pd3;
    u8 *pc;
    M784QENT *last;
    M784QENT *first;
    u8 c;

    c = Q->cmp;
    pc = &c;
    pd = &Q->data;
    last = *pd + Q->count;
    pd2 = &Q->data;
    first = *pd2;
    fn_1_21CBC(first, last, pc);
    pd3 = &Q->data;
    e = *pd3 + --Q->count;
    e = e; /* MATCH HACK */
#undef Q
}

/* fn_1_21A1C <- m783DLL:fn_1_1D99C (100%) */
void fn_1_21A1C(M783PQ *qv, M783QENT *volatile ent)
{
    M783QENT **pd = &qv->data;
    M783QENT *end = *pd + qv->count;
    u8 c;
    u8 *pc;
    M783QENT **pd2;
    M783QENT *last;
    M783QENT **pd3;
    M783QENT *first;

    fn_1_21294(qv, end, 1, ent);
    c = qv->cmp;
    pc = &c;
    pd2 = &qv->data;
    last = *pd2 + qv->count;
    pd3 = &qv->data;
    first = *pd3;
    fn_1_21B94(first, last, pc);
}

/* fn_1_21AB0 <- m783DLL:fn_1_1DA30 (95%) */
/* Event queue construction from another queue: copy the range, then make_heap. */
void *fn_1_21AB0(M783PQ *v, u8 *volatile cmp, M783PQ *src)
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
    fn_1_21114(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_21DE0(mfirst, mlast, pc2);
    return v;
}

#pragma dont_inline off
/* fn_1_21B94 <- m784DLL:fn_1_1A958 (99%) */
/* push_heap. */
void fn_1_21B94(M784QENT *first, M784QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M784QENT *pp;
    M784QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M784QENT tmp;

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

/* fn_1_21CBC <- m783DLL:fn_1_1DC3C (100%) */
/* pop_heap. */
void fn_1_21CBC(M783QENT *first, M783QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M783QENT t2;
    M783QENT t1;
    u8 *pc;

    if (n >= 2) {
        last--;
        if (n == 2) {
            QENT_TMP_783(t1, first)
            QENT_COPY(first, last)
            QENT_COPY(last, &t1)
        } else {
            n--;
            QENT_TMP_783(t2, last)
            QENT_COPY(last, first)
            c = *cmp;
            pc = &c;
            fn_1_21F68(first, n, 0, &t2, pc);
        }
    }
}

/* fn_1_21DE0 <- m784DLL:fn_1_1ABA4 (94%) */
/* make_heap. */
/* Sift-down call with the comparator copy. */
static inline void M761HeapAdjust(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_21F68((M783QENT *)first, len, hole, (M783QENT *)val, pc);
}

void fn_1_21DE0(M784QENT *first, M784QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M784QENT *pp;
    M784QENT *cr;
    M784QENT *cl;
    s32 ci;
    s32 child;
    M784QENT *cp;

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
                M784QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M761HeapAdjust(first, n, child, &tmp, *cmp);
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

/* fn_1_21F68 <- m783DLL:fn_1_1DEE8 (99%) */
/* adjust_heap (sift down), the comparator is unused. */
void fn_1_21F68(M783QENT *first, s32 len, s32 hole, M783QENT *val, u8 *cmp)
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
/* fn_1_22054 <- m784DLL:fn_1_1AE18 (100%) */
void *fn_1_22054(s32 size, void *p)
{
    return p;
}

/* fn_1_2205C <- m784DLL:fn_1_1AE20 (100%) */
/* Print the message and abort (allocation failure). */
void fn_1_2205C(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

/* fn_1_22098 <- m782DLL:fn_1_184BC (99%) */
/* Broadcaster ctor: listener base, then a new empty map. */
M782BCAST *fn_1_22098(M782BCAST *b, s32 arg)
{
    fn_1_1D834(b);
    b->vtbl = &lbl_1_data_1480;
    {
        void *p = OpNew(0x10);
        void *mp;

        if (p != 0) {
            u8 c2;
            u8 c1;
            BCMAP *self = p;
            BCMAP *res;
            BCMAP *base = self;

            fn_1_22BB8(base, &c1, &c2);
            res = self;
            p = res;
        }
        mp = p;
        b->tree = (BCMAP *)mp;
    }
    fn_1_1D93C(b, arg);
    return b;
}

/* fn_1_2212C <- m737DLL:fn_1_21078 (99%) */
#pragma cplusplus on
extern "C" M751LISTENER *fn_1_2212C(M751LISTENER *self, s16 del)
{
    if (self != 0) {
        BCMAP *m;

        self->vtbl = (void *)&lbl_1_data_1480;
        {
            BCNODE *b0;
            BCNODE **pend;
            BCMAP *t = (BCMAP *)self->map;
            BCMAP *tt = t;
            BCNODE *volatile it;
            BCNODE *volatile end;
            BCNODE *volatile btmp;
            BCNODE *volatile etmp;
            BCNODE **pbeg;
            BCNODE **pend0;
            void *obj;

            pbeg = &tt->begin;
            b0 = *pbeg;
            btmp = b0;
            it = btmp;
            pend0 = (BCNODE **)&tt->root;
            pend = pend0;
            etmp = (BCNODE *)pend;
            end = etmp;
            while (it != end) {
                BCPAIR *pr = &it->pair;

                obj = pr->f;
                if (obj != 0) {
                    obj = ((M751V0 *)obj)->Dtor(1);
                }
                fn_1_1E1AC((void *)&it);
            }
        }
        if ((void *)&self->map != 0) {
            m = (BCMAP *)self->map;
            if (m != 0) {
                if (m != 0) {
                    if (m != 0) {
                        BCNODE **pr0 = &m->root;
                        BCNODE **pr = pr0;
                        BCNODE **pr2;
                        BCNODE **pr20;

                        if (*pr != 0) {
                            pr20 = &m->root;
                            pr2 = pr20;
                            fn_1_22678((FNSET *)m, (FNNODE *)*pr2);
                        }
                    }
                }
                OpDelete(m);
            }
        }
        fn_1_1D850(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset
#pragma cplusplus reset

/* fn_1_2226C <- m782DLL:fn_1_18690 (99%) */
/* Register functor f under key. */
void fn_1_2226C(M782BCAST *b, M782FUNCTOR *f, s32 key)
{
    BCPAIR pair;
    BCMAP *mp;
    BCMAP *m;
    BCNODE *out;

    pair.key = key;
    pair.f = f;
    m = b->tree;
    mp = m;
    fn_1_22AE4(&out, mp, &pair);
}

/* fn_1_222D4 <- m782DLL:fn_1_186F8 (90%) */
/* Call every listener registered for the event's key. */
#pragma cplusplus on
extern "C" void fn_1_222D4(M751LISTENER *b, s32 *ev)
{
    BCMAP *m = (BCMAP *)b->map;
    BCMAP *mp = m;
    BCNODE *volatile it;
    BCNODE *volatile end;
    BCNODE *lo;
    BCNODE *hi;

    fn_1_22548(&lo, mp, ev + 1);
    it = lo;
    fn_1_225E0(&hi, mp, ev + 1);
    end = hi;
    while (it != end) {
        BCPAIR *pr = &it->pair;

        ((M751VFunctor *)pr->f)->Call(ev);
        fn_1_1E1AC((BCNODE **)&it);
    }
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_2237C <- m782DLL:fn_1_187A0 (100%) */
/* Pointer holder dtor: free the map the holder points to. */
void *fn_1_2237C(void **pp, s16 del)
{
    if (pp != 0) {
        SPRMAP *m = *pp;

        if (m != 0) {
            if (m != 0) {
                if (m != 0) {
                    SPRNODE **p = SprRoot(m);

                    if (*p != 0) {
                        SPRNODE **q = SprRoot(m);

                        fn_1_22678(m, *q);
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

/* fn_1_2241C <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_2241C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_22678(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_224A0 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_224A0(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_224C8 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_224C8(void *alloc, void *p)
{
}

#pragma dont_inline off
/* fn_1_224CC <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_224CC(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_22678(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_22548 <- m782DLL:fn_1_1896C (92%) */
/* lower_bound(key). */
void fn_1_22548(BCNODE **out, BCMAP *m, s32 *key)
{
    u8 *volatile c;
    BCNODE *cur;
    BCNODE *best;
    BCNODE **rp;
    BCNODE **o2;
    BCNODE **ra;
    BCNODE **ba;
    u8 *cp;
    BCNODE **o1;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (BCNODE *)ba;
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

/* fn_1_225E0 <- m782DLL:fn_1_18A04 (92%) */
/* upper_bound(key). */
void fn_1_225E0(BCNODE **out, BCMAP *m, s32 *key)
{
    u8 *volatile c;
    BCNODE *cur;
    BCNODE *best;
    BCNODE **rp;
    BCNODE **o2;
    BCNODE **ra;
    BCNODE **ba;
    u8 *cp;
    BCNODE **o1;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (BCNODE *)ba;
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

#pragma dont_inline on
/* fn_1_22678 <- m784DLL:fn_1_17944 (98%) */
void fn_1_22678(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22678(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22678(s, (c)->right);      }      fn_1_224C8(fn_1_22AE0(s), &(c)->key);      fn_1_224A0(fn_1_22AD8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22678(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22678(s, (c)->right);      }      fn_1_224C8(fn_1_22AE0(s), &(c)->key);      fn_1_224A0(fn_1_22AD8((void *)((FNSET *)s)), (c), 1);      }      fn_1_22AE0(s);      fn_1_22AD8((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22678(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22678(s, (c)->right);      }      fn_1_224C8(fn_1_22AE0(s), &(c)->key);      fn_1_224A0(fn_1_22AD8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22678(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22678(s, (c)->right);      }      fn_1_224C8(fn_1_22AE0(s), &(c)->key);      fn_1_224A0(fn_1_22AD8((void *)((FNSET *)s)), (c), 1);      }      fn_1_22AE0(s);      fn_1_22AD8((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_22D64(s);      fn_1_22D60(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22678(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22678(s, (c)->right);      }      fn_1_224C8(fn_1_22AE0(s), &(c)->key);      fn_1_224A0(fn_1_22AD8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22678(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22678(s, (c)->right);      }      fn_1_224C8(fn_1_22AE0(s), &(c)->key);      fn_1_224A0(fn_1_22AD8((void *)((FNSET *)s)), (c), 1);      }      fn_1_22AE0(s);      fn_1_22AD8((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_22678(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22678(s, (c)->right);      }      fn_1_224C8(fn_1_22AE0(s), &(c)->key);      fn_1_224A0(fn_1_22AD8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_22678(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_22678(s, (c)->right);      }      fn_1_224C8(fn_1_22AE0(s), &(c)->key);      fn_1_224A0(fn_1_22AD8((void *)((FNSET *)s)), (c), 1);      }      fn_1_22AE0(s);      fn_1_22AD8((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_22D64(s);      fn_1_22D60(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* fn_1_22AD8 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_22AD8(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_22AE0 <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_22AE0(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_22AE4 <- m782DLL:fn_1_18F08 (93%) */
/* Broadcaster map: insert a (key, functor) pair (duplicates allowed); *out = the new node. */
void fn_1_22AE4(BCNODE **out, BCMAP *m, BCPAIR *pair)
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
    nn = fn_1_22BF8(m, parent, left, upd, pair);
    *out = nn;
    po = out;
    po2 = po;
    (void)po2; /* MATCH HACK */
    (void)po2; /* MATCH HACK */
}

/* fn_1_22BB8 <- m784DLL:fn_1_1CD98 (100%) */
void fn_1_22BB8(REGMAP *m, u8 *a, u8 *b)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *a;
    {
        REGNODE *r = (REGNODE *)&m->root;
        REGNODE **bp = &m->begin;

        *bp = r;
    }
}

#pragma dont_inline on
/* fn_1_22BF8 <- m737DLL:fn_1_23D98 (99%) */
SPRNODE *fn_1_22BF8(SPRCACHE *m, SPRNODE *parent, volatile u8 left, volatile u8 upd, SPRPAIR *pair)
{
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    SPRCACHE *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_1490);
        fn_800F6464();
    }
    {
        SPRNODE **ra = &m->root;
        SPRNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_14AB);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;
        SPRPAIR *d = dst;

        if (d != 0) {
            SPRPAIR *d2 = d;
            SPRPAIR *volatile r1;
            SPRPAIR *volatile r2;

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
        SPRNODE **volatile rp = &m->root;
        SPRNODE **r = rp;

        fn_1_189B8(n3, *r);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* fn_1_22D60 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_22D60(void *p)
{
}

/* fn_1_22D64 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_22D64(void *p)
{
}

/* fn_1_22D68 <- m783DLL:fn_1_1E018 (100%) */
/* Base object ctor: list node, vtable data_14B0, type key, registers in the registry (bss_2C). */
M783OBJ *fn_1_22D68(M783OBJ *thisP, s32 volatile type)
{
    M783OBJ *base = thisP;
    M783REG *tmp;
    M783REG *reg;

    fn_1_25408((void **)base);
    thisP->vtbl = (void **)lbl_1_data_14C8;
    thisP->type = type;
    tmp = (M783REG *)lbl_1_bss_34;
    reg = tmp;
    fn_1_231EC(reg, thisP);
    return thisP;
}

#pragma dont_inline off
/* fn_1_22DEC <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_22DEC(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_25414((LNODE_784 *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_22E44 <- m783DLL:fn_1_1E0F4 (100%) */

void *fn_1_22E44(void *obj, s16 del)
{
#define thisP ((M783OBJ *)obj)
    if (thisP != 0) {
        thisP->vtbl = (void **)lbl_1_data_14C8;
        if (thisP != 0) {
            fn_1_25414((LNODE_783 *)thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#undef thisP

/* fn_1_22EB0 <- m783DLL:fn_1_1E160 (100%) */
/* Registry ctor (singleton bss_2C): three empty maps, object type -> list head, pre hooks, post hooks. */
void *fn_1_22EB0(M783REG *thisP)
{
    M783REG *self;
    M783TREE *pre;
    M783TREE *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_34 = thisP;
    self = thisP;
    fn_1_246A4(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_24CA4(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_24CA4(post, &postCmp[0], &postCmp[1]);
    return thisP;
}

#pragma dont_inline off
/* fn_1_22F3C <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_22F3C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_246E4(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_22FC0 <- m782DLL:fn_1_193E4 (95%) */
/* Registry dtor: delete every object of every key list, then the three maps. */
#pragma cplusplus on
/* LnEmpty for fn_1_22FC0. */
static u8 M751_RegListEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    (void)r; /* MATCH HACK */
    return r;
}

#pragma cplusplus on
extern "C" void *fn_1_22FC0(void *obj, s16 volatile del)
{
#define self ((M784REG *)obj)
    REGNODE *it;
    REGNODE *volatile end;
    REGNODE *volatile b0;
    REGNODE *volatile e2;
    REGNODE *volatile e1;
    REGNODE *volatile e0;
    M751OBJ *volatile t1;
    M751OBJ *volatile t2;
    REGNODE **volatile p1;
    REGNODE **volatile q1;
    REGNODE **volatile p2;
    REGNODE **volatile q2;
    REGNODE **volatile p3;
    REGNODE **volatile q3;
    LNODE *head;
    LNODE *h2;
    M751OBJ *o;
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
            while (!M751_RegListEmpty(head)) {
                t1 = (M751OBJ *)head->prev;
                t2 = t1;
                o = t2;
                if (o != 0) {
                    o = (M751OBJ *)((M751V8 *)o)->Dtor(1);
                }
            }
            pp2 = &it->pair;
            (void)pbeg; /* MATCH HACK */
            (void)pp; /* MATCH HACK */
            h2 = (LNODE *)pp2->val;
            if (h2 != 0) {
                fn_1_25414((LNODE_784 *)h2, 0);
                OpDelete(h2);
            }
            fn_1_1E1AC(&it);
        }
        if (&self->post != 0) {
            if (&self->post != 0) {
                p1 = &self->post.root;
                p1r = p1;
                if (*p1r != 0) {
                    q1 = &self->post.root;
                    q1r = q1;
                    fn_1_246E4((FNSET *)&self->post, (FNNODE *)*q1r);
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
                    fn_1_246E4((FNSET *)&self->pre, (FNNODE *)*q2r);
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
                    fn_1_240E4((FNSET *)&self->types, (FNNODE *)*q3r);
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
#undef self
}
#pragma cplusplus reset
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_231EC <- m782DLL:fn_1_19610 (98%) */
/* Register an object in the list of its key (creating the list on first use). */
void fn_1_231EC(M784REG *reg, M751OBJ *obj)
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
    fn_1_23C60(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_25408(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_24550(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; /* MATCH HACK */
    fn_1_254CC((LNODE *)obj, lst);
}

/* fn_1_232D4 <- m783DLL:fn_1_1E584 (91%) */
/* Registry list callback: calls slot 3 of the object's vtable. */
#pragma cplusplus on
extern "C" void fn_1_232D4(void *volatile obj) /* MATCH HACK */
{
    ((M751V8 *)obj)->Update();
}
#pragma cplusplus reset

/* fn_1_23308 <- m783DLL:fn_1_1E5B8 (77%) */
/* Runs the pre hook of an object type, then the per-object callback over its list, then the post hook. */
#pragma cplusplus on
extern "C" void fn_1_23308(M784REG *reg, REGPAIR *pair)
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
    if (fn_1_238C0(key) != 0) {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_23FD8(&tmp, &reg->pre, &key);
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
            pv = (void **)&fn_1_23D6C((RMAP *)&reg->pre, &key)->val;
            ((void (*)(void))*pv)();
        }
        fn_1_2514C((M782LNODE *)pair->val, (void (*)(void *))fn_1_232D4);
        f0 = (REGNODE *)&reg->post.root;
        f1 = f0;
        end2 = f1;
        pf = &end2;
        fn_1_23FD8(&tmp2, &reg->post, &key);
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
            pw = (void **)&fn_1_23D6C((RMAP *)&reg->post, &key)->val;
            ((void (*)(void))*pw)();
        }
    }
}
#pragma cplusplus reset

/* fn_1_23474 <- m782DLL:fn_1_19898 (76%) */
/* Per frame: call (reg->*lbl_1_data_14D8.mfn)(&node->pair) for every key of the object map. */
#pragma cplusplus on
typedef void (M751Cls::*M751PMFARG)(void *);

extern "C" void fn_1_23474(void)
{
    M751BOUND b3;
    M751BOUND b2;
    M751BOUND b;
    M751DELEGATE m3;
    M751DELEGATE m1;
    M751DELEGATE m2;
    REGNODE *volatile it;
    REGNODE *volatile it0;
    REGNODE *volatile end;
    REGNODE *volatile end0;
    M784REG *volatile t1;
    M784REG *volatile t2;
    M751DELEGATE *volatile pm3;
    M751BOUND *volatile pb0;
    M751BOUND *volatile pb1;
    REGNODE *volatile e0;
    REGNODE *volatile *volatile pe1;
    REGNODE *volatile *volatile pi1;
    REGPAIR *volatile pp0;
    M784REG *reg;
    M751BOUND *pb;
    M751BOUND *pb2;
    REGNODE *volatile *pe;
    REGNODE *volatile *pe2;
    REGNODE **pbeg;
    REGNODE *volatile *pi;
    REGNODE *volatile *pi2;
    M784REG *ra;
    M784REG *rb;
    REGPAIR *pp;
    M784REG *rc;
    void *o;
    REGNODE *e1;
    REGNODE *b0;

    t1 = (M784REG *)lbl_1_bss_34;
    t2 = t1;
    reg = t2;
    m1 = *(M751DELEGATE *)&lbl_1_data_14D8;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rc = reg;
    *(M751DELEGATE *)&b.mfn = m3;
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
        (((M751Cls *)o)->*(*(M751PMFARG *)&b2.mfn))(pp);
        fn_1_1E1AC((REGNODE **)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset

/* fn_1_23624 <- m782DLL:fn_1_19A48 (86%) */
/* Set (or clear, with fn == 0) the pre callback of a key. */
void fn_1_23624(s32 key, void (*fn)(void))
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

    r1 = lbl_1_bss_34;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_23E94(&reg->pre, &key);
    } else {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_23FD8(&tmp, &reg->pre, &key);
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
            fn_1_24B50(&res, &reg->pre, &p2);
        } else {
            pv = (void **)&fn_1_23D6C(&reg->pre, &key)->val;
            *pv = fn;
        }
    }
}

/* fn_1_2372C <- m782DLL:fn_1_19B50 (86%) */
/* Same for the post callback. */
void fn_1_2372C(s32 key, void (*fn)(void))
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

    r1 = lbl_1_bss_34;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_23E94(&reg->post, &key);
    } else {
        e0 = (REGNODE *)&reg->post.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_23FD8(&tmp, &reg->post, &key);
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
            fn_1_24B50(&res, &reg->post, &p2);
        } else {
            pv = (void **)&fn_1_23D6C(&reg->post, &key)->val;
            *pv = fn;
        }
    }
}

/* fn_1_23834 <- m784DLL:fn_1_1B928 (99%) */
/* The list head of a type, or NULL. */
LNODE_784 *fn_1_23834(s32 key)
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

    a = lbl_1_bss_34;
    b = a;
    reg = b;
    fn_1_23C60((SPRNODE_781 * *)(&tmp), (SPRCACHE_781 *)((struct M782RMap_s *)reg), &key);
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

/* fn_1_238C0 <- m782DLL:fn_1_19CE4 (89%) */
/* Number of objects registered under a key. */
s32 fn_1_238C0(s32 key)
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
    tmp = lbl_1_bss_34;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_23C60(&found, &reg->types, &keyc);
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

/* fn_1_239B4 <- m782DLL:fn_1_19DD8 (90%) */
/* Collect the objects registered under a key into a vector. */
void fn_1_239B4(s32 key, M784INTVEC *out)
{
    struct { M782LNODE *n; } cur;
    RNODE *volatile end;
    RNODE *found;
    RNODE *volatile it;
    s32 keyc;
    M782LNODE *volatile t1;
    M782LNODE *volatile t2;
    M782LNODE *volatile hd;
    s32 *volatile pos;
    M782LNODE *volatile t1b;
    M782LNODE *volatile t2b;
    M782LNODE *q;
    M782LNODE *lst;
    M782LNODE *head;
    M782REG *tmp3;
    M782LNODE *q2;
    RPAIR *pp;
    s32 **pd;
    M782LNODE *hd2;
    M782REG *reg;
    M782REG *r23;
    RNODE *e2;
    M782REG *tmp;
    M782REG *tmp2;
    RNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_34;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_23C60(&found, &reg->objs, &keyc);
    it = found;
    r23 = tmp3;
    e1 = (RNODE *)&r23->objs.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        head = NULL;
    } else {
        pp = &it->pair;
        head = (M782LNODE *)pp->val;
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
/* fn_1_23AE4 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_23AE4(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_246E4(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_23B60 <- m784DLL:fn_1_FAD0 (100%) */
SPRCACHE *fn_1_23B60(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_240E4(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_23BE4 <- m784DLL:fn_1_1BCD8 (100%) */
REGMAP *fn_1_23BE4(REGMAP *m, s16 del)
{
    if (m != 0) {
        REGNODE **p = RegRoot(m);

        if (*p != 0) {
            REGNODE **q = RegRoot(m);

            fn_1_240E4(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_23C60 <- m781DLL:fn_1_104D4 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_23C60 {
extern "C" __iterator fn_1_23C60(__int_map *self, const s32 &key)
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

/* fn_1_23D6C <- m782DLL:fn_1_1A190 (89%) */
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
RPAIR *fn_1_23D6C(RMAP *m, s32 *key)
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
        return &fn_1_24E4C(m, parent, left, upd, RPairInit(&pair, key, (void **)&nv))->pair;
    }
    return &pred->pair;
}

/* fn_1_23E94 <- m782DLL:fn_1_1A2B8 (76%) */
/* map::erase(key): true if it was there. */
u8 fn_1_23E94(RMAP *m, s32 *key)
{
    RITER res2;
    RITER res;
    RITER endit;
    RITER it;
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
    RITER *volatile pit;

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
    fn_1_24FB4(m, &pit->n);
    return 1;
}

/* fn_1_23FD8 <- m781DLL:fn_1_104D4 (85%) */
/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_23FD8 {
extern "C" __iterator fn_1_23FD8(__int_map *self, const s32 &key)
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
/* fn_1_240E4 <- m784DLL:fn_1_17944 (98%) */
void fn_1_240E4(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_240E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_240E4(s, (c)->right);      }      fn_1_252CC(fn_1_2454C(s), &(c)->key);      fn_1_252A4(fn_1_24544((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_240E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_240E4(s, (c)->right);      }      fn_1_252CC(fn_1_2454C(s), &(c)->key);      fn_1_252A4(fn_1_24544((void *)((FNSET *)s)), (c), 1);      }      fn_1_2454C(s);      fn_1_24544((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_240E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_240E4(s, (c)->right);      }      fn_1_252CC(fn_1_2454C(s), &(c)->key);      fn_1_252A4(fn_1_24544((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_240E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_240E4(s, (c)->right);      }      fn_1_252CC(fn_1_2454C(s), &(c)->key);      fn_1_252A4(fn_1_24544((void *)((FNSET *)s)), (c), 1);      }      fn_1_2454C(s);      fn_1_24544((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_25298(s);      fn_1_25294(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_240E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_240E4(s, (c)->right);      }      fn_1_252CC(fn_1_2454C(s), &(c)->key);      fn_1_252A4(fn_1_24544((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_240E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_240E4(s, (c)->right);      }      fn_1_252CC(fn_1_2454C(s), &(c)->key);      fn_1_252A4(fn_1_24544((void *)((FNSET *)s)), (c), 1);      }      fn_1_2454C(s);      fn_1_24544((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_240E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_240E4(s, (c)->right);      }      fn_1_252CC(fn_1_2454C(s), &(c)->key);      fn_1_252A4(fn_1_24544((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_240E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_240E4(s, (c)->right);      }      fn_1_252CC(fn_1_2454C(s), &(c)->key);      fn_1_252A4(fn_1_24544((void *)((FNSET *)s)), (c), 1);      }      fn_1_2454C(s);      fn_1_24544((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_25298(s);      fn_1_25294(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* fn_1_24544 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_24544(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_2454C <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_2454C(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_24550 <- m737DLL:fn_1_23A9C (93%) */
REGINS *fn_1_24550(REGINS *out, REGMAP_737 *m, REGPAIR_737 *pair)
{
    REGNODE_737 *pred = NULL;
    REGNODE_737 **ra = &m->root;
    REGNODE_737 *parent = (REGNODE_737 *)ra;
    u8 left;
    u8 upd;
    REGNODE_737 **cr = &m->root;
    REGNODE_737 **cr2 = cr;
    REGNODE_737 *cur = *cr2;
    REGNODE_737 *volatile vt;
    REGNODE_737 *volatile vp;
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
        cur = fn_1_24CE4(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_14E6 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_14E7 & 0xFF); /* MATCH HACK */
    return out;
}

/* fn_1_246A4 <- m784DLL:fn_1_1CD98 (100%) */
void fn_1_246A4(REGMAP *m, u8 *a, u8 *b)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *a;
    {
        REGNODE *r = (REGNODE *)&m->root;
        REGNODE **bp = &m->begin;

        *bp = r;
    }
}

#pragma dont_inline on
/* fn_1_246E4 <- m784DLL:fn_1_17944 (98%) */
void fn_1_246E4(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_246E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_246E4(s, (c)->right);      }      fn_1_252F8(fn_1_24B4C(s), &(c)->key);      fn_1_252D0(fn_1_24B44((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_246E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_246E4(s, (c)->right);      }      fn_1_252F8(fn_1_24B4C(s), &(c)->key);      fn_1_252D0(fn_1_24B44((void *)((FNSET *)s)), (c), 1);      }      fn_1_24B4C(s);      fn_1_24B44((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_246E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_246E4(s, (c)->right);      }      fn_1_252F8(fn_1_24B4C(s), &(c)->key);      fn_1_252D0(fn_1_24B44((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_246E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_246E4(s, (c)->right);      }      fn_1_252F8(fn_1_24B4C(s), &(c)->key);      fn_1_252D0(fn_1_24B44((void *)((FNSET *)s)), (c), 1);      }      fn_1_24B4C(s);      fn_1_24B44((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_252A0(s);      fn_1_2529C(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_246E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_246E4(s, (c)->right);      }      fn_1_252F8(fn_1_24B4C(s), &(c)->key);      fn_1_252D0(fn_1_24B44((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_246E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_246E4(s, (c)->right);      }      fn_1_252F8(fn_1_24B4C(s), &(c)->key);      fn_1_252D0(fn_1_24B44((void *)((FNSET *)s)), (c), 1);      }      fn_1_24B4C(s);      fn_1_24B44((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_246E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_246E4(s, (c)->right);      }      fn_1_252F8(fn_1_24B4C(s), &(c)->key);      fn_1_252D0(fn_1_24B44((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_246E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_246E4(s, (c)->right);      }      fn_1_252F8(fn_1_24B4C(s), &(c)->key);      fn_1_252D0(fn_1_24B44((void *)((FNSET *)s)), (c), 1);      }      fn_1_24B4C(s);      fn_1_24B44((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_252A0(s);      fn_1_2529C(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

/* fn_1_24B44 <- m784DLL:fn_1_17798 (100%) */
void *fn_1_24B44(void *p)
{
    return (u8 *)p + 4;
}

/* fn_1_24B4C <- m784DLL:fn_1_177A0 (100%) */
void *fn_1_24B4C(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_24B50 <- m737DLL:fn_1_23A9C (93%) */
REGINS *fn_1_24B50(REGINS *out, REGMAP_737 *m, REGPAIR_737 *pair)
{
    REGNODE_737 *pred = NULL;
    REGNODE_737 **ra = &m->root;
    REGNODE_737 *parent = (REGNODE_737 *)ra;
    u8 left;
    u8 upd;
    REGNODE_737 **cr = &m->root;
    REGNODE_737 **cr2 = cr;
    REGNODE_737 *cur = *cr2;
    REGNODE_737 *volatile vt;
    REGNODE_737 *volatile vp;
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
        cur = fn_1_24E4C(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_14E4 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_14E5 & 0xFF); /* MATCH HACK */
    return out;
}

/* fn_1_24CA4 <- m784DLL:fn_1_1CD98 (100%) */
void fn_1_24CA4(REGMAP *m, u8 *a, u8 *b)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *a;
    {
        REGNODE *r = (REGNODE *)&m->root;
        REGNODE **bp = &m->begin;

        *bp = r;
    }
}

#pragma dont_inline on
/* fn_1_24CE4 <- m737DLL:fn_1_23D98 (99%) */
REGNODE *fn_1_24CE4(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, REGPAIR *pair)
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
        fprintf(&__files[2], lbl_1_data_151F);
        fn_800F6464();
    }
    {
        REGNODE **ra = &m->root;
        REGNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_1505);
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
        REGNODE **volatile rp = &m->root;
        REGNODE **r = rp;

        fn_1_189B8((SPRNODE *)n3, (SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* fn_1_24E4C <- m737DLL:fn_1_23D98 (99%) */
REGNODE *fn_1_24E4C(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, REGPAIR *pair)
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
        fprintf(&__files[2], lbl_1_data_151F);
        fn_800F6464();
    }
    {
        REGNODE **ra = &m->root;
        REGNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_1505);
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
        REGNODE **volatile rp = &m->root;
        REGNODE **r = rp;

        fn_1_189B8((SPRNODE *)n3, (SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* fn_1_24FB4 <- m725DLL:fn_1_26908 (96%) */
/* MATCH HACK */
void fn_1_24FB4(REGMAP *m, REGNODE **it)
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
    fn_1_1FEF4((FNNODE *)node, (FNNODE *)*r);
    OpDelete(node);
    (void)node; /* MATCH HACK */
    sp = &m->size;
    (*sp)--;
}

#pragma dont_inline reset
/* fn_1_250F0 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_250F0(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_2514C <- m782DLL:fn_1_1B570 (100%) */
/* for_each over a circular list that tolerates the callback unlinking/relinking nodes: the nodes are
 * moved to a temporary list and put back one by one before f is called on them. */
void fn_1_2514C(M782LNODE *head, void (*f)(void *))
{
    if (!LEmpty(head)) {
        M782LNODE tmp;
        M782LNODE *t = &tmp;

        fn_1_25408(t);
        fn_1_254FC(head, &tmp);
        while (!LEmpty(&tmp)) {
            M782LNODE *a = tmp.next;
            M782LNODE *b = a;
            M782LNODE *n = b;

            fn_1_25478(n);
            fn_1_254CC(n, head);
            f(n);
        }
        fn_1_25414(&tmp, 0);
    }
}

/* fn_1_2523C <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_2523C(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_25414((LNODE_784 *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_25294 <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_25294(void *p)
{
}

/* fn_1_25298 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_25298(void *p)
{
}

/* fn_1_2529C <- m784DLL:fn_1_19BE8 (100%) */
void fn_1_2529C(void *p)
{
}

/* fn_1_252A0 <- m784DLL:fn_1_19BEC (100%) */
void fn_1_252A0(void *p)
{
}

/* fn_1_252A4 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_252A4(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_252CC <- m784DLL:fn_1_19C24 (100%) */
void fn_1_252CC(void *alloc, void *p)
{
}

/* fn_1_252D0 <- m784DLL:fn_1_19BFC (100%) */
void fn_1_252D0(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

/* fn_1_252F8 <- m784DLL:fn_1_19C24 (100%) */
void fn_1_252F8(void *alloc, void *p)
{
}

#pragma dont_inline off
/* fn_1_252FC <- m784DLL:fn_1_1D3F0 (100%) */
void *fn_1_252FC(M784HOOK *thisP)
{

    fn_1_26B1C((M784MODELREC *)thisP, fn_1_253C4);
    thisP->vtbl = lbl_1_data_1540;
    fn_1_27424((M784MODELREC *)thisP, thisP);
    return thisP;
}

/* fn_1_25350 <- m784DLL:fn_1_1D444 (100%) */
void *fn_1_25350(M784HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1540;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_26E9C((M784MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_253C4 <- m777DLL:fn_1_1ABA8 (93%) */
/* Draw hook: forwards to the owner stored in the model's hook data. */
#pragma cplusplus on
extern "C" void fn_1_253C4(HU3D_MODEL *model, Mtx *mtx)
{
    ((M751VHook *)model->hookData)->Draw(mtx);
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_25408 <- m784DLL:fn_1_1D4FC (100%) */
void fn_1_25408(LNODE_784 *n)
{

    n->next = n;
    n->prev = n;
}

/* fn_1_25414 <- m784DLL:fn_1_1D508 (100%) */
/* Unlink (and optionally delete). */
void *fn_1_25414(LNODE_784 *n, s16 del)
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

/* fn_1_25478 <- m784DLL:fn_1_1D56C (100%) */
/* Unlink and self-link. */
void fn_1_25478(LNODE_784 *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* fn_1_2549C <- m784DLL:fn_1_1D590 (100%) */
/* Insert n after pos. */
void fn_1_2549C(LNODE_784 *n, LNODE_784 *pos)
{
    LNODE_784 *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* fn_1_254CC <- m784DLL:fn_1_1D5C0 (100%) */
/* Insert n before pos. */
void fn_1_254CC(LNODE_784 *n, LNODE_784 *pos)
{
    LNODE_784 *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* fn_1_254FC <- m784DLL:fn_1_1D5F0 (100%) */
/* Moves every node of `this` before `other`. */
void fn_1_254FC(LNODE_784 *thisP, LNODE_784 *other)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LNODE_784 *o = other;
        LNODE_784 *first = thisP->next;
        LNODE_784 *last = thisP->prev;

        thisP->next = thisP;
        thisP->prev = thisP;
        first->prev = o->prev;
        last->next = o;
        o->prev->next = first;
        o->prev = last;
    }
}

/* fn_1_25584 <- m784DLL:fn_1_1D678 (100%) */
/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_25584(LNODE_784 *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE_784 *p;

        thisP->prev->next = NULL;
        n = (LSN *)fn_1_2563C(cmp, (M751LINKS *)thisP->next);
        thisP->next = (LNODE_784 *)n;
        p = thisP;
        while (n != 0) {
            ((LNODE_784 *)n)->prev = p;
            p = (LNODE_784 *)n;
            n = n->next;
        }
        thisP->prev = p;
        p->next = thisP;
    }
}

/* fn_1_2563C <- m784DLL:fn_1_1D730 (88%) */
#pragma cplusplus on
/* Sorts a 0-terminated chain by splitting it in two, sorting each half and merging them (MP6 sortChain). */
extern "C" M751LINKS *fn_1_2563C(LSNCMP cmp, M751LINKS *head)
{
    if (head == 0)
        return 0;
    if (static_cast<M751LsnNode_s *>(head)->next == 0)
        return head;
    M751LINKS *first = head;
    M751LINKS *second = (M751LINKS *)fn_1_25CE4((LSN *)first);
    first = fn_1_2563C(cmp, first);
    second = fn_1_2563C(cmp, second);
    return (M751LINKS *)fn_1_25D38(cmp, (LSN *)static_cast<M751LsnNode_s *>(first), (LSN *)static_cast<M751LsnNode_s *>(second));
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_25CE4 <- m784DLL:fn_1_1DDD8 (100%) */
LSN *fn_1_25CE4(LSN *a)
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

/* fn_1_25D38 <- m784DLL:fn_1_1DE2C (100%) */
LSN *fn_1_25D38(LSNCMP cmp, LSN *a, LSN *b)
{
    LNODE head; /* list links; the chain starts at head.next */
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
/* GameShell_ctor <- m784DLL:GameShell_ctor (100%) */
GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_38 = thisP;
    thisP->vtbl = &lbl_1_data_1550;
    thisP->mode = 0;
    thisP->retHis = 1;
    ThreadBaseNop();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

/* GameShell_dtor <- m784DLL:GameShell_dtor (98%) */
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_1550;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = lbl_1_bss_38;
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
            lbl_1_bss_38 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* GameShell_Start <- m745DLL:GameShell_Start (96%) */
#pragma cplusplus on
extern "C" void GameShell_Start(GAMESHELL *volatile shell, s32 objMax, s32 prio)
{
    OMOBJMAN *objMan = omInitObjMan((s16)objMax, prio);

    omGameSysInit(objMan);
    ((M761VObj *)shell)->v0C(objMan); /* setup */
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus reset

/* GameShell_StartActor <- m783DLL:fn_1_212A4 (95%) */
/* Shell start for actor minigames: the object manager comes from MgActorObjectSetup. */
#pragma cplusplus on
extern "C" void GameShell_StartActor(GAMESHELL *volatile shell)
{
    OMOBJMAN *objMan = MgActorObjectSetup();

    ((M761VObj *)shell)->v0C(objMan); /* setup */
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus reset

#pragma dont_inline off
/* GameShell_SetNoFade <- m784DLL:fn_1_20628 (100%) */
void GameShell_SetNoFade(void)
{
    lbl_1_bss_95 = 1;
}

#pragma dont_inline reset
#pragma dont_inline off
/* GameShell_ObjFunc <- m784DLL:GameShell_ObjFunc (100%) */
void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (lbl_1_bss_95 == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = GameShell_ExitObjFunc;
    } else {
        GAMESHELL *shell = ShellGet();

        GameShell_IsFinal(shell);
    }
}
#pragma dont_inline reset

/* GameShell_IsFinal <- m784DLL:GameShell_IsFinal (99%) */
#pragma cplusplus on
#pragma dont_inline off
extern "C" void GameShell_IsFinal(GAMESHELL *shell)
{
    s32 done;

    ((M761VObj *)shell)->v10(); /* update */
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
    (void)done; /* MATCH HACK */
    (void)done;
}

/* GameShell_ExitObjFunc <- m784DLL:GameShell_ExitObjFunc (99%) */
extern "C" void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        GameShell_IsFinal(shell);
        return;
    }
    ((M761VObj *)shell)->v14(); /* onExit */
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((M761VObj *)del)->vdtor(1);
    }
    CharModelKill(-1);
    if (lbl_1_bss_94 == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma dont_inline reset
#pragma cplusplus reset

#pragma dont_inline off
/* GameShell_WinnerAdd <- m783DLL:fn_1_2152C (99%) */
/* Adds a player to the first free winner slot. */
void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_38;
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

/* GameShell_IsWinner <- m783DLL:fn_1_215A0 (99%) */
/* True when the player is in the shell winner list. */
s32 GameShell_IsWinner(s32 player)
{
    s32 i;
    s32 *p;
    MGGAME *game;
    MGGAME *a;
    MGGAME *b;

    a = lbl_1_bss_38;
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

/* GameShell_MesStart <- m783DLL:fn_1_21614 (99%) */
void GameShell_MesStart(void)
{
    GAMESHELL *a = lbl_1_bss_38;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

/* GameShell_MesFinish <- m783DLL:fn_1_21674 (99%) */
void GameShell_MesFinish(void)
{
    GAMESHELL *a = lbl_1_bss_38;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

/* GameShell_MesDone <- m783DLL:fn_1_216D4 (89%) */
#pragma cplusplus on
extern "C" s32 GameShell_MesDone(void)
{
    GAMESHELL *shell;
    s32 done;
    GAMESHELL *a = lbl_1_bss_38;
    GAMESHELL *b = a;

    shell = b;
    done = 0;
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
/* GameShell_ShowResult <- m782DLL:fn_1_1C7B8 (92%) */
/* Show the result window: players are ranked by their GwPlayerConf group (lower first). */
void GameShell_ShowResult(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = lbl_1_bss_38;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_8C;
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
/* GameShell_ShowRecord <- m783DLL:fn_1_21930 (99%) */
/* Shows the record message (not in battle minigames). */
void GameShell_ShowRecord(s32 volatile record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = lbl_1_bss_38;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}

#pragma dont_inline reset
/* WipeFadeIn <- m784DLL:WipeFadeIn (100%) */
void WipeFadeIn(void)
{
    WipeCreate(1, 5, 60);
}

/* WipeFadeOut <- m784DLL:WipeFadeOut (100%) */
void WipeFadeOut(void)
{
    WipeCreate(2, 0, 60);
}

/* GameShell_Finish <- m784DLL:GameShell_Finish (100%) */
void GameShell_Finish(void)
{
    lbl_1_bss_94 = 1;
    omSysExitReq = 1;
}

/* fn_1_2677C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_2677C(void)
{
}

/* GameShell_FadeOutWait <- m784DLL:GameShell_FadeOutWait (100%) */
void GameShell_FadeOutWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

/* GameShell_FadeInWait <- m784DLL:GameShell_FadeInWait (100%) */
void GameShell_FadeInWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

/* fn_1_26840 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_26840(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_38 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_2689C <- m784DLL:fn_1_6FA8 (100%) */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_2689C(void)
{
    lbl_1_bss_88 = SecToFrames(2);
    lbl_1_bss_8C = (s32)SecToFramesF(lbl_1_rodata_D80[0]);
    lbl_1_bss_90 = (s32)SecToFramesF(lbl_1_rodata_D80[0]);
}

/* fn_1_2691C <- m784DLL:ThreadBaseNop (100%) */
void fn_1_2691C(void)
{
}

#pragma dont_inline off
/* fn_1_26920 <- m784DLL:fn_1_1EA14 (100%) */
/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_26920(M784MODELREC *thisP)
{
    if (lbl_1_bss_98 != 0) {
        fn_1_26EE4(thisP, 0x4000);
    }
    if (lbl_1_bss_99 != 0) {
        fn_1_26EE4(thisP, 0x40000040);
        fn_1_26EE4(thisP, 0x40000001);
    }
}

/* fn_1_2699C <- m784DLL:fn_1_1EA90 (100%) */
M784MODELREC *fn_1_2699C(M784MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_26920(thisP);
    return thisP;
}

/* fn_1_26A38 <- m784DLL:fn_1_1EB2C (100%) */
M784MODELREC *fn_1_26A38(M784MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_26A7C(thisP, dataNum);
    return thisP;
}

/* fn_1_26A7C <- m784DLL:fn_1_1EB70 (100%) */
void fn_1_26A7C(M784MODELREC *thisP, s32 dataNum)
{
    fn_1_26E9C(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_26920(thisP);
}

/* fn_1_26B1C <- m784DLL:fn_1_1EC10 (100%) */
void *fn_1_26B1C(M784MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_26920(thisP);
    return thisP;
}

/* fn_1_26BB8 <- m784DLL:fn_1_1ECAC (100%) */
/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_26BB8(s32 n)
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

/* fn_1_26C24 <- m784DLL:fn_1_1ED18 (100%) */
M784MODELREC *fn_1_26C24(M784MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_26BB8(kind));

    thisP->model = id;
    fn_1_26920(thisP);
    return thisP;
}

/* fn_1_26D38 <- m784DLL:fn_1_1EE2C (100%) */
/* Copy constructor: link to the source model. */
M784MODELREC *fn_1_26D38(M784MODELREC *thisP, M784MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_26920(thisP);
    return thisP;
}

/* fn_1_26DE8 <- m784DLL:fn_1_1EEDC (100%) */
M784MODELREC *fn_1_26DE8(M784MODELREC *thisP, M784MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_26920(thisP);
    return thisP;
}

/* fn_1_26E9C <- m784DLL:fn_1_1EF90 (99%) */
/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_26E9C(M784MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

/* fn_1_26EE4 <- m784DLL:fn_1_1EFD8 (100%) */
void fn_1_26EE4(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

/* fn_1_26F1C <- m784DLL:fn_1_1F010 (100%) */
void fn_1_26F1C(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

/* fn_1_26F54 <- m784DLL:fn_1_1F048 (100%) */
u32 fn_1_26F54(M784MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* fn_1_26F88 <- m784DLL:fn_1_1F07C (100%) */
/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_26F88(M784MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

/* fn_1_27004 <- m784DLL:fn_1_1F0F8 (100%) */
void fn_1_27004(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_2704C <- m784DLL:fn_1_1F140 (100%) */
Vec *fn_1_2704C(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

/* fn_1_27094 <- m784DLL:fn_1_1F188 (100%) */
void fn_1_27094(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_270DC <- m784DLL:fn_1_1F1D0 (100%) */
Vec *fn_1_270DC(M784MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* fn_1_27124 <- m784DLL:fn_1_1F218 (100%) */
/* Y rotation only. */
void fn_1_27124(M784MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, lbl_1_rodata_D90, y, lbl_1_rodata_D90);
}

/* fn_1_27174 <- m784DLL:fn_1_1F268 (100%) */
f32 fn_1_27174(M784MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

/* fn_1_271B0 <- m784DLL:fn_1_1F2A4 (100%) */
void fn_1_271B0(M784MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

/* fn_1_271F8 <- m784DLL:fn_1_1F2EC (100%) */
void fn_1_271F8(M784MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

/* fn_1_27240 <- m784DLL:fn_1_1F334 (100%) */
void fn_1_27240(M784MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

/* fn_1_27278 <- m784DLL:fn_1_1F36C (100%) */
void fn_1_27278(M784MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

/* fn_1_272B0 <- m784DLL:fn_1_1F3A4 (100%) */
void fn_1_272B0(M784MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

/* fn_1_272E8 <- m784DLL:fn_1_1F3DC (100%) */
u8 fn_1_272E8(M784MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

#pragma dont_inline on
/* fn_1_27334 <- m782DLL:fn_1_1D64C (100%) */
/* Light params of the named light object of the model. */
void fn_1_27334(M782MODEL *m, char *name, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)m->id, name);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

/* fn_1_2739C <- m782DLL:fn_1_1D6B4 (100%) */
void fn_1_2739C(M782MODEL *m, u8 dynamicF)
{
    Hu3DModelLightInfoSet(m->id, (u8)!dynamicF);
}

#pragma dont_inline off
/* fn_1_273E0 <- m784DLL:fn_1_1F4D4 (100%) */
/* Ambient colour (R, B, G order as stored). */
void fn_1_273E0(M784MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

/* fn_1_27424 <- m784DLL:fn_1_1F518 (100%) */
void fn_1_27424(M784MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

/* fn_1_27444 <- m784DLL:fn_1_1F538 (100%) */
Mtx *fn_1_27444(M784MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

/* fn_1_27464 <- m784DLL:fn_1_1F558 (100%) */
void fn_1_27464(M784MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

/* fn_1_274CC <- m784DLL:fn_1_1F5C0 (100%) */
void fn_1_274CC(M784MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

/* fn_1_27510 <- m784DLL:fn_1_1F604 (100%) */
M784NODE *fn_1_27510(M784MODELREC *thisP, const char *name)
{
    M784NODE *obj = (M784NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* fn_1_2755C <- m784DLL:fn_1_1F650 (100%) */
/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_2755C(M784MODELREC *thisP, M784VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert(out, at, 1, (void **)obj);
        }
    }
}

/* fn_1_27608 <- m784DLL:fn_1_1F6FC (100%) */
void fn_1_27608(M784MODELREC *thisP, M784VEC *out, char *name)
{
    M784VEC tmp;
    M784VEC *a = &tmp;
    M784VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_1B09C(b, 1, (s32 *)&name);
    fn_1_277C0(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

#pragma dont_inline reset
/* fn_1_276A0 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_276A0(M784INTVEC *thisP, s16 del)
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

/* fn_1_27734 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_27734(M784INTVEC *thisP, s16 del)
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

#pragma dont_inline off
/* fn_1_277C0 <- m784DLL:fn_1_1F8B4 (94%) */
void fn_1_277C0(M784MODELREC *thisP, M784VEC *out, M784VEC *names)
{
    char **volatile b1;
    char **volatile b2;
    char **volatile pnv;
    char **volatile er;
    char **volatile e1;
    char **volatile e2;
    u32 volatile cnt;
    char **it;
    u32 i2;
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
        for (i = 0; i < hsf->objectNum; i++, obj++) {
            o2 = obj;
            pd = (void **)&out->data;
            at = (void **)((u8 *)*pd + out->count * 4);
            VecInsert(out, at, 1, (void **)o2);
        }
    }
    if ((u32)out->count != 0 && (u32)names->count != 0) {
        /* the original passes every iterator through stack temps */
        for (i2 = 0; (cnt = names->count, i2 < cnt); i2++) {
            pb = (void **)&out->data;
            b1 = *pb;
            b2 = b1;
            it = b2;
            while ((pe = (void **)&out->data, e1 = (char **)((u8 *)*pe + out->count * 4), e2 = e1, it != e2)) {
                pnd = (void **)&names->data;
                pnv = (char **)((u8 *)*pnd + i2 * 4);
                pn = pnv;
                if (strcmp(*pn, *it) == 0) {
                    er = (char **)fn_1_28548(out, (void **)it);
                    it = er - 1;
                }
                it++;
            }
        }
    }
}

/* fn_1_2793C <- m784DLL:fn_1_1FA30 (100%) */
void fn_1_2793C(M784MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

/* fn_1_2796C <- m784DLL:fn_1_1FA60 (100%) */
/* Object visibility bits live in the const data (+8) flags. */
void fn_1_2796C(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

/* fn_1_279D0 <- m784DLL:fn_1_1FBF0 (100%) */
void fn_1_279D0(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

/* fn_1_27A34 <- m784DLL:fn_1_1FB28 (100%) */
void fn_1_27A34(M784MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

/* fn_1_27A64 <- m784DLL:fn_1_1FB58 (100%) */
void fn_1_27A64(M784MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

/* fn_1_27A94 <- m784DLL:fn_1_1FB88 (100%) */
void fn_1_27A94(M784MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

/* fn_1_27ACC <- m784DLL:fn_1_1FBC0 (100%) */
void fn_1_27ACC(M784MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

/* fn_1_27AFC <- m784DLL:fn_1_1FBF0 (100%) */
void fn_1_27AFC(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* fn_1_27B60 <- m784DLL:fn_1_1FC54 (100%) */
/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_27B60(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

/* fn_1_27BC0 <- m784DLL:fn_1_1FCB4 (100%) */
void fn_1_27BC0(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

/* fn_1_27C20 <- m784DLL:fn_1_1FD14 (100%) */
void fn_1_27C20(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags |= 0x400;
    t = &obj->mesh.base;
    t->scale.x = lbl_1_rodata_D90;
    t->scale.y = lbl_1_rodata_D90;
    t->scale.z = lbl_1_rodata_D90;
}

/* fn_1_27CB4 <- m784DLL:fn_1_1FDA8 (100%) */
void fn_1_27CB4(M784MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags &= ~0x400;
    t = &obj->mesh.base;
    t->scale.x = lbl_1_rodata_D94;
    t->scale.y = lbl_1_rodata_D94;
    t->scale.z = lbl_1_rodata_D94;
}

/* fn_1_27D48 <- m784DLL:fn_1_1FE3C (100%) */
Vec *fn_1_27D48(M784MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

/* fn_1_27D98 <- m784DLL:fn_1_1FE8C (100%) */
void fn_1_27D98(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

/* fn_1_27DD0 <- m784DLL:fn_1_1FEC4 (100%) */
void fn_1_27DD0(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

/* fn_1_27E08 <- m784DLL:fn_1_1FEFC (100%) */
void fn_1_27E08(M784MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

/* fn_1_27E40 <- m784DLL:fn_1_1FF34 (100%) */
/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_27E40(M784MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

/* fn_1_27EB8 <- m784DLL:fn_1_1FFAC (100%) */
f32 fn_1_27EB8(M784MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - lbl_1_rodata_D94;
    }
    return t;
}

/* fn_1_27F3C <- m784DLL:fn_1_20030 (100%) */
f32 fn_1_27F3C(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

/* fn_1_27F70 <- m784DLL:fn_1_20064 (100%) */
f32 fn_1_27F70(M784MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

/* fn_1_27FA4 <- m784DLL:fn_1_20098 (100%) */
f32 fn_1_27FA4(M784MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

/* fn_1_27FD8 <- m784DLL:fn_1_200CC (100%) */
f32 fn_1_27FD8(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

/* fn_1_2800C <- m784DLL:fn_1_20100 (100%) */
f32 fn_1_2800C(M784MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

/* fn_1_28040 <- m784DLL:fn_1_20134 (100%) */
/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_28040(M784MODELREC *thisP, f32 speed, u8 inFrames)
{
    f64 s;
    f32 sf;
    s32 i;

    if (inFrames != 0) {
        s = lbl_1_rodata_D98 * (lbl_1_rodata_DA0[0] * speed);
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

/* fn_1_28148 <- m784DLL:fn_1_2023C (100%) */
void fn_1_28148(M784MODELREC *thisP, f32 speed, u8 inFrames)
{
    f64 s;

    if (inFrames != 0) {
        s = lbl_1_rodata_D98 * (lbl_1_rodata_DA0[0] * speed);
    } else {
        s = speed;
    }
    {
        s16 id = (s16)thisP->model;

        Hu3DMotionShapeSpeedSet(id, s);
    }
}

/* fn_1_281E8 <- m784DLL:fn_1_202DC (100%) */
u8 fn_1_281E8(M784MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* fn_1_28250 <- m784DLL:fn_1_20344 (100%) */
/* Shape motion finished? (1 when there is none) */
s32 fn_1_28250(M784MODELREC *thisP)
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
        return t <= lbl_1_rodata_D90;
    }
    mx0 = Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
    mx = mx0;
    return t >= mx;
}

/* fn_1_28378 <- m784DLL:fn_1_2046C (100%) */
u8 fn_1_28378(M784MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

/* fn_1_283BC <- m784DLL:fn_1_204B0 (100%) */
void fn_1_283BC(M784MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

/* fn_1_283EC <- m784DLL:fn_1_204E0 (100%) */
void fn_1_283EC(M784MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

/* fn_1_2841C <- m784DLL:fn_1_20510 (100%) */
void fn_1_2841C(M784MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

/* fn_1_2845C <- m784DLL:fn_1_20550 (100%) */
void fn_1_2845C(M784MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

/* fn_1_2849C <- m784DLL:fn_1_20590 (100%) */
void fn_1_2849C(M784MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

/* fn_1_284CC <- m784DLL:fn_1_205C0 (100%) */
/* Moves model `dst` to the position of an object of this model. */
void fn_1_284CC(M784MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

/* fn_1_28520 <- m784DLL:fn_1_20628 (100%) */
void fn_1_28520(void)
{
    lbl_1_bss_98 = 1;
}

/* fn_1_28534 <- m784DLL:fn_1_20628 (100%) */
void fn_1_28534(void)
{
    lbl_1_bss_99 = 1;
}

/* fn_1_28548 <- m784DLL:fn_1_2063C (100%) */
void **fn_1_28548(M784VEC *v, void **it)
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
/* fn_1_285D8 <- m777DLL:fn_1_1E87C (100%) */
/* Copy constructor: links to another model, empty cache. */
M777MODEL2 *fn_1_285D8(M777MODEL2 *m, M777MODEL *src)
{
    fn_1_26A38(&m->m, (s32)src);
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
/* fn_1_28644 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_28644(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_294EC(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_286A4 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_286A4(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_294EC((LNODE_784 *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_286FC <- m777DLL:fn_1_1E87C (100%) */
/* Copy constructor: links to another model, empty cache. */
M777MODEL2 *fn_1_286FC(M777MODEL2 *m, M777MODEL *src)
{
    fn_1_26DE8(&m->m, src);
    {
        M777VECV *m1 = &m->motions;
        M777VECV *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}

/* fn_1_28768 <- m777DLL:fn_1_1E8E8 (100%) */
void *fn_1_28768(M777MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_294EC(&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_26E9C(&m->m, -1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* fn_1_287F4 <- m777DLL:fn_1_1E974 (99%) */
/* Loads the joint motion data for key and caches it. */
struct M761Vec_s;
typedef struct M761Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M761VEC;
typedef struct M761MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M761MOTENT;
void fn_1_287F4(M777MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M761MOTENT *pos;
    M761MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.id;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M761MOTENT *)*pd + c->motions.count;
    fn_1_28EB4((M761VEC *)&c->motions, pos, 1, &ent);
}

/* fn_1_28890 <- m777DLL:fn_1_1EA10 (98%) */
/* Same for a list of keys. */
void fn_1_28890(M777MODEL2 *c, u32 *keys, s32 n)
{
    u32 *end = keys + n;
    u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        void *d;
        u32 k2;
        s16 m2;
        s16 mid;
        M777MOTENT *pos;
        M777MOTENT ent;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.id;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M777MOTENT *)*pd + c->motions.count;
        fn_1_28EB4(&c->motions, pos, 1, &ent);
    }
}

/* fn_1_28954 <- m777DLL:fn_1_1EAD4 (100%) */
/* Switches to the cached motion for key; attr bits 0x40000007 are set, the rest reset. */
void fn_1_28954(M777MODEL2 *c, u32 key, s32 attr)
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
    mot = fn_1_28D38(c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->m.id;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->m.id;
        Hu3DMotionSpeedSet(e2, lbl_1_rodata_DA8);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_26F1C(&c->m, resetBits);
        fn_1_26EE4(&c->m, setBits);
    }
}

/* fn_1_28A48 <- m777DLL:fn_1_1EBC8 (99%) */
/* Blends into the cached motion for key unless it is already current or being shifted to. */
void fn_1_28A48(M777MODEL2 *c, u32 key, f32 a, f32 b, u32 flags)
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
    mot = fn_1_28D38(c, key);
    if (mot != target) {
        fn_1_26EE4(&c->m, 0x40000002);
        e3 = (s16)(s32)c->m.id;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.id;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_DA8);
    }
}

/* fn_1_28B5C <- m777DLL:fn_1_1ECDC (100%) */
void fn_1_28B5C(M777MODEL2 *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_28D38(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_DA8);
}

/* fn_1_28BD4 <- m777DLL:fn_1_1ED54 (100%) */
void fn_1_28BD4(M777MODEL2 *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_28D38(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_DA8);
    fn_1_26F1C(&c->m, 0x400001C0);
    fn_1_26EE4(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_27E08(&c->m, fn_1_2800C(&c->m));
    }
}

/* fn_1_28CA4 <- m784DLL:fn_1_14B5C (100%) */
void fn_1_28CA4(M784CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_28D38(c, key), attr);
}

/* fn_1_28CE0 <- m777DLL:fn_1_1EE60 (83%) */
/* True while no shift motion is playing (shift id < 0 is the sign bit test). */
s32 fn_1_28CE0(M777MODEL2 *volatile c) // MATCH HACK
{
    s16 mdl = (s16)(s32)c->m.id;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}

/* fn_1_28D24 <- m784DLL:fn_1_14DD8 (100%) */
/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_28D24(M784MOTENT *e, u32 key)
{
    return e->key == key;
}

/* fn_1_28D38 <- m745DLL:fn_1_2C068 (90%) */
s16 fn_1_28D38(M745MOTMODEL *c, u32 volatile key)
{
    M745BIND b2;
    M745BIND b1;
    M745MOTENT ent;
    u8 (*volatile fnslot)(M745MOTENT *, u32);
    u32 volatile k2c;
    M745MOTENT *volatile first0;
    M745MOTENT *volatile last0;
    M745MOTENT *volatile pos0;
    s16 volatile motslot;
    struct {
        s16 v;
    } mdl; /* the model id by-value wrapper: lives in memory, read back with no extension */
    M745MOTENT *first;
    M745MOTENT *it;
    M745MOTENT *last;
    u32 k2;
    M745MOTENT **pd1;
    M745MOTENT **pd2;
    M745MOTENT **pd3;
    M745MOTENT **pd4;
    M745MOTENT *e;
    u32 k1;
    M745MOTENT *found;
    s16 mot;
    void *d;
    u32 arg;

    pd1 = (M745MOTENT **)&c->motions.data;
    first0 = *pd1;
    first = first0;
    pd2 = (M745MOTENT **)&c->motions.data;
    last0 = *pd2 + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M745MOTENT *, u32))fn_1_28D24;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    /* find_if(first, last, bind2nd(fn, key)): for (it = first; it != last && !pred(it); it++); the binder's
     * argument copy needs a statement inside the test. */
    it = first;
    goto test; /* MATCH HACK */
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
        mdl.v = (s32)c->model;
        mot = Hu3DJointMotion(mdl.v, d);
        motslot = mot;
        k2c = k2;
        ent.key = k2c;
        ent.mot = motslot;
        pd3 = (M745MOTENT **)&c->motions.data;
        pos0 = *pd3 + c->motions.count;
        fn_1_28EB4((M745VEC *)&c->motions, pos0, 1, &ent);
        pd4 = (M745MOTENT **)&c->motions.data;
        e = &(*pd4)[c->motions.count] - 1;
        return e->mot;
    }
    return (s32)first->mot;
}

/* fn_1_28EB4 <- m783DLL:fn_1_181B4 (98%) */
/* vector<M783MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_28EB4(M783CHARMOTVEC *v, M783MOTENT *volatile pos, u32 n, M783MOTENT *val)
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
        fprintf(&__files[2], lbl_1_data_15B8);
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
        nb1 = OpNew(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], lbl_1_data_15D5);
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
        fn_1_29578(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}


/* fn_1_294EC <- m784DLL:fn_1_19DF0 (99%) */
/* vector<M784QENT> dtor shape: clear, free the buffer, free the object. */
M784VEC *fn_1_294EC(M784VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_29578(v);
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

#pragma dont_inline off
/* fn_1_29578 <- m784DLL:fn_1_19E7C (95%) */
void fn_1_29578(M784VEC *vp)
{
#define v ((M784VEC *)vp)
    M784MOTENT *it;
    M784MOTENT *begin;
    M784MOTENT *pe;
    M784MOTENT **pd;

    pd = (M784MOTENT **)&v->data;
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

#pragma dont_inline on
/* fn_1_295D4 <- m784DLL:fn_1_206CC (100%) */
/* init_genrand. */
void fn_1_295D4(M784MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

/* fn_1_29648 <- m784DLL:fn_1_20740 (100%) */
/* init_by_array. */
void fn_1_29648(M784MT *r, u32 *key, u32 len)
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
/* fn_1_2980C <- m784DLL:fn_1_20904 (100%) */
u32 fn_1_2980C(M784MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = ((u32 *)lbl_1_rodata_DE8)[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = ((u32 *)lbl_1_rodata_DE8)[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ ((u32 *)lbl_1_rodata_DE8)[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

/* fn_1_29998 <- m784DLL:fn_1_20A90 (100%) */
/* genrand_int31: the tempered word >> 1. */
u32 fn_1_29998(M784MT *r)
{
    return fn_1_2980C(r) >> 1;
}

/* fn_1_29B30 <- m784DLL:fn_1_20C28 (100%) */
/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_29B30(M784MT *r)
{
    return fn_1_2980C(r) * 2.3283064e-10f;
}

/* fn_1_29CF4 <- m784DLL:fn_1_20DEC (100%) */
f32 fn_1_29CF4(M784MT *r)
{
    return fn_1_2980C(r) * 2.3283064e-10f;
}

/* fn_1_29EB8 <- m784DLL:fn_1_20FB0 (100%) */
f32 fn_1_29EB8(M784MT *r)
{
    return (lbl_1_rodata_E00 + fn_1_2980C(r)) * 2.3283064e-10f;
}

/* fn_1_2A08C <- m784DLL:fn_1_21184 (100%) */
f64 fn_1_2A08C(M784MT *r)
{
    u32 a = fn_1_2980C(r) >> 5;
    u32 b = fn_1_2980C(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

/* fn_1_2A404 <- m784DLL:fn_1_214FC (100%) */
f32 fn_1_2A404(M784MT *r)
{
    u32 v = fn_1_2980C(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
/* fn_1_2A5D4 <- m784DLL:fn_1_216CC (100%) */
void *fn_1_2A5D4(void *p, s32 slot, s32 arg)
{
    fn_1_2A694(CHROBJ, slot);
    fn_1_1B8C4(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

/* fn_1_2A63C <- m784DLL:fn_1_21734 (100%) */
void *fn_1_2A63C(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_1BA60(&CHROBJ->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* fn_1_2A694 <- m784DLL:fn_1_2178C (100%) */
void fn_1_2A694(M784CHROBJ *o, s32 slot)
{
    o->slot = slot;
}

/* fn_1_2A69C <- m784DLL:fn_1_21794 (100%) */
s32 fn_1_2A69C(void *p)
{
    s32 pad;

    if ((u8)fn_1_2A73C(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

/* fn_1_2A704 <- m784DLL:fn_1_217FC (100%) */
s32 fn_1_2A704(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}

/* fn_1_2A720 <- m784DLL:fn_1_21818 (100%) */
s16 fn_1_2A720(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}

/* fn_1_2A73C <- m784DLL:fn_1_21834 (100%) */
s32 fn_1_2A73C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

/* fn_1_2A768 <- m784DLL:fn_1_21860 (100%) */
s16 fn_1_2A768(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}

/* fn_1_2A784 <- m784DLL:fn_1_2187C (98%) */
/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */
void fn_1_2A784(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_15F0 != 0) {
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

/* fn_1_2A854 <- m784DLL:fn_1_2194C (98%) */
/* True when every human player's pad is connected and has rumble. */
s32 fn_1_2A854(void)
{
    M784S16VEC v;
    M784S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s16 pad;
    s16 *pp2;
    s32 ok;
    s32 allOk;
    M784S16VEC *pv;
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
    fn_1_2B62C(pv2, 4, &lbl_1_data_15F2);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_2B728(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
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
        pp = (s16 *)(v.data + j);
        pp2 = pp;
        pad = (s16)*pp2;
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_E20[(s16)pad]) != 0) {
            cnt++;
        }
    }
    allOk = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        OpDelete(old2);
    }
    return allOk;
}

#pragma dont_inline reset
/* fn_1_2AA0C <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_2AA0C(M784INTVEC *thisP, s16 del)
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

/* fn_1_2AAA0 <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_2AAA0(M784INTVEC *thisP, s16 del)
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

#pragma dont_inline off
/* fn_1_2AB2C <- m784DLL:fn_1_21C24 (99%) */
s32 fn_1_2AB2C(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtn[pad];
}

/* fn_1_2ABDC <- m784DLL:fn_1_21CD4 (99%) */
s32 fn_1_2ABDC(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtnDown[pad];
}

/* fn_1_2AC8C <- m784DLL:fn_1_21D84 (99%) */
s32 fn_1_2AC8C(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtnRep[pad];
}

/* fn_1_2AD3C <- m784DLL:fn_1_21E34 (100%) */
f32 fn_1_2AD3C(void *p)
{
    s32 pad = M784_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}

/* fn_1_2AE04 <- m784DLL:fn_1_21EFC (100%) */
f32 fn_1_2AE04(void *p)
{
    s32 pad = M784_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkYf[pad];
    }

    return v;
}

/* fn_1_2AECC <- m784DLL:fn_1_21FC4 (100%) */
f32 fn_1_2AECC(void *p)
{
    s32 pad = M784_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkXf[pad];
    }

    return v;
}

/* fn_1_2AF94 <- m784DLL:fn_1_2208C (100%) */
f32 fn_1_2AF94(void *p)
{
    s32 pad = M784_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkYf[pad];
    }

    return v;
}

/* fn_1_2B05C <- m784DLL:fn_1_22154 (100%) */
f32 fn_1_2B05C(void *p)
{
    s32 pad = M784_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigLf[pad];
    }

    return v;
}

/* fn_1_2B124 <- m784DLL:fn_1_2221C (100%) */
f32 fn_1_2B124(void *p)
{
    s32 pad = M784_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigRf[pad];
    }

    return v;
}

/* fn_1_2B1EC <- m784DLL:fn_1_222E4 (99%) */
s32 fn_1_2B1EC(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStk[pad];
}

/* fn_1_2B298 <- m784DLL:fn_1_22390 (99%) */
s32 fn_1_2B298(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStkRep[pad];
}

/* fn_1_2B344 <- m784DLL:fn_1_2243C (99%) */
s32 fn_1_2B344(void *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStkDown[pad];
}

/* fn_1_2B3F0 <- m784DLL:fn_1_224E8 (99%) */
s32 fn_1_2B3F0(M784CHROBJ *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

/* fn_1_2B49C <- m784DLL:fn_1_22594 (99%) */
s32 fn_1_2B49C(M784CHROBJ *p)
{
    s32 pad = M784_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}

#pragma dont_inline on
/* fn_1_2B548 <- m784DLL:fn_1_22640 (100%) */
f32 fn_1_2B548(M784CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

/* fn_1_2B598 <- m784DLL:fn_1_22690 (100%) */
void fn_1_2B598(u8 v)
{
    lbl_1_data_15F0 = v;
}

#pragma dont_inline reset
/* fn_1_2B5A8 <- m784DLL:fn_1_4B10 (100%) */
M784INTVEC *fn_1_2B5A8(M784INTVEC *thisP, s16 del)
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
/* fn_1_2B62C <- m777DLL:fn_1_217AC (96%) */
/* vector<s16>(n, value) constructor. */
void fn_1_2B62C(M777S16VEC *v, u32 n, u16 *valp)
{
    M777S16VEC *al;
    u16 *it;
    u32 k;
    u16 **pd;
    u16 *p;
    M777S16VEC *v3;
    u16 **pd2;
    u16 *p2;
    M777S16VEC *v1;
    u32 max0;
    u32 max1;
    u32 max2;
    M777S16VEC *al0;

    if (n != 0) {
        v1 = v;
        max0 = 0x7FFFFFFF;
        max1 = max0;
        max2 = max1;
        if (n > max2) {
            fprintf(&__files[2], lbl_1_data_15F4);
            fn_800F6464();
        }
        pd = &v->data;
        al0 = v;
        al = al0;
        p = OpNew(n * 2);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_1609);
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
            *it = (s32)*valp;
            it++;
            k--;
        }
        (void)it; /* MATCH HACK */
        (void)v1; /* MATCH HACK */
    }
}

/* fn_1_2B728 <- m751DLL:fn_1_2C490 (100%) */
void fn_1_2B728(M784S16VEC *vec, u16 *pos, u32 n, u16 *volatile val)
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
        fprintf(&__files[2], lbl_1_data_1623);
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
    ap = OpNew(cap * 2);
    if (ap == 0) {
        fprintf(&__files[2], lbl_1_data_1609);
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
        OpDelete(old);
    }
    vec->count = newCount;
    {
        M784S16VEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

#pragma dont_inline on
/* RandSeed <- m784DLL:RandSeed (100%) */
/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void RandSeed(u32 seed)
{
    fn_1_295D4(&lbl_1_bss_A0, seed);
}

/* RandNext <- m784DLL:fn_1_22C84 (100%) */
u32 RandNext(void)
{
    return fn_1_29998(&lbl_1_bss_A0);
}

/* RandMod <- m784DLL:RandMod (100%) */
/* Random integer in 0..n-1 (0 when n == 0). */
s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_29998(&lbl_1_bss_A0) % n;
    }
    return r;
}

/* fn_1_2BB8C <- m784DLL:fn_1_22C84 (100%) */
f32 fn_1_2BB8C(void)
{
    return fn_1_2A404(&lbl_1_bss_A0);
}

/* fn_1_2BBB4 <- m784DLL:fn_1_22CAC (100%) */
f32 fn_1_2BBB4(f32 scale)
{
    return scale * fn_1_2A08C(&lbl_1_bss_A0);
}

/* fn_1_2BBEC <- m784DLL:fn_1_22CE4 (100%) */
/* Random float in [a, b). */
f32 fn_1_2BBEC(f32 a, f32 b)
{
    return a + (b - a) * fn_1_29B30(&lbl_1_bss_A0);
}

/* fn_1_2BC3C <- m784DLL:fn_1_22D34 (100%) */
void fn_1_2BC3C(void)
{
    fn_1_295D4(&lbl_1_bss_A0, 5489);
}
