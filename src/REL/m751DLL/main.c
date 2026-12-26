#define M751DLL_IMPL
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
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"


/* ===== Types (engine classes shared with m751DLL) ===== */


/* m751DLL is a C++ minigame built on a small engine: a game shell object (derived from a thread
 * class) runs the game on its own OS thread, and an om object (GameShell_ObjFunc) watches for
 * exit. */

#define GAME_FLAG_BATTLE_MG 0x10010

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

#pragma cplusplus on
/* C++ views used only for virtual calls (vptr position and slot order; slot 0 is vtable + 8). */
struct GameShellV {
    virtual GameShellV *Dtor(s16 del);
    virtual void Setup(OMOBJMAN *objMan);
    virtual void Update(void);
    virtual void OnExit(void);
};
#pragma cplusplus reset

/* Virtual call that loads the vtable through the object pointer register. */
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

struct M751Vec_s;

struct M751EvMap_s;

struct M751EvNode_s;

/* Timer wrapper object (bss_58): fn_1_B798 builds it with a 0x708 frame MgTimer. */
typedef struct M751Timer_s M751TIMER;

/* defined after M751DELEGATE */

/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
typedef struct M751IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M751INTVEC;

/* Game state (bss_10). Only the fields used by the sequencer are named. */
typedef struct M751State_s {
    /* 0x000 */ u8 unk0[0x164];
    /* 0x164 */ s32 landed; /* incremented by fn_1_95AC; the sequence waits for 8 */
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4]; /* 0 = candidate for the random pick */
    /* 0x188 */ s32 lastRow[4]; /* row last touched when a group finished */
    /* 0x198 */ s32 picked; /* number of picks made */
    /* 0x19C */ u8 unk19C[0x1AC - 0x19C];
    /* 0x1AC */ u8 rows[4][6][0x24]; /* first word of each row is cleared on a pick */
} M751STATE;

struct M751World_s;
struct M751RaceTimer_s;

/* Derived game object (size 0x378): shell at +0, game thread at +0x30, world at +0x368. */
typedef struct M751Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* thread object (thread.c), runs Game_Run */
    /* 0x368 */ struct M751World_s *world;
    /* 0x36C */ s32 winSide; /* winning screen half 0/1, -1 = nobody finished */
    /* 0x370 */ struct M751RaceTimer_s *timer;
    /* 0x374 */ u8 pad374[4];
} M751GAME;

#define M751_ENTITY_FLAG(st, i) (*((u8 *)(st) + 0x45 + (i) * 0x28))

/* ===== Slice 0x0-0x2EDC: marker, view/camera, trail and particle classes ===== */

#define M751_MODEL_ATTR_CAMMOT 0x40000002

typedef struct M751Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M751DELEGATE;

#pragma cplusplus on
/* Real member pointer view of a delegate, for calls from C++ regions. */
struct M751Cls;
typedef void (M751Cls::*M751PMF)(void);
#define M751_PMF_CALL(self, d) (((M751Cls *)(self))->*(*(M751PMF *)&(d)))()
#pragma cplusplus reset

/* Assigning a member function pointer copies it through a temporary. */
#define M751_SET_CB(dst, src) \
    do { \
        M751DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)

/* Message passed to the per-class state handlers; the type is at +4. */
typedef struct M751Msg_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 type;
} M751MSG;

/* Timer wrapper object (bss_58, size 0x2C). The broadcaster base is at +0, the engine base object at +4. */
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

/* Hu3DData[id].hookData is the particle object. */
#define M751_ATTR_DISPOFF 1 /* Hu3D model attribute: hidden */
#define M751_PARTICLE(id) ((HU3D_PARTICLE *)Hu3DData[(s16)(id)].hookData)

/* One entity record of the game state (bss_10 + 0x20 + i * 0x28). */
typedef struct M751Ent_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ u8 unkC[0x10]; /* Vec at +0xC: position the spot marker follows */
    /* 0x1C */ s32 rowId; /* copied from the row the entity last touched */
    /* 0x20 */ s32 camIdx; /* index into the camera bit table */
    /* 0x24 */ u8 hit;
    /* 0x25 */ u8 unk25[3]; /* unk25[0]: set when the player was picked */
} M751ENT;

/* size 0x28 */

/* One row record of the game state (bss_10 + 0x19C + slot * 0xD8 + i * 0x24). */
typedef struct M751Row_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 active; /* the sequencer clears this on a pick */
    /* 0x14 */ s32 timer;
    /* 0x18 */ u32 button; /* pad button that hits this row */
    /* 0x1C */ s32 rowId;
    /* 0x20 */ u8 unk20[4];
} M751ROW;

/* size 0x24 */

#define M751_ENT(st, i) ((M751ENT *)((u8 *)(st) + 0x20 + (i) * 0x28))

#define M751_ROW(st, slot, i) ((M751ROW *)((u8 *)(st) + 0x19C + (slot) * 0xD8 + (i) * 0x24))

/* Base class constructors/destructors (other slices). */
extern int printf(const char *fmt, ...);

struct M751Look_s;

struct M751Pose_s;

struct M751Emitter_s;

typedef struct M751ModelRec_s {
    /* 0x00 */ s16 model;
} M751MODELREC;

/* Scale node of a cell model (fn_1_28278 returns it): only the scale vector is touched. */
typedef struct M751Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M751NODE;

/* One cell of the model set grid (0x38 bytes): a model with a velocity, a position and a home position. */
typedef struct M751Cell_s {
    /* 0x00 */ M751MODELREC *mdl;
    /* 0x04 */ Vec vel;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec home;
    /* 0x28 */ u8 pad28[0xC];
    /* 0x34 */ M751NODE *node;
} M751CELL;

/* Model set singleton (bss_28, size 0x670): 3 sets of 4 models (rec = camera models) and a 4 x 6 grid with delegate. */
typedef struct M751ModelSet_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M751MODELREC *bg;
    /* 0x018 */ M751MODELREC *rec[4];
    /* 0x028 */ M751MODELREC *rec2[4];
    /* 0x038 */ M751MODELREC *marks[4][6];
    /* 0x098 */ u8 pad98[0xF8 - 0x98];
    /* 0x0F8 */ s32 arr[4][2];
    /* 0x118 */ s32 timer;
    /* 0x11C */ M751CELL cells[4][6];
    /* 0x65C */ u8 pad65C[4];
    /* 0x660 */ s32 sound;
    /* 0x664 */ M751DELEGATE cb;
} M751MODELSET;

/* Marker (size 0x78): a textured quad that follows one entity and fades in when it is close to a row. */
typedef struct M751Mark_s {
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
    /* 0x6C */ M751DELEGATE cb;
} M751MARK;

/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M751View_s {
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
    /* 0x200 */ M751DELEGATE cb;
} M751VIEW;

/* Trail (size 0x13C): the 4 x 6 row positions copied from the game state, drawn as small green quads. */
typedef struct M751Trail_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ u8 sub10[4];
    /* 0x014 */ void *vtbl14;
    /* 0x018 */ Vec pos[4][6];
    /* 0x138 */ f32 size;
} M751TRAIL;

/* Particle effect base (size 0x40): one Hu3D particle model; +0x18 is its HU3D_PARTICLE. */
typedef struct M751Particle_s {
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
} M751PARTICLE;

/* Emitter (size 0x9C): particle base plus a state delegate at +0x78 and per-row config. */
struct M751Emitter_s {
    /* 0x00 */ M751PARTICLE p;
    /* 0x40 */ u8 pad40[0x74 - 0x40];
    /* 0x74 */ void *vtbl74;
    /* 0x78 */ M751DELEGATE cb;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ u8 pad88[4];
    /* 0x8C */ s32 cfg;
    /* 0x90 */ s32 index; /* row index inside the player's group */
    /* 0x94 */ s32 group; /* player/camera group */
    /* 0x98 */ s32 flag;
};

typedef struct M751Emitter_s M751EMITTER;

/* ===== Slice 0x2EDC-0x62D4 ===== */

/* Particle class vtable (object +8); entry 0x14 is the per-frame hook. */
typedef struct M751PVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *obj, s32 del);
    /* 0x0C */ void (*tick)(void *obj);
    /* 0x10 */ void (*respawn)(void *obj, HU3D_PARTICLE_DATA *data);
    /* 0x14 */ void (*hook)(void *obj, HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
} M751PVTBL;

#define M751_PVTBL(obj) ((M751PVTBL *)((M751PARTICLE *)(obj))->vtbl)

struct M751Ring_s;

/* Burst particle effect (derived from the particle base): sparkles that grow and shrink over a row. */
typedef struct M751Burst_s {
    /* 0x00 */ M751PARTICLE p;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 maxCnt;
    /* 0x48 */ s32 group; /* player/camera group */
    /* 0x4C */ s32 index; /* row index inside the group */
    /* 0x50 */ u8 pad50[0x64 - 0x50];
    /* 0x64 */ f32 size; /* upper bound of the particle scale */
    /* 0x68 */ u8 pad68[0x74 - 0x68];
    /* 0x74 */ M751DELEGATE cb;
} M751BURST;

/* Ring particle effect: particles circle around the centre and fade out (size 0x80). */
typedef struct M751Ring_s {
    /* 0x00 */ M751PARTICLE p;
    /* 0x40 */ s32 unk40;
    /* 0x44 */ s32 maxCnt;
    /* 0x48 */ s32 group;
    /* 0x4C */ u8 pad4C[0x64 - 0x4C];
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 radius; /* step along the circle per frame */
    /* 0x6C */ u8 pad6C[0x74 - 0x6C];
    /* 0x74 */ M751DELEGATE cb;
} M751RING;

struct M751Player_s;

struct M751StateObj_s;

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];

extern int fprintf(FILESTUB *file, const char *fmt, ...);

extern void fn_800F6464(void);

/* abort */

#define M751_VEC_MAX 0x3FFFFFFF

/* Singleton destructors/constructors for the game data holder (bss_5C): two vectors, one at +0 and one at +0xC. */
typedef struct M751GameData_s {
    /* 0x00 */ M751INTVEC vecA;
    /* 0x0C */ M751INTVEC vecB;
} M751GAMEDATA;

/* Game state object (size 0x508): rows of the 4 x 6 grid, per-player counters and the state delegate. */
typedef struct M751StateObj_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ M751INTVEC vec;
    /* 0x020 */ u8 pad20[0x160 - 0x20];
    /* 0x160 */ s32 unk160;
    /* 0x164 */ s32 landed;
    /* 0x168 */ s32 count[4];
    /* 0x178 */ s32 flag[4];
    /* 0x188 */ s32 aux[4];
    /* 0x198 */ s32 picked;
    /* 0x19C */ u8 rows[0x4FC - 0x19C];
    /* 0x4FC */ M751DELEGATE cb;
} M751STATEOBJ;

/* Source object of the 8 per-entity records (listed by type 1): only the fields the state copies. */
typedef struct M751EntSrc_s {
    /* 0x00 */ u8 pad0[0x34];
    /* 0x34 */ s32 f34;
    /* 0x38 */ s32 f38;
    /* 0x3C */ u8 pad3C[0xC];
    /* 0x48 */ Vec pos;
    /* 0x54 */ u8 pad54[0xC];
    /* 0x60 */ Vec vel;
} M751ENTSRC;

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 count, u32 size);

#define MDLNEW(dst, id)     do {         M751MODELREC *m_ = OpNew(2);         if (m_ != 0) {             m_ = fn_1_277A0((M751MODELREC *)m_, (id));         }         (dst) = m_;     } while (0)

struct M751Ctrl_s;

struct M751Player_s;

/* Controller vtable (human 0x2C byte and AI 0x50 byte controllers share the layout). */
typedef struct M751CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M751Ctrl_s *(*dtor)(struct M751Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*msg)(struct M751Ctrl_s *ctrl, M751MSG *msg);
    /* 0x10 */ void (*update)(struct M751Ctrl_s *ctrl, struct M751Player_s *player);
} M751CTRLVTBL;

/* Controller: what the player update reads. The human controller copies the pad each frame; the AI one fills
 * the same fields from its state machine (delegate +0x44). */
typedef struct M751Ctrl_s {
    /* 0x00 */ M751CTRLVTBL *vtbl;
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
    /* 0x44 */ M751DELEGATE cb;
} M751CTRL;

/* Player controller object (size 0x88): a character model, an input source and a state delegate. */
typedef struct M751Player_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 inp[4];
    /* 0x14 */ M751MODELREC chr; /* character model handle: first field is the Hu3D id */
    /* 0x16 */ u8 pad16[0x28 - 0x16];
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M751CTRL *ctrl; /* AI (0x50) or human (0x2C) controller with a virtual destructor */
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
    /* 0x6C */ M751MODELREC *mdl;
    /* 0x70 */ char *hookA;
    /* 0x74 */ char *hookB;
    /* 0x78 */ s32 timer;
    /* 0x7C */ M751DELEGATE cb;
} M751PLAYER;

/* Holder of a controller pointer: deletes the controller, then itself. */
typedef struct M751CtrlHolder_s {
    M751CTRL *ctrl;
} M751CTRLHOLDER;

/* Spot marker (size 0x2C): a blue shadow quad under an entity; a model record base at +0x10. */
typedef struct M751Spot_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M751MODELREC sub10;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ Vec pos;
    /* 0x24 */ s32 index;
    /* 0x28 */ ANIMDATA *anim;
} M751SPOT;

/* One entry per camera bit: the range a sound pans over. */
typedef struct M751SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M751SNDVIEW;

/* Value range lo..hi, distance range near..far. */
typedef struct M751Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M751RANGE;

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

typedef struct M751Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M751LOOK;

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

/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_18C90(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_18C90(m, (c)->right); \
    } \
    fn_1_190F8(m); \
    fn_1_19900(m, &(c)->pair); \
    fn_1_198D8(fn_1_190F0(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_190F8(m); \
    fn_1_190F0(m); \
    OpDelete(b);

#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_198D4(m); \
    fn_1_198D0(&m->root); \
    OpDelete(a);

#define SPR_PAR(n) SprParentOf(n)

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

#define SPR_RED(n) ((n)->parent & 1)

/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M751Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M751VEC;

typedef struct M751CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M751CAMENT;

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_1ADC8. */
typedef struct M751Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M751VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M751VEC b; /* f32[] sphere radii */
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
} M751SOLVE;

/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M751Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M751SPHERE;

/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M751Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M751VPORT;

/* ---- Camera pose / camera motion wrappers ---- */

/* Camera pose: position and orientation quaternion. */
typedef struct M751Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M751POSE;

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M751CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M751CAMMOTION;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct M751Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M751VEC motions;
} M751CHAR;

struct M751Vec_s;

/* ===== Slice 0x146FC-0x16FD0: char motion cache, event hub (same code as m782DLL, shifted by 0x2948) ===== */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M751Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M751PTMF;

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M751Bound_s {
    /* 0x0 */ M751PTMF mfn;
    /* 0xC */ void *obj;
} M751BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M751Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M751BOUND bound;
} M751FUNCTOR;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M751MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M751MOTENT;

typedef struct M751KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M751KILLFN;

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M751LookEx_s {
    /* 0x00 */ M751LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M751LOOKEX;

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M751Bind_s {
    /* 0x0 */ u8 (*fn)(M751MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M751BIND;

/* Listener set node (std::set<M751FUNCTOR *>, 0x10 bytes). */
typedef struct M751FnNode_s {
    /* 0x0 */ struct M751FnNode_s *left;
    /* 0x4 */ struct M751FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M751FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M751FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M751EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M751EvNode_s {
    /* 0x0 */ struct M751EvNode_s *left;
    /* 0x4 */ struct M751EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M751EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* An event: key plus two payload words. */
typedef struct M751EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M751EVMSG;

/* A queued event: due time follows the message. */
typedef struct M751QEnt_s {
    /* 0x0 */ M751EVMSG msg;
    /* 0xC */ f32 time;
} M751QENT;

/* The event hub (0x28 bytes, singleton lbl_1_bss_88). */
typedef struct M751EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M751VEC queue; /* heap of M751QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M751EVHUB;

/* for_each functor: calls fn(element, arg). */
typedef struct M751Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M751CALLER;

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M751FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M751EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

#define IT ((FNNODE **)itp)

#define PARENT_OF(n) ((FNNODE *)(*(u32 *)&(n)->parent & ~1))

/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1EAAC(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M751CALLER f; \
            M751CALLER g; \
            M751CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1DF84; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1EBB8(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1478, (mp)->key); \
        } \
    }

#define EV_POST_STACK_A \
    M751CALLER f; \
    M751CALLER g; \
    M751CALLER ret; \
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
    M751FUNCTOR *volatile key; \
    void *volatile arg; \
    EVNODE *volatile e1; \
    FNNODE *volatile l2; \
    FNNODE *volatile b2;
#define EV_POST_STACK_B \
    EVNODE *volatile e0; \
    EVPAIR *volatile pp; \
    M751CALLER *volatile pf0; \
    FNNODE *volatile l3; \
    FNNODE *volatile *volatile pl0; \
    FNNODE *volatile *volatile pl0b; \
    FNNODE *volatile *volatile pi0; \
    FNNODE *volatile *volatile pi0b; \
    FNNODE *volatile *volatile pi0c; \
    M751FUNCTOR **volatile kp0;
#define EV_POST_REGS \
    FNSET *set; \
    EV_POST_REGS2
#define EV_POST_REGS2 \
    M751FUNCTOR **kp; \
    FNSET *set2; \
    M751CALLER *pf; \
    M751CALLER *pf2; \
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
        fn_1_1EAAC((EVNODE **)&tmp, &(hubx)->map, &(mp)->key); \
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
                fnt = (s32 (*)(void *, void *))fn_1_1DF84; \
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
                    fn_1_1EBB8((FNNODE **)&i); \
                } \
                ret.fn = g.fn; \
                ret.arg = g.arg; \
                return; \
            } \
        }

#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1F5E4(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1F5E4(s, (c)->right); \
    } \
    fn_1_2186C(fn_1_1F440(s), &(c)->key); \
    fn_1_21844(fn_1_1F438(s), (c), 1);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1EC70(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1EC70(m, (c)->right); \
    } \
    fn_1_21898(fn_1_1F44C(m), &(c)->pair); \
    fn_1_21870(fn_1_1F444(m), (c), 1);

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_219D4(fn_1_1F438(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_20038(dst, (s)->left); \
        fn_1_207B0(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_20038(dst, (s)->right); \
        fn_1_207B0(&c->right->parent, (u32)c); \
    } \
    fn_1_219A0(fn_1_1F440(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_20754(c, fn_1_20780(s)); \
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
            fn_1_22A68(lbl_1_data_14D9); \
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
        M751FUNCTOR **kp = &p->key; \
        fn_1_1F440(dst); \
        kp = fn_1_22A60(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_20780(s); \
        fn_1_20728(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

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

/* Delayed event queue: vector<M751QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M751PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M751QENT *data;
    /* 0xC */ u8 cmp;
} M751PQ;

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M751LNode_s {
    /* 0x0 */ struct M751LNode_s *next;
    /* 0x4 */ struct M751LNode_s *prev;
} LNODE;

/* Base of every engine object (see fn_1_23774): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M751Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M751OBJ;

typedef struct M751RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;

/* std::map node (0x14 bytes). */
typedef struct M751RegNode_s {
    /* 0x0 */ struct M751RegNode_s *left;
    /* 0x4 */ struct M751RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;

/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M751RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;

/* Registry singleton (bss_14, built by fn_1_238BC): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M751Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M751REG;

typedef struct M751RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;

typedef struct M751RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

#define REGA_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_24AF0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_24AF0(m, (c)->right); \
    } \
    fn_1_1C640(m); \
    fn_1_1D3C0(m, &(c)->pair); \
    fn_1_1D398(fn_1_1C638(m), (c), 1);

#define REGA_ERASE2(b) \
    if ((b)->left != 0) { \
        REGNODE *c = (b)->left; \
        REGA_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        REGNODE *c = (b)->right; \
        REGA_ERASE3(c) \
    } \
    fn_1_1C640(m); \
    fn_1_1C638(m); \
    OpDelete(b);

#define REGA_ERASE1(a) \
    if ((a)->left != 0) { \
        REGNODE *b = (a)->left; \
        REGA_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        REGNODE *b = (a)->right; \
        REGA_ERASE2(b) \
    } \
    fn_1_1D38C(m); \
    fn_1_1D388(&m->root); \
    OpDelete(a);

#define REGB_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_250F0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_250F0(m, (c)->right); \
    } \
    fn_1_1CC40(m); \
    fn_1_1D3EC(m, &(c)->pair); \
    fn_1_1D3C4(fn_1_1CC38(m), (c), 1);

#define REGB_ERASE2(b) \
    if ((b)->left != 0) { \
        REGNODE *c = (b)->left; \
        REGB_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        REGNODE *c = (b)->right; \
        REGB_ERASE3(c) \
    } \
    fn_1_1CC40(m); \
    fn_1_1CC38(m); \
    OpDelete(b);

#define REGB_ERASE1(a) \
    if ((a)->left != 0) { \
        REGNODE *b = (a)->left; \
        REGB_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        REGNODE *b = (a)->right; \
        REGB_ERASE2(b) \
    } \
    fn_1_1D394(m); \
    fn_1_1D390(&m->root); \
    OpDelete(a);

/* Hook object (the sub10 secondary base): Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct M751Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M751HOOK;

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M751Lsn_s {
    struct M751Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

/* Mersenne twister state: 624 words and the index. */
typedef struct M751MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M751MT;

/* ===== Slice 0x1EE4C-0x20F84: char object / pad wrappers, s16 vector, rand wrappers ===== */

/* Char object: GwPlayerConf slot at +0, then the char motion wrapper. */
typedef struct M751CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M751CHAR ch;
} M751CHROBJ;

/* std::vector<s16> layout. */
typedef struct M751S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M751S16VEC;

extern void *memmove(void *dst, const void *src, u32 n);

extern void *memcpy(void *dst, const void *src, u32 n);

#define CHROBJ ((M751CHROBJ *)p)


/* The listener map is the same std::map<s32, T *> instantiation as the sprite cache. */
typedef SPRPAIR TREEPAIR;
typedef SPRNODE TREENODE;
typedef SPRCACHE TREE;

/* Event listener that owns a map of handler objects (vtable data_1530; base vtable data_14B0). */
typedef struct M751Listener_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE *map;
} M751LISTENER;

/* Event broadcaster: listener whose map holds functors keyed by event type. */
typedef struct M751FVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M751FUNCTOR *(*dtor)(M751FUNCTOR *f, s16 del);
    /* 0xC */ void (*call)(M751FUNCTOR *f, s32 *ev);
} M751FVTBL;

/* Simple polymorphic object: only a vtable. */
typedef struct M751VtblObj_s {
    /* 0x00 */ void *vtbl;
} M751VTBLOBJ;

extern void *lbl_1_data_1530[];
extern void *lbl_1_data_48[];
extern void *lbl_1_data_5C[];
extern void *lbl_1_data_84[];

/* Resource holder (singleton bss_C, built by fn_1_5110): sprite animations loaded at setup. */
typedef struct M751Res_s {
    /* 0x00 */ void *vtbl; /* listener, data_130 */
    /* 0x04 */ M751INTVEC anims; /* ANIMDATA *, see fn_1_5110 */
    /* 0x10 */ M751INTVEC models;
} M751RES;

/* Small particle effect (0x20 bytes): one Hu3D particle model whose work pointer is this object. */
typedef struct M751Fx_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *particle;
    /* 0x0C */ Vec pos;
    /* 0x18 */ u8 active;
    /* 0x19 */ u8 stop; /* stop respawning; the effect switches itself off when every particle died */
    /* 0x1C */ f32 scale;
} M751FX;

#define M751_RES_ANIM(dst, idx) \
    { \
        M751RES *r2; \
        { \
            M751RES *r0 = lbl_1_bss_C; \
            M751RES *r1 = r0; \
            r2 = r1; \
        } \
        { \
            ANIMDATA ***pd = (ANIMDATA ***)&r2->anims.data; \
            ANIMDATA **at = *pd + (idx); \
            ANIMDATA **at2 = at; \
            ANIMDATA *a = *at2; \
            (dst) = a; \
        } \
    }
extern s32 lbl_1_rodata_C0[];

/* Camera slot of the game camera rig (0x58 bytes). */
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

/* Game camera rig (singleton bss_18, built by fn_1_B030): two camera slots and a listener. */
typedef struct M751CamRig_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751CAMSLOT slot[2];
    /* 0xC0 */ f32 unkC0;
    /* 0xC4 */ u8 unkC4;
    /* 0xC8 */ M751LISTENER listener;
    /* 0xD0 */ M751DELEGATE state;
} M751CAMRIG;

/* Ring of mist particles around a point (engine object, type 6; vtable data_D8). */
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


/* Water ripple decal (engine object, type 6; vtable data_C8): a textured quad that grows and fades in 1 second. */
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

/* Expanding wave rings (engine object, type 6; vtable data_B8): three phase-shifted rings drawn by fn_1_3B24. */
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

extern void *lbl_1_data_B8[];

/* Spray particle effect (0x28 bytes, res anim 6, 0x40 particles). */
typedef struct M751Spray_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *particle;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec vel;
    /* 0x24 */ u8 active;
    /* 0x25 */ u8 stop;
} M751SPRAY;

/* Blob shadow decal (engine object, type 6; vtable data_A8): flat textured square under a character. */
typedef struct M751Shadow_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ Vec pos;
    /* 0x24 */ f32 size; /* half width */
} M751SHADOW;

extern void *lbl_1_data_A8[];

/* Input snapshot filled by a controller each frame (pad copy for humans, steering for COM). */
typedef struct M751Input_s {
    /* 0x00 */ f32 stickX;
    /* 0x04 */ f32 stickY;
    /* 0x08 */ f32 stickMag;
    /* 0x0C */ f32 trigL; /* analog L, 0..1 */
    /* 0x10 */ f32 trigR; /* analog R, 0..1 */
    /* 0x14 */ u32 btnDown;
    /* 0x18 */ u32 btn;
} M751INPUT;

/* Rigid body of a racer's boat (0x1A4 bytes, vtable data_5AC): box of the given size and mass, integrated
 * once per frame with gravity and linear damping. */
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

/* Racer (engine object type 2, 0x30C bytes, vtable data_59C, built by fn_1_DFF0): the player rowing a
 * two-paddle boat; the boat is a rigid body pushed at the two paddle points. */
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

/* Controller vtable: rtti, dtor, read(ctrl, out), unused slot. */
typedef struct M751PadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *ctrl, s16 del);
    /* 0x0C */ void (*read)(void *ctrl, M751INPUT *in);
    /* 0x10 */ void (*unk10)(void);
} M751PADVTBL;

/* Controller base (vtable data_70) and the human pad controller (vtable data_5C, 0x30 bytes). */
typedef struct M751Pad_s {
    /* 0x00 */ M751PADVTBL *vtbl;
    /* 0x04 */ M751INPUT in;
    /* 0x20 */ u8 pad20[8];
    /* 0x28 */ M751RACER *racer;
    /* 0x2C */ s32 padNo; /* human: pad port; COM: difficulty */
} M751PAD;

#pragma cplusplus on
/* C++ views used only for virtual calls: vptr position by name, slot 0 (vtable + 8) is the deleting dtor. */
struct M751V0 {
    virtual M751V0 *Dtor(s16 del);
    virtual void Run(void);
};
struct M751V8 {
    /* 0x00 */ s32 link[2];
    virtual M751V8 *Dtor(s16 del);
    virtual void Update(void);
};
struct M751VPad {
    virtual M751VPad *Dtor(s16 del);
    virtual void Read(M751INPUT *in);
};
struct M751VFunctor {
    virtual M751VFunctor *Dtor(s16 del);
    virtual void Call(void *arg);
};
#pragma cplusplus reset

/* COM controller (vtable data_48): steers towards the course line picked by fn_1_829C. */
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

extern s8 lbl_1_bss_0;
extern M751DELEGATE lbl_1_data_0;
extern M751DELEGATE lbl_1_data_C;
extern M751DELEGATE lbl_1_data_18;
extern M751DELEGATE lbl_1_data_24;
extern M751DELEGATE lbl_1_data_30[2];
extern f32 lbl_1_rodata_4C[][2];
extern f32 lbl_1_rodata_78[];
extern f32 lbl_1_rodata_88[];
extern Vec lbl_1_rodata_98;
extern f32 HuPadStkXf[];
extern f32 HuPadStkYf[];
extern f32 HuPadTrigLf[];
extern f32 HuPadTrigRf[];
s32 fn_1_829C(struct M751Course_s *thisP, s32 dif, Vec *pos, Vec *prev, Vec *next);
void fn_1_1116C(M751RACER *thisP, Mtx m);

/* Event delivered to listeners: key (0 setup, 2 go, ...), sub type and value. */
typedef struct M751Event_s {
    /* 0x00 */ s32 key;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 value;
} M751EVENT;

extern void *lbl_1_data_130[];
extern Vec lbl_1_rodata_190;
extern Vec lbl_1_rodata_19C;
extern Vec lbl_1_rodata_1A8;
extern Vec lbl_1_rodata_1B4;
void fn_1_6014(M751RES *thisP, M751EVENT *ev);

/* MgTimer wrapper (timer.c): owns one MgTimer. */
typedef struct M751MgTimer_s {
    /* 0x0 */ MGTIMER *mg;
} M751MGTIMER;

/* Race clock (engine object type 0, singleton bss_24, 0x20 bytes, vtable data_6B8): a count-up MgTimer with the
 * saved record, plus a 30 s countdown that is switched on after 270 s of racing. */
typedef struct M751RaceTimer_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MGTIMER timeout;
    /* 0x14 */ u8 timeoutOn;
    /* 0x18 */ MGTIMER *clock;
    /* 0x1C */ s32 record; /* best time in frames (GWMgRecord 9) */
} M751RACETIMER;

/* Engine world (0x50 bytes, owned by the game at +0x368): event hub, object registry and resources. */
typedef struct M751World_s {
    /* 0x00 */ u8 hub[4];
    /* 0x04 */ u8 registry[0x34 - 0x4];
    /* 0x34 */ M751RES res;
} M751WORLD;

extern void *lbl_1_data_178[];
extern s32 lbl_1_bss_30;
extern s32 lbl_1_bss_34;
extern s32 lbl_1_bss_38;
void *fn_1_2D4E0(void *thread, s32 stackSize);
void *fn_1_2D55C(void *thread, s16 del);
u8 fn_1_6B48(M751GAME *thisP);
void fn_1_6D48(M751GAME *thisP);
u8 fn_1_6F88(M751GAME *thisP);

/* abs() as a macro: the argument is evaluated twice. */
#define M751_ABS(x) ((x) < 0 ? -(x) : (x))

/* Model with a motion list (0x10 bytes): model record and the loaded motion ids (fn_1_29340). */
typedef struct M751MotMdl_s {
    /* 0x00 */ M751MODELREC rec;
    /* 0x04 */ M751INTVEC motions;
} M751MOTMDL;

/* Starter NPC (engine object type 4, 0x5C bytes, vtable data_238): character at the start line holding an item
 * (model 0x810018 hooked to "itemhook_R"); reacts to events 1, 2, 4 (race start) and 5 (result). */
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

/* Course: per screen half the racer it follows; the point tables are in rodata, one per difficulty. */
typedef struct M751Course_s {
    /* 0x0 */ void *racer[2];
} M751COURSE;

extern void *lbl_1_data_238[];
extern void *lbl_1_data_248[];
extern M751DELEGATE lbl_1_data_1A8;
extern M751DELEGATE lbl_1_data_1B4;
extern M751DELEGATE lbl_1_data_1C0;
extern M751DELEGATE lbl_1_data_1CC;
extern M751DELEGATE lbl_1_data_1D8;
extern M751DELEGATE lbl_1_data_1F0;
extern M751DELEGATE lbl_1_data_1FC;
extern M751DELEGATE lbl_1_data_208;
extern M751DELEGATE lbl_1_data_214;
extern M751DELEGATE lbl_1_data_220;
extern M751DELEGATE lbl_1_data_22C;
extern s32 lbl_1_rodata_1F0[];
extern Vec lbl_1_rodata_220;
extern Vec lbl_1_rodata_238[];
extern Vec lbl_1_rodata_310[];
extern Vec lbl_1_rodata_3A0[];
extern Vec lbl_1_rodata_430[];
f32 fn_1_B6B0(M751CAMRIG *thisP, s32 idx, Vec *pos);
M751MOTMDL *fn_1_29340(M751MOTMDL *thisP, s32 volatile file);
M751MOTMDL *fn_1_294D0(M751MOTMDL *thisP, s16 del);
void fn_1_295F8(M751MOTMDL *thisP, s32 *files, s32 n);
void fn_1_297B0(M751MOTMDL *thisP, s32 volatile file, f32 volatile shift, f32 volatile start, u32 volatile attr);

/* Delegate copy helpers: copy a ptmf constant into a delegate, return the destination. */
static M751DELEGATE *M751_PtmfSet(M751DELEGATE *dst, M751DELEGATE f)
{
    *dst = f;
    return dst;
}

static M751PTMF *M751_PtmfCopy(M751PTMF *dst, M751DELEGATE *src)
{
    *(M751DELEGATE *)dst = *src;
    return dst;
}

/* Bound member function: ptmf plus object. */
static M751BOUND *M751_BoundInit(M751BOUND *pb, M751DELEGATE *p3, void *obj)
{
    (void)M751_PtmfCopy(&pb->mfn, p3);
    pb->obj = obj;
    return pb;
}

/* Bind obj to a member function constant and register it on a listener under key. */
#define M751_LISTEN(reg, ptmf, self, key, fn) \
    { \
        M751BOUND b; \
        M751DELEGATE m3; \
        M751DELEGATE m = (ptmf); \
        M751BOUND *pb; \
        M751DELEGATE *p3; \
        M751BOUND *pb2; \
        M751BOUND *pb3; \
        M751_PtmfSet(&m3, m); \
        p3 = &m3; \
        *(M751DELEGATE *)&b.mfn = m3; \
        pb = &b; \
        b.obj = (self); \
        pb2 = &b; \
        pb3 = &b; \
        (void)p3; /* MATCH HACK */ \
        (void)pb; \
        (void)pb; \
        (void)pb2; \
        fn((reg), pb3, (key)); \
    }

/* The same for fn_1_DFF0, whose saved registers are all taken: every temp lives on the stack, so the objects,
 * the by-value copies and the pointer temps are declared at function level in the target's slot order. */
#define M751_LISTEN_OBJS(k)     M751BOUND b##k;     M751DELEGATE m3_##k;     M751DELEGATE m##k
#define M751_LISTEN_PTRS(k)     M751DELEGATE *p3_##k;     M751BOUND *volatile pb##k;     M751BOUND *pb2_##k;     M751BOUND *pb3_##k
#define M751_LISTEN_RUN(k, reg, ptmf, self, key, fn)     m##k = (ptmf);     m2_##k = m##k;     m3_##k = m2_##k;     p3_##k = &m3_##k;     *(M751DELEGATE *)&b##k.mfn = m3_##k;     pb##k = &b##k;     pb##k; /* MATCH HACK */     b##k.obj = (self);     pb2_##k = &b##k;     pb3_##k = &b##k;     fn((reg), pb3_##k, (key));

/* std::vector<bool>: capacity and size in bits, packed 32 bit words. */
typedef struct M751BitVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ u32 *data;
} M751BITVEC;

/* vector<bool> iterator / reference: owner and bit index. */
typedef struct M751BitRef_s {
    /* 0x0 */ void *owner;
    /* 0x4 */ u32 idx;
} M751BITREF;

/* std::vector<Vec>. */
typedef struct M751VecVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ Vec *data;
} M751VECVEC;

/* Spectator spots (singleton bss_28, engine type 1, 0x44 bytes, vtable data_2C0): one per object of the layout
 * model 0x810005, with per screen half a bit telling whether a spectator stands there. */
typedef struct M751Spots_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC *tmpl; /* hidden spectator model 0x810019, cloned by every spectator */
    /* 0x14 */ M751VECVEC pos;
    /* 0x20 */ M751VECVEC rot;
    /* 0x2C */ M751BITVEC taken[2];
} M751SPOTS;

/* Spectator (engine type 4, 0x64 bytes, vtable data_2B0): stands on the free spot ahead of its camera, turns to
 * the racer and cheers when it comes close; two per screen half. */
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

extern void *lbl_1_data_2B0[];
extern void *lbl_1_data_2C0[];
extern void *lbl_1_data_328[];
extern u8 lbl_1_data_258;
extern M751DELEGATE lbl_1_data_25C;
extern M751DELEGATE lbl_1_data_268;
extern M751DELEGATE lbl_1_data_274;
extern M751DELEGATE lbl_1_data_280;
extern M751DELEGATE lbl_1_data_28C;
extern M751DELEGATE lbl_1_data_298;
extern M751DELEGATE lbl_1_data_2A4;
extern s32 lbl_1_rodata_4B8[];
extern s32 lbl_1_rodata_4E8[];
/* Spectator goal spots, two per side (copied whole into a local). */
typedef struct M751Vec4Tbl_s {
    /* 0x00 */ Vec v[4];
} M751VEC4TBL;
extern M751VEC4TBL lbl_1_rodata_510;
extern void *__destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
M751MOTMDL *fn_1_29464(M751MOTMDL *thisP, M751MODELREC *volatile src);
void fn_1_A714(M751BITVEC *v, M751BITREF *pos, u32 n, u8 *val);
void fn_1_A9E4(M751BITVEC *v, u32 idx, u32 n, u8 val);
void fn_1_AB38(M751BITVEC *v, u32 *src, u32 from, u32 to, u32 dst);
void fn_1_AC38(M751BITVEC *v, M751BITREF *pos, u32 n);
u32 fn_1_ADAC(M751BITVEC *v);
void fn_1_AE54(M751LISTENER *reg, M751BOUND *src, s32 key);

extern void *lbl_1_data_3A8[];
extern void *lbl_1_data_498[];
extern void *lbl_1_data_5B8[];

extern void *lbl_1_data_398[];
extern M751DELEGATE lbl_1_data_338;
extern M751DELEGATE lbl_1_data_344;
extern M751DELEGATE lbl_1_data_350;
extern M751DELEGATE lbl_1_data_35C;
extern M751DELEGATE lbl_1_data_368;
extern M751DELEGATE lbl_1_data_374;
extern M751DELEGATE lbl_1_data_380;
extern M751DELEGATE lbl_1_data_38C;
extern s32 lbl_1_rodata_558[2];
extern Vec lbl_1_rodata_560;
extern Vec lbl_1_rodata_56C;
extern Vec lbl_1_rodata_578;
/* Split screen viewport origins, one row per half. */
typedef struct M751VpTbl_s {
    /* 0x0 */ f32 xy[2][2];
} M751VPTBL;
extern M751VPTBL lbl_1_rodata_584;
extern Vec lbl_1_rodata_604;
extern Vec lbl_1_rodata_610;
extern f32 lbl_1_bss_58;
extern s8 lbl_1_bss_5C;
void fn_1_C0E4(M751LISTENER *reg, M751BOUND *src, s32 key);
void fn_1_BF20(M751CAMRIG *thisP, s32 idx, f32 t);

/* std::vector<u8>. */
typedef struct M751ByteVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ u8 *data;
} M751BYTEVEC;

/* Screen grab (0x48 bytes, hook class, vtable data_428): copies one screen half into a 320x240 RGB565 texture. */
typedef struct M751Grab_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751HOOK hook;
    /* 0x18 */ GXTexObj tex;
    /* 0x38 */ M751BYTEVEC buf;
    /* 0x44 */ s32 side;
} M751GRAB;

/* Course path (singleton bss_4, 0x4C bytes, vtable data_418): collision map plus the 18 center line points
 * and the downhill push of each segment. */
typedef struct M751Path_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ M751VECVEC pts;
    /* 0x20 */ M751VECVEC push;
    /* 0x2C */ u8 pad2C[0x48 - 0x2C];
    /* 0x48 */ u8 unk48;
} M751PATH;

/* Water surface of one screen half (0x24 bytes, vtable data_408): refraction of the screen grab. */
typedef struct M751Water_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ M751GRAB *grab;
    /* 0x18 */ s32 side;
    /* 0x1C */ f32 scrollA;
    /* 0x20 */ f32 scrollB;
} M751WATER;

/* Start gate (0x2C bytes, vtable data_3F8): opens on event 2 (go) and closes again after 3 s. */
typedef struct M751Gate_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ M751MODELREC rec;
    /* 0x14 */ M751LISTENER listener;
    /* 0x1C */ f32 t;
    /* 0x20 */ M751DELEGATE state;
} M751GATE;

#define M751_MOTATTR_PAUSE 0x40000002
#define M751_MOTATTR_REV 0x40000004

extern void *lbl_1_data_3F8[];
extern void *lbl_1_data_408[];
extern void *lbl_1_data_418[];
extern u8 lbl_1_data_428[];
extern s8 lbl_1_data_3B8;
extern M751DELEGATE lbl_1_data_3BC;
extern M751DELEGATE lbl_1_data_3C8;
extern M751DELEGATE lbl_1_data_3D4;
extern M751DELEGATE lbl_1_data_3E0;
extern M751DELEGATE lbl_1_data_3EC;
extern s32 lbl_1_rodata_628[2];
extern Vec lbl_1_rodata_630[18];
extern GXColor lbl_1_rodata_72C;
extern f32 lbl_1_rodata_730[2][3];
extern f32 lbl_1_rodata_748[2][3];
void fn_1_DB58(M751BYTEVEC *v, u32 n, s8 *val);
void fn_1_D240(M751WATER *thisP, HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);
void fn_1_D200(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat);


extern void *lbl_1_data_5AC[];
extern f32 lbl_1_data_658; /* linear damping */
extern f32 lbl_1_data_65C; /* gravity */
extern f32 lbl_1_rodata_A08;
extern void fn_800A7A8C(Mtx44 m, const Vec *src, Vec *dst); /* PSMTX44MultVec */
extern void fn_800A7FB0(const Quaternion *src, Quaternion *dst); /* PSQUATNormalize */
void fn_1_12970(M751BODY *thisP);
void fn_1_12E98(M751BODY *thisP, f32 sx, f32 sy, f32 sz, f32 mass);

#define M751_MOT_ROW 0xAA005A /* rowing */
#define M751_MOT_GOAL 0xAA005B /* crossed the line */
#define M751_MOT_LOSE 0xAA0031
#define M751_MOT_STAND 0xB00000
#define M751_MOT_WIN 0xB0001F

extern void *lbl_1_data_59C[];
extern M751DELEGATE lbl_1_data_4A8;
extern M751DELEGATE lbl_1_data_4B4;
extern M751DELEGATE lbl_1_data_4C0;
extern M751DELEGATE lbl_1_data_4CC;
extern M751DELEGATE lbl_1_data_4D8;
extern s32 lbl_1_data_4E4[2];
extern char *lbl_1_data_4FC[2];
extern char *lbl_1_data_594[2];
extern M751DELEGATE lbl_1_data_504;
extern M751DELEGATE lbl_1_data_510;
extern M751DELEGATE lbl_1_data_51C;
extern M751DELEGATE lbl_1_data_528;
extern M751DELEGATE lbl_1_data_534;
extern M751DELEGATE lbl_1_data_540;
extern M751DELEGATE lbl_1_data_54C[6];
extern s8 lbl_1_bss_6C;
extern s32 lbl_1_rodata_778[2];
extern u32 lbl_1_rodata_780[8];
extern Vec lbl_1_rodata_7F0[2];
extern Vec lbl_1_rodata_808;
extern s32 lbl_1_rodata_83C[2];
extern Vec lbl_1_rodata_844[2];
extern Vec lbl_1_rodata_85C;
extern Quaternion lbl_1_rodata_868;
extern Vec lbl_1_rodata_8A4;
extern Vec lbl_1_rodata_8B4;
extern Vec lbl_1_rodata_8C0;
/* One position per screen half (copied whole into locals). */
typedef struct M751VecPair_s {
    /* 0x00 */ Vec v[2];
} M751VECPAIR;
extern M751VECPAIR lbl_1_rodata_8D0;
extern M751VECPAIR lbl_1_rodata_8E8;
extern Vec lbl_1_rodata_900;
extern void Hu3DMtxRotGet(Mtx src, Vec *dst);
void fn_1_2732C(Quaternion *q, Vec *a, Vec *b);
void fn_1_1458C(struct M751Prog_s *thisP, s32 side, Vec *pos);
void fn_1_13D3C(struct M751RaceTimer_s *thisP);
void fn_1_ECF4(M751RACER *thisP);
void fn_1_EAAC(M751RACER *thisP);
void fn_1_F058(M751RACER *thisP);
void fn_1_F120(COLBODY *body, void *user);
void fn_1_F194(M751RACER *thisP, u32 attr);
void fn_1_F19C(M751RACER *thisP, s32 side);
void fn_1_F23C(M751RACER *thisP, Vec *pos, Vec *rot);
void fn_1_F8B4(M751RACER *thisP, s32 no);
void fn_1_104B4(M751RACER *thisP);
void fn_1_106B4(M751RACER *thisP, u32 mot, u8 loop, f32 blend);

/* Leaping fish (engine object type 4, 0x9C bytes, vtable data_634), one per screen half on model 0x810010:
 * jumps once at the intro, then swims down the course ahead of the camera and respawns behind it. */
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

extern void *lbl_1_data_634[];
extern void *lbl_1_data_644[];
extern M751DELEGATE lbl_1_data_5C8;
extern M751DELEGATE lbl_1_data_5D4;
extern M751DELEGATE lbl_1_data_5E0;
extern M751DELEGATE lbl_1_data_5EC;
extern M751DELEGATE lbl_1_data_5F8;
extern M751DELEGATE lbl_1_data_604;
extern M751DELEGATE lbl_1_data_610;
extern M751DELEGATE lbl_1_data_61C;
extern M751DELEGATE lbl_1_data_628;
extern s32 lbl_1_rodata_920[2];
extern s32 lbl_1_rodata_928[2];
extern f32 lbl_1_rodata_970[4];
extern f32 lbl_1_rodata_9C4[2];
extern M751VECPAIR lbl_1_rodata_9D4;
void fn_1_12624(M751LISTENER *reg, M751BOUND *src, s32 key);
void fn_1_11A40(M751FISH *thisP, u32 mot, u8 loop);

/* Progress HUD (engine object type 0, singleton bss_20, 0x68 bytes, vtable data_6A8): a course bar with one
 * marker per racer, grown in 3 s after setup and hidden at the goal. */
typedef struct M751Prog_s {
    /* 0x00 */ M751OBJ obj;
    /* 0x10 */ Vec spr[3]; /* sprite positions: bar, marker of side 0, marker of side 1 */
    /* 0x34 */ ANIMDATA *anim[3];
    /* 0x40 */ f32 scale;
    /* 0x44 */ f32 unk44;
    /* 0x48 */ f32 unk48;
    /* 0x4C */ f32 t;
    /* 0x50 */ s32 grp;
    /* 0x54 */ M751LISTENER listener;
    /* 0x5C */ M751DELEGATE state;
} M751PROG;

extern void *lbl_1_data_6A8[];
extern void *lbl_1_data_6B8[];
extern void *lbl_1_data_6C8[];
extern M751DELEGATE lbl_1_data_660;
extern M751DELEGATE lbl_1_data_66C;
extern M751DELEGATE lbl_1_data_678;
extern M751DELEGATE lbl_1_data_684;
extern M751DELEGATE lbl_1_data_690;
extern M751DELEGATE lbl_1_data_69C;
/* Progress bar sprite positions and files (copied whole into locals). */
typedef struct M751Vec3Tbl_s {
    /* 0x00 */ Vec v[3];
} M751VEC3TBL;
typedef struct M751Int3Tbl_s {
    /* 0x0 */ s32 v[3];
} M751INT3TBL;
extern M751VEC3TBL lbl_1_rodata_A18;
extern M751INT3TBL lbl_1_rodata_A3C;
/* The two paddle sound ids of fn_1_DFF0 (copied whole into a local). */
typedef struct M751Int2Tbl_s {
    /* 0x0 */ s32 v[2];
} M751INT2TBL;
extern M751INT2TBL lbl_1_rodata_7B4;
M751MGTIMER *fn_1_2DB88(M751MGTIMER *thisP, s32 type);
M751MGTIMER *fn_1_2DC20(M751MGTIMER *thisP, s16 del);
void fn_1_2DC74(M751MGTIMER *thisP, s32 maxTime, s32 endTime, s32 recordTime);
M751TIMER *fn_1_2DD2C(M751MGTIMER *thisP, s32 x, s32 y);
void fn_1_2DE1C(M751MGTIMER *thisP, s32 type);
void fn_1_2DED0(M751MGTIMER *thisP);
u8 fn_1_2DF68(M751MGTIMER *thisP);
void fn_1_13C34(M751RACETIMER *thisP);
void fn_1_1470C(M751LISTENER *reg, M751BOUND *src, s32 key);

/* Predicate of the std::sort partitions: compare against the value at pivot. */
typedef struct M751PivotPred_s {
    /* 0x0 */ u8 less; /* empty std::less<int> */
    /* 0x4 */ s32 *pivot;
} M751PIVOTPRED;

extern s32 lbl_1_bss_70;
extern s8 lbl_1_bss_74;
void fn_1_14C78(s32 *first, s32 *last);
void fn_1_14EDC(s32 *a, s32 *b, s32 *c);
s32 *fn_1_14FCC(s32 *first, s32 *last, M751PIVOTPRED *pred);
s32 *fn_1_152F8(s32 *first, s32 *last, M751PIVOTPRED *pred);
void fn_1_156E0(s32 *first, s32 *last);

#define M751_SWAP(a, b) \
    { \
        s32 t_ = (a); \
        (a) = (b); \
        (b) = t_; \
    }

/* ===== Data ===== */
extern void *lbl_1_data_C8[];


extern GAMESHELLVTBL ShellBaseVtbl;

extern u8 ShellExitNormal;

extern GAMESHELL *ShellInst;

extern u8 ShellNoFade;

extern s32 ShellTimeB;

extern void ThreadBaseNop(void);

extern s32 ThreadResume(void *thread, s32 arg);

extern s32 ThreadYield(void *thread, s32 arg);

extern void *lbl_1_bss_10;

extern struct M751CamRig_s *lbl_1_bss_18;

extern void *lbl_1_bss_20;

extern void *lbl_1_bss_24;

extern struct M751Spots_s *lbl_1_bss_28;

extern M751REG *lbl_1_bss_3C;

extern void *lbl_1_bss_4;

extern s32 lbl_1_bss_48;

extern s32 lbl_1_bss_4C;

extern s32 lbl_1_bss_50;

extern s32 lbl_1_bss_60;

extern s32 lbl_1_bss_64;

extern s32 lbl_1_bss_68;

extern SPRCACHE *lbl_1_bss_78;

extern struct M751Course_s *lbl_1_bss_8;

extern OPHEAP *lbl_1_bss_80;

extern void *lbl_1_bss_88;

extern s32 lbl_1_bss_90;

extern s32 lbl_1_bss_98;

extern u8 lbl_1_bss_A0;

extern u8 lbl_1_bss_A1;

extern M751MT lbl_1_bss_A8;

extern struct M751Res_s *lbl_1_bss_C;

extern u8 lbl_1_data_10C[];

extern char *lbl_1_data_1104[];

extern char lbl_1_data_1414[];

extern char lbl_1_data_143C[];

extern char lbl_1_data_1459[];

extern char lbl_1_data_1478[];

extern void *lbl_1_data_14B0;

extern u8 lbl_1_data_14C0;

extern u8 lbl_1_data_14C1;

extern u8 lbl_1_data_14C2;

extern u8 lbl_1_data_14C3;

extern char lbl_1_data_14C4[];

extern char lbl_1_data_14D9[];

extern char lbl_1_data_14F3[];

extern char lbl_1_data_150E[];

extern char lbl_1_data_1540[];

extern char lbl_1_data_155B[];

extern u8 lbl_1_data_1578[];

extern M751DELEGATE lbl_1_data_1588;

extern u8 lbl_1_data_1594;

extern u8 lbl_1_data_1595;

extern u8 lbl_1_data_1596;

extern u8 lbl_1_data_1597;

extern char lbl_1_data_15B5[];

extern char lbl_1_data_15CF[];

extern void *lbl_1_data_15F0[];

extern char lbl_1_data_1668[];

extern char lbl_1_data_1685[];

extern u8 lbl_1_data_16A0;

extern u16 lbl_1_data_16A2;

extern char lbl_1_data_16A4[];

extern char lbl_1_data_16B9[];

extern char lbl_1_data_16D3[];

extern M751SNDVIEW lbl_1_data_6D8[16];

extern void *lbl_1_data_70[];

extern M751RANGE lbl_1_data_798;

extern char lbl_1_data_7A8[];

extern char lbl_1_data_7C3[];

extern char lbl_1_data_7E0[];

extern char lbl_1_data_7EC[];

extern char lbl_1_data_7F4[];

extern char lbl_1_data_808[];

extern char lbl_1_data_81D[];

extern char lbl_1_data_854[];

extern char lbl_1_data_878[];

extern void *lbl_1_data_94[];

extern u8 lbl_1_data_D8[];

extern u8 lbl_1_data_E8[];

extern s32 lbl_1_rodata_540;

extern s32 lbl_1_rodata_AF8;

extern f32 lbl_1_rodata_B90;

extern f32 lbl_1_rodata_B94;

extern f32 lbl_1_rodata_B98;

extern f32 lbl_1_rodata_BDC;

extern f32 lbl_1_rodata_BE0;

extern f32 lbl_1_rodata_BF0;

extern f32 lbl_1_rodata_BF4;

extern f32 lbl_1_rodata_BF8;

extern f32 lbl_1_rodata_BFC;

extern f32 lbl_1_rodata_C00;

extern f32 lbl_1_rodata_C04;

extern f32 lbl_1_rodata_C08;

extern f32 lbl_1_rodata_C10;

extern f32 lbl_1_rodata_C14;

extern f32 lbl_1_rodata_C58;

extern f32 lbl_1_rodata_C98;

extern f64 lbl_1_rodata_CC0;

extern u32 lbl_1_rodata_F10[4];

extern u32 lbl_1_rodata_F20[2];
extern u32 lbl_1_rodata_ED8[2]; /* Mersenne twister mag01 {0, 0x9908B0DF} */


/* ===== Prototypes (address order) ===== */


void fn_1_0(M751PAD *thisP);

f32 fn_1_A0(Vec *v);

M751PAD *fn_1_F8(M751PAD *thisP, M751RACER *racer);

void fn_1_144(M751PAD *thisP, M751INPUT *in);

M751COMPAD *fn_1_3D8(M751COMPAD *thisP, M751RACER *racer, s32 dif);

M751COMPAD *fn_1_5A4(M751COMPAD *thisP, s16 del);

void fn_1_61C(M751COMPAD *thisP, s32 state);

void fn_1_6C4(register M751COMPAD *thisP, M751INPUT *in);

void fn_1_714(void);

void fn_1_718(M751COMPAD *thisP);

void fn_1_7BC(M751COMPAD *thisP, M751INPUT *in);

void fn_1_B9C(M751COMPAD *thisP);

void fn_1_C40(M751COMPAD *thisP);

void *fn_1_CE4(void **thisP, s16 del);

void fn_1_D3C(void);

M751VTBLOBJ *fn_1_D40(M751VTBLOBJ *thisP, s16 del);

void fn_1_DAC(M751LISTENER *reg, M751BOUND *src, s32 key);

void *fn_1_E5C(void **thisP, s16 del);

M751VTBLOBJ *fn_1_EB4(M751VTBLOBJ *thisP, s16 del);

void fn_1_F20(register void *this0, register s32 a1);

M751TRAIL *fn_1_F6C(M751TRAIL *thisP);

M751TRAIL *fn_1_FF0(M751TRAIL *thisP, s16 del);

void fn_1_1094(void);

void fn_1_1098(M751TRAIL *thisP, Mtx mtx);

void fn_1_10C4(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);

M751FX *fn_1_1108(M751FX *thisP, s32 cam);

M751FX *fn_1_12D8(M751FX *thisP, s16 del);

void fn_1_1338(M751FX *thisP, HU3D_PARTICLE_DATA *d);

void fn_1_14E8(M751FX *thisP, Mtx mtx);

void fn_1_186C(M751FX *thisP, Vec *pos, f32 scale);

void fn_1_18E0(M751FX *thisP, Vec *pos);

void fn_1_1AE8(M751FX *thisP);

void fn_1_1AF4(M751FX *thisP, s32 cam);

void fn_1_1B30(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);

M751FX *fn_1_1B74(M751FX *thisP);

M751FX *fn_1_1D20(M751FX *thisP, s16 del);

void fn_1_1D80(M751FX *thisP, HU3D_PARTICLE_DATA *d);

void fn_1_1F4C(M751FX *thisP, Mtx mtx);

void fn_1_2144(M751FX *thisP, Vec *pos, f32 scale);

void fn_1_23A0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);

M751FXOBJ *fn_1_23E4(M751FXOBJ *thisP, s32 cam, Vec *pos, Vec *size, Vec *rot);

M751PARTICLE *fn_1_260C(M751PARTICLE *thisP, s16 del);

void fn_1_2684(M751FXOBJ *thisP);

void fn_1_2760(M751FXOBJ *thisP, HU3D_PARTICLE_DATA *d);

void fn_1_2950(M751FXOBJ *thisP, Mtx mtx);

void fn_1_2CEC(M751FXOBJ *thisP, Vec *pos);

void fn_1_2F34(M751FXOBJ *thisP);

void fn_1_2F40(M751FXOBJ *thisP, s32 cam);

void fn_1_2F7C(HU3D_MODEL *model, Mtx mtx);

M751RIPPLE *fn_1_2FB4(M751RIPPLE *thisP, s32 cam);

M751MODELREC *fn_1_30A4(M751MODELREC *r, s16 del);

M751RIPPLE *fn_1_3104(M751RIPPLE *thisP, s16 del);

void fn_1_318C(M751RIPPLE *thisP, Vec *pos, Vec *rot, f32 alpha);

void fn_1_31E4(M751RIPPLE *thisP, s32 cam);

void fn_1_321C(M751RIPPLE *thisP);

void fn_1_3278(M751RIPPLE *thisP, Mtx cam);

void fn_1_3770(HU3D_MODEL *model, Mtx mtx);

M751RINGS *fn_1_37A8(M751RINGS *thisP, s32 cam, Vec *pos, Vec *rot, Vec *size);

M751RINGS *fn_1_3918(M751RINGS *thisP, s16 del);

void fn_1_39A0(M751RINGS *thisP);

void fn_1_3B24(M751RINGS *thisP, Mtx cam);

void fn_1_3FE0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);

M751SPRAY *fn_1_4024(M751SPRAY *thisP, s32 cam);

M751SPRAY *fn_1_4214(M751SPRAY *thisP, s16 del);

void fn_1_4274(M751SPRAY *thisP, HU3D_PARTICLE_DATA *d);

void fn_1_440C(M751SPRAY *thisP, Mtx mtx);

void fn_1_4748(M751SPRAY *thisP, Vec *pos);

void fn_1_47B0(M751SPRAY *thisP, Vec *vel);

void fn_1_47CC(M751SPRAY *thisP, Vec *pos);

void fn_1_49BC(M751SPRAY *thisP);

void fn_1_49C8(M751SPRAY *thisP, s32 cam);

void fn_1_4A04(HU3D_MODEL *model, Mtx mtx);

M751SHADOW *fn_1_4A3C(M751SHADOW *thisP, s32 cam, f32 size, s32 layer);

M751SHADOW *fn_1_4B4C(M751SHADOW *thisP, s16 del);

void fn_1_4BD4(M751SHADOW *thisP, Vec *pos);

void fn_1_4BF0(M751SHADOW *thisP, s32 cam);

void fn_1_4C28(void);

void fn_1_4C2C(M751SHADOW *thisP, u8 show);

void fn_1_4C80(M751SHADOW *thisP, Mtx cam);

M751MARK *fn_1_502C(M751MARK *thisP, s16 del);

void fn_1_50AC(void);

void fn_1_50B4(void);

void fn_1_50BC(void);

ANIMDATA *fn_1_50C4(s32 dataNum);

M751RES *fn_1_5110(M751RES *thisP);

M751INTVEC *fn_1_5490(M751INTVEC *thisP, s16 del);

M751INTVEC *fn_1_5524(M751INTVEC *thisP, s16 del);

M751INTVEC *fn_1_55B0(M751INTVEC *thisP, s16 del);

M751INTVEC *fn_1_5644(M751INTVEC *thisP, s16 del);

M751RES *fn_1_56D0(M751RES *thisP, s16 del);

void fn_1_585C(M751RES *thisP);

void fn_1_58A0(M751RES *thisP);

void fn_1_58E4(M751RES *thisP);

void fn_1_5B2C(M751RES *thisP);

void fn_1_5B9C(M751RES *res);

void fn_1_5CF0(M751RES *thisP);

void fn_1_5F50(M751RES *thisP);

void fn_1_5F54(M751RES *thisP);

void fn_1_5F98(M751RES *thisP, M751EVENT *ev);

void fn_1_6010(struct M751Res_s *thisP, struct M751Event_s *ev);


M751INTVEC *fn_1_605C(M751INTVEC *thisP, s16 del);

void VecInsert(M751INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);

M751VIEW *fn_1_6498(M751VIEW *thisP, s16 del);

void fn_1_64F4(M751INTVEC *v);

M751GAME *fn_1_6590(M751GAME *thisP);

M751GAME *fn_1_6694(M751GAME *thisP, s16 del);

void fn_1_679C(M751GAME *thisP);

void Game_Update(M751GAME *game);

void Game_Run(M751GAME *thisP);

/* fn_1_6B48: not yet written */

M751INTVEC *fn_1_6C28(M751INTVEC *thisP, s16 del);

M751INTVEC *fn_1_6CBC(M751INTVEC *thisP, s16 del);

/* fn_1_6D48: not yet written */

u8 fn_1_6EC8(void);

/* fn_1_6F88: not yet written */

void fn_1_70B4(void);

M751OBJ **fn_1_70B8(M751OBJ **thisP, s16 del);

u8 **fn_1_7134(u8 **thisP, s16 del);

s32 SecToFrames(s32 sec);

void fn_1_71C8(void);

f64 SecToFramesF(f64 sec);

void fn_1_7258(void);

void fn_1_7260(void);

M751STARTER *fn_1_7268(M751STARTER *thisP, Vec *pos, Vec *rot);

void fn_1_7704(M751STARTER *thisP, u32 mot, u8 loop, f32 start, f32 shift);

M751STARTER *fn_1_7790(M751STARTER *thisP, s16 del);

void fn_1_7830(register M751STARTER *thisP);

void fn_1_7878(void);

void fn_1_787C(M751STARTER *thisP);

void fn_1_7988(M751STARTER *thisP);

void fn_1_7A24(M751STARTER *thisP);

void fn_1_7B14(M751STARTER *thisP);

void fn_1_7BA4(M751STARTER *thisP);

void fn_1_7C24(M751STARTER *thisP);

void fn_1_7DE0(M751STARTER *thisP, M751EVENT *ev);

void fn_1_7EFC(M751LISTENER *reg, M751BOUND *src, s32 key);

M751VTBLOBJ *fn_1_7FAC(M751VTBLOBJ *thisP, s16 del);

void fn_1_8018(register void *this0, register s32 a1);

M751COURSE *fn_1_8064(M751COURSE *thisP);

M751COURSE *fn_1_80A4(M751COURSE *thisP, s16 del);

void fn_1_8108(M751COURSE *thisP, s32 i, void *racer);

void *fn_1_8114(M751COURSE *thisP, s32 i);

s32 fn_1_8120(M751COURSE *thisP, s32 dif);


M751VIEW *fn_1_8620(M751VIEW *thisP, s16 del);

f32 fn_1_867C(f32 a, f32 b, f32 t);

f32 fn_1_8780(Vec *v);

M751SPOTS *fn_1_87D8(M751SPOTS *thisP);

M751SPOTS *fn_1_8BC4(M751SPOTS *thisP, s16 del);

void fn_1_8CA0(void);

u8 fn_1_8CA4(M751SPOTS *thisP, s32 side, u32 idx);

void fn_1_8D04(M751SPOTS *thisP, s32 side, u32 idx, u8 val);

s32 fn_1_8D70(M751SPOTS *thisP, s32 side, Vec *pos);


M751FAN *fn_1_8EEC(M751FAN *thisP, M751MODELREC *tmpl, s32 idx, s32 side);

void fn_1_92C0(M751FAN *thisP, u32 mot, u8 loop, f32 start, f32 shift);

M751FAN *fn_1_934C(M751FAN *thisP, s16 del);

void fn_1_93C8(register M751FAN *thisP);

void fn_1_9428(void);

void fn_1_942C(M751FAN *thisP);

void fn_1_9970(M751FAN *thisP);

void fn_1_9A28(M751FAN *thisP);

void fn_1_9C24(M751FAN *thisP, M751EVENT *ev);

M751BITVEC *fn_1_9D10(M751BITVEC *thisP, s16 del);

M751BITVEC *fn_1_9D84(M751BITVEC *thisP);

void *fn_1_9DA0(M751VEC *v, s16 del);

void *fn_1_9E00(M751VEC *v, s16 del);

u8 fn_1_9E58(M751BITVEC *v, u32 idx);

void fn_1_9EA4(M751BITVEC *v, u32 idx, u8 val);

M751BITREF *fn_1_9F08(M751BITREF *volatile ret, M751BITVEC *v, M751BITREF *pos, u8 *volatile val);

M751BITREF *fn_1_9FF4(M751BITREF *ret, M751BITVEC *v, u32 idx);

void fn_1_A06C(M751VECVEC *v, Vec *pos, u32 n, Vec *volatile val);

M751VEC *fn_1_A61C(M751VEC *v, s16 del);

M751VTBLOBJ *fn_1_A6A8(M751VTBLOBJ *thisP, s16 del);

/* fn_1_A714: not yet written */

void fn_1_A988(M751VEC *v);

/* fn_1_A9E4: not yet written */

/* fn_1_AB38: not yet written */

/* fn_1_AC38: not yet written */

/* fn_1_ADAC: not yet written */

M751VIEW *fn_1_ADF8(M751VIEW *thisP, s16 del);

/* fn_1_AE54: not yet written */

void fn_1_AF04(register void *this0, register s32 a1);

void ObjectSetup(void);

void fn_1_AFB0(void);

M751CAMRIG *fn_1_B030(M751CAMRIG *thisP);

Vec fn_1_B610(M751CAMRIG *rig, s32 idx);

Vec fn_1_B638(M751CAMRIG *rig, s32 idx);

void fn_1_B660(M751CAMRIG *thisP, s32 idx, Vec *pos, Vec *target);

/* fn_1_B6B0: not yet written */

void fn_1_B740(M751CAMRIG *thisP);

void fn_1_B7D8(void);

void fn_1_B7DC(M751CAMRIG *thisP);

void fn_1_BB98(M751CAMRIG *thisP);

void fn_1_BBEC(void);

void fn_1_BBF0(M751CAMRIG *thisP);

void fn_1_BC34(M751CAMRIG *thisP);

void fn_1_BC78(M751CAMRIG *thisP);

/* fn_1_BF20: not yet written */

M751CAMRIG *fn_1_C000(M751CAMRIG *thisP, s16 del);

M751VIEW *fn_1_C088(M751VIEW *thisP, s16 del);

void fn_1_C0E4(M751LISTENER *reg, M751BOUND *src, s32 key);

M751VTBLOBJ *fn_1_C194(M751VTBLOBJ *thisP, s16 del);

void fn_1_C200(register void *this0, register s32 a1);

M751GRAB *fn_1_C24C(M751GRAB *thisP, s32 side);

M751INTVEC *fn_1_C3C4(M751INTVEC *thisP, s16 del);

M751INTVEC *fn_1_C458(M751INTVEC *thisP, s16 del);

M751GRAB *fn_1_C4E4(M751GRAB *thisP, s16 del);

void fn_1_C640(void);

void fn_1_C644(M751GRAB *thisP, Mtx mtx);

M751PATH *fn_1_C7BC(M751PATH *thisP);

M751PATH *fn_1_C9FC(M751PATH *thisP, s16 del);

void fn_1_CAE4(M751PATH *thisP);

void fn_1_CB08(M751PATH *thisP);

Vec fn_1_CB18(M751PATH *thisP, Vec *pos);

s32 fn_1_CC50(M751PATH *thisP, Vec *pos, Vec *prev, Vec *next);

M751WATER *fn_1_CD70(M751WATER *thisP, s32 side);

M751WATER *fn_1_CFC8(M751WATER *thisP, s16 del);

void fn_1_D050(void *thisP, s32 model, f32 r, f32 g, f32 b);

void fn_1_D16C(M751WATER *thisP);

/* fn_1_D200: not yet written */

/* fn_1_D240: not yet written */

M751GATE *fn_1_D6E8(M751GATE *thisP);

M751GATE *fn_1_D84C(M751GATE *thisP, s16 del);

void fn_1_D8E0(register M751GATE *thisP);

void fn_1_D928(M751GATE *thisP);

void fn_1_D9A0(M751GATE *thisP);

void fn_1_DA44(M751GATE *thisP);

void fn_1_DAD0(void);

M751INTVEC *fn_1_DAD4(M751INTVEC *thisP, s16 del);

/* fn_1_DB58: not yet written */

M751VTBLOBJ *fn_1_DC50(M751VTBLOBJ *thisP, s16 del);

M751VIEW *fn_1_DCBC(M751VIEW *thisP, s16 del);

void fn_1_DD18(M751LISTENER *reg, M751BOUND *src, s32 key);

void fn_1_DDC8(register void *this0, register s32 a1);

void fn_1_DE14(void);

void fn_1_DE1C(void);

f32 fn_1_DE24(f32 a, f32 b, f32 t);

void *fn_1_DF28(M751RACER *racer, s32 player);

M751RACER *fn_1_DFF0(M751RACER *thisP, s32 side, s32 *order);

M751RACER *fn_1_E988(M751RACER *thisP, s16 del);

/* fn_1_EAAC: not yet written */

void fn_1_EAF0(M751RACER *thisP);

/* fn_1_ECF4: not yet written */

/* fn_1_F058: not yet written */

/* fn_1_F120: not yet written */

/* fn_1_F194: not yet written */

/* fn_1_F19C: not yet written */

/* fn_1_F23C: not yet written */

void fn_1_F7C4(M751RACER *thisP, f32 dir, f32 speed);

/* fn_1_F8B4: not yet written */

void fn_1_F9FC(M751RACER *thisP);

void fn_1_FDBC(M751RACER *thisP);

void fn_1_FDC8(M751RACER *thisP);

void fn_1_1007C(M751RACER *thisP);

void fn_1_10128(M751RACER *thisP);

void fn_1_1035C(M751RACER *thisP);

void fn_1_104B0(void);

/* fn_1_104B4: not yet written */

/* fn_1_106B4: not yet written */

void fn_1_10754(M751RACER *thisP);

void fn_1_108EC(M751RACER *thisP);

void fn_1_10A38(M751RACER *thisP);

void fn_1_10B84(M751RACER *thisP, M751EVENT *ev);

void fn_1_10FFC(M751RACER *thisP, M751EVENT *ev);

/* fn_1_1116C: not yet written */

M751BODY *fn_1_111A0(M751BODY *thisP, s16 del);

M751CTRLHOLDER *fn_1_111F8(M751CTRLHOLDER *thisP, s16 del);

void fn_1_11274(M751LISTENER *reg, M751BOUND *src, s32 key);

M751VTBLOBJ *fn_1_11324(M751VTBLOBJ *thisP, s16 del);

void fn_1_11390(register void *this0, register s32 a1);

void fn_1_113DC(void);

f32 fn_1_1145C(Vec *v);

f32 fn_1_114B4(f32 a, f32 b, f32 t);

M751FISH *fn_1_115B8(M751FISH *thisP, M751MODELREC *src, s32 side, s32 kind, Vec *pos, Vec *rot);

/* fn_1_11A40: not yet written */

M751FISH *fn_1_11AD4(M751FISH *thisP, s16 del);

void fn_1_11B50(M751FISH *thisP);

void fn_1_11C7C(void);

void fn_1_11C80(M751FISH *thisP);

void fn_1_11F54(M751FISH *thisP);

void fn_1_121C4(M751FISH *thisP);

void fn_1_12348(M751FISH *thisP);

void fn_1_12438(M751FISH *thisP);

void fn_1_1247C(M751FISH *thisP);

void fn_1_124D0(M751FISH *thisP);

/* fn_1_12624: not yet written */

M751VTBLOBJ *fn_1_126D4(M751VTBLOBJ *thisP, s16 del);

void fn_1_12740(register void *this0, register s32 a1);

void fn_1_1278C(Mtx44 m);

M751BODY *fn_1_12890(M751BODY *thisP);

M751BODY *fn_1_12908(M751BODY *thisP, f32 sx, f32 sy, f32 sz, f32 mass);

/* fn_1_12970: not yet written */

/* fn_1_12E98: not yet written */

void fn_1_13020(M751BODY *thisP);

void fn_1_130D4(M751BODY *thisP, Vec *p, Vec *f);

void fn_1_131F0(M751BODY *thisP, f32 dt);

void fn_1_132B0(M751BODY *thisP);

void fn_1_13314(M751BODY *thisP, Mtx m);

void fn_1_13348(M751BODY *thisP, Mtx m);

void fn_1_1337C(M751BODY *thisP, f32 dt);

void fn_1_134EC(M751BODY *thisP);

void fn_1_1365C(M751BODY *thisP);

#pragma cplusplus on
/* The original's C++ vector class: its assignment copies field by field, straight from a returned temporary. */
typedef struct M751CVec {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;

    M751CVec &operator=(const M751CVec &o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
} M751CVec;
#pragma cplusplus reset

M751CVec fn_1_13950(M751BODY *thisP);
M751CVec fn_1_8170(M751COURSE *thisP, s32 dif, s32 idx);
M751CVec fn_1_8E64(M751SPOTS *thisP, s32 i);
M751CVec fn_1_8EA8(M751SPOTS *thisP, s32 i);

Vec fn_1_1396C(M751BODY *thisP);

void fn_1_13988(M751BODY *thisP, Vec *pos);

Vec fn_1_139E8(M751BODY *thisP);

void fn_1_13A04(M751BODY *thisP, Vec *v);

Vec fn_1_13A20(M751BODY *thisP);

void fn_1_13A3C(M751BODY *thisP, Vec *v);

Vec fn_1_13A58(M751BODY *thisP);

Vec fn_1_13A74(M751BODY *thisP);

Vec fn_1_13A90(M751BODY *thisP);

void fn_1_13AAC(M751BODY *thisP, Vec *v);

void fn_1_13AC8(M751BODY *thisP, Vec *v);

M751RACETIMER *fn_1_13AE4(M751RACETIMER *thisP, s32 record);

M751RACETIMER *fn_1_13BA0(M751RACETIMER *thisP, s16 del);

/* fn_1_13C34: not yet written */

void fn_1_13C84(M751RACETIMER *thisP);

void fn_1_13CCC(M751RACETIMER *thisP);

void fn_1_13D08(M751RACETIMER *thisP);

/* fn_1_13D3C: not yet written */

void fn_1_13D6C(M751RACETIMER *thisP);

u8 fn_1_13D98(M751RACETIMER *thisP);

s32 fn_1_13DF4(M751RACETIMER *thisP);

void fn_1_13E24(M751RACETIMER *thisP, s32 record);

M751PROG *fn_1_13E5C(M751PROG *thisP);

M751PROG *fn_1_1425C(M751PROG *thisP, s16 del);

void fn_1_142E8(register M751PROG *thisP);

void fn_1_14330(void);

void fn_1_14334(M751PROG *thisP);

void fn_1_14444(M751PROG *thisP);

void fn_1_144FC(M751PROG *thisP);

/* fn_1_1458C: not yet written */

M751VIEW *fn_1_14650(M751VIEW *thisP, s16 del);

M751VIEW *fn_1_146AC(M751VIEW *thisP, s16 del);

void fn_1_14708(void);

/* fn_1_1470C: not yet written */

M751VTBLOBJ *fn_1_147BC(M751VTBLOBJ *thisP, s16 del);

void fn_1_14828(register void *this0, register s32 a1);

void fn_1_14874(s32 *out, s32 n);

void fn_1_14928(s32 *out);

void fn_1_14A04(s32 *out);

void fn_1_14AE0(s32 *out);

void fn_1_14BBC(s32 *out);

/* fn_1_14C78: not yet written */

/* fn_1_14EDC: not yet written */

/* fn_1_14FCC: not yet written */

/* fn_1_152F8: not yet written */

/* fn_1_156E0: not yet written */

HU3D_CAMERA *fn_1_15780(u16 mask);

M751SNDVIEW *fn_1_157E4(u16 mask);

f32 fn_1_15848(Vec *pos, Vec *out, HU3D_CAMERA *cam, M751SNDVIEW *view);

s32 fn_1_1599C(f32 dist);

s16 fn_1_15A90(f32 *x, s32 *range);

s32 fn_1_15B80(s32 id);

void fn_1_15BA8(s32 id);

void fn_1_15BD0(s32 lo, s32 hi, f32 far, f32 near);

void fn_1_15BFC(void);

void fn_1_15C00(u16 mask, s32 lo, s32 hi, f32 aspect);

void fn_1_15C60(s32 layout);

s32 fn_1_16088(u16 mask, Vec *pos);

s16 fn_1_1620C(u16 mask, Vec *pos);

void fn_1_164A4(u16 mask, Vec *pos, s32 *vol, s32 *pan);

void fn_1_16884(u16 mask, s32 id, Vec *pos);

void fn_1_16B44(u16 mask, s32 id, Vec *pos, u16 delay);

void fn_1_16E0C(u16 mask, s32 id, Vec *pos);

void fn_1_17204(u16 mask, s32 id, Vec *pos, u16 delay);

s16 fn_1_17604(u16 mask, s32 id, Vec *pos);

void fn_1_178D4(u16 mask, s32 charNo, Vec *pos);

s32 fn_1_17B94(u16 mask, s32 id, Vec *pos);

void fn_1_17D34(u16 mask, s32 charNo, Vec *pos);

void fn_1_17ECC(u16 mask, s32 charNo, Vec *pos);

s32 fn_1_18318(s32 id, s16 pitch);

void fn_1_18350(void);

SPRCACHE *fn_1_183D0(SPRCACHE *m, s16 del);

void fn_1_18454(void);

ANIMDATA *fn_1_184F0(s32 id);

void fn_1_185B0(void);

void fn_1_18630(void);

void fn_1_186CC(s32 *ids, s32 count);

ANIMDATA *fn_1_187BC(s32 id);

void fn_1_18898(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);

SPRCACHE *fn_1_189E0(SPRCACHE *m, s16 del);

SPRPAIR *fn_1_18A5C(SPRCACHE *m, s32 *key);

SPRNODE *fn_1_18B84(SPRNODE **out, SPRCACHE *m, s32 *key);

void fn_1_18C90(SPRCACHE *m, SPRNODE *n);

void *fn_1_190F0(SPRCACHE *m);

void *fn_1_190F8(void *a);

void fn_1_190FC(SPRCACHE *m, u8 *cmp, u8 *cmp2);

SPRNODE *fn_1_1913C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);

void fn_1_192A4(SPRNODE *x, SPRNODE *root);

void fn_1_196E4(SPRNODE *x, SPRNODE **root);

void fn_1_197AC(SPRNODE *x, SPRNODE **root);

M751VIEW *fn_1_19874(M751VIEW *thisP, s16 del);

void fn_1_198D0(void *a);

void fn_1_198D4(void *a);

void fn_1_198D8(void *alloc, void *p, s32 n);

void fn_1_19900(void *alloc, void *p);

void *fn_1_19904(s32 size);

void fn_1_19988(void);

s32 __ptmf_test(M751DELEGATE *m);

s32 fn_1_19A84(M751DELEGATE *a, M751DELEGATE *b);

void fn_1_19AC0(void);

void fn_1_19AF4(void);

void __ptmf_scall(void);

void fn_1_19B50(void);

M751DELEGATE *fn_1_19B78(s32 adj, M751DELEGATE *src, M751DELEGATE *dst);

void *OpNew(u32 size);

void *fn_1_19C1C(u32 size);

void OpDelete(void *ptr);

void fn_1_19D00(void *ptr);

void *fn_1_19D64(OPHEAP *h, HEAPBLK *blk, s32 size);

OPHEAP *fn_1_19DF8(void *mem, s32 size);

void fn_1_19E48(OPHEAP *h, void *p);

void fn_1_19F2C(OPHEAP *h, HEAPBLK *blk);

void fn_1_19F70(OPHEAP *h, void *base0, s32 size);

void *fn_1_19FE8(OPHEAP *h, u32 n);

HEAPBLK *fn_1_1A050(OPHEAP *h, s32 size);

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_1A0A8(M751LOOK *look, f32 pitch, f32 yaw);

void fn_1_1A16C(M751LOOK *look, f32 pitch);

void fn_1_1A3C4(M751LOOK *look, f32 roll);

void fn_1_1A430(M751LOOK *look);

void fn_1_1A48C(M751LOOK *look, Vec *x, Vec *y, Vec *z);

void fn_1_1A534(M751LOOK *look, Mtx m);

void fn_1_1A588(M751LOOK *look, Vec *v);

void fn_1_1A5F0(M751LOOK *look, Vec *d);

void fn_1_1A644(void *p);

void fn_1_1A6D8(M751LOOK *look, Vec *pos);

void fn_1_1A744(M751LOOK *look, Vec *a, Vec *b, f32 t);

void fn_1_1A7FC(M751CAMENT *e, u16 bit);

void fn_1_1A83C(M751CAMENT *e, u16 bit);

void fn_1_1A87C(M751LOOK *look);

f32 fn_1_1A8B4(M751LOOK *look, void *b, M751VEC *list);

M751SOLVE *fn_1_1A980(M751SOLVE *s, s16 del);

M751INTVEC *fn_1_1AA4C(M751INTVEC *thisP, s16 del);

M751INTVEC *fn_1_1AAE0(M751INTVEC *thisP, s16 del);

f32 fn_1_1AB6C(M751LOOK *look, void *b, void *target);

M751INTVEC *fn_1_1ACA8(M751INTVEC *thisP, s16 del);

M751INTVEC *fn_1_1AD3C(M751INTVEC *thisP, s16 del);

void fn_1_1ADC8(M751SOLVE *s, M751LOOK *look, void *b, M751VEC *arr);

s32 fn_1_1AE58(M751SOLVE *s, M751LOOK *look, M751VEC *arr);

void fn_1_1B020(M751SOLVE *s, void *b);

void fn_1_1B1C0(M751SOLVE *s);

void fn_1_1B498(M751SOLVE *s);

void fn_1_1B56C(M751SOLVE *s, void *b);

void fn_1_1B87C(M751SOLVE *s, M751LOOK *look);

void fn_1_1B944(M751VPORT *v);

void fn_1_1B9D8(M751VPORT *v, u16 bit);

void fn_1_1BA50(M751VPORT *v, u16 bit);

void fn_1_1BAA8(M751VEC *v, u32 n, s32 *valp);

void fn_1_1BBA0(M751VEC *v, u32 n);

void fn_1_1BCD4(M751VEC *v, u32 n);

M751CAMMOTION *fn_1_1BEF8(M751CAMMOTION *thisP, s32 dataNum, u16 bit);

M751CAMMOTION *fn_1_1BF90(M751CAMMOTION *thisP, s16 del);

void fn_1_1C020(M751CAMMOTION *thisP, u16 bit);

void fn_1_1C0AC(M751CAMMOTION *thisP, u16 bit);

void fn_1_1C108(M751CAMMOTION *thisP);

s32 fn_1_1C15C(M751CAMMOTION *thisP);

f32 fn_1_1C190(M751CAMMOTION *thisP);

void fn_1_1C208(M751CAMMOTION *thisP);

void fn_1_1C268(void);

void fn_1_1C270(void);

M751MODELREC *fn_1_1C278(M751MODELREC *thisP, s16 del);

M751CHAR *fn_1_1C2D0(M751CHAR *c, s32 id, s32 arg);

void *fn_1_1C35C(M751VEC *v, s16 del);

void *fn_1_1C3BC(M751VEC *v, s16 del);

M751CHAR *fn_1_1C414(M751CHAR *c);

M751CHAR *fn_1_1C46C(M751CHAR *c, s16 del);

void fn_1_1C580(M751CHAR *c, s16 del, s32 id);

void fn_1_1C5C4(M751CHAR *c, u32 key);

void fn_1_1C654(M751CHAR *c, u32 *keys, s32 n);

void fn_1_1C70C(M751CHAR *c, u32 key, u32 attr);

void fn_1_1C7DC(void *model, s32 anim, f32 a, f32 b, s32 flags);

void fn_1_1C8CC(M751CHAR *c, u32 key, u16 attr);

void fn_1_1C908(M751CHAR *c, f32 time);

f32 fn_1_1C944(M751CHAR *c);

f32 fn_1_1C9B0(M751CHAR *c);

u8 fn_1_1C9E4(M751CHAR *c);

s32 fn_1_1CA28(M751CHAR *c);

void fn_1_1CA64(M751CHAR *c, u32 key);

void fn_1_1CAB8(M751CHAR *c);

void fn_1_1CB00(M751CHAR *c);

u32 fn_1_1CB48(M751MOTENT *e, u32 key);

s16 fn_1_1CB5C(M751CHAR *c, u32 key);

void fn_1_1CCF0(M751MOTENT *it, M751MOTENT *last, M751KILLFN *f);

void fn_1_1CD68(M751VEC *v, M751MOTENT *volatile pos, u32 n, M751MOTENT *val);

M751VEC *fn_1_1D3A0(M751VEC *v, s16 del);

void fn_1_1D42C(M751VEC *v);

void *fn_1_1D488(M751EVHUB *p);

void *fn_1_1D540(void *p, s16 del);

void *fn_1_1D5A8(M751VEC *v, s16 del);

void *fn_1_1D608(M751VEC *v, s16 del);

SPRCACHE *fn_1_1D660(SPRCACHE *m, s16 del);

u8 *fn_1_1D6E4(u8 *p, s16 del);

void fn_1_1D7B0(EVMAP *m, s32 key, M751FUNCTOR *f);

EVPAIR *fn_1_1D95C(EVPAIR *p, s16 del);

EVPAIR *fn_1_1D9F0(EVPAIR *p, s16 del);

void fn_1_1DA84(EVMAP *m, M751FUNCTOR *f);

void *fn_1_1DB14(void *self);

void *fn_1_1DBE8(void *self, s16 del);

void EngineUpdateA(void);

void fn_1_1DDBC(M751EVHUB *volatile hub, M751EVMSG *msg);

s32 fn_1_1DF84(M751FUNCTOR *f, void *arg);

void fn_1_1DFC4(M751EVMSG *msg, f32 delay);

void fn_1_1E240(void *p);

void *fn_1_1E25C(void *p, s16 del);

void fn_1_1E348(void *f, s32 key);

void fn_1_1E39C(s32 volatile a, s32 volatile b, s32 *volatile c, f32 delay);

void SeqLog(s32 a, s32 b, f32 delay);

SPRCACHE *fn_1_1E918(SPRCACHE *m, s16 del);

SPRCACHE *fn_1_1E994(SPRCACHE *m, s16 del);

u8 fn_1_1EA10(FNSET *s, M751FUNCTOR **key);

EVNODE *fn_1_1EAAC(EVNODE **out, EVMAP *m, s32 *key);

void fn_1_1EBB8(void *itp);

void fn_1_1EC70(EVMAP *m, EVNODE *n);

void *fn_1_1F438(void *p);

void *fn_1_1F440(void *p);

void *fn_1_1F444(void *p);

void *fn_1_1F44C(void *p);

EVINS *fn_1_1F450(EVINS *out, EVMAP *m, EVPAIR *pair);

void fn_1_1F5A4(void *pv, u8 *a, u8 *b);

void fn_1_1F5E4(FNSET *s, FNNODE *n);

FNINS *fn_1_1FA44(FNINS *out, FNSET *s, M751FUNCTOR **key);

FNSET *fn_1_1FB80(FNSET *dst, FNSET *src);

void fn_1_1FC84(FNSET *s, u8 *a, u8 *b);

FNNODE **fn_1_1FCC4(FNNODE **out, FNSET *s, M751FUNCTOR **key);

EVNODE *fn_1_1FDAC(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);

FNNODE *fn_1_1FEEC(FNSET *s, FNNODE *parent, u8 left, u8 upd, M751FUNCTOR **key);

FNNODE *fn_1_20038(FNSET *dst, FNNODE *src);

void fn_1_20728(u32 *p, u8 red);

void fn_1_20754(FNNODE *n, u8 red);

u8 fn_1_20780(FNNODE *n);

void fn_1_207B0(u32 *p, u32 v);

void fn_1_207C4(FNSET *s, FNNODE **it);

void fn_1_20900(FNNODE *z, FNNODE *root);

EVPAIR *fn_1_216E0(EVPAIR *out, s32 key, FNSET *set);

void *fn_1_21738(void *sv, s16 del);

M751VIEW *fn_1_217BC(M751VIEW *thisP, s16 del);

f32 fn_1_21818(f32 x);

void fn_1_21830(void *p);

void fn_1_21834(void *p);

void *fn_1_21838(void *p);

void fn_1_2183C(void *p);

void fn_1_21840(void *p);

void fn_1_21844(void *alloc, void *p, s32 n);

void fn_1_2186C(void *alloc, void *p);

void fn_1_21870(void *alloc, void *p, s32 n);

void fn_1_21898(void *alloc, void *elem);

void fn_1_218C4(void *alloc, void *dstv, void *srcv);

EVPAIR *fn_1_21918(EVPAIR *dst, EVPAIR *src);

FNSET *fn_1_21964(FNSET *dst, FNSET *src);

void fn_1_219A0(void *alloc, s32 *dst, s32 *src);

void *fn_1_219D4(void *alloc, u32 n, void *hint);

M751VEC *fn_1_21A38(M751VEC *v, s16 del);

void fn_1_21AC4(M751VEC *vp);

void fn_1_21B20(M751PQ *q, M751QENT *first, M751QENT *volatile last, u8 *a);

void fn_1_21CA0(M751VEC *v, M751QENT *volatile pos, u32 n, M751QENT *val);

void fn_1_223A4(M751VEC *qv);

void fn_1_22428(M751VEC *qv, M751QENT *ent);

M751PQ *fn_1_224BC(M751PQ *v, u8 *cmp, M751PQ *src);

void fn_1_225A0(M751QENT *first, M751QENT *last, u8 *cmp);

void fn_1_226C8(M751QENT *first, M751QENT *last, u8 *cmp);

void fn_1_227EC(M751QENT *first, M751QENT *last, u8 *cmp);

void fn_1_22974(M751QENT *first, s32 len, s32 hole, M751QENT *val, u8 *cmp);

void *fn_1_22A60(s32 size, void *p);

void fn_1_22A68(char *msg);

M751LISTENER *fn_1_22AA4(M751LISTENER *self, s32 key);

M751LISTENER *fn_1_22B38(M751LISTENER *self, s16 del);

void fn_1_22C78(M751LISTENER *self, void *obj, s32 key);

void fn_1_22CE0(M751LISTENER *b, s32 *ev);

void *fn_1_22D88(void **pp, s16 del);

SPRCACHE *fn_1_22E28(SPRCACHE *m, s16 del);

void fn_1_22EAC(void *alloc, void *p, s32 n);

void fn_1_22ED4(void *alloc, void *p);

SPRCACHE *fn_1_22ED8(SPRCACHE *m, s16 del);

void fn_1_22F54(TREENODE **out, TREE *m, s32 *key);

void fn_1_22FEC(TREENODE **out, TREE *m, s32 *key);

void fn_1_23084(SPRCACHE *m, SPRNODE *n);

void *fn_1_234E4(SPRCACHE *m);

void *fn_1_234EC(void *a);

void fn_1_234F0(TREENODE **out, TREE *m, TREEPAIR *pair);

void fn_1_235C4(SPRCACHE *m, u8 *cmp, u8 *cmp2);

SPRNODE *fn_1_23604(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);

void fn_1_2376C(void *a);

void fn_1_23770(void *a);

void *fn_1_23774(void *obj, s32 type);

void *fn_1_237F8(M751VEC *v, s16 del);

void *fn_1_23850(void *obj, s16 del);

M751REG *fn_1_238BC(M751REG *thisP);

SPRCACHE *fn_1_23948(SPRCACHE *m, s16 del);

void *fn_1_239CC(void *obj, s16 del);

void fn_1_23BF8(M751REG *reg, M751OBJ *obj);

void fn_1_23CE0(void *obj);

void fn_1_23D14(M751REG *reg, REGPAIR *pair);

void EngineUpdateB(void);

void fn_1_24030(s32 key, void (*fn)(void));

void fn_1_24138(s32 key, void (*fn)(void));

LNODE *fn_1_24240(s32 key);

s32 fn_1_242CC(s32 key);

void fn_1_243C0(s32 key, M751INTVEC *out);

SPRCACHE *fn_1_244F0(SPRCACHE *m, s16 del);

SPRCACHE *fn_1_2456C(SPRCACHE *m, s16 del);

SPRCACHE *fn_1_245F0(SPRCACHE *m, s16 del);

REGNODE *fn_1_2466C(REGNODE **out, REGMAP *m, s32 *key);

REGPAIR *fn_1_24778(REGMAP *m, s32 *key);

u8 fn_1_248A0(REGMAP *m, s32 *key);

REGNODE *fn_1_249E4(REGNODE **out, REGMAP *m, s32 *key);

void fn_1_24AF0(SPRCACHE *m, SPRNODE *n);

void *fn_1_24F50(SPRCACHE *m);

void *fn_1_24F58(void *a);

REGINS *fn_1_24F5C(REGINS *out, REGMAP *m, REGPAIR *pair);

void fn_1_250B0(REGMAP *m, u8 *cmp, u8 *cmp2);

void fn_1_250F0(SPRCACHE *m, SPRNODE *n);

void *fn_1_25550(SPRCACHE *m);

void *fn_1_25558(void *a);

REGINS *fn_1_2555C(REGINS *out, REGMAP *m, REGPAIR *pair);

void fn_1_256B0(REGMAP *m, u8 *a, u8 *b);

REGNODE *fn_1_256F0(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);

REGNODE *fn_1_25858(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);

void fn_1_259C0(REGMAP *m, REGNODE **it);

M751VIEW *fn_1_25AFC(M751VIEW *thisP, s16 del);

void fn_1_25B58(LNODE *list, void (*fn)(void *obj));

void *fn_1_25C48(M751VEC *v, s16 del);

void fn_1_25CA0(void *a);

void fn_1_25CA4(void *a);

void fn_1_25CA8(void *a);

void fn_1_25CAC(void *a);

void fn_1_25CB0(void *alloc, void *p, s32 n);

void fn_1_25CD8(void *alloc, void *p);

void fn_1_25CDC(void *alloc, void *p, s32 n);

void fn_1_25D04(void *alloc, void *p);

void *fn_1_25D08(M751HOOK *thisP);

void *fn_1_25D5C(M751HOOK *thisP, s16 del);

void fn_1_25DD0(HU3D_MODEL *model, Mtx *mtx);

void fn_1_25E14(LNODE *n);

void *fn_1_25E20(LNODE *n, s16 del);

void fn_1_25E84(LNODE *n);

void fn_1_25EA8(LNODE *n, LNODE *pos);

void fn_1_25ED8(LNODE *n, LNODE *pos);

void fn_1_25F08(LNODE *thisP, LNODE *other);

void fn_1_25F90(LNODE *thisP, LSNCMP cmp);

/* The list sort's node types as the C++ original has them: the links alone, and the node derived from them. */
#pragma cplusplus on
struct M751Links_s {
    struct M751LsnNode_s *next;
};
struct M751LsnNode_s : M751Links_s { };
#pragma cplusplus reset
typedef struct M751Links_s M751LINKS;
M751LINKS *fn_1_26048(LSNCMP cmp, M751LINKS *head);

LSN *fn_1_266F0(LSN *a);

LSN *fn_1_26744(LSNCMP cmp, LSN *a, LSN *b);

GAMESHELL *GameShell_ctor(GAMESHELL *thisP);

GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);

void GameShell_Start(GAMESHELL *volatile shell, s32 volatile objMax, s32 volatile prio);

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

void fn_1_27188(void);

void GameShell_FadeOutWait(void *thread);

void GameShell_FadeInWait(void *thread);

M751VIEW *fn_1_2724C(M751VIEW *thisP, s16 del);

void fn_1_272A8(void);

void fn_1_27328(void);

/* fn_1_2732C: not yet written */

void fn_1_27688(M751MODELREC *thisP);

M751MODELREC *fn_1_27704(M751MODELREC *thisP, void *data);

M751MODELREC *fn_1_277A0(M751MODELREC *thisP, s32 dataNum);

void fn_1_277E4(M751MODELREC *thisP, s32 dataNum);

void *fn_1_27884(M751MODELREC *thisP, void *fn);

s32 fn_1_27920(s32 n);

M751MODELREC *fn_1_2798C(M751MODELREC *thisP, s32 charNo, s32 kind);

M751MODELREC *fn_1_27AA0(M751MODELREC *thisP, M751MODELREC *volatile src);

M751MODELREC *fn_1_27B50(M751MODELREC *thisP, M751MODELREC *src);

s16 fn_1_27C04(M751MODELREC *thisP, s16 id);

void fn_1_27C4C(M751MODELREC *thisP, s32 attr);

void fn_1_27C84(M751MODELREC *thisP, s32 attr);

u32 fn_1_27CBC(M751MODELREC *thisP);

void fn_1_27CF0(M751MODELREC *thisP, f32 *src);

void fn_1_27D6C(M751MODELREC *thisP, Vec *v);

Vec *fn_1_27DB4(M751MODELREC *thisP, Vec *v);

void fn_1_27DFC(M751MODELREC *thisP, Vec *v);

Vec *fn_1_27E44(M751MODELREC *thisP, Vec *v);

void fn_1_27E8C(M751MODELREC *thisP, f32 y);

f32 fn_1_27EDC(M751MODELREC *thisP);

void fn_1_27F18(M751MODELREC *thisP, Vec *v);

void fn_1_27F60(M751MODELREC *thisP, f32 s);

void fn_1_27FA8(M751MODELREC *thisP, f32 lvl);

void fn_1_27FE0(M751MODELREC *thisP, s16 layer);

void fn_1_28018(M751MODELREC *thisP, u16 bit);

u8 fn_1_28050(M751MODELREC *thisP, u16 bit);

void fn_1_2809C(M751MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);

void fn_1_28104(M751MODELREC *thisP, u8 dynamicF);

void fn_1_28148(M751MODELREC *thisP, Vec *v);

void fn_1_2818C(M751MODELREC *thisP, void *p);

Mtx *fn_1_281AC(M751MODELREC *thisP);

void fn_1_281CC(M751MODELREC *thisP, Mtx src);

void fn_1_28234(M751MODELREC *thisP, char *objName, Mtx mtx);

M751NODE *fn_1_28278(M751MODELREC *thisP, const char *name);

void fn_1_282C4(M751MODELREC *thisP, M751VEC *out);

void fn_1_28370(M751MODELREC *thisP, M751VEC *out, char *name);

M751INTVEC *fn_1_28408(M751INTVEC *thisP, s16 del);

M751INTVEC *fn_1_2849C(M751INTVEC *thisP, s16 del);

void fn_1_28528(M751MODELREC *thisP, M751VEC *out, M751VEC *names);

void fn_1_286A4(M751MODELREC *thisP);

void fn_1_286D4(M751MODELREC *thisP, char *objName);

void fn_1_28738(M751MODELREC *thisP, char *objName);

void fn_1_2879C(M751MODELREC *thisP);

void fn_1_287CC(M751MODELREC *thisP);

void fn_1_287FC(M751MODELREC *thisP, char *objName);

void fn_1_28834(M751MODELREC *thisP);

void fn_1_28864(M751MODELREC *thisP, char *objName);

void fn_1_288C8(M751MODELREC *thisP, char *objName);

void fn_1_28928(M751MODELREC *thisP, char *objName);

void fn_1_28988(M751MODELREC *thisP, char *objName);

void fn_1_28A1C(M751MODELREC *thisP, char *objName);

Vec *fn_1_28AB0(M751MODELREC *thisP, char *objName, Vec *out);

void fn_1_28B00(M751MODELREC *thisP, f32 t);

void fn_1_28B38(M751MODELREC *thisP, f32 t);

void fn_1_28B70(M751MODELREC *thisP, f32 t);

void fn_1_28BA8(M751MODELREC *thisP, f32 start, f32 end);

f32 fn_1_28C20(M751MODELREC *thisP);

f32 fn_1_28CA4(M751MODELREC *thisP);

f32 fn_1_28CD8(M751MODELREC *thisP);

f32 fn_1_28D0C(M751MODELREC *thisP);

f32 fn_1_28D40(M751MODELREC *thisP);

f32 fn_1_28D74(M751MODELREC *thisP);

void fn_1_28DA8(M751MODELREC *thisP, f32 speed, u8 inFrames);

void fn_1_28EB0(M751MODELREC *thisP, f32 speed, u8 inFrames);

u8 fn_1_28F50(M751MODELREC *thisP);

s32 fn_1_28FB8(M751MODELREC *thisP);

u8 fn_1_290E0(M751MODELREC *thisP);

void fn_1_29124(M751MODELREC *thisP);

void fn_1_29154(M751MODELREC *thisP);

void fn_1_29184(M751MODELREC *thisP, char *objName, u32 attr);

void fn_1_291C4(M751MODELREC *thisP, char *objName, s16 hookModel);

void fn_1_29204(M751MODELREC *thisP);

void fn_1_29234(M751MODELREC *thisP, char *objName, s16 dst);

void fn_1_29288(void);

void fn_1_2929C(void);

void **fn_1_292B0(M751VEC *v, void **it);

/* fn_1_29340: not yet written */

void *fn_1_293AC(M751VEC *v, s16 del);

void *fn_1_2940C(M751VEC *v, s16 del);

/* fn_1_29464: not yet written */

/* fn_1_294D0: not yet written */

void fn_1_2955C(M751MOTMDL *thisP, u32 key);

/* fn_1_295F8: not yet written */

void fn_1_296BC(M751MOTMDL *thisP, u32 volatile key, u32 attr);

/* fn_1_297B0: not yet written */

void fn_1_298C4(M751MOTMDL *thisP, u32 volatile key);

void fn_1_2993C(M751MOTMDL *thisP, u32 volatile key, u32 attr);

void fn_1_29A0C(M751CHAR *c, u32 key, u16 attr);

s32 fn_1_29A48(M751MOTMDL *volatile thisP);

u32 fn_1_29A8C(M751MOTENT *e, u32 key);

s16 fn_1_29AA0(M751MOTMDL *c, u32 volatile key);

void fn_1_29C1C(M751VEC *v, M751MOTENT *volatile pos, u32 n, M751MOTENT *val);

M751VEC *fn_1_2A254(M751VEC *v, s16 del);

void fn_1_2A2E0(M751VEC *v);

void fn_1_2A33C(M751MT *r, u32 seed);

void fn_1_2A3B0(M751MT *r, u32 *key, u32 len);

u32 fn_1_2A574(M751MT *r);

u32 fn_1_2A700(M751MT *r);

f32 fn_1_2A898(M751MT *r);

f32 fn_1_2AA5C(M751MT *r);

f32 fn_1_2AC20(M751MT *r);

f64 fn_1_2ADF4(M751MT *r);

f32 fn_1_2B16C(M751MT *r);

void *fn_1_2B33C(void *p, s32 slot, s32 arg);

void *fn_1_2B3A4(void *p, s16 del);

void fn_1_2B3FC(M751CHROBJ *o, s32 slot);

s32 fn_1_2B404(void *p);

s32 fn_1_2B46C(void *p);

s16 fn_1_2B488(void *p);

s32 fn_1_2B4A4(void *p);

s16 fn_1_2B4D0(void *p);

void fn_1_2B4EC(s32 *self, s32 type, s32 time);

s32 fn_1_2B5BC(void);

M751INTVEC *fn_1_2B774(M751INTVEC *thisP, s16 del);

M751INTVEC *fn_1_2B808(M751INTVEC *thisP, s16 del);

s32 fn_1_2B894(void *p);

s32 fn_1_2B944(void *p);

s32 fn_1_2B9F4(void *p);

f32 fn_1_2BAA4(void *p);

f32 fn_1_2BB6C(void *p);

f32 fn_1_2BC34(void *p);

f32 fn_1_2BCFC(void *p);

f32 fn_1_2BDC4(void *p);

f32 fn_1_2BE8C(void *p);

s32 fn_1_2BF54(void *p);

s32 fn_1_2C000(void *p);

s32 fn_1_2C0AC(void *p);

s32 fn_1_2C158(M751CHROBJ *p);

s32 fn_1_2C204(M751CHROBJ *p);

f32 fn_1_2C2B0(M751CHROBJ *o);

void fn_1_2C300(u8 v);

M751INTVEC *fn_1_2C310(M751INTVEC *thisP, s16 del);

void fn_1_2C394(M751S16VEC *v, u32 n, u16 *valp);

void fn_1_2C490(M751S16VEC *v, u16 *pos, u32 n, u16 *volatile val);

void RandSeed(u32 seed);

s32 RandNext(void);

s32 RandMod(s32 n);

f32 fn_1_2C8F4(void);

f32 fn_1_2C91C(f32 scale);

f32 fn_1_2C954(f32 a, f32 b);

void fn_1_2C9A4(void);


static u32 VecAllocMax(void)
{
    return M751_VEC_MAX;
}

static u32 VecMaxSize2(M751INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(M751INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M751INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M751INTVEC *vec)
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
    return ShellInst;
}

f32 M751_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M751SNDVIEW *view)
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

static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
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

static f32 M751_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M751_VecDtor(Vec *x)
{
    return x;
}

static M751MOTENT *M751_MotDtor(M751MOTENT *x)
{
    return x;
}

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

static u8 FnLessR(u8 *self, M751FUNCTOR **a, M751FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

static M751QENT *M751_QEntDtor(M751QENT *x)
{
    return x;
}

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M751QENT *a, M751QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}

static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

/* std::less<s32>. */
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

/* map::insert(pair): returns the node and whether it was new. */
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 RegLessR2(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* ---- intrusive circular list (LNODE) ---- */

/* Circular list is empty (sentinel points at itself). */
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

static s32 M751_ChrIsCom(M751CHROBJ *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}

static s32 M751_ChrPad(M751CHROBJ *p)
{
    return (u8)M751_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}

static u16 *S16V_Begin(M751S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}


static TREENODE **TRoot(TREE *m)
{
    return &m->root;
}

/* std::less<s32>. */
static u8 TLess(u8 *volatile self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 MapLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

/* Controller update: clear the snapshot and let the controller fill it. */
#pragma dont_inline on
#pragma cplusplus on
void fn_1_0(M751PAD *self)
{
    self->in.stickX = 0.0f;
    self->in.stickY = 0.0f;
    self->in.trigL = 0.0f;
    self->in.trigR = 0.0f;
    self->in.stickMag = 0.0f;
    self->in.btnDown = 0;
    self->in.btn = 0;
    ((M751VPad *)self)->Read(&self->in);
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Yaw in degrees of a direction (atan2(x, z)). */
f32 fn_1_A0(Vec *v)
{
    return 180.0 * atan2(v->x, v->z) / 3.141592653589793;
}

#pragma dont_inline on
/* Human controller constructor: reads the pad of the racer's player. */
M751PAD *fn_1_F8(M751PAD *thisP, M751RACER *racer)
{
    thisP->vtbl = (M751PADVTBL *)lbl_1_data_70;
    thisP->racer = racer;
    thisP->vtbl = (M751PADVTBL *)lbl_1_data_5C;
    {
        register s32 slot = racer->slot;

        thisP->padNo = GwPlayerConf[slot].padNo;
    }
    return thisP;
}
#pragma dont_inline reset

/* Human controller read: copy the stick, its length, buttons and analog triggers. */
void fn_1_144(M751PAD *thisP, M751INPUT *in)
{
    register s32 pad = thisP->padNo;
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadStkYf[pad];
    double mag;

    mag = sqrt(x * x + y * y);
    in->stickX = x;
    in->stickY = y;
    in->stickMag = mag;
    in->btnDown = HuPadBtnDown[pad];
    in->btn = HuPadBtn[pad];
    in->trigL = HuPadTrigLf[pad];
    in->trigR = HuPadTrigRf[pad];
}

/* COM controller constructor: listens for event 2 (drive) and 3 (stop), starts idle. */
M751COMPAD *fn_1_3D8(M751COMPAD *thisP, M751RACER *racer, s32 dif)
{
    thisP->vtbl = (M751PADVTBL *)lbl_1_data_70;
    thisP->racer = racer;
    thisP->vtbl = (M751PADVTBL *)lbl_1_data_48;
    thisP->dif = dif;
    thisP->lastPoint = -1;
    thisP->jitter = 0.0f;
    thisP->timer = 0.0f;
    thisP->gain = 1.0f;
    fn_1_22AA4(&thisP->listener, 0);
    M751_LISTEN(&thisP->listener, lbl_1_data_0, thisP, 2, fn_1_DAC);
    M751_LISTEN(&thisP->listener, lbl_1_data_C, thisP, 3, fn_1_DAC);
    fn_1_61C(thisP, 0);
    return thisP;
}

#pragma dont_inline on
/* COM controller dtor. */
M751COMPAD *fn_1_5A4(M751COMPAD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = (M751PADVTBL *)lbl_1_data_48;
        fn_1_22B38(&thisP->listener, -1);
        if (thisP != 0) {
            thisP->vtbl = (M751PADVTBL *)lbl_1_data_70;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* COM controller: switch state (0 idle, 1 drive); the table is a function-local static. */
void fn_1_61C(M751COMPAD *thisP, s32 state)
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
/* COM controller read: run the state delegate. */
void fn_1_6C4(register M751COMPAD *thisP, M751INPUT *in)
{
    if (__ptmf_test(&thisP->state)) {
        asm {
            mr r3, thisP
            lwz r4, in
            addi r12, thisP, 0x40
            bl __ptmf_scall
            nop
        }
    }
}
#pragma dont_inline reset

/* push_back of a pointer into a M751INTVEC. */
static void M751_PushPtr(M751INTVEC *v, void *val)
{
    s32 **pd = &v->data;
    s32 *end = *pd + v->count;

    VecInsert(v, end, 1, (s32 *)&val);
}

/* Vector set from loose components (args evaluated right to left). */
static void M751_VecSet(Vec *v, double x, double y, double z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* ===== Functions (address order) ===== */


void fn_1_714(void)
{
}

/* COM controller: once a second re-roll the trigger gain from the difficulty range. */
void fn_1_718(M751COMPAD *thisP)
{
    thisP->timer += 1.0 / 60.0;
    if (!(thisP->timer < 1.0f)) {
        thisP->gain = fn_1_2C954(lbl_1_rodata_4C[thisP->dif][0], lbl_1_rodata_4C[thisP->dif][1]);
        thisP->timer = 0.0f;
    }
}

/* COM drive state: aim at the next course point and steer with the analog triggers (L turns left, R right). */
void fn_1_7BC(M751COMPAD *thisP, M751INPUT *in)
{
    Vec dir;
    Vec pos;
    Vec aux;
    Vec target;
    Mtx m;
    f32 yaw;
    f32 aim;
    f32 diff;
    s32 point;

    fn_1_718(thisP);
    {
        M751RACER *r = thisP->racer;
        Vec t = r->pos;
        Vec *pt = &t;

        pos = *pt;
    }
    pos.z -= lbl_1_rodata_78[thisP->dif];
    fn_1_1116C(thisP->racer, m);
    PSMTXMultVec(m, &lbl_1_rodata_98, &dir);
    yaw = fn_1_A0(&dir);
    {
        void *course;

        {
            void *c0 = lbl_1_bss_8;
            void *c1 = c0;

            course = c1;
        }
        point = fn_1_829C(course, thisP->dif, &pos, &aux, &target);
    }
    if (thisP->lastPoint != point) {
        f32 j;

        thisP->lastPoint = point;
        j = lbl_1_rodata_88[thisP->dif];
        thisP->jitter = fn_1_2C954(-j, j);
    }
    target.x += thisP->jitter;
    PSVECSubtract(&target, &pos, &dir);
    PSVECNormalize(&dir, &dir);
    aim = fn_1_A0(&dir);
    diff = fmod(aim - yaw, 360.0);
    if (diff < 0.0f) {
        diff += 360.0f;
    }
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    diff /= 20.0f;
    in->trigL = 1.0f - diff;
    if (in->trigL > 1.0f) {
        in->trigL = 1.0f;
    }
    if (in->trigL < 0.0f) {
        in->trigL = 0.0f;
    }
    in->trigR = 1.0f + diff;
    if (in->trigR > 1.0f) {
        in->trigR = 1.0f;
    }
    if (in->trigR < 0.0f) {
        in->trigR = 0.0f;
    }
    in->trigR *= thisP->gain;
    in->trigL *= thisP->gain;
}

/* COM controller event 2: start driving. */
void fn_1_B9C(M751COMPAD *thisP)
{
    fn_1_61C(thisP, 1);
}

/* COM controller event 3: stop. */
void fn_1_C40(M751COMPAD *thisP)
{
    fn_1_61C(thisP, 0);
}

#pragma dont_inline on
/* Functor base dtor: restores the base vtable. */
void *fn_1_CE4(void **thisP, s16 del)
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

void fn_1_D3C(void)
{
}

#pragma dont_inline on
/* Pad controller dtor (vtable data_5C, base data_70). */
M751VTBLOBJ *fn_1_D40(M751VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_5C;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_70;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Create a functor (vtable data_84) from the bound member function and register it under key. */
void fn_1_DAC(M751LISTENER *reg, M751BOUND *src, s32 key)
{
    M751FUNCTOR *o = OpNew(sizeof(M751FUNCTOR));

    if (o != 0) {
        M751FUNCTOR *a = o;
        M751FUNCTOR *b;

        a->vtbl = &lbl_1_data_94;
        a->vtbl = lbl_1_data_84;
        a->bound.mfn = src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
#pragma dont_inline on
    fn_1_22C78(reg, o, key);
}
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
/* Functor base dtor: restores the base vtable. */
void *fn_1_E5C(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_94;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor dtor (vtable data_84, base data_94). */
M751VTBLOBJ *fn_1_EB4(M751VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_84;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor call: obj->*mfn(arg) with the bound object at +0x10. */
void fn_1_F20(register void *this0, register s32 a1)
{
    register void *thisP = this0;
    s32 arg = a1;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, thisP, 0x4
        bl __ptmf_scall
        nop
    }
}
#pragma dont_inline reset

/* Hook-model object base (vtable data_10C) with a derived class (vtable data_E8) that only loads the matrix. */
M751TRAIL *fn_1_F6C(M751TRAIL *thisP)
{
    M751TRAIL *base = thisP;

    fn_1_23774(base, 6);
    fn_1_25D08((M751HOOK *)base->sub10);
    base->vtbl = lbl_1_data_10C;
    base->vtbl14 = lbl_1_data_10C + 0x10;
    thisP->vtbl = lbl_1_data_E8;
    thisP->vtbl14 = lbl_1_data_E8 + 0x10;
    return thisP;
}

M751TRAIL *fn_1_FF0(M751TRAIL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_E8;
        thisP->vtbl14 = lbl_1_data_E8 + 0x10;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_10C;
            thisP->vtbl14 = lbl_1_data_10C + 0x10;
            fn_1_25D5C((struct M751Hook_s *)thisP->sub10, 0);
            fn_1_23850(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_1094(void)
{
}

/* Hook draw of the derived class: just load the camera matrix. */
void fn_1_1098(M751TRAIL *thisP, Mtx mtx)
{
    GXLoadPosMtxImm(mtx, 0);
}

/* Steam effect: particle hook trampoline (work = M751FX). */
void fn_1_10C4(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751FX *fx = particle->work;

    fn_1_14E8(fx, mtx);
}

#pragma dont_inline on
/* Steam effect constructor: 0x30 particles of res anim 3, camera from rodata_C0[cam]. */
M751FX *fn_1_1108(M751FX *thisP, s32 cam)
{
    HU3D_MODELID id;

    thisP->active = 0;
    thisP->stop = 0;
    thisP->scale = 0.0f;
    M751_RES_ANIM(thisP->anim, 3);
    id = Hu3DParticleCreate(thisP->anim, 0x30);
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet((s16)id, fn_1_10C4);
    Hu3DParticleColSet((s16)id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet((s16)id, 0.0f);
    Hu3DParticleBlendModeSet((s16)id, 0);
    Hu3DParticleHookSet((s16)id, fn_1_10C4);
    Hu3DModelLayerSet((s16)id, 5);
    Hu3DModelCameraSet((s16)id, lbl_1_rodata_C0[cam]);
    Hu3DModelPosSet((s16)id, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet((s16)id, 0.0f, 0.0f, 0.0f);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->model = (s16)id;
    return thisP;
}
#pragma dont_inline reset

/* Particle effect destructor (shared shape for every M751FX class). */
M751FX *fn_1_12D8(M751FX *thisP, s16 del)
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

/* Steam effect: respawn one particle above the effect position. */
void fn_1_1338(M751FX *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;

    d->time = 0;
    d->parManId = (RandNext() & 0xF) + 10;
    d->vel.x = 0.0f;
    d->vel.y = (150.0f + fn_1_2C91C(200.0f)) * (1.0 / 60.0);
    d->vel.z = 0.0f;
    d->accel.x = 200.0f * thisP->scale;
    d->pos.x = thisP->pos.x;
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z;
    d->pos.x += 100.0f * fn_1_2C954(-0.2f, 0.2f);
    d->pos.z += 100.0f * fn_1_2C954(-0.2f, 0.2f);
    d->scale = 100.0f * (0.2f + fn_1_2C91C(0.2f));
    d->zRot = 0.017453292f * fn_1_2C91C(360.0f);
    seed = RandNext();
    d->color.a = 0;
}

/* Steam effect hook: fade in to the alpha limit (accel.x), fade out by the per-particle step, rise and grow. */
void fn_1_14E8(M751FX *thisP, Mtx mtx)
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
                fn_1_1338(thisP, d);
            }
            alpha = d->color.a;
            if (d->time == 0) {
                alpha += 0x20;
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
/* Steam effect: start at pos with an alpha scale. */
void fn_1_186C(M751FX *thisP, Vec *pos, f32 scale)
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

/* Steam effect: restart at pos with every particle respawned at a random alpha. */
void fn_1_18E0(M751FX *thisP, Vec *pos)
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
        fn_1_1338(thisP, d);
        d->color.a = RandNext();
    }
}

#pragma dont_inline on
/* Stop respawning (the effect ends when the last particle fades). */
void fn_1_1AE8(M751FX *thisP)
{
    thisP->stop = 1;
}
#pragma dont_inline reset

void fn_1_1AF4(M751FX *thisP, s32 cam)
{
    Hu3DModelCameraSet(thisP->model, cam);
}

/* Dust effect: particle hook trampoline. */
void fn_1_1B30(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751FX *fx = particle->work;

    fn_1_1F4C(fx, mtx);
}

#pragma dont_inline on
/* Dust effect constructor: 0x20 particles of res anim 3 on camera bits 3. */
M751FX *fn_1_1B74(M751FX *thisP)
{
    s16 id;

    thisP->active = 0;
    M751_RES_ANIM(thisP->anim, 3);
    id = Hu3DParticleCreate(thisP->anim, 0x20);
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet((s32)id, fn_1_1B30);
    Hu3DParticleColSet((s32)id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet((s32)id, 0.0f);
    Hu3DParticleBlendModeSet((s32)id, 0);
    Hu3DParticleHookSet((s32)id, fn_1_1B30);
    Hu3DModelLayerSet((s32)id, 5);
    Hu3DModelCameraSet((s32)id, 3);
    Hu3DModelPosSet((s32)id, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet((s32)id, 0.0f, 0.0f, 0.0f);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->scale = 1.0f;
    thisP->model = (s32)id;
    return thisP;
}
#pragma dont_inline reset

M751FX *fn_1_1D20(M751FX *thisP, s16 del)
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

/* Dust effect: respawn one particle on the ground with a random outward velocity. */
void fn_1_1D80(M751FX *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;
    f32 scale;

    d->time = 0;
    d->parManId = (RandNext() & 7) + 3;
    d->vel.x = (100.0f * fn_1_2C954(-2.0f, 2.0f)) * (1.0 / 60.0);
    d->vel.y = (150.0f + fn_1_2C91C(200.0f)) * (1.0 / 60.0);
    d->vel.z = (100.0f * fn_1_2C954(-2.0f, 2.0f)) * (1.0 / 60.0);
    scale = thisP->scale;
    PSVECScale(&d->vel, &d->vel, scale);
    d->pos.x = thisP->pos.x;
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z;
    d->pos.y = 0.0f;
    d->scale = thisP->scale * (100.0f * (0.4f + fn_1_2C91C(0.4f)));
    d->zRot = 0.017453292f * fn_1_2C91C(360.0f);
    seed = RandNext();
    d->color.a = 0;
}

/* Dust effect hook: fade in by the per-particle step up to 200, fade out by 4, move with drag. */
void fn_1_1F4C(M751FX *thisP, Mtx mtx)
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
                alpha -= 4;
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

/* Dust effect: burst at pos (scale clamped to 2), every particle respawned. */
void fn_1_2144(M751FX *thisP, Vec *pos, f32 scale)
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
        fn_1_1D80(thisP, d);
        d->color.a = RandNext();
    }
}

/* Mist ring: particle hook trampoline. */
void fn_1_23A0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751FXOBJ *fx = particle->work;

    fn_1_2950(fx, mtx);
}

/* Mist ring constructor: up to 0x40 particles (32 per metre of radius) at pos. */
M751FXOBJ *fn_1_23E4(M751FXOBJ *thisP, s32 cam, Vec *pos, Vec *size, Vec *rot)
{
    HU3D_MODELID id;
    s32 cnt;

    fn_1_23774(thisP, 6);
    thisP->obj.vtbl = (void **)lbl_1_data_D8;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->size = *size;
    thisP->active = 0;
    thisP->stop = 0;
    thisP->cam = cam;
    {
        M751RES *res;

        {
            M751RES *r0 = lbl_1_bss_C;
            M751RES *r1 = r0;

            res = r1;
        }
        cnt = 32.0f * thisP->size.z;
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
    Hu3DParticleHookSet((s16)id, fn_1_23A0);
    Hu3DParticleColSet((s16)id, 0xE0, 0xFF, 0xFF);
    Hu3DParticleTPLvlSet((s16)id, 0.0f);
    Hu3DParticleBlendModeSet((s16)id, 0);
    Hu3DParticleHookSet((s16)id, fn_1_23A0);
    Hu3DModelLayerSet((s16)id, 5);
    Hu3DModelCameraSet((s16)id, lbl_1_rodata_C0[cam]);
    Hu3DModelPosSetV((s16)id, &thisP->pos);
    Hu3DModelRotSetV((s16)id, &thisP->rot);
    thisP->active = 1;
    thisP->stop = 0;
    Hu3DModelAttrReset((s16)id, M751_ATTR_DISPOFF);
    thisP->rot.x = rot->x;
    thisP->rot.y = rot->y;
    thisP->rot.z = rot->z;
    fn_1_2CEC(thisP, pos);
    thisP->model = (s16)id;
    return thisP;
}

M751PARTICLE *fn_1_260C(M751PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_D8;
        thisP->particle->work = NULL;
        Hu3DModelKill(thisP->model);
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Mist ring update: hidden while it is more than 1000 behind or 3000 in front of its camera. */
void fn_1_2684(M751FXOBJ *thisP)
{
    M751CAMRIG *rig;

    {
        M751CAMRIG *c0 = lbl_1_bss_18;
        M751CAMRIG *c1 = c0;

        rig = c1;
    }
    {
        Vec eye = fn_1_B638(rig, thisP->cam);
        f32 dz = thisP->pos.z - eye.z;

        if (dz > 1000.0f || dz < -3000.0f) {
            Hu3DModelAttrSet(thisP->model, M751_ATTR_DISPOFF);
        } else {
            Hu3DModelAttrReset(thisP->model, M751_ATTR_DISPOFF);
        }
    }
}

/* Mist ring: respawn one particle on the circle of radius 100 * size.z (angle 30..150 degrees). */
void fn_1_2760(M751FXOBJ *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;
    f32 r;
    f32 a;

    d->time = 0;
    d->parManId = (RandNext() & 0xF) + 10;
    d->vel.x = 0.0f;
    d->vel.y = (150.0f + fn_1_2C91C(200.0f)) * (1.0 / 60.0);
    d->vel.z = fn_1_2C91C(100.0f) * (1.0 / 60.0);
    r = 100.0f * thisP->size.z;
    a = M_PI * (30.0f + fn_1_2C91C(120.0f)) / 180.0;
    d->pos.x = r * cos(a);
    d->pos.y = 0.0f;
    d->pos.z = r * sin(a);
    d->scale = 0.5f * thisP->size.z * (100.0f * (0.4f + fn_1_2C91C(0.2f)));
    d->zRot = 0.017453292f * fn_1_2C91C(360.0f);
    seed = RandNext();
    d->color.a = 0;
}

/* Mist ring hook: fade in by the per-particle step up to 200, fade out, rise and drift. */
void fn_1_2950(M751FXOBJ *thisP, Mtx mtx)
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
                fn_1_2760(thisP, d);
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
void fn_1_2CEC(M751FXOBJ *thisP, Vec *pos)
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
        fn_1_2760(thisP, d);
        d->color.a = RandNext();
    }
}

/* Bubble-ring effect: stop respawning. */
void fn_1_2F34(M751FXOBJ *thisP)
{
    thisP->stop = 1;
}

void fn_1_2F40(M751FXOBJ *thisP, s32 cam)
{
    Hu3DModelCameraSet(thisP->model, cam);
}

/* Ripple: model hook trampoline (hookData = the ripple). */
void fn_1_2F7C(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_3278(model->hookData, mtx);
}

#pragma dont_inline on
/* Ripple constructor: hook model on layer 5 with res anim 4. */
M751RIPPLE *fn_1_2FB4(M751RIPPLE *thisP, s32 cam)
{
    fn_1_23774(thisP, 6);
    fn_1_27884(&thisP->rec, fn_1_2F7C);
    thisP->obj.vtbl = (void **)lbl_1_data_C8;
    thisP->active = 0;
    thisP->t = 0.0f;
    thisP->alpha = 0.0f;
    M751_RES_ANIM(thisP->anim, 4);
    fn_1_2818C(&thisP->rec, thisP);
    fn_1_27FE0(&thisP->rec, 5);
    fn_1_28018(&thisP->rec, lbl_1_rodata_C0[cam]);
    return thisP;
}
#pragma dont_inline reset

M751MODELREC *fn_1_30A4(M751MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_27C04((M751MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

/* Ripple dtor. */
M751RIPPLE *fn_1_3104(M751RIPPLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_C8;
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_27C04(&thisP->rec, -1);
            }
        }
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* Ripple: start at pos (20 below) with rotation and opacity. */
void fn_1_318C(M751RIPPLE *thisP, Vec *pos, Vec *rot, f32 alpha)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->pos.y -= 20.0f;
    thisP->rot.x = rot->x;
    thisP->rot.y = rot->y;
    thisP->rot.z = rot->z;
    thisP->alpha = alpha;
    thisP->active = 1;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_31E4(M751RIPPLE *thisP, s32 cam)
{
    fn_1_28018(&thisP->rec, cam);
}
#pragma dont_inline reset

/* Ripple update: advance t by 1/60 and stop at 1. */
void fn_1_321C(M751RIPPLE *thisP)
{
    if (thisP->active) {
        thisP->t += 1.0 / 60.0;
        if (!(thisP->t < 1.0f)) {
            thisP->t = 0.0f;
            thisP->active = 0;
        }
    }
}

/* Ripple draw: quad of 200x200 scaled up to 2.5x while it fades. */
void fn_1_3278(M751RIPPLE *thisP, Mtx cam)
{
    Mtx mT;
    Mtx mS;
    Mtx mR;
    f32 alpha;
    f32 s;

    if (thisP->active) {
        alpha = 255.0f * (1.0f - thisP->t) * thisP->alpha;
        if (alpha <= 0.0f) {
            return;
        }
        PSMTXTrans(mT, thisP->pos.x, thisP->pos.y, thisP->pos.z);
        s = 1.0f + 1.5f * thisP->t;
        PSMTXScale(mS, s, 1.0f, s);
        PSMTXRotRad(mR, 'y', 0.017453292f * (180.0f + thisP->rot.y));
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
        GXWGFifo.f32 = -100.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = -100.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 100.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = -100.0f;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 100.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 100.0f;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = 1.0f;
        GXWGFifo.f32 = -100.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 100.0f;
        GXWGFifo.f32 = 0.0f;
        GXWGFifo.f32 = 1.0f;
    }
}

/* Wave rings: model hook trampoline. */
void fn_1_3770(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_3B24(model->hookData, mtx);
}

#pragma dont_inline on
/* Wave rings constructor: hook model on layer 5 with res anim 4, ring phases 0, 1/3, 2/3. */
M751RINGS *fn_1_37A8(M751RINGS *thisP, s32 cam, Vec *pos, Vec *rot, Vec *size)
{
    s32 i;

    fn_1_23774(thisP, 6);
    fn_1_27884(&thisP->rec, fn_1_3770);
    thisP->obj.vtbl = (void **)lbl_1_data_B8;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->size = *size;
    thisP->cam = cam;
    M751_RES_ANIM(thisP->anim, 4);
    fn_1_2818C(&thisP->rec, thisP);
    fn_1_27FE0(&thisP->rec, 5);
    fn_1_28018(&thisP->rec, lbl_1_rodata_C0[cam]);
    for (i = 0; i < 3; i++) {
        thisP->t[i] = 0.33333334f * i;
    }
    return thisP;
}
#pragma dont_inline reset

/* Wave rings dtor. */
M751RINGS *fn_1_3918(M751RINGS *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_B8;
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_27C04(&thisP->rec, -1);
            }
        }
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Wave rings update: advance the phases (2 s period) and hide the model when far from its camera. */
void fn_1_39A0(M751RINGS *thisP)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        thisP->t[i] += 1.0 / 120.0;
        if (thisP->t[i] > 1.0f) {
            thisP->t[i] -= 1.0f;
        }
    }
    {
        M751CAMRIG *rig;

        {
            M751CAMRIG *c0 = lbl_1_bss_18;
            M751CAMRIG *c1 = c0;

            rig = c1;
        }
        {
            Vec eye = fn_1_B638(rig, thisP->cam);
            f32 dz = thisP->pos.z - eye.z;

            if (dz > 1000.0f || dz < -3000.0f) {
                M751MODELREC *r0 = (M751MODELREC *)thisP;
                M751MODELREC *rec;
                s16 m;
                s16 id;

                if (r0 != 0) {
                    r0 = &((M751RINGS *)r0)->rec;
                }
                rec = r0;
                m = (s32)rec->model; // MATCH HACK
                id = m;
                Hu3DModelAttrSet(id, M751_ATTR_DISPOFF);
            } else {
                M751MODELREC *r0 = (M751MODELREC *)thisP;
                M751MODELREC *rec;
                s16 m;
                s16 id;

                if (r0 != 0) {
                    r0 = &((M751RINGS *)r0)->rec;
                }
                rec = r0;
                m = (s32)rec->model; // MATCH HACK
                id = m;
                Hu3DModelAttrReset(id, M751_ATTR_DISPOFF);
            }
        }
    }
}

/* Wave rings draw: three quads that grow with their phase and fade out. */
void fn_1_3B24(M751RINGS *thisP, Mtx cam)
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
        r = 100.0f * (1.5f * (thisP->t[i] * thisP->size.z));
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

/* Spray: particle hook trampoline. */
void fn_1_3FE0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M751SPRAY *fx = particle->work;

    fn_1_440C(fx, mtx);
}

/* Spray constructor: 0x40 particles of res anim 6, camera from rodata_C0[cam]. */
M751SPRAY *fn_1_4024(M751SPRAY *thisP, s32 cam)
{
    HU3D_MODELID id;

    thisP->active = 0;
    thisP->stop = 0;
    M751_RES_ANIM(thisP->anim, 6);
    id = Hu3DParticleCreate(thisP->anim, 0x40);
    thisP->particle = Hu3DData[(s16)id].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet((s16)id, fn_1_3FE0);
    Hu3DParticleColSet((s16)id, 0xE0, 0xFF, 0x90);
    Hu3DParticleTPLvlSet((s16)id, 0.0f);
    Hu3DParticleBlendModeSet((s16)id, 0);
    Hu3DParticleHookSet((s16)id, fn_1_3FE0);
    Hu3DModelLayerSet((s16)id, 5);
    Hu3DModelCameraSet((s16)id, lbl_1_rodata_C0[cam]);
    Hu3DModelPosSet((s16)id, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet((s16)id, 0.0f, 0.0f, 0.0f);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->vel.x = 0.0f;
    thisP->vel.y = 0.0f;
    thisP->vel.z = 0.0f;
    thisP->model = (s16)id;
    return thisP;
}

M751SPRAY *fn_1_4214(M751SPRAY *thisP, s16 del)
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

/* Spray: respawn one particle near the effect position. */
void fn_1_4274(M751SPRAY *thisP, HU3D_PARTICLE_DATA *d)
{
    s32 seed;

    d->time = 0;
    d->parManId = (RandNext() & 0xF) + 10;
    d->vel.x = 0.0f;
    d->vel.y = (150.0f + fn_1_2C91C(200.0f)) * (1.0 / 60.0);
    d->vel.z = 0.0f;
    d->pos.x = thisP->pos.x;
    d->pos.y = thisP->pos.y;
    d->pos.z = thisP->pos.z;
    d->pos.x += 100.0f * fn_1_2C954(-0.2f, 0.2f);
    d->pos.z += 100.0f * fn_1_2C954(-0.2f, 0.2f);
    d->scale = 100.0f * (0.2f + fn_1_2C91C(0.2f));
    d->zRot = 0.017453292f * fn_1_2C91C(360.0f);
    seed = RandNext();
    d->color.a = 0;
}

/* Spray hook: fade in by the per-particle step up to 200, fade out, rise and grow. */
void fn_1_440C(M751SPRAY *thisP, Mtx mtx)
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
                fn_1_4274(thisP, d);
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

/* Spray: start at pos. */
void fn_1_4748(M751SPRAY *thisP, Vec *pos)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
    thisP->active = 1;
    thisP->stop = 0;
    Hu3DModelAttrReset(thisP->model, M751_ATTR_DISPOFF);
}

void fn_1_47B0(M751SPRAY *thisP, Vec *vel)
{
    thisP->vel.x = vel->x;
    thisP->vel.y = vel->y;
    thisP->vel.z = vel->z;
}

/* Spray: restart at pos with every particle respawned at a random alpha. */
void fn_1_47CC(M751SPRAY *thisP, Vec *pos)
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
        fn_1_4274(thisP, d);
        d->color.a = RandNext();
    }
}

void fn_1_49BC(M751SPRAY *thisP)
{
    thisP->stop = 1;
}

void fn_1_49C8(M751SPRAY *thisP, s32 cam)
{
    Hu3DModelCameraSet(thisP->model, cam);
}

/* Shadow: model hook trampoline. */
void fn_1_4A04(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_4C80(model->hookData, mtx);
}

#pragma dont_inline on
/* Shadow constructor: hook model with res anim 5, visible, on the given layer and camera bits. */
M751SHADOW *fn_1_4A3C(M751SHADOW *thisP, s32 cam, f32 size, s32 layer)
{
    fn_1_23774(thisP, 6);
    fn_1_27884(&thisP->rec, fn_1_4A04);
    thisP->obj.vtbl = (void **)lbl_1_data_A8;
    thisP->size = size;
    M751_RES_ANIM(thisP->anim, 5);
    fn_1_27C84(&thisP->rec, M751_ATTR_DISPOFF);
    fn_1_27C4C(&thisP->rec, 0x4000);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    fn_1_2818C(&thisP->rec, thisP);
    fn_1_27FE0(&thisP->rec, layer);
    fn_1_28018(&thisP->rec, cam);
    return thisP;
}
#pragma dont_inline reset

/* Shadow dtor. */
M751SHADOW *fn_1_4B4C(M751SHADOW *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_A8;
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_27C04(&thisP->rec, -1);
            }
        }
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_4BD4(M751SHADOW *thisP, Vec *pos)
{
    thisP->pos.x = pos->x;
    thisP->pos.y = pos->y;
    thisP->pos.z = pos->z;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_4BF0(M751SHADOW *thisP, s32 cam)
{
    fn_1_28018(&thisP->rec, cam);
}
#pragma dont_inline reset

void fn_1_4C28(void)
{
}

#pragma dont_inline on
/* Shadow: show (1) or hide. */
void fn_1_4C2C(M751SHADOW *thisP, u8 show)
{
    if (show == 1) {
        fn_1_27C84(&thisP->rec, M751_ATTR_DISPOFF);
    } else {
        fn_1_27C4C(&thisP->rec, M751_ATTR_DISPOFF);
    }
}
#pragma dont_inline reset

/* Shadow draw: dark blue square, depth test off. */
void fn_1_4C80(M751SHADOW *thisP, Mtx cam)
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
        GXColor color = { 0x00, 0x00, 0x40, 0xB4 };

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

/* Base of the marker class: only the vtable pointers and the sub object are torn down. */
M751MARK *fn_1_502C(M751MARK *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_10C;
        thisP->vtbl14 = lbl_1_data_10C + 0x10;
        fn_1_25D5C((struct M751Hook_s *)thisP->sub10, 0);
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_50AC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_502C
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_50B4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_1098
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_50BC(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_FF0
}

/* Loads a sprite file and locks it in memory. */
ANIMDATA *fn_1_50C4(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

/* vector<T *> default constructor (the base class constructor takes `this` through one more copy). */
static void M751_IntVecBaseCtor(M751INTVEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = NULL;
}

static void M751_IntVecCtor(M751INTVEC *v)
{
    M751INTVEC *base = v;

    M751_IntVecBaseCtor(base);
}

/* vector<T *>::push_back() -> end() -> the data accessor. */
static s32 **M751_IntVecData(M751INTVEC *v)
{
    return &v->data;
}

static s32 *M751_IntVecEnd(M751INTVEC *v)
{
    return *M751_IntVecData(v) + v->count;
}

static void M751_PushBack(M751INTVEC *v, void *val)
{
    VecInsert(v, M751_IntVecEnd(v), 1, (s32 *)&val);
}

/* The member constructors of the resource holder. */
static void M751_ResMembersCtor(M751RES *r)
{
    M751_IntVecCtor(&r->anims);
    M751_IntVecCtor(&r->models);
}

/* Resource holder constructor (singleton bss_C): loads the seven sprite anims and listens for events 0 and 2. */
M751RES *fn_1_5110(M751RES *thisP)
{
    lbl_1_bss_C = thisP;
    fn_1_1E240(thisP);
    thisP->vtbl = lbl_1_data_130;
    M751_ResMembersCtor(thisP);
    M751_PushBack(&thisP->anims, fn_1_50C4(0x810009));
    M751_PushBack(&thisP->anims, fn_1_50C4(0x81000B));
    M751_PushBack(&thisP->anims, fn_1_50C4(0x81000A));
    M751_PushBack(&thisP->anims, fn_1_50C4(0x81000C));
    M751_PushBack(&thisP->anims, fn_1_50C4(0x81000D));
    M751_PushBack(&thisP->anims, fn_1_50C4(0x81000E));
    M751_PushBack(&thisP->anims, fn_1_50C4(0x81000F));
    fn_1_1E348(thisP, 0);
    fn_1_1E348(thisP, 2);
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M751INTVEC *fn_1_5490(M751INTVEC *thisP, s16 del)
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

M751INTVEC *fn_1_5524(M751INTVEC *thisP, s16 del)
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

/* Vector buffer owners: free the buffer, then the object itself. */
M751INTVEC *fn_1_55B0(M751INTVEC *thisP, s16 del)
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

M751INTVEC *fn_1_5644(M751INTVEC *thisP, s16 del)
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
/* Resource holder dtor: kill the sprite anims and models, free both vectors, clear the singleton. */
M751RES *fn_1_56D0(M751RES *thisP, s16 del)
{
    if (thisP != 0) {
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

        thisP->vtbl = lbl_1_data_130;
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
        fn_1_64F4(&thisP->models);
        if (&thisP->models != 0) {
            if (&thisP->models != 0) {
                if (&thisP->models != 0) {
                    s32 **pd2 = &thisP->models.data;

                    if (*pd2 != 0) {
                        s32 **pd3 = &thisP->models.data;

                        buf = *pd3;
                        OpDelete(buf);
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

                        buf2 = *pd3;
                        OpDelete(buf2);
                    }
                }
            }
        }
        fn_1_1E25C(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_C = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* Setup: camera rig (0xDC bytes). */
void fn_1_585C(M751RES *thisP)
{
    void *obj = OpNew(0xDC);

    if (obj != 0) {
        obj = fn_1_B030(obj);
    }
}

/* Setup: 8 byte helper object. */
void fn_1_58A0(M751RES *thisP)
{
    void *obj = OpNew(8);

    if (obj != 0) {
        obj = fn_1_8064(obj);
    }
}

/* Setup: background, fog, the three stage models and the stage objects. */
void fn_1_58E4(M751RES *thisP)
{
    s32 i;

    Hu3DBGColorSet(0, 0, 0);
    Hu3DFogSet(2000.0f, 12000.0f, 0xFF, 0xFF, 0xFF);
    {
        M751MODELREC *m;

        MDLNEW(m, 0x810001);
        fn_1_27FE0(m, 0);
        fn_1_28018(m, 3);
        {
            s32 **pd = &thisP->models.data;
            s32 *end = *pd + thisP->models.count;

            VecInsert(&thisP->models, end, 1, (s32 *)&m);
        }
    }
    {
        M751MODELREC *m;

        MDLNEW(m, 0x810002);
        fn_1_27FE0(m, 5);
        fn_1_28018(m, 3);
        fn_1_27C4C(m, 0x4000);
        {
            s32 **pd = &thisP->models.data;
            s32 *end = *pd + thisP->models.count;

            VecInsert(&thisP->models, end, 1, (s32 *)&m);
        }
    }
    {
        M751MODELREC *m;

        MDLNEW(m, 0x810010);
        fn_1_27FE0(m, 0);
        fn_1_28018(m, 3);
        fn_1_27C4C(m, 0x4000);
        fn_1_27C4C(m, M751_ATTR_DISPOFF);
        {
            s32 **pd = &thisP->models.data;
            s32 *end = *pd + thisP->models.count;

            VecInsert(&thisP->models, end, 1, (s32 *)&m);
        }
    }
    {
        void *o = OpNew(0x4C);

        if (o != 0) {
            o = fn_1_C7BC(o);
        }
    }
    for (i = 0; i < 2; i++) {
        void *o = OpNew(0x24);

        if (o != 0) {
            o = fn_1_CD70(o, i);
        }
    }
    {
        void *o = OpNew(0x2C);

        if (o != 0) {
            o = fn_1_D6E8(o);
        }
    }
}

/* Setup: one racer per screen half, in player order. */
void fn_1_5B2C(M751RES *thisP)
{
    s32 order[4];
    s32 i;

    fn_1_14928(order);
    for (i = 0; i < 2; i++) {
        void *o = OpNew(0x30C);

        if (o != 0) {
            o = fn_1_DFF0(o, i, order);
        }
    }
}

/* Setup: the two course objects on the course model, then the 0x5C and 0x44 objects. */
void fn_1_5B9C(M751RES *res)
{
    Vec pos;
    Vec rot;
    s32 i;

    pos = lbl_1_rodata_190;
    rot = lbl_1_rodata_19C;
    for (i = 0; i < 2; i++) {
        void *o = OpNew(0x9C);

        if (o != 0) {
            M751MODELREC ***pd = (M751MODELREC ***)&res->models.data;
            M751MODELREC **a = *pd + 2;
            M751MODELREC **b = a;

            o = fn_1_115B8(o, *b, i, 1, &pos, &rot);
        }
    }
    {
        Vec pos2;
        Vec rot2;
        void *o;
        void *o2;

        pos2 = lbl_1_rodata_1A8;
        rot2 = lbl_1_rodata_1B4;
        o = OpNew(0x5C);
        if (o != 0) {
            o = fn_1_7268(o, &pos2, &rot2);
        }
        o2 = OpNew(0x44);
        if (o2 != 0) {
            o2 = fn_1_87D8(o2);
        }
    }
}

/* Setup: place mist rings and wave rings (one per screen) at every object of the layout model 0x810004. */
void fn_1_5CF0(M751RES *thisP)
{
    M751MODELREC *layout;
    HSF_DATA *hsf;
    HSF_OBJECT *obj;
    void *o;
    void *o2;
    s32 n;
    s32 i;
    Vec pos;
    Vec rot;
    Vec scale;

    MDLNEW(layout, 0x810004);
    {
        s16 id = (s16)layout->model; // MATCH HACK

        hsf = Hu3DData[id].hsf;
    }
    obj = hsf->object;
    for (n = 0; n < hsf->objectNum; n++, obj++) {
        if (0.0f == obj->mesh.base.pos.x && 0.0f == obj->mesh.base.pos.z) {
            continue;
        }
        M751_VecSet(&pos, obj->mesh.base.pos.x, obj->mesh.base.pos.y, obj->mesh.base.pos.z);
        M751_VecSet(&scale, obj->mesh.base.scale.x, obj->mesh.base.scale.y, obj->mesh.base.scale.z);
        M751_VecSet(&rot, obj->mesh.base.rot.x, obj->mesh.base.rot.y, obj->mesh.base.rot.z);
        for (i = 0; i < 2; i++) {
            o = OpNew(0x48);
            if (o != 0) {
                o = fn_1_23E4(o, i, &pos, &scale, &rot);
            }
            o2 = OpNew(0x4C);
            if (o2 != 0) {
                o2 = fn_1_37A8(o2, i, &pos, &rot, &scale);
            }
        }
    }
    if (layout != 0) {
        if (layout != 0) {
            fn_1_27C04(layout, -1);
        }
        OpDelete(layout);
    }
}

void fn_1_5F50(M751RES *thisP)
{
}

/* Setup: the 0x68 byte game state object. */
void fn_1_5F54(M751RES *thisP)
{
    void *o = OpNew(0x68);

    if (o != 0) {
        o = fn_1_13E5C(o);
    }
}

#pragma dont_inline on
/* Resource holder event handler. */
void fn_1_5F98(M751RES *thisP, M751EVENT *ev)
{
    switch (ev->key) {
        case 0:
            fn_1_6010(thisP, ev);
            break;
        case 2:
            fn_1_6014(thisP, ev);
            break;
    }
}
#pragma dont_inline reset

void fn_1_6010(struct M751Res_s *thisP, struct M751Event_s *ev)
{
}

/* Event 2 on the resource holder: reads the value of sub types 0 and 2 (unused). */
void fn_1_6014(M751RES *thisP, M751EVENT *ev)
{
    s32 a;
    s32 b;

    switch (ev->type) {
        case 0:
            a = ev->value;
            break;
        case 2:
            b = ev->value;
            break;
    }
}

M751INTVEC *fn_1_605C(M751INTVEC *thisP, s16 del)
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

/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void VecInsert(M751INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M751INTVEC *volatile av;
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
        M751INTVEC *volatile vt = vec;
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
        M751INTVEC *volatile cv = vec;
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
        M751INTVEC *volatile ca = vec;
        M751INTVEC *volatile cb;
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
        M751INTVEC *volatile av0 = vec;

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
        M751INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_6498(M751VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* delete of a model record: kill it, then free it. */
static void M751_ModelRecDelete(M751MODELREC *m)
{
    if (m != 0) {
        if (m != 0) {
            fn_1_27C04(m, -1);
        }
        OpDelete(m);
    }
}

static M751MODELREC **M751_MrvBegin(M751INTVEC *v)
{
    M751MODELREC **pd = (M751MODELREC **)&v->data;
    return (M751MODELREC **)*pd;
}

static M751MODELREC **M751_MrvEnd(M751INTVEC *v)
{
    M751MODELREC **pd = (M751MODELREC **)&v->data;
    return (M751MODELREC **)((u8 *)*pd + v->count * 4);
}

#pragma dont_inline off
/* Model vector clear: kill and delete every model record. */
void fn_1_64F4(M751INTVEC *v)
{
    M751MODELREC **it = M751_MrvBegin(v);
    M751MODELREC **end = M751_MrvEnd(v);

    while (it != end) {
        M751MODELREC *m = *it++;

        (void)m; /* MATCH HACK */
        M751_ModelRecDelete(m);
    }
    v->count = 0;
}
#pragma dont_inline reset

#pragma inline_max_size(200) /* keeps fn_1_5110 out of line */
/* Game constructor: shell, game thread, world (hub, registry, resources), race clock, random seed, 3D viewports. */
M751GAME *fn_1_6590(M751GAME *thisP)
{
    M751WORLD *wc;
    M751RACETIMER *tc;
    M751WORLD *a;
    M751RACETIMER *t;

    GameShell_ctor(&thisP->shell);
    fn_1_2D4E0(thisP->thread, 0x10000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_178;
    *(void **)thisP->thread = &lbl_1_data_178[6];
    {
        M751WORLD *w = OpNew(sizeof(M751WORLD));

        if (w != 0) {
            a = w;

            fn_1_1DB14(a);
            fn_1_238BC((M751REG *)a->registry);
            fn_1_5110(&a->res);
            {
                M751WORLD *b = a;

                w = b;
            }
        }
        wc = w;
        thisP->world = wc;
    }
    thisP->winSide = -1;
    {
        t = OpNew(sizeof(M751RACETIMER));

        if (t != 0) {
            t = fn_1_13AE4(t, GWMgRecordGet(9));
        }
        tc = t;
        thisP->timer = tc;
    }
    RandSeed(OSGetTick());
    fn_1_15C00(3, 0x30, 0x50, 1.2f);
    return thisP;
}
#pragma inline_max_size(512)

/* Game destructor. */
#pragma cplusplus on
M751GAME *fn_1_6694(M751GAME *self, s16 del)
{
    if (self != 0) {
        self->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_178;
        *(void **)self->thread = &lbl_1_data_178[6];
        if (&self->timer != 0) {
            M751RACETIMER *t = self->timer;

            if (t != 0) {
                t = (M751RACETIMER *)((M751V8 *)t)->Dtor(1);
            }
        }
        if (&self->world != 0) {
            M751WORLD *w = self->world;

            if (w != 0) {
                fn_1_56D0(&w->res, -1);
                fn_1_239CC(w->registry, -1);
                fn_1_1DBE8(w, -1);
                OpDelete(w);
            }
        }
        fn_1_2D55C(self->thread, 0);
        GameShell_dtor(&self->shell, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

#pragma dont_inline on
/* Game setup (vtable slot): build every object of the minigame. */
void fn_1_679C(M751GAME *thisP)
{
    M751RES *res;

    {
        M751RES *r0 = lbl_1_bss_C;
        M751RES *r1 = r0;

        res = r1;
    }

    fn_1_58A0(res);
    fn_1_585C(res);
    fn_1_58E4(res);
    fn_1_5B9C(res);
    fn_1_5B2C(res);
    fn_1_5CF0(res);
    fn_1_5F50(res);
    fn_1_5F54(res);
}
#pragma dont_inline reset

/* Game vtable 0x10: hand control to the game thread until it yields, then run the engine updates. */
void Game_Update(M751GAME *game)
{
    ThreadResume(game->thread, 0);
    EngineUpdateA();
    EngineUpdateB();
}

/* Game thread: intro, race until a racer finishes or time runs out, pick the winner, record, results. */
void Game_Run(M751GAME *thisP)
{
    M751RACETIMER *volatile tv;
    M751RACETIMER *volatile tv2;
    s32 volatile r0;
    s32 volatile r1;
    M751RACETIMER *volatile tv3;
    void *th;
    void *th2;
    s32 i;
    s32 record;
    M751CAMRIG *rig;
    M751RACETIMER *tr;
    s32 jingle;
    s32 se;
    s32 bgm;
    M751CAMRIG *c0;
    M751CAMRIG *c1;
    M751RACETIMER *t0;
    M751RACETIMER *t1;
    M751RACETIMER *t2;

    WipeFadeIn();
    se = fn_1_15B80(0x67F);
    SeqLog(0, 0, 0.0f);
    c0 = lbl_1_bss_18;
    c1 = c0;
    rig = c1;
    while (!rig->unkC4) {
        ThreadYield(thisP->thread, 0);
    }
    bgm = HuAudBGMPlay(0x3C);
    GameShell_MesStart();
    SeqLog(0, 1, 0.0f);
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(thisP->thread, 0);
    }
    SeqLog(0, 2, 0.0f);
    t0 = thisP->timer;
    fn_1_13D08(t0);
    while (!fn_1_6B48(thisP)) {
        t1 = thisP->timer;
        if (!(fn_1_13DF4(t1) < SecToFrames(270))) {
            t2 = thisP->timer;
            fn_1_13C84(t2);
        }
        ThreadYield(thisP->thread, 0);
    }
    fn_1_6D48(thisP);
    HuAudSStreamFadeOut(bgm, 1000);
    SeqLog(0, 3, 0.0f);
    GameShell_MesFinish();
    tv = thisP->timer;
    fn_1_13CCC(tv);
    for (i = 0; i < SecToFrames(2); i++) {
        ThreadYield(thisP->thread, 0);
    }
    th = thisP;
    if (th != 0) {
        th = (u8 *)th + 0x30;
    }
    GameShell_FadeOutWait(th);
    fn_1_1E39C(0, 4, &thisP->winSide, 0.0f);
    th2 = thisP;
    if (th2 != 0) {
        th2 = (u8 *)th2 + 0x30;
    }
    GameShell_FadeInWait(th2);
    if ((u8)fn_1_6F88(thisP) == 1 && !_CheckFlag(0x10010)) {
        tv2 = thisP->timer;
        tr = tv2;
        r0 = tr->record;
        r1 = r0;
        record = r1;
        GWMgRecordSet(9, record);
        GameShell_ShowRecord(record);
        tv3 = thisP->timer;
        fn_1_13E24(tv3, record);
        while (!(u8)GameShell_MesDone()) {
            ThreadYield(thisP->thread, 0);
        }
    }
    if (thisP->winSide == -1) {
        jingle = 0x6A;
    } else {
        jingle = 0x68;
    }
    HuAudJinglePlay(jingle);
    fn_1_1E39C(0, 5, &thisP->winSide, 0.0f);
    GameShell_ShowResult();
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(thisP->thread, 0);
    }
    fn_1_15BA8(se);
    GameShell_Finish();
    while (1) {
        ThreadYield(thisP->thread, -1);
    }
}

/* Race over: some racer reached the goal or the clock ran out. */
u8 fn_1_6B48(M751GAME *thisP)
{
    M751INTVEC list;
    M751INTVEC *v;
    s32 i;
    u8 done;
    M751RACER *r;
    s32 *p;
    s32 n;
    u8 ret;
    M751INTVEC *a;
    s32 *d;
    s32 c;
    s32 *p0;
    u8 g;
    struct M751RaceTimer_s *tm;

    a = &list;
    v = a;
    v->unk0 = 0;
    v->count = 0;
    v->data = NULL;
    fn_1_243C0(2, &list);
    c = list.count;
    n = c;
    done = 0;
    for (i = 0; i < n; i++) {
        p0 = list.data + i;
        p = p0;
        r = (M751RACER *)*p;
        g = r->goal;
        if (g) {
            done = 1;
        }
    }
    tm = thisP->timer;
    if (fn_1_13D98(tm)) {
        done = 1;
    }
    ret = done;
    if (list.data != 0) {
        d = list.data;
        OpDelete(d);
    }
    return ret;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M751INTVEC *fn_1_6C28(M751INTVEC *thisP, s16 del)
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

M751INTVEC *fn_1_6CBC(M751INTVEC *thisP, s16 del)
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

/* Decide the winning side: the only finisher, a coin flip if both finished, -1 if none. */
void fn_1_6D48(M751GAME *thisP)
{
    M751INTVEC list;
    s32 n;
    s32 cnt;
    s32 last;
    s32 i;
    s32 w;
    M751INTVEC *a;
    s32 *d;
    s32 c;
    s32 *p0;
    u8 g;
    M751RACER *r;
    s32 *p;

    {
        M751INTVEC *v;

        a = &list;
        v = a;

        v->unk0 = 0;
        v->count = 0;
        v->data = NULL;
    }
    fn_1_243C0(2, &list);
    c = list.count;
    n = c;
    cnt = 0;
    last = 0;
    for (i = 0; i < n; i++) {
        p0 = list.data + i;
        p = p0;
        r = (M751RACER *)*p;
        g = r->goal;

        if (g) {
            last = i;
            cnt++;
        }
    }
    if (cnt == 0) {
        thisP->winSide = -1;
    } else if (cnt == 2) {
        w = M751_ABS(RandNext() % 10) / 5;
        thisP->winSide = w;
    } else {
        thisP->winSide = last;
    }
    if (list.data != 0) {
        d = list.data;
        OpDelete(d);
    }
}

/* All racers ready. */
u8 fn_1_6EC8(void)
{
    M751INTVEC list;
    u8 ok;
    s32 n;
    s32 i;
    u8 ret;
    M751INTVEC *a;
    s32 *d;
    s32 c;
    s32 *p0;
    u8 g;
    M751RACER *r;
    s32 *p;

    {
        M751INTVEC *v;

        a = &list;
        v = a;

        v->unk0 = 0;
        v->count = 0;
        v->data = NULL;
    }
    fn_1_243C0(2, &list);
    c = list.count;
    n = c;
    ok = 1;
    for (i = 0; i < n; i++) {
        p0 = list.data + i;
        p = p0;
        r = (M751RACER *)*p;
        g = r->ready;

        if (g != 1) {
            ok = 0;
        }
    }
    {
        ret = ok;

        if (list.data != 0) {
            d = list.data;
            OpDelete(d);
        }
        return ret;
    }
}

/* New record check: best finish time of the human racers; stores it in the clock when it beats the record. */
u8 fn_1_6F88(M751GAME *thisP)
{
    M751INTVEC list;
    s32 volatile rec0;
    s32 volatile rec1;
    s32 volatile c;
    s32 *volatile p;
    s32 volatile tm;
    M751RACETIMER *volatile tv;
    struct {
        u8 v;
    } g; /* a by-value bool temp that lives on the stack */
    M751RACER *r;
    M751INTVEC *v;
    s32 i;
    s32 best;
    u8 newRec;
    s32 t;
    M751RACETIMER *t2;
    M751RACETIMER *t3;
    s32 *p2;
    s32 n;
    u8 ret;
    M751INTVEC *a;
    s32 *d;
    M751RACETIMER *t1;

    t1 = thisP->timer;
    t2 = t1;
    rec0 = t2->record;
    rec1 = rec0;
    best = rec1;
    a = &list;
    v = a;
    v->unk0 = 0;
    v->count = 0;
    v->data = NULL;
    fn_1_243C0(2, &list);
    c = list.count;
    n = c;
    newRec = 0;
    for (i = 0; i < n; i++) {
        p = list.data + i;
        p2 = p;
        r = (M751RACER *)*p2;
        if (!r->isCom) {
            g.v = r->goal;
            if (g.v) {
                tm = r->time;
                t = tm;
                if (best > t) {
                    best = t;
                    newRec = 1;
                }
            }
        }
    }
    if (newRec == 1) {
        tv = thisP->timer;
        t3 = tv;
        t3->record = best;
    }
    ret = newRec;
    if (list.data != 0) {
        d = list.data;
        OpDelete(d);
    }
    return ret;
}

void fn_1_70B4(void)
{
}

#pragma dont_inline on
/* Holder of an engine object: virtual delete of the object, then the holder. */
#pragma cplusplus on
M751OBJ **fn_1_70B8(M751OBJ **self, s16 del)
{
    if (self != 0) {
        M751OBJ *o = *self;

        if (o != 0) {
            o = (M751OBJ *)((M751V8 *)o)->Dtor(1);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Holder pointer wrapper destructor: tears down the game data holder it points to. */
u8 **fn_1_7134(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_56D0((M751RES *)(holder + 0x34), -1);
            fn_1_239CC(holder + 4, -1);
            fn_1_1DBE8(holder, -1);
            OpDelete(holder);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
s32 SecToFrames(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline reset

/* Static initializer: frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_71C8(void)
{
    lbl_1_bss_30 = 2 * 60; // MATCH HACK
    lbl_1_bss_34 = (s32)SecToFramesF(3.5);
    lbl_1_bss_38 = (s32)SecToFramesF(3.5);
}

#pragma dont_inline on
f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}
#pragma dont_inline reset

/* Adjustor thunks of the game object's secondary bases. */
asm void fn_1_7258(void)
{
    nofralloc
    subi r3, r3, 0x30
    b Game_Run
}

/* Adjustor thunks of the game object's secondary bases. */
asm void fn_1_7260(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_6694
}

/* Starter constructor: model 0x810013 with its four motions, item model hooked to the right hand, shadow. */
M751STARTER *fn_1_7268(M751STARTER *thisP, Vec *pos, Vec *rot)
{
    M751MODELREC *r;

    fn_1_23774(thisP, 4);
    fn_1_29340(&thisP->mdl, 0x810013);
    thisP->obj.vtbl = (void **)lbl_1_data_238;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->mot = -1;
    thisP->timer = 0.0f;
    fn_1_277A0(&thisP->item, 0x810018);
    fn_1_22AA4(&thisP->listener, 0);
    M751_LISTEN(&thisP->listener, lbl_1_data_1A8, thisP, 1, fn_1_7EFC);
    M751_LISTEN(&thisP->listener, lbl_1_data_1B4, thisP, 2, fn_1_7EFC);
    M751_LISTEN(&thisP->listener, lbl_1_data_1C0, thisP, 4, fn_1_7EFC);
    M751_LISTEN(&thisP->listener, lbl_1_data_1CC, thisP, 5, fn_1_7EFC);
    fn_1_27C4C(&thisP->mdl.rec, 0x4000);
    fn_1_27FE0(&thisP->mdl.rec, 5);
    fn_1_27D6C(&thisP->mdl.rec, &thisP->pos);
    fn_1_27DFC(&thisP->mdl.rec, &thisP->rot);
    fn_1_28018(&thisP->mdl.rec, 3);
    fn_1_295F8(&thisP->mdl, lbl_1_rodata_1F0, 4);
    fn_1_7704(thisP, 0x810015, 1, 0.0f, 8.0f);
    {
        struct { s16 v; } item;
        struct { s16 v; } m0;
        struct { s16 v; } m;
        M751MODELREC *r0;

        item.v = (s16)(s32)thisP->item.model;
        r0 = (M751MODELREC *)thisP;

        if (r0 != 0) {
            r0 = (M751MODELREC *)((u8 *)r0 + 0x10);
        }
        r = r0;
        {
            (void)r; /* MATCH HACK */
            m0.v = (s16)(s32)r->model;
            m.v = m0.v;
            Hu3DModelHookSet(m.v, "itemhook_R", item.v);
        }
    }
    fn_1_27C4C(&thisP->item, 0x4000);
    fn_1_27FE0(&thisP->item, 5);
    fn_1_28018(&thisP->item, 3);
    fn_1_27C4C(&thisP->item, 0x40000002);
    fn_1_27F60(&thisP->item, 1.5f);
    {
        M751SHADOW *s = OpNew(sizeof(M751SHADOW));

        if (s != 0) {
            s = fn_1_4A3C(s, 3, 60.000004f, 0);
        }
        thisP->shadow = s;
    }
    fn_1_4BD4(thisP->shadow, &thisP->pos);
    M751_SET_CB(thisP->state, lbl_1_data_1D8);
    return thisP;
}

/* Starter: play a motion unless it is already playing (loop selects the looping attribute). */
void fn_1_7704(M751STARTER *thisP, u32 mot, u8 loop, f32 start, f32 shift)
{
    if (thisP->mot != mot) {
        fn_1_297B0(&thisP->mdl, mot, shift, start, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

/* Starter dtor. */
M751STARTER *fn_1_7790(M751STARTER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_238;
        fn_1_22B38(&thisP->listener, -1);
        if (&thisP->item != 0) {
            if (&thisP->item != 0) {
                fn_1_27C04(&thisP->item, -1);
            }
        }
        fn_1_294D0(&thisP->mdl, 0);
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* Starter update: run the state delegate. */
void fn_1_7830(register M751STARTER *thisP)
{
    if (__ptmf_test(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x50
            bl __ptmf_scall
            nop
        }
    }
}
#pragma dont_inline reset

void fn_1_7878(void)
{
}

/* Starter state: wait 2 s, then show the flag wave motion. */
void fn_1_787C(M751STARTER *thisP)
{
    thisP->timer += 1.0 / 60.0;
    if (!(thisP->timer < 2.0f)) {
        thisP->timer = 0.0f;
        fn_1_7704(thisP, 0x810014, 0, 0.0f, 8.0f);
        fn_1_27C84(&thisP->mdl.rec, 0x40000002);
        fn_1_27C84(&thisP->item, 0x40000002);
        M751_SET_CB(thisP->state, lbl_1_data_1F0);
    }
}

/* Starter state: pause both models at frame 40 of the wave. */
void fn_1_7988(M751STARTER *thisP)
{
    if (!(fn_1_28C20(&thisP->mdl.rec) < 40.0f)) {
        fn_1_27C4C(&thisP->mdl.rec, 0x40000002);
        fn_1_27C4C(&thisP->item, 0x40000002);
        M751_SET_CB(thisP->state, lbl_1_data_1FC);
    }
}

/* Starter state: after 2 s go back to the idle loop with the item paused. */
void fn_1_7A24(M751STARTER *thisP)
{
    thisP->timer += 1.0 / 60.0;
    if (!(thisP->timer < 2.0f)) {
        fn_1_7704(thisP, 0x810015, 1, 0.0f, 8.0f);
        fn_1_27C4C(&thisP->item, 0x40000002);
        M751_SET_CB(thisP->state, lbl_1_data_208);
    }
}

/* Starter event 1: raise the flag and hold. */
void fn_1_7B14(M751STARTER *thisP)
{
    fn_1_7704(thisP, 0x810014, 0, 0.0f, 8.0f);
    fn_1_27C4C(&thisP->mdl.rec, 0x40000002);
    fn_1_27C4C(&thisP->item, 0x40000002);
}

/* Starter event 2: race start, release the flag. */
void fn_1_7BA4(M751STARTER *thisP)
{
    fn_1_27C84(&thisP->mdl.rec, 0x40000002);
    fn_1_27C84(&thisP->item, 0x40000002);
    M751_SET_CB(thisP->state, lbl_1_data_214);
}

/* Starter event 4: move to the goal facing camera 0, drop the item, idle. */
void fn_1_7C24(M751STARTER *thisP)
{
    {
        Vec v = lbl_1_rodata_220;

        thisP->pos.x = v.x;
        thisP->pos.y = v.y;
        thisP->pos.z = v.z;
    }
    {
        M751CAMRIG *rig;
        M751CAMRIG *c0 = lbl_1_bss_18;
        M751CAMRIG *c1 = c0;
        f32 yaw;

        rig = c1;
        yaw = fn_1_B6B0(rig, 0, &thisP->pos);
        M751_VecSet(&thisP->rot, 0.0f, yaw, 0.0f);
    }
    fn_1_27D6C(&thisP->mdl.rec, &thisP->pos);
    fn_1_27DFC(&thisP->mdl.rec, &thisP->rot);
    fn_1_4BD4(thisP->shadow, &thisP->pos);
    fn_1_28018(&thisP->mdl.rec, 1);
    fn_1_28018(&thisP->item, 1);
    fn_1_4BF0(thisP->shadow, 1);
    {
        M751MODELREC *r0 = (M751MODELREC *)thisP;
        M751MODELREC *r;

        if (r0 != 0) {
            r0 = (M751MODELREC *)((u8 *)r0 + 0x10);
        }
        r = r0;
        {
            s16 m0 = (s16)r->model; // MATCH HACK
            s16 m = m0;

            Hu3DModelHookReset(m);
        }
    }
    fn_1_7704(thisP, 0x810015, 1, 0.0f, 0.0f);
    M751_SET_CB(thisP->state, lbl_1_data_220);
}

/* Starter event 5 (result, value = &winSide): cheer when somebody won, else the sad motion. */
void fn_1_7DE0(M751STARTER *thisP, M751EVENT *ev)
{
    s32 side = *(s32 *)ev->value;

    if (side == -1) {
        fn_1_7704(thisP, 0x810017, 0, 0.0f, 8.0f);
    } else {
        fn_1_7704(thisP, 0x810016, 1, 0.0f, 8.0f);
    }
    M751_SET_CB(thisP->state, lbl_1_data_22C);
}

#pragma dont_inline on
/* Create a functor (vtable data_248) from the bound member function and register it under key. */
void fn_1_7EFC(M751LISTENER *reg, M751BOUND *src, s32 key)
{
    M751FUNCTOR *o = OpNew(sizeof(M751FUNCTOR));

    if (o != 0) {
        M751FUNCTOR *a = o;
        M751FUNCTOR *b;

        a->vtbl = &lbl_1_data_94;
        a->vtbl = lbl_1_data_248;
        *(M751DELEGATE *)&a->bound.mfn = *(M751DELEGATE *)&src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_22C78(reg, o, key);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor dtor (vtable data_248, base data_94). */
M751VTBLOBJ *fn_1_7FAC(M751VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_248;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor call: obj->*mfn(arg) with the bound object at +0x10. */
void fn_1_8018(register void *this0, register s32 a1)
{
    register void *thisP = this0;
    s32 arg = a1;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, thisP, 0x4
        bl __ptmf_scall
        nop
    }
}
#pragma dont_inline reset

/* Course constructor (singleton bss_8). */
M751COURSE *fn_1_8064(M751COURSE *thisP)
{
    s32 i;

    lbl_1_bss_8 = thisP;
    for (i = 0; i < 2; i++) {
        thisP->racer[i] = 0;
    }
    return thisP;
}

#pragma dont_inline on
/* Course dtor: clears the singleton. */
M751COURSE *fn_1_80A4(M751COURSE *thisP, s16 del)
{
    if (thisP != 0) {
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

#pragma dont_inline on
void fn_1_8108(M751COURSE *thisP, s32 i, void *racer)
{
    thisP->racer[i] = racer;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_8114(M751COURSE *thisP, s32 i)
{
    return thisP->racer[i];
}
#pragma dont_inline reset

/* Number of course points for a difficulty. */
s32 fn_1_8120(M751COURSE *thisP, s32 dif)
{
    switch (dif) {
        case 0:
            return 18;
        case 1:
            return 12;
        case 2:
            return 12;
        case 3:
            return 11;
    }
    return 0;
}

/* Course point idx for a difficulty. */
M751CVec fn_1_8170(M751COURSE *thisP, s32 dif, s32 idx)
{
    switch (dif) {
        case 0:
            return *(M751CVec *)&lbl_1_rodata_238[idx];
        case 1:
            return *(M751CVec *)&lbl_1_rodata_310[idx];
        case 2:
            return *(M751CVec *)&lbl_1_rodata_3A0[idx];
        case 3:
            return *(M751CVec *)&lbl_1_rodata_430[idx];
    }
    {
        M751CVec v;

        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        return v;
    }
}

/* First course point ahead of pos (the course runs towards -z); returns its index or -1. */
#pragma cplusplus on
s32 fn_1_829C(M751COURSE *self, s32 dif, Vec *pos, Vec *prev, Vec *next)
{
    s32 n;
    s32 i;

    prev->x = 0.0f;
    prev->y = 0.0f;
    prev->z = 0.0f;
    next->x = 0.0f;
    next->y = 0.0f;
    next->z = 0.0f;
    n = fn_1_8120(self, dif);
    for (i = 0; i < n; i++) {
        *(M751CVec *)next = fn_1_8170(self, dif, i);
        if (!(next->z > pos->z)) {
            *(M751CVec *)prev = fn_1_8170(self, dif, i - 1);
            return i;
        }
    }
    return -1;
}
#pragma cplusplus reset

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_8620(M751VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_8 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Turn angle a towards b by t (degrees, shortest way), result in [0, 360). */
f32 fn_1_867C(f32 a, f32 b, f32 t)
{
    f32 diff;
    f32 res;

    diff = fmod(b - a, 360.0);
    if (diff < 0.0f) {
        diff += 360.0f;
    }
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    res = fmod(a + t * diff, 360.0);
    if (res < 0.0f) {
        res += 360.0f;
    }
    return res;
}

/* Yaw in degrees of a direction (atan2(x, z)). */
f32 fn_1_8780(Vec *v)
{
    return 180.0 * atan2(v->x, v->z) / 3.141592653589793;
}

/* Spectator spots constructor: collect the spots from model 0x810005 and create the four spectators. */
M751SPOTS *fn_1_87D8(M751SPOTS *thisP)
{
    Vec pos;
    Vec rot;
    Vec scale;
    M751BITREF end;
    M751BITREF it;
    M751BITREF ret;
    M751VECVEC *volatile pv1;
    M751VECVEC *volatile pv2;
    u32 volatile sz;
    Vec *volatile e1;
    Vec *volatile e2;
    M751BITREF *volatile pe;
    M751BITREF *volatile pi;
    s16 volatile id;
    HSF_OBJECT *obj;
    M751MODELREC *layout;
    s32 i;
    M751VECVEC *v1;
    M751VECVEC *v2;
    HSF_DATA *hsf;
    s32 j;
    s32 k;
    M751MODELREC *m1;
    M751MODELREC *m2;
    void *o;
    s32 n;
    Vec **pd1;
    Vec **pd2;

    lbl_1_bss_28 = thisP;
    fn_1_23774(thisP, 1);
    thisP->obj.vtbl = (void **)lbl_1_data_2C0;
    pv1 = &thisP->pos;
    v1 = pv1;
    v1->cap = 0;
    v1->count = 0;
    v1->data = NULL;
    pv2 = &thisP->rot;
    v2 = pv2;
    v2->cap = 0;
    v2->count = 0;
    v2->data = NULL;
    __construct_array(thisP->taken, fn_1_9D84, fn_1_9D10, sizeof(M751BITVEC), 2);
    m1 = OpNew(2);
    if (m1 != 0) {
        m1 = fn_1_277A0(m1, 0x810019);
    }
    thisP->tmpl = m1;
    fn_1_27C4C(thisP->tmpl, M751_ATTR_DISPOFF);
    m2 = OpNew(2);
    if (m2 != 0) {
        m2 = fn_1_277A0(m2, 0x810005);
    }
    layout = m2;
    id = layout->model;
    hsf = Hu3DData[id].hsf;
    obj = hsf->object;
    for (n = 0; n < hsf->objectNum; n++, obj++) {
        if (0.0f == obj->mesh.base.pos.x && 0.0f == obj->mesh.base.pos.z) {
            continue;
        }
        M751_VecSet(&pos, obj->mesh.base.pos.x, obj->mesh.base.pos.y, obj->mesh.base.pos.z);
        M751_VecSet(&scale, obj->mesh.base.scale.x, obj->mesh.base.scale.y, obj->mesh.base.scale.z);
        M751_VecSet(&rot, obj->mesh.base.rot.x, obj->mesh.base.rot.y, obj->mesh.base.rot.z);
        pd1 = &thisP->pos.data;
        e1 = *pd1 + thisP->pos.count;
        fn_1_A06C(&thisP->pos, e1, 1, &pos);
        pd2 = &thisP->rot.data;
        e2 = *pd2 + thisP->rot.count;
        fn_1_A06C(&thisP->rot, e2, 1, &rot);
        for (i = 0; i < 2; i++) {
            sz = *(u32 *)((u8 *)&thisP->taken[i] + 4); /* size(): the element address first, then the field (two adds) */
            end.owner = &thisP->taken[i];
            end.idx = sz;
            pe = &end;
            it = *pe;
            pi = &it;
            fn_1_9F08(&ret, &thisP->taken[i], pi, &lbl_1_data_258);
        }
    }
    if (layout != 0) {
        if (layout != 0) {
            fn_1_27C04(layout, -1);
        }
        OpDelete(layout);
    }
    for (j = 0; j < 2; j++) {
        for (k = 0; k < 2; k++) {
            o = OpNew(sizeof(M751FAN));
            if (o != 0) {
                o = fn_1_8EEC(o, thisP->tmpl, k, j);
            }
        }
    }
    (void)thisP; /* MATCH HACK */
    return thisP;
}

/* Spectator spots dtor. */
M751SPOTS *fn_1_8BC4(M751SPOTS *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_2C0;
        __destroy_arr(thisP->taken, fn_1_9D10, sizeof(M751BITVEC), 2);
        if (&thisP->rot != 0) {
            if (&thisP->rot != 0) {
                fn_1_A61C((M751VEC *)&thisP->rot, 0);
            }
        }
        if (&thisP->pos != 0) {
            if (&thisP->pos != 0) {
                fn_1_A61C((M751VEC *)&thisP->pos, 0);
            }
        }
        fn_1_23850(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_28 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_8CA0(void)
{
}

/* Spot idx taken on a screen half. */
u8 fn_1_8CA4(M751SPOTS *thisP, s32 side, u32 idx)
{
    M751BITREF r;
    M751BITREF *p;

    fn_1_9FF4(&r, &thisP->taken[side], idx);
    p = &r;
    return fn_1_9E58(p->owner, p->idx);
}

/* vector<Vec>::operator[] of the spot tables. */
static Vec **M751_SpotVecBegin(M751VECVEC *v)
{
    return &v->data;
}

static Vec *M751_SpotVecAt(M751VECVEC *v, s32 i)
{
    return *M751_SpotVecBegin(v) + i;
}

static s32 M751_SpotVecSize(M751VECVEC *v)
{
    return v->count;
}

/* vector<bool>::reference::operator=(bool). */
static void M751_BitRefSet(M751BITREF *ref, u8 val)
{
    M751BITREF *p = ref;

    fn_1_9EA4(p->owner, p->idx, (u8)val); // MATCH HACK
}

/* Mark spot idx taken or free on a screen half. */
void fn_1_8D04(M751SPOTS *thisP, s32 side, u32 idx, u8 val)
{
    M751BITREF r;

    fn_1_9FF4(&r, &thisP->taken[side], idx);
    M751_BitRefSet(&r, val);
}

/* vector<bool>::reference::operator bool. */
static u8 M751_BitRefGet(M751BITREF *ref)
{
    M751BITREF *p = ref;

    return fn_1_9E58(p->owner, p->idx);
}

/* First free spot of a screen half within 1000 ahead / 3000 behind pos (z), -1 if none. */
s32 fn_1_8D70(M751SPOTS *self, s32 side, Vec *pos)
{
    s32 n;
    s32 i;

    n = M751_SpotVecSize(&self->pos);
    for (i = 0; i < n; i++) {
        f32 dz = M751_SpotVecAt(&self->pos, i)->z - pos->z;

        if (dz > 1000.0f || dz < -3000.0f) {
            continue;
        }
        {
            M751BITREF r;

            fn_1_9FF4(&r, &self->taken[side], i);
            if ((s32)M751_BitRefGet(&r) != 1) { // MATCH HACK
                return i;
            }
        }
    }
    return -1;
}

#pragma cplusplus on
/* vector<Vec>::operator[] returning the element by reference. */
static M751CVec &M751_SpotVecRef(M751VECVEC *v, s32 i)
{
    return *(M751CVec *)(*M751_SpotVecBegin(v) + i);
}

M751CVec fn_1_8E64(M751SPOTS *self, s32 i)
{
    return M751_SpotVecRef(&self->pos, i);
}

M751CVec fn_1_8EA8(M751SPOTS *self, s32 i)
{
    return M751_SpotVecRef(&self->rot, i);
}
#pragma cplusplus reset

/* Spectator constructor: clone of the template model, listens for events 2, 4 and 5. */
M751FAN *fn_1_8EEC(M751FAN *thisP, M751MODELREC *tmpl, s32 idx, s32 side)
{
    fn_1_23774(thisP, 4);
    fn_1_29464(&thisP->mdl, tmpl);
    thisP->obj.vtbl = (void **)lbl_1_data_2B0;
    thisP->idx = idx;
    thisP->side = side;
    thisP->spot = -1;
    thisP->mot = -1;
    thisP->unk48 = 0.0f;
    fn_1_22AA4(&thisP->listener, 0);
    M751_LISTEN(&thisP->listener, lbl_1_data_25C, thisP, 2, fn_1_AE54);
    M751_LISTEN(&thisP->listener, lbl_1_data_268, thisP, 4, fn_1_AE54);
    M751_LISTEN(&thisP->listener, lbl_1_data_274, thisP, 5, fn_1_AE54);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 3000.0f;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    fn_1_27C4C(&thisP->mdl.rec, 0x4000);
    fn_1_27FE0(&thisP->mdl.rec, 7);
    fn_1_27D6C(&thisP->mdl.rec, &thisP->pos);
    fn_1_27DFC(&thisP->mdl.rec, &thisP->rot);
    fn_1_28018(&thisP->mdl.rec, lbl_1_rodata_4B8[thisP->side]);
    fn_1_295F8(&thisP->mdl, lbl_1_rodata_4E8, 2);
    fn_1_92C0(thisP, 0x81001A, 1, 0.0f, 8.0f);
    {
        M751SHADOW *s = OpNew(sizeof(M751SHADOW));

        if (s != 0) {
            s = fn_1_4A3C(s, lbl_1_rodata_4B8[thisP->side], 60.000004f, 6);
        }
        thisP->shadow = s;
    }
    fn_1_4BD4(thisP->shadow, &thisP->pos);
    fn_1_4C2C(thisP->shadow, 0);
    M751_SET_CB(thisP->state, lbl_1_data_280);
    return thisP;
}

/* Spectator: play a motion unless it is already playing. */
void fn_1_92C0(M751FAN *thisP, u32 mot, u8 loop, f32 start, f32 shift)
{
    if (thisP->mot != mot) {
        fn_1_297B0(&thisP->mdl, mot, shift, start, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

/* Spectator dtor. */
M751FAN *fn_1_934C(M751FAN *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_2B0;
        fn_1_22B38(&thisP->listener, -1);
        fn_1_294D0(&thisP->mdl, 0);
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* Spectator update: state delegate, then place the model. */
void fn_1_93C8(register M751FAN *thisP)
{
    if (__ptmf_test(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x58
            bl __ptmf_scall
            nop
        }
    }
    fn_1_27D6C(&thisP->mdl.rec, &thisP->pos);
    fn_1_27DFC(&thisP->mdl.rec, &thisP->rot);
}
#pragma dont_inline reset

void fn_1_9428(void)
{
}

/* Spectator race state: move to the free spot ahead of the camera, face the racer, cheer when it is near. */
/* The vector class's length(). */
static f32 M751_VecLength(Vec *v)
{
    return PSVECMag(v);
}

/* Singleton getters: the original asserts the instance first (compiled out), which leaves two value temps. */
static M751CAMRIG *M751_CamRigInst(void)
{
    (void)0;
    return lbl_1_bss_18;
}

static M751SPOTS *M751_SpotsInst(void)
{
    (void)0;
    return lbl_1_bss_28;
}

static M751COURSE *M751_CourseInst(void)
{
    (void)0;
    return lbl_1_bss_8;
}

static Vec M751_RacerPos(M751RACER *racer)
{
    return racer->pos;
}

#pragma cplusplus on
void fn_1_942C(M751FAN *self)
{
    M751CAMRIG *rig = M751_CamRigInst();
    Vec eye = fn_1_B638(rig, self->side);
    M751SPOTS *spots = M751_SpotsInst();
    s32 spot;

    spot = fn_1_8D70(spots, self->side, &eye);
    if (spot != -1) {
        *(M751CVec *)&self->pos = fn_1_8E64(spots, spot);
        *(M751CVec *)&self->rot = fn_1_8EA8(spots, spot);
        fn_1_8D04(spots, self->side, spot, 1);
        if (self->spot != spot && self->spot != -1) {
            fn_1_8D04(spots, self->side, self->spot, 0);
        }
        self->spot = spot;
        fn_1_92C0(self, 0x81001A, 1, 0.0f, 8.0f);
    }
    if (self->spot != -1) {
        M751COURSE *course = M751_CourseInst();
        M751RACER *racer = (M751RACER *)fn_1_8114(course, self->side);
        Vec target = M751_RacerPos(racer);
        Vec dir;

        target.y = self->pos.y;
        PSVECSubtract(&target, &self->pos, &dir);
        self->rot.y = fn_1_867C(self->rot.y, fn_1_8780(&dir), 0.2f);
        if (M751_VecLength(&dir) < 500.0f) {
            fn_1_92C0(self, 0x81001B, 1, fn_1_2C91C(40.0f), 8.0f);
        }
    }
}
#pragma cplusplus reset

/* Spectator event 2: show and start the race state. */
void fn_1_9970(M751FAN *thisP)
{
    fn_1_92C0(thisP, 0x81001A, 1, 0.0f, 8.0f);
    fn_1_27C84(&thisP->mdl.rec, M751_ATTR_DISPOFF);
    M751_SET_CB(thisP->state, lbl_1_data_28C);
}

/* Spectator event 4: stand at the goal facing camera 0. */
void fn_1_9A28(M751FAN *thisP)
{
    M751VEC4TBL tbl = lbl_1_rodata_510;

    {
        Vec *p = &tbl.v[thisP->idx + thisP->side * 2];

        thisP->pos.x = p->x;
        thisP->pos.y = p->y;
        thisP->pos.z = p->z;
    }
    {
        M751CAMRIG *rig;
        M751CAMRIG *c0 = lbl_1_bss_18;
        M751CAMRIG *c1 = c0;
        f32 yaw;

        rig = c1;
        yaw = fn_1_B6B0(rig, 0, &thisP->pos);
        M751_VecSet(&thisP->rot, 0.0f, yaw, 0.0f);
    }
    fn_1_28018(&thisP->mdl.rec, 1);
    fn_1_4BD4(thisP->shadow, &thisP->pos);
    fn_1_4BF0(thisP->shadow, 1);
    fn_1_4C2C(thisP->shadow, 1);
    fn_1_92C0(thisP, 0x81001A, 1, fn_1_2C91C(40.0f), 0.0f);
    M751_SET_CB(thisP->state, lbl_1_data_298);
}

/* Spectator event 5 (value = &winSide): cheer when somebody won. */
void fn_1_9C24(M751FAN *thisP, M751EVENT *ev)
{
    s32 side = *(s32 *)ev->value;

    if (side != -1) {
        fn_1_92C0(thisP, 0x81001B, 1, fn_1_2C91C(40.0f), 8.0f);
        M751_SET_CB(thisP->state, lbl_1_data_2A4);
    }
}

#pragma dont_inline on
/* vector<bool> dtor. */
M751BITVEC *fn_1_9D10(M751BITVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP->data != 0) {
            u32 volatile cap = thisP->cap;
            void *d = thisP->data;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* vector<bool> ctor. */
M751BITVEC *fn_1_9D84(M751BITVEC *thisP)
{
    thisP->cap = 0;
    thisP->size = 0;
    thisP->data = NULL;
    return thisP;
}

void *fn_1_9DA0(M751VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_A61C(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_9E00(M751VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_A61C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* vector<bool> bit read. */
u8 fn_1_9E58(M751BITVEC *v, u32 idx)
{
    u32 w = idx >> 5;
    u32 mask = 1 << (idx & 0x1F);

    return (mask & v->data[w]) != 0;
}

/* vector<bool> bit write. */
void fn_1_9EA4(M751BITVEC *v, u32 idx, u8 val)
{
    u32 w = idx >> 5;
    u32 mask = 1 << (idx & 0x1F);

    if (val) {
        v->data[w] |= mask;
    } else {
        v->data[w] &= ~mask;
    }
}

M751BITREF *fn_1_9F08(M751BITREF *volatile ret, M751BITVEC *v, M751BITREF *pos, u8 *volatile val)
{
    M751BITREF bg;
    M751BITREF it;
    M751BITREF b;
    M751BITREF r;
    M751BITREF *volatile vt;
    M751BITREF *volatile ot;
    M751BITREF *o;
    M751BITREF *pb2;
    M751BITREF *res;
    M751BITREF *pr2;
    M751BITREF *o2;
    M751BITREF *volatile *po;
    u32 off;
    u32 d0;
    u32 d1;
    M751BITREF *pit;
    M751BITREF *pb;
    M751BITREF *pr;
    M751BITREF *t;

    bg.owner = v;
    bg.idx = 0;
    d0 = pos->idx - bg.idx;
    d1 = d0;
    off = d1;
    it = *pos;
    pit = &it;
    fn_1_A714(v, pit, 1, val);
    b.owner = v;
    b.idx = 0;
    pb = &b;
    pb2 = pb;
    r.owner = pb2->owner;
    r.idx = pb2->idx;
    pr = &r;
    pr2 = pr;
    pr2->idx += off;
    t = pr2;
    vt = t;
    res = vt;
    o = ret;
    o->owner = res->owner;
    o->idx = res->idx;
    ot = o;
    o2 = ot;
    (void)o2; /* MATCH HACK */
    (void)o2; /* MATCH HACK */
    po = &ret;
    return *po;
}

/* vector<bool>::at reference. */
M751BITREF *fn_1_9FF4(M751BITREF *ret, M751BITVEC *v, u32 idx)
{
    if (idx >= v->size) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    ret->owner = v;
    ret->idx = idx;
    return ret;
}

/* vector<Vec>::insert(pos, n, val). */
void fn_1_A06C(M751VECVEC *v, Vec *pos, u32 n, Vec *volatile val) // MATCH HACK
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
    M751VECVEC *volatile owner;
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
    M751VECVEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M751VECVEC *volatile v54;
    u32 volatile cap50;
    Vec **volatile p4c;
    Vec *volatile p48;
    Vec *volatile a44;
    Vec *volatile a40;
    Vec *volatile a3c;
    M751VECVEC *volatile o38;
    M751VECVEC *volatile v34;
    M751VECVEC *volatile v30;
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
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    v54 = v;
    cap50 = v54->cap;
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
        if ((u32)v34->cap != 0) {
            v30 = v;
            c2c = v30->cap;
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
            fprintf(&__files[2], "Memory allocation failure");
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
        if ((M751VECVEC *)&tmp != v) {
            s68 = tmp.unk0;
            tmp.unk0 = v->cap;
            v->cap = s68;
            s74 = tmp.data;
            tmp.data = v->data;
            v->data = s74;
            s70 = tmp.count;
            tmp.count = v->count;
            v->count = s70;
        }
        fn_1_A988((M751VEC *)&tmp);
        if (tmp.data != 0) {
            d78 = tmp.data;
            OpDelete(d78);
        }
    }
}

#pragma dont_inline on
/* vector<M751MOTENT> dtor shape: clear, free the buffer, free the object. */
M751VEC *fn_1_A61C(M751VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_A988(v);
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

#pragma dont_inline on
/* Functor dtor (vtable data_328, base data_94). */
M751VTBLOBJ *fn_1_A6A8(M751VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_328;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* vector<bool>::insert(pos, n, val). */
void fn_1_A714(M751BITVEC *v, M751BITREF *pos, u32 n, u8 *val)
{
    M751BITREF endIt;
    M751BITREF it;
    M751BITREF beginIt;
    M751BITREF beginIt2;
    u32 volatile capOld;
    u32 volatile after0;
    u32 volatile after1;
    M751BITREF *volatile pit;
    u32 volatile idx0;
    u32 volatile idx1;
    u32 volatile i0;
    u32 volatile i1;
    u32 volatile w0;
    u32 cap;
    u32 idx;
    u32 max;
    u32 *old;
    u32 newSize;
    u32 *buf;
    u32 after;
    u32 words;
    u32 *buf2;
    u32 sz;
    u32 capv;

    if (n == 0) {
        return;
    }
    max = fn_1_ADAC(v);
    if (n > max || v->size > max - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    capv = v->cap;
    if (v->size + n <= capv) {
        sz = v->size;
        endIt.owner = v;
        endIt.idx = sz;
        after0 = endIt.idx - pos->idx;
        after1 = after0;
        after = after1;
        if (after != 0) {
            it = *pos;
            pit = &it;
            fn_1_AC38(v, pit, n);
        }
        beginIt.owner = v;
        beginIt.idx = 0;
        idx0 = pos->idx - beginIt.idx;
        idx1 = idx0;
        fn_1_A9E4(v, idx1, n, (u8)*val); /* MATCH HACK */
        v->size += n;
        return;
    }
    old = v->data;
    newSize = v->size + n;
    cap = v->cap;
    beginIt2.owner = v;
    beginIt2.idx = 0;
    i0 = pos->idx - beginIt2.idx;
    i1 = i0;
    idx = i1;
    if (cap == 0) {
        cap = 32;
    }
    while (newSize > cap) {
        if (cap < (max >> 1)) {
            cap <<= 1;
        } else {
            cap = max;
        }
    }
    w0 = (cap - 1) / 32 + 1;
    words = w0;
    buf = OpNew(words * 4);
    if (buf == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    buf2 = buf;
    v->data = buf2;
    if (idx != 0) {
        fn_1_AB38(v, old, 0, idx, 0);
    }
    fn_1_A9E4(v, idx, n, (u8)*val); /* MATCH HACK */
    if (idx < v->size) {
        fn_1_AB38(v, old, idx, v->size, idx + n);
    }
    if (old != 0) {
        capOld = v->cap;
        OpDelete(old);
    }
    v->size = newSize;
    v->cap = cap;
}

/* vector<Vec>::clear (Vec has no destructor). */
void fn_1_A988(M751VEC *v)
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

/* vector<bool>: set or clear n bits starting at idx. */
void fn_1_A9E4(M751BITVEC *v, u32 idx, u32 n, u8 val)
{
    u32 first = idx >> 5;
    u32 last = (idx + n - 1) >> 5;
    u32 headMask = -1 << (idx & 0x1F);
    u32 tailMask = -1;
    u32 sh = 32 - ((idx + n) & 0x1F);
    u32 k;
    u32 k2;

    if (sh < 32) {
        tailMask >>= sh;
    }
    if (first == last) {
        headMask &= tailMask;
        if (val) {
            v->data[first] |= headMask;
        } else {
            v->data[first] &= ~headMask;
        }
    } else if (val) {
        v->data[first] |= headMask;
        for (k = first + 1; k < last; k++) {
            v->data[k] = -1;
        }
        v->data[last] |= tailMask;
    } else {
        v->data[first] &= ~headMask;
        for (k2 = first + 1; k2 < last; k2++) {
            v->data[k2] = 0;
        }
        v->data[last] &= ~tailMask;
    }
}

/* vector<bool>: copy bits [from, to) of the word buffer src to bit dst. */
void fn_1_AB38(M751BITVEC *v, u32 *src, u32 from, u32 to, u32 dst)
{
    while (from != to) {
        u32 cnt = to - from;
        u32 sb = from & 0x1F;
        u32 db = dst & 0x1F;
        u32 lo;
        u32 hi;
        u32 sh;
        u32 mask;
        u32 bits;
        u32 *w;

        sh = 32 - sb;
        if (cnt > sh) {
            cnt = sh;
        }
        sh = 32 - db;
        if (cnt > sh) {
            cnt = sh;
        }
        lo = -1 << sb;
        hi = -1;
        sh = 32 - ((from + cnt) & 0x1F);
        if (sh < 32) {
            hi >>= sh;
        }
        mask = lo & hi;
        bits = mask & src[from >> 5];
        if (sb < db) {
            bits <<= db - sb;
            mask <<= db - sb;
        } else if (db < sb) {
            bits >>= sb - db;
            mask >>= sb - db;
        }
        w = &v->data[dst >> 5];
        *w &= ~mask;
        *w |= bits;
        from += cnt;
        dst += cnt;
    }
}

/* vector<bool>: shift the bits from pos up by n (the size is not changed). */
void fn_1_AC38(M751BITVEC *v, M751BITREF *pos, u32 n)
{
    u32 volatile ev;
    u32 top;
    u32 k2;
    u32 k;
    u32 words;
    u32 keep;
    u32 bits;
    u32 end;
    u32 first;
    u32 rsh;
    u32 old;
    u32 newSize;
    u32 e0;

    first = pos->idx >> 5;
    keep = -1 << (pos->idx & 0x1F);
    words = n >> 5;
    newSize = v->size + n;
    e0 = (newSize - 1) / 32 + 1;
    ev = e0;
    end = ev;
    top = first + words;
    if (words != 0) {
        for (k = end - 1; k >= top; k--) {
            v->data[k] = v->data[k - words];
        }
    }
    rsh = 32 - (n & 0x1F);
    bits = n & 0x1F;
    for (k2 = end - 1; k2 > top; k2--) {
        v->data[k2] <<= bits;
        v->data[k2] |= v->data[k2 - 1] >> rsh;
    }
    if (words != 0 || keep == -1) {
        v->data[top] <<= bits;
    } else {
        old = v->data[top];
        v->data[top] <<= bits;
        v->data[top] &= keep;
        v->data[top] |= old & ~keep;
    }
}

/* vector<bool>::max_size. */
u32 fn_1_ADAC(M751BITVEC *v)
{
    u32 a;
    u32 b;
    u32 t = 0x3FFFFFFF;

    a = t;
    b = -1;
    if (a > (b >> 5)) {
        return b;
    }
    return a << 5;
}

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_ADF8(M751VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* Create a functor (vtable data_328) from the bound member function and register it under key. */
void fn_1_AE54(M751LISTENER *reg, M751BOUND *src, s32 key)
{
    M751FUNCTOR *o = OpNew(sizeof(M751FUNCTOR));

    if (o != 0) {
        M751FUNCTOR *a = o;
        M751FUNCTOR *b;

        a->vtbl = &lbl_1_data_94;
        a->vtbl = lbl_1_data_328;
        *(M751DELEGATE *)&a->bound.mfn = *(M751DELEGATE *)&src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_22C78(reg, o, key);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor call: obj->*mfn(arg) with the bound object at +0x10. */
void fn_1_AF04(register void *this0, register s32 a1)
{
    register void *thisP = this0;
    s32 arg = a1;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, thisP, 0x4
        bl __ptmf_scall
        nop
    }
}
#pragma dont_inline reset

/* Overlay entry: builds the game object and starts the shell. */
void ObjectSetup(void)
{
    M751GAME *game = OpNew(0x378);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_6590(game);
    }
    shell = &game->shell;
    GameShell_Start(shell, 1, 0x2000);
}

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_AFB0(void)
{
    lbl_1_bss_48 = SecToFrames(2);
    lbl_1_bss_4C = (s32)SecToFramesF(3.5);
    lbl_1_bss_50 = (s32)SecToFramesF(3.5);
}

/* Camera rig constructor (singleton bss_18, engine type 8): one camera per screen half, both halves start
 * stacked full width; listens for events 0 (intro), 1 (race) and 4 (goal). */
M751CAMRIG *fn_1_B030(M751CAMRIG *thisP)
{
    M751VPTBL vp;
    s32 i;

    lbl_1_bss_18 = thisP;
    fn_1_23774(thisP, 8);
    thisP->obj.vtbl = (void **)lbl_1_data_398;
    thisP->unkC0 = 0.0f;
    thisP->unkC4 = 0;
    fn_1_22AA4(&thisP->listener, 0);
    Hu3DCameraCreate(3);
    Hu3DCameraPerspectiveSet(3, 45.0f, 1.0f, 4000.0f, 1.2f);
    vp = lbl_1_rodata_584;
    for (i = 0; i < 2; i++) {
        M751CAMSLOT *s;

        Hu3DCameraViewportSet(lbl_1_rodata_558[i], vp.xy[i][0], vp.xy[i][1], 319.0f, 480.0f, 0.0f, 1.0f);
        Hu3DCameraScissorSet(lbl_1_rodata_558[i], vp.xy[i][0], vp.xy[i][1], 0x13F, 0x1E0);
        s = &thisP->slot[i];
        fn_1_1A644(s);
        s->goalPos.x = lbl_1_rodata_560.x;
        s->goalPos.y = lbl_1_rodata_560.y;
        s->goalPos.z = lbl_1_rodata_560.z;
        {
            Vec *c;

            {
                Vec *a = &s->goalPos;
                Vec *b = a;

                c = b;
            }

            s->pos.x = c->x;
            s->pos.y = c->y;
            s->pos.z = c->z;
        }
        s->up.x = lbl_1_rodata_578.x;
        s->up.y = lbl_1_rodata_578.y;
        s->up.z = lbl_1_rodata_578.z;
        s->goalTarget.x = lbl_1_rodata_56C.x;
        s->goalTarget.y = lbl_1_rodata_56C.y;
        s->goalTarget.z = lbl_1_rodata_56C.z;
        {
            Vec *c;

            {
                Vec *a = &s->goalTarget;
                Vec *b = a;

                c = b;
            }

            s->target.x = c->x;
            s->target.y = c->y;
            s->target.z = c->z;
        }
        s->vp.x = vp.xy[i][0];
        s->vp.y = vp.xy[i][1];
        fn_1_1A7FC((M751CAMENT *)s, lbl_1_rodata_558[i]);
    }
    Hu3DCameraViewportSet(lbl_1_rodata_558[0], 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(lbl_1_rodata_558[0], 0, 0, 0x280, 0x1E0);
    thisP->slot[0].vp.z = 640.0f;
    Hu3DCameraViewportSet(lbl_1_rodata_558[1], 640.0f, 0.0f, 0.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(lbl_1_rodata_558[1], 0x280, 0, 0, 0x1E0);
    thisP->slot[1].vp.z = 0.0f;
    M751_LISTEN(&thisP->listener, lbl_1_data_338, thisP, 0, fn_1_C0E4);
    M751_LISTEN(&thisP->listener, lbl_1_data_344, thisP, 1, fn_1_C0E4);
    M751_LISTEN(&thisP->listener, lbl_1_data_350, thisP, 4, fn_1_C0E4);
    M751_SET_CB(thisP->state, lbl_1_data_35C);
    return thisP;
}

#pragma dont_inline on
/* Camera slot target. */
Vec fn_1_B610(M751CAMRIG *rig, s32 idx)
{
    return rig->slot[idx].vp;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Camera slot position. */
Vec fn_1_B638(M751CAMRIG *rig, s32 idx)
{
    return rig->slot[idx].pos;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Set the goal eye and look-at of a camera slot. */
void fn_1_B660(M751CAMRIG *thisP, s32 idx, Vec *pos, Vec *target)
{
    M751CAMSLOT *s = &thisP->slot[idx];

    s->goalPos.x = pos->x;
    s->goalPos.y = pos->y;
    s->goalPos.z = pos->z;
    s->goalTarget.x = target->x;
    s->goalTarget.y = target->y;
    s->goalTarget.z = target->z;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Yaw in degrees from a camera slot eye towards pos. */
f32 fn_1_B6B0(M751CAMRIG *thisP, s32 idx, Vec *pos)
{
    Vec d;
    M751CAMSLOT *s = &thisP->slot[idx];

    PSVECSubtract(&s->pos, pos, &d);
    PSVECNormalize(&d, &d);
    return 180.0 * atan2(d.x, d.z) / 3.141592653589793;
}
#pragma dont_inline reset

/* Camera rig update: state delegate, then apply both cameras. */
#pragma cplusplus on
void fn_1_B740(M751CAMRIG *self)
{
    s32 i;

    if (__ptmf_test(&self->state)) {
        M751_PMF_CALL(self, self->state);
    }
    for (i = 0; i < 2; i++) {
        M751CAMENT *e = (M751CAMENT *)&self->slot[i];

        fn_1_1A7FC(e, lbl_1_rodata_558[i]);
    }
}
#pragma cplusplus reset

void fn_1_B7D8(void)
{
}

/* Intro state: between 2 and 3 s the left half shrinks to 320 wide and the right half slides in; ready at 3.5 s. */
void fn_1_B7DC(M751CAMRIG *thisP)
{
    f32 aspect;
    f32 x;
    f32 px;
    f32 pw;
    f32 w;
    s32 i;

    if (!lbl_1_bss_5C) {
        lbl_1_bss_58 = 0.6f;
        lbl_1_bss_5C = 1;
    }
    aspect = 1.2f;
    x = 0.0f;
    px = 0.0f;
    for (i = 0; i < 2; i++) {
        M751CAMSLOT *s = &thisP->slot[i];

        if (thisP->unkC0 >= 2.0f && thisP->unkC0 < 3.0f) {
            if (i == 0) {
                w = 0.5f + (640.0f - 320.0f * (thisP->unkC0 - 2.0f));
                aspect = w / 480.0f;
                aspect *= 0.9f;
                x = 0.0f;
            } else {
                w = 0.5f + 320.0f * (thisP->unkC0 - 2.0f);
                aspect = lbl_1_bss_58;
                x = px + pw;
            }
            Hu3DCameraPerspectiveSet(lbl_1_rodata_558[i], 45.0f, 1.0f, 4000.0f, aspect);
            Hu3DCameraViewportSet(lbl_1_rodata_558[i], x, 0.0f, 6.0f + w, 480.0f, 0.0f, 1.0f);
            Hu3DCameraScissorSet(lbl_1_rodata_558[i], x, 0, w, 0x1E0);
            pw = (s32)w;
            px = (s32)x;
            s->vp.x = px;
            s->vp.z = w;
        }
    }
    thisP->unkC0 += 1.0 / 60.0;
    if (!(thisP->unkC0 < 3.5f)) {
        thisP->unkC4 = 1;
        M751_SET_CB(thisP->state, lbl_1_data_368);
    }
}

/* Follow state: both cameras ease towards their goals. */
void fn_1_BB98(M751CAMRIG *thisP)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fn_1_BF20(thisP, i, 0.04f);
    }
}

void fn_1_BBEC(void)
{
}

/* Camera rig event 0: start the intro. */
void fn_1_BBF0(M751CAMRIG *thisP)
{
    M751_SET_CB(thisP->state, lbl_1_data_374);
}

/* Camera rig event 1: follow the racers. */
void fn_1_BC34(M751CAMRIG *thisP)
{
    M751_SET_CB(thisP->state, lbl_1_data_380);
}

/* Camera rig event 4: goal view, left camera full screen. */
void fn_1_BC78(M751CAMRIG *thisP)
{
    Vec eye;
    Vec target;
    s32 i;

    eye = lbl_1_rodata_604;
    target = lbl_1_rodata_610;
    for (i = 0; i < 2; i++) {
        M751CAMSLOT *s = &thisP->slot[i];

        s->goalPos.x = eye.x;
        s->goalPos.y = eye.y;
        s->goalPos.z = eye.z;
        {
            Vec *c;

            {
                Vec *a = &s->goalPos;
                Vec *b = a;

                c = b;
            }

            s->pos.x = c->x;
            s->pos.y = c->y;
            s->pos.z = c->z;
        }
        s->goalTarget.x = target.x;
        s->goalTarget.y = target.y;
        s->goalTarget.z = target.z;
        {
            Vec *c;

            {
                Vec *a = &s->goalTarget;
                Vec *b = a;

                c = b;
            }

            s->target.x = c->x;
            s->target.y = c->y;
            s->target.z = c->z;
        }
        fn_1_1A7FC((M751CAMENT *)s, lbl_1_rodata_558[i]);
    }
    Hu3DCameraPerspectiveSet(3, 45.0f, 100.0f, 5000.0f, 1.2f);
    Hu3DCameraViewportSet(lbl_1_rodata_558[0], 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(lbl_1_rodata_558[0], 0, 0, 0x280, 0x1E0);
    thisP->slot[0].vp.z = 640.0f;
    Hu3DCameraViewportSet(lbl_1_rodata_558[1], 640.0f, 0.0f, 0.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(lbl_1_rodata_558[1], 0x280, 0, 0, 0x1E0);
    thisP->slot[1].vp.z = 0.0f;
    M751_SET_CB(thisP->state, lbl_1_data_38C);
}

/* Ease a camera slot towards its goal eye and look-at by t. */
void fn_1_BF20(M751CAMRIG *thisP, s32 idx, f32 t)
{
    M751CAMSLOT *s = &thisP->slot[idx];
    Vec *p = &s->pos;
    Vec *q = &s->target;

    p->x += t * (s->goalPos.x - p->x);
    p->y += t * (s->goalPos.y - p->y);
    p->z += t * (s->goalPos.z - p->z);
    q->x += t * (s->goalTarget.x - q->x);
    q->y += t * (s->goalTarget.y - q->y);
    q->z += t * (s->goalTarget.z - q->z);
}

/* Camera rig dtor. */
M751CAMRIG *fn_1_C000(M751CAMRIG *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_398;
        fn_1_22B38(&thisP->listener, -1);
        fn_1_23850(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_18 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_C088(M751VIEW *thisP, s16 del)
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
/* Create a functor (vtable lbl_1_data_3A8) from the bound member function and register it under key. */
void fn_1_C0E4(M751LISTENER *reg, M751BOUND *src, s32 key)
{
    M751FUNCTOR *o = OpNew(sizeof(M751FUNCTOR));

    if (o != 0) {
        M751FUNCTOR *a = o;
        M751FUNCTOR *b;

        a->vtbl = &lbl_1_data_94;
        a->vtbl = lbl_1_data_3A8;
        *(M751DELEGATE *)&a->bound.mfn = *(M751DELEGATE *)&src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_22C78(reg, o, key);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor dtor (vtable lbl_1_data_3A8, base data_94). */
M751VTBLOBJ *fn_1_C194(M751VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_3A8;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor call: obj->*mfn(arg) with the bound object at +0x10. */
void fn_1_C200(register void *this0, register s32 a1)
{
    register void *thisP = this0;
    s32 arg = a1;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, thisP, 0x4
        bl __ptmf_scall
        nop
    }
}
#pragma dont_inline reset

/* Screen grab constructor: texture buffer for 320x240 RGB565 on the given screen half. */
/* The constructor body. */
static void M751_GrabCtor(M751GRAB *thisP, s32 side)
{
    u8 *data;
    u8 *a;
    u32 size;
    M751BYTEVEC *v0;
    u8 **pd;
    M751BYTEVEC *v;
    M751GRAB *base = thisP;

    fn_1_23774(base, 1);
    fn_1_25D08(&base->hook);
    base->obj.vtbl = (void **)lbl_1_data_10C;
    base->hook.vtbl = (void **)(lbl_1_data_10C + 0x10);
    thisP->obj.vtbl = (void **)lbl_1_data_428;
    thisP->hook.vtbl = (void **)(lbl_1_data_428 + 0x10);
    size = GXGetTexBufferSize(320, 240, GX_TF_RGB565, GX_FALSE, 0);
    v0 = &thisP->buf;
    v = v0;
    v->cap = 0;
    v->size = 0;
    v->data = NULL;
    fn_1_DB58(v, size, &lbl_1_data_3B8);
    thisP->side = side;
    fn_1_28018((M751MODELREC *)&thisP->hook, lbl_1_rodata_628[side]);
    fn_1_27FE0((M751MODELREC *)&thisP->hook, 3);
    pd = &thisP->buf.data;
    a = *pd;
    data = a;
    GXInitTexObj(&thisP->tex, data, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&thisP->tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
}

M751GRAB *fn_1_C24C(M751GRAB *thisP, s32 side)
{
    M751_GrabCtor(thisP, side);
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M751INTVEC *fn_1_C3C4(M751INTVEC *thisP, s16 del)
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

M751INTVEC *fn_1_C458(M751INTVEC *thisP, s16 del)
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

/* Screen grab dtor: also resets the indirect and tex coord state the water left behind. */
M751GRAB *fn_1_C4E4(M751GRAB *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_428;
        thisP->hook.vtbl = (void **)(lbl_1_data_428 + 0x10);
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
            thisP->obj.vtbl = (void **)lbl_1_data_10C;
            thisP->hook.vtbl = (void **)(lbl_1_data_10C + 0x10);
            fn_1_25D5C(&thisP->hook, 0);
            fn_1_23850(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_C640(void)
{
}

/* Screen grab draw: copy the framebuffer of its screen half into the texture. */
void fn_1_C644(M751GRAB *thisP, Mtx mtx)
{
    Mtx tex;
    Mtx proj;
    HU3D_CAMERA *cam;

    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    cam = &Hu3DCamera[thisP->side];
    GXSetNumTexGens(1);
    C_MTXLightPerspective(proj, cam->fov, cam->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(proj, mtx, tex);
    GXLoadTexMtxImm(tex, GX_TEXMTX0, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    {
        M751CAMRIG *rig;

        {
            M751CAMRIG *a = lbl_1_bss_18;
            M751CAMRIG *b = a;

            rig = b;
        }
        {
            Vec t = fn_1_B610(rig, thisP->side);

            GXSetTexCopySrc((s32)(t.x / 2.0f) * 2, 0, 640, 480);
        }
    }
    GXSetTexCopyDst(320, 240, GX_TF_RGB565, GX_TRUE);
    {
        u8 **pd = &thisP->buf.data;
        u8 *a = *pd;
        u8 *data = a;

        GXCopyTex(data, GX_FALSE);
    }
}

/* Course path constructor: hidden collision model 0x810003, path points and per-segment push vectors. */
M751PATH *fn_1_C7BC(M751PATH *thisP)
{
    COL_ATTRPARAM param;
    Vec d;
    Vec a;
    Vec b;
    Vec *volatile end;
    Vec *volatile end2;
    s16 id;
    M751VECVEC *v;
    M751VECVEC *vb;
    s32 k;
    s32 i;
    s32 n;
    Vec **pd;
    Vec **pd2;
    Vec *pa;
    Vec **pd3;
    Vec *pb;
    Vec **pd4;
    M751VECVEC *v0;
    M751VECVEC *v0b;
    s16 idr;

    lbl_1_bss_4 = thisP;
    fn_1_23774(thisP, 1);
    thisP->obj.vtbl = (void **)lbl_1_data_418;
    fn_1_277A0(&thisP->rec, 0x810003);
    v0 = &thisP->pts;
    v = v0;
    v->cap = 0;
    v->count = 0;
    v->data = NULL;
    v0b = &thisP->push;
    vb = v0b;
    vb->cap = 0;
    vb->count = 0;
    vb->data = NULL;
    thisP->unk48 = 0;
    fn_1_27C4C(&thisP->rec, M751_ATTR_DISPOFF);
    idr = (s32)thisP->rec.model;
    id = idr;
    ColMapInit(&id, 1, 2);
    param.type = 1;
    param.speed = 1.0f;
    param.yDeviate = 0.0f;
    param.maxDot = 1.0f;
    param.attr = 0;
    ColMapAttrParamSet(&param, 1);
    n = 18;
    for (i = 0; i < n; i++) {
        pd = &thisP->pts.data;
        end = *pd + thisP->pts.count;
        fn_1_A06C(&thisP->pts, end, 1, &lbl_1_rodata_630[i]);
    }
    for (k = 0; k < n - 1; k++) {
        pd2 = &thisP->pts.data;
        pa = *pd2 + k;
        a = *pa;
        pd3 = &thisP->pts.data;
        pb = *pd3 + (k + 1);
        b = *pb;
        PSVECSubtract(&b, &a, &d);
        PSVECNormalize(&d, &d);
        PSVECScale(&d, &d, 0.27240694f);
        pd4 = &thisP->push.data;
        end2 = *pd4 + thisP->push.count;
        fn_1_A06C(&thisP->push, end2, 1, &d);
    }
    return thisP;
}

/* Course path dtor. */
M751PATH *fn_1_C9FC(M751PATH *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_418;
        if (&thisP->push != 0) {
            if (&thisP->push != 0) {
                fn_1_A61C((M751VEC *)&thisP->push, 0);
            }
        }
        if (&thisP->pts != 0) {
            if (&thisP->pts != 0) {
                fn_1_A61C((M751VEC *)&thisP->pts, 0);
            }
        }
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_27C04(&thisP->rec, -1);
            }
        }
        fn_1_23850(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_4 = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Course path update: run the collision actors. */
void fn_1_CAE4(M751PATH *thisP)
{
    fn_800821B0();
    ColMapActorExec();
}

void fn_1_CB08(M751PATH *thisP)
{
    if (thisP->unk48 == 0) {
        return;
    }
}

#pragma dont_inline on
/* Push vector of the path segment that contains pos (by z), or zero. */
Vec fn_1_CB18(M751PATH *thisP, Vec *pos)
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
    Vec **pp;
    s32 n;
    s32 c;
    Vec *e;

    ret.x = 0.0f;
    ret.y = 0.0f;
    ret.z = 0.0f;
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
            pp = &thisP->push.data;
            e = *pp + i;
            p = e;
            ret.x = p->x;
            ret.y = p->y;
            ret.z = p->z;
            break;
        }
    }
    return ret;
}
#pragma dont_inline reset

#pragma dont_inline on
/* The path points around pos: next is the first point at or behind pos (by z), prev the one before it. */
s32 fn_1_CC50(M751PATH *thisP, Vec *pos, Vec *prev, Vec *next)
{
    Vec *p;
    Vec *q;
    s32 i;
    Vec **pd;
    Vec **pd2;
    s32 n;
    s32 c;
    Vec *e;
    Vec *e2;

    prev->x = 0.0f;
    prev->y = 0.0f;
    prev->z = 0.0f;
    next->x = 0.0f;
    next->y = 0.0f;
    next->z = 0.0f;
    c = thisP->pts.count;
    n = c;
    for (i = 0; i < n; i++) {
        pd = &thisP->pts.data;
        e = *pd + i;
        p = e;
        next->x = p->x;
        next->y = p->y;
        next->z = p->z;
        if (!(next->z > pos->z)) {
            pd2 = &thisP->pts.data;
            e2 = *pd2 + (i - 1);
            q = e2;
            prev->x = q->x;
            prev->y = q->y;
            prev->z = q->z;
            return 1;
        }
    }
    return 0;
}
#pragma dont_inline reset

/* The model record's id getter. */
static s16 M751_RecModelId(M751MODELREC *r)
{
    return (s32)r->model;
}

/* Water surface constructor: model 0x810000 on layer 4 with its own screen grab and the water material hook. */
M751WATER *fn_1_CD70(M751WATER *thisP, s32 side)
{
    struct {
        s16 v;
    } id; /* the model id by-value wrapper: read back with no extension */
    M751GRAB *g;
    M751MODELREC *r;
    void *mem;
    M751MODELREC *r2;
    M751GRAB *g2;

    fn_1_23774(thisP, 1);
    fn_1_277A0(&thisP->rec, 0x810000);
    thisP->obj.vtbl = (void **)lbl_1_data_408;
    mem = OpNew(sizeof(M751GRAB));
    if (mem != 0) {
        g = mem;
        M751_GrabCtor(g, side);
        g2 = g;
        mem = g2;
    }
    thisP->grab = mem;
    thisP->side = side;
    thisP->scrollA = 0.0f;
    thisP->scrollB = 0.0f;
    fn_1_28104(&thisP->rec, 0);
    fn_1_27FE0(&thisP->rec, 4);
    fn_1_28018(&thisP->rec, lbl_1_rodata_628[side]);
    fn_1_2818C(&thisP->rec, thisP);
    r = (M751MODELREC *)thisP;
    if (r != 0) {
        r = (M751MODELREC *)((u8 *)r + 0x10);
    }
    r2 = r;
    id.v = M751_RecModelId(r2);
    Hu3DModelMatHookSet(id.v, fn_1_D200);
    return thisP;
}

/* Water surface dtor. */
M751WATER *fn_1_CFC8(M751WATER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_408;
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_27C04(&thisP->rec, -1);
            }
        }
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Tint every material color of a model and store the ambient color. */
void fn_1_D050(void *thisP, s32 model, f32 r, f32 g, f32 b)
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

/* Water surface update: scroll both ripple layers, wrapping into [0, 1). */
void fn_1_D16C(M751WATER *thisP)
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

/* Water material hook trampoline (hookData = the water surface). */
void fn_1_D200(HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    fn_1_D240(drawObj->model->hookData, drawObj, mat);
}

/* vector<ANIMDATA *>::operator[] on the storage accessor, and the element read. */
static ANIMDATA **M751_AnimSlotAt(ANIMDATA ***pd, s32 i)
{
    return *pd + i;
}

static ANIMDATA *M751_AnimOf(ANIMDATA **e)
{
    return *e;
}

/* The camera rig singleton getter. */
static void *M751_WaterCamRigInst(void)
{
    return lbl_1_bss_18;
}

static M751CAMRIG *M751_WaterCamRig(void)
{
    return (M751CAMRIG *)M751_WaterCamRigInst();
}

/* Water material: the screen grab projected in screen space, warped by two scrolling ripple maps. */
void fn_1_D240(M751WATER *thisP, HU3D_DRAW_OBJ *drawObj, HSF_MATERIAL *mat)
{
    Mtx trans;
    Mtx tex;
    Mtx proj;
    HU3D_CAMERA *cam;
    f32 scale;
    M751RES *res;
    ANIMDATA ***pd1;
    ANIMDATA **e1;
    ANIMDATA ***pd2;
    ANIMDATA **e2;
    M751CAMRIG *rig;
    M751GRAB *grab;

    {
        M751RES *a = lbl_1_bss_C;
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
    pd1 = (ANIMDATA ***)&res->anims.data;
    e1 = M751_AnimSlotAt(pd1, 0);
    HuSprTexLoad(M751_AnimOf(e1), 0, GX_TEXMAP1, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    pd2 = (ANIMDATA ***)&res->anims.data;
    e2 = M751_AnimSlotAt(pd2, 2);
    HuSprTexLoad(M751_AnimOf(e2), 0, GX_TEXMAP3, GX_REPEAT, GX_REPEAT, GX_LINEAR);
    GXSetTevColor(GX_TEVREG0, lbl_1_rodata_72C);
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
        rig = M751_WaterCamRig();
        {
            Vec vp = fn_1_B610(rig, thisP->side);

            cam = &Hu3DCamera[Hu3DCameraNo];
            scale = 0.5f * (vp.z / 640.0f);
        }
    }
    C_MTXLightPerspective(proj, cam->fov, cam->aspect, scale, -0.5f, scale, 0.5f);
    PSMTXConcat(proj, drawObj->matrix, tex);
    GXLoadTexMtxImm(tex, GX_TEXMTX0, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    PSMTXTrans(trans, 0.0f, thisP->scrollA, 0.0f);
    GXLoadTexMtxImm(trans, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    PSMTXTrans(trans, thisP->scrollB, thisP->scrollB, 0.0f);
    GXLoadTexMtxImm(trans, GX_TEXMTX2, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX2, GX_FALSE, GX_PTIDENTITY);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD2, GX_TEXMAP3);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexMtx(GX_ITM_1, lbl_1_rodata_730, 0);
    GXSetIndTexMtx(GX_ITM_2, lbl_1_rodata_748, 0);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_2);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
}

/* Start gate constructor: model 0x810006 paused on layer 1, listens for event 2. */
M751GATE *fn_1_D6E8(M751GATE *thisP)
{
    fn_1_23774(thisP, 1);
    fn_1_277A0(&thisP->rec, 0x810006);
    thisP->obj.vtbl = (void **)lbl_1_data_3F8;
    fn_1_22AA4(&thisP->listener, 0);
    thisP->t = 0.0f;
    M751_LISTEN(&thisP->listener, lbl_1_data_3BC, thisP, 2, fn_1_DD18);
    fn_1_27FE0(&thisP->rec, 1);
    fn_1_28018(&thisP->rec, 3);
    fn_1_27C4C(&thisP->rec, M751_MOTATTR_PAUSE);
    M751_SET_CB(thisP->state, lbl_1_data_3C8);
    return thisP;
}

/* Start gate dtor. */
M751GATE *fn_1_D84C(M751GATE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_3F8;
        fn_1_22B38(&thisP->listener, -1);
        if (&thisP->rec != 0) {
            if (&thisP->rec != 0) {
                fn_1_27C04(&thisP->rec, -1);
            }
        }
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_D8E0(register M751GATE *thisP)
{
    if (__ptmf_test(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x20
            bl __ptmf_scall
            nop
        }
    }
}

/* Start gate event 2: play the opening motion and sound. */
void fn_1_D928(M751GATE *thisP)
{
    fn_1_27C84(&thisP->rec, M751_MOTATTR_PAUSE);
    fn_1_15B80(0x685);
    M751_SET_CB(thisP->state, lbl_1_data_3D4);
}

/* Start gate open: after 3 s play the motion backwards. */
void fn_1_D9A0(M751GATE *thisP)
{
    thisP->t += 1.0 / 60.0;
    if (!(thisP->t < 3.0f)) {
        fn_1_27C4C(&thisP->rec, M751_MOTATTR_REV);
        M751_SET_CB(thisP->state, lbl_1_data_3E0);
    }
}

/* Start gate closing: pause once the motion is back at the start. */
void fn_1_DA44(M751GATE *thisP)
{
    if (!(fn_1_28C20(&thisP->rec) > 0.0f)) {
        fn_1_27C4C(&thisP->rec, M751_MOTATTR_PAUSE);
        M751_SET_CB(thisP->state, lbl_1_data_3EC);
    }
}

void fn_1_DAD0(void)
{
}

M751INTVEC *fn_1_DAD4(M751INTVEC *thisP, s16 del)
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

/* vector<u8> fill constructor body: n copies of *val. */
void fn_1_DB58(M751BYTEVEC *v, u32 n, s8 *val)
{
    M751BYTEVEC *al;
    s8 *it;
    u32 k;
    u8 **pd;
    u8 *p;
    M751BYTEVEC *v3;
    u8 **pd2;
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
            fprintf(&__files[2], "vector length error\n");
            fn_800F6464();
        }
        pd = &v->data;
        al0 = v;
        al = al0;
        p = OpNew(n);
        if (p == 0) {
            fprintf(&__files[2], "Memory allocation failure");
            fn_800F6464();
        }
        p2 = p;
        *pd = p2;
        v3 = v;
        v->size = n;
        v3->cap = n;
        k = n;
        pd2 = &v->data;
        it = (s8 *)*pd2;
        while (k != 0) {
            *it = (s32)*val;
            it++;
            k--;
        }
        (void)it; /* MATCH HACK */
        (void)v1; /* MATCH HACK */
    }
}

#pragma dont_inline on
/* Functor dtor (vtable lbl_1_data_498, base data_94). */
M751VTBLOBJ *fn_1_DC50(M751VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_498;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_DCBC(M751VIEW *thisP, s16 del)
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
/* Create a functor (vtable lbl_1_data_498) from the bound member function and register it under key. */
void fn_1_DD18(M751LISTENER *reg, M751BOUND *src, s32 key)
{
    M751FUNCTOR *o = OpNew(sizeof(M751FUNCTOR));

    if (o != 0) {
        M751FUNCTOR *a = o;
        M751FUNCTOR *b;

        a->vtbl = &lbl_1_data_94;
        a->vtbl = lbl_1_data_498;
        *(M751DELEGATE *)&a->bound.mfn = *(M751DELEGATE *)&src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_22C78(reg, o, key);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor call: obj->*mfn(arg) with the bound object at +0x10. */
void fn_1_DDC8(register void *this0, register s32 a1)
{
    register void *thisP = this0;
    s32 arg = a1;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, thisP, 0x4
        bl __ptmf_scall
        nop
    }
}
#pragma dont_inline reset

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_DE14(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_C644
}

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_DE1C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_C4E4
}

/* Turn angle a towards b by t (degrees, shortest way), result in [0, 360). */
f32 fn_1_DE24(f32 a, f32 b, f32 t)
{
    f32 diff;
    f32 res;

    diff = fmod(b - a, 360.0);
    if (diff < 0.0f) {
        diff += 360.0f;
    }
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    res = fmod(a + t * diff, 360.0);
    if (res < 0.0f) {
        res += 360.0f;
    }
    return res;
}

#pragma dont_inline on
/* Controller factory: COM players get the AI pad at their difficulty, humans the real pad. */
void *fn_1_DF28(M751RACER *racer, s32 player)
{
    if (GwPlayerConf[player].iscom != 0) {
        M751COMPAD *o = OpNew(0x58);

        if (o != 0) {
            o = fn_1_3D8(o, racer, GwPlayerConf[player].dif);
        }
        return o;
    } else {
        M751PAD *o = OpNew(0x30);

        if (o != 0) {
            o = fn_1_F8(o, racer);
        }
        return o;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Racer constructor: char, boat, controller (COM or pad), effects and the event listeners 0, 2, 3, 4, 5. */
#pragma cplusplus on
M751RACER *fn_1_DFF0(M751RACER *self, s32 side, s32 *order)
{
    Vec zero;
    M751_LISTEN_OBJS(0);
    M751_LISTEN_OBJS(1);
    M751_LISTEN_OBJS(2);
    M751_LISTEN_OBJS(3);
    M751_LISTEN_OBJS(4);
    s32 i;
    s32 j;
    s32 k;
    M751DELEGATE m2_0;
    M751DELEGATE m2_1;
    M751DELEGATE m2_2;
    M751DELEGATE m2_3;
    M751DELEGATE m2_4;
    M751INT2TBL se;
    M751COURSE *volatile course;
    s32 volatile player;
    M751_LISTEN_PTRS(0);
    M751_LISTEN_PTRS(1);
    M751_LISTEN_PTRS(2);
    M751_LISTEN_PTRS(3);
    M751_LISTEN_PTRS(4);

    fn_1_23774(self, 2);
    fn_1_2B33C(&self->slot, order[side], 2);
    self->obj.vtbl = lbl_1_data_59C;
    self->charNo = GwPlayerConf[order[side]].charNo;
    self->player = order[side];
    self->side = side;
    self->pad = 0;
    self->ready = 0;
    self->goal = 0;
    self->time = 0;
    self->motSpeedGoal = 0.0f;
    self->motSpeed = 0.0f;
    self->groundAttr = 0;
    fn_1_12908(&self->body, 2.0f, 0.6f, 2.0f, 5.0f);
    self->stopped = 0;
    self->canRow = 0;
    self->nearGoal = 0;
    self->isCom = GwPlayerConf[order[side]].iscom != 0;
    self->splashed = 0;
    fn_1_22AA4(&self->listener, 0);
    self->mot = -1;
    M751_LISTEN_RUN(0, &self->listener, lbl_1_data_4A8, self, 0, fn_1_11274);
    M751_LISTEN_RUN(1, &self->listener, lbl_1_data_4B4, self, 2, fn_1_11274);
    M751_LISTEN_RUN(2, &self->listener, lbl_1_data_4C0, self, 3, fn_1_11274);
    M751_LISTEN_RUN(3, &self->listener, lbl_1_data_4CC, self, 4, fn_1_11274);
    M751_LISTEN_RUN(4, &self->listener, lbl_1_data_4D8, self, 5, fn_1_11274);
    {
        M751PAD *pad;
        M751PAD *pad0;

        player = order[side];
        if (GwPlayerConf[player].iscom != 0) {
            M751COMPAD *o = (M751COMPAD *)OpNew(0x58);

            if (o != 0) {
                o = fn_1_3D8(o, self, GwPlayerConf[player].dif);
            }
            pad0 = (M751PAD *)o;
        } else {
            M751PAD *o = (M751PAD *)OpNew(0x30);

            if (o != 0) {
                o = fn_1_F8(o, self);
            }
            pad0 = o;
        }
        pad = pad0;
        if (self->pad != pad) {
            M751PAD *old = self->pad;

            if (old != 0) {
                old = (M751PAD *)((M751VPad *)old)->Dtor(1);
            }
            self->pad = pad;
        }
    }
    fn_1_1C654(&self->ch, lbl_1_rodata_780, 7);
    fn_1_27FE0((M751MODELREC *)&self->ch, 5);
    fn_1_28018((M751MODELREC *)&self->ch, lbl_1_rodata_778[side]);
    CharEffectLayerSet(4);
    CharModelVoiceFlagSet(self->charNo, 1);
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    fn_1_27D6C((M751MODELREC *)&self->ch, &zero);
    fn_1_27DFC((M751MODELREC *)&self->ch, &zero);
    self->mdlPos.x = 0.0f;
    self->mdlPos.y = 0.0f;
    self->mdlPos.z = 0.0f;
    self->mdlRot.x = 0.0f;
    self->mdlRot.y = 0.0f;
    self->mdlRot.z = 0.0f;
    self->goalRot.x = 0.0f;
    self->goalRot.y = 0.0f;
    self->goalRot.z = 0.0f;
    PSMTXIdentity(self->mtx);
    fn_1_106B4(self, M751_MOT_ROW, 0, 8.0f);
    fn_1_1C908(&self->ch, 10.0f);
    self->pos.x = -70.0f;
    self->pos.y = 30.000002f;
    self->pos.z = 1000.0f;
    self->rot.x = 0.0f;
    self->rot.y = 180.0f;
    self->rot.z = 0.0f;
    for (i = 0; i < 2; i++) {
        self->paddle[i] = 0.0f;
    }
    for (j = 0; j < 2; j++) {
        M751FX *o = (M751FX *)OpNew(0x20);

        if (o != 0) {
            o = fn_1_1108(o, side);
        }
        self->wake[j] = o;
    }
    {
        M751SHADOW *o = (M751SHADOW *)OpNew(0x28);

        if (o != 0) {
            o = fn_1_4A3C(o, lbl_1_rodata_778[self->side], 120.00001f, 0);
        }
        self->shadow = o;
    }
    for (k = 0; k < 8; k++) {
        M751RIPPLE *o = (M751RIPPLE *)OpNew(0x3C);

        if (o != 0) {
            o = fn_1_2FB4(o, self->side);
        }
        self->ripple[k] = o;
    }
    self->rippleIdx = 0;
    self->rippleTimer = 0.0f;
    fn_1_F058(self);
    self->groundNormal.x = 0.0f;
    self->groundNormal.y = 1.0f;
    self->groundNormal.z = 0.0f;
    fn_1_EAAC(self);
    fn_1_F19C(self, side);
    fn_1_F23C(self, &self->pos, &self->rot);
    {
        M751SHADOW *o = (M751SHADOW *)OpNew(0x28);

        if (o != 0) {
            o = fn_1_4A3C(o, lbl_1_rodata_778[self->side], 60.000004f, 0);
        }
        self->goalShadow = o;
    }
    fn_1_4BD4(self->goalShadow, &self->pos);
    fn_1_4C2C(self->goalShadow, 0);
    {
        M751COURSE *volatile a = lbl_1_bss_8;
        M751COURSE *volatile b = a;

        course = b;
        fn_1_8108(course, self->side, self);
    }
    self->landed = 0;
    se = lbl_1_rodata_7B4;
    self->rowSe = fn_1_15B80(se.v[self->side]);
    self->rowVol = 0.0f;
    fn_1_F8B4(self, 2);
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Racer dtor: ripples, listener, controller and the char. */
#pragma cplusplus on
M751RACER *fn_1_E988(M751RACER *self, s16 del)
{
    s32 i;

    if (self != 0) {
        self->obj.vtbl = lbl_1_data_59C;
        for (i = 0; i < 8; i++) {
            M751RIPPLE *r = self->ripple[i];

            if (r != 0) {
                r = (M751RIPPLE *)((M751V8 *)r)->Dtor(1);
            }
        }
        fn_1_22B38(&self->listener, -1);
        if (&self->body != 0) {
            self->body.vtbl = lbl_1_data_5AC;
        }
        if (&self->pad != 0) {
            M751PAD *pad = self->pad;

            if (pad != 0) {
                pad = (M751PAD *)((M751VPad *)pad)->Dtor(1);
            }
        }
        fn_1_2B3A4(&self->slot, 0);
        fn_1_23850(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Settle the boat body at the start position. */
void fn_1_EAAC(M751RACER *thisP)
{
    fn_1_13988(&thisP->body, &thisP->pos);
    fn_1_13020(&thisP->body);
    fn_1_1365C(&thisP->body);
}

/* Physics step: paddles, downhill push on the course, drag in shallow water, splash sound. */
void fn_1_EAF0(M751RACER *thisP)
{
    fn_1_13988(&thisP->body, &thisP->pos);
    fn_1_13020(&thisP->body);
    fn_1_ECF4(thisP);
    if (thisP->groundAttr == 1) {
        M751PATH *path;

        {
            M751PATH *a = lbl_1_bss_4;
            M751PATH *b = a;

            path = b;
        }
        {
            Vec push = fn_1_CB18(path, &thisP->pos);

            push.y += 1.3620347f;
            fn_1_130D4(&thisP->body, &thisP->pos, &push);
        }
    }
    if (thisP->groundAttr == 0x80) {
        {
            Vec v = fn_1_13A74(&thisP->body);

            PSVECScale(&v, &v, 0.9f);
            fn_1_13AAC(&thisP->body, &v);
        }
        {
            Vec v = fn_1_13A90(&thisP->body);

            PSVECScale(&v, &v, 0.9f);
            fn_1_13AC8(&thisP->body, &v);
        }
        {
            Vec v = fn_1_139E8(&thisP->body);

            PSVECScale(&v, &v, 0.9f);
            fn_1_13A04(&thisP->body, &v);
        }
    }
    if (thisP->groundAttr & 0x80) {
        if (!thisP->splashed) {
            fn_1_15B80(lbl_1_data_4E4[thisP->side]);
            thisP->splashed = 1;
        }
    } else {
        thisP->splashed = 0;
    }
    fn_1_1365C(&thisP->body);
}

/* Paddle forces: each trigger pushes the boat forward at its paddle point and spins the paddle model;
 * the yaw rate is damped by a counter force on the outer side. */
void fn_1_ECF4(M751RACER *thisP)
{
    Mtx rot;
    Mtx ry;
    Vec arm[2];
    Vec fwd;
    Vec f;
    f32 trig[2];
    f32 k;
    s32 i;
    s32 j;
    s16 mdl;
    s32 o;
    M751PAD *a;
    s16 m0;
    s16 m1;

    fn_1_13314(&thisP->body, rot);
    PSMTXRotRad(ry, 'y', 3.1415927f);
    PSMTXConcat(ry, rot, rot);
    for (i = 0; i < 2; i++) {
        PSMTXMultVec(rot, &lbl_1_rodata_7F0[i], &arm[i]);
        PSVECAdd(&thisP->pos, &arm[i], &arm[i]);
    }
    PSMTXMultVec(rot, &lbl_1_rodata_808, &fwd);
    {
        M751PAD *pad;

        a = thisP->pad;
        pad = a;

        if (thisP->canRow == 1) {
            trig[0] = pad->in.trigL;
            trig[1] = pad->in.trigR;
            k = 0.5448139f;
            if (thisP->groundAttr == 0x80) {
                k *= 0.2f;
            }
            for (j = 0; j < 2; j++) {
                HSF_OBJECT *obj;
                f32 spin;

                f32 s = k * trig[j];

                PSVECScale(&fwd, &f, s);
                fn_1_130D4(&thisP->body, &arm[j], &f);
                {
                    M751MODELREC *b = thisP->boat;

                    m0 = (s32)b->model;
                    m1 = m0;
                    mdl = m1;

                    obj = Hu3DModelObjPtrGet(mdl, lbl_1_data_4FC[j]);
                }
                spin = 1.0 / 60.0 * (4.0f * (360.0f * trig[j]));
                if (j == 0) {
                    obj->mesh.base.rot.z += spin;
                    if (obj->mesh.base.rot.z > 360.0f) {
                        obj->mesh.base.rot.z -= 360.0f;
                    }
                } else {
                    obj->mesh.base.rot.z -= spin;
                    if (obj->mesh.base.rot.z < 0.0f) {
                        obj->mesh.base.rot.z += 360.0f;
                    }
                }
            }
        }
    }
    {
        Vec w = fn_1_13A58(&thisP->body);
        s32 outer;

        if (w.y > 0.0f) {
            outer = 0;
        } else {
            outer = 1;
        }
        {
            Vec bf;
            f32 brake;

            o = outer;
            brake = 20.0 * fabs(w.y);
            PSVECScale(&fwd, &bf, brake);
            fn_1_130D4(&thisP->body, &arm[o], &bf);
        }
    }
}

/* Collision actor of the racer: radius 100, ground callback fn_1_F120. */
void fn_1_F058(M751RACER *thisP)
{
    COLBODY_PARAM *p = &thisP->colParam;

    p->height = 100.0f;
    p->radius = 100.0f;
    p->bounce = 0.0f;
    p->paramA = thisP->side;
    p->paramB = 0;
    p->type = 0;
    p->mask = -1;
    p->narrowHook = NULL;
    p->narrowHook2 = NULL;
    p->colCorrectHook = fn_1_F120;
    p->user = thisP;
    p->attr = 0x01000005;
    ColMapActorParamSet(p, p->paramA);
    ColMapActorPosSet(&thisP->pos, thisP->side);
}

/* Collision callback: remember the ground normal and attribute. */
void fn_1_F120(COLBODY *body, void *volatile user)
{
    M751RACER *racer = user;
    Vec *n = &body->colPoint[body->colPointNum].normal;

    racer->groundNormal.x = n->x;
    racer->groundNormal.y = n->y;
    racer->groundNormal.z = n->z;
    fn_1_F194(racer, body->groundAttr);
}

void fn_1_F194(M751RACER *thisP, u32 attr)
{
    thisP->groundAttr = attr;
}

/* Boat model of the given side. */
void fn_1_F19C(M751RACER *thisP, s32 side)
{
    M751MODELREC *o = OpNew(2);

    if (o != 0) {
        o = fn_1_277A0(o, lbl_1_rodata_83C[side]);
    }
    thisP->boat = o;
    fn_1_27FE0(thisP->boat, 1);
    fn_1_28018(thisP->boat, lbl_1_rodata_778[side]);
}

/* Place boat, char and shadow at pos/rot, tilt them with the ground, update paddle wakes and drop ripples. */
void fn_1_F23C(M751RACER *thisP, Vec *pos, Vec *rot)
{
    Mtx m;
    Mtx ry;
    Mtx rx;
    Quaternion q;
    Quaternion q0;
    Vec r;
    Vec sp;
    Vec p;
    f32 trig[2];
    f32 alpha;
    s32 i;

    thisP->mdlPos.x = pos->x;
    thisP->mdlPos.y = pos->y;
    thisP->mdlPos.z = pos->z;
    thisP->mdlPos.y -= 100.0f;
    thisP->mdlRot.y = rot->y;
    if (thisP->groundAttr == 1) {
        q0 = lbl_1_rodata_868;
        fn_1_2732C(&q, &lbl_1_rodata_85C, &thisP->groundNormal);
        PSQUATMultiply(&q, &q0, &q0);
        fn_800A7FB0(&q0, &q0);
        PSMTXQuat(m, &q0);
        Hu3DMtxRotGet(m, &r);
        thisP->goalRot.x = -r.x;
        thisP->goalRot.z = -r.z;
    }
    thisP->mdlRot.x = fn_1_DE24(thisP->mdlRot.x, thisP->goalRot.x, 0.1f);
    thisP->mdlRot.z = fn_1_DE24(thisP->mdlRot.z, thisP->goalRot.z, 0.1f);
    fn_1_27D6C(thisP->boat, &thisP->mdlPos);
    fn_1_13314(&thisP->body, thisP->mtx);
    PSMTXRotRad(rx, 'x', 0.017453292f * thisP->mdlRot.x);
    PSMTXRotRad(ry, 'y', 3.1415927f);
    PSMTXConcat(rx, thisP->mtx, thisP->mtx);
    PSMTXConcat(ry, thisP->mtx, thisP->mtx);
    fn_1_281CC(thisP->boat, thisP->mtx);
    fn_1_27D6C((M751MODELREC *)&thisP->ch, &thisP->mdlPos);
    fn_1_281CC((M751MODELREC *)&thisP->ch, thisP->mtx);
    sp = thisP->mdlPos;
    sp.y -= 200.0f;
    fn_1_4BD4(thisP->shadow, &sp);
    {
        M751PAD *a = thisP->pad;
        M751PAD *pad = a;

        trig[0] = pad->in.trigL;
        trig[1] = pad->in.trigR;
    }
    for (i = 0; i < 2; i++) {
        f32 s;

        PSMTXMultVec(thisP->mtx, &lbl_1_rodata_844[i], &p);
        PSVECAdd(&thisP->mdlPos, &p, &p);
        s = thisP->paddle[i];
        if (s > 1.0f) {
            s = 1.0f;
        }
        fn_1_186C(thisP->wake[i], &p, s);
    }
    alpha = 1.0f;
    if (thisP->groundAttr == 0) {
        alpha = 0.0f;
    }
    thisP->rippleTimer += 1.0 / 60.0;
    if (thisP->rippleTimer > 0.2f) {
        Vec rp = thisP->pos;

        rp.y -= 80.0f;
        fn_1_318C(thisP->ripple[thisP->rippleIdx], &rp, &thisP->rot, alpha);
        thisP->rippleIdx++;
        thisP->rippleIdx %= 8;
        thisP->rippleTimer = 0.0f;
    }
}

/* Rowing animation speed follows the paddle input (only while the row motion plays). */
void fn_1_F7C4(M751RACER *thisP, f32 dir, f32 speed)
{
    if (thisP->mot == M751_MOT_ROW) {
        f32 s = dir < 0.0f ? -speed : speed;

        thisP->motSpeedGoal = 10.0f + 9.0f * s;
        thisP->motSpeed = thisP->motSpeed + 0.1f * (thisP->motSpeedGoal - thisP->motSpeed);
        fn_1_1C908(&thisP->ch, thisP->motSpeed);
    }
}

/* Switch the racer state (function-local table of the six state handlers). */
void fn_1_F8B4(M751RACER *thisP, s32 no)
{
    if (!lbl_1_bss_6C) {
        lbl_1_data_54C[0] = lbl_1_data_504;
        lbl_1_data_54C[1] = lbl_1_data_510;
        lbl_1_data_54C[2] = lbl_1_data_51C;
        lbl_1_data_54C[3] = lbl_1_data_528;
        lbl_1_data_54C[4] = lbl_1_data_534;
        lbl_1_data_54C[5] = lbl_1_data_540;
        lbl_1_bss_6C = 1;
    }
    thisP->state = lbl_1_data_54C[no];
    thisP->stateNo = no;
}

/* Singleton and member getters. */
static void *M751_PathInst(void)
{
    return lbl_1_bss_4;
}

static M751PATH *M751_PathGet(void)
{
    return (M751PATH *)M751_PathInst();
}

static void *M751_ProgInst(void)
{
    return lbl_1_bss_20;
}

static M751PROG *M751_ProgGet(void)
{
    return (M751PROG *)M751_ProgInst();
}

#pragma cplusplus on
static M751PAD *M751_RacerPad(M751RACER *self)
{
    return self->pad;
}

/* Physics step of the racer update. */
static void M751_RacerPhysics(M751RACER *self)
{
    fn_1_13988(&self->body, &self->pos);
    fn_1_13020(&self->body);
    fn_1_ECF4(self);
    if (self->groundAttr == 1) {
        M751PATH *path = M751_PathGet();

        {
            Vec push = fn_1_CB18(path, &self->pos);

            push.y += 1.3620347f;
            fn_1_130D4(&self->body, &self->pos, &push);
        }
    }
    if (self->groundAttr == 0x80) {
        {
            Vec v = fn_1_13A74(&self->body);

            PSVECScale(&v, &v, 0.9f);
            fn_1_13AAC(&self->body, &v);
        }
        {
            Vec v = fn_1_13A90(&self->body);

            PSVECScale(&v, &v, 0.9f);
            fn_1_13AC8(&self->body, &v);
        }
        {
            Vec v = fn_1_139E8(&self->body);

            PSVECScale(&v, &v, 0.9f);
            fn_1_13A04(&self->body, &v);
        }
    }
    if (self->groundAttr & 0x80) {
        if (!self->splashed) {
            fn_1_15B80(lbl_1_data_4E4[self->side]);
            self->splashed = 1;
        }
    } else {
        self->splashed = 0;
    }
    fn_1_1365C(&self->body);
}

#pragma cplusplus reset

/* Racer update: read the controller, run the state, step the physics and place the models. */
#pragma cplusplus on
void fn_1_F9FC(M751RACER *self)
{
    if (self->stopped == 1) {
        return;
    }
    ColMapActorPosGet(&self->pos, self->side);
    self->pos.y -= 100.0f;
    {
        M751PAD *pad = M751_RacerPad(self);

        fn_1_0(pad);
    }
    if (__ptmf_test(&self->state)) {
        M751_PMF_CALL(self, self->state);
    }
    if (self->nearGoal == 1 && self->pos.z > -400.0f) {
        self->pos.z = -400.0f;
    }
    M751_RacerPhysics(self);
    *(M751CVec *)&self->pos = fn_1_13950(&self->body);
    self->pos.y += 100.0f;
    ColMapActorPosSet(&self->pos, self->side);
    fn_1_F23C(self, &self->pos, &self->rot);
    self->groundAttr = 0;
    {
        M751PROG *spots = M751_ProgGet();

        fn_1_1458C(spots, self->side, &self->pos);
    }
    if (self->stopped == 1) {
        return;
    }
    if (self->paddle[0] <= 0.0f && self->paddle[1] <= 0.0f) {
        self->rowVol -= 2.1166666f;
        if (self->rowVol < 0.0f) {
            self->rowVol = 0.0f;
        }
    } else {
        self->rowVol = 127.0f;
    }
    HuAudFXVolSet(self->rowSe, (s16)(s32)self->rowVol);
}
#pragma cplusplus reset

/* State 0: ready. */
void fn_1_FDBC(M751RACER *thisP)
{
    thisP->ready = 1;
}

/* State 1 (intro): glide in from z 1000 to -50 with the paddles turning; rumble on arrival. */
void fn_1_FDC8(M751RACER *thisP)
{
    f32 t;
    s32 i;

    fn_1_F7C4(thisP, 0.0f, 0.0f);
    thisP->pos.z -= 10.0 / 3.0;
    t = (thisP->pos.z - 100.0f) / 100.0f;
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    {
        s16 mdl;

        {
            M751MODELREC *b = thisP->boat;
            s16 m0 = (s32)b->model; // MATCH HACK
            s16 m1 = m0;

            mdl = m1;
        }
        for (i = 0; i < 2; i++) {
            HSF_OBJECT *obj = Hu3DModelObjPtrGet(mdl, lbl_1_data_594[i]);
            f32 spin = 1.0 / 60.0 * (4.0f * (360.0f * t));

            if (i == 0) {
                obj->mesh.base.rot.z += spin;
                if (obj->mesh.base.rot.z > 360.0f) {
                    obj->mesh.base.rot.z -= 360.0f;
                }
            } else {
                obj->mesh.base.rot.z -= spin;
                if (obj->mesh.base.rot.z < 0.0f) {
                    obj->mesh.base.rot.z += 360.0f;
                }
            }
            thisP->paddle[i] = t;
        }
    }
    if (!(thisP->pos.z > -50.0f)) {
        thisP->pos.z = -50.0f;
        if (thisP->landed != 1) {
            omVibrate(thisP->player, 20, 7, 3);
            thisP->landed = 1;
        }
    }
}

/* State 2: idle, rowing motion slows down. */
void fn_1_1007C(M751RACER *thisP)
{
    fn_1_F7C4(thisP, 0.0f, 0.0f);
}

/* State 3 (race): paddle strength from the triggers, camera behind the boat, goal check. */
void fn_1_10128(M751RACER *thisP)
{
    M751CAMRIG *rig;
    M751PAD *a = thisP->pad;
    M751PAD *pad = a;
    Vec stick;
    Vec eye;
    Vec target;
    u32 volatile btn;
    f32 volatile mag;
    f32 d;
    f32 ad;

    stick.x = 0.0f;
    stick.y = 0.0f;
    stick.z = 0.0f;
    stick.x = pad->in.stickX;
    stick.z = -pad->in.stickY;
    btn = pad->in.btnDown;
    mag = pad->in.stickMag;
    thisP->paddle[0] = pad->in.trigL;
    thisP->paddle[1] = pad->in.trigR;
    target = thisP->pos;
    target.z -= 400.0f;
    PSVECAdd(&target, &lbl_1_rodata_8A4, &eye);
    {
        {
            M751CAMRIG *r0 = lbl_1_bss_18;
            M751CAMRIG *r1 = r0;

            rig = r1;
        }

        fn_1_B660(rig, thisP->side, &eye, &target);
    }
    fn_1_104B4(thisP);
    d = -pad->in.trigL;
    d += pad->in.trigR;
    ad = fabs(d);
    fn_1_F7C4(thisP, d, ad);
    if (thisP->nearGoal != 1 && thisP->pos.z <= -400.0f) {
        thisP->nearGoal = 1;
    }
}

/* State 4 (stopped): camera keeps following; from the side once at the goal. */
void fn_1_1035C(M751RACER *thisP)
{
    Vec eye;
    Vec target;

    fn_1_F7C4(thisP, 0.0f, 0.0f);
    target = thisP->pos;
    if (thisP->goal == 1) {
        PSVECAdd(&target, &lbl_1_rodata_8B4, &eye);
    } else {
        target.z -= 400.0f;
        PSVECAdd(&target, &lbl_1_rodata_8C0, &eye);
    }
    {
        M751CAMRIG *rig;

        {
            M751CAMRIG *r0 = lbl_1_bss_18;
            M751CAMRIG *r1 = r0;

            rig = r1;
        }

        fn_1_B660(rig, thisP->side, &eye, &target);
    }
}

void fn_1_104B0(void)
{
}

/* Goal check: past z -20000 the racer records its time, stops the race timer and goes idle. */
void fn_1_104B4(M751RACER *thisP)
{
    if (!(thisP->pos.z > -20000.0f)) {
        thisP->goal = 1;
        {
            struct M751RaceTimer_s *a = lbl_1_bss_24;
            struct M751RaceTimer_s *b = a;
            struct M751RaceTimer_s *t = b;

            thisP->time = fn_1_13DF4(t);
            fn_1_13D3C(t);
        }
        omVibrate(thisP->player, 20, 20, 0);
        fn_1_106B4(thisP, M751_MOT_GOAL, 0, 8.0f);
        fn_1_F8B4(thisP, 2);
    }
}

/* Play a char motion unless it is already playing. */
void fn_1_106B4(M751RACER *thisP, u32 mot, u8 loop, f32 blend)
{
    if (thisP->mot != mot) {
        fn_1_27C4C((M751MODELREC *)&thisP->ch, M751_MOTATTR_PAUSE);
        fn_1_1C7DC(&thisP->ch, mot, blend, 0.0f, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

#pragma dont_inline on
/* Event 0 (setup): start the paddle wakes and the intro glide. */
void fn_1_10754(M751RACER *thisP)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fn_1_18E0(thisP->wake[i], &thisP->pos);
    }
    if (!lbl_1_bss_6C) {
        lbl_1_data_54C[0] = lbl_1_data_504;
        lbl_1_data_54C[1] = lbl_1_data_510;
        lbl_1_data_54C[2] = lbl_1_data_51C;
        lbl_1_data_54C[3] = lbl_1_data_528;
        lbl_1_data_54C[4] = lbl_1_data_534;
        lbl_1_data_54C[5] = lbl_1_data_540;
        lbl_1_bss_6C = 1;
    }
    thisP->state = lbl_1_data_54C[1];
    thisP->stateNo = 1;
}
#pragma dont_inline reset

/* Event 2 (go): rowing allowed. */
void fn_1_108EC(M751RACER *thisP)
{
    thisP->canRow = 1;
    fn_1_F8B4(thisP, 3);
}

/* Event 3 (race over): rowing stops. */
void fn_1_10A38(M751RACER *thisP)
{
    thisP->canRow = 0;
    fn_1_F8B4(thisP, 4);
}

/* Event 4 (goal view): char on the podium spot of its side facing camera 0, boat parked, effects moved to
 * camera 1, physics off. */
void fn_1_10B84(M751RACER *thisP, M751EVENT *ev)
{
    M751VECPAIR chrPos;
    M751VECPAIR boatPos;
    Vec boatRot;
    Mtx ry;
    Vec sp;
    f32 yaw;
    s32 volatile win;
    s32 i;
    s32 j;

    chrPos = lbl_1_rodata_8D0;
    boatPos = lbl_1_rodata_8E8;
    boatRot = lbl_1_rodata_900;
    win = *(s32 *)ev->value;
    {
        M751CAMRIG *rig;
        M751CAMRIG *r0 = lbl_1_bss_18;
        M751CAMRIG *r1 = r0;

        rig = r1;
        yaw = fn_1_B6B0(rig, 0, &chrPos.v[thisP->side]);
    }
    PSMTXIdentity(thisP->mtx);
    PSMTXRotRad(ry, 'y', 0.017453292f * yaw);
    PSMTXConcat(ry, thisP->mtx, thisP->mtx);
    fn_1_27FE0((M751MODELREC *)&thisP->ch, 7);
    fn_1_27D6C((M751MODELREC *)&thisP->ch, &chrPos.v[thisP->side]);
    fn_1_281CC((M751MODELREC *)&thisP->ch, thisP->mtx);
    PSMTXIdentity(thisP->mtx);
    {
        Vec *p = &boatPos.v[thisP->side];

        thisP->pos.x = p->x;
        thisP->pos.y = p->y;
        thisP->pos.z = p->z;
    }
    thisP->rot.x = boatRot.x;
    thisP->rot.y = boatRot.y;
    thisP->rot.z = boatRot.z;
    fn_1_27D6C(thisP->boat, &thisP->pos);
    fn_1_281CC(thisP->boat, thisP->mtx);
    sp = thisP->pos;
    sp.y -= 200.0f;
    fn_1_4BD4(thisP->shadow, &sp);
    fn_1_28018((M751MODELREC *)&thisP->ch, 1);
    fn_1_28018(thisP->boat, 1);
    fn_1_4BF0(thisP->shadow, 1);
    for (i = 0; i < 8; i++) {
        fn_1_31E4(thisP->ripple[i], 1);
    }
    for (j = 0; j < 2; j++) {
        fn_1_1AE8(thisP->wake[j]);
    }
    fn_1_106B4(thisP, M751_MOT_STAND, 1, 0.0f);
    thisP->stopped = 1;
    fn_1_4BD4(thisP->goalShadow, &chrPos.v[thisP->side]);
    fn_1_4BF0(thisP->goalShadow, 1);
    fn_1_4C2C(thisP->goalShadow, 1);
    thisP->paddle[0] = 0.0f;
    thisP->paddle[1] = 0.0f;
    fn_1_15BA8(thisP->rowSe);
    fn_1_F8B4(thisP, 5);
}

/* Event 5 (result): win motion and GameShell_WinnerAdd for the winning side, lose motion otherwise
 * (also on a draw, winner -1). */
void fn_1_10FFC(M751RACER *thisP, M751EVENT *ev)
{
    s32 win = *(s32 *)ev->value;

    if (win == -1) {
        fn_1_106B4(thisP, M751_MOT_LOSE, 0, 8.0f);
    } else if (win == thisP->side) {
        fn_1_106B4(thisP, M751_MOT_WIN, 0, 8.0f);
        GameShell_WinnerAdd(thisP->player);
    } else {
        fn_1_106B4(thisP, M751_MOT_LOSE, 0, 8.0f);
    }
}

void fn_1_1116C(M751RACER *thisP, Mtx m)
{
    PSMTXCopy(thisP->mtx, m);
}

/* Rigid body dtor. */
M751BODY *fn_1_111A0(M751BODY *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_5AC;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
M751CTRLHOLDER *fn_1_111F8(M751CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        M751CTRL *c = self->ctrl;

        if (c != 0) {
            c = (M751CTRL *)((M751V0 *)c)->Dtor(1);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

#pragma dont_inline on
/* Create a functor (vtable lbl_1_data_5B8) from the bound member function and register it under key. */
void fn_1_11274(M751LISTENER *reg, M751BOUND *src, s32 key)
{
    M751FUNCTOR *o = OpNew(sizeof(M751FUNCTOR));

    if (o != 0) {
        M751FUNCTOR *a = o;
        M751FUNCTOR *b;

        a->vtbl = &lbl_1_data_94;
        a->vtbl = lbl_1_data_5B8;
        *(M751DELEGATE *)&a->bound.mfn = *(M751DELEGATE *)&src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_22C78(reg, o, key);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor dtor (vtable lbl_1_data_5B8, base data_94). */
M751VTBLOBJ *fn_1_11324(M751VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_5B8;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor call: obj->*mfn(arg) with the bound object at +0x10. */
void fn_1_11390(register void *this0, register s32 a1)
{
    register void *thisP = this0;
    s32 arg = a1;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, thisP, 0x4
        bl __ptmf_scall
        nop
    }
}
#pragma dont_inline reset

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_113DC(void)
{
    lbl_1_bss_60 = SecToFrames(2);
    lbl_1_bss_64 = (s32)SecToFramesF(3.5);
    lbl_1_bss_68 = (s32)SecToFramesF(3.5);
}

/* Yaw in degrees of a direction (atan2(x, z)). */
f32 fn_1_1145C(Vec *v)
{
    return 180.0 * atan2(v->x, v->z) / 3.141592653589793;
}

/* Turn angle a towards b by t (degrees, shortest way), result in [0, 360). */
f32 fn_1_114B4(f32 a, f32 b, f32 t)
{
    f32 diff;
    f32 res;

    diff = fmod(b - a, 360.0);
    if (diff < 0.0f) {
        diff += 360.0f;
    }
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    res = fmod(a + t * diff, 360.0);
    if (res < 0.0f) {
        res += 360.0f;
    }
    return res;
}

/* Leaping fish constructor (model copied from src, motions 0x810011/0x810012, random start frame). */
M751FISH *fn_1_115B8(M751FISH *thisP, M751MODELREC *src, s32 side, s32 kind, Vec *pos, Vec *rot)
{
    fn_1_23774(thisP, 4);
    fn_1_29464(&thisP->mdl, src);
    thisP->obj.vtbl = lbl_1_data_634;
    thisP->pos = *pos;
    thisP->rot = *rot;
    thisP->mot = -1;
    thisP->side = side;
    thisP->bobDir = 0;
    thisP->splashed = 0;
    thisP->jumpT = 0.0f;
    thisP->phase = 0;
    thisP->vy = 0.0f;
    fn_1_22AA4(&thisP->listener, 0);
    M751_LISTEN(&thisP->listener, lbl_1_data_5C8, thisP, 0, fn_1_12624);
    M751_LISTEN(&thisP->listener, lbl_1_data_5D4, thisP, 2, fn_1_12624);
    M751_LISTEN(&thisP->listener, lbl_1_data_5E0, thisP, 4, fn_1_12624);
    fn_1_27C84(&thisP->mdl.rec, M751_ATTR_DISPOFF);
    fn_1_27C4C(&thisP->mdl.rec, 0x4000);
    fn_1_27FE0(&thisP->mdl.rec, 2);
    fn_1_27D6C(&thisP->mdl.rec, &thisP->pos);
    fn_1_27DFC(&thisP->mdl.rec, &thisP->rot);
    fn_1_28018(&thisP->mdl.rec, lbl_1_rodata_920[side]);
    fn_1_295F8(&thisP->mdl, lbl_1_rodata_928, 2);
    fn_1_11A40(thisP, lbl_1_rodata_928[kind], 1);
    fn_1_28B00(&thisP->mdl.rec, fn_1_2C91C(30.0f));
    thisP->t = 0.0f;
    thisP->wait = 2.0f + fn_1_2C91C(4.0f);
    thisP->bobVel = 0.0f;
    thisP->goalRot.x = 0.0f;
    thisP->goalRot.y = 0.0f;
    thisP->goalRot.z = 0.0f;
    thisP->goalRot.y = rot->y;
    thisP->shadowDrop = 200.0f;
    {
        M751SHADOW *o = OpNew(0x28);

        if (o != 0) {
            o = fn_1_4A3C(o, lbl_1_rodata_920[side], 60.000004f, 0);
        }
        thisP->shadow = o;
    }
    {
        M751FX *o = OpNew(0x20);

        if (o != 0) {
            o = fn_1_1B74(o);
        }
        thisP->splash = o;
    }
    thisP->airTime = 0.0f;
    M751_SET_CB(thisP->state, lbl_1_data_5EC);
    return thisP;
}

/* Play a motion unless it is already playing. */
void fn_1_11A40(M751FISH *thisP, u32 mot, u8 loop)
{
    if (thisP->mot != mot) {
        fn_1_297B0(&thisP->mdl, mot, 8.0f, 0.0f, !loop ? 0 : 0x40000001);
        thisP->mot = mot;
    }
}

/* Leaping fish dtor. */
M751FISH *fn_1_11AD4(M751FISH *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = lbl_1_data_634;
        fn_1_22B38(&thisP->listener, -1);
        fn_1_294D0(&thisP->mdl, 0);
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Leaping fish update: state, then model 150 below pos and the shadow shadowDrop below. */
#pragma cplusplus on
void fn_1_11B50(M751FISH *self)
{
    Vec v;

    if (__ptmf_test(&self->state)) {
        M751_PMF_CALL(self, self->state);
    }
    M751_VecSet(&v, self->pos.x, self->pos.y - 150.0f, self->pos.z);
    fn_1_27D6C(&self->mdl.rec, &v);
    M751_VecSet(&v, self->pos.x, self->pos.y - self->shadowDrop, self->pos.z);
    fn_1_4BD4(self->shadow, &v);
    fn_1_27DFC(&self->mdl.rec, &self->rot);
}
#pragma cplusplus reset

void fn_1_11C7C(void)
{
}

#pragma dont_inline on
/* Intro jump: wait 0.2 s, leap out of the water (splash after 1.2 s in the air), then keep swimming. */
void fn_1_11C80(M751FISH *thisP)
{
    switch (thisP->phase) {
        case 0:
            thisP->jumpT += 1.0 / 60.0;
            if (thisP->jumpT < 0.2f) {
                break;
            }
            thisP->vy = 10.0f;
            thisP->goalRot.x = 0.0f;
            thisP->phase++;
        case 1: {
            f32 dy = thisP->vy;

            thisP->vy -= 0.27240694f;
            dy = 0.5f * (thisP->vy + dy);
            thisP->pos.y += dy;
            thisP->pos.x += 10.0 / 3.0;
            thisP->pos.z += 10.0 / 3.0;
            if (thisP->vy > 0.0f) {
                thisP->goalRot.x = -30.0f;
            } else {
                thisP->goalRot.x = 30.0f;
            }
            if (!thisP->splashed && thisP->airTime > 1.2f) {
                fn_1_2144(thisP->splash, &thisP->pos, 1.0f);
                thisP->splashed = 1;
            }
            thisP->airTime += 1.0 / 60.0;
            if (thisP->pos.y > lbl_1_rodata_970[1]) {
                break;
            }
            thisP->splashed = 0;
            thisP->vy = 0.0f;
            thisP->goalRot.x = 0.0f;
            thisP->goalRot.y = 0.0f;
            thisP->goalRot.z = 0.0f;
            thisP->phase++;
        }
        case 2:
            thisP->pos.z += 10.0 / 3.0;
            break;
    }
    thisP->rot.x = thisP->rot.x + 0.1f * (thisP->goalRot.x - thisP->rot.x);
    thisP->rot.y = thisP->rot.y + 0.1f * (thisP->goalRot.y - thisP->rot.y);
    thisP->shadowDrop = 200.0f + (thisP->pos.y - lbl_1_rodata_970[1]);
}
#pragma dont_inline reset

/* State assignment with the member pointer passed by value. */
static void M751_StateSet(M751DELEGATE *dst, M751DELEGATE src)
{
    *dst = src;
}

/* Swim state: follow the course line; 1000 past the camera eye go to respawn. */
void fn_1_11F54(M751FISH *thisP)
{
    M751CAMRIG *rig;
    M751PATH *path;

    {
        M751CAMRIG *a = lbl_1_bss_18;
        M751CAMRIG *b = a;

        rig = b;
    }
    {
        Vec eye = fn_1_B638(rig, thisP->side);
        Vec prev;
        Vec next;
        Vec d;
        Vec diff;

        {
            M751PATH *a = lbl_1_bss_4;
            M751PATH *b = a;

            path = b;
        }
        fn_1_CC50(path, &thisP->pos, &prev, &next);
        PSVECSubtract(&prev, &thisP->pos, &d);
        PSVECNormalize(&d, &d);
        thisP->rot.y = fn_1_114B4(thisP->rot.y, fn_1_1145C(&d), 0.1f);
        PSVECScale(&d, &d, 6.6666665f);
        PSVECAdd(&thisP->pos, &d, &thisP->pos);
        PSVECSubtract(&thisP->pos, &eye, &diff);
        if (!(diff.z < 1000.0f)) {
            M751_StateSet(&thisP->state, lbl_1_data_5F8);
        }
    }
}

/* Respawn state: put the fish on the course line 3000 ahead of the camera and swim again. */
void fn_1_121C4(M751FISH *thisP)
{
    M751CAMRIG *rig;
    M751PATH *path;

    thisP->t += 1.0 / 60.0;
    if (thisP->wait < thisP->t) {
        return;
    }
    {
        M751CAMRIG *a = lbl_1_bss_18;
        M751CAMRIG *b = a;

        rig = b;
    }
    {
        Vec eye = fn_1_B638(rig, thisP->side);
        Vec prev;
        Vec next;

        eye.z -= 3000.0f;
        {
            M751PATH *a = lbl_1_bss_4;
            M751PATH *b = a;

            path = b;
        }
        fn_1_CC50(path, &eye, &prev, &next);
        thisP->pos.x = next.x;
        thisP->pos.y = next.y;
        thisP->pos.z = next.z;
    }
    if (thisP->pos.z < -20000.0f) {
        thisP->pos.x = -800.0f;
    }
    thisP->t = 0.0f;
    thisP->wait = 2.0f + fn_1_2C91C(4.0f);
    M751_StateSet(&thisP->state, lbl_1_data_604);
}

/* Goal view state: bob back and forth around the base spot. */
void fn_1_12348(M751FISH *thisP)
{
    if (thisP->bobDir == 0) {
        thisP->bobVel += 0.05f * lbl_1_rodata_9C4[thisP->side];
        thisP->pos.z += thisP->bobVel;
        if (thisP->pos.z > 100.0f + thisP->base.z) {
            thisP->pos.z = 100.0f + thisP->base.z;
            thisP->bobVel = 0.0f;
            thisP->bobDir = 1;
        }
    } else {
        thisP->pos.z += -lbl_1_rodata_9C4[thisP->side];
        if (thisP->pos.z < thisP->base.z) {
            thisP->pos.z = thisP->base.z;
            thisP->bobDir = 0;
        }
    }
}

/* Event 0 (setup): jump. */
void fn_1_12438(M751FISH *thisP)
{
    M751_SET_CB(thisP->state, lbl_1_data_610);
}

/* Event 2 (go): swim. */
void fn_1_1247C(M751FISH *thisP)
{
    thisP->shadowDrop = 200.0f;
    M751_SET_CB(thisP->state, lbl_1_data_61C);
}

/* Event 4 (goal view): move to the spot of its side on camera 1 and bob there. */
void fn_1_124D0(M751FISH *thisP)
{
    M751VECPAIR spots;

    spots = lbl_1_rodata_9D4;
    {
        Vec *p = &spots.v[thisP->side];

        thisP->pos.x = p->x;
        thisP->pos.y = p->y;
        thisP->pos.z = p->z;
    }
    thisP->base.x = thisP->pos.x;
    thisP->base.y = thisP->pos.y;
    thisP->base.z = thisP->pos.z;
    thisP->rot.y = 0.0f;
    fn_1_28018(&thisP->mdl.rec, 1);
    fn_1_4BF0(thisP->shadow, 1);
    fn_1_11A40(thisP, 0x810012, 1);
    M751_SET_CB(thisP->state, lbl_1_data_628);
}

#pragma dont_inline on
/* Create a functor (vtable lbl_1_data_644) from the bound member function and register it under key. */
void fn_1_12624(M751LISTENER *reg, M751BOUND *src, s32 key)
{
    M751FUNCTOR *o = OpNew(sizeof(M751FUNCTOR));

    if (o != 0) {
        M751FUNCTOR *a = o;
        M751FUNCTOR *b;

        a->vtbl = &lbl_1_data_94;
        a->vtbl = lbl_1_data_644;
        *(M751DELEGATE *)&a->bound.mfn = *(M751DELEGATE *)&src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_22C78(reg, o, key);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor dtor (vtable lbl_1_data_644, base data_94). */
M751VTBLOBJ *fn_1_126D4(M751VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_644;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor call: obj->*mfn(arg) with the bound object at +0x10. */
void fn_1_12740(register void *this0, register s32 a1)
{
    register void *thisP = this0;
    s32 arg = a1;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, thisP, 0x4
        bl __ptmf_scall
        nop
    }
}
#pragma dont_inline reset

/* Identity Mtx44. */
void fn_1_1278C(Mtx44 m)
{
    m[0][0] = 1.0f;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 1.0f;
    m[1][2] = 0.0f;
    m[1][3] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = 1.0f;
    m[2][3] = 0.0f;
    m[3][0] = 0.0f;
    m[3][1] = 0.0f;
    m[3][2] = 0.0f;
    m[3][3] = 1.0f;
}

/* Rigid body default constructor: unit box of mass 1. */
M751BODY *fn_1_12890(M751BODY *thisP)
{
    thisP->vtbl = lbl_1_data_5AC;
    fn_1_12970(thisP);
    fn_1_12E98(thisP, 1.0f, 1.0f, 1.0f, 1.0f);
    return thisP;
}

/* Rigid body constructor. */
M751BODY *fn_1_12908(M751BODY *thisP, f32 sx, f32 sy, f32 sz, f32 mass)
{
    thisP->vtbl = lbl_1_data_5AC;
    fn_1_12970(thisP);
    fn_1_12E98(thisP, sx, sy, sz, mass);
    return thisP;
}

/* Rigid body reset: everything zero, identity orientation and inertia. */
void fn_1_12970(M751BODY *thisP)
{
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->prevPos.x = 0.0f;
    thisP->prevPos.y = 0.0f;
    thisP->prevPos.z = 0.0f;
    thisP->size.x = 0.0f;
    thisP->size.y = 0.0f;
    thisP->size.z = 0.0f;
    thisP->mom.x = 0.0f;
    thisP->mom.y = 0.0f;
    thisP->mom.z = 0.0f;
    thisP->angMom.x = 0.0f;
    thisP->angMom.y = 0.0f;
    thisP->angMom.z = 0.0f;
    thisP->vel.x = 0.0f;
    thisP->vel.y = 0.0f;
    thisP->vel.z = 0.0f;
    thisP->angVel.x = 0.0f;
    thisP->angVel.y = 0.0f;
    thisP->angVel.z = 0.0f;
    thisP->force.x = 0.0f;
    thisP->force.y = 0.0f;
    thisP->force.z = 0.0f;
    thisP->torque.x = 0.0f;
    thisP->torque.y = 0.0f;
    thisP->torque.z = 0.0f;
    thisP->q.x = 0.0f;
    thisP->q.y = 0.0f;
    thisP->q.z = 0.0f;
    PSMTXIdentity(thisP->rot);
    PSMTXIdentity(thisP->prevRot);
    thisP->inertia[0][0] = 1.0f;
    thisP->inertia[0][1] = 0.0f;
    thisP->inertia[0][2] = 0.0f;
    thisP->inertia[0][3] = 0.0f;
    thisP->inertia[1][0] = 0.0f;
    thisP->inertia[1][1] = 1.0f;
    thisP->inertia[1][2] = 0.0f;
    thisP->inertia[1][3] = 0.0f;
    thisP->inertia[2][0] = 0.0f;
    thisP->inertia[2][1] = 0.0f;
    thisP->inertia[2][2] = 1.0f;
    thisP->inertia[2][3] = 0.0f;
    thisP->inertia[3][0] = 0.0f;
    thisP->inertia[3][1] = 0.0f;
    thisP->inertia[3][2] = 0.0f;
    thisP->inertia[3][3] = 1.0f;
    thisP->invInertia[0][0] = 1.0f;
    thisP->invInertia[0][1] = 0.0f;
    thisP->invInertia[0][2] = 0.0f;
    thisP->invInertia[0][3] = 0.0f;
    thisP->invInertia[1][0] = 0.0f;
    thisP->invInertia[1][1] = 1.0f;
    thisP->invInertia[1][2] = 0.0f;
    thisP->invInertia[1][3] = 0.0f;
    thisP->invInertia[2][0] = 0.0f;
    thisP->invInertia[2][1] = 0.0f;
    thisP->invInertia[2][2] = 1.0f;
    thisP->invInertia[2][3] = 0.0f;
    thisP->invInertia[3][0] = 0.0f;
    thisP->invInertia[3][1] = 0.0f;
    thisP->invInertia[3][2] = 0.0f;
    thisP->invInertia[3][3] = 1.0f;
    thisP->invInertiaW[0][0] = 1.0f;
    thisP->invInertiaW[0][1] = 0.0f;
    thisP->invInertiaW[0][2] = 0.0f;
    thisP->invInertiaW[0][3] = 0.0f;
    thisP->invInertiaW[1][0] = 0.0f;
    thisP->invInertiaW[1][1] = 1.0f;
    thisP->invInertiaW[1][2] = 0.0f;
    thisP->invInertiaW[1][3] = 0.0f;
    thisP->invInertiaW[2][0] = 0.0f;
    thisP->invInertiaW[2][1] = 0.0f;
    thisP->invInertiaW[2][2] = 1.0f;
    thisP->invInertiaW[2][3] = 0.0f;
    thisP->invInertiaW[3][0] = 0.0f;
    thisP->invInertiaW[3][1] = 0.0f;
    thisP->invInertiaW[3][2] = 0.0f;
    thisP->invInertiaW[3][3] = 1.0f;
    thisP->mass = 0.0f;
}

/* Rigid body setup: box inertia of a sx * sy * sz box of the given mass. */
void fn_1_12E98(M751BODY *thisP, f32 sx, f32 sy, f32 sz, f32 mass)
{
    fn_1_12970(thisP);
    thisP->q.w = 1.0f;
    PSMTXIdentity(thisP->rot);
    PSMTXIdentity(thisP->prevRot);
    thisP->size.x = sx;
    thisP->size.y = sy;
    thisP->size.z = sz;
    thisP->mass = mass;
    thisP->inertia[0][0] = mass * (sy * sy + sz * sz) / 12.0f;
    thisP->inertia[1][1] = mass * (sx * sx + sz * sz) / 12.0f;
    thisP->inertia[2][2] = mass * (sx * sx + sy * sy) / 12.0f;
    thisP->inertia[3][3] = 1.0f;
    thisP->invInertia[0][0] = 1.0f / thisP->inertia[0][0];
    thisP->invInertia[1][1] = 1.0f / thisP->inertia[1][1];
    thisP->invInertia[2][2] = 1.0f / thisP->inertia[2][2];
    thisP->invInertia[3][3] = 1.0f;
    thisP->mass = mass;
}

/* Start of a step: clear force and torque, update the world inverse inertia. */
void fn_1_13020(M751BODY *thisP)
{
    Mtx rt;

    thisP->force.x = 0.0f;
    thisP->force.y = 0.0f;
    thisP->force.z = 0.0f;
    thisP->torque.x = 0.0f;
    thisP->torque.y = 0.0f;
    thisP->torque.z = 0.0f;
    PSMTXTranspose(thisP->rot, rt);
    PSMTXConcat(*(Mtx *)thisP->invInertia, rt, rt);
    PSMTXConcat(thisP->rot, rt, *(Mtx *)thisP->invInertiaW);
}

/* The vector class's operator*=(scalar). */
static void M751_VecScaleBy(Vec *v, f32 s)
{
    PSVECScale(v, v, s);
}

/* Apply force f at point p: the part along the arm moves the body, the rest turns it. */
void fn_1_130D4(M751BODY *thisP, Vec *p, Vec *f)
{
    Vec fl;
    Vec t;
    Vec r;
    Vec ft;
    f32 d;
    f32 k;

    PSVECSubtract(&thisP->pos, p, &r);
    d = PSVECDotProduct(&r, &r);
    if (d < 0.00001f) {
        PSVECAdd(&thisP->force, f, &thisP->force);
    } else {
        k = PSVECDotProduct(f, &r) / d;
        PSVECScale(&r, &fl, k);
        PSVECAdd(&thisP->force, &fl, &thisP->force);
        PSVECSubtract(f, &fl, &ft);
        PSVECCrossProduct(&ft, &r, &t);
        M751_VecScaleBy(&t, 1.0f / d);
        PSVECAdd(&thisP->torque, &t, &thisP->torque);
    }
}

/* Integrate momenta by dt and derive the velocities. */
void fn_1_131F0(M751BODY *thisP, f32 dt)
{
    Vec d;
    f32 inv;

    PSVECScale(&thisP->force, &d, dt);
    PSVECAdd(&thisP->mom, &d, &thisP->mom);
    PSVECScale(&thisP->torque, &d, dt);
    PSVECAdd(&thisP->angMom, &d, &thisP->angMom);
    inv = 1.0f / thisP->mass;
    PSVECScale(&thisP->mom, &thisP->vel, inv);
    fn_800A7A8C(thisP->invInertiaW, &thisP->angMom, &thisP->angVel);
}

/* Linear damping force. */
void fn_1_132B0(M751BODY *thisP)
{
    Vec d;
    f32 k = lbl_1_data_658;

    PSVECScale(&thisP->vel, &d, k);
    PSVECSubtract(&thisP->force, &d, &thisP->force);
}

void fn_1_13314(M751BODY *thisP, Mtx m)
{
    PSMTXCopy(thisP->rot, m);
}

void fn_1_13348(M751BODY *thisP, Mtx m)
{
    PSMTXCopy(thisP->prevRot, m);
}

/* Momenta from the accumulated force and torque, then the linear velocity. */
static void M751_BodyVelocity(M751BODY *thisP)
{
    f32 inv = 1.0f / thisP->mass;

    PSVECScale(&thisP->mom, &thisP->vel, inv);
}

static void M751_BodyMomenta(M751BODY *thisP, f32 dt)
{
    Vec d;

    PSVECScale(&thisP->force, &d, dt);
    PSVECAdd(&thisP->mom, &d, &thisP->mom);
    PSVECScale(&thisP->torque, &d, dt);
    PSVECAdd(&thisP->angMom, &d, &thisP->angMom);
    M751_BodyVelocity(thisP);
}

/* Integrate by dt: momenta, velocities, position and orientation (quaternion). */
void fn_1_1337C(M751BODY *thisP, f32 dt)
{
    Vec w;
    Quaternion dq;
    Vec dp;

    M751_BodyMomenta(thisP, dt);
    fn_800A7A8C(thisP->invInertiaW, &thisP->angMom, &thisP->angVel);
    thisP->prevPos.x = thisP->pos.x;
    thisP->prevPos.y = thisP->pos.y;
    thisP->prevPos.z = thisP->pos.z;
    PSMTXCopy(thisP->rot, thisP->prevRot);
    PSVECScale(&thisP->vel, &dp, dt);
    PSVECAdd(&thisP->pos, &dp, &thisP->pos);
    PSVECScale(&thisP->angVel, &w, 0.5f * dt);
    dq.x = w.x;
    dq.y = w.y;
    dq.z = w.z;
    dq.w = 1.0f;
    PSQUATMultiply(&dq, &thisP->q, &thisP->q);
    fn_800A7FB0(&thisP->q, &thisP->q);
    PSMTXQuat(thisP->rot, &thisP->q);
}

/* Gravity at the center of mass. */
void fn_1_134EC(M751BODY *thisP)
{
    f64 g = -lbl_1_data_65C * thisP->mass;
    Vec f;

    f.x = 0.0f;
    f.y = g;
    f.z = 0.0f;
    fn_1_130D4(thisP, &thisP->pos, &f);
}

/* One frame: gravity, damping and integration by 1. */
void fn_1_1365C(M751BODY *thisP)
{
    fn_1_134EC(thisP);
    fn_1_132B0(thisP);
    fn_1_1337C(thisP, 1.0f);
}

M751CVec fn_1_13950(M751BODY *thisP)
{
    return *(M751CVec *)&thisP->pos;
}

Vec fn_1_1396C(M751BODY *thisP)
{
    return thisP->prevPos;
}

/* Teleport: set position and previous position. */
void fn_1_13988(M751BODY *thisP, Vec *pos)
{
    thisP->prevPos.x = pos->x;
    thisP->prevPos.y = pos->y;
    thisP->prevPos.z = pos->z;
    {
        Vec *c;

        {
            Vec *a = &thisP->prevPos;
            Vec *b = a;

            c = b;
        }

        thisP->pos.x = c->x;
        thisP->pos.y = c->y;
        thisP->pos.z = c->z;
    }
}

Vec fn_1_139E8(M751BODY *thisP)
{
    return thisP->vel;
}

void fn_1_13A04(M751BODY *thisP, Vec *v)
{
    thisP->vel.x = v->x;
    thisP->vel.y = v->y;
    thisP->vel.z = v->z;
}

Vec fn_1_13A20(M751BODY *thisP)
{
    return thisP->force;
}

void fn_1_13A3C(M751BODY *thisP, Vec *v)
{
    thisP->force.x = v->x;
    thisP->force.y = v->y;
    thisP->force.z = v->z;
}

Vec fn_1_13A58(M751BODY *thisP)
{
    return thisP->angVel;
}

Vec fn_1_13A74(M751BODY *thisP)
{
    return thisP->mom;
}

Vec fn_1_13A90(M751BODY *thisP)
{
    return thisP->angMom;
}

void fn_1_13AAC(M751BODY *thisP, Vec *v)
{
    thisP->mom.x = v->x;
    thisP->mom.y = v->y;
    thisP->mom.z = v->z;
}

void fn_1_13AC8(M751BODY *thisP, Vec *v)
{
    thisP->angMom.x = v->x;
    thisP->angMom.y = v->y;
    thisP->angMom.z = v->z;
}

/* Race clock constructor: 30 s countdown (hidden until 270 s) at the bottom center, clock with the record. */
M751RACETIMER *fn_1_13AE4(M751RACETIMER *thisP, s32 record)
{
    fn_1_23774(thisP, 0);
    {
        M751MGTIMER *t = &thisP->timeout;

        if (t != 0) {
            t = (M751MGTIMER *)((u8 *)t - 0x10);
        }
        lbl_1_bss_24 = t;
    }
    thisP->obj.vtbl = lbl_1_data_6B8;
    fn_1_2DB88(&thisP->timeout, 0);
    thisP->record = record;
    fn_1_13C34(thisP);
    fn_1_2DC74(&thisP->timeout, SecToFrames(30), 0, 0);
    fn_1_2DD2C(&thisP->timeout, 2, 1);
    thisP->timeoutOn = 0;
    return thisP;
}

/* Race clock dtor. */
M751RACETIMER *fn_1_13BA0(M751RACETIMER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = lbl_1_data_6B8;
        MgTimerKill(thisP->clock);
        fn_1_2DC20(&thisP->timeout, -1);
        if (&thisP->timeout != 0) {
            lbl_1_bss_24 = NULL;
        }
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Count-up clock (max 18000 frames) showing the record. */
void fn_1_13C34(M751RACETIMER *thisP)
{
    thisP->clock = MgTimerCreate(1);
    MgTimerParamSet(thisP->clock, 0, 18000, thisP->record);
    MgTimerRecordDispOn(thisP->clock);
}

/* Start the 30 s countdown (once). */
void fn_1_13C84(M751RACETIMER *thisP)
{
    if (thisP->timeoutOn != 1) {
        fn_1_2DE1C(&thisP->timeout, 1);
        thisP->timeoutOn = 1;
    }
}

/* Stop the countdown if it runs. */
void fn_1_13CCC(M751RACETIMER *thisP)
{
    if (thisP->timeoutOn) {
        fn_1_2DED0(&thisP->timeout);
    }
}

/* Start the clock. */
void fn_1_13D08(M751RACETIMER *thisP)
{
    MgTimerModeOnSet(thisP->clock, 0);
}

/* Stop the clock. */
void fn_1_13D3C(M751RACETIMER *thisP)
{
    MgTimerModeOffSet(thisP->clock);
}

/* Freeze the clock. */
void fn_1_13D6C(M751RACETIMER *thisP)
{
    if (thisP->clock->stopF == 0) {
        thisP->clock->stopF = 1;
        thisP->clock->mode = 1;
    }
}

/* Time up: the countdown runs and has reached zero. */
u8 fn_1_13D98(M751RACETIMER *thisP)
{
    u8 done = 0;

    if (thisP->timeoutOn == 1 && fn_1_2DF68(&thisP->timeout)) {
        done = 1;
    }
    return done;
}

/* Clock value in frames. */
s32 fn_1_13DF4(M751RACETIMER *thisP)
{
    return MgTimerValueGet(thisP->clock);
}

/* Show a new record on the clock. */
void fn_1_13E24(M751RACETIMER *thisP, s32 record)
{
    MgTimerRecordSet(thisP->clock, record);
}

/* Progress HUD constructor: bar and two markers in a hidden sprite group at x 288. */
M751PROG *fn_1_13E5C(M751PROG *thisP)
{
    M751VEC3TBL pos;
    M751INT3TBL files;
    s32 i;
    s32 j;

    fn_1_23774(thisP, 0);
    {
        Vec *t = thisP->spr;

        if (t != 0) {
            t = (Vec *)((u8 *)t - 0x10);
        }
        lbl_1_bss_20 = t;
    }
    thisP->obj.vtbl = lbl_1_data_6A8;
    thisP->t = 0.0f;
    fn_1_22AA4(&thisP->listener, 0);
    M751_LISTEN(&thisP->listener, lbl_1_data_660, thisP, 0, fn_1_1470C);
    M751_LISTEN(&thisP->listener, lbl_1_data_66C, thisP, 4, fn_1_1470C);
    thisP->scale = 0.0f;
    thisP->unk44 = 0.0f;
    thisP->unk48 = 0.0f;
    pos = lbl_1_rodata_A18;
    files = lbl_1_rodata_A3C;
    thisP->grp = HuSprGrpCreate(3);
    HuSprGrpPosSet(thisP->grp, 288.0f, 0.0f);
    for (i = 0; i < 3; i++) {
        thisP->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(files.v[i], 0x10000000, 2));
        HuSprGrpMemberSet(thisP->grp, i, HuSprCreate(thisP->anim[i], 200 - i, 0));
        M751_VecSet(&thisP->spr[i], pos.v[i].x, pos.v[i].y, 0.0f);
    }
    for (j = 0; j < 3; j++) {
        HuSprAttrSet(thisP->grp, j, HUSPR_ATTR_DISPOFF);
        HuSprPosSet(thisP->grp, j, thisP->spr[j].x, thisP->spr[j].y);
        HuSprScaleSet(thisP->grp, j, thisP->scale, 1.0f);
    }
    M751_SET_CB(thisP->state, lbl_1_data_678);
    return thisP;
}

/* Progress HUD dtor. */
M751PROG *fn_1_1425C(M751PROG *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = lbl_1_data_6A8;
        fn_1_22B38(&thisP->listener, -1);
        if (thisP->spr != 0) {
            lbl_1_bss_20 = NULL;
        }
        fn_1_23850(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Progress HUD update. */
void fn_1_142E8(register M751PROG *thisP)
{
    if (__ptmf_test(&thisP->state)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x5C
            bl __ptmf_scall
            nop
        }
    }
}

void fn_1_14330(void)
{
}

/* Grow-in state: after 3 s stretch the sprites horizontally to full size. */
void fn_1_14334(M751PROG *thisP)
{
    s32 i;

    thisP->t += 1.0 / 60.0;
    if (thisP->t < 3.0f) {
        return;
    }
    thisP->scale += 0.05f;
    if (thisP->scale > 1.0f) {
        thisP->scale = 1.0f;
        M751_SET_CB(thisP->state, lbl_1_data_684);
    }
    for (i = 0; i < 3; i++) {
        HuSprScaleSet(thisP->grp, i, thisP->scale, 1.0f);
    }
}

/* Event 0 (setup): show the sprites at zero width and grow them in. */
void fn_1_14444(M751PROG *thisP)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        HuSprAttrReset(thisP->grp, i, HUSPR_ATTR_DISPOFF);
        HuSprScaleSet(thisP->grp, i, 0.0f, 1.0f);
    }
    M751_SET_CB(thisP->state, lbl_1_data_690);
}

/* Event 4 (goal view): hide the HUD. */
void fn_1_144FC(M751PROG *thisP)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        HuSprAttrSet(thisP->grp, i, HUSPR_ATTR_DISPOFF);
    }
    M751_SET_CB(thisP->state, lbl_1_data_69C);
}

/* Move the marker of a side along the bar: z 0 at y 360, the goal (z -20000) at y 120. */
void fn_1_1458C(M751PROG *thisP, s32 side, Vec *pos)
{
    s32 i = side + 1;
    f32 f = pos->z / -20000.0;

    thisP->spr[i].y = 360.0f + -240.0f * f;
    HuSprPosSet(thisP->grp, i, thisP->spr[i].x, thisP->spr[i].y);
}

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_14650(M751VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_24 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_146AC(M751VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_20 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_14708(void)
{
}

#pragma dont_inline on
/* Create a functor (vtable lbl_1_data_6C8) from the bound member function and register it under key. */
void fn_1_1470C(M751LISTENER *reg, M751BOUND *src, s32 key)
{
    M751FUNCTOR *o = OpNew(sizeof(M751FUNCTOR));

    if (o != 0) {
        M751FUNCTOR *a = o;
        M751FUNCTOR *b;

        a->vtbl = &lbl_1_data_94;
        a->vtbl = lbl_1_data_6C8;
        *(M751DELEGATE *)&a->bound.mfn = *(M751DELEGATE *)&src->mfn;
        a->bound.obj = src->obj;
        b = a;
        o = b;
    }
    fn_1_22C78(reg, o, key);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor dtor (vtable lbl_1_data_6C8, base data_94). */
M751VTBLOBJ *fn_1_147BC(M751VTBLOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_6C8;
        if (thisP != 0) {
            thisP->vtbl = &lbl_1_data_94;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Functor call: obj->*mfn(arg) with the bound object at +0x10. */
void fn_1_14828(register void *this0, register s32 a1)
{
    register void *thisP = this0;
    s32 arg = a1;
    register void *obj = *(void **)((u8 *)thisP + 0x10);

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, thisP, 0x4
        bl __ptmf_scall
        nop
    }
}
#pragma dont_inline reset

/* Player order for n players sorted by group (key = group << 16 | index). */
void fn_1_14874(s32 *out, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_14C78(out, out + n);
    for (j = 0; j < n; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

/* The first two of the four players sorted by group (one per team in a 2 vs 2 game). */
void fn_1_14928(s32 *out)
{
    s32 order[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        order[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_14C78(order, order + 4);
    for (j = 0; j < 4; j++) {
        order[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = order[l];
    }
}

/* The four players sorted by group. */
void fn_1_14A04(s32 *out)
{
    s32 order[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        order[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_14C78(order, order + 4);
    for (j = 0; j < 4; j++) {
        order[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = order[l];
    }
}

/* The four players sorted by group (second copy). */
void fn_1_14AE0(s32 *out)
{
    s32 order[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        order[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_14C78(order, order + 4);
    for (j = 0; j < 4; j++) {
        order[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = order[l];
    }
}

/* Eight entries sorted by group. */
void fn_1_14BBC(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_14C78(out, out + 8);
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
void fn_1_14C78(s32 *first, s32 *last)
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
            fn_1_156E0(first, last);
            break;
        }
        if (!lbl_1_bss_74) {
            lbl_1_bss_70 = -4;
            lbl_1_bss_74 = 1;
        }
        m = first + (n / 4 + lbl_1_bss_70 % M751_SORT_JITTER);
        if (++lbl_1_bss_70 >= 5) {
            lbl_1_bss_70 = -4;
        }
        b = first + (n * 3 / 4 + lbl_1_bss_70 % M751_SORT_JITTER);
        if (++lbl_1_bss_70 >= 5) {
            lbl_1_bss_70 = -4;
        }
        c = last - 1;
        fn_1_14EDC(m, b, c);
        pred1.less = lessA;
        pred1.pivot = c;
        pp = &pred1;
        m = fn_1_14FCC(first, c, pp);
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
            m = fn_1_152F8(m, last, p3c);
            first = m;
        } else if (m - first < last - m) {
            fn_1_14C78(first, m);
            first = m;
        } else {
            fn_1_14C78(m, last);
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
void fn_1_14EDC(s32 *a, s32 *b, s32 *c)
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
s32 *fn_1_14FCC(s32 *first, s32 *last, M751PIVOTPRED *cmp)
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
#pragma dont_inline reset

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
s32 *fn_1_152F8(s32 *first, s32 *last, M751PIVOTPRED *cmp)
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

/* Selection sort. */
void fn_1_156E0(s32 *first, s32 *last)
{
    if (first != last) {
        s32 *end = last - 1;

        for (; first < end; first++) {
            s32 *i = first;
            s32 *m = i;

            if (i != last) {
                for (i++; i != last; i++) {
                    if (*i < *m) {
                        m = i;
                    }
                }
            }
            {
                s32 *a = m;
                s32 *p = a;

                if (p != first) {
                    M751_SWAP(*p, *first);
                }
            }
        }
    }
}

/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_15780(u16 mask)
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

M751SNDVIEW *fn_1_157E4(u16 mask)
{
    s32 i;
    M751SNDVIEW *v;

    v = lbl_1_data_6D8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_6D8;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_15848(Vec *pos, Vec *out, HU3D_CAMERA *cam, M751SNDVIEW *view)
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
s32 fn_1_1599C(f32 dist)
{
    M751RANGE *r = &lbl_1_data_798;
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

/* MATCH HACK */
static s16 M751_SndVol(f32 dist)
{
    M751RANGE *r = &lbl_1_data_798;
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
    v = (s16)((f32)r->lo + t * (f32)(r->hi - r->lo));
    return v;
}

/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_15A90(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

s32 fn_1_15B80(s32 id)
{
    return HuAudFXPlay(id);
}

void fn_1_15BA8(s32 id)
{
    HuAudFXStop(id);
}

/* Sets the distance range table (data_710). */
void fn_1_15BD0(s32 lo, s32 hi, f32 far, f32 near)
{
    M751RANGE *r = &lbl_1_data_798;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

void fn_1_15BFC(void)
{
}

/* Sets the view entries of every camera bit in mask. */
void fn_1_15C00(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M751SNDVIEW *v;
    s32 i;

    v = lbl_1_data_6D8;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

/* View layouts by player count / split mode. */
void fn_1_15C60(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_15C00(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_15C00(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_15C00(1, 0x30, 0x40, 0.59999996f);
        fn_1_15C00(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_15C00(5, 0x30, 0x40, 1.2f);
        fn_1_15C00(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_15C00(1, 0x30, 0x38, 0.29999998f);
        fn_1_15C00(2, 0x38, 0x40, 0.29999998f);
        fn_1_15C00(4, 0x40, 0x48, 0.29999998f);
        fn_1_15C00(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_16088(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_15780(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_1599C(PSVECMag(&d));
}

s16 fn_1_1620C(u16 mask, Vec *pos)
{
    M751SNDVIEW *view = fn_1_157E4(mask);
    Vec out;

    M751_Proj(pos, &out, fn_1_15780(mask), view);
    return fn_1_15A90(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_164A4(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M751SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_157E4(mask);
    dist = M751_Proj(pos, &out, fn_1_15780(mask), view);
    *vol = (s16)fn_1_1599C(dist);
    *pan = fn_1_15A90(&out.x, (s32 *)view);
}

void fn_1_16884(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_1620C(mask, pos));
}

void fn_1_16B44(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_1620C(mask, pos), delay);
}

/* MATCH HACK */
static void M751_SndVolPan(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M751SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_157E4(mask);
    dist = M751_Proj(pos, &out, fn_1_15780(mask), view);
    *vol = M751_SndVol(dist);
    *pan = fn_1_15A90(&out.x, (s32 *)view);
}

void fn_1_16E0C(u16 mask, s32 id, Vec *pos)
{
    s32 vol;
    s32 pan;

    M751_SndVolPan(mask, pos, &vol, &pan);
    HuAudFXPlayVolPan(id, vol, pan);
}

void fn_1_17204(u16 mask, s32 id, Vec *pos, u16 delay)
{
    s32 vol;
    s32 pan;

    M751_SndVolPan(mask, pos, &vol, &pan);
    HuAudFXPlayDelayVolPan(id, vol, pan, delay);
}

s16 fn_1_17604(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_1620C(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_178D4(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_1620C(mask, pos));
}

s32 fn_1_17B94(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_15780(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_1599C(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_17D34(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_15780(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_1599C(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* MATCH HACK */
static void M751_VoiceVolSet(s32 charNo, s16 vol)
{
    CharModelVoiceVolSet(charNo, vol);
}

static void M751_VoiceVol(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_15780(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    M751_VoiceVolSet(charNo, M751_SndVol(PSVECMag(&d)));
}

/* Pan and volume of a character voice at a position. */
void fn_1_17ECC(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_1620C(mask, pos));
    M751_VoiceVol(mask, charNo, pos);
}

#pragma dont_inline on
s32 fn_1_18318(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_18350(void)
{
    SPRCACHE *p;
    SPRCACHE *n;
    SPRCACHE *r;
    SPRCACHE *q;
    SPRCACHE *m;
    u8 t1;
    u8 t0;

    m = lbl_1_bss_78;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            p = n;
            lbl_1_bss_78 = p;
            q = p;
            fn_1_190FC(q, &t0, &t1);
            r = p;
            n = r;
        }
    }
}
#pragma dont_inline reset

SPRCACHE *fn_1_183D0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_18C90(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_18454(void)
{
    SPRCACHE *t = lbl_1_bss_78;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_18C90(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_78 = NULL;
        }
        OpDelete(m);
    }
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_184F0(s32 id)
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
    fn_1_18B84(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = &fn_1_18A5C(m, &id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
void fn_1_185B0(void)
{
    SPRCACHE *p;
    SPRCACHE *n;
    SPRCACHE *r;
    SPRCACHE *q;
    SPRCACHE *m;
    u8 t1;
    u8 t0;

    m = lbl_1_bss_78;
    if (m == 0) {
        n = OpNew(0x10);
        if (n != 0) {
            p = n;
            lbl_1_bss_78 = p;
            q = p;
            fn_1_190FC(q, &t0, &t1);
            r = p;
            n = r;
        }
    }
}
#pragma dont_inline reset

void fn_1_18630(void)
{
    SPRCACHE *t = lbl_1_bss_78;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_18C90(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_78 = NULL;
        }
        OpDelete(m);
    }
}

void fn_1_186CC(s32 *ids, s32 count)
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
        fn_1_18B84(&it.n, m2, &k);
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
            vp = &fn_1_18A5C(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_187BC(s32 id)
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
    fn_1_18B84(&it.n, m2, &k);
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
            ANIMDATA **vp = &fn_1_18A5C(m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

void fn_1_18898(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT)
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
    a = lbl_1_bss_78;
    b = a;
    m = b;
    m2 = m;
    fn_1_18B84(&it.n, m2, &k);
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
        vp = &fn_1_18A5C(m3, &k)->val;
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

SPRCACHE *fn_1_189E0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_18C90(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

static SPRPAIR *SprPairInit(SPRPAIR *p, s32 *k, ANIMDATA **v)
{
    p->key = *k;
    p->val = *v;
    return p;
}

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
SPRPAIR *fn_1_18A5C(SPRCACHE *m, s32 *key)
{
    SPRNODE *pred = NULL;
    SPRNODE **ra = &m->root;
    SPRNODE *parent = (SPRNODE *)ra;
    u8 left;
    u8 upd;
    SPRNODE **cr = &m->root;
    SPRNODE **cr2 = cr;
    SPRNODE *cur = *cr2;
    ANIMDATA *volatile nv; /* MATCH HACK */
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;
    SPRPAIR pair;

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
        return &fn_1_1913C(m, parent, left, upd, SprPairInit(&pair, key, (ANIMDATA **)&nv))->pair;
    }
    return &pred->pair;
}

/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_18B84 {
extern "C" __iterator fn_1_18B84(__int_map *self, const s32 &key)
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
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_18C90(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18C90(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18C90(m, (c)->right);      }      fn_1_19900(fn_1_190F8(m), &(c)->pair);      fn_1_198D8(fn_1_190F0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18C90(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18C90(m, (c)->right);      }      fn_1_19900(fn_1_190F8(m), &(c)->pair);      fn_1_198D8(fn_1_190F0((SPRCACHE *)m), (c), 1);      }      fn_1_190F8(m);      fn_1_190F0((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18C90(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18C90(m, (c)->right);      }      fn_1_19900(fn_1_190F8(m), &(c)->pair);      fn_1_198D8(fn_1_190F0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18C90(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18C90(m, (c)->right);      }      fn_1_19900(fn_1_190F8(m), &(c)->pair);      fn_1_198D8(fn_1_190F0((SPRCACHE *)m), (c), 1);      }      fn_1_190F8(m);      fn_1_190F0((SPRCACHE *)m);      OpDelete(b);      }      fn_1_198D4(m);      fn_1_198D0(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18C90(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18C90(m, (c)->right);      }      fn_1_19900(fn_1_190F8(m), &(c)->pair);      fn_1_198D8(fn_1_190F0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18C90(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18C90(m, (c)->right);      }      fn_1_19900(fn_1_190F8(m), &(c)->pair);      fn_1_198D8(fn_1_190F0((SPRCACHE *)m), (c), 1);      }      fn_1_190F8(m);      fn_1_190F0((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18C90(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18C90(m, (c)->right);      }      fn_1_19900(fn_1_190F8(m), &(c)->pair);      fn_1_198D8(fn_1_190F0((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18C90(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_18C90(m, (c)->right);      }      fn_1_19900(fn_1_190F8(m), &(c)->pair);      fn_1_198D8(fn_1_190F0((SPRCACHE *)m), (c), 1);      }      fn_1_190F8(m);      fn_1_190F0((SPRCACHE *)m);      OpDelete(b);      }      fn_1_198D4(m);      fn_1_198D0(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_190F0(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_190F8(void *a)
{
    return a;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_190FC(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
SPRNODE *fn_1_1913C(SPRCACHE *m, SPRNODE *parent, volatile u8 left, volatile u8 upd, SPRPAIR *pair)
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
        fprintf(&__files[2], lbl_1_data_7A8);
        fn_800F6464();
    }
    {
        SPRNODE **ra = &m->root;
        SPRNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_7C3);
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

        fn_1_192A4(n3, *r);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}
#pragma dont_inline reset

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

void fn_1_192A4(SPRNODE *x, SPRNODE *root)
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
                    fn_1_197AC(x, &root);
                }
                SprSetBlack(SprParentOf(x));
                SprSetRed(SprParent2(&SprParentOf(x)->parent));
                fn_1_196E4(SprParent2(&SprParentOf(x)->parent), &root);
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
                    fn_1_196E4(x, &root);
                }
                SprSetBlack(SprParentOf(x));
                SprSetRed(SprParent2(&SprParentOf(x)->parent));
                fn_1_197AC(SprParent2(&SprParentOf(x)->parent), &root);
            }
        }
    }
    {
        SPRNODE *r = root;

        r->parent &= ~1;
    }
}

/* Right rotation: the left child moves up. */
void fn_1_196E4(SPRNODE *x, SPRNODE **root)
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
void fn_1_197AC(SPRNODE *x, SPRNODE **root)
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

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_19874(M751VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_78 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_198D0(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_198D4(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
/* operator delete(allocator, ptr). */
void fn_1_198D8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19900(void *alloc, void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_19904(s32 size)
{
    void *p;

    switch (lbl_1_rodata_AF8) {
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
/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_19988(void)
{
    if (lbl_1_bss_80 == 0) {
        s32 size = lbl_1_rodata_540;
        void *mem;

        switch (lbl_1_rodata_AF8) {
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
            lbl_1_bss_80 = fn_1_19DF8(m2, size);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
#pragma optimization_level 4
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
#pragma optimization_level reset
#pragma dont_inline reset

#pragma dont_inline on
#pragma optimization_level 4
/* __ptmf_cmpr: nonzero if the two pointers to member differ. */
asm s32 fn_1_19A84(M751DELEGATE *a, M751DELEGATE *b)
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
#pragma dont_inline reset

#pragma dont_inline on
/* Member call thunks. */
asm void fn_1_19AC0(void)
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
asm void fn_1_19AF4(void)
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
asm void fn_1_19B50(void)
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
/* Binds a ptmf to an object adjustment. */
M751DELEGATE *fn_1_19B78(s32 adj, M751DELEGATE *src, M751DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
/* ---- operator new / delete on the free-list heap ---- */

void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_80 == 0) {
        fn_1_19988();
    }
    p = fn_1_19FE8(lbl_1_bss_80, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7E0, lbl_1_data_7EC, 0x20);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
/* ---- operator new / delete on the free-list heap ---- */

void *fn_1_19C1C(u32 size)
{
    void *p;

    if (lbl_1_bss_80 == 0) {
        fn_1_19988();
    }
    p = fn_1_19FE8(lbl_1_bss_80, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7E0, lbl_1_data_7EC, 0x20);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void OpDelete(void *ptr)
{
    lbl_1_bss_80 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7F4, lbl_1_data_7EC, 0x26);
    fn_1_19E48(lbl_1_bss_80, ptr);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_19D00(void *ptr)
{
    lbl_1_bss_80 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_7F4, lbl_1_data_7EC, 0x26);
    fn_1_19E48(lbl_1_bss_80, ptr);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_19D64(OPHEAP *h, HEAPBLK *blk, s32 size)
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

#pragma dont_inline on
OPHEAP *fn_1_19DF8(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_19F70(h, (u8 *)h + 0xC, size);
    return h;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Frees a block and merges it with free neighbours. */
void fn_1_19E48(OPHEAP *h, void *p)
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
        fn_1_19F2C(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_19F2C(h, blk);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Unlinks a block from the free list. */
void fn_1_19F2C(OPHEAP *h, HEAPBLK *blk)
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

#pragma dont_inline on
void fn_1_19F70(OPHEAP *h, void *base0, s32 size)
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
void *fn_1_19FE8(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_19D64(h, fn_1_1A050(h, n), n);
}
#pragma dont_inline reset

#pragma dont_inline on
/* First fit search of the free list. */
HEAPBLK *fn_1_1A050(OPHEAP *h, s32 size)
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

#pragma dont_inline on
/* ---- Camera look-at helpers (M751LOOK: pos, up, target) ---- */

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_1A0A8(M751LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1A48C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline reset

void fn_1_1A16C(M751LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1A48C(look, &x, &y, &z);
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
void fn_1_1A3C4(M751LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_1A430(M751LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1A48C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_1A48C(M751LOOK *look, Vec *x, Vec *y, Vec *z)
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
/* Camera to world matrix. */
void fn_1_1A534(M751LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Moves the camera by v given in view space. */
void fn_1_1A588(M751LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_1A5F0(look, &d);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Translates position and target by d. */
void fn_1_1A5F0(M751LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_1A644(void *p)
{
#define LK ((M751LOOK *)p)
    LK->up.x = lbl_1_rodata_B90;
    LK->up.y = lbl_1_rodata_B94;
    LK->up.z = lbl_1_rodata_B90;
    LK->pos.x = lbl_1_rodata_B90;
    LK->pos.y = lbl_1_rodata_B90;
    LK->pos.z = lbl_1_rodata_B98;
    LK->target.x = lbl_1_rodata_B90;
    LK->target.y = lbl_1_rodata_B90;
    LK->target.z = lbl_1_rodata_B90;
#undef LK
}
#pragma dont_inline reset

#pragma dont_inline on
/* Moves the camera to pos, dragging the target along. */
void fn_1_1A6D8(M751LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_1A744(M751LOOK *look, Vec *a, Vec *b, f32 t)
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

#pragma dont_inline on
void fn_1_1A7FC(M751CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A83C(M751CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1A87C(M751LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_1A8B4(M751LOOK *look, void *b, M751VEC *list)
{
    M751SOLVE s;
    M751SOLVE *sp = &s;
    M751VEC *va = &sp->a;
    M751VEC *va2 = va;
    M751VEC *vb;
    M751VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_1ADC8(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_A61C(&s.a, 0);
    return res;
}
#pragma dont_inline reset

#pragma dont_inline on
M751SOLVE *fn_1_1A980(M751SOLVE *s, s16 del)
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
                fn_1_A61C(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}
#pragma dont_inline reset

/* Vector buffer owners: free the buffer, then the object itself. */
M751INTVEC *fn_1_1AA4C(M751INTVEC *thisP, s16 del)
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

M751INTVEC *fn_1_1AAE0(M751INTVEC *thisP, s16 del)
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
/* Single target version of fn_1_11FB4. */
f32 fn_1_1AB6C(M751LOOK *look, void *b, void *target)
{
    M751SOLVE s;
    M751VEC list;
    M751VEC *lp = &list;
    M751VEC *lp2;
    M751SOLVE *sp;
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
    fn_1_1BAA8(lp2, 1, (s32 *)&target);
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
    fn_1_1ADC8(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_A61C(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}
#pragma dont_inline reset

/* Vector buffer owners: free the buffer, then the object itself. */
M751INTVEC *fn_1_1ACA8(M751INTVEC *thisP, s16 del)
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

M751INTVEC *fn_1_1AD3C(M751INTVEC *thisP, s16 del)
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
/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_1ADC8(M751SOLVE *s, M751LOOK *look, void *b, M751VEC *arr)
{
    if (fn_1_1AE58(s, look, arr) > 0) {
        fn_1_1B020(s, b);
        fn_1_1B1C0(s);
        fn_1_1B498(s);
        fn_1_1B56C(s, b);
        fn_1_1B87C(s, look);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Collects the sphere centers and radii into the solver and moves them into view space. */
s32 fn_1_1AE58(M751SOLVE *s, M751LOOK *look, M751VEC *arr)
{
    f32 r;
    M751SPHERE **volatile ptmp;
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
    M751SPHERE *sp;
    M751SPHERE ***pd;
    M751SPHERE **pp;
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
    fn_1_A988((M751VEC *)(&s->a));
    s->b.count = 0;
    fn_1_1BCD4(&s->a, cnt);
    fn_1_1BBA0((M751VEC *)(&s->b), cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M751SPHERE ***)&arr->data;
        ptmp = (M751SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_BDC) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_A06C((M751VECVEC *)(&s->a), dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M751INTVEC *)((M751INTVEC *)&s->b), (s32 *)dstB, 1, (s32 *)&r);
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

/* vector::begin() storage accessor. */
static void **M751_VecBegin(M751VEC *v)
{
    return &v->data;
}

/* The reference returned by vector<f32>::operator[] when it is used inside an expression. */
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}

/* vector::size(). */
static s32 M751_VecSize(M751VEC *v)
{
    return v->count;
}

/* vector<Vec>::operator[] and vector<f32>::operator[]. */
static Vec *M751_VecAt(M751VEC *v, s32 i)
{
    return (Vec *)*M751_VecBegin(v) + i;
}

static void *M751_F32Raw(M751VEC *v, s32 i)
{
    return (f32 *)*M751_VecBegin(v) + i;
}

static f32 *M751_F32At(M751VEC *v, s32 i)
{
    return (f32 *)M751_F32Raw(v, i);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
void fn_1_1B020(M751SOLVE *s, void *b)
{
#define vp ((M751VPORT *)b)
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

void fn_1_1B1C0(M751SOLVE *s)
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
        if (dz < lbl_1_rodata_BDC) {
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

/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_1B498(M751SOLVE *s)
{
    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M751_Max2(s->sx, s->sy);
}

/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_1B56C(M751SOLVE *s, void *b)
{
#define vp ((M751VPORT *)b)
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
        k = M751_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M751_Clamp01(vp->biasX);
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
void fn_1_1B87C(M751SOLVE *s, M751LOOK *look)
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

#pragma dont_inline on
/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_1B944(M751VPORT *v)
{
    v->w = lbl_1_rodata_BF0;
    v->h = lbl_1_rodata_BF4;
    v->mLeft = lbl_1_rodata_BF8;
    v->mRight = lbl_1_rodata_BF8;
    v->mTop = lbl_1_rodata_BFC;
    v->mBottom = lbl_1_rodata_BFC;
    v->fov = lbl_1_rodata_C00;
    v->biasX = lbl_1_rodata_BE0;
    v->biasY = lbl_1_rodata_BE0;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_1B9D8(M751VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_C04 * v->fov, near, far, v->w / v->h);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Reads the camera fov into the layout, converted to radians. */
void fn_1_1BA50(M751VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_C08 * v->fov;
}
#pragma dont_inline reset

#pragma dont_inline on
/* vector<T*>(n, value): n copies of *valp. */
void fn_1_1BAA8(M751VEC *v, u32 n, s32 *valp)
{
    M751VEC *al;
    s32 *it;
    u32 k;
    void **pd;
    s32 *p;
    M751VEC *v3;
    void **pd2;
    s32 *p2;
    M751VEC *v1;
    u32 max0;
    u32 max1;
    u32 max2;
    M751VEC *al0;

    if (n != 0) {
        v1 = v;
        max0 = 0x3FFFFFFF;
        max1 = max0;
        max2 = max1;
        if (n > max2) {
            fprintf(&__files[2], lbl_1_data_808);
            fn_800F6464();
        }
        pd = &v->data;
        al0 = v;
        al = al0;
        p = OpNew(n * 4);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_81D);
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
#pragma dont_inline reset

#pragma dont_inline on
/* vector<float>::reserve(n); the elements are moved as plain words. */
void fn_1_1BBA0(M751VEC *v, u32 n)
{
    M751VEC *volatile al;
    u32 volatile max0;
    u32 volatile max1;
    u32 volatile max2;
    M751VEC *volatile al0;
    s32 *src;
    s32 *old;
    s32 *dst;
    void **pd2;
    s32 *nbuf;
    M751VEC *v2;
    void **pd;
    void **pd3;
    M751VEC *v3;
    s32 *nb2;
    s32 *end;
    s32 *nb;
    M751VEC *v1;

    v2 = v;
    if (n > (u32)v2->unk0) {
        v1 = v;
        max0 = 0x3FFFFFFF;
        max1 = max0;
        max2 = max1;
        if (n > max2) {
            fprintf(&__files[2], lbl_1_data_854);
            fn_800F6464();
        }
        pd = &v->data;
        old = *pd;
        pd2 = &v->data;
        al0 = v;
        al = al0;
        nbuf = OpNew(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_81D);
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
#pragma dont_inline reset

#pragma dont_inline on
/* vector<Vec>::reserve(n). */
/* vector<Vec>::reserve(n): build a temporary vector of capacity n, copy-construct the elements, swap, destroy.
 * Every local below is one temporary of the -O0 original. */
void fn_1_1BCD4(M751VEC *v, u32 n)
{
    M751VEC tmp;
    M751VEC *volatile al;
    M751VEC *volatile ptmp;
    Vec *volatile dv;
    void *volatile sd;
    s32 volatile sc;
    s32 volatile su;
    u32 volatile cap;
    M751VEC *volatile v1;
    u32 volatile max0;
    u32 volatile max1;
    u32 volatile max2;
    M751VEC *volatile al0;
    Vec *volatile s0;
    Vec *volatile e0;
    Vec *volatile d0;
    Vec *src;
    Vec *dst;
    Vec *p;
    Vec *nbuf;
    Vec *base;
    Vec *pe;
    M751VEC *v2;
    M751VEC *pt;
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
            fprintf(&__files[2], lbl_1_data_854);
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
            fprintf(&__files[2], lbl_1_data_81D);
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
#pragma dont_inline reset

#pragma dont_inline on
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M751CAMMOTION *fn_1_1BEF8(M751CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_23774(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_878;
    thisP->vtbl = lbl_1_data_878 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1C020(thisP, bit);
    fn_1_27C4C((M751MODELREC *)thisP, 0x40000002);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
M751CAMMOTION *fn_1_1BF90(M751CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_878;
        thisP->vtbl = lbl_1_data_878 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_23850(thisP->base, 0);
        if (thisP != 0) {
            fn_1_27C04((M751MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1C020(M751CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_27C04((M751MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_27FE0((M751MODELREC *)thisP, 0);
    fn_1_28DA8((M751MODELREC *)thisP, lbl_1_rodata_C10, 1);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1C0AC(M751CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_1C15C(thisP)) {
        s16 m = (s16)(s32)((M751MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1C108(M751CAMMOTION *thisP)
{
    if ((u8)fn_1_1C15C(thisP)) {
        s16 m = (s16)(s32)((M751MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_1C15C(M751CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_1C190(M751CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_C14;
    }
    return fn_1_28C20((M751MODELREC *)thisP) / fn_1_28D0C((M751MODELREC *)thisP);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Releases the model once the motion is done. */
void fn_1_1C208(M751CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_28F50((M751MODELREC *)thisP)) {
        fn_1_27C04((M751MODELREC *)thisP, -1);
    }
}
#pragma dont_inline reset

/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */

asm void fn_1_1C268(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1C208
}

/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */

asm void fn_1_1C270(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1BF90
}

#pragma dont_inline on
M751MODELREC *fn_1_1C278(M751MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_27C04((M751MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Char motion wrapper ctor: base model ctor, then an empty motion cache. */
M751CHAR *fn_1_1C2D0(M751CHAR *c, s32 id, s32 arg)
{
    fn_1_2798C((M751MODELREC *)c, id, arg);
    c->id = id;
    {
        M751VEC *m1 = &c->motions;
        M751VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}
#pragma dont_inline reset

void *fn_1_1C35C(M751VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1D3A0(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_1C3BC(M751VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D3A0(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
/* Default char wrapper: no model, no char id, empty motion cache. */
M751CHAR *fn_1_1C414(M751CHAR *c)
{
    M751CHAR *self = c;

    self->model = -1;
    c->id = -1;
    {
        M751VEC *m1 = &c->motions;
        M751VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Char motion wrapper dtor: kills every cached motion, closes the data, destroys the cache and base. */
M751CHAR *fn_1_1C46C(M751CHAR *c, s16 del)
{
    if (c != 0) {
        M751KILLFN g;
        M751KILLFN f;
        void (*volatile kill)(s16, u32);
        M751KILLFN *pf2;
        M751KILLFN *pf4;
        M751MOTENT **pe;
        M751MOTENT **pb;
        s16 id;
        M751KILLFN *pf;
        M751KILLFN *pf3;
        M751KILLFN *pg;
        M751MOTENT *last;
        M751MOTENT *first;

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
        pe = (M751MOTENT **)&c->motions.data;
        last = *pe + c->motions.count;
        pb = (M751MOTENT **)&c->motions.data;
        first = *pb;
        fn_1_1CCF0(first, last, pg);
        (void)pf2; /* MATCH HACK */
        (void)pf2; /* MATCH HACK */
        (void)pf3; /* MATCH HACK */
        CharMotionDataClose((s16)c->id);
        if (&c->motions != 0) {
            if (&c->motions != 0) {
                fn_1_1D3A0(&c->motions, 0);
            }
        }
        if (c != 0) {
            if (c != 0) {
                fn_1_27C04((M751MODELREC *)c, -1);
            }
        }
        if (del > 0) {
            OpDelete(c);
        }
    }
    return c;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1C580(M751CHAR *c, s16 del, s32 id)
{
    fn_1_27C04((M751MODELREC *)c, del);
    c->id = id;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Creates the char motion for key and caches it. */
void fn_1_1C5C4(M751CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M751MOTENT *pos;
    M751MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M751MOTENT *)*pd + c->motions.count;
    fn_1_1CD68(&c->motions, pos, 1, &ent);
    CharMotionDataClose((s16)c->id);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Same for a list of keys. */
void fn_1_1C654(M751CHAR *c, u32 *keys, s32 n)
{
    u32 *p;
    u32 *end = keys + n;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        u32 k2;
        s16 m2;
        M751MOTENT *pos;
        M751MOTENT ent;

        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M751MOTENT *)*pd + c->motions.count;
        fn_1_1CD68(&c->motions, pos, 1, &ent);
        CharMotionDataClose((s16)c->id);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Switches to a motion by key; attr bits 0x40000007 go to the model, the rest (with 0x40000000) to the other. */
void fn_1_1C70C(M751CHAR *c, u32 key, u32 attr)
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
    mot = fn_1_1CB5C(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_27C84((M751MODELREC *)c, resetBits);
        fn_1_27C4C((M751MODELREC *)c, setBits);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Blends into the motion for key unless it is already current or being shifted to. */
void fn_1_1C7DC(void *model, s32 anim, f32 a, f32 b, s32 flags)
{
#define c ((M751CHAR *)model)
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
    mot = fn_1_1CB5C(c, anim);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
#undef c
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1C8CC(M751CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_1CB5C(c, key), attr);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1C908(M751CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Current motion time, or the shift time minus one frame while blending. */
f32 fn_1_1C944(M751CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_C58;
    }
    return CharMotionTimeGet((s16)c->id);
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_1C9B0(M751CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}
#pragma dont_inline reset

#pragma dont_inline on
u8 fn_1_1C9E4(M751CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_1CA28(M751CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1CA64(M751CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M751MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_1CB5C(c, key));
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1CAB8(M751CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1CB00(M751CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_1CB48(M751MOTENT *e, u32 key)
{
    return e->key == key;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Motion id for a key; creates and caches the char motion on first use. */
s16 fn_1_1CB5C(M751CHAR *c, u32 key)
{
    M751BIND b2;
    M751BIND b1;
    M751MOTENT ent;
    u8 (*volatile fnslot)(M751MOTENT *, u32);
    u32 volatile kslot;
    M751MOTENT *volatile first0;
    M751MOTENT *volatile last0;
    M751MOTENT *volatile pos0;
    s16 volatile motslot;
    M751MOTENT *first;
    M751MOTENT *it;
    M751MOTENT *last;
    u32 k2;
    M751MOTENT **pd1;
    M751MOTENT **pd2;
    M751MOTENT **pd3;
    M751MOTENT **pd4;
    M751MOTENT *e;
    u32 k1;
    M751MOTENT *found;
    s16 mot;
    u32 arg;

    pd1 = (M751MOTENT **)&c->motions.data;
    first0 = *pd1;
    first = first0;
    pd2 = (M751MOTENT **)&c->motions.data;
    last0 = *pd2 + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M751MOTENT *, u32))fn_1_1CB48;
    k1 = key;
    b1.fn = fnslot;
    b1.arg = k1;
    b2 = b1;
    /* find_if(first, last, bind2nd(fn, key)), as in fn_1_29AA0 */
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
        printf(lbl_1_data_1414, lbl_1_data_1104[(u16)key]);
        k2 = key;
        mot = CharMotionCreate((s16)c->id, k2);
        motslot = (s16)mot;
        kslot = k2;
        ent.key = kslot;
        ent.mot = (s16)motslot;
        pd3 = (M751MOTENT **)&c->motions.data;
        pos0 = *pd3 + c->motions.count;
        fn_1_1CD68(&c->motions, pos0, 1, &ent);
        CharMotionDataClose((s16)c->id);
        pd4 = (M751MOTENT **)&c->motions.data;
        e = &(*pd4)[c->motions.count] - 1;
        return e->mot;
    }
    return (s32)first->mot;
}
#pragma dont_inline reset

#pragma dont_inline on
/* for_each over the motion cache: fn(id, entry->mot). */
void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_1CCF0(M751MOTENT *it, M751MOTENT *last, M751KILLFN *f)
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

#pragma dont_inline on
#define M751_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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

/* vector<M751MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_1CD68(M751VEC *v, M751MOTENT *volatile pos, u32 n, M751MOTENT *val)
{
    M751MOTENT *val2;
    M751MOTENT *end;
    M751MOTENT *p;
    M751MOTENT *p1;
    M751MOTENT *q1;
    M751MOTENT *q2;
    M751MOTENT *pf;
    M751MOTENT *r19;
    M751MOTENT *r18;
    M751MOTENT *r17;
    M751MOTENT *q;
    M751VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M751MOTENT *volatile pe;
    volatile u32 newCount;
    M751MOTENT *volatile oldEnd;
    volatile u32 kk;
    M751VEC *volatile vp;
    M751VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M751MOTENT *volatile bs;
    M751MOTENT *volatile bd;


    M751MOTENT *volatile rl1;
    M751MOTENT *volatile rl2;
    M751MOTENT *volatile rl3;
    void *volatile dl;
    M751MOTENT *volatile t_c0;
    M751MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M751VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M751VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M751MOTENT *volatile t_90;
    M751MOTENT *volatile t_8c;
    M751MOTENT *volatile t_88;
    M751MOTENT *volatile t_84;
    M751MOTENT *volatile t_80;
    M751MOTENT *volatile t_7c;
    M751MOTENT *volatile t_78;
    M751MOTENT *volatile t_74;
    M751MOTENT *volatile t_70;
    M751MOTENT *volatile t_6c;
    M751MOTENT *volatile t_68;
    M751MOTENT *volatile t_64;
    M751MOTENT *volatile t_60;
    M751VEC *volatile t_5c;
    M751VEC *volatile t_58;
    M751VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M751MOTENT *volatile t_44;
    void **volatile t_40;
    M751MOTENT *volatile t_3c;
    M751MOTENT *volatile t_38;
    M751MOTENT *volatile t_34;
    M751MOTENT *volatile t_30;
    M751MOTENT *volatile t_2c;
    M751MOTENT *volatile t_28;
    M751MOTENT *volatile t_24;
    M751MOTENT *volatile t_20;
    M751MOTENT *volatile t_1c;
    M751MOTENT *volatile t_18;
    M751MOTENT *volatile t_14;
    M751MOTENT *volatile t_10;
    M751MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_143C);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M751MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M751_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M751_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M751_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_1459);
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
        t_3c = (M751MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M751_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M751_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M751_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_1D42C(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* vector<M751MOTENT> dtor shape: clear, free the buffer, free the object. */
M751VEC *fn_1_1D3A0(M751VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1D42C(v);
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

void fn_1_1D42C(M751VEC *v)
{
    M751MOTENT *it;
    M751MOTENT *begin;
    M751MOTENT *pe;
    M751MOTENT **pd;

    pd = (M751MOTENT **)&v->data;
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
/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
void *fn_1_1D488(M751EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M751VEC vec;
    M751EVHUB *self = p;
    M751VEC *v1;
    M751VEC *v2;

    fn_1_1F5A4((SPRCACHE *)&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_224BC((M751PQ *)&p->queue, &t2, (M751PQ *)&vec);
    fn_1_21A38(&vec, 0);
    lbl_1_bss_88 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_C98;
    return p;
}
#pragma dont_inline reset

void *fn_1_1D540(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_21A38(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_1D5A8(M751VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_21A38(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_1D608(M751VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_21A38(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

SPRCACHE *fn_1_1D660(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1EC70((EVMAP *)m, (EVNODE *)*q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* World/event class dtor. */
u8 *fn_1_1D6E4(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_88 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_21A38((M751VEC *)(p + 0x10), 0);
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

                    fn_1_1EC70((struct M751EvMap_s *)p, (struct M751EvNode_s *)*q1);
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
/* Add functor f to the set for key, creating the set first when the key is new. */
void fn_1_1D7B0(EVMAP *m, s32 key, M751FUNCTOR *f)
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

    fn_1_1EAAC(&tmp, m, &key);
    it = tmp;
    e0 = (EVNODE *)&m->root;
    e1 = e0;
    end = e1;
    if (it == end) {
        ps = &s;
        fn_1_1FC84(ps, &ca, &cb);
        fn_1_216E0(&p, key, &s);
        pq = &q;
        pq->key = p.key;
        pqs = &pq->set;
        fn_1_1FB80(pqs, &p.set);
        fn_1_1F450(&res, m, &q);
        pres = &res;
        pres2 = pres;
        it = pres2->it;
        rp0 = &q.set.root;
        rpa = rp0;
        if (*rpa != 0) {
            rq0 = &q.set.root;
            rqa = rq0;
            fn_1_1F5E4(&q.set, *rqa);
        }
        rp1 = &p.set.root;
        rpb = rp1;
        if (*rpb != 0) {
            rq1 = &p.set.root;
            rqb = rq1;
            fn_1_1F5E4(&p.set, *rqb);
        }
        rp2 = &s.root;
        rpc = rp2;
        if (*rpc != 0) {
            rq2 = &s.root;
            rqc = rq2;
            fn_1_1F5E4(&s, *rqc);
        }
    }
    pr0 = &it->pair;
    vs = &pr0->set;
    fn_1_1FA44(&r, vs, &f);
    r2.it = r.it;
    r2.ok = r.ok;
    t30 = r2.it;
    r3.it = t30;
    r3.ok = (u8)(r2.ok & 0xFF);
}
#pragma dont_inline reset

#pragma dont_inline on
/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_1D95C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1F5E4(&p->set, *q1);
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
EVPAIR *fn_1_1D9F0(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1F5E4(&p->set, *q1);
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
void fn_1_1DA84(EVMAP *m, M751FUNCTOR *f)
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
        fn_1_1EA10(s, &f);
        fn_1_1EBB8(&it);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_1DB14(void *self)
{
    M751EVHUB *hub;

    lbl_1_bss_10 = self;
    hub = OpNew(sizeof(M751EVHUB));
    if (hub != 0) {
        M751EVHUB *h = hub;
        M751VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M751EVHUB *h3;
        M751EVHUB *h2;
        M751VEC *v;
        M751VEC *v2;

        h2 = h;
        fn_1_1F5A4((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_224BC((M751PQ *)&h->queue, &t2, (M751PQ *)&vec);
        fn_1_21A38(&vec, 0);
        lbl_1_bss_88 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_C98;
        h3 = h;
        hub = h3;
    }
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Hub holder dtor. */
void *fn_1_1DBE8(void *self, s16 del)
{
    if (self != 0) {
        M751EVHUB *tmp = lbl_1_bss_88;
        M751EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_88 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_21A38(&hub->queue, 0);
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

                        fn_1_1EC70((struct M751EvMap_s *)hub, *q1);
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
/* Per-frame: advance the hub clock and fire every queued event that is due. */
void EngineUpdateA(void)
{
    M751EVHUB *tmp = lbl_1_bss_88;
    M751EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M751VEC *q;

        t = fn_1_21818((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M751QENT *e1 = (M751QENT *)*dp;
            M751QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1DDBC(hub, (M751EVMSG *)e);
            fn_1_223A4(q);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Fire one event. */
void fn_1_1DDBC(M751EVHUB *volatile hub, M751EVMSG *msg)
{
    M751CALLER ret;
    M751CALLER g;
    M751CALLER f;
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
    M751FUNCTOR *volatile key;
    void *volatile arg;
    EVNODE *volatile e1;
    FNNODE *volatile l2;
    FNNODE *volatile b2;
    EVNODE *volatile e0;
    EVPAIR *volatile pp;
    M751CALLER *volatile pf0;
    FNNODE *volatile l3;
    FNNODE *volatile *volatile pl0;
    FNNODE *volatile *volatile pi0;
    M751FUNCTOR **volatile kp0;
    FNSET *set;
    M751FUNCTOR **kp;
    FNSET *set2;
    M751CALLER *pf;
    M751CALLER *pf2;
    FNNODE *volatile *pl1;
    FNNODE *volatile *pl;
    FNNODE *volatile *pl2;
    FNNODE *volatile *pl3;
    FNNODE **pbeg;
    FNNODE *volatile *pb1;
    FNNODE *volatile *pi;
    FNNODE *volatile *pi2;
    FNNODE *volatile *pi3;

    fn_1_1EAAC((EVNODE **)&tmp, &hub->map, &msg->key);
    it = tmp;
    e0 = (EVNODE *)&hub->map.root;
    e1 = e0;
    end = e1;
    if (it != end) {
        pp = &it->pair;
        set = &pp->set;
        set2 = set;
        if (set2->size != 0) {
            fnt = (s32 (*)(void *, void *))fn_1_1DF84;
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
                fn_1_1EBB8((FNNODE **)&i);
            }
            ret.fn = g.fn;
            ret.arg = g.arg;
            return;
        }
    }
    printf(lbl_1_data_1478, msg->key);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Calls the functor's vfunc 3. */
#pragma cplusplus on
s32 fn_1_1DF84(M751FUNCTOR *volatile f, void *volatile arg) /* MATCH HACK */
{
    ((M751VFunctor *)f)->Call(arg);
    return 0;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* Post an event: delayed when delay > 0, else fired immediately. */
void fn_1_1DFC4(M751EVMSG *msg, f32 delay)
{
    M751QENT ent;
    EV_POST_STACK_A
    M751EVHUB *volatile hubt;
    M751QENT *volatile qp;
    EV_POST_STACK_B
    M751EVHUB *hub;
    EV_POST_REGS

    hubt = lbl_1_bss_88;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_C98) {
            f32 t = hub->time + delay;

            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_22428(&hub->queue, qp);
        } else {
            EV_POST_FIRE(hub, msg)
            printf(lbl_1_data_1478, msg->key);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1E240(void *p)
{
    *(void **)p = &lbl_1_data_94;
    *(void **)p = &lbl_1_data_14B0;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Listener base dtor: unregister from every key. */
void *fn_1_1E25C(void *p, s16 del)
{
#define self ((M751FUNCTOR *)p)
    M751EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M751EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {

        self->vtbl = &lbl_1_data_14B0;
        tmp = lbl_1_bss_88;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M751FUNCTOR *fp;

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
                fn_1_1EA10(s, &fp);
                fn_1_1EBB8(&it);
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
#pragma dont_inline reset

#pragma dont_inline on
/* Register functor f for event key on the hub. */
void fn_1_1E348(void *f, s32 key)
{
    M751EVHUB *hub;
    M751EVHUB *tmp = lbl_1_bss_88;

    hub = tmp;
    fn_1_1D7B0(&hub->map, key, f);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1E39C(s32 volatile a, s32 volatile b, s32 *volatile c, f32 delay) /* MATCH HACK */
{
    M751EVMSG msg = { 0, 0, 0 };
    M751QENT ent;
    EV_POST_STACK_A
    M751EVHUB *volatile hubt;
    M751QENT *volatile qp;
    EV_POST_STACK_B
    M751EVHUB *hub;
    FNSET *set;
    M751EVHUB *hub2;
    EV_POST_REGS2

    msg.key = a;
    msg.b = b;
    msg.c = c;
    hubt = lbl_1_bss_88;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_C98) {
            f32 t = hub->time + delay;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_22428(&hub->queue, qp);
        } else {
            hub2 = hub;
            EV_POST_FIRE(hub2, &msg)
            printf(lbl_1_data_1478, msg.key);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void SeqLog(s32 volatile a, s32 volatile b, f32 delay) /* MATCH HACK */
{
    M751EVMSG msg = { 0, 0, 0 };
    M751QENT ent;
    EV_POST_STACK_A
    M751EVHUB *volatile hubt;
    M751QENT *volatile qp;
    EV_POST_STACK_B
    M751EVHUB *hub;
    FNSET *set;
    M751EVHUB *hub2;
    EV_POST_REGS2

    msg.key = a;
    msg.b = b;
    hubt = lbl_1_bss_88;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_C98) {
            f32 t = hub->time + delay;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_22428(&hub->queue, qp);
        } else {
            hub2 = hub;
            EV_POST_FIRE(hub2, &msg)
            printf(lbl_1_data_1478, msg.key);
        }
    }
}
#pragma dont_inline reset

SPRCACHE *fn_1_1E918(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1EC70((EVMAP *)m, (EVNODE *)*q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1E994(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1F5E4((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_1EA10(FNSET *s, M751FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1FCC4(&tmp, s, key);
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

        fn_1_207C4(s, px);
    }
    return 1;
}
#pragma dont_inline reset

/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1EAAC {
extern "C" __iterator fn_1_1EAAC(__int_map *self, const s32 &key)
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
/* Tree iterator ++ (works for both node types). */
void fn_1_1EBB8(void *itp)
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
#pragma dont_inline reset

#pragma dont_inline on
#define EV_ERASE_B(b, c1, c2) \
    if ((b)->left != 0) { \
        c1 = (b)->left; \
        EV_ERASE3(c1) \
    } \
    if ((b)->right != 0) { \
        c2 = (b)->right; \
        EV_ERASE3(c2) \
    } \
    fn_1_1F44C(m); \
    fn_1_1D95C(&(b)->pair, -1); \
    fn_1_1F444(m); \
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
    fn_1_21840(m); \
    if (&(a)->pair != 0) { \
        fn_1_21738(&(a)->pair.set, -1); \
    } \
    fn_1_2183C(&m->root); \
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
    fn_1_1F440(s); \
    fn_1_1F438(s); \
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
    fn_1_21834(s); \
    fn_1_21830(&s->root); \
    OpDelete(a);

/* map<s32, set>::erase(subtree). */
void fn_1_1EC70(EVMAP *m, EVNODE *n)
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
                    rr0 = (FNNODE **)fn_1_21838(&s->root);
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
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1F438(void *p)
{
    return (u8 *)p + 4;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1F440(void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1F444(void *p)
{
    return (u8 *)p + 4;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1F44C(void *p)
{
    return p;
}
#pragma dont_inline reset

EVINS *fn_1_1F450(EVINS *out, EVMAP *m, EVPAIR *pair)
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
        cur = fn_1_1FDAC(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_14C2 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_14C3 & 0xFF); /* MATCH HACK */
    return out;
}

#pragma dont_inline on
void fn_1_1F5A4(void *pv, u8 *a, u8 *b)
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
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1F5E4(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1F5E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F5E4(s, (c)->right);      }      fn_1_2186C(fn_1_1F440(s), &(c)->key);      fn_1_21844(fn_1_1F438((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1F5E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F5E4(s, (c)->right);      }      fn_1_2186C(fn_1_1F440(s), &(c)->key);      fn_1_21844(fn_1_1F438((void *)((FNSET *)s)), (c), 1);      }      fn_1_1F440(s);      fn_1_1F438((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1F5E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F5E4(s, (c)->right);      }      fn_1_2186C(fn_1_1F440(s), &(c)->key);      fn_1_21844(fn_1_1F438((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1F5E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F5E4(s, (c)->right);      }      fn_1_2186C(fn_1_1F440(s), &(c)->key);      fn_1_21844(fn_1_1F438((void *)((FNSET *)s)), (c), 1);      }      fn_1_1F440(s);      fn_1_1F438((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_21834(s);      fn_1_21830(&s->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1F5E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F5E4(s, (c)->right);      }      fn_1_2186C(fn_1_1F440(s), &(c)->key);      fn_1_21844(fn_1_1F438((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1F5E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F5E4(s, (c)->right);      }      fn_1_2186C(fn_1_1F440(s), &(c)->key);      fn_1_21844(fn_1_1F438((void *)((FNSET *)s)), (c), 1);      }      fn_1_1F440(s);      fn_1_1F438((void *)((FNSET *)s));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1F5E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F5E4(s, (c)->right);      }      fn_1_2186C(fn_1_1F440(s), &(c)->key);      fn_1_21844(fn_1_1F438((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1F5E4(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_1F5E4(s, (c)->right);      }      fn_1_2186C(fn_1_1F440(s), &(c)->key);      fn_1_21844(fn_1_1F438((void *)((FNSET *)s)), (c), 1);      }      fn_1_1F440(s);      fn_1_1F438((void *)((FNSET *)s));      OpDelete(b);      }      fn_1_21834(s);      fn_1_21830(&s->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

FNINS *fn_1_1FA44(FNINS *out, FNSET *s, M751FUNCTOR **key)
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
        cur = fn_1_1FEEC(s, parent, left, upd, key);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_14C0 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_14C1 & 0xFF); /* MATCH HACK */
    return out;
}

#pragma dont_inline on
FNSET *fn_1_1FB80(FNSET *dst, FNSET *src)
{
    FNNODE **volatile tr;
    u32 volatile t18;
    FNNODE **volatile t14;
    FNNODE **volatile t10;
    FNNODE **volatile tx;
    u32 volatile t8;
    FNNODE *x;
    u32 *par;
    FNNODE **pbeg;
    FNNODE **xr;
    FNNODE **sc;
    FNNODE **sp;
    FNNODE **rp;
    FNNODE **pp;
    FNNODE **pb;
    u32 rv;
    FNNODE *y;
    FNNODE *cr;
    FNNODE *sroot;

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
        *rp = fn_1_20038(dst, sroot);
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
        *pb = (FNNODE *)t8;
    }
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1FC84(FNSET *s, u8 *a, u8 *b)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_1FCC4 {
extern "C" __iterator fn_1_1FCC4(__ptr_set *self, const u32 &key)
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
EVNODE *fn_1_1FDAC(EVMAP *m, EVNODE *parent, volatile u8 left, volatile u8 upd, EVPAIR *volatile pair) /* MATCH HACK */
{
    EVNODE *nn;
    EVNODE *nn2;
    EVNODE *nn3;
    s32 maxn = -1;
    EVMAP *ms = m;
    u32 sz = ms->size;

    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_14F3);
        fn_800F6464();
    }
    {
        EVNODE **ra = &m->root;
        EVNODE **volatile rp0 = ra; // MATCH HACK
    }
    nn = OpNew(0x1C);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_14D9);
        fn_800F6464();
    }
    nn2 = nn;
    nn3 = nn2;
    {
        EVMAP *ma = m;

        fn_1_218C4(ma, &nn3->pair, pair);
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

        fn_1_192A4((SPRNODE *)nn3, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        EVNODE **bp = &m->begin;

        *bp = nn3;
    }
    return nn3;
}
#pragma dont_inline reset

#pragma dont_inline on
FNNODE *fn_1_1FEEC(FNSET *s, FNNODE *parent, u8 left, u8 upd, M751FUNCTOR **key)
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
    M751FUNCTOR **dst;
    FNNODE **rq;
    FNNODE **volatile tv;
    M751FUNCTOR **volatile dv;

    sc = s;
    sz = sc->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_14F3);
        fn_800F6464();
    }
    t0 = (FNNODE **)&s->root;
    tv = t0;
    nn = OpNew(0x10);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_14D9);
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
    fn_1_192A4((SPRNODE *)nn2, (SPRNODE *)*rp);
    if (upd != 0) {
        bp = &s->begin;
        *bp = nn2;
    }
    return nn2;
}
#pragma dont_inline reset

#pragma dont_inline on
FNNODE *fn_1_20038(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M751FUNCTOR **volatile vb0;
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
    M751FUNCTOR **volatile v80;
    M751FUNCTOR **volatile v7c;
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
    M751FUNCTOR **volatile v50;
    M751FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M751FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M751FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M751FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_14D9);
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
            fn_1_22A68(lbl_1_data_14D9);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_219D4(fn_1_1F438(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_20038(dst, ls1->left);
                fn_1_207B0(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_20038(dst, ls1->right);
                fn_1_207B0(&c3a->right->parent, (u32)c3a);
            }
            fn_1_219A0(fn_1_1F440(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_20754(c3a, fn_1_20780(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_219D4(fn_1_1F438(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_20038(dst, ls2->left);
                fn_1_207B0(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_20038(dst, ls2->right);
                fn_1_207B0(&c3b->right->parent, (u32)c3b);
            }
            fn_1_219A0(fn_1_1F440(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_20754(c3b, fn_1_20780(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1F440(dst);
        if ((v80 = fn_1_22A60(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M751FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_20780(s2a);
        v2c = v78 = p2a;
        fn_1_20728(&v78->parent, v0b != 0);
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
            fn_1_22A68(lbl_1_data_14D9);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_219D4(fn_1_1F438(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_20038(dst, ls3->left);
                fn_1_207B0(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_20038(dst, ls3->right);
                fn_1_207B0(&c3c->right->parent, (u32)c3c);
            }
            fn_1_219A0(fn_1_1F440(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_20754(c3c, fn_1_20780(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_219D4(fn_1_1F438(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_20038(dst, ls4->left);
                fn_1_207B0(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_20038(dst, ls4->right);
                fn_1_207B0(&c3d->right->parent, (u32)c3d);
            }
            fn_1_219A0(fn_1_1F440(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_20754(c3d, fn_1_20780(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1F440(dst);
        if ((v50 = fn_1_22A60(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M751FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_20780(s2b);
        v14 = v48 = p2b;
        fn_1_20728(&v48->parent, v0a != 0);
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

#pragma dont_inline on
void fn_1_20728(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_20754(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
u8 fn_1_20780(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_207B0(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_207C4(FNSET *s, FNNODE **it)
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
    fn_1_20900(node, *r);
    OpDelete(node);
    (void)node; /* MATCH HACK */
    sp = &s->size;
    (*sp)--;
}
#pragma dont_inline reset

/* BEGIN fn_1_20900 */
/* MATCH HACK */
#pragma cplusplus on
void fn_1_20900(FNNODE *z, FNNODE *root)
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
/* END fn_1_20900 */

#pragma dont_inline on
EVPAIR *fn_1_216E0(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1FB80(dst, set);
    return self;
}
#pragma dont_inline reset

void *fn_1_21738(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_1F5E4(S, *q);
            }
        }
        if (del > 0) {
            OpDelete(S);
        }
    }
    return S;
#undef S
}

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_217BC(M751VIEW *thisP, s16 del)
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
f32 fn_1_21818(f32 x)
{
    return lbl_1_rodata_CC0 * x;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_21830(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_21834(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_21838(void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_2183C(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_21840(void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_21844(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_2186C(void *alloc, void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_21870(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_21898(void *alloc, void *elem)
{
    fn_1_1D95C(elem, -1);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_218C4(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_21918(p, srcv);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
EVPAIR *fn_1_21918(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_21964(&dst->set, &src->set);
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
FNSET *fn_1_21964(FNSET *dst, FNSET *src)
{
    fn_1_1FB80(dst, src);
    return dst;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_219A0(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_219D4(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_14D9);
        fn_800F6464();
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
/* vector<M751QENT> dtor shape: clear, free the buffer, free the object. */
M751VEC *fn_1_21A38(M751VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_21AC4(v);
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

void fn_1_21AC4(M751VEC *vp)
{
#define v ((M751VEC *)vp)
    M751QENT *it;
    M751QENT *begin;
    M751QENT *pe;
    M751QENT **pd;

    pd = (M751QENT **)&v->data;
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
void fn_1_21B20(M751PQ *q, M751QENT *first, M751QENT *volatile last, u8 *a)
{
    M751PQ *volatile qb;
    volatile s32 m0;
    volatile s32 m1;
    volatile s32 m2;
    M751PQ *volatile qa;
    M751QENT *volatile dv;
    M751QENT *volatile dst;
    M751QENT *volatile r1;
    M751QENT *volatile r2;
    u8 al;
    u8 al2;
    M751QENT *d2;
    M751QENT *p;
    u32 n;
    M751QENT *cur;
    M751QENT **pd;
    M751QENT *buf;
    M751PQ *qc;
    M751QENT **pd2;
    M751QENT *b2;
    s32 n0;
    s32 n1;
    s32 n2;
    M751PQ *qq;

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
        fprintf(&__files[2], lbl_1_data_14C4);
        fn_800F6464();
    }
    if (n != 0) {
        pd = &q->data;
        qa = q;
        qb = qa;
        buf = OpNew(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_14D9);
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
#pragma dont_inline reset

#pragma dont_inline on
/* vector<M751QENT>::insert(pos, n, value) from the MSL headers. */
/* Construct (p) from (s): a pointer travels through a chain of temporaries before the copy (placement new + return). */
#define QCONS(a1, a2, a3, a4, d, p, s) \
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

/* vector<M751QENT>::insert(pos, n, value) from the MSL headers; the original keeps every iterator temporary on the stack. */
void fn_1_21CA0(M751VEC *v, M751QENT *volatile pos, u32 n, M751QENT *val)
{
    M751VEC tmp;
    volatile u32 maxn;
    volatile s32 after;
    M751QENT *volatile p3;
    volatile u32 newCount;
    M751QENT *volatile oldEnd;
    volatile u32 k;
    M751VEC *volatile vv4;
    M751VEC *volatile tpx;
    M751QENT *volatile nb2;
    M751QENT *volatile nbuf;
    M751QENT *volatile dB1;
    M751QENT *volatile dB2;
    M751QENT *volatile qb;
    M751QENT *volatile pb;
    M751QENT *volatile dR1;
    M751QENT *volatile dR2;
    M751QENT *volatile dR3;
    M751QENT *volatile e;
    M751QENT *volatile b0;
    M751QENT *volatile dd;
    volatile s32 sw2;
    volatile s32 sw3;
    M751QENT *volatile itt;
    volatile s32 sw1;
    M751VEC *volatile vv;
    volatile u32 m0;
    volatile u32 m1;
    volatile u32 m2;
    M751VEC *volatile v2;
    volatile u32 cap0;
    void **volatile pd;
    M751QENT *volatile t;
    M751QENT *volatile a1;
    M751QENT *volatile a2;
    M751QENT *volatile a3;
    M751QENT *volatile a4;
    M751QENT *volatile b1;
    M751QENT *volatile b2;
    M751QENT *volatile b3;
    M751QENT *volatile b4;
    M751QENT *volatile c1;
    M751QENT *volatile c2;
    M751QENT *volatile c3;
    M751QENT *volatile c4;
    M751VEC *volatile v3;
    M751VEC *volatile vv4a;
    M751VEC *volatile v5;
    M751VEC *volatile v6;
    volatile u32 cp1;
    M751VEC *volatile tp;
    void **volatile pd2;
    M751QENT *volatile old0;
    void **volatile pd3;
    M751QENT *volatile t3;
    M751QENT *volatile r1;
    M751QENT *volatile r2;
    M751QENT *volatile r3;
    M751QENT *volatile r4;
    M751QENT *volatile s1;
    M751QENT *volatile s2;
    M751QENT *volatile s3;
    M751QENT *volatile s4;
    M751QENT *volatile u1;
    M751QENT *volatile u2;
    M751QENT *volatile u3;
    M751QENT *volatile u4;
    M751QENT *end;
    M751QENT *p;
    M751QENT *q;
    M751QENT *q2;
    M751QENT *val2;
    M751QENT *d1;
    M751QENT *pn;
    M751QENT *dst24;
    M751QENT *src23;
    M751QENT *tailp;
    M751QENT *q3;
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
        fprintf(&__files[2], lbl_1_data_150E);
        fn_800F6464();
    }
    v2 = v;
    cap0 = v2->unk0;
    if (v->count + n <= cap0) {
        pd = &v->data;
        t = (M751QENT *)*pd + v->count;
        end = t;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                QCONS(a1, a2, a3, a4, d1, p, val)
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                QCONS(b1, b2, b3, b4, dB1, p, q)
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            p3 = end;
            while (q2 < end) {
                QCONS(c1, c2, c3, c4, dB2, p3, q2)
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
            fprintf(&__files[2], lbl_1_data_14D9);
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
        t3 = (M751QENT *)*pd3 + v->count;
        oldEnd = t3;
        while (q3 < pos) {
            QCONS(r1, r2, r3, r4, dR1, pn, q3)
            q3++;
            pn++;
            tmp.count++;
        }
        while (n != 0) {
            QCONS(s1, s2, s3, s4, dR2, pn, val)
            pn++;
            n--;
            tmp.count++;
        }
        while (q3 < oldEnd) {
            QCONS(u1, u2, u3, u4, dR3, pn, q3)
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
        b0 = (M751QENT *)tmp.data;
        e = b0 + tmp.count;
        while (e > b0) {
            itt = e = e - 1;
            itt; // MATCH HACK
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            dd = (M751QENT *)tmp.data;
            OpDelete(dd);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* pop: pop_heap then drop the last element. */
void fn_1_223A4(M751VEC *qv)
{
#define q ((M751PQ *)qv)
    M751QENT *e;
    M751QENT **pd;
    M751QENT **pd2;
    M751QENT **pd3;
    u8 *pc;
    M751QENT *last;
    M751QENT *first;
    u8 c;

    c = q->cmp;
    pc = &c;
    pd = &q->data;
    last = *pd + q->count;
    pd2 = &q->data;
    first = *pd2;
    fn_1_226C8(first, last, pc);
    pd3 = &q->data;
    e = *pd3 + --q->count;
    e = e; // MATCH HACK
#undef q
}
#pragma dont_inline reset

#pragma dont_inline on
/* push: append at the end, then push_heap. */
void fn_1_22428(M751VEC *qv, M751QENT *volatile ent)
{
#define Q ((M751PQ *)qv)
    M751QENT **pd = &Q->data;
    M751QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M751QENT **pd2;
    M751QENT *last;
    M751QENT **pd3;
    M751QENT *first;

    fn_1_21CA0(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_225A0(first, last, pc);
#undef Q
}
#pragma dont_inline reset

#pragma dont_inline on
/* priority_queue ctor from a vector: copy the elements, then make_heap. */
M751PQ *fn_1_224BC(M751PQ *v, u8 *volatile cmp, M751PQ *src) /* MATCH HACK */
{
    M751QENT **pd1;
    M751QENT **pd2;
    M751QENT **pd3;
    M751QENT **pd4;
    M751PQ *self = v;
    M751PQ *self2 = self;
    M751PQ *srcv = src;
    M751PQ *volatile src2 = srcv;
    u8 *pc1;
    M751QENT *last;
    M751QENT *first;
    u8 *pc2;
    M751QENT *mlast;
    M751QENT *mfirst;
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
    fn_1_21B20(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_227EC(mfirst, mlast, pc2);
    return v;
}
#pragma dont_inline reset

/* push_heap. */
void fn_1_225A0(M751QENT *first, M751QENT *last, u8 *cmp)
{
    s32 parent;
    s32 n = last - first;
    M751QENT *pp;
    M751QENT *cp;

    if (n >= 2) {
        parent = (--n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M751QENT tmp;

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

/* pop_heap. */
void fn_1_226C8(M751QENT *first, M751QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M751QENT t2;
    M751QENT t1;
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
            fn_1_22974(first, n, 0, &t2, pc);
        }
    }
}

/* make_heap. */
static inline void M751HeapAdjust(M751QENT *first, s32 len, s32 hole, M751QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_22974(first, len, hole, val, pc);
}

void fn_1_227EC(M751QENT *first, M751QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M751QENT *pp;
    M751QENT *cr;
    M751QENT *cl;
    s32 ci;
    s32 child;
    M751QENT *cp;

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
                M751QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M751HeapAdjust(first, n, child, &tmp, *cmp);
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

#pragma dont_inline off
/* adjust_heap (sift down); the comparator (greater) is passed but not read. */
void fn_1_22974(M751QENT *first, s32 len, s32 hole, M751QENT *val, u8 *cmp)
{
    M751QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M751QENT *cp;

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
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_22A60(s32 size, void *p)
{
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Print the message and abort (allocation failure). */
void fn_1_22A68(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}
#pragma dont_inline reset

#pragma dont_inline on
/* Listener constructor: functor base, listener vtable, empty map; registers itself for key. */
M751LISTENER *fn_1_22AA4(M751LISTENER *self, s32 key)
{
    fn_1_1E240(self);
    self->vtbl = lbl_1_data_1530;
    {
        void *p = OpNew(sizeof(TREE));
        void *mp;

        if (p != 0) {
            u8 cb;
            u8 ca;
            TREE *t = p;
            TREE *res;
            TREE *base = t;

            fn_1_235C4(base, &ca, &cb);
            res = t;
            p = res;
        }
        mp = p;
        self->map = mp;
    }
    fn_1_1E348(self, key);
    return self;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Listener dtor: deletes every registered object, then the map. */
#pragma cplusplus on
M751LISTENER *fn_1_22B38(M751LISTENER *self, s16 del)
{
    if (self != 0) {
        TREE *m;

        self->vtbl = lbl_1_data_1530;
        {
            TREENODE *b0;
            TREENODE **pend;
            TREE *t = self->map;
            TREE *tt = t;
            TREENODE *volatile it;
            TREENODE *volatile end;
            TREENODE *volatile btmp;
            TREENODE *volatile etmp;
            TREENODE **pbeg;
            TREENODE **pend0;
            void *obj;

            pbeg = &tt->begin;
            b0 = *pbeg;
            btmp = b0;
            it = btmp;
            pend0 = (TREENODE **)&tt->root;
            pend = pend0;
            etmp = (TREENODE *)pend;
            end = etmp;
            while (it != end) {
                TREEPAIR *pr = &it->pair;

                obj = pr->val;
                if (obj != 0) {
                    obj = ((M751V0 *)obj)->Dtor(1);
                }
                fn_1_1EBB8((void *)&it);
            }
        }
        if ((void *)&self->map != 0) {
            m = self->map;
            if (m != 0) {
                if (m != 0) {
                    if (m != 0) {
                        TREENODE **pr0 = &m->root;
                        TREENODE **pr = pr0;
                        TREENODE **pr2;
                        TREENODE **pr20;

                        if (*pr != 0) {
                            pr20 = &m->root;
                            pr2 = pr20;
                            fn_1_23084(m, *pr2);
                        }
                    }
                }
                OpDelete(m);
            }
        }
        fn_1_1E25C(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Register obj under type key. */
void fn_1_22C78(M751LISTENER *self, void *obj, s32 key)
{
    TREEPAIR pair;
    TREENODE *res;
    TREE *m;
    TREE *t;

    pair.key = key;
    pair.val = obj;
    t = self->map;
    m = t;
    fn_1_234F0(&res, m, &pair);
}

#pragma dont_inline on
/* Call every functor registered for the event's key. */
#pragma cplusplus on
void fn_1_22CE0(M751LISTENER *b, s32 *ev)
{
    TREE *m = b->map;
    TREE *mp = m;
    TREENODE *volatile it;
    TREENODE *volatile end;
    TREENODE *lo;
    TREENODE *hi;

    fn_1_22F54(&lo, mp, ev + 1);
    it = lo;
    fn_1_22FEC(&hi, mp, ev + 1);
    end = hi;
    while (it != end) {
        TREEPAIR *pr = &it->pair;

        ((M751VFunctor *)pr->val)->Call(ev);
        fn_1_1EBB8((TREENODE **)&it);
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Pointer holder dtor: free the map the holder points to. */
void *fn_1_22D88(void **pp, s16 del)
{
    if (pp != 0) {
        SPRCACHE *m = *pp;

        if (m != 0) {
            if (m != 0) {
                if (m != 0) {
                    SPRNODE **p = SprRoot(m);

                    if (*p != 0) {
                        SPRNODE **q = SprRoot(m);

                        fn_1_23084(m, *q);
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

SPRCACHE *fn_1_22E28(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_23084(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* operator delete(allocator, ptr). */
void fn_1_22EAC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_22ED4(void *alloc, void *p)
{
}
#pragma dont_inline reset

SPRCACHE *fn_1_22ED8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_23084(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* lower_bound(key). */
void fn_1_22F54(TREENODE **out, TREE *m, s32 *key)
{
    TREENODE *cur;
    TREENODE *best;
    TREENODE **cr;
    TREENODE **o2;
    TREENODE **cr0;
    TREENODE **b0;
    u8 *cp;
    TREENODE **o1;
    u8 *volatile c;

    cr0 = &m->root;
    cr = cr0;
    cur = *cr;
    b0 = &m->root;
    best = (TREENODE *)b0;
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

/* upper_bound(key). */
void fn_1_22FEC(TREENODE **out, TREE *m, s32 *key)
{
    TREENODE *cur;
    TREENODE *best;
    TREENODE **cr;
    TREENODE **o2;
    TREENODE **cr0;
    TREENODE **b0;
    u8 *cp;
    TREENODE **o1;
    u8 *volatile c;

    cr0 = &m->root;
    cr = cr0;
    cur = *cr;
    b0 = &m->root;
    best = (TREENODE *)b0;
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

/* Erase helpers for fn_1_23084. */
#define SPRF_ERASE3(c)     if ((c)->left != 0) {         fn_1_23084(m, (c)->left);     }     if ((c)->right != 0) {         fn_1_23084(m, (c)->right);     }     fn_1_22ED4(fn_1_234EC(m), &(c)->pair);     fn_1_22EAC(fn_1_234E4(m), (c), 1);

#define SPRF_ERASE2(b)     if ((b)->left != 0) {         SPRNODE *c = (b)->left;         SPRF_ERASE3(c)     }     if ((b)->right != 0) {         SPRNODE *c = (b)->right;         SPRF_ERASE3(c)     }     fn_1_234EC(m);     fn_1_234E4(m);     OpDelete(b);

#define SPRF_ERASE1(a)     if ((a)->left != 0) {         SPRNODE *b = (a)->left;         SPRF_ERASE2(b)     }     if ((a)->right != 0) {         SPRNODE *b = (a)->right;         SPRF_ERASE2(b)     }     fn_1_23770(m);     fn_1_2376C(&m->root);     OpDelete(a);

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_23084(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23084(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23084(m, (c)->right);      }      fn_1_22ED4(fn_1_234EC(m), &(c)->pair);      fn_1_22EAC(fn_1_234E4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23084(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23084(m, (c)->right);      }      fn_1_22ED4(fn_1_234EC(m), &(c)->pair);      fn_1_22EAC(fn_1_234E4((SPRCACHE *)m), (c), 1);      }      fn_1_234EC(m);      fn_1_234E4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23084(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23084(m, (c)->right);      }      fn_1_22ED4(fn_1_234EC(m), &(c)->pair);      fn_1_22EAC(fn_1_234E4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23084(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23084(m, (c)->right);      }      fn_1_22ED4(fn_1_234EC(m), &(c)->pair);      fn_1_22EAC(fn_1_234E4((SPRCACHE *)m), (c), 1);      }      fn_1_234EC(m);      fn_1_234E4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_23770(m);      fn_1_2376C(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23084(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23084(m, (c)->right);      }      fn_1_22ED4(fn_1_234EC(m), &(c)->pair);      fn_1_22EAC(fn_1_234E4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23084(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23084(m, (c)->right);      }      fn_1_22ED4(fn_1_234EC(m), &(c)->pair);      fn_1_22EAC(fn_1_234E4((SPRCACHE *)m), (c), 1);      }      fn_1_234EC(m);      fn_1_234E4((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_23084(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23084(m, (c)->right);      }      fn_1_22ED4(fn_1_234EC(m), &(c)->pair);      fn_1_22EAC(fn_1_234E4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_23084(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_23084(m, (c)->right);      }      fn_1_22ED4(fn_1_234EC(m), &(c)->pair);      fn_1_22EAC(fn_1_234E4((SPRCACHE *)m), (c), 1);      }      fn_1_234EC(m);      fn_1_234E4((SPRCACHE *)m);      OpDelete(b);      }      fn_1_23770(m);      fn_1_2376C(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_234E4(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_234EC(void *a)
{
    return a;
}
#pragma dont_inline reset

/* map::insert without the duplicate check: finds the slot and links a node; *out = the new node. */
void fn_1_234F0(TREENODE **out, TREE *m, TREEPAIR *pair)
{
    TREENODE *parent;
    TREENODE *cur;
    u8 left;
    u8 upd;
    TREENODE **cr;
    TREENODE **po2;
    TREENODE *nn;
    TREENODE **p0;
    TREENODE **cr0;
    u8 *cp;
    TREENODE **po;
    u8 *volatile c;

    p0 = &m->root;
    parent = (TREENODE *)p0;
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
    nn = fn_1_23604(m, parent, left, upd, pair);
    *out = nn;
    po = out;
    po2 = po;
    (void)po2; /* MATCH HACK */
    (void)po2; /* MATCH HACK */
}

#pragma dont_inline on
void fn_1_235C4(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
SPRNODE *fn_1_23604(SPRCACHE *m, SPRNODE *parent, volatile u8 left, volatile u8 upd, SPRPAIR *pair)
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
        fprintf(&__files[2], lbl_1_data_1540);
        fn_800F6464();
    }
    {
        SPRNODE **ra = &m->root;
        SPRNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_155B);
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

        fn_1_192A4(n3, *r);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_2376C(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_23770(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */
void *fn_1_23774(void *obj, s32 type)
{
    M751OBJ *base = ((M751OBJ *)obj);
    M751REG *tmp;
    M751REG *reg;

    fn_1_25E14((LNODE *)base);
    ((M751OBJ *)obj)->vtbl = (void **)lbl_1_data_1578;
    ((M751OBJ *)obj)->type = type;
    tmp = lbl_1_bss_3C;
    reg = tmp;
    fn_1_23BF8(reg, ((M751OBJ *)obj));
    return ((M751OBJ *)obj);
}
#pragma dont_inline reset

void *fn_1_237F8(M751VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_25E20((LNODE *)v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_23850(void *obj, s16 del)
{
    if (obj != 0) {
        ((M751OBJ *)obj)->vtbl = (void **)lbl_1_data_1578;
        if (obj != 0) {
            fn_1_25E20((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Registry ctor: becomes the singleton, builds the three maps. */
M751REG *fn_1_238BC(M751REG *thisP)
{
    M751REG *self;
    REGMAP *pre;
    REGMAP *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_3C = thisP;
    self = thisP;
    fn_1_250B0(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_256B0(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_256B0(post, &postCmp[0], &postCmp[1]);
    return thisP;
}
#pragma dont_inline reset

SPRCACHE *fn_1_23948(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_250F0(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* LnEmpty for fn_1_239CC. */
static u8 M751_RegListEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    (void)r; /* MATCH HACK */
    return r;
}

/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads
 * and the maps. Not in a dont_inline region. */
#pragma cplusplus on
void *fn_1_239CC(void *obj, s16 volatile del)
{
#define self ((M751REG *)obj)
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
                fn_1_25E20((LNODE *)h2, 0);
                OpDelete(h2);
            }
            fn_1_1EBB8(&it);
        }
        if (&self->post != 0) {
            if (&self->post != 0) {
                p1 = &self->post.root;
                p1r = p1;
                if (*p1r != 0) {
                    q1 = &self->post.root;
                    q1r = q1;
                    fn_1_250F0((SPRCACHE *)&self->post, (SPRNODE *)*q1r);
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
                    fn_1_250F0((SPRCACHE *)&self->pre, (SPRNODE *)*q2r);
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
                    fn_1_24AF0((SPRCACHE *)&self->types, (SPRNODE *)*q3r);
                }
            }
        }
        if (self != 0) {
            lbl_1_bss_3C = 0;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
#undef self
}
#pragma cplusplus reset

#pragma dont_inline on
void fn_1_23BF8(M751REG *reg, M751OBJ *obj)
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
    fn_1_2466C(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_25E14(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_24F5C(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; /* MATCH HACK */
    fn_1_25ED8((LNODE *)obj, lst);
}
#pragma dont_inline reset

#pragma dont_inline on
/* for_each callback: runs the object update (vtable +0xC). */
#pragma cplusplus on
void fn_1_23CE0(void *volatile obj) /* MATCH HACK */
{
    ((M751V8 *)obj)->Update();
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
#pragma cplusplus on
void fn_1_23D14(M751REG *reg, REGPAIR *pair)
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
    if (fn_1_242CC(key) != 0) {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_249E4(&tmp, &reg->pre, &key);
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
            pv = (void **)&fn_1_24778(&reg->pre, &key)->val;
            ((void (*)(void))*pv)();
        }
        fn_1_25B58((LNODE *)pair->val, fn_1_23CE0);
        f0 = (REGNODE *)&reg->post.root;
        f1 = f0;
        end2 = f1;
        pf = &end2;
        fn_1_249E4(&tmp2, &reg->post, &key);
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
            pw = (void **)&fn_1_24778(&reg->post, &key)->val;
            ((void (*)(void))*pw)();
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* Per-frame engine tick: runs fn_1_1B3FC for every type. */
#pragma cplusplus on
typedef void (M751Cls::*M751PMFARG)(void *);

void EngineUpdateB(void)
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
    M751REG *volatile t1;
    M751REG *volatile t2;
    M751DELEGATE *volatile pm3;
    M751BOUND *volatile pb0;
    M751BOUND *volatile pb1;
    REGNODE *volatile e0;
    REGNODE *volatile *volatile pe1;
    REGNODE *volatile *volatile pi1;
    REGPAIR *volatile pp0;
    M751REG *reg;
    M751BOUND *pb;
    M751BOUND *pb2;
    REGNODE *volatile *pe;
    REGNODE *volatile *pe2;
    REGNODE **pbeg;
    REGNODE *volatile *pi;
    REGNODE *volatile *pi2;
    M751REG *ra;
    M751REG *rb;
    REGPAIR *pp;
    M751REG *rc;
    void *o;
    REGNODE *e1;
    REGNODE *b0;

    t1 = lbl_1_bss_3C;
    t2 = t1;
    reg = t2;
    m1 = lbl_1_data_1588;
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
        fn_1_1EBB8((REGNODE **)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_24030(s32 key, void (*fn)(void))
{
    REGINS res;
    REGPAIR p2;
    REGPAIR p1;
    REGNODE *volatile end;
    REGNODE *volatile it;
    REGNODE *tmp;
    M751REG *reg;
    REGNODE *volatile *pe;
    REGNODE *volatile *pi;
    void **pv;
    s32 k;
    void (*f)(void);
    REGNODE *e1;
    M751REG *r1;
    M751REG *r2;
    REGNODE *e0;
    REGNODE *volatile *pi2;
    s32 eq;
    s32 eq2;
    u8 ne;

    r1 = lbl_1_bss_3C;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_248A0(&reg->pre, &key);
    } else {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_249E4(&tmp, &reg->pre, &key);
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
            fn_1_2555C(&res, &reg->pre, &p2);
        } else {
            pv = (void **)&fn_1_24778(&reg->pre, &key)->val;
            *pv = fn;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_24138(s32 key, void (*fn)(void))
{
    REGINS res;
    REGPAIR p2;
    REGPAIR p1;
    REGNODE *volatile end;
    REGNODE *volatile it;
    REGNODE *tmp;
    M751REG *reg;
    REGNODE *volatile *pe;
    REGNODE *volatile *pi;
    void **pv;
    s32 k;
    void (*f)(void);
    REGNODE *e1;
    M751REG *r1;
    M751REG *r2;
    REGNODE *e0;
    REGNODE *volatile *pi2;
    s32 eq;
    s32 eq2;
    u8 ne;

    r1 = lbl_1_bss_3C;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_248A0(&reg->post, &key);
    } else {
        e0 = (REGNODE *)&reg->post.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_249E4(&tmp, &reg->post, &key);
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
            fn_1_2555C(&res, &reg->post, &p2);
        } else {
            pv = (void **)&fn_1_24778(&reg->post, &key)->val;
            *pv = fn;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* The list head of a type, or NULL. */
LNODE *fn_1_24240(s32 key)
{
    M751REG *reg;
    REGPAIR *pp;
    REGNODE *e1;
    M751REG *a;
    M751REG *b;
    REGNODE *e0;
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;

    a = lbl_1_bss_3C;
    b = a;
    reg = b;
    fn_1_2466C(&found, &reg->types, &key);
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
/* Number of live objects of a type. */
s32 fn_1_242CC(s32 key)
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
    M751REG *tmp3;
    LNODE *q;
    REGPAIR *pp;
    M751REG *reg;
    M751REG *r23;
    REGNODE *e2;
    M751REG *tmp;
    M751REG *tmp2;
    REGNODE *e1;
    LNODE *p1;
    LNODE *p2;

    keyc = key;
    tmp = lbl_1_bss_3C;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_2466C(&found, &reg->types, &keyc);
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
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_243C0(s32 key, M751INTVEC *out)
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
    M751REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M751REG *reg;
    M751REG *r23;
    REGNODE *e2;
    M751REG *tmp;
    M751REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_3C;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_2466C(&found, &reg->types, &keyc);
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
#pragma dont_inline reset

SPRCACHE *fn_1_244F0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_250F0(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_2456C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_24AF0(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_245F0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_24AF0(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Map lookup: *out = the node with the key, or end() (&m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2466C {
extern "C" __iterator fn_1_2466C(__int_map *self, const s32 &key)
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


static REGPAIR *RegPairInit(REGPAIR *p, s32 *k, void **v)
{
    p->key = *k;
    p->val = *v;
    return p;
}

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
REGPAIR *fn_1_24778(REGMAP *m, s32 *key)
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
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;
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
        return &fn_1_25858(m, parent, left, upd, RegPairInit(&pair, key, (void **)&nv))->pair;
    }
    return &pred->pair;
}

u8 fn_1_248A0(REGMAP *m, s32 *key)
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
    fn_1_259C0(m, &pit->n);
    return 1;
}

/* Map find (pre/post lists), same as fn_1_2466C. */
#pragma cplusplus on
namespace std {
namespace __fn_1_249E4 {
extern "C" __iterator fn_1_249E4(__int_map *self, const s32 &key)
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


/* Same three-level unrolled erase as SPR_ERASE1/2/3, with the 0x24AF0 helpers. */
#define SPRY_ERASE3(c)     if ((c)->left != 0) {         fn_1_24AF0(m, (c)->left);     }     if ((c)->right != 0) {         fn_1_24AF0(m, (c)->right);     }     fn_1_25CD8(fn_1_24F58(m), &(c)->pair);     fn_1_25CB0(fn_1_24F50(m), (c), 1);

#define SPRY_ERASE2(b)     if ((b)->left != 0) {         SPRNODE *c = (b)->left;         SPRY_ERASE3(c)     }     if ((b)->right != 0) {         SPRNODE *c = (b)->right;         SPRY_ERASE3(c)     }     fn_1_24F58(m);     fn_1_24F50(m);     OpDelete(b);

#define SPRY_ERASE1(a)     if ((a)->left != 0) {         SPRNODE *b = (a)->left;         SPRY_ERASE2(b)     }     if ((a)->right != 0) {         SPRNODE *b = (a)->right;         SPRY_ERASE2(b)     }     fn_1_25CA4(m);     fn_1_25CA0(&m->root);     OpDelete(a);

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_24AF0(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24AF0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24AF0(m, (c)->right);      }      fn_1_25CD8(fn_1_24F58(m), &(c)->pair);      fn_1_25CB0(fn_1_24F50((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24AF0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24AF0(m, (c)->right);      }      fn_1_25CD8(fn_1_24F58(m), &(c)->pair);      fn_1_25CB0(fn_1_24F50((SPRCACHE *)m), (c), 1);      }      fn_1_24F58(m);      fn_1_24F50((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24AF0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24AF0(m, (c)->right);      }      fn_1_25CD8(fn_1_24F58(m), &(c)->pair);      fn_1_25CB0(fn_1_24F50((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24AF0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24AF0(m, (c)->right);      }      fn_1_25CD8(fn_1_24F58(m), &(c)->pair);      fn_1_25CB0(fn_1_24F50((SPRCACHE *)m), (c), 1);      }      fn_1_24F58(m);      fn_1_24F50((SPRCACHE *)m);      OpDelete(b);      }      fn_1_25CA4(m);      fn_1_25CA0(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24AF0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24AF0(m, (c)->right);      }      fn_1_25CD8(fn_1_24F58(m), &(c)->pair);      fn_1_25CB0(fn_1_24F50((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24AF0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24AF0(m, (c)->right);      }      fn_1_25CD8(fn_1_24F58(m), &(c)->pair);      fn_1_25CB0(fn_1_24F50((SPRCACHE *)m), (c), 1);      }      fn_1_24F58(m);      fn_1_24F50((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_24AF0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24AF0(m, (c)->right);      }      fn_1_25CD8(fn_1_24F58(m), &(c)->pair);      fn_1_25CB0(fn_1_24F50((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_24AF0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_24AF0(m, (c)->right);      }      fn_1_25CD8(fn_1_24F58(m), &(c)->pair);      fn_1_25CB0(fn_1_24F50((SPRCACHE *)m), (c), 1);      }      fn_1_24F58(m);      fn_1_24F50((SPRCACHE *)m);      OpDelete(b);      }      fn_1_25CA4(m);      fn_1_25CA0(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_24F50(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_24F58(void *a)
{
    return a;
}
#pragma dont_inline reset

REGINS *fn_1_24F5C(REGINS *out, REGMAP *m, REGPAIR *pair)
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
        cur = fn_1_256F0(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_1596 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_1597 & 0xFF); /* MATCH HACK */
    return out;
}

void fn_1_250B0(REGMAP *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        REGNODE *r = (REGNODE *)&m->root;
        REGNODE **bp = &m->begin;

        *bp = r;
    }
}

/* Same three-level unrolled erase as SPR_ERASE1/2/3, with the 0x250F0 helpers. */
#define SPRX_ERASE3(c)     if ((c)->left != 0) {         fn_1_250F0(m, (c)->left);     }     if ((c)->right != 0) {         fn_1_250F0(m, (c)->right);     }     fn_1_25D04(fn_1_25558(m), &(c)->pair);     fn_1_25CDC(fn_1_25550(m), (c), 1);

#define SPRX_ERASE2(b)     if ((b)->left != 0) {         SPRNODE *c = (b)->left;         SPRX_ERASE3(c)     }     if ((b)->right != 0) {         SPRNODE *c = (b)->right;         SPRX_ERASE3(c)     }     fn_1_25558(m);     fn_1_25550(m);     OpDelete(b);

#define SPRX_ERASE1(a)     if ((a)->left != 0) {         SPRNODE *b = (a)->left;         SPRX_ERASE2(b)     }     if ((a)->right != 0) {         SPRNODE *b = (a)->right;         SPRX_ERASE2(b)     }     fn_1_25CAC(m);     fn_1_25CA8(&m->root);     OpDelete(a);

#pragma dont_inline on
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_250F0(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_250F0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_250F0(m, (c)->right);      }      fn_1_25D04(fn_1_25558(m), &(c)->pair);      fn_1_25CDC(fn_1_25550((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_250F0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_250F0(m, (c)->right);      }      fn_1_25D04(fn_1_25558(m), &(c)->pair);      fn_1_25CDC(fn_1_25550((SPRCACHE *)m), (c), 1);      }      fn_1_25558(m);      fn_1_25550((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_250F0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_250F0(m, (c)->right);      }      fn_1_25D04(fn_1_25558(m), &(c)->pair);      fn_1_25CDC(fn_1_25550((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_250F0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_250F0(m, (c)->right);      }      fn_1_25D04(fn_1_25558(m), &(c)->pair);      fn_1_25CDC(fn_1_25550((SPRCACHE *)m), (c), 1);      }      fn_1_25558(m);      fn_1_25550((SPRCACHE *)m);      OpDelete(b);      }      fn_1_25CAC(m);      fn_1_25CA8(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_250F0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_250F0(m, (c)->right);      }      fn_1_25D04(fn_1_25558(m), &(c)->pair);      fn_1_25CDC(fn_1_25550((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_250F0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_250F0(m, (c)->right);      }      fn_1_25D04(fn_1_25558(m), &(c)->pair);      fn_1_25CDC(fn_1_25550((SPRCACHE *)m), (c), 1);      }      fn_1_25558(m);      fn_1_25550((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_250F0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_250F0(m, (c)->right);      }      fn_1_25D04(fn_1_25558(m), &(c)->pair);      fn_1_25CDC(fn_1_25550((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_250F0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_250F0(m, (c)->right);      }      fn_1_25D04(fn_1_25558(m), &(c)->pair);      fn_1_25CDC(fn_1_25550((SPRCACHE *)m), (c), 1);      }      fn_1_25558(m);      fn_1_25550((SPRCACHE *)m);      OpDelete(b);      }      fn_1_25CAC(m);      fn_1_25CA8(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_25550(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_25558(void *a)
{
    return a;
}
#pragma dont_inline reset

REGINS *fn_1_2555C(REGINS *out, REGMAP *m, REGPAIR *pair)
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
        cur = fn_1_25858(m, parent, left, upd, pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_1594 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_1595 & 0xFF); /* MATCH HACK */
    return out;
}

void fn_1_256B0(REGMAP *m, u8 *a, u8 *b)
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

REGNODE *fn_1_256F0(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, REGPAIR *pair)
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
        fprintf(&__files[2], lbl_1_data_15CF);
        fn_800F6464();
    }
    {
        REGNODE **ra = &m->root;
        REGNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_15B5);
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

        fn_1_192A4((SPRNODE *)n3, (SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

REGNODE *fn_1_25858(REGMAP *m, REGNODE *parent, volatile u8 left, volatile u8 upd, REGPAIR *pair)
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
        fprintf(&__files[2], lbl_1_data_15CF);
        fn_800F6464();
    }
    {
        REGNODE **ra = &m->root;
        REGNODE **volatile rv = ra;
    }
    n = OpNew(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_15B5);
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

        fn_1_192A4((SPRNODE *)n3, (SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

/* Erases the node at *it (advances *it to the successor when it is the begin node). */
void fn_1_259C0(REGMAP *m, REGNODE **it)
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
    fn_1_20900((FNNODE *)node, (FNNODE *)*r);
    OpDelete(node);
    (void)node; /* MATCH HACK */
    sp = &m->size;
    (*sp)--;
}

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_25AFC(M751VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_3C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
static u8 LEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}
void fn_1_25B58(LNODE *list, void (*fn)(void *obj))
{
    if (!LEmpty(list)) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_25E14(t);
        fn_1_25F08(list, &tmp);
        while (!LEmpty(&tmp)) {
            LNODE *n;

            {
                LNODE *a = tmp.next;
                LNODE *b = a;

                n = b;
            }

            fn_1_25E84(n);
            fn_1_25ED8(n, list);
            fn(n);
        }
        fn_1_25E20(&tmp, 0);
    }
}

void *fn_1_25C48(M751VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_25E20((LNODE *)v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
void fn_1_25CA0(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_25CA4(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_25CA8(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_25CAC(void *a)
{
}
#pragma dont_inline reset

#pragma dont_inline on
/* operator delete(allocator, ptr). */
void fn_1_25CB0(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_25CD8(void *alloc, void *p)
{
}
#pragma dont_inline reset

#pragma dont_inline on
/* operator delete(allocator, ptr). */
void fn_1_25CDC(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_25D04(void *alloc, void *p)
{
}
#pragma dont_inline reset

void *fn_1_25D08(M751HOOK *thisP)
{

    fn_1_27884((M751MODELREC *)thisP, fn_1_25DD0);
    thisP->vtbl = lbl_1_data_15F0;
    fn_1_2818C((M751MODELREC *)thisP, thisP);
    return thisP;
}

void *fn_1_25D5C(M751HOOK *thisP, s16 del)
{

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_15F0;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_27C04((M751MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Hu3D hook callback: forwards to the owner's virtual draw (vtbl +0xC). */
#pragma cplusplus on
/* C++ view of M751HOOK: data word, vptr at 4; slot 0 is vtable + 8. */
struct M751VHook {
    /* 0x00 */ s32 unk0;
    virtual void Dtor(void);
    virtual void Draw(Mtx *mtx);
};

void fn_1_25DD0(HU3D_MODEL *model, Mtx *mtx)
{
    ((M751VHook *)model->hookData)->Draw(mtx);
}
#pragma cplusplus reset

void fn_1_25E14(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

/* Unlink (and optionally delete). */
void *fn_1_25E20(LNODE *n, s16 del)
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

/* Unlink and self-link. */
void fn_1_25E84(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

/* Insert n after pos. */
void fn_1_25EA8(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

/* Insert n before pos. */
void fn_1_25ED8(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

/* Moves every node of `this` before `other`. */
void fn_1_25F08(LNODE *thisP, LNODE *other)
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

/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_25F90(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = (LSN *)fn_1_26048(cmp, (M751LINKS *)thisP->next);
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

#pragma cplusplus on
/* Sorts a 0-terminated chain by splitting it in two, sorting each half and merging them (MP6 sortChain). */
M751LINKS *fn_1_26048(LSNCMP cmp, M751LINKS *head)
{
    if (head == 0)
        return 0;
    if (static_cast<M751LsnNode_s *>(head)->next == 0)
        return head;
    M751LINKS *first = head;
    M751LINKS *second = (M751LINKS *)fn_1_266F0((LSN *)first);
    first = fn_1_26048(cmp, first);
    second = fn_1_26048(cmp, second);
    return (M751LINKS *)fn_1_26744(cmp, (LSN *)static_cast<M751LsnNode_s *>(first), (LSN *)static_cast<M751LsnNode_s *>(second));
}
#pragma cplusplus reset

#pragma dont_inline on
LSN *fn_1_266F0(LSN *a)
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
LSN *fn_1_26744(LSNCMP cmp, LSN *a, LSN *b)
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

GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    ShellInst = thisP;
    thisP->vtbl = &ShellBaseVtbl;
    thisP->mode = 0;
    thisP->retHis = 1;
    ThreadBaseNop();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &ShellBaseVtbl;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = ShellInst;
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
            ShellInst = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
#pragma cplusplus on
void GameShell_Start(GAMESHELL *volatile shell, s32 volatile objMax, s32 volatile prio) /* MATCH HACK */
{
    OMOBJMAN *objMan = omInitObjMan(objMax, prio);

    omGameSysInit(objMan);
    ((GameShellV *)shell)->Setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma cplusplus on
void GameShell_StartActor(GAMESHELL *volatile shell) /* MATCH HACK */
{
    OMOBJMAN *objMan = MgActorObjectSetup();

    ((GameShellV *)shell)->Setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus reset

void GameShell_SetNoFade(void)
{
    ShellNoFade = 1;
}

void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (ShellNoFade == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = GameShell_ExitObjFunc;
    } else {
        GAMESHELL *shell = ShellGet();

        GameShell_IsFinal(shell);
    }
}

#pragma cplusplus on
void GameShell_IsFinal(GAMESHELL *shell)
{
    s32 done;

    ((GameShellV *)shell)->Update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
    (void)done; /* MATCH HACK */
    (void)done;
}
#pragma cplusplus reset

#pragma cplusplus on
void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        GameShell_IsFinal(shell);
        return;
    }
    ((GameShellV *)shell)->OnExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((GameShellV *)del)->Dtor(1);
    }
    CharModelKill(-1);
    if (ShellExitNormal == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma cplusplus reset

void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = ShellInst;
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
    s32 *winner;
    s32 i;
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;

    shell = b;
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
    GAMESHELL *c;

    {
        GAMESHELL *a = ShellInst;
        GAMESHELL *b = a;

        c = b;
    }

    c->mesId = (s16)GMesCreate(2, 0);
}

void GameShell_MesFinish(void)
{
    GAMESHELL *c;

    {
        GAMESHELL *a = ShellInst;
        GAMESHELL *b = a;

        c = b;
    }

    c->mesId = (s16)GMesCreate(2, 1);
}

#pragma cplusplus on
s32 GameShell_MesDone(void)
{
    GAMESHELL *shell;
    s32 done;
    GAMESHELL *a = ShellInst;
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

void GameShell_ShowResult(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = ShellTimeB;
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
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *shell;

        {
            GAMESHELL *a = ShellInst;
            GAMESHELL *b = a;

            shell = b;
        }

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
    ShellExitNormal = 1;
    omSysExitReq = 1;
}

void fn_1_27188(void)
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

/* Release of the view base: clears the singleton. */
M751VIEW *fn_1_2724C(M751VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        ShellInst = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_272A8(void)
{
    lbl_1_bss_90 = SecToFrames(2);
    ShellTimeB = (s32)SecToFramesF(3.5);
    lbl_1_bss_98 = (s32)SecToFramesF(3.5);
}

void fn_1_27328(void)
{
}

/* Quaternion rotating direction a onto direction b (half angle via sqrt(2 + 2 dot)). */
void fn_1_2732C(Quaternion *q, Vec *a, Vec *b)
{
    Vec na;
    Vec nb;
    Vec cross;
    f32 d1;
    f32 d2;
    f64 s;

    PSVECNormalize(a, &na);
    PSVECNormalize(b, &nb);
    d1 = PSVECDotProduct(&na, &nb);
    d2 = d1;
    s = sqrt(2.0 + 2.0 * d2);
    q->w = s / 2.0;
    s = 1.0 / s;
    PSVECCrossProduct(&na, &nb, &cross);
    q->x = cross.x * s;
    q->y = cross.y * s;
    q->z = cross.z * s;
}

/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_27688(M751MODELREC *thisP)
{
    if (lbl_1_bss_A0 != 0) {
        fn_1_27C4C(thisP, 0x4000);
    }
    if (lbl_1_bss_A1 != 0) {
        fn_1_27C4C(thisP, 0x40000040);
        fn_1_27C4C(thisP, 0x40000001);
    }
}

M751MODELREC *fn_1_27704(M751MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_27688(thisP);
    return thisP;
}

M751MODELREC *fn_1_277A0(M751MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_277E4(thisP, dataNum);
    return thisP;
}

void fn_1_277E4(M751MODELREC *thisP, s32 dataNum)
{
    fn_1_27C04(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_27688(thisP);
}

void *fn_1_27884(M751MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_27688(thisP);
    return thisP;
}

/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_27920(s32 n)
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

M751MODELREC *fn_1_2798C(M751MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_27920(kind));

    thisP->model = id;
    fn_1_27688(thisP);
    return thisP;
}

/* Copy constructor: link to the source model. */
M751MODELREC *fn_1_27AA0(M751MODELREC *thisP, M751MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_27688(thisP);
    return thisP;
}

M751MODELREC *fn_1_27B50(M751MODELREC *thisP, M751MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_27688(thisP);
    return thisP;
}

/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_27C04(M751MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_27C4C(M751MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_27C84(M751MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

u32 fn_1_27CBC(M751MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_27CF0(M751MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_27D6C(M751MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_27DB4(M751MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_27DFC(M751MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_27E44(M751MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

/* Y rotation only. */
void fn_1_27E8C(M751MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_27EDC(M751MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_27F18(M751MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_27F60(M751MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_27FA8(M751MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_27FE0(M751MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_28018(M751MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_28050(M751MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_2809C(M751MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_28104(M751MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

/* Ambient colour (R, B, G order as stored). */
void fn_1_28148(M751MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_2818C(M751MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_281AC(M751MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_281CC(M751MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_28234(M751MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M751NODE *fn_1_28278(M751MODELREC *thisP, const char *name)
{
    M751NODE *obj = (M751NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_282C4(M751MODELREC *thisP, M751VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M751INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}

void fn_1_28370(M751MODELREC *thisP, M751VEC *out, char *name)
{
    M751VEC tmp;
    M751VEC *a = &tmp;
    M751VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_1BAA8(b, 1, (s32 *)&name);
    fn_1_28528(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

/* Vector buffer owners: free the buffer, then the object itself. */
M751INTVEC *fn_1_28408(M751INTVEC *thisP, s16 del)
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

M751INTVEC *fn_1_2849C(M751INTVEC *thisP, s16 del)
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

void fn_1_28528(M751MODELREC *thisP, M751VEC *out, M751VEC *names)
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
            VecInsert((M751INTVEC *)out, (s32 *)at, 1, (s32 *)o2);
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
                    er = (char **)fn_1_292B0(out, (void **)it);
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

void fn_1_286A4(M751MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}

/* Object visibility bits live in the const data (+8) flags. */
void fn_1_286D4(M751MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_28738(M751MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_2879C(M751MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_287CC(M751MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_287FC(M751MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

void fn_1_28834(M751MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

void fn_1_28864(M751MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_288C8(M751MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_28928(M751MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_28988(M751MODELREC *thisP, char *objName)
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

void fn_1_28A1C(M751MODELREC *thisP, char *objName)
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

Vec *fn_1_28AB0(M751MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_28B00(M751MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

void fn_1_28B38(M751MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

void fn_1_28B70(M751MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_28BA8(M751MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_28C20(M751MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

f32 fn_1_28CA4(M751MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_28CD8(M751MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_28D0C(M751MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_28D40(M751MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_28D74(M751MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_28DA8(M751MODELREC *thisP, f32 speed, u8 inFrames)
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

void fn_1_28EB0(M751MODELREC *thisP, f32 speed, u8 inFrames)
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

u8 fn_1_28F50(M751MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

/* Shape motion finished? (1 when there is none) */
s32 fn_1_28FB8(M751MODELREC *thisP)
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

u8 fn_1_290E0(M751MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_29124(M751MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void fn_1_29154(M751MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_29184(M751MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_291C4(M751MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_29204(M751MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

/* Moves model `dst` to the position of an object of this model. */
void fn_1_29234(M751MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

void fn_1_29288(void)
{
    lbl_1_bss_A0 = 1;
}

void fn_1_2929C(void)
{
    lbl_1_bss_A1 = 1;
}

void **fn_1_292B0(M751VEC *v, void **it)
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
/* Model with a motion list: load the model, empty list. */
M751MOTMDL *fn_1_29340(M751MOTMDL *thisP, s32 volatile file)
{
    fn_1_277A0(&thisP->rec, file);
    {
        M751INTVEC *a = &thisP->motions;
        M751INTVEC *v = a;

        v->unk0 = 0;
        v->count = 0;
        v->data = NULL;
    }
    return thisP;
}
#pragma dont_inline reset

void *fn_1_293AC(M751VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_2A254(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_2940C(M751VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_2A254(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
/* Model with a motion list: copy of another model, empty list. */
M751MOTMDL *fn_1_29464(M751MOTMDL *thisP, M751MODELREC *volatile src)
{
    fn_1_27B50(&thisP->rec, src);
    {
        M751INTVEC *a = &thisP->motions;
        M751INTVEC *v = a;

        v->unk0 = 0;
        v->count = 0;
        v->data = NULL;
    }
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on

/* Model with a motion list dtor. */
M751MOTMDL *fn_1_294D0(M751MOTMDL *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->motions != 0) {
            if (&thisP->motions != 0) {
                fn_1_2A254((M751VEC *)&thisP->motions, 0);
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_27C04(&thisP->rec, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Load a joint motion and append it to the list. */
void fn_1_2955C(M751MOTMDL *thisP, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M751MOTENT *pos;
    M751MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)thisP->rec.model;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = (void **)&thisP->motions.data;
    pos = (M751MOTENT *)*pd + thisP->motions.count;
    fn_1_29C1C((M751VEC *)&thisP->motions, pos, 1, &ent);
}

/* Load a list of joint motions. */
void fn_1_295F8(M751MOTMDL *thisP, s32 *files, s32 n)
{
    s32 *end = files + n;
    s32 *p;

    for (p = files; p != end; p++) {
        u32 key = *p;
        void **pd;
        s16 mot;
        void *d;
        u32 k2;
        s16 m2;
        s16 mid;
        M751MOTENT *pos;
        M751MOTENT ent;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)thisP->rec.model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = (void **)&thisP->motions.data;
        pos = (M751MOTENT *)*pd + thisP->motions.count;
        fn_1_29C1C((M751VEC *)&thisP->motions, pos, 1, &ent);
    }
}

/* Switch to the motion of key at speed 1; attr bits 0x40000007 go to the model. */
void fn_1_296BC(M751MOTMDL *thisP, u32 volatile key, u32 attr)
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

    e0 = (s16)(s32)thisP->rec.model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)thisP->rec.model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_29AA0(thisP, key);
    if (mot != cur) {
        e1 = (s16)(s32)thisP->rec.model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)thisP->rec.model;
        Hu3DMotionSpeedSet(e2, 1.0f);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_27C84(&thisP->rec, resetBits);
        fn_1_27C4C(&thisP->rec, setBits);
    }
}

/* Blend into the motion of key unless it is already current or being shifted to. */
void fn_1_297B0(M751MOTMDL *thisP, s32 volatile file, f32 volatile shift, f32 volatile start, u32 volatile attr)
{
    s16 sh;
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

    e0 = (s16)(s32)thisP->rec.model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)thisP->rec.model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    e2 = (s16)(s32)thisP->rec.model;
    sh = Hu3DMotionShiftIDGet(e2);
    if (sh > 0) {
        sel = sh;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_29AA0(thisP, file);
    if (mot != target) {
        fn_1_27C4C(&thisP->rec, 0x40000002);
        e3 = (s16)(s32)thisP->rec.model;
        Hu3DMotionShiftSet(e3, (s16)mot, start, shift, attr);
        e4 = (s16)(s32)thisP->rec.model;
        Hu3DMotionShiftSpeedSet(e4, 1.0f);
    }
}

/* Overlay motion of key at speed 1. */
void fn_1_298C4(M751MOTMDL *thisP, u32 volatile key)
{
    {
        s16 mdl = (s16)(s32)thisP->rec.model;

        Hu3DMotionOverlaySet(mdl, fn_1_29AA0(thisP, key));
    }
    {
        s16 mdl = (s16)(s32)thisP->rec.model;

        Hu3DMotionOverlaySpeedSet(mdl, 1.0f);
    }
}

#pragma dont_inline reset
#pragma dont_inline on
/* Shape motion of key at speed 1; attr bits 0x400001C0 go to the model, 0x100 also jumps to the end. */
void fn_1_2993C(M751MOTMDL *thisP, u32 volatile key, u32 attr)
{
    s16 id1 = (s16)(s32)thisP->rec.model;
    s16 id2;

    Hu3DMotionShapeSet(id1, fn_1_29AA0(thisP, key));
    id2 = (s16)(s32)thisP->rec.model;
    Hu3DMotionShapeSpeedSet(id2, 1.0f);
    fn_1_27C84(&thisP->rec, 0x400001C0);
    fn_1_27C4C(&thisP->rec, attr & 0x400001C0);
    if ((attr & ~0x40000000) & 0x40000100) {
        fn_1_28B70(&thisP->rec, fn_1_28D74(&thisP->rec));
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_29A0C(M751CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_29AA0((struct M751MotMdl_s *)c, key), attr);
}
#pragma dont_inline reset

/* No motion shift in progress. */
s32 fn_1_29A48(M751MOTMDL *volatile thisP)
{
    s16 mdl = (s16)(s32)thisP->rec.model;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}

#pragma dont_inline on
/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_29A8C(M751MOTENT *e, u32 key)
{
    return e->key == key;
}
#pragma dont_inline reset

/* Motion id for a key; loads and caches the joint motion on first use. */
s16 fn_1_29AA0(M751MOTMDL *c, u32 volatile key)
{
    M751BIND b2;
    M751BIND b1;
    M751MOTENT ent;
    u8 (*volatile fnslot)(M751MOTENT *, u32);
    u32 volatile k2c;
    M751MOTENT *volatile first0;
    M751MOTENT *volatile last0;
    M751MOTENT *volatile pos0;
    s16 volatile motslot;
    struct {
        s16 v;
    } mdl; /* the model id by-value wrapper: lives in memory, read back with no extension */
    M751MOTENT *first;
    M751MOTENT *it;
    M751MOTENT *last;
    u32 k2;
    M751MOTENT **pd1;
    M751MOTENT **pd2;
    M751MOTENT **pd3;
    M751MOTENT **pd4;
    M751MOTENT *e;
    u32 k1;
    M751MOTENT *found;
    s16 mot;
    void *d;
    u32 arg;

    pd1 = (M751MOTENT **)&c->motions.data;
    first0 = *pd1;
    first = first0;
    pd2 = (M751MOTENT **)&c->motions.data;
    last0 = *pd2 + c->motions.count;
    last = last0;
    fnslot = (u8 (*)(M751MOTENT *, u32))fn_1_29A8C;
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
        mdl.v = (s32)c->rec.model;
        mot = Hu3DJointMotion(mdl.v, d);
        motslot = mot;
        k2c = k2;
        ent.key = k2c;
        ent.mot = motslot;
        pd3 = (M751MOTENT **)&c->motions.data;
        pos0 = *pd3 + c->motions.count;
        fn_1_29C1C((M751VEC *)&c->motions, pos0, 1, &ent);
        pd4 = (M751MOTENT **)&c->motions.data;
        e = &(*pd4)[c->motions.count] - 1;
        return e->mot;
    }
    return (s32)first->mot;
}

#pragma dont_inline on
/* vector<M751MOTENT>::insert(pos, n, value) from the MSL headers. */
void fn_1_29C1C(M751VEC *v, M751MOTENT *volatile pos, u32 n, M751MOTENT *val)
{
    M751MOTENT *val2;
    M751MOTENT *end;
    M751MOTENT *p;
    M751MOTENT *p1;
    M751MOTENT *q1;
    M751MOTENT *q2;
    M751MOTENT *pf;
    M751MOTENT *r19;
    M751MOTENT *r18;
    M751MOTENT *r17;
    M751MOTENT *q;
    M751VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M751MOTENT *volatile pe;
    volatile u32 newCount;
    M751MOTENT *volatile oldEnd;
    volatile u32 kk;
    M751VEC *volatile vp;
    M751VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M751MOTENT *volatile bs;
    M751MOTENT *volatile bd;


    M751MOTENT *volatile rl1;
    M751MOTENT *volatile rl2;
    M751MOTENT *volatile rl3;
    void *volatile dl;
    M751MOTENT *volatile t_c0;
    M751MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M751VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M751VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M751MOTENT *volatile t_90;
    M751MOTENT *volatile t_8c;
    M751MOTENT *volatile t_88;
    M751MOTENT *volatile t_84;
    M751MOTENT *volatile t_80;
    M751MOTENT *volatile t_7c;
    M751MOTENT *volatile t_78;
    M751MOTENT *volatile t_74;
    M751MOTENT *volatile t_70;
    M751MOTENT *volatile t_6c;
    M751MOTENT *volatile t_68;
    M751MOTENT *volatile t_64;
    M751MOTENT *volatile t_60;
    M751VEC *volatile t_5c;
    M751VEC *volatile t_58;
    M751VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M751MOTENT *volatile t_44;
    void **volatile t_40;
    M751MOTENT *volatile t_3c;
    M751MOTENT *volatile t_38;
    M751MOTENT *volatile t_34;
    M751MOTENT *volatile t_30;
    M751MOTENT *volatile t_2c;
    M751MOTENT *volatile t_28;
    M751MOTENT *volatile t_24;
    M751MOTENT *volatile t_20;
    M751MOTENT *volatile t_1c;
    M751MOTENT *volatile t_18;
    M751MOTENT *volatile t_14;
    M751MOTENT *volatile t_10;
    M751MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_1668);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M751MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M751_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M751_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M751_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_1685);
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
        t_3c = (M751MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M751_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M751_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M751_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_2A2E0(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* vector<M751MOTENT> dtor shape: clear, free the buffer, free the object. */
M751VEC *fn_1_2A254(M751VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_2A2E0(v);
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

void fn_1_2A2E0(M751VEC *v)
{
    M751MOTENT *it;
    M751MOTENT *begin;
    M751MOTENT *pe;
    M751MOTENT **pd;

    pd = (M751MOTENT **)&v->data;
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
/* init_genrand. */
void fn_1_2A33C(M751MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* init_by_array. */
void fn_1_2A3B0(M751MT *r, u32 *key, u32 len)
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

u32 fn_1_2A574(M751MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_ED8[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_ED8[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_ED8[y & 1];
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
u32 fn_1_2A700(M751MT *r)
{
    return fn_1_2A574(r) >> 1;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_2A898(M751MT *r)
{
    return fn_1_2A574(r) * 2.3283064e-10f;
}

/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_2AA5C(M751MT *r)
{
    return fn_1_2A574(r) * 2.3283064e-10f;
}

f32 fn_1_2AC20(M751MT *r)
{
    return (0.5f + fn_1_2A574(r)) * 2.3283064e-10f;
}

f64 fn_1_2ADF4(M751MT *r)
{
    u32 a = fn_1_2A574(r) >> 5;
    u32 b = fn_1_2A574(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_2B16C(M751MT *r)
{
    u32 v = fn_1_2A574(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
void *fn_1_2B33C(void *p, s32 slot, s32 arg)
{
    fn_1_2B3FC(CHROBJ, slot);
    fn_1_1C2D0(&CHROBJ->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_2B3A4(void *p, s16 del)
{
    if (CHROBJ != 0) {
        fn_1_1C46C(&CHROBJ->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_2B3FC(M751CHROBJ *o, s32 slot)
{
    o->slot = slot;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_2B404(void *p)
{
    s32 pad;

    if ((u8)fn_1_2B4A4(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_2B46C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].charNo;
}
#pragma dont_inline reset

#pragma dont_inline on
s16 fn_1_2B488(void *p)
{
    return GwPlayerConf[CHROBJ->slot].grp;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_2B4A4(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
#pragma dont_inline reset

#pragma dont_inline on
s16 fn_1_2B4D0(void *p)
{
    return GwPlayerConf[CHROBJ->slot].dif;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Rumble request (type 0..2) for player *p, only when rumble is enabled. */
void fn_1_2B4EC(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_16A0 != 0) {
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
#pragma dont_inline reset

#pragma dont_inline on
/* True when every human player's pad is connected and has rumble. */
s32 fn_1_2B5BC(void)
{
    M751S16VEC v;
    M751S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s16 pad;
    s16 *pp2;
    s32 ok;
    s32 allOk;
    M751S16VEC *pv;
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
    fn_1_2C394(pv2, 4, &lbl_1_data_16A2);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_2C490(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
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
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_F10[(s16)pad]) != 0) {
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

/* Vector buffer owners: free the buffer, then the object itself. */
M751INTVEC *fn_1_2B774(M751INTVEC *thisP, s16 del)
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

M751INTVEC *fn_1_2B808(M751INTVEC *thisP, s16 del)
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

s32 fn_1_2B894(void *p)
{
    s32 pad = M751_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtn[pad];
}

s32 fn_1_2B944(void *p)
{
    s32 pad = M751_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtnDown[pad];
}

s32 fn_1_2B9F4(void *p)
{
    s32 pad = M751_ChrPad(p);

    return pad < 0 ? 0 : HuPadBtnRep[pad];
}

f32 fn_1_2BAA4(void *p)
{
    s32 pad = M751_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}

f32 fn_1_2BB6C(void *p)
{
    s32 pad = M751_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkYf[pad];
    }

    return v;
}

f32 fn_1_2BC34(void *p)
{
    s32 pad = M751_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkXf[pad];
    }

    return v;
}

f32 fn_1_2BCFC(void *p)
{
    s32 pad = M751_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadSubStkYf[pad];
    }

    return v;
}

f32 fn_1_2BDC4(void *p)
{
    s32 pad = M751_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigLf[pad];
    }

    return v;
}

f32 fn_1_2BE8C(void *p)
{
    s32 pad = M751_ChrPad(p);
    f32 v;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadTrigRf[pad];
    }

    return v;
}

s32 fn_1_2BF54(void *p)
{
    s32 pad = M751_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStk[pad];
}

s32 fn_1_2C000(void *p)
{
    s32 pad = M751_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStkRep[pad];
}

s32 fn_1_2C0AC(void *p)
{
    s32 pad = M751_ChrPad(p);

    return pad < 0 ? 0 : HuPadDStkDown[pad];
}

s32 fn_1_2C158(M751CHROBJ *p)
{
    s32 pad = M751_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

s32 fn_1_2C204(M751CHROBJ *p)
{
    s32 pad = M751_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}

#pragma dont_inline on
f32 fn_1_2C2B0(M751CHROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_2C300(u8 v)
{
    lbl_1_data_16A0 = v;
}
#pragma dont_inline reset

M751INTVEC *fn_1_2C310(M751INTVEC *thisP, s16 del)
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
/* vector<s16>(n, value). */
void fn_1_2C394(M751S16VEC *v, u32 n, u16 *valp)
{
    M751S16VEC *al;
    u16 *it;
    u32 k;
    u16 **pd;
    u16 *p;
    M751S16VEC *v3;
    u16 **pd2;
    u16 *p2;
    M751S16VEC *v1;
    u32 max0;
    u32 max1;
    u32 max2;
    M751S16VEC *al0;

    if (n != 0) {
        v1 = v;
        max0 = 0x7FFFFFFF;
        max1 = max0;
        max2 = max1;
        if (n > max2) {
            fprintf(&__files[2], lbl_1_data_16A4);
            fn_800F6464();
        }
        pd = &v->data;
        al0 = v;
        al = al0;
        p = OpNew(n * 2);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_16B9);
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
#pragma dont_inline reset

/* vector<s16>::insert(pos, n, value). */
void fn_1_2C490(M751S16VEC *vec, u16 *pos, u32 n, u16 *volatile val)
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
    M751S16VEC *volatile av;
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
        M751S16VEC *volatile vt = vec;
        volatile u32 m1 = 0x7FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        max = m3;
    }
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], lbl_1_data_16D3);
        fn_800F6464();
    }
    {
        M751S16VEC *volatile cv = vec;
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
        M751S16VEC *volatile ca = vec;
        M751S16VEC *volatile cb;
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
        M751S16VEC *volatile av0 = vec;

        av = av0;
    }
    ap = OpNew(cap * 2);
    if (ap == 0) {
        fprintf(&__files[2], lbl_1_data_16B9);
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
        M751S16VEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

#pragma dont_inline on
/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void RandSeed(u32 seed)
{
    fn_1_2A33C(&lbl_1_bss_A8, seed);
}
#pragma dont_inline reset

#pragma dont_inline on
s32 RandNext(void)
{
    return fn_1_2A700(&lbl_1_bss_A8);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Random integer in 0..n-1 (0 when n == 0). */
s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_2A700(&lbl_1_bss_A8) % n;
    }
    return r;
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_2C8F4(void)
{
    return fn_1_2B16C(&lbl_1_bss_A8);
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_2C91C(f32 scale)
{
    return scale * fn_1_2ADF4(&lbl_1_bss_A8);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Random float in [a, b). */
f32 fn_1_2C954(f32 a, f32 b)
{
    return a + (b - a) * fn_1_2A898(&lbl_1_bss_A8);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_2C9A4(void)
{
    fn_1_2A33C(&lbl_1_bss_A8, 5489);
}
#pragma dont_inline reset
